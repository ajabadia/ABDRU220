#include "U220PluginAdapter.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
#include <cmath>
#include <locale>
#include <memory>
#include <sstream>

namespace abd::u220::plugin
{
namespace
{
int findFxIndex(std::string_view key) noexcept
{
    static constexpr const char* kFxKeys[9] = {
        "chorus.enabled", "chorus.mode", "chorus.rate", "chorus.depth", "chorus.mix",
        "reverb.enabled", "reverb.program", "reverb.mix", "dac32k.enabled",
    };
    for (int i = 0; i < 9; ++i) if (key == kFxKeys[i]) return i;
    return -1;
}
} // namespace

Abdru220PluginEngine::Abdru220PluginEngine()
{
    for (std::size_t i = 0; i < kParamCount; ++i)
    {
        const auto& s = ABDRU220::Registry::kParameters[i];
        std::uint32_t f = abd::plugin::kParamAutomatable;
        if (s.valueType == 3u) f |= abd::plugin::kParamBoolean;
        else if (s.isDiscrete) f |= abd::plugin::kParamStepped;
        descriptors_[i] = { s.index, s.id, s.name, s.group, s.minValue, s.maxValue, s.defaultValue, f };
    }
    controlEngine_.configureAsU220();
    factoryPresetCacheCount_ = std::min(64, controlEngine_.getFactoryPresetCount());
    for (int i = 0; i < factoryPresetCacheCount_; ++i)
    {
        if (controlEngine_.loadFactoryPreset(i))
        {
            factoryPatchCache_[static_cast<std::size_t>(i)] = controlEngine_.patch();
            abd::plugin::copyFixedSynthName(
                factoryPresetNames_[static_cast<std::size_t>(i)].data(),
                factoryPresetNames_[static_cast<std::size_t>(i)].size(),
                controlEngine_.getCurrentPresetName());
        }
    }
    audioEngine_.attachVoicePool(&audioVoicePool_, 0);
    audioEngine_.attachWavePool(&audioFallbackWavePool_);
    audioEngine_.configureAsU220();
    abd::plugin::copyFixedSynthName(currentPresetName_.data(), currentPresetName_.size(), "A.PIANO 1");
    prepare(48000.0, 512);
    (void)bootstrapWorkspaceAndMountBank();
    (void)loadFactoryPreset(0);
}

void Abdru220PluginEngine::prepare(double sampleRate, int maxBlockSize) noexcept
{
    std::lock_guard<std::mutex> lk(controlMutex_);
    sampleRate_ = (sampleRate > 1000.0) ? sampleRate : 48000.0;
    controlEngine_.prepare(sampleRate_, maxBlockSize);
    audioVoicePool_.prepare(sampleRate_);
    audioEngine_.prepare(sampleRate_, maxBlockSize);
    dac32k_.prepare(sampleRate_, 32000.0, 14200.0);
    chorus_.prepare(sampleRate_);
    reverb_.prepare(sampleRate_);
    probe_.prepare(sampleRate_);
    telemetry_.reset();
    applyFxAudio(controlFx_);
}

void Abdru220PluginEngine::reset() noexcept
{
    std::lock_guard<std::mutex> lk(controlMutex_);
    controlEngine_.reset();
    audioEngine_.reset();
    dac32k_.reset();
    chorus_.reset();
    reverb_.reset();
    probe_.reset();
    telemetry_.reset();
    audioTransport_ = {};
}

void Abdru220PluginEngine::publishSnapshotLocked() noexcept
{
    auto& slot = patchMailbox_.stagingSlot();
    slot.patch = controlEngine_.patch();
    slot.fx = controlFx_;
    slot.presetIndex = controlPreset_;
    abd::plugin::copyFixedSynthName(slot.presetName.data(), slot.presetName.size(), controlEngine_.getCurrentPresetName());
    currentPresetName_ = slot.presetName;
    revOnAtomic_.store(controlFx_[5], std::memory_order_relaxed);
    revMixAtomic_.store(controlFx_[7], std::memory_order_relaxed);
    patchMailbox_.publishFromControl();
}

void Abdru220PluginEngine::drainControlMidiMirrorLocked() const noexcept
{
    abd::plugin::SynthRawMidiChunk chunk {};
    while (controlMidiMirrorQueue_.pop(chunk))
    {
        if (chunk.size == 0u) continue;
        const std::uint8_t status = chunk.bytes[0] & 0xF0u;
        if (status == 0xB0u && chunk.size >= 3u)
        {
            const int cc = chunk.bytes[1] & 0x7Fu, val = chunk.bytes[2] & 0x7Fu;
            const float norm = static_cast<float>(val) / 127.0f;
            if (cc == 7) (void)controlEngine_.setParamByKey("level", norm * 1.5f);
            else if (cc == 10) (void)controlEngine_.setParamByKey("pan", static_cast<float>(val - 64) / 63.0f);
            else if (cc == 74) (void)controlEngine_.setParamByKey("p1.cutoffHz", 40.0f + norm * 17960.0f);
            else if (cc == 91) { controlFx_[7] = norm; revMixAtomic_.store(norm, std::memory_order_relaxed); }
            else if (cc == 93) { controlFx_[4] = norm; }
        }
        else if (status == 0xC0u && chunk.size >= 2u)
        {
            const int prog = chunk.bytes[1] & 0x7Fu;
            if (prog >= 0 && prog < factoryPresetCacheCount_)
            {
                controlPreset_ = prog;
                controlEngine_.patch() = factoryPatchCache_[static_cast<std::size_t>(prog)];
                controlEngine_.setCurrentPresetName(factoryPresetNames_[static_cast<std::size_t>(prog)].data());
                currentPresetName_ = factoryPresetNames_[static_cast<std::size_t>(prog)];
            }
        }
    }
}

const char* Abdru220PluginEngine::getCurrentPresetName() const noexcept { return currentPresetName_.data(); }

std::uint32_t Abdru220PluginEngine::getTailSamples() const noexcept
{
    const float on = revOnAtomic_.load(std::memory_order_relaxed);
    const float mix = revMixAtomic_.load(std::memory_order_relaxed);
    return static_cast<std::uint32_t>(std::lround(sampleRate_ * ((on >= 0.5f && mix > 0.001f) ? 4.5 : 0.5)));
}

bool Abdru220PluginEngine::loadFactoryPreset(int index) noexcept
{
    std::lock_guard<std::mutex> lk(controlMutex_);
    drainControlMidiMirrorLocked();
    if (index < 0 || index >= controlEngine_.getFactoryPresetCount()) return false;
    controlPreset_ = index;
    const bool ok = controlEngine_.loadFactoryPreset(index);
    if (ok) publishSnapshotLocked();
    return ok;
}

bool Abdru220PluginEngine::setParamByKey(std::string_view key, float value) noexcept
{
    if (!std::isfinite(value)) return false;
    std::lock_guard<std::mutex> lk(controlMutex_);
    drainControlMidiMirrorLocked();
    const int fxIdx = findFxIndex(key);
    bool ok = false;
    if (fxIdx >= 0) { controlFx_[static_cast<std::size_t>(fxIdx)] = value; ok = true; }
    else ok = controlEngine_.setParamByKey(key, value);
    if (ok) publishSnapshotLocked();
    return ok;
}

bool Abdru220PluginEngine::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    std::lock_guard<std::mutex> lk(controlMutex_);
    drainControlMidiMirrorLocked();
    const int fxIdx = findFxIndex(key);
    if (fxIdx >= 0) { outValue = controlFx_[static_cast<std::size_t>(fxIdx)]; return true; }
    return controlEngine_.getParamByKey(key, outValue);
}

