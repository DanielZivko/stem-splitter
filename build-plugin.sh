#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOOLS_DIR="/Users/danielzivko/antigravity/vocal-leveler/.tools"
CMAKE_BIN="$TOOLS_DIR/cmake-3.31.5-macos-universal/CMake.app/Contents/bin/cmake"
NINJA_BIN="$TOOLS_DIR/ninja"

echo "==> [1/4] Configurando CMake + Ninja (C++20 / JUCE 8 / x86_64)..."
"$CMAKE_BIN" -S "$ROOT_DIR/plugin" \
             -B "$ROOT_DIR/plugin/build" \
             -G Ninja \
             -DCMAKE_MAKE_PROGRAM="$NINJA_BIN" \
             -DCMAKE_BUILD_TYPE=Release \
             -DCMAKE_OSX_ARCHITECTURES="x86_64"

echo "==> [2/4] Compilando AU (.component), VST3 (.vst3) e Standalone..."
"$CMAKE_BIN" --build "$ROOT_DIR/plugin/build" --config Release -j 8

ARTEFACTS="$ROOT_DIR/plugin/build/StemSplitter_artefacts/Release"
AU_SRC="$ARTEFACTS/AU/Stem Splitter.component"
VST3_SRC="$ARTEFACTS/VST3/Stem Splitter.vst3"
APP_SRC="$ARTEFACTS/Standalone/Stem Splitter.app"

echo "==> [3/4] Empacotando worker Python, instalando e assinando..."
for bundle in "$AU_SRC" "$VST3_SRC" "$APP_SRC"; do
    rm -rf "$bundle/Contents/Resources/worker"
    mkdir -p "$bundle/Contents/Resources/worker"
    cp "$ROOT_DIR/worker/stem_worker.py" "$bundle/Contents/Resources/worker/"
    cp "$ROOT_DIR/worker/model_registry.py" "$bundle/Contents/Resources/worker/"
    chmod +x "$bundle/Contents/Resources/worker/stem_worker.py"
done

mkdir -p "$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3"

rm -rf "$HOME/Library/Audio/Plug-Ins/Components/Stem Splitter.component"
rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/Stem Splitter.vst3"

cp -R "$AU_SRC" "$HOME/Library/Audio/Plug-Ins/Components/"
cp -R "$VST3_SRC" "$HOME/Library/Audio/Plug-Ins/VST3/"

codesign --force --deep --sign - "$HOME/Library/Audio/Plug-Ins/Components/Stem Splitter.component"
codesign --force --deep --sign - "$HOME/Library/Audio/Plug-Ins/VST3/Stem Splitter.vst3"
codesign --force --deep --sign - "$APP_SRC"

killall -9 AudioComponentRegistrar 2>/dev/null || true
sleep 1

echo "==> [4/4] Validando Audio Unit no macOS com auval..."
/usr/bin/auval -v aumu Stsp Dzkv

echo "✅ Stem Splitter (AU + VST3 + Standalone) compilado, instalado e validado com sucesso!"
