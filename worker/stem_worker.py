#!/usr/bin/env python3
"""
Isolated audio stem separation worker for the Stem Splitter AU/VST3 plugin.

Communication protocol (JSON Lines on real stdout; all library logs go to stderr):
  {"event": "status", "stage": "init|waiting_cache|downloading|loading|separating|cached|done|error",
   "progress": 0..100, "message": "...", "output_wav": "...", "engine": "...", "cached": bool}
"""

from __future__ import annotations

import argparse
import contextlib
import fcntl
import hashlib
import json
import logging
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path
from typing import Callable, Dict, List, Optional, Tuple

# Preserve real stdout for clean JSON Lines output; send any stray library prints to stderr.
_JSON_STREAM = sys.stdout
sys.stdout = sys.stderr

# Ensure ffmpeg/ffprobe from the user's pipeline venvs are discoverable even from Logic Pro's minimal GUI PATH.
_EXTRA_BIN_DIRS = [
    "/Users/danielzivko/.gemini/antigravity/scratch/music_pipeline/venv_sep/bin",
    "/Users/danielzivko/.gemini/antigravity/scratch/music_pipeline/venv/bin",
    "/usr/local/bin",
    "/opt/homebrew/bin",
]
_current_path = os.environ.get("PATH", "")
_path_parts = [p for p in _current_path.split(":") if p]
for _d in reversed(_EXTRA_BIN_DIRS):
    if os.path.isdir(_d) and _d not in _path_parts:
        _path_parts.insert(0, _d)
os.environ["PATH"] = ":".join(_path_parts)

from model_registry import (  # noqa: E402
    HF_MEGA53_BASE_URL,
    MODEL_CATALOG,
    STEM_CATALOG,
    ModelSpec,
    StemSpec,
    get_model_spec,
    get_stem_spec,
    validate_same_model_group,
)

DEFAULT_MODELS_DIR = "/Users/danielzivko/.gemini/antigravity/scratch/music_pipeline/models/audio-separator"
DEFAULT_CACHE_DIR = os.path.expanduser("~/Library/Caches/DanielZivkoAudio/StemSplitter")

# Progress window mapping for multi-stage operations
_PROGRESS_RANGE: Tuple[float, float] = (0.0, 100.0)
_PROGRESS_LABEL: str = "Separando..."
_PROGRESS_STAGE: str = "separating"
_DOWNLOAD_ONLY_MODE: bool = False


def emit(
    stage: str,
    progress: float,
    message: str,
    *,
    output_wav: Optional[str] = None,
    output_wavs: Optional[List[str]] = None,
    engine: Optional[str] = None,
    cached: bool = False,
) -> None:
    payload: Dict[str, object] = {
        "event": "status",
        "stage": stage,
        "progress": max(0, min(100, int(round(progress)))),
        "message": message,
        "cached": cached,
    }
    if output_wav is not None:
        payload["output_wav"] = output_wav
    if output_wavs is not None:
        payload["output_wavs"] = output_wavs
    if engine is not None:
        payload["engine"] = engine
    _JSON_STREAM.write(json.dumps(payload, ensure_ascii=False) + "\n")
    _JSON_STREAM.flush()


