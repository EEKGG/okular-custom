#!/usr/bin/env bash
set -euo pipefail

workspace=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
dependencies="$workspace/build-deps/extracted/usr"
tmp="$workspace/.cache/tmp"
mkdir -p "$tmp"

exec bwrap --ro-bind / / --unshare-user --dev /dev \
    --overlay-src /usr --overlay-src "$dependencies" --ro-overlay /usr \
    --bind "$workspace" "$workspace" --chdir "$workspace" \
    --setenv TMPDIR "$tmp" \
    "$@"
