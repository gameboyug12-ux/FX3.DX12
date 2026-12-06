#include "XWe/SDK/EngineSDK.hpp"
#include "XWe/SDK/CApi.h"

int main()
{
    XWe::SDK::EngineSDK sdk;
    int rendererService = 42;
    if (!sdk.RegisterService("xwe.render.device", &rendererService)) return 1;
    if (sdk.QueryService("xwe.render.device") != &rendererService) return 2;
    if (sdk.RegisterService("xwe.render.device", &rendererService)) return 3;
    int other = 0;
    sdk.UnregisterService("xwe.render.device", &other);
    if (sdk.QueryService("xwe.render.device") != &rendererService) return 4;
    sdk.UnregisterService("xwe.render.device", &rendererService);
    if (sdk.QueryService("xwe.render.device") != nullptr) return 5;
    if (!sdk.LoadedModules().empty()) return 6;
    return 0;
}
