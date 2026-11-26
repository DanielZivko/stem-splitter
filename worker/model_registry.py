"""Declarative registry mapping every supported stem to its highest-rated separation model."""

from __future__ import annotations

from dataclasses import dataclass, asdict
from typing import Dict, List, Optional, Sequence


HF_MEGA53_REPO = "noblebarkrr/BS-Roformer-MVSep-Mega-53-stems"
HF_MEGA53_BASE_URL = f"https://huggingface.co/{HF_MEGA53_REPO}/resolve/main/v1"


@dataclass(frozen=True)
class StemSpec:
    id: str
    label: str
    group: str
    model_group: str  # Stems sharing the same model_group use the exact same separation model run
    strategy: str     # "bs_roformer_sw" | "catalog_single" | "two_stage" | "hf_mega53"
    engine_label: str
    target_stem: str
    model_filename: Optional[str] = None
    fallback_model_filename: Optional[str] = None
    stage1_stem_id: Optional[str] = None
    mega53_name: Optional[str] = None

    def to_dict(self) -> Dict[str, object]:
        return asdict(self)


def _mega53(stem_id: str, label: str, group: str, mega_name: str) -> StemSpec:
    return StemSpec(
        id=stem_id,
        label=label,
        group=group,
        model_group=f"mega53_{mega_name}",
        strategy="hf_mega53",
        engine_label=f"BS-RoFormer Mega-53 ({mega_name})",
        target_stem=mega_name,
        mega53_name=mega_name,
    )


