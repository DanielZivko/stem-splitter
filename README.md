# Stem Splitter

**Stem Splitter** is a local AI stem-separation plugin (**AU / VST3 / Standalone**) powered by top-rated 2026 RoFormer & MDX23C models. It runs 100% locally on your GPU (with automatic CPU fallback), syncs separated stems sample-accurately to your DAW's transport, and features deep workflow integration with **Logic Pro**.

> *Vibe Coded With Antigravity*

---

## Key Features

- **63 Stems across 49 State-of-the-Art Models**:
  - **BS-RoFormer-SW (6-stem core)**: Vocals, Guitar/Acoustic, Piano/Keys, Bass, Drums, and Other in a single pass.
  - **Vocal Specialists**: Mel-Band RoFormer (Kimberley Jensen), BS-RoFormer Viperx-1297, Mel-RoFormer Karaoke (Lead / Backing Vocals), and BS-RoFormer Chorus (Male / Female Vocals).
  - **Drum Part Separation**: Two-stage `BS-RoFormer-SW → MDX23C DrumSep` for Kick, Snare, Toms, Hi-Hat, Ride, and Crash.
  - **BS-RoFormer Mega-53 (41 Individual Instruments)**: Strings, Brass, Woodwinds, Synths/Organs/Accordion, Plucked Strings, and Percussion.
  - **Studio Utilities**: Mel-RoFormer De-Reverb (Dry / Wet Reverb) and Mel-RoFormer Crowd.
- **Smart Multi-Stem Selection (Single-Pass Engine)**:
  - Select multiple stems within the same separation model (e.g., *Vocals + Guitar + Piano* or *Kick + Snare + Hi-Hat*).
  - The underlying neural network executes **only once** (or **0 times** on a cache hit) and automatically generates a phase-coherent combined WAV alongside the individual stems.
- **Built-in Models Manager**:
  - Inspect all 49 models directly from the plugin header (**Modelos** button), filter by *All / Downloaded / Available*, see exact storage footprint per model and total disk usage, download with live progress + cancel, or safely delete checkpoints (`.ckpt` + `.yaml`).
- **Smart Logic Pro Integration**:
  - Automatically detects the active `.logicx` project and scans `Audio Files` / `Bounces`.
  - **Click-to-Select Region Sync**: While the plugin is open in Logic Pro, clicking an audio region in the Tracks area or Project Audio Browser automatically selects the matching audio file in the plugin.
  - **DAW-Synced Playback & Drag-and-Drop**: Lock-free real-time playback locked to your DAW's playhead (with playhead start-offset snapping and gain control). Drag the **Arrastar WAV** pill directly onto a Logic audio track (hold **Shift** or right-click for individual stem tracks when multi-selecting).
- **Shared Project Cache**:
  - Separated stems are cached by deterministic audio fingerprint (`StemSplitter_Cache`), so switching stems or reopening a project loads instantaneously without re-running inference.

---

## Available Models & Storage Sizes

| Model | Stems | Approximate Size |
| :--- | :--- | ---: |
| **BS-RoFormer-SW** *(Primary 6-Stem)* | Vocals, Guitar/Acoustic, Piano/Keys, Bass, Drums, Other | 667 MB |
| **Mel-Band RoFormer** *(Kimberley Jensen)* | Full Vocals, Instrumental | 871 MB |
| **Mel-RoFormer Karaoke** *(Aufr33 & Viperx)* | Lead Vocals, Backing Vocals | 871 MB |
| **BS-RoFormer Chorus** *(Male / Female)* | Male Vocals, Female Vocals | 503 MB |
| **BS-RoFormer Viperx-1297** | Full Vocals (Alternative) | 610 MB |
| **MDX23C DrumSep** *(Aufr33 & Jarredou)* | Kick, Snare, Toms, Hi-Hat, Ride, Crash | 417 MB |
| **Mel-RoFormer De-Reverb** *(Anvuew)* | Dry (No Reverb), Wet Reverb | 871 MB |
| **Mel-RoFormer Crowd** *(Aufr33 & Viperx)* | Crowd / Audience | 871 MB |
| **BS-RoFormer Mega-53** *(41 instruments)* | Strings, Brass, Winds, Keys/Synth, Plucked, Percussion | 74 MB each |

