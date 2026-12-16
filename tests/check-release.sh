#!/bin/bash
# Check an isolated Xcode Release tree without installing or registering it.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "${1:-$here/..}" && pwd)
release="$root/build/Release"
for target in NVRMOpen NVGeForce NVMTLDriver NVVADriver; do
    case "$target" in
        NVRMOpen|NVGeForce) suffix=kext ;;
        *) suffix=bundle ;;
    esac
    product="$release/$target/$target.$suffix"
    plutil -lint "$product/Contents/Info.plist"
    test "$(lipo -archs "$product/Contents/MacOS/$target")" = x86_64
    codesign --verify --deep --strict "$product"
done

lib="$release/NVMTLDriver/NVMTLDriver.bundle/Contents/Frameworks"
test "$(lipo -archs "$lib/libnvair2nak.dylib")" = x86_64
cmp "$release/NVAir2Nak/libnvair2nak.dylib" "$lib/libnvair2nak.dylib"
for target in NVRMOpen NVGeForce NVMTLDriver NVVADriver NVAir2Nak; do
    for archive in "$release/$target"-*-RELEASE.zip; do
        unzip -tq "$archive"
    done
done
xcrun clang++ -arch x86_64 -std=c++17 -I"$root/src/userspace/nvair2nir/include" \
    "$here/nvair_smoke.cpp" -L"$lib" -lnvair2nak -Wl,-rpath,"$lib" -o "$root/build/nvair_smoke"
"$root/build/nvair_smoke"
