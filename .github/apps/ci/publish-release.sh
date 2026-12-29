#!/usr/bin/env bash
# Publishes one release for GITHUB_SHA. Usage: publish-release.sh <version> <zip>
#
# The release stays a draft until the zip is attached and the images carry the
# version, so a cancelled run leaves no half release: publishing the draft is what
# creates the tag.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
version=$1
zip=$2
tag="v$version"
series="${version%.*}"
sha7=${GITHUB_SHA::7}
images="ghcr.io/${GITHUB_REPOSITORY_OWNER,,}/mangosthree"

fail() { echo "::error::$*" >&2; exit 1; }

[ -f "$zip" ] || fail "no package at $zip"

# Forward only: a re-run of an old commit publishes nothing.
if previous=$(gh api "repos/$GH_REPO/releases/latest" --jq .tag_name 2>&1); then
  [[ "$previous" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail "the latest release lookup answered '$previous'"
elif [[ "$previous" == *"HTTP 404"* ]]; then
  previous=""
else
  fail "cannot read the latest release: $previous"
fi
count=0
: > commits.txt
if [ -n "$previous" ]; then
  # The first line is the state, the second the count, the rest one line a commit.
  # An @name in a commit title would notify that account.
  gh api "repos/$GH_REPO/compare/$previous...$GITHUB_SHA?per_page=100" --jq \
    '.status, .total_commits, (.commits[].commit.message | split("\n")[0] | gsub("@"; "@\u200b") | "* " + .)' > compare.txt
  status=$(sed -n 1p compare.txt)
  case "$status" in
    ahead) ;;
    identical|behind) echo "::notice::$previous already holds $sha7; nothing to publish"; exit 0 ;;
    *) fail "$sha7 does not follow $previous (compare: $status)" ;;
  esac
  count=$(sed -n 2p compare.txt)
  sed 1,2d compare.txt > commits.txt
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
    if [ "$count" -le 100 ]; then
      cat commits.txt
      echo
      echo "[All changes](https://github.com/$GH_REPO/compare/$previous...$tag)"
    else
      echo "$count commits: [all changes](https://github.com/$GH_REPO/compare/$previous...$tag)"
    fi
    echo
  fi
  echo "## Downloads"
  echo
  echo "| Asset | SHA-256 |"
  echo "|---|---|"
  echo "| \`$(basename "$zip")\` | \`$(sha256sum "$zip" | cut -d' ' -f1)\` |"
  echo
  echo "Docker images: \`$images-mangosd:$version\`, \`$images-realmd:$version\` (also \`:$series\` and \`:latest\`)."
  echo
  echo "**Windows:** extract, copy \`mangosd.conf.dist\` to \`mangosd.conf\` and \`realmd.conf.dist\` to \`realmd.conf\`, set the \`*DatabaseInfo\` lines, run \`realmd.exe\` and \`mangosd.exe\`. No Visual C++ redistributable needed; crash logs (with symbols) land in the Crashes folder."
} > notes.md

# The draft a cancelled run left behind.
drafts=$(gh api "repos/$GH_REPO/releases?per_page=100" --jq ".[] | select(.draft and .tag_name == \"$tag\") | .id")
for id in $drafts; do
  gh api -X DELETE "repos/$GH_REPO/releases/$id"
done

gh release create "$tag" --draft --target "$GITHUB_SHA" --title "MangosThree $tag" --notes-file notes.md "$zip"
for daemon in mangosd realmd; do
  docker buildx imagetools create \
    --tag "$images-$daemon:$version" --tag "$images-$daemon:$series" --tag "$images-$daemon:latest" \
    "$images-$daemon:sha-$sha7"
done
gh release edit "$tag" --draft=false --latest
echo "Published $tag for $sha7"
