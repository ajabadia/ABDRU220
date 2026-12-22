#include "U220PluginAdapter.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
#include <cmath>
#include <locale>
#include <memory>
#include <sstream>

namespace abd::u220::plugin
{

Abdru220PluginEngine::Abdru220PluginEngine()
{
    for (std::size_t i = 0; i < kParamCount; ++i)
    {
        const auto& s = ABDRU220::Registry::kParameters[i];
        std::uint32_t f = abd::plugin::kParamAutomatable;
        if (s.valueType == 3u) f |= abd::plugin::kParamBoolean; else if (s.isDiscrete) f |= abd::plugin::kParamStepped;
        descriptors_[i] = { s.index, s.id, s.name, s.group, s.minValue, s.maxValue, s.defaultValue, f };
    }
    engine_.attachVoicePool(&voicePool_, 0);
    engine_.attachWavePool(&wavePool_);
    engine_.configureAsU220();
    prepare(48000.0, 512);
    (void)bootstrapWorkspaceAndMountBank();
    (void)loadFactoryPresetLocked(0);
}

void Abdru220PluginEngine::prepare(double sampleRate, int maxBlockSize) noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    sampleRate_ = (sampleRate > 1000.0) ? sampleRate : 48000.0;
    voicePool_.prepare(sampleRate_);
    engine_.prepare(sampleRate_, maxBlockSize);
    dac32k_.prepare(sampleRate_, 32000.0, 14200.0);
    chorus_.prepare(sampleRate_);
    reverb_.prepare(sampleRate_);
    probe_.prepare(sampleRate_);
    applyFxParamsLocked();
}

void Abdru220PluginEngine::reset() noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    engine_.reset(); dac32k_.reset(); chorus_.reset(); reverb_.reset(); probe_.reset();
    liveTransport_ = {}; activeVoices_.store(0, std::memory_order_relaxed);
    peakL_.store(0.0f, std::memory_order_relaxed); peakR_.store(0.0f, std::memory_order_relaxed);
}

void Abdru220PluginEngine::applyFxParamsLocked() noexcept
{
    chorus_.setParameters(static_cast<int>(std::clamp(fxChorusMode_, 0.0f, 7.0f)), fxChorusRate_, fxChorusDepth_, 0.25f, fxChorusOn_ >= 0.5f ? fxChorusMix_ : 0.0f);
    reverb_.setParameters(static_cast<int>(std::clamp(fxRevProg_, 0.0f, 7.0f)), 80, fxRevOn_ >= 0.5f ? static_cast<int>(std::clamp(fxRevMix_, 0.0f, 1.0f) * 100.0f) : 0);
    dac32k_.setEnabled(dac32kOn_ >= 0.5f);
}

std::uint32_t Abdru220PluginEngine::getTailSamples() const noexcept
{
    const double sec = (fxRevOn_ >= 0.5f && fxRevMix_ > 0.001f) ? 4.5 : 0.5;
    return static_cast<std::uint32_t>(std::lround(sampleRate_ * sec));
}

bool Abdru220PluginEngine::loadFactoryPresetLocked(int index) noexcept
{
    if (index < 0 || index >= engine_.getFactoryPresetCount()) return false;
    currentPreset_ = index;
    return engine_.loadFactoryPreset(index);
}

bool Abdru220PluginEngine::loadFactoryPreset(int index) noexcept
{ std::lock_guard<std::mutex> lk(engineMutex_); return loadFactoryPresetLocked(index); }

bool Abdru220PluginEngine::setParamByKey(std::string_view key, float value) noexcept
{
    if (!std::isfinite(value)) return false;
    std::lock_guard<std::mutex> lk(engineMutex_);
    if (key == "chorus.enabled") { fxChorusOn_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.mode")    { fxChorusMode_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.rate")    { fxChorusRate_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.depth")   { fxChorusDepth_ = value; applyFxParamsLocked(); return true; }
    if (key == "chorus.mix")     { fxChorusMix_ = value; applyFxParamsLocked(); return true; }
    if (key == "reverb.enabled") { fxRevOn_ = value; applyFxParamsLocked(); return true; }
    if (key == "reverb.program") { fxRevProg_ = value; applyFxParamsLocked(); return true; }
    if (key == "reverb.mix")     { fxRevMix_ = value; applyFxParamsLocked(); return true; }
    if (key == "dac32k.enabled") { dac32kOn_ = value; applyFxParamsLocked(); return true; }
    return engine_.setParamByKey(key, value);
}

bool Abdru220PluginEngine::getParamByKey(std::string_view key, float& outValue) const noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    if (key == "chorus.enabled") { outValue = fxChorusOn_; return true; }
    if (key == "chorus.mode")    { outValue = fxChorusMode_; return true; }
    if (key == "chorus.rate")    { outValue = fxChorusRate_; return true; }
    if (key == "chorus.depth")   { outValue = fxChorusDepth_; return true; }
    if (key == "chorus.mix")     { outValue = fxChorusMix_; return true; }
    if (key == "reverb.enabled") { outValue = fxRevOn_; return true; }
    if (key == "reverb.program") { outValue = fxRevProg_; return true; }
    if (key == "reverb.mix")     { outValue = fxRevMix_; return true; }
    if (key == "dac32k.enabled") { outValue = dac32kOn_; return true; }
    return engine_.getParamByKey(key, outValue);
}

