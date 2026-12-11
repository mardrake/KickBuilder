// Sync of engine FX module values -> automatable parameters.
#include "KickBuilderProcessor.h"

void KickBuilderProcessor::syncFxModuleToParameters(int moduleIndex) {
    if (!vts_ || moduleIndex < 0 || moduleIndex >= kb::kFxCount) return;
    const auto& mod = engine_.params().modules[moduleIndex];
    auto set = [this](const juce::String& id, float v) {
        // The engine works with plain values, the host with normalised ones.
        if (auto* p = vts_->getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    switch ((kb::FxType) moduleIndex) {
        case kb::FxType::Distortion:
            set("dist_mode", (float) mod.dist.mode);
            set("dist_drive", mod.dist.drive);
            set("dist_asym", mod.dist.asym);
            set("dist_bias", mod.dist.bias);
            set("dist_ceil", mod.dist.ceilingDb);
            break;
        case kb::FxType::Equalizer:
            set("eq_bands", (float) mod.eq.numBands);
            for (int b = 0; b < 8; ++b) {
                set("eq" + juce::String(b) + "_type", (float) mod.eq.bands[b].type);
                set("eq" + juce::String(b) + "_freq", mod.eq.bands[b].freq);
                set("eq" + juce::String(b) + "_gain", mod.eq.bands[b].gain);
                set("eq" + juce::String(b) + "_q", mod.eq.bands[b].q);
            }
            break;
        case kb::FxType::MidSideEq:
            set("ms_bands", (float) mod.msEq.numBands);
            for (int b = 0; b < 4; ++b) {
                set("ms" + juce::String(b) + "_type", (float) mod.msEq.bands[b].type);
                set("ms" + juce::String(b) + "_freq", mod.msEq.bands[b].freq);
                set("ms" + juce::String(b) + "_gain", mod.msEq.bands[b].gain);
                set("ms" + juce::String(b) + "_q", mod.msEq.bands[b].q);
            }
            break;
        case kb::FxType::KickShaper:
            set("sh_boost", mod.shaper.subBoostDb);
            set("sh_boostfreq", mod.shaper.subBoostFreq);
            set("sh_mono", mod.shaper.monoBelow);
            set("sh_monoamt", mod.shaper.monoAmount);
            set("sh_clip", mod.shaper.clip);
            break;
        case kb::FxType::TransientShaper:
            set("tr_attack", mod.transient.attack);
            set("tr_hold", mod.transient.hold);
            set("tr_decay", mod.transient.decay);
            set("tr_amount", mod.transient.amount);
            break;
        case kb::FxType::Finalizer:
            set("fin_drive", mod.finalizer.drive);
            set("fin_low", mod.finalizer.lowShelfDb);
            set("fin_lowfreq", mod.finalizer.lowShelfFreq);
            set("fin_high", mod.finalizer.highShelfDb);
            set("fin_highfreq", mod.finalizer.highShelfFreq);
            set("fin_hp", mod.finalizer.hpFreq);
            set("fin_gain", mod.finalizer.gainDb);
            set("fin_width", mod.finalizer.width);
            break;
        case kb::FxType::Multiband:
            set("mb_low", mod.multiband.xoverLow);
            set("mb_high", mod.multiband.xoverHigh);
            set("mb_depthup", mod.multiband.depthUp);
            set("mb_timeup", mod.multiband.timeUp);
            set("mb_depthdown", mod.multiband.depthDown);
            set("mb_timedown", mod.multiband.timeDown);
            for (int b = 0; b < 3; ++b) {
                set("mb_up" + juce::String(b), mod.multiband.upGain[b]);
                set("mb_down" + juce::String(b), mod.multiband.downGain[b]);
            }
            break;
        case kb::FxType::Filters:
            set("flt_type", (float) mod.filter.type);
            set("flt_freq", mod.filter.freq);
            set("flt_q", mod.filter.q);
            set("flt_slope", (float) (mod.filter.slope - 1));
            set("flt_lfo", mod.filter.lfoRate);
            set("flt_invert", mod.filter.invert ? 1.f : 0.f);
            break;
        case kb::FxType::Convolver:
            set("cv_ir", (float) mod.convolver.irIndex);
            set("cv_mix", mod.convolver.mix);
            set("cv_env", mod.convolver.envAmount);
            set("cv_decay", mod.convolver.decay);
            set("cv_pre", mod.convolver.preDelayMs);
            break;
        default: break;
    }
}
