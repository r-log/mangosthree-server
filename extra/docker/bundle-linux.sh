#!/usr/bin/env bash
# Turns an install tree into the Linux download: the binaries beside their configuration, as
# in the Windows zip, and in lib/ every shared library they need that is not the system's own
# C library. Usage: bundle-linux.sh <install dir>
set -euo pipefail

root=${1:?usage: bundle-linux.sh <install dir>}
mv "${root:?}/bin"/* "${root:?}/"
rmdir "${root:?}/bin"
mkdir -p "$root/lib"
cp LICENSE "$root/"

# glibc and its loader belong to the system: they have to match its kernel and its name lookup.
system='^(linux-vdso|ld-linux.*|libc|libm|libdl|librt|libpthread|libresolv|libnsl|libutil)\.so'

binaries=()
for file in "$root"/* "$root"/tools/*; do
    if [ -f "$file" ] && [ -x "$file" ] && readelf -h "$file" > /dev/null 2>&1; then
        binaries+=("$file")
    fi
done
[ "${#binaries[@]}" -ge 3 ] || { echo "only ${#binaries[@]} binaries in $root" >&2; exit 1; }

for file in "${binaries[@]}"; do
    needed=$(ldd "$file")
    if grep 'not found' <<< "$needed"; then
        echo "$file: unresolved shared libraries" >&2
        exit 1
    fi
    while read -r name _ path _; do
        [[ "$path" == /* ]] || continue
        [[ "$name" =~ $system ]] && continue
        [ -e "$root/lib/$name" ] || install -m 755 "$path" "$root/lib/$name"
    done <<< "$needed"
done
ls -l "$root" "$root/lib" "$root/tools"
