#include "capture_loop.h"
#include "camera/camera_capturer.h"

#include <utility>

namespace {
constexpr auto cameraFrameTimeout = std::chrono::milliseconds(200);
constexpr auto cameraStallTimeout = std::chrono::seconds(3);
}

CaptureLoop::CaptureLoop(QObject* parent)
	: QObject(parent)
{ }

CaptureLoop::~CaptureLoop()
{
	stop();
}

void CaptureLoop::setVideoFilter(VideoFilter* filter)
{
	_filter = filter;
}

void CaptureLoop::start(camera::Capturer& capturer)
{
	stop();
	_stopRequested = false;
	_running = true;
	_thread = std::thread([this, &capturer] { run(capturer); });
}

void CaptureLoop::stop()
{
	_stopRequested = true;
	if (_thread.joinable()) {
		_thread.join();
	}
	std::lock_guard<std::mutex> lock(_frameMutex);
	_pendingFrame = QVideoFrame();
}

bool CaptureLoop::isRunning() const
{
	return _running;
}

void CaptureLoop::run(camera::Capturer& capturer)
{
	using namespace std::chrono;
	QString failure;
	auto lastFrameAt = steady_clock::now();
	std::shared_ptr<const camera::IFrame> input;
	while (!_stopRequested) {
		if (!unlimitedFps()) {
			input.reset();
		}
		std::unique_ptr<camera::IFrame> captured;
		try {
			captured = capturer.read(input ? milliseconds::zero() : cameraFrameTimeout);
		}
		catch (const camera::Error& error) {
			failure = QString::fromUtf8(error.what());
			break;
		}
		const bool fresh = (nullptr != captured);
		if (fresh) {
			input = std::move(captured);
			lastFrameAt = steady_clock::now();
			setAvailable(true);
		}
		else if (steady_clock::now() - lastFrameAt > cameraStallTimeout) {
			failure = QStringLiteral("The camera stopped sending frames.");
			break;
		}
		else if (!input) {
			continue;
		}

		const auto processingStarted = steady_clock::now();
		QVideoFrame frame = filterFrame(input);
		const auto processingTime = steady_clock::now() - processingStarted;
		if (!frame.isValid() || _stopRequested) {
			continue;
		}
		{
			std::lock_guard<std::mutex> lock(_countersMutex);
			++_counters.processed;
			_counters.processingTime += processingTime;
		}
		if (fresh) {
			if (const auto timestamp = input->timestamp()) {
				frame.setStartTime(duration_cast<microseconds>(*timestamp).count());
			}
			publishFrame(frame);
		}
	}
	_running = false;
	if (!failure.isEmpty()) {
		emit errorOccurred(failure);
	}
	setAvailable(false);
}

CaptureLoop::Counters CaptureLoop::takeCounters()
{
	std::lock_guard<std::mutex> lock(_countersMutex);
	return std::exchange(_counters, Counters());
}

void CaptureLoop::setAvailable(bool available)
{
	if (_available.exchange(available) != available) {
		emit availableChanged(available);
	}
}

void CaptureLoop::publishFrame(const QVideoFrame& frame)
{
	{
		std::lock_guard<std::mutex> lock(_frameMutex);
		_pendingFrame = frame;
		if (_deliveryPending) {
			return;
		}
		_deliveryPending = true;
	}
	QMetaObject::invokeMethod(this, [this] {
		QVideoFrame latest;
		{
			std::lock_guard<std::mutex> lock(_frameMutex);
			latest = std::exchange(_pendingFrame, QVideoFrame());
			_deliveryPending = false;
		}
		if (latest.isValid()) {
			emit frameReady(latest);
		}
	}, Qt::QueuedConnection);
}
