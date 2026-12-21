#include "sdk_library_handler.h"

// The sample links against the SDK on macOS and on Windows with EFFECTS_SDK_LINK.
// The SDK library must be available when the application starts.
class SDKLibraryHandler::Impl
{ };

SDKLibraryHandler::SDKLibraryHandler():
	_impl(new Impl)
{
}

SDKLibraryHandler::~SDKLibraryHandler()
{
}

SDKUniquePtr<tsvb::ISDKFactory> SDKLibraryHandler::createSDKFactory()
{
	return SDKUniquePtr<tsvb::ISDKFactory>(tsvb::createSDKFactory());
}

bool SDKLibraryHandler::isValid() const
{
	return true;
}
