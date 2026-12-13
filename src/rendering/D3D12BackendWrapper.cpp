#include "XWe/Rendering/BackendWrapper.hpp"
#if defined(_WIN32)
#include <d3d12.h>
#include <dxgi1_6.h>
#endif
namespace XWe { RhiBackendWrapper ValidateD3D12Backend(const XWeRhi2Api* api) noexcept { return RhiBackendWrapper(api,XWE_RHI2_BACKEND_D3D12); } }
