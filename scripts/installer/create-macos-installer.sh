#!/usr/bin/env bash
# create-macos-installer.sh - package ChameleonProcessor for macOS.
#
# How macOS audio plugins are normally distributed (no Windows-style installer):
# a plugin is a *bundle* (a folder named *.vst3 / *.component / *.clap / *.app).
# Users copy the bundles into the standard plug-in folders:
#   VST3:  ~/Library/Audio/Plug-Ins/VST3/
#   AU:    ~/Library/Audio/Plug-Ins/Components/     (.component bundle)
#   CLAP:  ~/Library/Audio/Plug-Ins/CLAP/
#   App:   /Applications/                           (standalone .app)
# and DAWs find them on scan. Developers therefore ship a .dmg (or a
# ditto-made .zip) containing the bundles in per-format subfolders plus an
# install.command that does the copying to the per-user folders for you.
# (Signing/notarization is a separate step - see sign-macos.sh.)
#
# Usage:
#   scripts/installer/create-macos-installer.sh [--version X.Y.Z] [--artefacts DIR] [--out DIR]
#
# Outputs in --out (default ./dist):
#   ChameleonProcessor-<version>-macOS.dmg   (macOS only, via hdiutil)
#   ChameleonProcessor-<version>-macOS.zip   (via ditto on macOS, zip elsewhere)
# Defaults: version from CMakeLists.txt, artefacts from
# build/ChameleonProcessor_artefacts/Release.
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
    *) echo "create-macos-installer: unknown argument $1" >&2; exit 2 ;;
  esac
  shift
done

[[ -n "$VERSION" ]] || VERSION="$(sed -n 's/.*project(ChameleonProcessor VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
[[ -n "$VERSION" ]] || { echo "create-macos-installer: could not parse VERSION from CMakeLists.txt - pass --version" >&2; exit 1; }
[[ -n "$ARTEFACTS" ]] || ARTEFACTS="$ROOT/build/${NAME}_artefacts/Release"

# Resolve paths BEFORE cd "$STAGE". --out dist is intentionally passed by CI,
# and relative paths would otherwise be resolved inside the temporary staging
# directory (the same bug that affected Linux packaging).
if [[ "$ARTEFACTS" = /* ]]; then :; else ARTEFACTS="$ROOT/${ARTEFACTS#./}"; fi
if [[ "$OUT" = /* ]]; then :; else OUT="$ROOT/${OUT#./}"; fi
mkdir -p "$OUT"

VST3="$ARTEFACTS/VST3/$NAME.vst3"; AU="$ARTEFACTS/AU/$NAME.component"
CLAP="$ARTEFACTS/CLAP/$NAME.clap"; APP="$ARTEFACTS/Standalone/$NAME.app"

[[ -d "$VST3" ]] || { echo "create-macos-installer: missing VST3 bundle: $VST3 (build first)" >&2; exit 1; }
for f in "$AU" "$CLAP" "$APP"; do
  [[ -e "$f" ]] || echo "create-macos-installer: WARNING missing optional artefact: $f"
done

STAGE="$(mktemp -d)"; trap 'rm -rf "$STAGE"' EXIT
CONTENTS="$STAGE/$NAME-$VERSION-macOS"
mkdir -p "$CONTENTS/VST3"
cp -R "$VST3" "$CONTENTS/VST3/"
if [[ -d "$AU" ]];   then mkdir -p "$CONTENTS/AU";   cp -R "$AU"   "$CONTENTS/AU/"; fi
if [[ -e "$CLAP" ]]; then mkdir -p "$CONTENTS/CLAP"; cp -R "$CLAP" "$CONTENTS/CLAP/"; fi
if [[ -d "$APP" ]];  then cp -R "$APP" "$CONTENTS/"; fi
cp "$ROOT/LICENSE" "$CONTENTS/LICENSE.txt" 2>/dev/null || true

cat > "$CONTENTS/INSTALL.txt" <<EOF
$NAME $VERSION - macOS installation
============================================================

Easiest: double-click install.command (copies everything to the
per-user plug-in folders below).

Manual installation:
  VST3:  copy VST3/$NAME.vst3            -> ~/Library/Audio/Plug-Ins/VST3/
  AU:    copy AU/$NAME.component         -> ~/Library/Audio/Plug-Ins/Components/
  CLAP:  copy CLAP/$NAME.clap            -> ~/Library/Audio/Plug-Ins/CLAP/
  App:   copy $NAME.app                  -> /Applications/

\System-wide locations (/Library/Audio/Plug-Ins/...) work too and
need administrator rights. Restart your DAW afterwards so it rescans.

Note: if macOS blocks the standalone app on first launch (unsigned
build), right-click it and choose Open once.
EOF

cat > "$CONTENTS/install.command" <<EOS
#!/usr/bin/env bash
# Per-user installer for $NAME $VERSION (no sudo needed).
set -e
HERE="\$(cd "\$(dirname "\$0")" && pwd)"
install_bundle() { # src destdir
  [ -e "\$1" ] || return 0
  mkdir -p "\$2"; rm -rf "\$2/\$(basename "\$1")"; cp -R "\$1" "\$2/"
  echo "  installed \$(basename "\$1") -> \$2"
}
install_bundle "\$HERE/VST3/$NAME.vst3"            "\$HOME/Library/Audio/Plug-Ins/VST3"
install_bundle "\$HERE/AU/$NAME.component"         "\$HOME/Library/Audio/Plug-Ins/Components"
install_bundle "\$HERE/CLAP/$NAME.clap"            "\$HOME/Library/Audio/Plug-Ins/CLAP"
if [ -d "\$HERE/$NAME.app" ]; then
  mkdir -p "\$HOME/Applications"
  rm -rf "\$HOME/Applications/$NAME.app"
  cp -R "\$HERE/$NAME.app" "\$HOME/Applications/"
  echo "  installed $NAME.app -> ~/Applications"
fi
echo ""
echo "Done - restart your DAW to detect the plugin."
echo "Press any key to close..."
read -n 1
EOS
chmod +x "$CONTENTS/install.command"

mkdir -p "$OUT"
cd "$STAGE"

if [[ "$(uname -s)" == "Darwin" ]]; then
  # ditto preserves bundle structure, resource forks and permissions.
  ditto -c -k --sequesterRsrc --keepParent "$NAME-$VERSION-macOS" "$OUT/$NAME-$VERSION-macOS.zip"
  hdiutil create -volname "$NAME $VERSION" -srcfolder "$NAME-$VERSION-macOS" -ov -format UDZO "$OUT/$NAME-$VERSION-macOS.dmg"
else
  echo "create-macos-installer: not macOS ($(uname -s)) - bundles must be built on macOS; producing an archive only"
  if command -v zip >/dev/null 2>&1; then
    zip -r "$OUT/$NAME-$VERSION-macOS.zip" "$NAME-$VERSION-macOS" >/dev/null
  else
    tar -czf "$OUT/$NAME-$VERSION-macOS.tar.gz" "$NAME-$VERSION-macOS"
  fi
fi

ls -lh "$OUT"/"$NAME-$VERSION-macOS".* 2>/dev/null || true
echo "Done. Output in: $OUT"