---

## Compatibility

| Component | Support |
| :--- | :--- |
| **Operating System** | macOS 11.0 (Big Sur) or later *(built & validated on macOS 15.8)* |
| **Architecture** | `x86_64` (Intel macOS, default in `build-plugin.sh`) and `arm64` (Apple Silicon, configurable via `CMAKE_OSX_ARCHITECTURES`) |
| **Plugin Formats** | Audio Unit v2 (`.component`, Instrument `aumu`), VST3 (`.vst3`), Standalone (`.app`) |
| **DAW Hosts** | **Logic Pro** (full project & region-click integration; validated via `auval -v aumu Stsp Dzkv`), plus any macOS AU/VST3 host (Ableton Live, REAPER, Cubase, Studio One, etc.) via manual folder selection |
| **Input Audio Formats** | `.wav`, `.aif`, `.aiff`, `.caf`, `.mp3`, `.flac`, `.m4a` |
| **GPU Acceleration** | Apple Metal (PyTorch **MPS**) with automatic fallback to CPU on memory pressure or unsupported ops |

> **Note:** The plugin UI labels are currently in Brazilian Portuguese (`pt-BR`).

---

## System Requirements

### Minimum
- **OS:** macOS 11.0 (Big Sur) or newer
- **CPU:** Quad-core Intel Core i5 / Apple M1
- **GPU:** Metal-compatible GPU (macOS MPS) or CPU fallback
- **RAM:** 8 GB (16 GB strongly recommended for RoFormer models with higher overlap)
- **Storage:**
  - ~1.5 GB for Python virtual environment + PyTorch + `audio-separator`
  - ~700 MB – 2.5 GB for core separation models (additional models downloaded on demand)
  - Extra disk space for cached uncompressed 24-bit WAV stems per project
- **Software:** Python 3.10–3.12, `ffmpeg`, Xcode Command Line Tools (for building from source)

### Recommended
- **OS:** macOS 14 (Sonoma) or macOS 15 (Sequoia)
- **CPU/GPU:** Apple Silicon (M1 Pro/Max/Ultra, M2/M3/M4) or dedicated Metal GPU with 8 GB+ VRAM/unified memory
- **RAM:** 16 GB – 32 GB+
- **Storage:** SSD with 10 GB+ free space

---

## Installation (Build from Source)

### 1. Install Build & Runtime Prerequisites
Ensure you have Xcode Command Line Tools, CMake (≥ 3.22), Ninja, `ffmpeg`, and Python 3.12 installed:

```bash
xcode-select --install
brew install cmake ninja ffmpeg python@3.12
```

### 2. Create the Python Separation Environment
Create an isolated virtual environment containing PyTorch and `audio-separator`:

```bash
python3.12 -m venv ~/stem-splitter-venv
source ~/stem-splitter-venv/bin/activate
pip install --upgrade pip
pip install torch audio-separator numpy soundfile requests
```

### 3. Clone JUCE 8 (if not already available locally)
```bash
git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git ~/JUCE
```

### 4. Configure & Build the Plugin
Clone this repository and build with CMake, pointing to your local JUCE 8, Python venv, and models directory:

```bash
git clone https://github.com/DanielZivko/stem-splitter.git
cd stem-splitter

cmake -S plugin -B plugin/build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" \
  -DJUCE_DIR="$HOME/JUCE" \
  -DSTEM_SPLITTER_PYTHON_BIN="$HOME/stem-splitter-venv/bin/python" \
  -DSTEM_SPLITTER_MODELS_DIR="$HOME/Library/Application Support/StemSplitter/models"

cmake --build plugin/build --config Release -j 8
```

