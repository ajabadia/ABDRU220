#include "U220PluginAdapter.h"

#if defined(ABDRU220_HAS_WORKSPACE_SEEDER)
#include "PluginWrapper/BanksWorkspaceSeeder.h"
#endif

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <vector>

namespace abd::u220::plugin
{

bool Abdru220PluginEngine::commitLoadedWavePool(abd::rompler::RomplerBankIndex&& nextIdx, bool append)
{
    auto nextPool = std::make_unique<abd::rompler::RomplerWavePool>();
    const std::size_t loaded = nextIdx.preloadAllWaves(*nextPool);
    if (loaded == 0u) return false;

    std::lock_guard<std::mutex> lk(controlMutex_);
    if (!append) bankIndex_ = std::move(nextIdx);
    const std::size_t total = (append ? mountedWaveCount_.load(std::memory_order_relaxed) : 0u) + loaded;
    mountedWaveCount_.store(total, std::memory_order_relaxed);
    bankMounted_.store(true, std::memory_order_relaxed);
    controlEngine_.attachWavePool(nextPool.get());
    bankSlot_.publishFromControl(std::move(nextPool), total);
    return true;
}

bool Abdru220PluginEngine::mountBankFromFile(const std::string& filePath, const std::string& bankId, bool append)
{
    if (filePath.empty() || !std::filesystem::exists(filePath)) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromFilePath(filePath, bankId)) return false;
    return commitLoadedWavePool(std::move(nextIdx), append);
}

bool Abdru220PluginEngine::mountBankFromMemory(const void* data, std::size_t sizeBytes, const std::string& bankId, bool append)
{
    if (!data || sizeBytes < 22u) return false;
    abd::rompler::RomplerBankIndex nextIdx;
    if (!nextIdx.indexFromMemory(data, sizeBytes, bankId)) return false;
    return commitLoadedWavePool(std::move(nextIdx), append);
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
                {
                    std::string secId = entry.path().stem().string();
                    for (char& ch : secId)
                    {
                        const auto uc = static_cast<unsigned char>(ch);
                        if (std::isalnum(uc)) ch = static_cast<char>(std::tolower(uc));
                        else ch = '_';
                    }
                    (void)mountBankFromFile(entry.path().string(), secId, true);
                }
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