STEM_CATALOG: List[StemSpec] = [
    # --- Grupo 1: Principais (BS-RoFormer-SW — 6 stems em 1 única passada) ---
    StemSpec(
        id="vocals_sw",
        label="Voz (SW)",
        group="Principais (BS-RoFormer-SW)",
        model_group="bs_roformer_sw",
        strategy="bs_roformer_sw",
        engine_label="BS-RoFormer-SW",
        target_stem="vocals",
        model_filename="BS-Roformer-SW.ckpt",
    ),
    StemSpec(
        id="guitar",
        label="Guitarra / Violão",
        group="Principais (BS-RoFormer-SW)",
        model_group="bs_roformer_sw",
        strategy="bs_roformer_sw",
        engine_label="BS-RoFormer-SW",
        target_stem="guitar",
        model_filename="BS-Roformer-SW.ckpt",
    ),
    StemSpec(
        id="piano",
        label="Piano / Teclado",
        group="Principais (BS-RoFormer-SW)",
        model_group="bs_roformer_sw",
        strategy="bs_roformer_sw",
        engine_label="BS-RoFormer-SW",
        target_stem="piano",
        model_filename="BS-Roformer-SW.ckpt",
    ),
    StemSpec(
        id="bass",
        label="Baixo",
        group="Principais (BS-RoFormer-SW)",
        model_group="bs_roformer_sw",
        strategy="bs_roformer_sw",
        engine_label="BS-RoFormer-SW",
        target_stem="bass",
        model_filename="BS-Roformer-SW.ckpt",
    ),
    StemSpec(
        id="drums",
        label="Bateria (Completa)",
        group="Principais (BS-RoFormer-SW)",
        model_group="bs_roformer_sw",
        strategy="bs_roformer_sw",
        engine_label="BS-RoFormer-SW",
        target_stem="drums",
        model_filename="BS-Roformer-SW.ckpt",
    ),
    StemSpec(
        id="other_sw",
        label="Outros (Residual SW)",
        group="Principais (BS-RoFormer-SW)",
        model_group="bs_roformer_sw",
        strategy="bs_roformer_sw",
        engine_label="BS-RoFormer-SW",
        target_stem="other",
        model_filename="BS-Roformer-SW.ckpt",
    ),
    # --- Grupo 2: Voz / Instrumental (Mel-Band RoFormer Kimberley Jensen) ---
    StemSpec(
        id="vocals",
        label="Voz (Completa)",
        group="Voz / Instrumental (Mel-RoFormer)",
        model_group="vocals_mel_band_roformer",
        strategy="catalog_single",
        engine_label="Mel-Band RoFormer (Kimberley Jensen)",
        target_stem="vocals",
        model_filename="vocals_mel_band_roformer.ckpt",
        fallback_model_filename="model_bs_roformer_ep_317_sdr_12.9755.ckpt",
    ),
    StemSpec(
        id="instrumental",
        label="Instrumental (Sem Voz)",
        group="Voz / Instrumental (Mel-RoFormer)",
        model_group="vocals_mel_band_roformer",
        strategy="catalog_single",
        engine_label="Mel-Band RoFormer (Kimberley Jensen)",
        target_stem="instrumental",
        model_filename="vocals_mel_band_roformer.ckpt",
        fallback_model_filename="model_bs_roformer_ep_317_sdr_12.9755.ckpt",
    ),
    # --- Grupo 2b: Voz Lead / Backing (Karaoke) ---
    StemSpec(
        id="lead_vocals",
        label="Voz Principal (Lead)",
        group="Voz Lead / Backing (Karaoke)",
        model_group="vocals_karaoke",
        strategy="two_stage",
        engine_label="Mel-RoFormer Vocals → Karaoke",
        target_stem="vocals",
        stage1_stem_id="vocals",
        model_filename="mel_band_roformer_karaoke_aufr33_viperx_sdr_10.1956.ckpt",
    ),
    StemSpec(
        id="backing_vocals",
        label="Backing Vocals / Coro",
        group="Voz Lead / Backing (Karaoke)",
        model_group="vocals_karaoke",
        strategy="two_stage",
        engine_label="Mel-RoFormer Vocals → Karaoke",
        target_stem="instrumental",
        stage1_stem_id="vocals",
        model_filename="mel_band_roformer_karaoke_aufr33_viperx_sdr_10.1956.ckpt",
    ),
    # --- Grupo 2c: Voz Masculina / Feminina (Chorus) ---
    StemSpec(
        id="male_vocals",
        label="Voz Masculina",
        group="Voz Masculina / Feminina",
        model_group="vocals_male_female",
        strategy="two_stage",
        engine_label="Mel-RoFormer Vocals → Male/Female",
        target_stem="male",
        stage1_stem_id="vocals",
        model_filename="model_chorus_bs_roformer_ep_267_sdr_24.1275.ckpt",
    ),
    StemSpec(
        id="female_vocals",
        label="Voz Feminina",
        group="Voz Masculina / Feminina",
        model_group="vocals_male_female",
        strategy="two_stage",
        engine_label="Mel-RoFormer Vocals → Male/Female",
        target_stem="female",
        stage1_stem_id="vocals",
        model_filename="model_chorus_bs_roformer_ep_267_sdr_24.1275.ckpt",
    ),
    # --- Grupo 2d: Voz Alternativa (BS-RoFormer Viperx-1297) ---
    StemSpec(
        id="vocals_viperx",
        label="Voz (BS-RoFormer Viperx)",
        group="Voz Alternativa (Viperx-1297)",
        model_group="vocals_viperx",
        strategy="catalog_single",
        engine_label="BS-RoFormer Viperx-1297",
        target_stem="vocals",
        model_filename="model_bs_roformer_ep_317_sdr_12.9755.ckpt",
        fallback_model_filename="vocals_mel_band_roformer.ckpt",
    ),
    # --- Grupo 3: Partes da Bateria (BS-RoFormer-SW drums -> MDX23C DrumSep) ---
    StemSpec(
        id="drum_kick",
        label="Bumbo (Kick)",
        group="Partes da Bateria (DrumSep)",
        model_group="drumsep",
        strategy="two_stage",
        engine_label="BS-RoFormer-SW → MDX23C DrumSep",
        target_stem="kick",
        stage1_stem_id="drums",
        model_filename="MDX23C-DrumSep-aufr33-jarredou.ckpt",
    ),
    StemSpec(
        id="drum_snare",
        label="Caixa (Snare)",
        group="Partes da Bateria (DrumSep)",
        model_group="drumsep",
        strategy="two_stage",
        engine_label="BS-RoFormer-SW → MDX23C DrumSep",
        target_stem="snare",
        stage1_stem_id="drums",
        model_filename="MDX23C-DrumSep-aufr33-jarredou.ckpt",
    ),
    StemSpec(
        id="drum_toms",
        label="Tons / Surdos (Toms)",
        group="Partes da Bateria (DrumSep)",
        model_group="drumsep",
        strategy="two_stage",
        engine_label="BS-RoFormer-SW → MDX23C DrumSep",
        target_stem="toms",
        stage1_stem_id="drums",
        model_filename="MDX23C-DrumSep-aufr33-jarredou.ckpt",
    ),
    StemSpec(
        id="drum_hh",
        label="Chimbal (Hi-Hat)",
        group="Partes da Bateria (DrumSep)",
        model_group="drumsep",
        strategy="two_stage",
        engine_label="BS-RoFormer-SW → MDX23C DrumSep",
        target_stem="hh",
        stage1_stem_id="drums",
        model_filename="MDX23C-DrumSep-aufr33-jarredou.ckpt",
    ),
    StemSpec(
        id="drum_ride",
        label="Prato de Condução (Ride)",
        group="Partes da Bateria (DrumSep)",
        model_group="drumsep",
        strategy="two_stage",
        engine_label="BS-RoFormer-SW → MDX23C DrumSep",
        target_stem="ride",
        stage1_stem_id="drums",
        model_filename="MDX23C-DrumSep-aufr33-jarredou.ckpt",
    ),
    StemSpec(
        id="drum_crash",
        label="Prato de Ataque (Crash)",
        group="Partes da Bateria (DrumSep)",
        model_group="drumsep",
        strategy="two_stage",
        engine_label="BS-RoFormer-SW → MDX23C DrumSep",
        target_stem="crash",
        stage1_stem_id="drums",
        model_filename="MDX23C-DrumSep-aufr33-jarredou.ckpt",
    ),
    # --- Grupo 4: Cordas (BS-RoFormer Mega-53) ---
    _mega53("strings", "Cordas (Naipe)", "Cordas (Mega-53)", "strings"),
    _mega53("bowed_strings", "Cordas Friccionadas", "Cordas (Mega-53)", "bowed_strings"),
    _mega53("violin", "Violino", "Cordas (Mega-53)", "violin"),
    _mega53("viola", "Viola", "Cordas (Mega-53)", "viola"),
    _mega53("cello", "Violoncelo", "Cordas (Mega-53)", "cello"),
    _mega53("double_bass", "Contrabaixo Acústico", "Cordas (Mega-53)", "double-bass"),
    _mega53("harp", "Harpa", "Cordas (Mega-53)", "harp"),
    # --- Grupo 5: Metais & Sopros (BS-RoFormer Mega-53) ---
    _mega53("brass", "Metais (Naipe)", "Metais e Sopros (Mega-53)", "brass"),
    _mega53("trumpet", "Trompete", "Metais e Sopros (Mega-53)", "trumpet"),
    _mega53("trombone", "Trombone", "Metais e Sopros (Mega-53)", "trombone"),
    _mega53("french_horn", "Trompa (French Horn)", "Metais e Sopros (Mega-53)", "french-horn"),
    _mega53("tuba", "Tuba", "Metais e Sopros (Mega-53)", "tuba"),
    _mega53("woodwind", "Madeiras (Naipe)", "Metais e Sopros (Mega-53)", "woodwind"),
    _mega53("wind", "Sopros (Geral)", "Metais e Sopros (Mega-53)", "wind"),
    _mega53("saxophone", "Saxofone", "Metais e Sopros (Mega-53)", "saxophone"),
    _mega53("flute", "Flauta", "Metais e Sopros (Mega-53)", "flute"),
    _mega53("clarinet", "Clarinete", "Metais e Sopros (Mega-53)", "clarinet"),
    _mega53("oboe", "Oboé", "Metais e Sopros (Mega-53)", "oboe"),
    _mega53("bassoon", "Fagote", "Metais e Sopros (Mega-53)", "bassoon"),
    _mega53("harmonica", "Gaita (Harmônica)", "Metais e Sopros (Mega-53)", "harmonica"),
    # --- Grupo 6: Teclados, Synth & Acordeon (BS-RoFormer Mega-53) ---
    _mega53("synth", "Sintetizador", "Teclados e Synth (Mega-53)", "synth"),
    _mega53("organ", "Órgão / Hammond", "Teclados e Synth (Mega-53)", "organ"),
    _mega53("accordion", "Acordeon / Sanfona", "Teclados e Synth (Mega-53)", "accordion"),
    _mega53("keys", "Teclados (Geral)", "Teclados e Synth (Mega-53)", "keys"),
    _mega53("digital_piano", "Piano Elétrico / Digital", "Teclados e Synth (Mega-53)", "digital-piano"),
    _mega53("harpsichord", "Cravo (Harpsichord)", "Teclados e Synth (Mega-53)", "harpsichord"),
    # --- Grupo 7: Cordas Dedilhadas Específicas (BS-RoFormer Mega-53) ---
    _mega53("acoustic_guitar", "Violão Acústico", "Dedilhadas (Mega-53)", "acoustic-guitar"),
    _mega53("electric_guitar", "Guitarra Elétrica", "Dedilhadas (Mega-53)", "electric-guitar"),
    _mega53("mandolin", "Bandolim (Mandolin)", "Dedilhadas (Mega-53)", "mandolin"),
    _mega53("banjo", "Banjo", "Dedilhadas (Mega-53)", "banjo"),
    _mega53("ukulele", "Ukulele", "Dedilhadas (Mega-53)", "ukulele"),
    _mega53("dobro", "Dobro / Resonator", "Dedilhadas (Mega-53)", "dobro"),
    _mega53("sitar", "Sitar", "Dedilhadas (Mega-53)", "sitar"),
    # --- Grupo 8: Percussão (BS-RoFormer Mega-53) ---
    _mega53("percussion", "Percussão (Geral)", "Percussão (Mega-53)", "percussion"),
    _mega53("congas", "Congas", "Percussão (Mega-53)", "congas"),
    _mega53("tambourine", "Pandeiro / Tambourine", "Percussão (Mega-53)", "tambourine"),
    _mega53("timpani", "Tímpanos", "Percussão (Mega-53)", "timpani"),
    _mega53("marimba", "Marimba", "Percussão (Mega-53)", "marimba"),
    _mega53("glockenspiel", "Glockenspiel", "Percussão (Mega-53)", "glockenspiel"),
    _mega53("bells", "Sinos / Bells", "Percussão (Mega-53)", "bells"),
    _mega53("triangle", "Triângulo", "Percussão (Mega-53)", "triangle"),
    # --- Grupo 9: De-Reverb & Utilidades de Estúdio ---
    StemSpec(
        id="dereverb_dry",
        label="Sem Reverb (Dry)",
        group="De-Reverb (Mel-RoFormer)",
        model_group="dereverb_anvuew",
        strategy="catalog_single",
        engine_label="Mel-RoFormer De-Reverb (Anvuew)",
        target_stem="noreverb",
        model_filename="dereverb_mel_band_roformer_anvuew_sdr_19.1729.ckpt",
    ),
    StemSpec(
        id="dereverb_wet",
        label="Somente Reverb",
        group="De-Reverb (Mel-RoFormer)",
        model_group="dereverb_anvuew",
        strategy="catalog_single",
        engine_label="Mel-RoFormer De-Reverb (Anvuew)",
        target_stem="reverb",
        model_filename="dereverb_mel_band_roformer_anvuew_sdr_19.1729.ckpt",
    ),
    StemSpec(
        id="crowd",
        label="Público / Plateia (Crowd)",
        group="Utilidades de Estúdio",
        model_group="crowd_aufr33",
        strategy="catalog_single",
        engine_label="Mel-RoFormer Crowd (Aufr33)",
        target_stem="crowd",
        model_filename="mel_band_roformer_crowd_aufr33_viperx_sdr_8.7144.ckpt",
    ),
]

