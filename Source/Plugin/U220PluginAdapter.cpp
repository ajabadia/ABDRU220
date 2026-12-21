#include "U220PluginAdapter.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
#include <cmath>
#include <locale>
#include <memory>
#include <sstream>

namespace abd::u220::plugin
{

const std::array<ParamSpec, Abdru220PluginEngine::kParamCount> Abdru220PluginEngine::kSpecs {{
    {  0u, "level",            "Master Level",    "Master",    0.0f,  1.5f,   0.88f, false, false },
    {  1u, "pan",              "Master Pan",      "Master",   -1.0f,  1.0f,   0.0f,  false, false },
    {  2u, "p1.level",         "P1 Level",        "Partials",  0.0f,  1.5f,   0.92f, false, false },
    {  3u, "p1.cutoffHz",      "P1 Cutoff",       "Filter",   40.0f, 18000.f, 16000.f, false, false },
    {  4u, "p1.resonance",     "P1 Resonance",    "Filter",    0.0f,  0.95f,  0.08f, false, false },
    {  5u, "p1.coarse",        "P1 Coarse",       "Partials", -24.f,  24.0f,  0.0f,  true,  false },
    {  6u, "p1.fine",          "P1 Fine",         "Partials", -50.f,  50.0f,  0.0f,  false, false },
    {  7u, "p1.ampAttackMs",   "P1 Attack",       "Envelopes", 0.5f, 4000.f,  2.0f,  false, false },
    {  8u, "p1.ampDecayMs",    "P1 Decay",        "Envelopes", 5.0f, 6000.f, 120.0f, false, false },
    {  9u, "p1.ampSustain",    "P1 Sustain",      "Envelopes", 0.0f,  1.0f,   0.72f, false, false },
    { 10u, "p1.ampReleaseMs",  "P1 Release",      "Envelopes", 5.0f, 8000.f, 260.0f, false, false },
    { 11u, "p2.enabled",       "P2 Active",       "Partials",  0.0f,  1.0f,   0.0f,  true,  true  },
    { 12u, "p2.level",         "P2 Level",        "Partials",  0.0f,  1.5f,   0.70f, false, false },
    { 13u, "p2.cutoffHz",      "P2 Cutoff",       "Filter",   40.0f, 18000.f, 12000.f, false, false },
    { 14u, "lfo1.rate",        "LFO Rate",        "LFO",       0.1f,  20.0f,  4.5f,  false, false },
    { 15u, "lfo1.depth",       "LFO Depth",       "LFO",       0.0f,  1.0f,   0.0f,  false, false },
    { 16u, "chorus.enabled",   "Chorus Power",    "Effects",   0.0f,  1.0f,   1.0f,  true,  true  },
    { 17u, "chorus.mode",      "Chorus Mode",     "Effects",   0.0f,  7.0f,   0.0f,  true,  false },
    { 18u, "chorus.rate",      "Chorus Rate",     "Effects",   0.0f,  1.0f,   0.35f, false, false },
    { 19u, "chorus.depth",     "Chorus Depth",    "Effects",   0.0f,  1.0f,   0.45f, false, false },
    { 20u, "chorus.mix",       "Chorus Mix",      "Effects",   0.0f,  1.0f,   0.25f, false, false },
    { 21u, "reverb.enabled",   "Reverb Power",    "Effects",   0.0f,  1.0f,   1.0f,  true,  true  },
    { 22u, "reverb.program",   "Reverb Program",  "Effects",   0.0f,  7.0f,   2.0f,  true,  false },
    { 23u, "reverb.mix",       "Reverb Mix",      "Effects",   0.0f,  1.0f,   0.28f, false, false },
    { 24u, "dac32k.enabled",   "DAC 32 kHz Mode", "Master",    0.0f,  1.0f,   1.0f,  true,  true  },
}};

Abdru220PluginEngine::Abdru220PluginEngine()
{
    for (std::size_t i = 0; i < kParamCount; ++i)
    {
        const auto& s = kSpecs[i];
        std::uint32_t f = abd::plugin::kParamAutomatable;
        if (s.flag) f |= abd::plugin::kParamBoolean; else if (s.step) f |= abd::plugin::kParamStepped;
        descriptors_[i] = { s.idx, s.id, s.name, s.grp, s.lo, s.hi, s.def, f };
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

void Abdru220PluginEngine::setParamByIndex(std::uint32_t i, float v) noexcept { if (i < kParamCount) (void)setParamByKey(kSpecs[i].id, v); }
float Abdru220PluginEngine::getParamByIndex(std::uint32_t i) const noexcept { float v = 0.0f; return (i < kParamCount && getParamByKey(kSpecs[i].id, v)) ? v : 0.0f; }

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
