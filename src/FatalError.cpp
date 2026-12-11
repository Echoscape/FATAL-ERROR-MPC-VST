// Fatal Error - 16 one-knob distortions, from gentle clipping to total destruction. By ECHOSCAPE.
// SPDX-License-Identifier: MIT
//
// The knob raises drive and mix together. Each effect's output is loudness-matched to its input
// (slow auto-gain), so turning it up adds dirt, not just volume.
// Effects: Soft Clip, Hard Clip, Tube, Tape, Fuzz, Fold, Rectify, Bitcrush, Downsample, 808 Purr,
//          Crunch, Destroy, Demon Vox, Stutter Drive, Radio Fry, Blown Speaker.
#include "FxGrid.h"
#include "FatalErrorPresets.h"

using namespace fx;

namespace fatal {
const char* const kNames[16] = { "Soft Clip", "Hard Clip", "Tube", "Tape", "Fuzz", "Fold", "Rectify", "Bitcrush",
                                 "Downsample", "808 Purr", "Crunch", "Destroy", "Demon Vox", "Stutter Drive", "Radio Fry", "Blown Speaker" };
enum { kSoft, kHard, kTube, kTape, kFuzz, kFold, kRect, kCrush, kDown, kPurr, kCrunch, kDestroy, kDemon, kStutter, kRadio, kBlown };

struct Slot   // per-effect state shared by most distortions
{
    StereoBiquad pre, post, extra; OnePole dcL, dcR; EnvFollower inE, wetE; Decimator dec; Crossover x;
    float ag = 1.0f; int lastQ = -1;
    void reset() { pre.reset(); post.reset(); extra.reset(); dcL.reset(); dcR.reset(); inE.reset(); wetE.reset(); dec.reset(); x.reset(); ag = 1.0f; lastQ = -1; }
};
} // namespace fatal
using namespace fatal;

class FatalError : public FxGrid
{
public:
    static mpc::PluginInfo info()
    {
        mpc::PluginInfo i; i.name = "Fatal Error"; i.vendor = "ECHOSCAPE";
        i.uniqueId = MPC_FOURCC('E', '3', '8', 'g'); i.version = 1200; i.isInstrument = false;
        i.numInputs = 2; i.numOutputs = 2; i.tailSamples = (int)(kSR * 0.2f);
        return i;
    }
    FatalError() : FxGrid(info(), kNames)
    {
        for (const auto& p : fe_presets::all()) addProgram(p.name, p.values);
    }

protected:
    void fxPrepare() override
    {
        demon_.prepare(55.0f);
        for (int k = 0; k < 16; ++k) fxReset(k);
    }
    void fxReset(int k) override
    {
        Slot& s = s_[k]; s.reset();
        s.dcL.setHz(12.0f); s.dcR.setHz(12.0f);
        s.inE.setMs(30.0f, 400.0f); s.wetE.setMs(30.0f, 400.0f);
        if (k == kPurr) s.x.set(180.0f);
        if (k == kDemon) demon_.reset();
        if (k == kStutter) stG_ = 1.0f;
    }
    float fxTail(int k) override { return k == kDemon ? 0.12f : 0.05f; }

