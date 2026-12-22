#include "../Source/Plugin/U220PluginAdapter.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

int main()
{
    int passed = 0, failed = 0;
    auto check = [&](bool cond, const char* msg) {
        if (cond) { ++passed; std::printf("[PASS] %s\n", msg); }
        else      { ++failed; std::printf("[FAIL] %s\n", msg); }
    };

    abd::u220::plugin::Abdru220PluginEngine plugin;
    check(std::string(plugin.getEngineTypeId()) == "u220_synth", "typeId == u220_synth");
    check(std::string(plugin.getEngineDisplayName()) == "ABDRU220", "displayName == ABDRU220");
    check(plugin.getParamCount() == 25u, "paramCount == 25");
    check(plugin.getFactoryPresetCount() == 64, "factoryPresetCount == 64");
    check(std::string(plugin.getFactoryPresetName(0)) == "A.PIANO 1", "preset 0 == A.PIANO 1");

    plugin.prepare(48000.0, 256);
    const std::string bankPath = ABDRU220_TEST_BANK_PATH;
    check(std::filesystem::exists(bankPath), "Roland_U110_U220.abdbank exists");
    check(plugin.mountBankFromFile(bankPath) && plugin.isBankMounted(), "Mounts Roland_U110_U220.abdbank");
    check(plugin.mountedWaveCount() >= 400u, "Mounted >= 400 U-110/U-220 PCM waves");
    std::printf("[INFO] Mounted wave count: %zu\n", plugin.mountedWaveCount());

    std::vector<float> bufL(256, 0.0f), bufR(256, 0.0f);
    for (int idx : { 0, 5, 16, 32, 56 })
    {
        plugin.allNotesOff(); plugin.reset();
        const bool ok = plugin.loadFactoryPreset(idx);
        plugin.noteOn(60, 0.9f, 0.0f);
        double energy = 0.0; bool finite = true;
        for (int b = 0; b < 12; ++b)
        {
            (void)plugin.renderBlock(bufL.data(), bufR.data(), 256);
            for (int i = 0; i < 256; ++i)
            {
                if (!std::isfinite(bufL[i]) || !std::isfinite(bufR[i])) finite = false;
                energy += static_cast<double>(bufL[i]) * bufL[i] + static_cast<double>(bufR[i]) * bufR[i];
            }
        }
        char label[96];
        std::snprintf(label, sizeof(label), "Preset #%d (%s) renders finite non-silent stereo audio", idx, plugin.getFactoryPresetName(idx));
        check(ok && finite && energy > 1.0e-6, label);
    }

    const std::string st = plugin.serializeStateJson();
    check(!st.empty() && plugin.deserializeStateJson(st), "State JSON round-trip succeeds");

    // Canonical *Json RPC contract (aligned with ABDRD50 / ABDRD110)
    {
        const std::string presets = plugin.handleCustomBridgeCall("getFactoryPresets", "");
        const std::string bank = plugin.handleCustomBridgeCall("getBankStatus", "");
        const std::string tel = plugin.handleCustomBridgeCall("getTelemetryJson", "");
        const std::string st = plugin.handleCustomBridgeCall("getStateJson", "");
        const std::string unk = plugin.handleCustomBridgeCall("noSuchMethod", "");
        check(presets.find("\"presets\":[{\"index\":0,") != std::string::npos, "RPC getFactoryPresets returns { presets: [...] }");
        check(bank.find("\"presetCount\":") != std::string::npos, "RPC getBankStatus reports presetCount");
        check(tel.find("\"peakL\"") != std::string::npos, "RPC getTelemetryJson returns telemetry");
        check(!st.empty() && st.front() == '{', "RPC getStateJson returns JSON state");
        check(unk.find("unknown_method") != std::string::npos, "RPC unknown method reports unknown_method");
    }

    std::printf("ABDRU220_DrySmoke: %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
