#include "U220PluginAdapter.h"

#if defined(ABDRU220_HAS_WORKSPACE_SEEDER)
#include "PluginWrapper/BanksWorkspaceSeeder.h"
#endif

#include <cstdlib>
#include <filesystem>
#include <vector>

namespace abd::u220::plugin
{

bool Abdru220PluginEngine::mountBankFromFile(const std::string& filePath)
{
    if (filePath.empty() || !std::filesystem::exists(filePath)) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromFilePath(filePath, "roland_u110_u220")) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    wavePool_.clear();
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store(loaded, std::memory_order_relaxed);
    return true;
}

bool Abdru220PluginEngine::mountBankFromMemory(const void* data, std::size_t sizeBytes)
{
    if (!data || sizeBytes < 22u) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromMemory(data, sizeBytes, "roland_u110_u220")) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    wavePool_.clear();
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store(loaded, std::memory_order_relaxed);
    return true;
}

bool Abdru220PluginEngine::bootstrapWorkspaceAndMountBank()
{
#if defined(ABDRU220_HAS_WORKSPACE_SEEDER)
    std::vector<abd::plugin::FactoryBankSeed> seeds;
    abd::plugin::FactoryBankSeed romSeed;
    romSeed.filename = "Roland_U110_U220.abdbank";
    seeds.push_back(std::move(romSeed));
    const auto boot = abd::plugin::ensureModelWorkspace("ABDRU220", seeds);
    if (boot.configured)
    {
        const auto p = abd::plugin::findFactoryBankInWorkspace("ABDRU220", "Roland_U110_U220.abdbank");
        if (!p.empty() && mountBankFromFile(p.string())) return true;
    }
#endif
    if (const char* envPath = std::getenv("ABDRU220_BANK_PATH"))
        if (*envPath && std::filesystem::exists(envPath) && mountBankFromFile(envPath)) return true;
    static constexpr const char* kFallbacks[] = {
        "D:/desarrollos/ABDSynths/ABDRU220/Roland_U110_U220.abdbank",
        "D:/desarrollos/ABDSynths/ABDMCX0X/WebUI/public/banks/Roland_U110_U220.abdbank",
        "../Roland_U110_U220.abdbank",
    };
    for (const char* p : kFallbacks)
        if (std::filesystem::exists(p) && mountBankFromFile(p)) return true;
    return false;
}

} // namespace abd::u220::plugin
