#!/usr/bin/env bash
set -euo pipefail

workspace=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
cd "$workspace"
payload="$workspace/tests/payload"
release=${1:-26.08.3-1.fc44.ink3.x86_64}
source_dir="${OKULAR_SOURCE_DIR:-$workspace/rpmbuild/BUILD/okular-26.08.3-build/okular-26.08.3}"
generated_headers="${OKULAR_CMAKE_BUILD_DIR:-$source_dir/redhat-linux-build}"
build_env=()
if [[ -d build-deps/extracted/usr ]]; then
    build_env=(bash run-build-env.sh)
fi

mkdir -p "$payload"
for package in okular okular-part okular-libs; do
    rpm2cpio "rpmbuild/RPMS/x86_64/$package-$release.rpm" | cpio --quiet -idmuD "$payload"
done

"${build_env[@]}" cmake -S tests -B tests/build -G Ninja \
    "-DOKULAR_SOURCE_DIR=$source_dir" "-DOKULAR_GENERATED_HEADERS=$generated_headers" "-DOKULAR_PAYLOAD=$payload"
"${build_env[@]}" cmake --build tests/build

output=$(mktemp -d "$workspace/tests/run.XXXXXX")
mkdir -m 700 "$output"/{config,data,cache,state,runtime}
printf '[Identity]\nIdentityAuthor=Okular RPM Test\n[Zoom]\nZoomMode=2\n[PageView]\nDragBeyondScreenEdges=false\n' > "$output/config/okularpartrc"
python3 tests/make-blank-pdf.py "$output/blank.pdf"
python3 tests/make-blank-pdf.py "$output/multipage.pdf" 6

export XDG_CONFIG_HOME="$output/config"
export XDG_DATA_HOME="$output/data"
export XDG_CACHE_HOME="$output/cache"
export XDG_STATE_HOME="$output/state"
export XDG_RUNTIME_DIR="$output/runtime"
export XDG_DATA_DIRS="$payload/usr/share:/usr/share"
export DBUS_SESSION_BUS_ADDRESS="unix:path=$output/runtime/session-bus"
export QT_PLUGIN_PATH="$payload/usr/lib64/qt6/plugins"
export LD_LIBRARY_PATH="$payload/usr/lib64"
export QT_QPA_PLATFORM=offscreen
export QT_SCALE_FACTOR=1
export LC_ALL=C.UTF-8
export OKULAR_INK_TEST_OUTPUT="$output"
export OKULAR_SCROLL_TEST_PDF="$output/multipage.pdf"

printf '%s\n' "$output"
"${build_env[@]}" "$payload/usr/bin/okular" --version
"${build_env[@]}" tests/build/ink-width-test roundTrip | tee "$output/round-trip.log"
"${build_env[@]}" tests/build/ink-width-test restart | tee "$output/restart.log"
"${build_env[@]}" tests/build/ink-width-test middleButtonScroll | tee "$output/middle-button-scroll.log"