def compute_audio_fingerprint(audio_path: Path) -> str:
    """Fast deterministic fingerprint (size + mtime_ns + head/mid/tail 64 KB chunks)."""
    st = audio_path.stat()
    h = hashlib.sha256()
    h.update(str(st.st_size).encode())
    h.update(str(st.st_mtime_ns).encode())
    chunk = 65536
    with audio_path.open("rb") as f:
        if st.st_size <= chunk * 3:
            h.update(f.read())
        else:
            h.update(f.read(chunk))
            f.seek(st.st_size // 2)
            h.update(f.read(chunk))
            f.seek(max(0, st.st_size - chunk))
            h.update(f.read(chunk))
    return h.hexdigest()[:16]


def sanitize_name(name: str) -> str:
    cleaned = re.sub(r"[^A-Za-z0-9._-]+", "_", name).strip("_")
    return cleaned[:48] or "audio"


def normalize_stem_key(raw: str) -> str:
    key = raw.strip().lower().replace("-", "_").replace(" ", "_")
    aliases = {
        "vocals": "vocals",
        "vocal": "vocals",
        "instrumental": "instrumental",
        "no_vocals": "instrumental",
        "inst": "instrumental",
        "other": "other",
        "guitar": "guitar",
        "piano": "piano",
        "bass": "bass",
        "drums": "drums",
        "kick": "kick",
        "snare": "snare",
        "toms": "toms",
        "hh": "hh",
        "hihat": "hh",
        "hi_hat": "hh",
        "ride": "ride",
        "crash": "crash",
        "male": "male",
        "female": "female",
        "noreverb": "noreverb",
        "no_reverb": "noreverb",
        "dry": "noreverb",
        "reverb": "reverb",
        "crowd": "crowd",
        "no_crowd": "no_crowd",
    }
    return aliases.get(key, key)


def extract_stem_key_from_filename(filepath: str) -> str:
    """Parse stem label from audio-separator output name `<base>_(<Stem>)_<model>.wav`."""
    basename = os.path.basename(filepath)
    matches = re.findall(r"_\(([^)]+)\)_", basename)
    if matches:
        return normalize_stem_key(matches[-1])
    stem_only = os.path.splitext(basename)[0]
    return normalize_stem_key(stem_only)


def _install_tqdm_hook() -> None:
    """Patch tqdm used inside audio_separator (both model downloads and chunk inference) to stream JSON progress."""
    from audio_separator.separator import separator as sep_mod
    from audio_separator.separator.architectures import mdxc_separator as mdxc_mod

    class ProgressTqdm:
        def __init__(self, iterable=None, *args, total=None, unit=None, **kwargs):
            self._iterable = iterable
            self._unit = unit or ""
            if total is None and iterable is not None:
                try:
                    total = len(iterable)
                except TypeError:
                    total = 0
            self._total = total or 0
            self._n = 0
            self._last_pct = -1

        def __iter__(self):
            start_p, end_p = _PROGRESS_RANGE
            if self._iterable is None:
                return
            for idx, item in enumerate(self._iterable, start=1):
                yield item
                self._n = idx
                if self._total > 0:
                    frac = idx / self._total
                    pct = start_p + (end_p - start_p) * frac
                    emit(
                        _PROGRESS_STAGE,
                        pct,
                        f"{_PROGRESS_LABEL} ({idx}/{self._total})",
                    )

        def update(self, n=1):
            self._n += n
            if self._total <= 0:
                return
            frac = min(1.0, self._n / self._total)
            if self._unit == "iB":
                # Streaming model file download from audio-separator
                pct_int = int(frac * 100)
                if pct_int != self._last_pct:
                    self._last_pct = pct_int
                    mb_done = self._n / (1024 * 1024)
                    mb_tot = self._total / (1024 * 1024)
                    start_p, end_p = _PROGRESS_RANGE
                    dl_end = end_p if _DOWNLOAD_ONLY_MODE else (start_p + (end_p - start_p) * 0.35)
                    pct = start_p + (dl_end - start_p) * frac
                    emit(
                        "downloading",
                        pct,
                        f"Baixando modelo ({mb_done:.1f}/{mb_tot:.1f} MB)...",
                    )
            else:
                start_p, end_p = _PROGRESS_RANGE
                pct = start_p + (end_p - start_p) * frac
                pct_int = int(pct)
                if pct_int != self._last_pct:
                    self._last_pct = pct_int
                    emit(_PROGRESS_STAGE, pct, _PROGRESS_LABEL)

        def close(self):
            pass

        def __enter__(self):
            return self

        def __exit__(self, exc_type, exc_val, exc_tb):
            self.close()

    if not getattr(mdxc_mod, "_stem_splitter_patched", False):
        mdxc_mod.tqdm = ProgressTqdm
        mdxc_mod._stem_splitter_patched = True
    if not getattr(sep_mod, "_stem_splitter_patched", False):
        sep_mod.tqdm = ProgressTqdm
        sep_mod._stem_splitter_patched = True


def download_file_atomic(url: str, dest: Path, label: str, progress_range: Tuple[float, float]) -> None:
    if dest.exists() and dest.stat().st_size > 0:
        return
    import requests

    dest.parent.mkdir(parents=True, exist_ok=True)
    tmp_path = dest.with_suffix(dest.suffix + f".part.{os.getpid()}")
    start_p, end_p = progress_range
    emit("downloading", start_p, f"Baixando {label}...")
    try:
        with requests.get(url, stream=True, timeout=60) as resp:
            resp.raise_for_status()
            total = int(resp.headers.get("content-length") or 0)
            downloaded = 0
            last_emitted = -1
            with tmp_path.open("wb") as f:
                for chunk in resp.iter_content(chunk_size=1024 * 256):
                    if not chunk:
                        continue
                    f.write(chunk)
                    downloaded += len(chunk)
                    if total > 0:
                        pct = start_p + (end_p - start_p) * (downloaded / total)
                        ipct = int(pct)
                        if ipct != last_emitted:
                            last_emitted = ipct
                            mb_done = downloaded / (1024 * 1024)
                            mb_tot = total / (1024 * 1024)
                            emit(
                                "downloading",
                                pct,
                                f"Baixando {label} ({mb_done:.1f}/{mb_tot:.1f} MB)...",
                            )
        os.replace(tmp_path, dest)
    finally:
        if tmp_path.exists():
            try:
                tmp_path.unlink()
            except OSError:
                pass


def ensure_mega53_files(mega_name: str, models_dir: Path, progress_range: Tuple[float, float]) -> Tuple[Path, Path]:
    mega_dir = models_dir / "mega53"
    ckpt_name = f"bs_mega_53stem_{mega_name}_mvsep.ckpt"
    yaml_name = f"bs_mega_53stem_{mega_name}_mvsep_config.yaml"
    ckpt_path = mega_dir / ckpt_name
    yaml_path = mega_dir / yaml_name

    p0, p1 = progress_range
    p_mid = p0 + (p1 - p0) * 0.1
    download_file_atomic(f"{HF_MEGA53_BASE_URL}/{yaml_name}", yaml_path, f"config {mega_name}", (p0, p_mid))
    download_file_atomic(f"{HF_MEGA53_BASE_URL}/{ckpt_name}", ckpt_path, f"modelo {mega_name}", (p_mid, p1))
    return ckpt_path, yaml_path


@contextlib.contextmanager
def directory_lock(lock_file: Path):
    lock_file.parent.mkdir(parents=True, exist_ok=True)
    with lock_file.open("w") as fp:
        try:
            fcntl.flock(fp.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            emit("waiting_cache", 5, "Aguardando outra instância concluir a separação...")
            fcntl.flock(fp.fileno(), fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(fp.fileno(), fcntl.LOCK_UN)


def read_manifest(target_dir: Path) -> Optional[Dict[str, str]]:
    manifest_path = target_dir / "manifest.json"
    if not manifest_path.exists():
        return None
    try:
        data = json.loads(manifest_path.read_text(encoding="utf-8"))
        stems = data.get("stems", {})
        if not isinstance(stems, dict) or not stems:
            return None
        resolved: Dict[str, str] = {}
        for k, rel_name in stems.items():
            full = target_dir / rel_name
            if not full.exists() or full.stat().st_size == 0:
                return None
            resolved[k] = str(full)
        return resolved
    except Exception:
        return None


def write_manifest_atomic(target_dir: Path, stems_map: Dict[str, str], meta: Dict[str, object]) -> None:
    rel_map = {k: os.path.basename(v) for k, v in stems_map.items()}
    payload = {"meta": meta, "stems": rel_map}
    tmp = target_dir / f"manifest.json.tmp.{os.getpid()}"
    tmp.write_text(json.dumps(payload, indent=2, ensure_ascii=False), encoding="utf-8")
    os.replace(tmp, target_dir / "manifest.json")


def _run_audio_separator_call(
    *,
    audio_path: str,
    models_dir: Path,
    work_dir: Path,
    overlap: int,
    model_filename: Optional[str] = None,
    custom_ckpt: Optional[Path] = None,
    custom_yaml: Optional[Path] = None,
    force_cpu: bool = False,
) -> List[str]:
    if force_cpu:
        os.environ["AUDIO_SEPARATOR_FORCE_CPU"] = "1"
    else:
        os.environ.pop("AUDIO_SEPARATOR_FORCE_CPU", None)

    from audio_separator.separator import Separator

    _install_tqdm_hook()

    mdxc_params = {
        "segment_size": 256,
        "override_model_segment_size": False,
        "batch_size": 1,
        "overlap": overlap,
        "pitch_shift": 0,
    }

    sep = Separator(
        log_level=logging.WARNING,
        model_file_dir=str(models_dir),
        output_dir=str(work_dir),
        output_format="WAV",
        normalization_threshold=0.9,
        amplification_threshold=0.0,
        use_soundfile=True,
        mdxc_params=mdxc_params,
    )

    if custom_ckpt is not None and custom_yaml is not None:
        from audio_separator.separator.architectures.mdxc_separator import MDXCSeparator

        model_data = sep.load_model_data_from_yaml(str(custom_yaml))
        model_data["is_roformer"] = True
        common_params = {
            "logger": sep.logger,
            "log_level": sep.log_level,
            "torch_device": sep.torch_device,
            "torch_device_cpu": sep.torch_device_cpu,
            "torch_device_mps": sep.torch_device_mps,
            "onnx_execution_provider": sep.onnx_execution_provider,
            "model_name": custom_ckpt.stem,
            "model_path": str(custom_ckpt),
            "model_data": model_data,
            "output_format": sep.output_format,
            "output_bitrate": sep.output_bitrate,
            "output_dir": sep.output_dir,
            "normalization_threshold": sep.normalization_threshold,
            "amplification_threshold": sep.amplification_threshold,
            "output_single_stem": sep.output_single_stem,
            "invert_using_spec": sep.invert_using_spec,
            "sample_rate": sep.sample_rate,
            "use_soundfile": sep.use_soundfile,
            "use_autocast": sep.use_autocast,
            "use_native_fp16": sep.use_native_fp16,
            "use_torch_compile": sep.use_torch_compile,
        }
        sep.model_instance = MDXCSeparator(common_config=common_params, arch_config=mdxc_params)
        raw_outputs = sep.model_instance.separate(audio_path)
    else:
        assert model_filename is not None
        sep.load_model(model_filename=model_filename)
        raw_outputs = sep.separate(audio_path)

    resolved = []
    for p in raw_outputs:
        full = p if os.path.isabs(p) else os.path.join(str(work_dir), p)
        if os.path.exists(full):
            resolved.append(full)
    return resolved


def run_model_cached(
    *,
    audio_path: Path,
    audio_cache_root: Path,
    cache_bucket: str,
    models_dir: Path,
    overlap: int,
    engine_label: str,
    progress_range: Tuple[float, float],
    model_filename: Optional[str] = None,
    fallback_model_filename: Optional[str] = None,
    mega53_name: Optional[str] = None,
) -> Tuple[Dict[str, str], bool]:
    """Run a model with shared cache + lock + MPS-to-CPU fallback. Returns (stems_map, from_cache)."""
    global _PROGRESS_RANGE, _PROGRESS_LABEL, _PROGRESS_STAGE

    target_dir = audio_cache_root / f"{cache_bucket}_ov{overlap}"
    lock_file = audio_cache_root / f"{cache_bucket}_ov{overlap}.lock"

    # Fast lock-free check
    existing = read_manifest(target_dir)
    if existing is not None:
        return existing, True

    with directory_lock(lock_file):
        existing = read_manifest(target_dir)
        if existing is not None:
            return existing, True

        p0, p1 = progress_range
        custom_ckpt: Optional[Path] = None
        custom_yaml: Optional[Path] = None
        active_model = model_filename

        if mega53_name is not None:
            dl_end = p0 + (p1 - p0) * 0.25
            custom_ckpt, custom_yaml = ensure_mega53_files(mega53_name, models_dir, (p0, dl_end))
            p0 = dl_end

        emit("loading", p0, f"Carregando {engine_label}...")
        _PROGRESS_RANGE = (p0, p1)
        _PROGRESS_LABEL = f"Separando ({engine_label})"
        _PROGRESS_STAGE = "separating"

        target_dir.mkdir(parents=True, exist_ok=True)
        work_dir = Path(tempfile.mkdtemp(prefix="work_", dir=str(audio_cache_root)))

        try:
            try:
                raw_files = _run_audio_separator_call(
                    audio_path=str(audio_path),
                    models_dir=models_dir,
                    work_dir=work_dir,
                    overlap=overlap,
                    model_filename=active_model,
                    custom_ckpt=custom_ckpt,
                    custom_yaml=custom_yaml,
                    force_cpu=False,
                )
            except Exception as first_err:
                err_txt = str(first_err).lower()
                # Fallback to local vocal checkpoint if offline during catalog download
                if (
                    fallback_model_filename
                    and (models_dir / fallback_model_filename).exists()
                    and any(k in err_txt for k in ("connection", "timeout", "name resolution", "download", "http", "ssl"))
                ):
                    emit("loading", p0, f"Sem internet — usando fallback local ({fallback_model_filename})...")
                    active_model = fallback_model_filename
                    raw_files = _run_audio_separator_call(
                        audio_path=str(audio_path),
                        models_dir=models_dir,
                        work_dir=work_dir,
                        overlap=overlap,
                        model_filename=active_model,
                        force_cpu=False,
                    )
                else:
                    # Automatic fallback to CPU if MPS runs out of memory or hits an unsupported op
                    emit("loading", p0, f"Fallback automático para CPU ({engine_label})...")
                    for leftover in work_dir.glob("*"):
                        leftover.unlink(missing_ok=True)
                    raw_files = _run_audio_separator_call(
                        audio_path=str(audio_path),
                        models_dir=models_dir,
                        work_dir=work_dir,
                        overlap=overlap,
                        model_filename=active_model,
                        custom_ckpt=custom_ckpt,
                        custom_yaml=custom_yaml,
                        force_cpu=True,
                    )

            stems_map: Dict[str, str] = {}
            for rf in raw_files:
                skey = extract_stem_key_from_filename(rf)
                dest_wav = target_dir / f"{skey}.wav"
                shutil.move(rf, dest_wav)
                stems_map[skey] = str(dest_wav)

            if not stems_map:
                raise RuntimeError(f"Nenhum arquivo WAV foi gerado por {engine_label}.")

            write_manifest_atomic(
                target_dir,
                stems_map,
                {
                    "engine": engine_label,
                    "overlap": overlap,
                    "source_audio": str(audio_path),
                    "model_filename": active_model or (custom_ckpt.name if custom_ckpt else ""),
                },
            )
            return stems_map, False
        finally:
            shutil.rmtree(work_dir, ignore_errors=True)


def pick_stem_from_map(stems_map: Dict[str, str], target_key: str) -> str:
    norm_target = normalize_stem_key(target_key)
    if norm_target in stems_map:
        return stems_map[norm_target]
    # Common fallback alias (e.g., vocals_mel_band_roformer outputs 'vocals' and 'other' for instrumental)
    if norm_target == "instrumental" and "other" in stems_map:
        return stems_map["other"]
    if norm_target == "other" and "instrumental" in stems_map:
        return stems_map["instrumental"]
    # Partial match fallback (e.g., hyphen vs underscore in mega53 stem names)
    compact = norm_target.replace("_", "").replace("-", "")
    for k, v in stems_map.items():
        if k.replace("_", "").replace("-", "") == compact:
            return v
    raise KeyError(f"Stem '{target_key}' não encontrado na saída do modelo. Disponíveis: {list(stems_map.keys())}")


def mix_stems_cached(
    *,
    audio_path: Path,
    audio_cache_root: Path,
    specs: List[StemSpec],
    stem_wavs: List[str],
    overlap: int,
) -> Path:
    """Sum multiple phase-coherent stems from the same model run into a deterministic cached WAV."""
    import numpy as np
    import soundfile as sf

    mixes_dir = audio_cache_root / "mixes"
    mixes_dir.mkdir(parents=True, exist_ok=True)

    canonical_ids = sorted({s.id for s in specs})
    ids_slug = "+".join(canonical_ids)
    mix_filename = f"{sanitize_name(audio_path.stem)}_{sanitize_name(ids_slug)}_ov{overlap}.wav"
    mix_path = mixes_dir / mix_filename
    lock_file = mixes_dir / f"{sanitize_name(ids_slug)}_ov{overlap}.lock"

    src_paths = [Path(p) for p in stem_wavs]
    latest_src_mtime = max(p.stat().st_mtime_ns for p in src_paths)

    if mix_path.exists() and mix_path.stat().st_size > 0 and mix_path.stat().st_mtime_ns >= latest_src_mtime:
        return mix_path

    with directory_lock(lock_file):
        if mix_path.exists() and mix_path.stat().st_size > 0 and mix_path.stat().st_mtime_ns >= latest_src_mtime:
            return mix_path

        emit("separating", 98, f"Combinando {len(src_paths)} stems selecionados...")

        arrays: List[Tuple[np.ndarray, int]] = []
        max_frames = 0
        max_channels = 1
        target_sr = 44100

        for idx, p in enumerate(src_paths):
            data, sr = sf.read(str(p), dtype="float32", always_2d=True)
            if idx == 0:
                target_sr = int(sr)
            max_frames = max(max_frames, int(data.shape[0]))
            max_channels = max(max_channels, int(data.shape[1]))
            arrays.append((data, int(sr)))

        mixed = np.zeros((max_frames, max_channels), dtype=np.float32)
        for data, _sr in arrays:
            frames, ch = data.shape
            if ch == max_channels:
                mixed[:frames, :] += data
            elif ch == 1 and max_channels > 1:
                mixed[:frames, :] += np.repeat(data, max_channels, axis=1)
            else:
                mixed[:frames, :ch] += data[:, :max_channels]

        peak = float(np.max(np.abs(mixed))) if mixed.size > 0 else 0.0
        if peak > 0.995:
            mixed *= np.float32(0.995 / peak)

        tmp_path = mix_path.with_suffix(f".tmp.{os.getpid()}.wav")
        try:
            sf.write(str(tmp_path), mixed, target_sr, subtype="PCM_24", format="WAV")
            os.replace(tmp_path, mix_path)
        finally:
            if tmp_path.exists():
                try:
                    tmp_path.unlink()
                except OSError:
                    pass

    return mix_path


def _resolve_model_stems_map(
    *,
    spec: StemSpec,
    audio_path: Path,
    audio_cache_root: Path,
    overlap: int,
    models_dir: Path,
    in_memory_cache: Dict[str, Tuple[Dict[str, str], bool]],
) -> Tuple[Dict[str, str], bool]:
    """Run the underlying separation engine for `spec.model_group` AT MOST ONCE per invocation."""
    if spec.model_group in in_memory_cache:
        return in_memory_cache[spec.model_group]

    if spec.strategy == "bs_roformer_sw":
        res = run_model_cached(
            audio_path=audio_path,
            audio_cache_root=audio_cache_root,
            cache_bucket="bs_roformer_sw",
            models_dir=models_dir,
            overlap=overlap,
            engine_label=spec.engine_label,
            progress_range=(5.0, 96.0),
            model_filename=spec.model_filename,
        )
        in_memory_cache[spec.model_group] = res
        return res

    if spec.strategy == "catalog_single":
        assert spec.model_filename is not None
        bucket = sanitize_name(Path(spec.model_filename).stem)
        res = run_model_cached(
            audio_path=audio_path,
            audio_cache_root=audio_cache_root,
            cache_bucket=bucket,
            models_dir=models_dir,
            overlap=overlap,
            engine_label=spec.engine_label,
            progress_range=(5.0, 96.0),
            model_filename=spec.model_filename,
            fallback_model_filename=spec.fallback_model_filename,
        )
        in_memory_cache[spec.model_group] = res
        return res

    if spec.strategy == "hf_mega53":
        assert spec.mega53_name is not None
        bucket = f"mega53_{sanitize_name(spec.mega53_name)}"
        res = run_model_cached(
            audio_path=audio_path,
            audio_cache_root=audio_cache_root,
            cache_bucket=bucket,
            models_dir=models_dir,
            overlap=overlap,
            engine_label=spec.engine_label,
            progress_range=(5.0, 96.0),
            mega53_name=spec.mega53_name,
        )
        in_memory_cache[spec.model_group] = res
        return res

    if spec.strategy == "two_stage":
        assert spec.stage1_stem_id is not None and spec.model_filename is not None
        stage1_spec = get_stem_spec(spec.stage1_stem_id)
        if stage1_spec.strategy == "bs_roformer_sw":
            s1_bucket = "bs_roformer_sw"
        else:
            assert stage1_spec.model_filename is not None
            s1_bucket = sanitize_name(Path(stage1_spec.model_filename).stem)

        s1_map, s1_cached = run_model_cached(
            audio_path=audio_path,
            audio_cache_root=audio_cache_root,
            cache_bucket=s1_bucket,
            models_dir=models_dir,
            overlap=overlap,
            engine_label=f"Etapa 1/2: {stage1_spec.engine_label}",
            progress_range=(5.0, 50.0),
            model_filename=stage1_spec.model_filename,
            fallback_model_filename=stage1_spec.fallback_model_filename,
        )
        stage1_wav = Path(pick_stem_from_map(s1_map, stage1_spec.target_stem))

        s2_bucket = f"{s1_bucket}_to_{sanitize_name(Path(spec.model_filename).stem)}"
        s2_start = 10.0 if s1_cached else 52.0
        s2_map, s2_cached = run_model_cached(
            audio_path=stage1_wav,
            audio_cache_root=audio_cache_root,
            cache_bucket=s2_bucket,
            models_dir=models_dir,
            overlap=overlap,
            engine_label=f"Etapa 2/2: {Path(spec.model_filename).stem}",
            progress_range=(s2_start, 96.0),
            model_filename=spec.model_filename,
        )
        res = (s2_map, (s1_cached and s2_cached))
        in_memory_cache[spec.model_group] = res
        return res

    raise ValueError(f"Estratégia não suportada: {spec.strategy}")


def separate_stems(
    audio_path: Path,
    stem_ids: List[str],
    overlap: int,
    cache_dir: Path,
    models_dir: Path,
) -> Tuple[str, List[str], str, bool]:
    # Preserve order while deduplicating
    unique_ids: List[str] = []
    for sid in stem_ids:
        cleaned = sid.strip()
        if cleaned and cleaned not in unique_ids:
            unique_ids.append(cleaned)

    specs = validate_same_model_group(unique_ids)
    primary = specs[0]

    fp = compute_audio_fingerprint(audio_path)
    audio_cache_root = cache_dir / f"{sanitize_name(audio_path.stem)}_{fp}"
    audio_cache_root.mkdir(parents=True, exist_ok=True)

    labels_summary = " + ".join(s.label for s in specs)
    emit(
        "init",
        2,
        f"Preparando {labels_summary} ({primary.engine_label})...",
        engine=primary.engine_label,
    )

    in_memory_cache: Dict[str, Tuple[Dict[str, str], bool]] = {}
    stems_map, from_cache = _resolve_model_stems_map(
        spec=primary,
        audio_path=audio_path,
        audio_cache_root=audio_cache_root,
        overlap=overlap,
        models_dir=models_dir,
        in_memory_cache=in_memory_cache,
    )

    selected_wavs = [pick_stem_from_map(stems_map, s.target_stem) for s in specs]

    if len(selected_wavs) == 1:
        return selected_wavs[0], selected_wavs, primary.engine_label, from_cache

    mix_wav = mix_stems_cached(
        audio_path=audio_path,
        audio_cache_root=audio_cache_root,
        specs=specs,
        stem_wavs=selected_wavs,
        overlap=overlap,
    )
    return str(mix_wav), selected_wavs, primary.engine_label, from_cache


def list_models_status(models_dir: Path) -> List[Dict[str, object]]:
    out: List[Dict[str, object]] = []
    for m in MODEL_CATALOG:
        ckpt = models_dir / m.ckpt_rel_path
        yaml_p = models_dir / m.yaml_rel_path
        downloaded = ckpt.exists() and ckpt.stat().st_size > 0
        size_bytes = ckpt.stat().st_size if downloaded else 0
        if downloaded and yaml_p.exists():
            size_bytes += yaml_p.stat().st_size
        entry = m.to_dict()
        entry["downloaded"] = downloaded
        entry["size_bytes"] = size_bytes
        out.append(entry)
    return out


def delete_model_by_id(model_id: str, models_dir: Path) -> bool:
    m: ModelSpec = get_model_spec(model_id)
    removed_any = False
    for rel in (m.ckpt_rel_path, m.yaml_rel_path):
        p = models_dir / rel
        if p.exists():
            p.unlink()
            removed_any = True
        for part in p.parent.glob(p.name + ".part.*"):
            try:
                part.unlink()
            except OSError:
                pass
    return removed_any


def download_model_by_id(model_id: str, models_dir: Path) -> None:
    global _PROGRESS_RANGE, _PROGRESS_LABEL, _PROGRESS_STAGE, _DOWNLOAD_ONLY_MODE
    import signal

    m: ModelSpec = get_model_spec(model_id)
    models_dir.mkdir(parents=True, exist_ok=True)

    ckpt_path = models_dir / m.ckpt_rel_path
    yaml_path = models_dir / m.yaml_rel_path
    had_ckpt_before = ckpt_path.exists() and ckpt_path.stat().st_size > 0
    had_yaml_before = yaml_path.exists() and yaml_path.stat().st_size > 0

    def _handle_sigterm(_signum, _frame):
        raise KeyboardInterrupt()

    prev_handler = signal.signal(signal.SIGTERM, _handle_sigterm)

    try:
        emit("downloading", 1, f"Preparando download de {m.name}...", engine=m.name)
        if m.mega53_name is not None:
            ensure_mega53_files(m.mega53_name, models_dir, (2.0, 99.0))
        else:
            assert m.model_filename is not None
            from audio_separator.separator import Separator

            _install_tqdm_hook()
            _DOWNLOAD_ONLY_MODE = True
            _PROGRESS_RANGE = (2.0, 99.0)
            _PROGRESS_LABEL = f"Baixando {m.name}"
            _PROGRESS_STAGE = "downloading"

            sep = Separator(
                log_level=logging.WARNING,
                model_file_dir=str(models_dir),
                output_dir=str(models_dir),
            )
            sep.download_model_files(m.model_filename)
        emit("done", 100, f"Modelo baixado: {m.name}", engine=m.name)
    except KeyboardInterrupt:
        # Clean up partial files created during an interrupted download
        if not had_ckpt_before and ckpt_path.exists():
            try:
                ckpt_path.unlink()
            except OSError:
                pass
        if not had_yaml_before and yaml_path.exists():
            try:
                yaml_path.unlink()
            except OSError:
                pass
        raise
    finally:
        _DOWNLOAD_ONLY_MODE = False
        signal.signal(signal.SIGTERM, prev_handler)


def main() -> int:
    parser = argparse.ArgumentParser(description="Stem Splitter Worker CLI")
    parser.add_argument("--list-stems", action="store_true", help="Imprime o catálogo JSON de stems e sai")
    parser.add_argument("--list-models", action="store_true", help="Imprime o catálogo JSON de modelos e status em disco")
    parser.add_argument("--download-model", type=str, help="Baixa um modelo específico por ID (ver --list-models)")
    parser.add_argument("--delete-model", type=str, help="Remove um modelo baixado por ID")
    parser.add_argument("--audio", type=str, help="Caminho para o arquivo de áudio de entrada")
    parser.add_argument("--stem", type=str, help="ID de um stem desejado (compatibilidade)")
    parser.add_argument("--stems", type=str, help="Lista separada por vírgula de IDs de stems do mesmo modelo")
    parser.add_argument("--overlap", type=int, default=2, choices=[2, 4, 8], help="Overlap de inferência MDXC")
    parser.add_argument("--cache-dir", type=str, default=DEFAULT_CACHE_DIR, help="Diretório do cache compartilhado")
    parser.add_argument("--models-dir", type=str, default=DEFAULT_MODELS_DIR, help="Diretório de checkpoints")
    args = parser.parse_args()

    models_dir = Path(args.models_dir).expanduser()

    if args.list_stems:
        _JSON_STREAM.write(json.dumps([s.to_dict() for s in STEM_CATALOG], ensure_ascii=False, indent=2) + "\n")
        _JSON_STREAM.flush()
        return 0

    if args.list_models:
        _JSON_STREAM.write(json.dumps(list_models_status(models_dir), ensure_ascii=False, indent=2) + "\n")
        _JSON_STREAM.flush()
        return 0

    if args.delete_model:
        try:
            delete_model_by_id(args.delete_model, models_dir)
            emit("done", 100, f"Modelo removido: {args.delete_model}")
            return 0
        except Exception as exc:
            emit("error", 0, f"Erro ao remover modelo: {exc}")
            return 1

    if args.download_model:
        try:
            download_model_by_id(args.download_model, models_dir)
            return 0
        except KeyboardInterrupt:
            emit("error", 0, "Download cancelado.")
            return 130
        except Exception as exc:
            emit("error", 0, f"Erro no download: {exc}")
            return 1

    stem_ids: List[str] = []
    if args.stems:
        stem_ids.extend([s.strip() for s in args.stems.split(",") if s.strip()])
    if args.stem:
        stem_ids.extend([s.strip() for s in args.stem.split(",") if s.strip()])

    if not args.audio or not stem_ids:
        emit("error", 0, "Argumentos --audio e --stems (ou --stem) são obrigatórios.")
        return 2

    audio_path = Path(args.audio).expanduser().resolve()
    if not audio_path.exists():
        emit("error", 0, f"Arquivo de áudio não encontrado: {audio_path}")
        return 2

    cache_dir = Path(args.cache_dir).expanduser()
    models_dir.mkdir(parents=True, exist_ok=True)

    try:
        out_wav, out_wavs, engine_label, from_cache = separate_stems(
            audio_path=audio_path,
            stem_ids=stem_ids,
            overlap=args.overlap,
            cache_dir=cache_dir,
            models_dir=models_dir,
        )
        suffix = f" • {len(out_wavs)} stems" if len(out_wavs) > 1 else ""
        if from_cache:
            emit(
                "cached",
                100,
                f"Carregado do cache ({engine_label}{suffix})",
                output_wav=out_wav,
                output_wavs=out_wavs,
                engine=engine_label,
                cached=True,
            )
        else:
            emit(
                "done",
                100,
                f"Pronto ({engine_label}{suffix})",
                output_wav=out_wav,
                output_wavs=out_wavs,
                engine=engine_label,
                cached=False,
            )
        return 0
    except KeyboardInterrupt:
        emit("error", 0, "Separação cancelada.")
        return 130
    except Exception as exc:
        emit("error", 0, f"Erro na separação: {exc}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
