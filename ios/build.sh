#!/bin/bash
# Builds OpenBF2142.ipa (unsigned apart from an ad-hoc signature, for Feather or
# another sideloading app to sign) on a Mac with Xcode, CMake, Ninja, glslang and
# spirv-cross (brew install cmake ninja glslang spirv-cross). Run from the
# repository's root; the CI runs it (.github/workflows/ios.yml).
#   ios/build.sh [version] [build]
set -euo pipefail

VERSION="${1:-0.1.0}"
BUILD="${2:-1}"
ROOT="$(pwd)"
SDL_TAG="release-3.4.22"
OPENAL_TAG="1.25.2"
DEPLOY="16.0"
IOS_FLAGS=(-G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64
	-DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOY" -DCMAKE_BUILD_TYPE=Release)

# SDL3 for iOS, static, installed into build/sdl-ios-prefix.
if [ ! -f build/sdl-ios-prefix/lib/cmake/SDL3/SDL3Config.cmake ]; then
	rm -rf build/sdl-src
	git clone --quiet --depth 1 --branch "$SDL_TAG" https://github.com/libsdl-org/SDL.git build/sdl-src
	cmake -S build/sdl-src -B build/sdl-ios "${IOS_FLAGS[@]}" -DSDL_SHARED=OFF -DSDL_STATIC=ON \
		-DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX="$ROOT/build/sdl-ios-prefix"
	cmake --build build/sdl-ios
	cmake --install build/sdl-ios
fi

# OpenAL Soft for iOS (the game's sound), static, installed into build/openal-ios-prefix.
# Its static library leaves out the fmt library it uses: merged in here.
if [ ! -f build/openal-ios-prefix/lib/libopenal.a ]; then
	rm -rf build/openal-src
	git clone --quiet --depth 1 --branch "$OPENAL_TAG" https://github.com/kcat/openal-soft.git build/openal-src
	cmake -S build/openal-src -B build/openal-ios "${IOS_FLAGS[@]}" -DLIBTYPE=STATIC \
		-DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_ENABLE_MODULES=OFF \
		-DALSOFT_INSTALL_CONFIG=OFF -DALSOFT_INSTALL_HRTF_DATA=OFF -DALSOFT_INSTALL_AMBDEC_PRESETS=OFF \
		-DALSOFT_REQUIRE_COREAUDIO=ON -DCMAKE_INSTALL_PREFIX="$ROOT/build/openal-ios-prefix" \
		-DHAVE_WFUNCTION_EFFECTS=OFF # Xcode 26's clang errors on its CoreAudio callback's 'nonblocking' with it
	cmake --build build/openal-ios
	cmake --install build/openal-ios
	extra=$(find build/openal-ios -name '*fmt*.a' | tr '\n' ' ')
	echo "OpenAL Soft: merging $extra"
	if [ -n "$extra" ]; then
		libtool -static -o build/openal-ios-prefix/lib/libopenal-merged.a build/openal-ios-prefix/lib/libopenal.a $extra
		mv -f build/openal-ios-prefix/lib/libopenal-merged.a build/openal-ios-prefix/lib/libopenal.a
	fi
fi

# The game, as OpenBF2142.app.
cmake -S . -B build/ios "${IOS_FLAGS[@]}" \
	-DSDL3_DIR="$ROOT/build/sdl-ios-prefix/lib/cmake/SDL3" \
	-DOPENBF2142_OPENAL_PREFIX="$ROOT/build/openal-ios-prefix" \
	-DGLSLANG_VALIDATOR="$(command -v glslangValidator)" -DSPIRV_CROSS="$(command -v spirv-cross)" \
	-DBF2142_MOVIES=OFF -DOPENBF2142_VERSION="$VERSION" -DOPENBF2142_BUILD="$BUILD"
ninja -C build/ios -k 0 bf2142 # -k 0: every error in one run

APP="build/ios/src/Main/OpenBF2142.app"
test -x "$APP/OpenBF2142"
plutil -lint "$APP/Info.plist"
codesign --force --sign - --timestamp=none "$APP"
rm -rf build/ios/Payload "build/ios/OpenBF2142-$VERSION.ipa"
mkdir -p build/ios/Payload
cp -R "$APP" build/ios/Payload/
(cd build/ios && zip -qry "OpenBF2142-$VERSION.ipa" Payload)
ls -la "build/ios/OpenBF2142-$VERSION.ipa"
du -sh "$APP"
