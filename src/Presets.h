#pragma once

#include "ParamTable.h"
#include <vector>

// VALV: ljudbiblioteket. Sex grupper. Varje ljud är ändringar från grundläget.
// Volymen (VOL) är uppmätt med tools/ValvTest så att alla låter ungefär lika starkt.
namespace valv
{
struct Preset
{
    juce::String group, name;
    std::vector<std::pair<P, float>> values;
};

inline const juce::StringArray& presetGroups()
{
    static const juce::StringArray g { "BAS", "ACID", "STAB", "SYNTH", "YTA", "DJUP" };
    return g;
}

inline juce::String groupInfo (const juce::String& group)
{
    if (group == "BAS")   return juce::String::fromUTF8 ("Tunga, rullande basar");
    if (group == "ACID")  return juce::String::fromUTF8 ("303-syra med glid och accent");
    if (group == "STAB")  return juce::String::fromUTF8 ("Korta ackord, dub och Detroit");
    if (group == "SYNTH") return juce::String::fromUTF8 ("Leads, hoovers och signaler");
    if (group == "YTA")   return juce::String::fromUTF8 ("Mattor och långa ytor");
    if (group == "DJUP")  return juce::String::fromUTF8 ("Udda, feta och djupa ljud");
    return {};
}

// Uppmätta volymer (dB), samma ordning som listan nedan. Fylls i av tools/ValvTest.
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t {
        // VALV_TRIMS_BEGIN
        -4.8f, // Armerad Sub
        1.8f, // Betongbas
        4.3f, // Våt Rulle
        -3.3f, // Stålplåt
        -3.5f, // Reese 94
        -9.5f, // Dub Kaj
        2.2f, // Gummiband
        0.5f, // Kolvslag
        -4.6f, // Grusbas
        1.9f, // Mörkt Djup
        -2.7f, // Pulsbas
        1.1f, // Kvintbas
        -1.9f, // Tunnelbana
        0.9f, // Hamnkran
        2.4f, // Silverlåda
        -0.7f, // Sur Diesel
        1.9f, // Fuktfläck
        0.1f, // Rostig 303
        -1.6f, // Klorgas
        -3.0f, // Syrabad
        -2.1f, // Natrium
        -0.3f, // Tunn Plåt
        2.2f, // Kokande
        1.5f, // Mjölksyra
        -1.7f, // Oxid
        -3.9f, // Smält Bly
        2.1f, // Vindlande
        2.2f, // Ättika
        -2.4f, // Dubstab Kaj 4
        3.3f, // Chicago Kran
        7.6f, // Minus Kyla
        5.3f, // Kvintstab
        -2.1f, // Ångstab
        1.2f, // Detroit Svets
        1.9f, // Rostkord
        -1.0f, // Hamnstab
        3.0f, // Plåtkord
        -2.5f, // Ekokammare
        8.0f, // Kort Ånga
        -0.6f, // Källarklubb
        -10.5f, // Hoover 92
        0.5f, // Svetslåga
        2.1f, // Signal
        -3.6f, // Sirenen
        -3.1f, // Lysrör
        2.6f, // Morse
        2.4f, // Radar
        -2.6f, // Kylmaskin
        -1.1f, // Ångvissla
        -4.8f, // Transistor
        -3.8f, // Neonskylt
        4.3f, // Pendel
        -2.6f, // Tom Lagerhall
        -2.4f, // Dimma Över Kajen
        -1.6f, // Kall Betong
        -2.7f, // Nattskift
        1.9f, // Ånghall
        -5.1f, // Långt Eko
        -3.8f, // Hallklang
        -4.8f, // Froströk
        -3.6f, // Undervatten
        2.2f, // Gryning Docklands
        3.5f, // Bubblor
        -1.2f, // Wobbelbas
        -3.6f, // FM Klocka
        -2.1f, // Gruvgas
        -0.3f, // Metallvägg
        3.1f, // Kvicksilver
        10.4f, // Tryckluft
        -5.9f, // Djuphav
        -6.2f, // Elverk
        -0.6f, // Stämgaffel
        -5.6f, // Ångpanna
        -5.8f, // Svart Hål
        -2.5f, // Spökbas
        1.0f, // Skrotverk
        // VALV_TRIMS_END
    };
    return t;
}

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = []
    {
        std::vector<Preset> l;
        auto add = [&l] (const char* group, const char* name, std::vector<std::pair<P, float>> v)
        { l.push_back ({ juce::String::fromUTF8 (group), juce::String::fromUTF8 (name), std::move (v) }); };

        // Spelsätt: 0 Poly, 1 Mono, 2 Bunden. Filter: 0 Ladder 24, 1 Acid 18, 2 Mjuk 12.
        // LFO-form: 0 Sinus, 1 Triangel, 2 Fyrkant, 3 Slump. Taktdel: 3 = 1/2, 4 = 1/4, 5 = 1/8, 6 = 1/16, 8 = 1/8 T.
        // Eko-tid: 0 1/16, 1 1/8, 2 1/8 punkt, 3 1/4, 4 1/4 punkt, 7 3/16.

        //======================================================================  BAS
        add ("BAS", "Armerad Sub", { {Mode,1}, {OctA,-1}, {WaveA,0.9f}, {LevelB,0}, {Sub,0.6f}, {Cutoff,420}, {Reso,0.1f}, {FEnv,0.25f}, {FD,0.25f},
                                     {AD,0.5f}, {AS,0.9f}, {AR,0.1f}, {Drive,0.15f}, {Spread,0} });
        add ("BAS", "Betongbas",   { {Mode,1}, {OctA,-1}, {LevelB,0.5f}, {SemiB,-12}, {FineB,4}, {Sub,0.3f}, {Cutoff,300}, {Reso,0.35f}, {FEnv,0.55f},
                                     {FD,0.18f}, {AS,0.85f}, {AR,0.08f}, {FDrive,0.5f}, {Glide,0.03f}, {Spread,0} });
        add ("BAS", "Våt Rulle",   { {Mode,1}, {OctA,-1}, {LevelB,0.2f}, {Cutoff,260}, {Reso,0.45f}, {FEnv,0.6f}, {FD,0.12f}, {AD,0.16f}, {AS,0},
                                     {AR,0.08f}, {Drive,0.2f}, {EkoMix,0.14f}, {EkoDiv,0}, {EkoFb,0.25f}, {EkoTone,0.35f}, {Spread,0} });
        add ("BAS", "Stålplåt",    { {Mode,1}, {OctA,-1}, {WaveA,1}, {SkewA,0.4f}, {Fm,0.15f}, {LevelB,0.35f}, {Cutoff,700}, {Reso,0.3f}, {FEnv,0.35f},
                                     {FD,0.2f}, {Fold,0.2f}, {AS,0.8f}, {AR,0.08f}, {Spread,0} });
        add ("BAS", "Reese 94",    { {Mode,2}, {OctA,-1}, {LevelB,1}, {FineB,18}, {Sub,0.35f}, {Cutoff,900}, {Reso,0.2f}, {FEnv,0.1f}, {FD,0.4f},
                                     {LfoSync,0}, {LfoRate,0.3f}, {LfoCut,0.25f}, {Glide,0.06f}, {AS,1}, {AR,0.12f}, {Drive,0.25f}, {Spread,0} });
        add ("BAS", "Dub Kaj",     { {Mode,1}, {OctA,-1}, {WaveA,1}, {LevelB,0}, {Sub,0.7f}, {FMode,2}, {Cutoff,180}, {Reso,0.15f}, {FEnv,0.2f}, {FD,0.3f},
                                     {AD,0.6f}, {AS,0.6f}, {AR,0.2f}, {EkoMix,0.25f}, {EkoFb,0.45f}, {EkoTone,0.3f}, {EkoDiv,2}, {RumMix,0.1f}, {Spread,0} });
        add ("BAS", "Gummiband",   { {Mode,2}, {OctA,-1}, {FMode,1}, {LevelB,0.25f}, {Cutoff,350}, {Reso,0.55f}, {FEnv,0.5f}, {FD,0.22f}, {Glide,0.08f},
                                     {AS,0.9f}, {AR,0.06f}, {Accent,0.5f}, {Spread,0} });
        add ("BAS", "Kolvslag",    { {Mode,1}, {OctA,-1}, {LevelB,0.3f}, {SemiB,-12}, {Sub,0.4f}, {Cutoff,200}, {Reso,0.3f}, {FEnv,0.7f}, {FD,0.08f},
                                     {AA,0.001f}, {AD,0.22f}, {AS,0}, {AR,0.1f}, {Drive,0.35f}, {Spread,0} });
        add ("BAS", "Grusbas",     { {Mode,1}, {OctA,-1}, {Noise,0.15f}, {Fold,0.35f}, {LevelB,0.4f}, {FineB,-9}, {Cutoff,600}, {Reso,0.25f}, {FEnv,0.3f},
                                     {FD,0.25f}, {FDrive,0.6f}, {Drive,0.45f}, {AS,0.85f}, {AR,0.1f}, {Spread,0} });
        add ("BAS", "Mörkt Djup",  { {Mode,1}, {OctA,-2}, {WaveA,0.3f}, {Sub,0.5f}, {LevelB,0.3f}, {SemiB,12}, {Cutoff,220}, {FEnv,0.3f}, {FD,0.5f},
                                     {AS,0.9f}, {AR,0.2f}, {LfoCut,0.1f}, {LfoDiv,3}, {Spread,0} });
        add ("BAS", "Pulsbas",     { {Mode,1}, {OctA,-1}, {WaveA,1}, {SkewA,0.6f}, {LevelB,0}, {Sub,0.35f}, {Cutoff,800}, {Reso,0.2f}, {FEnv,0.3f},
                                     {FD,0.15f}, {AS,0.8f}, {AR,0.08f}, {Spread,0} });
        add ("BAS", "Kvintbas",    { {Mode,1}, {OctA,-1}, {LevelB,0.45f}, {SemiB,7}, {FineB,0}, {Cutoff,500}, {Reso,0.3f}, {FEnv,0.45f}, {FD,0.2f},
                                     {AS,0.75f}, {AR,0.1f}, {Spread,0} });
        add ("BAS", "Tunnelbana",  { {Mode,1}, {OctA,-1}, {Fm,0.35f}, {SemiB,12}, {LevelB,0.3f}, {WaveB,0.5f}, {Cutoff,900}, {Reso,0.2f}, {FEnv,0.3f},
                                     {FD,0.3f}, {Drive,0.25f}, {AS,0.8f}, {AR,0.1f}, {Spread,0} });
        add ("BAS", "Hamnkran",    { {Mode,2}, {OctA,-1}, {Glide,0.25f}, {LevelB,0.4f}, {FineB,9}, {Cutoff,600}, {Reso,0.35f}, {FEnv,0.3f}, {FD,0.3f},
                                     {LfoWave,1}, {LfoDiv,5}, {LfoCut,0.3f}, {AS,1}, {AR,0.12f}, {Spread,0} });

        //======================================================================  ACID
        auto acid = [] (std::vector<std::pair<P, float>> extra)
        {
            std::vector<std::pair<P, float>> v { {Mode,2}, {OctA,-1}, {FMode,1}, {LevelB,0}, {Sub,0.1f}, {FKey,0.4f}, {FS,0}, {AA,0.001f},
                                                 {AD,0.5f}, {AS,0.95f}, {AR,0.05f}, {Glide,0.06f}, {Spread,0}, {FR,0.08f} };
            v.insert (v.end(), extra.begin(), extra.end());
            return v;
        };
        add ("ACID", "Silverlåda", acid ({ {Cutoff,420}, {Reso,0.72f}, {FEnv,0.6f}, {FD,0.25f}, {Accent,0.7f}, {FDrive,0.35f} }));
        add ("ACID", "Sur Diesel", acid ({ {Cutoff,330}, {Reso,0.65f}, {FEnv,0.7f}, {FD,0.18f}, {Accent,0.6f}, {FDrive,0.6f}, {Drive,0.35f} }));
        add ("ACID", "Fuktfläck",  acid ({ {Cutoff,500}, {Reso,0.6f}, {FEnv,0.5f}, {FD,0.32f}, {Accent,0.5f}, {EkoMix,0.22f}, {EkoDiv,2}, {EkoFb,0.4f}, {EkoTone,0.4f} }));
        add ("ACID", "Rostig 303", acid ({ {Cutoff,380}, {Reso,0.8f}, {FEnv,0.65f}, {FD,0.2f}, {Accent,0.8f}, {FDrive,0.45f}, {Drive,0.25f} }));
        add ("ACID", "Klorgas",    acid ({ {Cutoff,700}, {Reso,0.7f}, {FEnv,0.45f}, {FD,0.15f}, {Accent,0.65f}, {Fold,0.2f}, {Drive,0.2f} }));
        add ("ACID", "Syrabad",    acid ({ {Cutoff,300}, {Reso,0.78f}, {FEnv,0.75f}, {FD,0.35f}, {Accent,0.7f}, {Glide,0.1f}, {RumMix,0.12f} }));
        add ("ACID", "Natrium",    acid ({ {WaveA,1}, {Cutoff,450}, {Reso,0.7f}, {FEnv,0.55f}, {FD,0.22f}, {Accent,0.6f}, {FDrive,0.3f} }));
        add ("ACID", "Tunn Plåt",  acid ({ {WaveA,1}, {SkewA,0.35f}, {Cutoff,600}, {Reso,0.62f}, {FEnv,0.4f}, {FD,0.12f}, {Accent,0.55f}, {AS,0.6f}, {AD,0.25f} }));
        add ("ACID", "Kokande",    acid ({ {Cutoff,350}, {Reso,0.75f}, {FEnv,0.6f}, {FD,0.28f}, {Accent,0.7f}, {LfoCut,0.25f}, {LfoDiv,6}, {LfoWave,3} }));
        add ("ACID", "Mjölksyra",  acid ({ {FMode,0}, {Cutoff,280}, {Reso,0.68f}, {FEnv,0.65f}, {FD,0.3f}, {Accent,0.6f}, {Sub,0.3f} }));
        add ("ACID", "Oxid",       acid ({ {Cutoff,400}, {Reso,0.74f}, {FEnv,0.55f}, {FD,0.2f}, {Accent,0.75f}, {FDrive,0.8f}, {Drive,0.5f}, {Noise,0.04f} }));
        add ("ACID", "Smält Bly",  acid ({ {Cutoff,320}, {Reso,0.66f}, {FEnv,0.6f}, {FD,0.25f}, {Accent,0.6f}, {Fold,0.45f}, {Drive,0.2f} }));
        add ("ACID", "Vindlande",  acid ({ {Cutoff,380}, {Reso,0.7f}, {FEnv,0.35f}, {FD,0.4f}, {Accent,0.5f}, {LfoCut,0.4f}, {LfoDiv,2}, {LfoWave,1}, {EkoMix,0.15f}, {EkoDiv,1} }));
        add ("ACID", "Ättika",     acid ({ {Cutoff,520}, {Reso,0.82f}, {FEnv,0.5f}, {FD,0.14f}, {Accent,0.8f}, {Glide,0.04f}, {FDrive,0.2f} }));

        //======================================================================  STAB
        auto stab = [] (std::vector<std::pair<P, float>> extra)
        {
            std::vector<std::pair<P, float>> v { {Mode,0}, {AA,0.001f}, {AD,0.3f}, {AS,0}, {AR,0.25f}, {FS,0}, {Spread,0.5f}, {Sub,0} };
            v.insert (v.end(), extra.begin(), extra.end());
            return v;
        };
        add ("STAB", "Dubstab Kaj 4", stab ({ {LevelB,0.5f}, {SemiB,7}, {Cutoff,700}, {Reso,0.3f}, {FEnv,0.45f}, {FD,0.18f}, {FMode,2},
                                             {EkoMix,0.35f}, {EkoDiv,2}, {EkoFb,0.5f}, {EkoTone,0.3f}, {RumMix,0.25f}, {RumSize,0.7f} }));
        add ("STAB", "Chicago Kran",  stab ({ {WaveA,1}, {LevelB,0.5f}, {WaveB,1}, {SemiB,12}, {Cutoff,1200}, {Reso,0.25f}, {FEnv,0.4f}, {FD,0.15f}, {AD,0.2f} }));
        add ("STAB", "Minus Kyla",    stab ({ {LevelB,0.4f}, {SemiB,3}, {Cutoff,1500}, {Reso,0.2f}, {FEnv,0.3f}, {FD,0.08f}, {AD,0.12f}, {AR,0.1f}, {EkoMix,0.2f}, {EkoDiv,7} }));
        add ("STAB", "Kvintstab",     stab ({ {LevelB,0.6f}, {SemiB,7}, {FineB,4}, {Cutoff,900}, {Reso,0.35f}, {FEnv,0.5f}, {FD,0.2f}, {Drive,0.15f} }));
        add ("STAB", "Ångstab",       stab ({ {LevelB,0.5f}, {SemiB,12}, {FineB,12}, {Noise,0.08f}, {Cutoff,800}, {Reso,0.3f}, {FEnv,0.55f}, {FD,0.25f}, {RumMix,0.3f} }));
        add ("STAB", "Detroit Svets",  stab ({ {WaveA,0.5f}, {LevelB,0.6f}, {SemiB,10}, {Cutoff,1100}, {Reso,0.35f}, {FEnv,0.4f}, {FD,0.25f}, {AD,0.35f},
                                             {EkoMix,0.2f}, {EkoDiv,1}, {RumMix,0.15f} }));
        add ("STAB", "Rostkord",      stab ({ {LevelB,0.5f}, {SemiB,5}, {Fold,0.3f}, {Cutoff,1000}, {Reso,0.3f}, {FEnv,0.35f}, {FD,0.2f}, {Drive,0.3f} }));
        add ("STAB", "Hamnstab",      stab ({ {LevelB,0.5f}, {SemiB,7}, {Cutoff,600}, {Reso,0.4f}, {FEnv,0.6f}, {FD,0.3f}, {AD,0.45f}, {AR,0.4f},
                                             {EkoMix,0.3f}, {EkoDiv,4}, {EkoFb,0.45f}, {EkoTone,0.25f}, {RumMix,0.2f} }));
        add ("STAB", "Plåtkord",      stab ({ {WaveA,1}, {SkewA,0.5f}, {LevelB,0.4f}, {WaveB,1}, {SemiB,3}, {Cutoff,1400}, {Reso,0.25f}, {FEnv,0.3f}, {FD,0.1f}, {AD,0.15f} }));
        add ("STAB", "Ekokammare",    stab ({ {LevelB,0.5f}, {SemiB,7}, {Cutoff,800}, {Reso,0.3f}, {FEnv,0.4f}, {FD,0.2f}, {FMode,2},
                                             {EkoMix,0.5f}, {EkoDiv,2}, {EkoFb,0.6f}, {EkoTone,0.2f}, {RumMix,0.35f}, {RumSize,0.8f} }));
        add ("STAB", "Kort Ånga",     stab ({ {LevelB,0.3f}, {SemiB,12}, {Noise,0.12f}, {Cutoff,2000}, {Reso,0.2f}, {FEnv,0.25f}, {FD,0.05f}, {AD,0.08f}, {AR,0.08f} }));
        add ("STAB", "Källarklubb",   stab ({ {LevelB,0.5f}, {SemiB,3}, {FineB,6}, {Cutoff,500}, {Reso,0.45f}, {FEnv,0.55f}, {FD,0.22f}, {FMode,1}, {Drive,0.2f}, {RumMix,0.2f} }));

        //======================================================================  SYNTH
        add ("SYNTH", "Hoover 92",   { {Mode,2}, {LevelB,1}, {SemiB,-12}, {FineB,22}, {Spread,0.9f}, {Cutoff,3000}, {Reso,0.15f}, {FEnv,0.1f}, {Glide,0.18f},
                                      {AS,1}, {AR,0.3f}, {LfoPitch,0.3f}, {LfoSync,0}, {LfoRate,5.5f}, {Drive,0.3f}, {RumMix,0.15f} });
        add ("SYNTH", "Svetslåga",   { {Mode,1}, {WaveA,0.2f}, {LevelB,0.5f}, {FineB,10}, {Cutoff,2200}, {Reso,0.35f}, {FEnv,0.3f}, {FD,0.3f}, {Glide,0.04f},
                                      {AS,0.8f}, {AR,0.2f}, {Drive,0.2f}, {EkoMix,0.2f}, {EkoDiv,2} });
        add ("SYNTH", "Signal",      { {Mode,0}, {WaveA,1}, {LevelB,0.3f}, {WaveB,1}, {SemiB,12}, {Cutoff,1800}, {Reso,0.2f}, {FEnv,0.35f}, {FD,0.15f},
                                      {AD,0.25f}, {AS,0}, {AR,0.2f}, {EkoMix,0.3f}, {EkoDiv,2}, {EkoFb,0.45f} });
        add ("SYNTH", "Sirenen",     { {Mode,1}, {WaveA,0.5f}, {LevelB,0}, {Cutoff,2500}, {Reso,0.2f}, {FEnv,0}, {AS,1}, {AR,0.4f},
                                      {LfoWave,1}, {LfoSync,0}, {LfoRate,0.4f}, {LfoPitch,5}, {RumMix,0.25f}, {EkoMix,0.2f} });
        add ("SYNTH", "Lysrör",      { {Mode,0}, {LevelB,0.6f}, {FineB,14}, {Spread,0.7f}, {Cutoff,1600}, {Reso,0.2f}, {FEnv,0.2f}, {FD,0.6f}, {FS,0.3f},
                                      {AA,0.01f}, {AS,0.7f}, {AR,0.4f}, {LfoAmp,0.25f}, {LfoDiv,6}, {LfoWave,2}, {RumMix,0.2f} });
        add ("SYNTH", "Morse",       { {Mode,0}, {WaveA,1}, {LevelB,0}, {Sub,0}, {Cutoff,2400}, {Reso,0.15f}, {FEnv,0.2f}, {FD,0.05f}, {AD,0.09f}, {AS,0},
                                      {AR,0.06f}, {EkoMix,0.35f}, {EkoDiv,7}, {EkoFb,0.5f}, {EkoTone,0.6f} });
        add ("SYNTH", "Radar",       { {Mode,0}, {LevelB,0.4f}, {SemiB,7}, {Cutoff,900}, {Reso,0.55f}, {FEnv,0.2f}, {FD,0.2f}, {AS,0.7f}, {AR,0.3f},
                                      {LfoWave,3}, {LfoDiv,6}, {LfoCut,0.45f}, {EkoMix,0.2f}, {EkoDiv,1} });
        add ("SYNTH", "Kylmaskin",   { {Mode,0}, {Fm,0.45f}, {LevelB,0.2f}, {SemiB,19}, {WaveB,0.5f}, {Cutoff,2600}, {Reso,0.15f}, {FEnv,0.25f}, {FD,0.25f},
                                      {AD,0.6f}, {AS,0.2f}, {AR,0.5f}, {RumMix,0.2f} });
        add ("SYNTH", "Ångvissla",   { {Mode,1}, {WaveA,0.5f}, {LevelB,0}, {Sub,0}, {FMode,2}, {Cutoff,1400}, {Reso,0.3f}, {FEnv,0}, {FKey,0.8f}, {Glide,0.12f},
                                      {AA,0.06f}, {AS,1}, {AR,0.3f}, {LfoPitch,0.15f}, {LfoSync,0}, {LfoRate,5}, {Noise,0.05f}, {RumMix,0.25f} });
        add ("SYNTH", "Transistor",  { {Mode,1}, {WaveA,1}, {SkewA,0.25f}, {LevelB,0.5f}, {WaveB,1}, {SemiB,-12}, {Cutoff,1300}, {Reso,0.4f}, {FEnv,0.4f},
                                      {FD,0.2f}, {AS,0.8f}, {AR,0.1f}, {Glide,0.05f}, {Drive,0.35f} });
        add ("SYNTH", "Neonskylt",   { {Mode,0}, {LevelB,0.7f}, {FineB,9}, {Spread,0.8f}, {Cutoff,2000}, {Reso,0.25f}, {FEnv,0.3f}, {FD,0.4f}, {FS,0.4f},
                                      {AS,0.8f}, {AR,0.35f}, {EkoMix,0.25f}, {EkoDiv,2}, {RumMix,0.2f} });
        add ("SYNTH", "Pendel",      { {Mode,0}, {WaveA,0.6f}, {LevelB,0.4f}, {SemiB,12}, {Cutoff,1000}, {Reso,0.45f}, {FEnv,0.3f}, {FD,0.3f}, {AS,0.6f},
                                      {AR,0.3f}, {LfoWave,0}, {LfoDiv,2}, {LfoCut,0.5f}, {EkoMix,0.2f}, {EkoDiv,3} });

        //======================================================================  YTA
        auto yta = [] (std::vector<std::pair<P, float>> extra)
        {
            std::vector<std::pair<P, float>> v { {Mode,0}, {LevelB,0.6f}, {FineB,10}, {Spread,0.85f}, {Sub,0}, {AA,0.6f}, {AD,1.5f}, {AS,0.8f},
                                                 {AR,1.8f}, {FA,0.8f}, {FD,2.0f}, {FS,0.5f}, {FR,1.5f}, {FEnv,0.25f}, {RumMix,0.4f}, {RumSize,0.75f} };
            v.insert (v.end(), extra.begin(), extra.end());
            return v;
        };
        add ("YTA", "Tom Lagerhall",   yta ({ {Cutoff,1200}, {Reso,0.2f} }));
        add ("YTA", "Dimma Över Kajen",yta ({ {Cutoff,800}, {Reso,0.25f}, {Noise,0.06f}, {LfoCut,0.15f}, {LfoDiv,1}, {EkoMix,0.2f}, {EkoDiv,4}, {EkoTone,0.3f} }));
        add ("YTA", "Kall Betong",     yta ({ {WaveA,0.6f}, {WaveB,0.6f}, {Cutoff,1600}, {Reso,0.15f}, {RumSize,0.9f} }));
        add ("YTA", "Nattskift",       yta ({ {SemiB,7}, {Cutoff,900}, {Reso,0.3f}, {LfoCut,0.2f}, {LfoDiv,0}, {LfoWave,1} }));
        add ("YTA", "Ånghall",         yta ({ {Noise,0.12f}, {Cutoff,700}, {Reso,0.35f}, {AA,1.2f}, {AR,2.5f}, {RumMix,0.5f} }));
        add ("YTA", "Långt Eko",       yta ({ {Cutoff,1100}, {Reso,0.2f}, {AA,0.3f}, {EkoMix,0.35f}, {EkoDiv,4}, {EkoFb,0.55f}, {EkoTone,0.3f} }));
        add ("YTA", "Hallklang",       yta ({ {SemiB,12}, {LevelB,0.4f}, {Cutoff,2200}, {Reso,0.15f}, {RumMix,0.55f}, {RumSize,0.95f} }));
        add ("YTA", "Froströk",        yta ({ {WaveA,1}, {SkewA,0.3f}, {WaveB,1}, {Cutoff,1400}, {Reso,0.2f}, {LfoAmp,0.15f}, {LfoDiv,5}, {LfoWave,0} }));
        add ("YTA", "Undervatten",     yta ({ {FMode,2}, {Cutoff,500}, {Reso,0.4f}, {LfoCut,0.3f}, {LfoDiv,1}, {LfoWave,0}, {EkoMix,0.15f} }));
        add ("YTA", "Gryning Docklands",yta ({ {SemiB,5}, {Cutoff,1500}, {Reso,0.2f}, {FEnv,0.4f}, {FD,3.5f}, {AA,1.5f}, {AR,3.0f} }));

        //======================================================================  DJUP
        add ("DJUP", "Bubblor",      { {Mode,0}, {LevelB,0}, {Sub,0}, {WaveA,0.4f}, {Cutoff,600}, {Reso,0.7f}, {FEnv,0.1f}, {AS,0.8f}, {AR,0.3f},
                                      {LfoWave,3}, {LfoDiv,6}, {LfoCut,0.6f}, {EkoMix,0.25f}, {EkoDiv,2}, {RumMix,0.2f} });
        add ("DJUP", "Wobbelbas",    { {Mode,1}, {OctA,-1}, {LevelB,0.5f}, {FineB,12}, {Sub,0.4f}, {Cutoff,250}, {Reso,0.45f}, {FEnv,0}, {AS,1}, {AR,0.1f},
                                      {LfoWave,0}, {LfoDiv,5}, {LfoCut,0.6f}, {Drive,0.3f}, {Spread,0} });
        add ("DJUP", "FM Klocka",    { {Mode,0}, {Fm,0.7f}, {LevelB,0.15f}, {SemiB,19}, {Sub,0}, {FMode,2}, {Cutoff,4000}, {Reso,0}, {FEnv,0},
                                      {AD,1.2f}, {AS,0}, {AR,1.0f}, {RumMix,0.3f}, {EkoMix,0.15f} });
        add ("DJUP", "Gruvgas",      { {Mode,0}, {LevelB,0}, {Sub,0}, {Noise,0.8f}, {WaveA,0}, {Cutoff,500}, {Reso,0.75f}, {FKey,1}, {FEnv,0.2f}, {FD,0.5f},
                                      {AA,0.05f}, {AS,0.6f}, {AR,0.6f}, {RumMix,0.3f} });
        add ("DJUP", "Metallvägg",   { {Mode,0}, {Fm,0.5f}, {Fold,0.6f}, {LevelB,0.3f}, {SemiB,13}, {Cutoff,1500}, {Reso,0.3f}, {FEnv,0.4f}, {FD,0.2f},
                                      {AD,0.4f}, {AS,0.1f}, {AR,0.3f}, {Drive,0.3f} });
        add ("DJUP", "Kvicksilver",  { {Mode,2}, {OctA,-1}, {WaveA,0.5f}, {LevelB,0.5f}, {SemiB,12}, {Glide,0.4f}, {Cutoff,700}, {Reso,0.5f}, {FEnv,0.3f},
                                      {FD,0.5f}, {AS,1}, {AR,0.2f}, {LfoCut,0.2f}, {LfoDiv,3}, {Spread,0} });
        add ("DJUP", "Tryckluft",    { {Mode,0}, {LevelB,0}, {Sub,0}, {WaveA,0}, {Noise,1}, {Cutoff,3000}, {Reso,0.3f}, {FEnv,-0.4f}, {FD,0.15f},
                                      {AD,0.15f}, {AS,0}, {AR,0.1f}, {EkoMix,0.25f}, {EkoDiv,0} });
        add ("DJUP", "Djuphav",      { {Mode,1}, {OctA,-2}, {WaveA,0.6f}, {Sub,0.6f}, {LevelB,0.2f}, {FMode,2}, {Cutoff,160}, {Reso,0.2f}, {FEnv,0.15f},
                                      {AS,1}, {AR,0.5f}, {LfoAmp,0.4f}, {LfoDiv,4}, {RumMix,0.2f}, {Spread,0} });
        add ("DJUP", "Elverk",       { {Mode,1}, {OctA,-1}, {WaveA,1}, {Fm,0.3f}, {LevelB,0.3f}, {WaveB,1}, {SemiB,1}, {Cutoff,1200}, {Reso,0.3f},
                                      {FEnv,0.2f}, {AS,1}, {AR,0.1f}, {Drive,0.5f}, {Spread,0} });
        add ("DJUP", "Stämgaffel",   { {Mode,0}, {Fm,0.25f}, {SemiB,24}, {LevelB,0.1f}, {WaveA,0.5f}, {Sub,0}, {FMode,2}, {Cutoff,2500}, {Reso,0}, {FEnv,0},
                                      {AD,2.5f}, {AS,0}, {AR,2.0f}, {RumMix,0.25f} });
        add ("DJUP", "Ångpanna",     { {Mode,0}, {Noise,0.3f}, {LevelB,0.5f}, {FineB,25}, {Cutoff,400}, {Reso,0.6f}, {FEnv,0.5f}, {FA,0.8f}, {FD,1.5f},
                                      {AA,0.4f}, {AS,0.8f}, {AR,1.2f}, {RumMix,0.35f}, {Drive,0.2f} });
        add ("DJUP", "Svart Hål",    { {Mode,1}, {OctA,-2}, {LevelB,0.5f}, {FineB,-15}, {Sub,0.5f}, {Cutoff,300}, {Reso,0.3f}, {FEnv,0.2f}, {AS,1}, {AR,0.6f},
                                      {LfoPitch,0.5f}, {LfoDiv,1}, {LfoWave,0}, {RumMix,0.2f}, {Spread,0} });
        add ("DJUP", "Spökbas",      { {Mode,2}, {OctA,-1}, {Glide,0.5f}, {WaveA,0.3f}, {LevelB,0.3f}, {SemiB,-12}, {Cutoff,450}, {Reso,0.6f}, {FEnv,0.2f},
                                      {AS,1}, {AR,0.3f}, {EkoMix,0.2f}, {EkoDiv,4}, {RumMix,0.15f}, {Spread,0} });
        add ("DJUP", "Skrotverk",    { {Mode,0}, {Fold,0.8f}, {Noise,0.1f}, {LevelB,0.4f}, {SemiB,-5}, {Cutoff,900}, {Reso,0.4f}, {FEnv,0.5f}, {FD,0.1f},
                                      {AD,0.2f}, {AS,0}, {AR,0.15f}, {Drive,0.4f}, {EkoMix,0.2f}, {EkoDiv,7} });
        return l;
    }();
    return list;
}

// Ett presets alla värden: grundläget + ändringarna + uppmätt volym.
inline std::array<float, NumParams> presetValues (int index)
{
    auto v = defaultValues();
    const auto& list = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return v;
    for (const auto& [k, val] : list[(size_t) index].values) v[(size_t) k] = val;
    const auto& trims = presetTrims();
    if (juce::isPositiveAndBelow (index, (int) trims.size())) v[Vol] = juce::jlimit (-24.0f, 12.0f, v[Vol] + trims[(size_t) index]);
    return v;
}
} // namespace valv
