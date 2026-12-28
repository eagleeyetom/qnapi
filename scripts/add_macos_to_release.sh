#!/usr/bin/env bash
# Adds QNapi-<tag>.dmg to the GitHub Release of the tag, unless it is there
# already. release.yml creates the release, so this waits until it is published.
#
# usage: scripts/add_macos_to_release.sh <tag>
# Needs gh and GITHUB_TOKEN with write access to the repository's contents.

set -euo pipefail

tag=$1
dmg="QNapi-$tag.dmg"
wait_minutes=${RELEASE_WAIT_MINUTES:-35}

cd "$(dirname "$0")/.."
test -f "$dmg"
: "${GITHUB_TOKEN:?add it to the application settings in Codemagic}"
# fails at once on a wrong token instead of after the wait
gh api "repos/{owner}/{repo}" --jq '"Repository: " + .full_name'

for ((i = 0; ; i++)); do
  if [ "$(gh release view "$tag" --json isDraft --jq .isDraft 2>&1)" = false ]; then break; fi
  if [ "$i" -ge "$wait_minutes" ]; then
    echo "No published release $tag after $wait_minutes minutes" >&2
    exit 1
  fi
  echo "Waiting for the release $tag"
  sleep 60
done

if gh release view "$tag" --json assets --jq '.assets[].name' | grep -qxF "$dmg"; then
  echo "The release already has $dmg"
  exit 0
fi

work=$(mktemp -d)
gh release download "$tag" --pattern SHA256SUMS --dir "$work"
{ grep -vF "  $dmg" "$work/SHA256SUMS" || true; shasum -a 256 "$dmg"; } > "$work/sums"
mv "$work/sums" "$work/SHA256SUMS"
gh release view "$tag" --json body --jq .body |
  grep -vxF 'The macOS package is not available yet and will be added later.' > "$work/notes.md"

# the package goes last: as long as it is missing, the script can be run again
gh release upload "$tag" --clobber "$work/SHA256SUMS"
gh release edit "$tag" --notes-file "$work/notes.md"
gh release upload "$tag" "$dmg"
echo "Added $dmg to the release"
