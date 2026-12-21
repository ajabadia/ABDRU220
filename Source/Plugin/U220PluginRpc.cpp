#include "U220PluginAdapter.h"

#include <cstdlib>
#include <locale>
#include <sstream>

namespace abd::u220::plugin
{

std::string Abdru220PluginEngine::getTelemetryJson() const
{
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << "{\"peakL\":" << peakL_.load(std::memory_order_relaxed)
       << ",\"peakR\":" << peakR_.load(std::memory_order_relaxed)
       << ",\"bankMounted\":" << (isBankMounted() ? "true" : "false")
       << ",\"waveCount\":" << mountedWaveCount() << "}";
    return os.str();
}

std::string Abdru220PluginEngine::handleCustomBridgeCall(std::string_view method, std::string_view argsJson)
{
    if (method == "getState") return serializeStateJson();
    if (method == "getTelemetry") return getTelemetryJson();
    if (method == "loadFactoryPreset")
    {
        const int idx = std::atoi(std::string(argsJson).c_str());
        return loadFactoryPreset(idx) ? "{\"ok\":true}" : "{\"ok\":false}";
    }
    if (method == "mountBankFromFile")
        return mountBankFromFile(std::string(argsJson)) ? "{\"ok\":true}" : "{\"ok\":false}";
    if (method == "allNotesOff") { allNotesOff(); return "{\"ok\":true}"; }
    return "{\"ok\":false}";
}

} // namespace abd::u220::plugin
