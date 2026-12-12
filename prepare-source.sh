#!/usr/bin/env bash
set -euo pipefail

workspace=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
cd "$workspace"
source_rpm=upstream/okular-26.08.3-1.fc44.src.rpm
archive=okular-26.08.3.tar.xz
source_url=https://download.fedoraproject.org/pub/fedora/linux/updates/44/Everything/source/tree/Packages/o/okular-26.08.3-1.fc44.src.rpm
source_sha256=f5ab9081a1fbc104b6fb9ee40185ae96742a69c9823e172890e3bc74d35bbc90

mkdir -p upstream rpmbuild/{BUILD,RPMS,SOURCES,SRPMS}
if [[ ! -f "$source_rpm" ]]; then
    curl --fail --location --retry 2 --output "$source_rpm.download" "$source_url"
    printf '%s  %s\n' "$source_sha256" "$source_rpm.download" | sha256sum -c -
    rpmkeys --checksig "$source_rpm.download"
    mv -- "$source_rpm.download" "$source_rpm"
fi

printf '%s  %s\n' "$source_sha256" "$source_rpm" | sha256sum -c -
rpmkeys --checksig "$source_rpm"
rpm2cpio "$source_rpm" | cpio --quiet -idmuD rpmbuild/SOURCES "./$archive"
test -s "rpmbuild/SOURCES/$archive"