std::string Abdru220PluginEngine::serializeStateJson() const
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    std::string base = engine_.serializeStateJson();
    std::ostringstream fx;
    fx.imbue(std::locale::classic());
    fx << ",\"fx\":[" << fxChorusOn_ << ',' << fxChorusMode_ << ',' << fxChorusRate_ << ','
       << fxChorusDepth_ << ',' << fxChorusMix_ << ',' << fxRevOn_ << ',' << fxRevProg_ << ','
       << fxRevMix_ << ',' << dac32kOn_ << "]}";
    const auto pos = base.rfind('}');
    if (pos != std::string::npos) return base.substr(0, pos) + fx.str();
    return base;
}

bool Abdru220PluginEngine::deserializeStateJson(std::string_view j)
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    try
    {
        const auto v = choc::json::parse(j);
        if (v.isObject() && v.hasObjectMember("fx") && v["fx"].isArray() && v["fx"].size() >= 9u)
        {
            const auto& fx = v["fx"];
            auto numAt = [&](std::uint32_t i, float fb) {
                const float x = static_cast<float>(fx[i].getWithDefault<double>(fb));
                return std::isfinite(x) ? x : fb;
            };
            fxChorusOn_ = numAt(0, fxChorusOn_); fxChorusMode_ = numAt(1, fxChorusMode_);
            fxChorusRate_ = numAt(2, fxChorusRate_); fxChorusDepth_ = numAt(3, fxChorusDepth_);
            fxChorusMix_ = numAt(4, fxChorusMix_); fxRevOn_ = numAt(5, fxRevOn_);
            fxRevProg_ = numAt(6, fxRevProg_); fxRevMix_ = numAt(7, fxRevMix_);
            dac32kOn_ = numAt(8, dac32kOn_);
            applyFxParamsLocked();
        }
    }
    catch (...) {}
    return engine_.deserializeStateJson(j);
}
const abd::engines::EngineControlInputDescriptor* Abdru220PluginEngine::getControlInputDescriptors(std::size_t& n) const noexcept { return engine_.getControlInputDescriptors(n); }
void Abdru220PluginEngine::setControlInputs(const float* v, std::size_t n) noexcept { std::lock_guard<std::mutex> lk(engineMutex_); engine_.setControlInputs(v, n); }
void Abdru220PluginEngine::clearControlInputs() noexcept { std::lock_guard<std::mutex> lk(engineMutex_); engine_.clearControlInputs(); }
void Abdru220PluginEngine::setTransportContext(const abd::engines::EngineTransportContext& ctx) noexcept
{
    std::lock_guard<std::mutex> lk(engineMutex_);
    auto eff = ctx;
    if (std::abs(ctx.pitchBendSemitones) < 1e-4f && std::abs(liveTransport_.pitchBendSemitones) > 1e-4f) eff.pitchBendSemitones = liveTransport_.pitchBendSemitones;
    engine_.setTransportContext(eff);
}

void Abdru220PluginEngine::setParamByIndex(std::uint32_t i, float v) noexcept { if (i < kParamCount) (void)setParamByKey(ABDRU220::Registry::kParameters[i].id, v); }
float Abdru220PluginEngine::getParamByIndex(std::uint32_t i) const noexcept { float v = 0.0f; return (i < kParamCount && getParamByKey(ABDRU220::Registry::kParameters[i].id, v)) ? v : 0.0f; }

} // namespace abd::u220::plugin

namespace abd::plugin
{
const PluginDescriptor& getPluginDescriptor()
{
    static const PluginDescriptor kDesc {
        "com.abdsynths.abdru220", "ABDRU220", "ABD Synths", "https://github.com/ajabadia/ABDRU220", "0.1.0",
        "Roland U-220 / U-110 / CM-32P RS-PCM Sound Module", 0x55323230u, 1024, 768, true, true, 0u
    };
    return kDesc;
}
std::unique_ptr<IPluginEngine> createPluginEngine() { return std::make_unique<abd::u220::plugin::Abdru220PluginEngine>(); }
} // namespace abd::plugin
