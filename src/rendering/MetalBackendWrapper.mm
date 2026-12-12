#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include "XWe/Rendering/BackendWrapper.hpp"
namespace XWe { RhiBackendWrapper ValidateMetalBackend(const XWeRhi2Api* api) noexcept { return RhiBackendWrapper(api,XWE_RHI2_BACKEND_METAL); } }