std::string Abdru220PluginEngine::serializeStateJson() const
{
    std::lock_guard<std::mutex> lk(controlMutex_);
    drainControlMidiMirrorLocked();
    std::string base = controlEngine_.serializeStateJson();
    std::ostringstream fx;
    fx.imbue(std::locale::classic());
    fx << ",\"fx\":[";
    for (int i = 0; i < 9; ++i) { if (i > 0) fx << ','; fx << controlFx_[static_cast<std::size_t>(i)]; }
    fx << "]}";
    const auto pos = base.rfind('}');
    return (pos != std::string::npos) ? base.substr(0, pos) + fx.str() : base;
}

bool Abdru220PluginEngine::deserializeStateJson(std::string_view j)
{
    bool engineOk = false;
    {
        std::lock_guard<std::mutex> lk(controlMutex_);
        drainControlMidiMirrorLocked();
        try
        {
            const auto v = choc::json::parse(j);
            if (v.isObject() && v.hasObjectMember("fx") && v["fx"].isArray() && v["fx"].size() >= 9u)
            {
                const auto& fx = v["fx"];
                for (std::uint32_t i = 0; i < 9u; ++i)
                {
                    const float x = static_cast<float>(fx[i].getWithDefault<double>(controlFx_[i]));
                    if (std::isfinite(x)) controlFx_[i] = x;
                }
            }
        }
        catch (...) {}
        engineOk = controlEngine_.deserializeStateJson(j);
        if (engineOk) publishSnapshotLocked();
    }
    const bool fallbackOk = engineOk || abd::plugin::deserializeEngineStateJson(*this, j);
    if (!engineOk && fallbackOk) { std::lock_guard<std::mutex> lk(controlMutex_); publishSnapshotLocked(); }
    return fallbackOk;
}

const abd::engines::EngineControlInputDescriptor* Abdru220PluginEngine::getControlInputDescriptors(std::size_t& n) const noexcept
{ return controlEngine_.getControlInputDescriptors(n); }
void Abdru220PluginEngine::setControlInputs(const float*, std::size_t) noexcept {}
void Abdru220PluginEngine::clearControlInputs() noexcept {}

void Abdru220PluginEngine::setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept
{
    bpmAtomic_.store(ctx.bpm, std::memory_order_relaxed);
    masterTuneAtomic_.store(ctx.masterTuneSemitones, std::memory_order_relaxed);
}

void Abdru220PluginEngine::setParamByIndex(std::uint32_t i, float v) noexcept
{ if (i < kParamCount) (void)setParamByKey(ABDRU220::Registry::kParameters[i].id, v); }

float Abdru220PluginEngine::getParamByIndex(std::uint32_t i) const noexcept
{ float v = 0.0f; return (i < kParamCount && getParamByKey(ABDRU220::Registry::kParameters[i].id, v)) ? v : 0.0f; }

} // namespace abd::u220::plugin

namespace abd::plugin
{
const PluginDescriptor& getPluginDescriptor()
{
    static const PluginDescriptor kDesc {
        "com.abdsynths.abdru220", "ABDRU220", "ABD Synths", "https://github.com/ABDSynths/ABDRU220", "0.1.0",
        "Roland U-220 / U-110 / CM-32P RS-PCM Sound Module", 0x55323230u, 1024, 768, true, true, 0u
    };
    return kDesc;
}
std::unique_ptr<IPluginEngine> createPluginEngine() { return std::make_unique<abd::u220::plugin::Abdru220PluginEngine>(); }
} // namespace abd::plugin