STEM_BY_ID: Dict[str, StemSpec] = {spec.id: spec for spec in STEM_CATALOG}


@dataclass(frozen=True)
class ModelSpec:
    id: str
    name: str
    category: str
    stems_summary: str
    ckpt_rel_path: str
    yaml_rel_path: str
    estimated_size_bytes: int = 0
    model_filename: Optional[str] = None
    mega53_name: Optional[str] = None

    def to_dict(self) -> Dict[str, object]:
        return asdict(self)


_MEGA53_ESTIMATED_BYTES = 77_618_552  # ~74 MB (.ckpt + .yaml)

_CATALOG_MODEL_METADATA: Dict[str, tuple[str, str, str, str, int]] = {
    # model_group: (display_name, category, ckpt_filename, yaml_filename, estimated_size_bytes)
    "bs_roformer_sw": (
        "BS-RoFormer-SW (Principal 6-Stems)",
        "Principais e Especialistas",
        "BS-Roformer-SW.ckpt",
        "BS-Roformer-SW.yaml",
        699_416_805,
    ),
    "vocals_mel_band_roformer": (
        "Mel-Band RoFormer (Kimberley Jensen)",
        "Principais e Especialistas",
        "vocals_mel_band_roformer.ckpt",
        "vocals_mel_band_roformer.yaml",
        913_107_844,
    ),
    "vocals_karaoke": (
        "Mel-RoFormer Karaoke (Lead / Backing)",
        "Principais e Especialistas",
        "mel_band_roformer_karaoke_aufr33_viperx_sdr_10.1956.ckpt",
        "mel_band_roformer_karaoke_aufr33_viperx_sdr_10.1956_config.yaml",
        913_098_000,
    ),
    "vocals_male_female": (
        "BS-RoFormer Chorus (Masc / Fem)",
        "Principais e Especialistas",
        "model_chorus_bs_roformer_ep_267_sdr_24.1275.ckpt",
        "config_chorus_male_female_bs_roformer.yaml",
        527_123_000,
    ),
    "vocals_viperx": (
        "BS-RoFormer Viperx-1297 (Voz)",
        "Principais e Especialistas",
        "model_bs_roformer_ep_317_sdr_12.9755.ckpt",
        "model_bs_roformer_ep_317_sdr_12.9755.yaml",
        639_333_000,
    ),
    "drumsep": (
        "MDX23C DrumSep (Partes da Bateria)",
        "Principais e Especialistas",
        "MDX23C-DrumSep-aufr33-jarredou.ckpt",
        "config_drumsep_mdx23c.yaml",
        437_655_116,
    ),
    "dereverb_anvuew": (
        "Mel-RoFormer De-Reverb (Anvuew)",
        "Principais e Especialistas",
        "dereverb_mel_band_roformer_anvuew_sdr_19.1729.ckpt",
        "dereverb_mel_band_roformer_anvuew.yaml",
        913_109_000,
    ),
    "crowd_aufr33": (
        "Mel-RoFormer Crowd (Plateia)",
        "Principais e Especialistas",
        "mel_band_roformer_crowd_aufr33_viperx_sdr_8.7144.ckpt",
        "mel_band_roformer_crowd_aufr33_viperx_sdr_8.7144_config.yaml",
        913_098_000,
    ),
}


