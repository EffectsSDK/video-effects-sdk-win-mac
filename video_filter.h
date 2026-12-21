#ifndef SAMPLE_QML_VIDEO_FILTER_H
#define SAMPLE_QML_VIDEO_FILTER_H

#include "sdk_library_handler.h"

#include <memory>

#ifdef __APPLE__
#include "mac/pixel_buffer.h"
#else
#include "camera/camera_capturer.h"
#endif

class VideoFilter
{
public:
	VideoFilter();
	~VideoFilter();

	bool isValid() const;

#ifdef __APPLE__
	PixelBufferPtr process(CVPixelBufferRef pixels);
#else
	// Returns an NV12 frame or nullptr if processing fails or no effect is enabled.
	SDKUniquePtr<tsvb::IFrame> process(const camera::Nv12Image& image);
#endif

	// Keep the handler alive for as long as you hold a frame returned by process().
	std::shared_ptr<SDKLibraryHandler> sdkHandler() const;

	tsvb::IPipeline& pipeline();
	tsvb::IFrameFactory& frameFactory();

private:
	// Declare the handler first so the library outlives all SDK objects.
	std::shared_ptr<SDKLibraryHandler> _handler;
	SDKUniquePtr<tsvb::IFrameFactory> _frameFactory;
	SDKUniquePtr<tsvb::IPipeline> _pipeline;
};

#endif
