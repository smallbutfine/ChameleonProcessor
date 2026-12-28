#!/usr/bin/env bash
# package-linux.sh - build a Linux .tar.gz package for ChameleonProcessor.
#
# Usage:
#   scripts/installer/package-linux.sh [--version X.Y.Z] [--artefacts DIR] [--out DIR]
#
# Stages the JUCE Release artefacts into a system-layout tree and packs it:
#   ChameleonProcessor-<version>-linux/
#     usr/lib/vst3/ChameleonProcessor.vst3
#     usr/lib/clap/ChameleonProcessor.clap
#     opt/ChameleonProcessor/ChameleonProcessor      (standalone binary)
#     usr/share/doc/ChameleonProcessor/              (LICENSE, README, INSTALL)
#     install.sh                                     (sudo/local copy helper)
#   -> dist/ChameleonProcessor-<version>-linux.tar.gz
#
# Defaults: version from CMakeLists.txt, artefacts from
# build/ChameleonProcessor_artefacts/Release, output ./dist.
set -euo pipefail

NAME="ChameleonProcessor"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
VERSION=""; ARTEFACTS=""; OUT="$ROOT/dist"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --version)   VERSION="${2:?--version needs a value}"; shift ;;
    --artefacts) ARTEFACTS="${2:?--artefacts needs a value}"; shift ;;
    --out)       OUT="${2:?--out needs a value}"; shift ;;
    -h|--help)   sed -n '2,/^set -euo/p' "$0" | sed '$d' | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "package-linux: unknown argument $1" >&2; exit 2 ;;
  esac
  shift
done

[[ -n "$VERSION" ]] || VERSION="$(sed -n 's/.*project(ChameleonProcessor VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
[[ -n "$VERSION" ]] || { echo "package-linux: could not parse VERSION from CMakeLists.txt - pass --version" >&2; exit 1; }
[[ -n "$ARTEFACTS" ]] || ARTEFACTS="$ROOT/build/${NAME}_artefacts/Release"

# Resolve paths BEFORE pushd: --out and discovered artefacts may be relative,
# and the script deliberately changes directory while staging the tarball.
if [[ "$ARTEFACTS" = /* ]]; then :; else ARTEFACTS="$ROOT/${ARTEFACTS#./}"; fi
if [[ "$OUT" = /* ]]; then :; else OUT="$ROOT/${OUT#./}"; fi
mkdir -p "$OUT"

VST3="$ARTEFACTS/VST3/$NAME.vst3"; CLAP="$ARTEFACTS/CLAP/$NAME.clap"; EXE="$ARTEFACTS/Standalone/$NAME"
for f in "$VST3" "$CLAP" "$EXE"; do
  [[ -e "$f" ]] || { echo "package-linux: missing artefact: $f (build first)" >&2; exit 1; }
done

PKG_DIR="$NAME-$VERSION-linux"
STAGE="$(mktemp -d)"; trap 'rm -rf "$STAGE"' EXIT
pushd "$STAGE" >/dev/null
mkdir -p "$PKG_DIR/usr/lib/vst3" "$PKG_DIR/usr/lib/clap" "$PKG_DIR/opt/$NAME" "$PKG_DIR/usr/share/doc/$NAME"
cp -a "$VST3" "$PKG_DIR/usr/lib/vst3/$NAME.vst3"
cp -a "$CLAP" "$PKG_DIR/usr/lib/clap/$NAME.clap"
cp -a "$EXE"  "$PKG_DIR/opt/$NAME/$NAME"; chmod +x "$PKG_DIR/opt/$NAME/$NAME"
cp "$ROOT/LICENSE" "$ROOT/README.md" "$PKG_DIR/usr/share/doc/$NAME/" 2>/dev/null || true

cat > "$PKG_DIR/usr/share/doc/$NAME/INSTALL.txt" <<EOF
$NAME $VERSION - Linux installation
============================================================

System-wide install (recommended):
  sudo ./install.sh

Per-user install (no sudo):
  PREFIX=\$HOME/.local ./install.sh --user
  (then make sure ~/.local/lib/vst3 and ~/.local/lib/clap are in your
   DAW's plugin search paths)

Manual install:
  VST3:  copy usr/lib/vst3/$NAME.vst3  to /usr/lib/vst3/     (or ~/.vst3)
  CLAP:  copy usr/lib/clap/$NAME.clap  to /usr/lib/clap/     (or ~/.clap)
  App:   copy opt/$NAME/$NAME          to /usr/local/bin/    (or anywhere)

Restart your DAW to detect the new plugin.
EOF

cat > "$PKG_DIR/install.sh" <<'EOS'
#!/usr/bin/env bash
# Install ChameleonProcessor from this package tree.
#   sudo ./install.sh            system-wide (/usr/lib, /opt)
#   ./install.sh --user          per-user (~/.vst3, ~/.clap, ~/.local/bin)
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ "${1:-}" == "--user" ]]; then
  mkdir -p "$HOME/.vst3" "$HOME/.clap" "$HOME/.local/bin"
  rm -rf "$HOME/.vst3/ChameleonProcessor.vst3"; cp -a "$HERE/usr/lib/vst3/ChameleonProcessor.vst3" "$HOME/.vst3/"
  cp -a "$HERE/usr/lib/clap/ChameleonProcessor.clap" "$HOME/.clap/"
  cp -a "$HERE/opt/ChameleonProcessor/ChameleonProcessor" "$HOME/.local/bin/"
  echo "Installed per-user: ~/.vst3, ~/.clap, ~/.local/bin/ChameleonProcessor"
else
  SUDO=""; command -v sudo >/dev/null && SUDO="sudo"
  $SUDO mkdir -p /usr/lib/vst3 /usr/lib/clap /opt/ChameleonProcessor
  $SUDO rm -rf /usr/lib/vst3/ChameleonProcessor.vst3
  $SUDO cp -a "$HERE/usr/lib/vst3/ChameleonProcessor.vst3" /usr/lib/vst3/
  $SUDO cp -a "$HERE/usr/lib/clap/ChameleonProcessor.clap" /usr/lib/clap/
  $SUDO cp -a "$HERE/opt/ChameleonProcessor/ChameleonProcessor" /opt/ChameleonProcessor/
  echo "Installed system-wide: /usr/lib/vst3, /usr/lib/clap, /opt/ChameleonProcessor"
fi
echo "Restart your DAW to detect the plugin."
EOS
chmod +x "$PKG_DIR/install.sh"

mkdir -p "$OUT"
tar -czf "$OUT/$NAME-$VERSION-linux.tar.gz" "$PKG_DIR"
popd >/dev/null

echo "Created: $OUT/$NAME-$VERSION-linux.tar.gz"
ls -lh "$OUT/$NAME-$VERSION-linux.tar.gz"