def _build_model_catalog() -> List[ModelSpec]:
    grouped_stems: Dict[str, List[StemSpec]] = {}
    order: List[str] = []
    for spec in STEM_CATALOG:
        if spec.model_group not in grouped_stems:
            grouped_stems[spec.model_group] = []
            order.append(spec.model_group)
        grouped_stems[spec.model_group].append(spec)

    models: List[ModelSpec] = []
    for mg in order:
        specs = grouped_stems[mg]
        first = specs[0]
        summary = ", ".join(s.label for s in specs)
        if mg in _CATALOG_MODEL_METADATA:
            name, cat, ckpt_fn, yaml_fn, est_bytes = _CATALOG_MODEL_METADATA[mg]
            models.append(
                ModelSpec(
                    id=mg,
                    name=name,
                    category=cat,
                    stems_summary=summary,
                    ckpt_rel_path=ckpt_fn,
                    yaml_rel_path=yaml_fn,
                    estimated_size_bytes=est_bytes,
                    model_filename=ckpt_fn,
                )
            )
        elif first.mega53_name is not None:
            mn = first.mega53_name
            models.append(
                ModelSpec(
                    id=mg,
                    name=f"{first.label} (Mega-53)",
                    category=first.group,
                    stems_summary=first.engine_label,
                    ckpt_rel_path=f"mega53/bs_mega_53stem_{mn}_mvsep.ckpt",
                    yaml_rel_path=f"mega53/bs_mega_53stem_{mn}_mvsep_config.yaml",
                    estimated_size_bytes=_MEGA53_ESTIMATED_BYTES,
                    mega53_name=mn,
                )
            )
    return models


MODEL_CATALOG: List[ModelSpec] = _build_model_catalog()
MODEL_BY_ID: Dict[str, ModelSpec] = {m.id: m for m in MODEL_CATALOG}


def get_stem_spec(stem_id: str) -> StemSpec:
    if stem_id not in STEM_BY_ID:
        raise KeyError(f"Stem desconhecido: '{stem_id}'")
    return STEM_BY_ID[stem_id]


def get_model_spec(model_id: str) -> ModelSpec:
    if model_id not in MODEL_BY_ID:
        raise KeyError(f"Modelo desconhecido: '{model_id}'")
    return MODEL_BY_ID[model_id]


def validate_same_model_group(stem_ids: Sequence[str]) -> List[StemSpec]:
    if not stem_ids:
        raise ValueError("Nenhum stem informado.")
    specs = [get_stem_spec(sid) for sid in stem_ids]
    first_group = specs[0].model_group
    for spec in specs[1:]:
        if spec.model_group != first_group:
            raise ValueError(
                f"Stems selecionados pertencem a modelos diferentes: "
                f"'{specs[0].id}' ({first_group}) vs '{spec.id}' ({spec.model_group})."
            )
    return specs