    void fxRun(int k, float* L, float* R, const float* a, int n) override
    {
        Slot& s = s_[k];
        const int q = (int)(a[n - 1] * 40.0f);
        if (q != s.lastQ) { s.lastQ = q; setupFilters(k, s, q / 40.0f); }
        for (int i = 0; i < n; ++i)
        {
            const float x = L[i], y = R[i], am = a[i];
            float wl = x, wr = y;
            shape(k, s, am, wl, wr, i);
            // loudness match (wet follows the input's level)
            const float ie = s.inE.run(0.5f * (std::fabs(x) + std::fabs(y))) + 1e-5f;
            const float we = s.wetE.run(0.5f * (std::fabs(wl) + std::fabs(wr))) + 1e-5f;
            const float want = clampf(ie / we * 0.92f, 0.08f, 4.0f);
            s.ag += 0.0015f * (want - s.ag);
            wl *= s.ag; wr *= s.ag;
            const float m = std::min(1.0f, am * 2.0f);
            L[i] = lerp(x, wl, m); R[i] = lerp(y, wr, m);
        }
    }

private:
    void setupFilters(int k, Slot& s, float t)
    {
        switch (k)
        {
        case kTube: s.pre.l.peak(900.0f, 0.7f, 3.0f * t); s.pre.copy(); s.post.l.lowPass(9000.0f, 0.6f); s.post.copy(); break;
        case kTape: s.post.l.lowPass(12000.0f - 5000.0f * t, 0.6f); s.post.copy(); s.pre.l.lowShelf(100.0f, 2.0f * t); s.pre.copy(); break;
        case kFuzz: s.post.l.lowPass(3800.0f, 0.8f); s.post.copy(); s.pre.l.highPass(90.0f); s.pre.copy(); break;
        case kFold: s.post.l.lowPass(9000.0f); s.post.copy(); break;
        case kCrush: case kDown: s.post.l.lowPass(14000.0f - 6000.0f * t); s.post.copy(); break;
        case kPurr: s.post.l.lowPass(900.0f + 1500.0f * t, 0.8f); s.post.copy(); break;
        case kCrunch: s.pre.l.highPass(140.0f); s.pre.copy(); s.post.l.lowPass(7500.0f); s.post.copy(); break;
        case kDestroy: s.post.l.lowPass(6500.0f, 0.9f); s.post.copy(); break;
        case kDemon: s.post.l.lowPass(3500.0f, 0.8f); s.post.copy(); s.pre.l.highPass(60.0f); s.pre.copy(); break;
        case kStutter: s.post.l.lowPass(8000.0f); s.post.copy(); break;
        case kRadio: s.pre.l.bandPass(1500.0f, 0.75f); s.pre.copy(); s.post.l.highPass(500.0f); s.post.copy(); break;
        case kBlown: s.pre.l.peak(110.0f, 2.5f, 8.0f * t); s.pre.copy(); s.post.l.lowPass(4500.0f, 1.2f); s.post.copy(); s.extra.l.highPass(70.0f); s.extra.copy(); break;
        default: break;
        }
    }

    inline void dc(Slot& s, float& l, float& r) { l -= s.dcL.run(l); r -= s.dcR.run(r); }