> If you are using the workspace layout configured in `build-plugin.sh`, simply run `./build-plugin.sh` to build, bundle the Python worker, install, ad-hoc codesign, and run `auval`.

### 5. Bundle the Worker, Install & Sign
Copy `worker/stem_worker.py` and `worker/model_registry.py` into each plugin bundle's `Contents/Resources/worker/` directory, install to macOS plug-in folders, ad-hoc sign, and validate:

```bash
ARTEFACTS="plugin/build/StemSplitter_artefacts/Release"

for bundle in \
  "$ARTEFACTS/AU/Stem Splitter.component" \
  "$ARTEFACTS/VST3/Stem Splitter.vst3" \
  "$ARTEFACTS/Standalone/Stem Splitter.app"; do
  mkdir -p "$bundle/Contents/Resources/worker"
  cp worker/stem_worker.py worker/model_registry.py "$bundle/Contents/Resources/worker/"
  chmod +x "$bundle/Contents/Resources/worker/stem_worker.py"
done

cp -R "$ARTEFACTS/AU/Stem Splitter.component" ~/Library/Audio/Plug-Ins/Components/
cp -R "$ARTEFACTS/VST3/Stem Splitter.vst3" ~/Library/Audio/Plug-Ins/VST3/

codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/Components/"Stem Splitter.component"
codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/VST3/"Stem Splitter.vst3"

killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aumu Stsp Dzkv
```

Restart your DAW after installation so it rescans the new Audio Unit / VST3 plugin.

---

## Quick Usage Guide

1. **Insert the Plugin**: Load **Stem Splitter** on a **Software Instrument** track in Logic Pro (under *AU Instruments → Daniel Zivko Audio → Stem Splitter*).
2. **Download Models (Optional Pre-fetch)**: Click **Modelos** in the top bar to see which models are already installed, check their sizes, download new ones, or free up disk space. *(Models are also downloaded automatically on first use.)*
3. **Select Source Audio**: Pick an audio file from the project dropdown, or simply **click an audio region inside Logic Pro** while the plugin is open to auto-select its source file.
4. **Choose Stem(s) & Quality**:
   - Open the **Instrumentos / Stems** picker and check one or more stems from the same model group.
   - Choose overlap quality: **Padrão (2x)** (fastest), **Alta (4x)**, or **Máxima (8x)** (highest fidelity, slower).
5. **Separate & Play**: Click **Separar Stem(s)**. Once ready, press Play in your DAW to hear the isolated stem(s) in sync.
6. **Align or Export to Track**:
   - Use **Marcar Playhead** to snap stem start offset to the current DAW playhead if your audio region doesn't start at Bar 1.
   - Drag **Arrastar WAV** onto an audio track in Logic Pro to drop the WAV region directly into your arrangement (hold **Shift** or right-click to drag individual stems when multiple stems are selected).

---

## Project Structure

```text
stem-splitter/
├── build-plugin.sh               # Release build, worker bundling, codesign & auval script
├── plugin/
│   ├── CMakeLists.txt            # JUCE 8 / C++20 / ObjC++ build configuration
│   └── Source/
│       ├── PluginProcessor.*     # AudioProcessor, state persistence, separation & model manager orchestration
│       ├── PluginEditor.*        # Minimal dark UI, multi-stem picker, models manager popup & drag-and-drop
│       ├── LogicProjectScanner.* # macOS Logic Pro project discovery & in-process region selection sync
│       ├── SeparationRunner.*    # Non-blocking posix_spawn worker runner & JSON Lines progress parser
│       ├── StemPlayer.*          # Lock-free, DAW-transport-synced stem playback & background resampling
│       └── StemCatalog.h         # C++ mirror of stems, model groups & model storage metadata
└── worker/
    ├── model_registry.py         # Declarative registry of 63 stems & 49 models
    └── stem_worker.py            # Isolated Python/PyTorch worker (single-pass separation, caching, mixing & model downloads)
```
