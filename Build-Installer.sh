#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
if [ "$#" -lt 2 ] || [ "$#" -gt 4 ]; then
    echo "Usage: sh Build-Installer.sh BUILD_DIR CYINSTALL [RELEASE_DIR] [PREVIOUS_UPDATE_JSON]" >&2
    exit 2
fi
if [ "$(uname -s)" != Linux ] || [ "$(uname -m)" != x86_64 ]; then
    echo "Build the Linux x64 distributions on Linux x64." >&2
    exit 2
fi
root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
build=$(realpath -e -- "$1")
engine=$(realpath -e -- "$2")
output=${3:-"$root/out/cyinstaller/linux/v0.3.5"}
previous=${4:-}
set -- python3 "$root/packaging/release.py" build --build "$build" --engine "$engine" --out "$output"
if [ -n "$previous" ]; then set -- "$@" --previous "$(realpath -e -- "$previous")"; fi
"$@"
