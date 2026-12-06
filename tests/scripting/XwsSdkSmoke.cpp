#include "XWe/Scripting/EngineScriptSDK.hpp"
#include <cassert>
#include <string>
#include <stdexcept>
#include <vector>

int main()
{
    using namespace XWe::Scripting;
    NativeRegistry registry;
    std::int64_t configuredEnemies = 0;
    bool missionStarted = false;

    assert(registry.Register("Mission.SetEnemyCount", [&](std::span<const ScriptValue> args)
    {
        assert(args.size() == 1);
        configuredEnemies = std::get<std::int64_t>(args[0]);
        return ScriptValue{};
    }));
    assert(registry.Register("Mission.Start", [&](std::span<const ScriptValue> args)
    {
        assert(args.empty());
        missionStarted = true;
        return ScriptValue{};
    }));

    EngineScriptSDK sdk(registry);
    const std::string source =
        "let enemyCount = 12;\n"
        "native Mission.SetEnemyCount(enemyCount);\n"
        "native Mission.Start();\n";

    std::string error;
    const auto bytes = sdk.CompileToXwb(source, error);
    assert(!bytes.empty());
    assert(error.empty());

    const auto result = sdk.ExecuteXwb(bytes);
    assert(result.success);
    assert(configuredEnemies == 12);
    assert(missionStarted);

    auto corrupted = bytes;
    corrupted[0] = 'Z';
    const auto badResult = sdk.ExecuteXwb(corrupted);
    assert(!badResult.success);
    return 0;
}
