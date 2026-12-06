#include "XWe/Scripting/EngineScriptSDK.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

int main()
{
    using namespace XWe::Scripting;
    NativeRegistry registry;
    std::int64_t configuredEnemies = 0;
    bool missionStarted = false;
    bool callbacksValid = true;

    if (!registry.Register("Mission.SetEnemyCount", [&](std::span<const ScriptValue> args)
    {
        if (args.size() != 1 || !std::holds_alternative<std::int64_t>(args[0]))
        {
            callbacksValid = false;
            return ScriptValue{};
        }
        configuredEnemies = std::get<std::int64_t>(args[0]);
        return ScriptValue{};
    })) return 1;

    if (!registry.Register("Mission.Start", [&](std::span<const ScriptValue> args)
    {
        if (!args.empty()) callbacksValid = false;
        missionStarted = true;
        return ScriptValue{};
    })) return 2;

    EngineScriptSDK sdk(registry);
    const std::string source =
        "let enemyCount = 12;\n"
        "native Mission.SetEnemyCount(enemyCount);\n"
        "native Mission.Start();\n";

    std::string error;
    const auto bytes = sdk.CompileToXwb(source, error);
    if (bytes.empty() || !error.empty()) return 3;

    const auto result = sdk.ExecuteXwb(bytes);
    if (!result.success || !callbacksValid || configuredEnemies != 12 || !missionStarted) return 4;

    auto corrupted = bytes;
    corrupted[0] = 'Z';
    const auto badResult = sdk.ExecuteXwb(corrupted);
    if (badResult.success) return 5;
    return 0;
}
