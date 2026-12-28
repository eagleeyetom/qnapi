#!/usr/bin/env bash
# Builds, tests and packages QNapi for macOS and checks the app in the disk
# image. Used by GitHub Actions (build.yml) and Codemagic (codemagic.yaml).
# Creates QNapi-<version>.dmg in the root of the repository.
#
# Needs cmake, ninja and npm, and QT_ROOT_DIR with the Qt installation
# (e.g. .../6.12.0/macos). QNAPI_DISPLAYABLE_VERSION overrides the version.

set -euo pipefail

cd "$(dirname "$0")/.."
: "${QT_ROOT_DIR:?}"

step() { printf '\n==> %s\n' "$*"; }

extra=
if [ -n "${QNAPI_DISPLAYABLE_VERSION:-}" ]; then
  sh scripts/release-meta.sh check-tag "$QNAPI_DISPLAYABLE_VERSION"
  extra="-DQNAPI_DISPLAYABLE_VERSION=$QNAPI_DISPLAYABLE_VERSION"
fi
ver=$(sh scripts/version.sh)
dmg="QNapi-$ver.dmg"

step "Fetch 7-Zip and MediaInfo"
scripts/fetch_deps.sh macos

step "Configure"
# the oldest macOS that Qt 6.12 supports; without a target the app would
# require the macOS version of the build machine
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4 $extra

step "Build"
cmake --build build

step "Test"
ctest --test-dir build --output-on-failure

step "Smoke test"
build/bin/qnapic --help
build/bin/QNapi.app/Contents/Resources/7za i > /dev/null
test -f build/bin/QNapi.app/Contents/MacOS/libmediainfo.0.dylib
build/bin/qnapic --help | grep -E "QNapi ${ver} \\(Qt"
build/bin/qnapic --version | grep -E "^QNapi ${ver}$"

step "Deploy Qt and create the disk image"
cmake --build build --target macdeploy
{ npm install -g appdmg && cmake --build build --target appdmg; } || {
  echo "appdmg failed, creating a plain disk image instead"
  hdiutil create -volname QNapi -srcfolder build/bin/QNapi.app -ov -format UDZO build/QNapi.dmg
}
mv build/QNapi.dmg "$dmg"

step "Check the app in the disk image on Apple silicon"
work=$(mktemp -d)
mkdir "$work/mnt"
hdiutil attach -nobrowse -readonly -mountpoint "$work/mnt" "$dmg"
cp -R "$work/mnt/QNapi.app" "$work/"
hdiutil detach "$work/mnt"
app="$work/QNapi.app"
bad=0; n=0
while IFS= read -r f; do
  archs=$(lipo -archs "$f" 2>/dev/null) || continue
  n=$((n + 1))
  echo "${f#"$app"/}: $archs"
  case " $archs " in *" arm64 "*) ;; *) bad=1; echo "error: no arm64 code in ${f#"$app"/}" ;; esac
done < <(find "$app" -type f)
[ "$n" -gt 0 ]
[ "$bad" -eq 0 ]
codesign --verify --deep --strict --verbose=2 "$app"
"$app/Contents/Resources/7za" i > /dev/null
# perl stands in for timeout, which macOS does not have
started=$(perl -e 'alarm 30; exec @ARGV' "$app/Contents/MacOS/QNapi" --version)
# without arguments the app has to keep running
"$app/Contents/MacOS/QNapi" & pid=$!
sleep 10
kill -0 "$pid"
kill "$pid"; wait "$pid" || true

summary="$n binaries, all with arm64. Signature valid. Starts on $(uname -m), macOS $(sw_vers -productVersion): $started"
if [ -n "${GITHUB_ACTIONS:-}" ]; then
  echo "::notice title=macOS app::$summary"
else
  echo "$summary"
fi
