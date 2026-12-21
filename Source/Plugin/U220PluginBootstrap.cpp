#include "U220PluginAdapter.h"

#if defined(ABDRU220_HAS_WORKSPACE_SEEDER)
#include "PluginWrapper/BanksWorkspaceSeeder.h"
#endif

#include <cstdlib>
#include <filesystem>
#include <vector>

namespace abd::u220::plugin
{

bool Abdru220PluginEngine::mountBankFromFile(const std::string& filePath, const std::string& bankId, bool append)
{
    if (filePath.empty() || !std::filesystem::exists(filePath)) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromFilePath(filePath, bankId)) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    if (!append)
    {
        wavePool_.clear();
        mountedWaveCount_.store(0u, std::memory_order_relaxed);
    }
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    if (!append) bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store((append ? mountedWaveCount_.load(std::memory_order_relaxed) : 0u) + loaded, std::memory_order_relaxed);
    return true;
}

bool Abdru220PluginEngine::mountBankFromMemory(const void* data, std::size_t sizeBytes, const std::string& bankId, bool append)
{
    if (!data || sizeBytes < 22u) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromMemory(data, sizeBytes, bankId)) return false;

    std::lock_guard<std::mutex> lk(engineMutex_);
    if (!append)
    {
        wavePool_.clear();
        mountedWaveCount_.store(0u, std::memory_order_relaxed);
    }
    const std::size_t loaded = nextIdx.preloadAllWaves(wavePool_);
    if (loaded == 0u) return false;
    if (!append) bankIndex_ = std::move(nextIdx);
    engine_.attachWavePool(&wavePool_);
    bankMounted_.store(true, std::memory_order_relaxed);
    mountedWaveCount_.store((append ? mountedWaveCount_.load(std::memory_order_relaxed) : 0u) + loaded, std::memory_order_relaxed);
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
        if (!p.empty() && mountBankFromFile(p.string(), "roland_u110_u220", false))
        {
            std::error_code ec;
            for (const auto& entry : std::filesystem::directory_iterator(p.parent_path(), ec))
            {
                if (!entry.is_regular_file()) continue;
                const auto fname = entry.path().filename().string();
                if (entry.path().extension() == ".abdbank" && fname != "Roland_U110_U220.abdbank")
                    (void)mountBankFromFile(entry.path().string(), "", true);
            }
            return true;
        }
    }
#endif
    if (const char* envPath = std::getenv("ABDRU220_BANK_PATH"))
        if (*envPath && std::filesystem::exists(envPath) && mountBankFromFile(envPath)) return true;
    static constexpr const char* kFallbacks[] = {
        "FactoryBanks/ABDRU220/Roland_U110_U220.abdbank",
        "Roland_U110_U220.abdbank",
        "../Roland_U110_U220.abdbank",
    };
    for (const char* p : kFallbacks)
        if (std::filesystem::exists(p) && mountBankFromFile(p)) return true;
    return false;
}

} // namespace abd::u220::plugin
