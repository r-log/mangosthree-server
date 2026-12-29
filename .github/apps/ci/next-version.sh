#!/usr/bin/env bash
# Prints the number of the next release: the series named in CMakeLists.txt and
# one more than the highest patch number already tagged in it. A series with no
# tag starts at 0, so raising MANGOS_VERSION_SERIES is all a new series takes.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
remote=${1:-origin}

series=$(sed -nE 's/^set\(MANGOS_VERSION_SERIES "([0-9]+\.[0-9]+)"\).*/\1/p' "$root/CMakeLists.txt")
if [[ ! "$series" =~ ^[0-9]+\.[0-9]+$ ]]; then
  echo "::error::CMakeLists.txt does not name one MANGOS_VERSION_SERIES" >&2
  exit 1
fi

# A failed lookup must stop here: read as "no tags", it would start the series again.
tags=$(git ls-remote --tags --refs "$remote" "refs/tags/v$series.*")
highest=$(sed -nE "s|^.*refs/tags/v${series//./\\.}\.([0-9]+)$|\1|p" <<< "$tags" | sort -n | tail -n1)
echo "$series.$(( ${highest:--1} + 1 ))"
