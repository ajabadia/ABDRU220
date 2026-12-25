#include "U220PluginAdapter.h"
#include "PluginWrapper/StandaloneSynthRpc.h"

namespace abd::u220::plugin
{

std::string Abdru220PluginEngine::getTelemetryJson() const
{
    return telemetry_.buildTelemetryJson(isBankMounted(), mountedWaveCount(), getCurrentPresetName());
}

std::string Abdru220PluginEngine::handleCustomBridgeCall(std::string_view method, std::string_view argsJson)
{
    abd::plugin::CanonicalSynthRpcHooks hooks {};
    hooks.isBankMounted = [this]() { return isBankMounted(); };
    hooks.mountedWaveCount = [this]() { return mountedWaveCount(); };
    hooks.mountBankFromFile = [this](const std::string& fp) { return mountBankFromFile(fp); };
    hooks.mountBankFromMemory = [this](const void* d, std::size_t n) { return mountBankFromMemory(d, n); };
    hooks.bootstrapWorkspace = [this]() { return bootstrapWorkspaceAndMountBank(); };
    hooks.setPitchBend = [this](float v) {
        (void)uiQueue_.push({ abd::plugin::SynthUiCommand::Type::PitchBend, 0, v * 2.0f, 0.0f });
    };
    hooks.setModWheel = [this](float v) {
        (void)uiQueue_.push({ abd::plugin::SynthUiCommand::Type::ModWheel, 0, v, 0.0f });
    };
    return abd::plugin::handleCanonicalSynthRpc(*this, probe_, hooks, method, argsJson);
}

} // namespace abd::u220::plugin
