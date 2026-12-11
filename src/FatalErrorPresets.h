// Fatal Error factory presets (VST2 programs; the MPC preset selector and the CLAP port use the same list).
// Parameter order: 0 Output dB, 1 Effect, 2 Mode (0 Single / 1 Link), 3 Mix %, 4..19 per-effect amounts % (Link).
#pragma once
#include <initializer_list>
#include <utility>
#include <vector>

namespace fe_presets
{
enum Fx { SoftClip, HardClip, Tube, Tape, Fuzz, Fold, Rectify, Bitcrush, Downsample, Purr808, Crunch, Destroy, DemonVox,
          StutterDrive, RadioFry, BlownSpeaker };

struct Preset
{
    const char* name;
    std::vector<float> values;
};

// One effect at Mix (its Link amount set to the same, so switching to Link keeps the sound).
inline Preset single(const char* name, Fx fx, float mix, float outDb = 0.0f)
{
    std::vector<float> v(20, 0.0f);
    v[0] = outDb; v[1] = (float)fx; v[2] = 0; v[3] = mix; v[4 + fx] = mix;
    return { name, v };
}

// A Link chain: every listed effect runs at its amount, in tile order (01 -> 16).
inline Preset chain(const char* name, std::initializer_list<std::pair<Fx, float>> fx, float outDb = 0.0f)
{
    std::vector<float> v(20, 0.0f);
    v[0] = outDb; v[2] = 1; v[3] = 50;
    bool first = true;
    for (auto& f : fx)
    {
        v[4 + f.first] = f.second;
        if (first) { v[1] = (float)f.first; first = false; }
    }
    return { name, v };
}

inline std::vector<Preset> all()
{
    return {
        // ---- the defaults first: program 0 is what a fresh instance sounds like
        single("Init", SoftClip, 50),
        // ---- single effects
        single("Gentle Glue", SoftClip, 30),
        single("Brickwall Clip", HardClip, 60),
        single("Warm Tube", Tube, 35),
        single("Tube Push", Tube, 65),
        single("Cassette Warmth", Tape, 45),
        single("Fuzz Lead", Fuzz, 70),
        single("Metal Fold", Fold, 55),
        single("Octave Grit", Rectify, 40),
        single("12-Bit Sampler", Bitcrush, 45),
        single("Aliasing Crunch", Downsample, 40),
        single("Small Speaker 808", Purr808, 60),
        single("808 Growl", Purr808, 90),
        single("Drum Smash", Crunch, 60),
        single("Total Destruction", Destroy, 80),
        single("Demon Double", DemonVox, 55),
        single("Bar-End Stutter", StutterDrive, 65),
        single("AM Radio", RadioFry, 60),
        single("Blown Car Speaker", BlownSpeaker, 70),
        // ---- Link chains
        chain("Hyperpop Vocal Fry", { { HardClip, 45 }, { Fold, 20 }, { Bitcrush, 35 } }),
        chain("Digicore Blown 808", { { HardClip, 40 }, { Purr808, 70 }, { BlownSpeaker, 30 } }),
        chain("PlugnB Warm Keys", { { Tube, 25 }, { Tape, 40 } }),
        chain("Future R&B Velvet", { { SoftClip, 25 }, { Tube, 20 }, { Tape, 30 } }),
        chain("K-pop Punch Drums", { { SoftClip, 30 }, { Crunch, 50 } }),
        chain("Slushwave Tape Rot", { { Tape, 60 }, { Bitcrush, 20 }, { Downsample, 25 } }),
        chain("Chiptune Crush", { { HardClip, 20 }, { Bitcrush, 70 }, { Downsample, 50 } }),
        chain("Game Boy Lead", { { Fold, 15 }, { Bitcrush, 55 }, { Downsample, 35 } }),
        chain("Rage Synth Fuzz", { { HardClip, 25 }, { Fuzz, 50 }, { Fold, 30 } }),
        chain("Lo-fi Phone Vocal", { { Tape, 20 }, { RadioFry, 50 } }),
        chain("Demon Hook", { { Fuzz, 25 }, { DemonVox, 45 } }),
        chain("Glitch Riot", { { Bitcrush, 40 }, { Destroy, 20 }, { StutterDrive, 50 } }),
        chain("Speaker Blowout Bass", { { Rectify, 25 }, { Purr808, 50 }, { BlownSpeaker, 45 } }),
    };
}
}  // namespace fe_presets
