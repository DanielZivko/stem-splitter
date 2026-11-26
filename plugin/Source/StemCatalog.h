#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace stemsplitter
{

inline juce::String u8(const char* utf8Text)
{
    return juce::String::fromUTF8(utf8Text);
}

struct StemOption
{
    juce::String id;
    juce::String label;
    juce::String group;
    juce::String modelGroup;   // Stems with identical modelGroup run in a single engine pass
    juce::String engineLabel;
};

inline const std::vector<StemOption>& getStemCatalog()
{
    static const std::vector<StemOption> catalog = {
        // Principais (BS-RoFormer-SW — 6 stems em 1 única passada)
        { "vocals_sw",       u8("Voz (SW)"),                  u8("Principais (BS-RoFormer-SW)"),         "bs_roformer_sw",           u8("BS-RoFormer-SW") },
        { "guitar",          u8("Guitarra / Violão"),         u8("Principais (BS-RoFormer-SW)"),         "bs_roformer_sw",           u8("BS-RoFormer-SW") },
        { "piano",           u8("Piano / Teclado"),           u8("Principais (BS-RoFormer-SW)"),         "bs_roformer_sw",           u8("BS-RoFormer-SW") },
        { "bass",            u8("Baixo"),                     u8("Principais (BS-RoFormer-SW)"),         "bs_roformer_sw",           u8("BS-RoFormer-SW") },
        { "drums",           u8("Bateria (Completa)"),        u8("Principais (BS-RoFormer-SW)"),         "bs_roformer_sw",           u8("BS-RoFormer-SW") },
        { "other_sw",        u8("Outros (Residual SW)"),      u8("Principais (BS-RoFormer-SW)"),         "bs_roformer_sw",           u8("BS-RoFormer-SW") },

        // Voz / Instrumental (Mel-Band RoFormer Kimberley Jensen)
        { "vocals",          u8("Voz (Completa)"),            u8("Voz / Instrumental (Mel-RoFormer)"),   "vocals_mel_band_roformer", u8("Mel-Band RoFormer (Kimberley Jensen)") },
        { "instrumental",    u8("Instrumental (Sem Voz)"),    u8("Voz / Instrumental (Mel-RoFormer)"),   "vocals_mel_band_roformer", u8("Mel-Band RoFormer (Kimberley Jensen)") },

        // Voz Lead / Backing (Karaoke)
        { "lead_vocals",     u8("Voz Principal (Lead)"),      u8("Voz Lead / Backing (Karaoke)"),        "vocals_karaoke",           u8("Mel-RoFormer Vocals -> Karaoke") },
        { "backing_vocals",  u8("Backing Vocals / Coro"),     u8("Voz Lead / Backing (Karaoke)"),        "vocals_karaoke",           u8("Mel-RoFormer Vocals -> Karaoke") },

        // Voz Masculina / Feminina
        { "male_vocals",     u8("Voz Masculina"),             u8("Voz Masculina / Feminina"),            "vocals_male_female",       u8("Mel-RoFormer Vocals -> Male/Female") },
        { "female_vocals",   u8("Voz Feminina"),              u8("Voz Masculina / Feminina"),            "vocals_male_female",       u8("Mel-RoFormer Vocals -> Male/Female") },

        // Voz Alternativa (Viperx-1297)
        { "vocals_viperx",   u8("Voz (BS-RoFormer Viperx)"),  u8("Voz Alternativa (Viperx-1297)"),       "vocals_viperx",            u8("BS-RoFormer Viperx-1297") },

        // Partes da Bateria (DrumSep)
        { "drum_kick",       u8("Bumbo (Kick)"),              u8("Partes da Bateria (DrumSep)"),         "drumsep",                  u8("BS-RoFormer-SW -> MDX23C DrumSep") },
        { "drum_snare",      u8("Caixa (Snare)"),             u8("Partes da Bateria (DrumSep)"),         "drumsep",                  u8("BS-RoFormer-SW -> MDX23C DrumSep") },
        { "drum_toms",       u8("Tons / Surdos (Toms)"),      u8("Partes da Bateria (DrumSep)"),         "drumsep",                  u8("BS-RoFormer-SW -> MDX23C DrumSep") },
        { "drum_hh",         u8("Chimbal (Hi-Hat)"),          u8("Partes da Bateria (DrumSep)"),         "drumsep",                  u8("BS-RoFormer-SW -> MDX23C DrumSep") },
        { "drum_ride",       u8("Prato de Condução (Ride)"),  u8("Partes da Bateria (DrumSep)"),         "drumsep",                  u8("BS-RoFormer-SW -> MDX23C DrumSep") },
        { "drum_crash",      u8("Prato de Ataque (Crash)"),   u8("Partes da Bateria (DrumSep)"),         "drumsep",                  u8("BS-RoFormer-SW -> MDX23C DrumSep") },

        // Cordas (BS-RoFormer Mega-53)
        { "strings",         u8("Cordas (Naipe)"),            u8("Cordas (Mega-53)"),                    "mega53_strings",           u8("BS-RoFormer Mega-53 (strings)") },
        { "bowed_strings",   u8("Cordas Friccionadas"),       u8("Cordas (Mega-53)"),                    "mega53_bowed_strings",     u8("BS-RoFormer Mega-53 (bowed_strings)") },
        { "violin",          u8("Violino"),                   u8("Cordas (Mega-53)"),                    "mega53_violin",            u8("BS-RoFormer Mega-53 (violin)") },
        { "viola",           u8("Viola"),                     u8("Cordas (Mega-53)"),                    "mega53_viola",             u8("BS-RoFormer Mega-53 (viola)") },
        { "cello",           u8("Violoncelo"),                u8("Cordas (Mega-53)"),                    "mega53_cello",             u8("BS-RoFormer Mega-53 (cello)") },
        { "double_bass",     u8("Contrabaixo Acústico"),      u8("Cordas (Mega-53)"),                    "mega53_double-bass",       u8("BS-RoFormer Mega-53 (double-bass)") },
        { "harp",            u8("Harpa"),                     u8("Cordas (Mega-53)"),                    "mega53_harp",              u8("BS-RoFormer Mega-53 (harp)") },

        // Metais e Sopros (BS-RoFormer Mega-53)
        { "brass",           u8("Metais (Naipe)"),            u8("Metais e Sopros (Mega-53)"),           "mega53_brass",             u8("BS-RoFormer Mega-53 (brass)") },
        { "trumpet",         u8("Trompete"),                  u8("Metais e Sopros (Mega-53)"),           "mega53_trumpet",           u8("BS-RoFormer Mega-53 (trumpet)") },
        { "trombone",        u8("Trombone"),                  u8("Metais e Sopros (Mega-53)"),           "mega53_trombone",          u8("BS-RoFormer Mega-53 (trombone)") },
        { "french_horn",     u8("Trompa (French Horn)"),      u8("Metais e Sopros (Mega-53)"),           "mega53_french-horn",       u8("BS-RoFormer Mega-53 (french-horn)") },
        { "tuba",            u8("Tuba"),                      u8("Metais e Sopros (Mega-53)"),           "mega53_tuba",              u8("BS-RoFormer Mega-53 (tuba)") },
        { "woodwind",        u8("Madeiras (Naipe)"),          u8("Metais e Sopros (Mega-53)"),           "mega53_woodwind",          u8("BS-RoFormer Mega-53 (woodwind)") },
        { "wind",            u8("Sopros (Geral)"),            u8("Metais e Sopros (Mega-53)"),           "mega53_wind",              u8("BS-RoFormer Mega-53 (wind)") },
        { "saxophone",       u8("Saxofone"),                  u8("Metais e Sopros (Mega-53)"),           "mega53_saxophone",         u8("BS-RoFormer Mega-53 (saxophone)") },
        { "flute",           u8("Flauta"),                    u8("Metais e Sopros (Mega-53)"),           "mega53_flute",             u8("BS-RoFormer Mega-53 (flute)") },
        { "clarinet",        u8("Clarinete"),                 u8("Metais e Sopros (Mega-53)"),           "mega53_clarinet",          u8("BS-RoFormer Mega-53 (clarinet)") },
        { "oboe",            u8("Oboé"),                      u8("Metais e Sopros (Mega-53)"),           "mega53_oboe",              u8("BS-RoFormer Mega-53 (oboe)") },
        { "bassoon",         u8("Fagote"),                    u8("Metais e Sopros (Mega-53)"),           "mega53_bassoon",           u8("BS-RoFormer Mega-53 (bassoon)") },
        { "harmonica",       u8("Gaita (Harmônica)"),         u8("Metais e Sopros (Mega-53)"),           "mega53_harmonica",         u8("BS-RoFormer Mega-53 (harmonica)") },

        // Teclados e Synth (BS-RoFormer Mega-53)
        { "synth",           u8("Sintetizador"),              u8("Teclados e Synth (Mega-53)"),          "mega53_synth",             u8("BS-RoFormer Mega-53 (synth)") },
        { "organ",           u8("Órgão / Hammond"),           u8("Teclados e Synth (Mega-53)"),          "mega53_organ",             u8("BS-RoFormer Mega-53 (organ)") },
        { "accordion",       u8("Acordeon / Sanfona"),        u8("Teclados e Synth (Mega-53)"),          "mega53_accordion",         u8("BS-RoFormer Mega-53 (accordion)") },
        { "keys",            u8("Teclados (Geral)"),          u8("Teclados e Synth (Mega-53)"),          "mega53_keys",              u8("BS-RoFormer Mega-53 (keys)") },
        { "digital_piano",   u8("Piano Elétrico / Digital"),  u8("Teclados e Synth (Mega-53)"),          "mega53_digital-piano",     u8("BS-RoFormer Mega-53 (digital-piano)") },
        { "harpsichord",     u8("Cravo (Harpsichord)"),       u8("Teclados e Synth (Mega-53)"),          "mega53_harpsichord",       u8("BS-RoFormer Mega-53 (harpsichord)") },

        // Cordas Dedilhadas Específicas (BS-RoFormer Mega-53)
        { "acoustic_guitar", u8("Violão Acústico"),           u8("Dedilhadas (Mega-53)"),                "mega53_acoustic-guitar",   u8("BS-RoFormer Mega-53 (acoustic-guitar)") },
        { "electric_guitar", u8("Guitarra Elétrica"),         u8("Dedilhadas (Mega-53)"),                "mega53_electric-guitar",   u8("BS-RoFormer Mega-53 (electric-guitar)") },
        { "mandolin",        u8("Bandolim (Mandolin)"),       u8("Dedilhadas (Mega-53)"),                "mega53_mandolin",          u8("BS-RoFormer Mega-53 (mandolin)") },
        { "banjo",           u8("Banjo"),                     u8("Dedilhadas (Mega-53)"),                "mega53_banjo",             u8("BS-RoFormer Mega-53 (banjo)") },
        { "ukulele",         u8("Ukulele"),                   u8("Dedilhadas (Mega-53)"),                "mega53_ukulele",           u8("BS-RoFormer Mega-53 (ukulele)") },
        { "dobro",           u8("Dobro / Resonator"),         u8("Dedilhadas (Mega-53)"),                "mega53_dobro",             u8("BS-RoFormer Mega-53 (dobro)") },
        { "sitar",           u8("Sitar"),                     u8("Dedilhadas (Mega-53)"),                "mega53_sitar",             u8("BS-RoFormer Mega-53 (sitar)") },

        // Percussão (BS-RoFormer Mega-53)
        { "percussion",      u8("Percussão (Geral)"),         u8("Percussão (Mega-53)"),                 "mega53_percussion",        u8("BS-RoFormer Mega-53 (percussion)") },
        { "congas",          u8("Congas"),                    u8("Percussão (Mega-53)"),                 "mega53_congas",            u8("BS-RoFormer Mega-53 (congas)") },
        { "tambourine",      u8("Pandeiro / Tambourine"),     u8("Percussão (Mega-53)"),                 "mega53_tambourine",        u8("BS-RoFormer Mega-53 (tambourine)") },
        { "timpani",         u8("Tímpanos"),                  u8("Percussão (Mega-53)"),                 "mega53_timpani",           u8("BS-RoFormer Mega-53 (timpani)") },
        { "marimba",         u8("Marimba"),                   u8("Percussão (Mega-53)"),                 "mega53_marimba",           u8("BS-RoFormer Mega-53 (marimba)") },
        { "glockenspiel",    u8("Glockenspiel"),              u8("Percussão (Mega-53)"),                 "mega53_glockenspiel",      u8("BS-RoFormer Mega-53 (glockenspiel)") },
        { "bells",           u8("Sinos / Bells"),             u8("Percussão (Mega-53)"),                 "mega53_bells",             u8("BS-RoFormer Mega-53 (bells)") },
        { "triangle",        u8("Triângulo"),                 u8("Percussão (Mega-53)"),                 "mega53_triangle",          u8("BS-RoFormer Mega-53 (triangle)") },

        // De-Reverb & Utilidades de Estúdio
        { "dereverb_dry",    u8("Sem Reverb (Dry)"),          u8("De-Reverb (Mel-RoFormer)"),            "dereverb_anvuew",          u8("Mel-RoFormer De-Reverb (Anvuew)") },
        { "dereverb_wet",    u8("Somente Reverb"),            u8("De-Reverb (Mel-RoFormer)"),            "dereverb_anvuew",          u8("Mel-RoFormer De-Reverb (Anvuew)") },
        { "crowd",           u8("Público / Plateia (Crowd)"), u8("Utilidades de Estúdio"),               "crowd_aufr33",             u8("Mel-RoFormer Crowd (Aufr33)") },
    };
    return catalog;
}

inline const StemOption* findStemById(const juce::String& stemId)
{
    for (const auto& item : getStemCatalog())
        if (item.id == stemId)
            return &item;
    return nullptr;
}

inline int countStemsInModelGroup(const juce::String& modelGroup)
{
    int count = 0;
    for (const auto& item : getStemCatalog())
        if (item.modelGroup == modelGroup)
            ++count;
    return count;
}

inline bool isMultiSelectableModelGroup(const juce::String& modelGroup)
{
    return countStemsInModelGroup(modelGroup) > 1;
}

inline juce::String formatSelectedStemsSummary(const juce::StringArray& stemIds)
{
    juce::StringArray labels;
    for (const auto& id : stemIds)
        if (const auto* spec = findStemById(id))
            labels.add(spec->label);

    if (labels.isEmpty())
        return u8("Selecionar instrumento...");
    if (labels.size() == 1)
        return labels[0];
    if (labels.size() == 2)
        return labels[0] + " + " + labels[1];
    return labels[0] + " + " + labels[1] + " (+" + juce::String(labels.size() - 2) + ")";
}

inline juce::String formatSelectedStemsFullList(const juce::StringArray& stemIds)
{
    juce::StringArray labels;
    for (const auto& id : stemIds)
        if (const auto* spec = findStemById(id))
            labels.add(spec->label);
    return labels.joinIntoString(" + ");
}

struct ModelEntry
{
    juce::String id;            // Matches StemOption::modelGroup and Python model_registry.MODEL_BY_ID
    juce::String name;          // Friendly display name
    juce::String category;      // Group heading in the Models Manager popup
    juce::String stemsSummary;  // Stems covered by this model
    juce::String ckptRelPath;   // Relative path under modelsDir
    juce::String yamlRelPath;   // Companion YAML relative path under modelsDir
    int64_t estimatedSizeBytes = 0; // Exact/known checkpoint + yaml storage footprint
};

inline const std::vector<ModelEntry>& getModelCatalog()
{
    static const std::vector<ModelEntry> models = []()
    {
        struct CoreMeta
        {
            const char* id;
            const char* name;
            const char* category;
            const char* ckpt;
            const char* yaml;
            int64_t estimatedBytes;
        };

        static const CoreMeta coreMeta[] = {
            { "bs_roformer_sw",           "BS-RoFormer-SW (Principal 6-Stems)",    "Principais e Especialistas", "BS-Roformer-SW.ckpt",                                    "BS-Roformer-SW.yaml",                                         699416805LL },
            { "vocals_mel_band_roformer", "Mel-Band RoFormer (Kimberley Jensen)",  "Principais e Especialistas", "vocals_mel_band_roformer.ckpt",                          "vocals_mel_band_roformer.yaml",                               913107844LL },
            { "vocals_karaoke",           "Mel-RoFormer Karaoke (Lead / Backing)", "Principais e Especialistas", "mel_band_roformer_karaoke_aufr33_viperx_sdr_10.1956.ckpt","mel_band_roformer_karaoke_aufr33_viperx_sdr_10.1956_config.yaml", 913098000LL },
            { "vocals_male_female",       "BS-RoFormer Chorus (Masc / Fem)",       "Principais e Especialistas", "model_chorus_bs_roformer_ep_267_sdr_24.1275.ckpt",       "config_chorus_male_female_bs_roformer.yaml",                  527123000LL },
            { "vocals_viperx",            "BS-RoFormer Viperx-1297 (Voz)",         "Principais e Especialistas", "model_bs_roformer_ep_317_sdr_12.9755.ckpt",              "model_bs_roformer_ep_317_sdr_12.9755.yaml",                   639333000LL },
            { "drumsep",                  "MDX23C DrumSep (Partes da Bateria)",    "Principais e Especialistas", "MDX23C-DrumSep-aufr33-jarredou.ckpt",                    "config_drumsep_mdx23c.yaml",                                  437655116LL },
            { "dereverb_anvuew",          "Mel-RoFormer De-Reverb (Anvuew)",       "Principais e Especialistas", "dereverb_mel_band_roformer_anvuew_sdr_19.1729.ckpt",     "dereverb_mel_band_roformer_anvuew.yaml",                      913109000LL },
            { "crowd_aufr33",             "Mel-RoFormer Crowd (Plateia)",          "Principais e Especialistas", "mel_band_roformer_crowd_aufr33_viperx_sdr_8.7144.ckpt",  "mel_band_roformer_crowd_aufr33_viperx_sdr_8.7144_config.yaml", 913098000LL },
        };

        constexpr int64_t kMega53EstimatedBytes = 77618552LL; // ~74 MB (.ckpt + .yaml)

        auto findCoreMeta = [](const juce::String& mg) -> const CoreMeta*
        {
            for (const auto& cm : coreMeta)
                if (mg == cm.id)
                    return &cm;
            return nullptr;
        };

        std::vector<ModelEntry> result;
        juce::StringArray seenGroups;
        const auto& stems = getStemCatalog();

        for (const auto& s : stems)
        {
            if (seenGroups.contains(s.modelGroup))
                continue;
            seenGroups.add(s.modelGroup);

            juce::StringArray stemLabels;
            for (const auto& other : stems)
                if (other.modelGroup == s.modelGroup)
                    stemLabels.add(other.label);

            if (const auto* cm = findCoreMeta(s.modelGroup))
            {
                result.push_back({
                    s.modelGroup,
                    u8(cm->name),
                    u8(cm->category),
                    stemLabels.joinIntoString(", "),
                    cm->ckpt,
                    cm->yaml,
                    cm->estimatedBytes
                });
            }
            else if (s.modelGroup.startsWith("mega53_"))
            {
                const auto megaName = s.modelGroup.fromFirstOccurrenceOf("mega53_", false, false);
                result.push_back({
                    s.modelGroup,
                    s.label + " (Mega-53)",
                    s.group,
                    s.engineLabel,
                    "mega53/bs_mega_53stem_" + megaName + "_mvsep.ckpt",
                    "mega53/bs_mega_53stem_" + megaName + "_mvsep_config.yaml",
                    kMega53EstimatedBytes
                });
            }
        }
        return result;
    }();
    return models;
}

inline const ModelEntry* findModelById(const juce::String& modelId)
{
    for (const auto& m : getModelCatalog())
        if (m.id == modelId)
            return &m;
    return nullptr;
}

inline juce::String formatByteSize(int64_t bytes)
{
    if (bytes <= 0)
        return "0 MB";
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 1024.0)
        return juce::String::formatted("%.2f GB", mb / 1024.0);
    return juce::String::formatted("%.0f MB", mb);
}

} // namespace stemsplitter
