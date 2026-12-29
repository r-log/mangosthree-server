#!/usr/bin/env bash
# Starts the unpacked Linux download on bare images of several distributions, where nothing
# is installed for it. Usage: smoke-linux.sh <folder> [<release number>]
set -euo pipefail

folder=$(cd "$1" && pwd)
version=${2:-}
for image in debian:12-slim ubuntu:24.04 rockylinux:9 fedora:latest; do
  echo "== $image"
  out=$(docker run --rm -v "$folder:/m:ro" -w /m "$image" sh -c '
    ./realmd --version && ./mangosd --version || exit 1
    for tool in tools/*; do
      case "$tool" in *.txt) continue ;; esac
      libraries=$(LD_TRACE_LOADED_OBJECTS=1 "$tool") || exit 1
      if echo "$libraries" | grep "not found"; then echo "$tool: a library is missing"; exit 1; fi
    done
    timeout 60 ./mangosd -c mangosd.conf.dist < /dev/null 2>&1 | grep -a "Using configuration file"')
  echo "$out"
  if [ -n "$version" ] && [ "$(grep -cF " $version (" <<< "$out")" != 2 ]; then
    echo "::error::the servers do not say $version on $image"
    exit 1
  fi
done