    void shape(int k, Slot& s, float am, float& l, float& r, int i)
    {
        switch (k)
        {
        case kSoft: { const float d = dbToGainF(22.0f * am); l = mpc::dsp::softClip(l * d); r = mpc::dsp::softClip(r * d); break; }
        case kHard: { const float d = dbToGainF(26.0f * am); l = hardClip(l * d, 0.5f); r = hardClip(r * d, 0.5f); break; }
        case kTube:
        {
            const float d = dbToGainF(20.0f * am); s.pre.run(l, r);
            l = satAsym(l * d + 0.1f * am); r = satAsym(r * d + 0.1f * am); dc(s, l, r); s.post.run(l, r); break;
        }
        case kTape:
        {
            const float d = dbToGainF(14.0f * am); s.pre.run(l, r);
            l = fastTanh(l * d); r = fastTanh(r * d); s.post.run(l, r); break;
        }
        case kFuzz:
        {
            const float d = dbToGainF(40.0f * am); s.pre.run(l, r);
            float fl = fastTanh(l * d), fr = fastTanh(r * d);
            fl = hardClip(fl * 1.6f + 0.2f * std::fabs(fl), 1.0f); fr = hardClip(fr * 1.6f + 0.2f * std::fabs(fr), 1.0f);
            l = fl; r = fr; dc(s, l, r); s.post.run(l, r); break;
        }
        case kFold: { const float d = 1.0f + 7.0f * am; l = fold(l * d); r = fold(r * d); s.post.run(l, r); break; }
        case kRect:
        {
            const float al = std::fabs(l), ar = std::fabs(r);
            l = lerp(l, al * 1.4f, am); r = lerp(r, ar * 1.4f, am); dc(s, l, r); break;
        }
        case kCrush:
        {
            const float lv = fastExp2(12.0f - 9.0f * am); l = quantize(l, lv); r = quantize(r, lv); s.post.run(l, r); break;
        }
        case kDown: { s.dec.run(l, r, 1.0f + 39.0f * am * am); s.post.run(l, r); break; }
        case kPurr:
        {
            const float d = dbToGainF(24.0f * am);
            float lo, hi; s.x.run(0.5f * (l + r), lo, hi); (void)hi;
            // only the low band is driven: harmonics make an 808 audible on small speakers
            float dl = fastTanh(lo * d) * 0.8f + 0.15f * std::fabs(fastTanh(lo * d));
            float dr = dl; s.post.run(dl, dr);
            const float hl = l - lo, hr = r - lo;
            l = hl + dl; r = hr + dr; dc(s, l, r); break;
        }
        case kCrunch:
        {
            float pl = l, pr = r; s.pre.run(pl, pr);
            pl = hardClip(pl * 25.0f, 0.4f); pr = hardClip(pr * 25.0f, 0.4f); s.post.run(pl, pr);
            l = l + pl * 0.9f * am; r = r + pr * 0.9f * am; break;
        }
        case kDestroy:
        {
            const float d = dbToGainF(30.0f * am);
            l = fold(fastTanh(l * d) * (1.0f + 2.0f * am)); r = fold(fastTanh(r * d) * (1.0f + 2.0f * am));
            const float lv = fastExp2(9.0f - 5.0f * am); l = quantize(l, lv); r = quantize(r, lv);
            s.dec.run(l, r, 1.0f + 6.0f * am); s.post.run(l, r); break;
        }
        case kDemon:
        {
            float dl, dr; demon_.run(l, r, 0.5f, dl, dr);
            float hl = dl, hr = dr; s.pre.run(hl, hr);
            const float d = 2.0f + 8.0f * am;
            hl = fastTanh(hl * d); hr = fastTanh(hr * d); s.post.run(hl, hr);
            l = l * (1.0f - 0.5f * am) + hl * 0.9f; r = r * (1.0f - 0.5f * am) + hr * 0.9f; break;
        }
        case kStutter:
        {
            const float d = dbToGainF(26.0f * am);
            l = fastTanh(l * d); r = fastTanh(r * d); s.post.run(l, r);
            const double b = beatAt(i) * 8.0;   // 1/32 notes
            const int st = (int)std::floor(b) & 31;
            const bool open = (st & 1) == 0 || st >= 24;   // choppy, then straight at the end of the bar
            stG_ += ((open ? 1.0f : 0.0f) - stG_) * 0.05f;
            l *= stG_; r *= stG_; break;
        }
        case kRadio:
        {
            float m = 0.5f * (l + r);
            m = s.pre.l.run(m);
            m = hardClip(m * (4.0f + 20.0f * am), 0.6f); m = s.post.l.run(m);
            m += rng_.bi() * 0.01f * am;
            l = r = m; break;
        }
        case kBlown:
        {
            s.extra.run(l, r); s.pre.run(l, r);
            const float d = dbToGainF(18.0f * am);
            // asymmetric clipping plus crossover "rattle"
            auto blow = [&](float v) { v *= d; v = v > 0.0f ? hardClip(v, 0.7f) : fastTanh(v * 0.7f); return v - 0.08f * am * ((v > 0.0f) - (v < 0.0f)); };
            l = blow(l); r = blow(r); dc(s, l, r); s.post.run(l, r); break;
        }
        }
    }

    Slot s_[16];
    PitchShifter demon_;
    Rng rng_;
    float stG_ = 1.0f;
};

MPC_PLUGIN_ENTRY(FatalError)
