#!/usr/bin/env bash
# Publishes one release for GITHUB_SHA. Usage: publish-release.sh <version> <folder of packages>
#
# The release stays a draft until the packages are attached and the images carry the
# version, so a cancelled run leaves no half release: publishing the draft is what
# creates the tag.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
version=$1
dist=$2
tag="v$version"
windows="$dist/MangosThree-$tag-win64.zip"
linux="$dist/MangosThree-$tag-linux-x64.tar.gz"
arm="$dist/MangosThree-$tag-linux-arm64.tar.gz"
series="${version%.*}"
sha7=${GITHUB_SHA::7}
images="ghcr.io/${GITHUB_REPOSITORY_OWNER,,}/mangosthree"

fail() { echo "::error::$*" >&2; exit 1; }

for package in "$windows" "$linux" "$arm"; do
  [ -f "$package" ] || fail "no package at $package"
done

# Forward only: a re-run of an old commit publishes nothing.
if previous=$(gh api "repos/$GH_REPO/releases/latest" --jq .tag_name 2>&1); then
  [[ "$previous" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail "the latest release lookup answered '$previous'"
elif [[ "$previous" == *"HTTP 404"* ]]; then
  previous=""
else
  fail "cannot read the latest release: $previous"
fi
if [ -n "$previous" ]; then
  status=$(gh api "repos/$GH_REPO/compare/$previous...$GITHUB_SHA?per_page=1" --jq .status)
  case "$status" in
    ahead) ;;
    identical|behind) echo "::notice::$previous already holds $sha7; nothing to publish"; exit 0 ;;
    *) fail "$sha7 does not follow $previous (compare: $status)" ;;
  esac
fi

if out=$(gh api "repos/$GH_REPO/git/ref/tags/$tag" --jq .object.sha 2>&1); then
  fail "the tag $tag exists already, at ${out::7}"
elif [[ "$out" != *"HTTP 404"* ]]; then
  fail "cannot read the tag $tag: $out"
fi

database() {
  local part value line=""
  for part in VERSION STRUCTURE CONTENT; do
    value=$(sed -nE "s/^set\(MANGOS_$1_DB_$part +\"([0-9]+)\"\).*/\1/p" "$root/cmake/MangosVersion.cmake")
    [ -n "$value" ] || fail "cmake/MangosVersion.cmake names no MANGOS_$1_DB_$part"
    line+="${line:+.}$value"
  done
  echo "$line"
}
world=$(database WORLD)
character=$(database CHAR)
realm=$(database REALMD)
changes=""
if [ -n "$previous" ]; then
  changes=$(cd "$root" && python3 .github/apps/ci/release_changes.py "$previous" "$GITHUB_SHA" \
            "https://github.com/$GH_REPO/compare/$previous...$tag")
fi

{
  echo "Built from [\`$sha7\`](https://github.com/$GH_REPO/commit/$GITHUB_SHA) after every check passed."
  echo
  echo "**Databases this version needs** (from [mangosthree-database](https://github.com/$GITHUB_REPOSITORY_OWNER/mangosthree-database)):"
  echo
  echo "| World | Character | Realm |"
  echo "|---|---|---|"
  echo "| $world | $character | $realm |"
  echo
  if [ -n "$previous" ]; then
    echo "## Changes since $previous"
    echo
    echo "$changes"
    echo
  fi
  echo "## Downloads"
  echo
  url="https://github.com/$GH_REPO/releases/download/$tag"
  echo "| Your system | Take this |"
  echo "|---|---|"
  echo "| Windows, 64-bit | [$(basename "$windows")]($url/$(basename "$windows")) |"
  echo "| Linux, 64-bit Intel or AMD | [$(basename "$linux")]($url/$(basename "$linux")) |"
  echo "| Linux, 64-bit ARM (Raspberry Pi 4 and 5, ARM servers) | [$(basename "$arm")]($url/$(basename "$arm")) |"
  echo "| Docker, Intel, AMD or ARM | \`$images-mangosd:$version\` and \`$images-realmd:$version\` (also \`:$series\` and \`:latest\`) |"
  echo
  echo "**Windows:** extract, copy \`mangosd.conf.dist\` to \`mangosd.conf\` and \`realmd.conf.dist\` to \`realmd.conf\`, set the \`*DatabaseInfo\` lines, run \`realmd.exe\` and \`mangosd.exe\`. No Visual C++ redistributable needed; crash logs (with symbols) land in the Crashes folder."
  echo
  echo "**Linux:** unpack with \`tar xzf\`, copy and set the same two files, run \`./realmd\` and \`./mangosd\` from that folder. It runs on any distribution with glibc 2.28 or newer (Debian 10, Ubuntu 20.04, RHEL 8, Fedora 29 and later); nothing has to be installed for it."
  echo
  echo "Every package has the servers and, in \`tools\`, the extractor for the client data. You also need a MySQL or MariaDB server."
  echo
  echo "<details><summary>SHA-256</summary>"
  echo
  echo "\`\`\`"
  (cd "$dist" && sha256sum "$(basename "$windows")" "$(basename "$linux")" "$(basename "$arm")")
  echo "\`\`\`"
  echo
  echo "</details>"
} > notes.md

# The draft a cancelled run left behind.
drafts=$(gh api "repos/$GH_REPO/releases?per_page=100" --jq ".[] | select(.draft and .tag_name == \"$tag\") | .id")
for id in $drafts; do
  gh api -X DELETE "repos/$GH_REPO/releases/$id"
done

gh release create "$tag" --draft --target "$GITHUB_SHA" --title "MangosThree $tag" --notes-file notes.md \
  "$windows" "$linux" "$arm"
for daemon in mangosd realmd; do
  docker buildx imagetools create \
    --tag "$images-$daemon:$version" --tag "$images-$daemon:$series" --tag "$images-$daemon:latest" \
    "$images-$daemon:sha-$sha7"
done
gh release edit "$tag" --draft=false --latest
echo "Published $tag for $sha7"
