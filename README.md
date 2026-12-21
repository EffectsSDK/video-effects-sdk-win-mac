# Video Effects SDK - Windows and macOS sample

Add real-time AI video enhancement that makes video meeting experience more effective and comfortable to your application in a few hours.

This repository contains the sample application of Video Effects SDK for Windows and macOS: a Qt QML application that
applies the effects of the SDK to the video of a camera. Build it with the SDK package to see the SDK in action and to
see how to integrate it into your project.

## Trial Evaluation

The sample uses a customer ID for online authorization.

To create a Customer ID, view pricing, and activate trials, please register on the developer portal here [effectssdk.ai](https://effectssdk.ai/cp/registration) website.

## Technical Details

- Windows 10 and 11. The SDK ships separate x86 and x64 libraries.
- macOS 11 and newer, Apple silicon and Intel. The sample itself needs macOS 12, as Qt 6.8 does.
- The sample uses the GPU pipeline (DirectX 11 on Windows, Metal on macOS).
- On Windows, choose GPU ML (Direct3D 11 with CPU fallback) or CPU ML for segmentation.
  Both modes require a GPU with Direct3D feature level 11_0 or higher for effects.
  CPU inference requires SSE4.1 and can use AVX2 and FMA when both are available.
- On macOS, ML inference uses Core ML on the CPU, GPU or Apple Neural Engine.
- 2 segmentation presets: Quality and Balanced.

## Unlimited fps

To measure how fast the SDK can process frames, enable an effect and select **Unlimited fps** in the
frame rate menu. The camera keeps its current frame rate. Between captures, the sample processes the
latest frame repeatedly. The preview updates only when a new frame arrives.

The overlay shows two measurements.

- **processing fps** counts processing passes per second, including repeats. This can exceed the camera frame rate.
- **ms per frame** shows the average time per pass, excluding time spent waiting for the camera.

To process each frame only once, select a numeric frame rate or **Camera fps**, whichever the menu offers.

For help interpreting these measurements, see
[Understanding Performance and CPU/GPU Usage](https://effectssdk.ai/sdk/desktop/docs/processing_performance.html).

## Features

- Background blur and background replacement with an image or transparency.
- Beautification.
- Smart zoom, which crops the frame around the face.
- Color correction, automatic and manual; color grading by a reference image; color filtering with a lookup table.
- Low light adjustment.
- Sharpening.
- Noise suppression.
- Portrait lighting, which brightens the person and darkens the background.

## Documentation

- [API Reference](https://effectssdk.ai/sdk/desktop/docs/)

## Usage

On macOS, link `libtsvb.dylib`. On Windows, link `tsvb.lib` and deploy `tsvb.dll` with
your application. Use the files that match your application's architecture.

```cpp
#include <vb_sdk/sdk_factory.h>

::tsvb::ISDKFactory* factory = ::tsvb::createSDKFactory();
```

On Windows, you can also load the DLL at run time if your application needs to start
without the SDK or unload it later. Keep the module handle until you release all SDK objects.

```cpp
#include <Windows.h>
#include <vb_sdk/sdk_factory.h>

HMODULE module = ::LoadLibraryW(L"tsvb.dll");
auto createFactory = (nullptr == module) ? nullptr :
    reinterpret_cast<::tsvb::pfnCreateSDKFactory>(::GetProcAddress(module, "createSDKFactory"));
::tsvb::ISDKFactory* factory = (nullptr == createFactory) ? nullptr : createFactory();
```

Authorize the factory, create a frame factory and use one pipeline per video stream.
Process frames in order. Call `release()` on each SDK object you own. If you loaded
the DLL at run time, call `FreeLibrary(module)` for a non-null handle after releasing
all SDK objects and completing any asynchronous authorization.

The example takes ownership of the factory from either approach above. Call
`release()` after the last frame and release each output frame when you finish using it.

```cpp
::tsvb::IFrameFactory* frameFactory = nullptr;
::tsvb::IPipeline* pipeline = nullptr;
::tsvb::IReplacementController* replacementController = nullptr;

void release()
{
    if (nullptr != replacementController) replacementController->release();
    if (nullptr != pipeline) pipeline->release();
    if (nullptr != frameFactory) frameFactory->release();
    replacementController = nullptr;
    pipeline = nullptr;
    frameFactory = nullptr;
}

bool initialize(::tsvb::ISDKFactory* factory, const char* customerID, const char* backgroundPath)
{
    if (nullptr == factory) return false;
    ::tsvb::IAuthResult* result = factory->auth(customerID, nullptr, nullptr);
    const bool active = (nullptr != result) && (::tsvb::AuthStatus::active == result->status());
    if (nullptr != result) result->release();
    if (!active) {
        factory->release();
        return false;
    }

    // For brevity, assume factory calls and effect setup succeed.
    frameFactory = factory->createFrameFactory();
    pipeline = factory->createPipeline();
    factory->release();

    pipeline->enableNoiseSuppression();
    pipeline->enableReplaceBackground(&replacementController);

    ::tsvb::IFrame* background = frameFactory->loadImage(backgroundPath);
    if (nullptr != background) {
        replacementController->setBackgroundImage(background);
        background->release();
    }
    return true;
}

// For each frame of the stream:
::tsvb::IFrame* processFrame(void* bgra, unsigned int bytesPerLine, unsigned int width, unsigned int height)
{
    ::tsvb::IFrame* input = frameFactory->createBGRA(bgra, bytesPerLine, width, height, false);
    if (nullptr == input) return nullptr;
    ::tsvb::IFrame* output = pipeline->process(input, nullptr);
    input->release();
    return output;
}
```

## The SDK in this sample

- **video_filter.cpp** - creating and authorizing the SDK factory, creating the pipeline, processing a camera frame.
- **sample_controller.cpp** - enabling the effects and changing their settings.
- **sdk_library_handler_win.cpp** - loading `tsvb.dll` at run time on Windows; **sdk_library_handler_linked.cpp** -
  the SDK linked instead, on macOS and on Windows with `EFFECTS_SDK_LINK`.
- **capture_loop_win.cpp**, **capture_loop_mac.cpp** and **camera/** - camera frames into the SDK without copies on the
  CPU: NV12 from Media Foundation on Windows, `CVPixelBuffer` from AVFoundation on macOS.

## Authorization

Replace `CUSTOMER_ID` in **video_filter.cpp** with your customer ID before you build the sample. Without it the
sample starts but reports that the authorization failed, and the effects are unavailable.
[`ISDKFactory`](https://effectssdk.ai/sdk/desktop/docs/classtsvb_1_1_i_s_d_k_factory.html) describes the
authorization, the offline one with a key too.

## How to build the sample

The sample is a CMake project. `EFFECTS_SDK_PATH` points at the unpacked SDK package.

### Windows

Requirements:
- Windows 10/11
- Visual Studio 2022 with the "Desktop development with C++" workload
- CMake 3.26 or newer
- Qt 6.8.4 or newer, the MSVC 2022 64-bit kit with the Qt Multimedia module

`EFFECTS_SDK_PATH` is the directory holding `include`, `bin_64`, `lib_64`, `bin_32` and `lib_32`.

```sh
cmake -S . -B build -DEFFECTS_SDK_PATH=C:/path/to/sdk -DQt6_DIR=C:/Qt/6.8.4/msvc2022_64/lib/cmake/Qt6
cmake --build build --config Release
cmake --build build --config Release --target DeployQt
```

The build copies the SDK binaries next to `build\Release\Video Effects SDK.exe`; the `DeployQt` target puts the Qt
libraries there with `windeployqt`. Then run the executable.

For an x86 build, configure with `-A Win32` and a 32-bit MSVC 2022 Qt. Qt 6 has no prebuilt 32-bit kits, so build
it from the source. CPU inference runs in process on both architectures.

To link `tsvb.lib` instead of loading `tsvb.dll` at run time, add `-DEFFECTS_SDK_LINK=ON`.

### macOS

Requirements:
- macOS 12 or newer
- Xcode with the command line tools
- CMake 3.26 or newer
- Qt 6.8.4 or newer for macOS with the Qt Multimedia module

`EFFECTS_SDK_PATH` is the directory holding `include` and `libtsvb.dylib`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DEFFECTS_SDK_PATH=/path/to/sdk -DQt6_DIR=$HOME/Qt/6.8.4/macos/lib/cmake/Qt6
cmake --build build --parallel
open "build/Video Effects SDK.app"
```

The build copies `libtsvb.dylib` into the bundle. The sample asks for access to the camera on the first start.

The bundle uses the Qt it was built with. To run it on another Mac, put Qt into the bundle and sign it again, ad hoc
here:

```sh
$HOME/Qt/6.8.4/macos/bin/macdeployqt "build/Video Effects SDK.app" -qmldir=qml
codesign --force --deep --sign - --entitlements Sample.entitlements "build/Video Effects SDK.app"
```
