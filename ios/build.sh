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
# Python for the game's scripts: BeeWare's iOS support package (CPython's iOS framework).
PY_VER="3.13"
PY_BUILD="b19"
PY_SHA256="f1d27dc103e12726381d23e564dca490ebd5ded1ef3d207dce8cdd2deff1dbb7"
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

# Python for iOS, unpacked into build/python-ios (checked against its SHA-256).
if [ ! -d build/python-ios/Python.xcframework ]; then
	rm -rf build/python-ios build/python-ios.tar.gz
	mkdir -p build/python-ios
	curl -sSfL -o build/python-ios.tar.gz \
		"https://github.com/beeware/Python-Apple-support/releases/download/$PY_VER-$PY_BUILD/Python-$PY_VER-iOS-support.$PY_BUILD.tar.gz"
	echo "$PY_SHA256  build/python-ios.tar.gz" | shasum -a 256 -c -
	tar -xzf build/python-ios.tar.gz -C build/python-ios
fi
PY_XC="$ROOT/build/python-ios/Python.xcframework"
PY_SLICE="$PY_XC/ios-arm64"
echo "Python for iOS:"; (cd "$PY_XC" && find . -maxdepth 3 -not -path '*/Headers/*' | sort | head -40)
test -f "$PY_SLICE/Python.framework/Headers/Python.h"

# The game, as OpenBF2142.app.
cmake -S . -B build/ios "${IOS_FLAGS[@]}" \
	-DSDL3_DIR="$ROOT/build/sdl-ios-prefix/lib/cmake/SDL3" \
	-DOPENBF2142_OPENAL_PREFIX="$ROOT/build/openal-ios-prefix" \
	-DOPENBF2142_PYTHON_SLICE="$PY_SLICE" \
	-DGLSLANG_VALIDATOR="$(command -v glslangValidator)" -DSPIRV_CROSS="$(command -v spirv-cross)" \
	-DBF2142_MOVIES=OFF -DOPENBF2142_VERSION="$VERSION" -DOPENBF2142_BUILD="$BUILD"
ninja -C build/ios -k 0 bf2142 # -k 0: every error in one run

APP="build/ios/src/Main/OpenBF2142.app"
test -x "$APP/OpenBF2142"
plutil -lint "$APP/Info.plist"

# Python into the app, as CPython's iOS guide does it (Doc/using/ios.rst,
# "Adding Python to an iOS project", steps 8 and 9): the framework in
# Frameworks/, the standard library in python/lib, and each binary module as
# a framework of its own, a .fwork file left where the .so was.
mkdir -p "$APP/Frameworks" "$APP/python/lib"
rm -rf "$APP/Frameworks/Python.framework" "$APP/python/lib/python$PY_VER"
cp -R "$PY_SLICE/Python.framework" "$APP/Frameworks/"
rm -rf "$APP/Frameworks/Python.framework/Headers"
if [ -f "$PY_SLICE/lib/python$PY_VER/os.py" ]; then
	cp -R "$PY_SLICE/lib/python$PY_VER" "$APP/python/lib/"
else
	cp -R "$PY_XC/lib/python$PY_VER" "$APP/python/lib/"
fi
PYLIB="$APP/python/lib/python$PY_VER"
if [ ! -d "$PYLIB/lib-dynload" ]; then
	cp -R "$(find "$PY_SLICE" -type d -name lib-dynload | head -1)" "$PYLIB/"
fi
test -f "$PYLIB/os.py" && test -d "$PYLIB/lib-dynload"
# What the game never uses: tests, GUI, packaging tools.
rm -rf "$PYLIB/test" "$PYLIB/idlelib" "$PYLIB/tkinter" "$PYLIB/turtledemo" "$PYLIB/turtle.py" "$PYLIB/ensurepip" \
	"$PYLIB/lib2to3" "$PYLIB/pydoc_data" "$PYLIB/venv" "$PYLIB/unittest" "$PYLIB"/config-*
find "$PYLIB" -name __pycache__ -type d -prune -exec rm -rf {} +
TEMPLATE="$(find "$PY_XC" -name '*dylib-Info-template.plist' | head -1)"
if [ -z "$TEMPLATE" ]; then
	TEMPLATE="build/dylib-Info-template.plist"
	cat > "$TEMPLATE" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleDevelopmentRegion</key><string>en</string>
<key>CFBundleExecutable</key><string></string>
<key>CFBundleIdentifier</key><string></string>
<key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
<key>CFBundlePackageType</key><string>FMWK</string>
<key>CFBundleShortVersionString</key><string>1.0</string>
<key>CFBundleSupportedPlatforms</key><array><string>iPhoneOS</string></array>
<key>CFBundleVersion</key><string>1</string>
<key>MinimumOSVersion</key><string>13.0</string>
</dict></plist>
PLIST
fi
modules=0
while IFS= read -r FULL_EXT; do
	RELATIVE_EXT="${FULL_EXT#$APP/}"
	PYTHON_EXT="${RELATIVE_EXT#python/lib/python$PY_VER/lib-dynload/}"
	FULL_MODULE_NAME="$(echo "$PYTHON_EXT" | cut -d . -f 1 | tr / .)"
	FRAMEWORK_FOLDER="Frameworks/$FULL_MODULE_NAME.framework"
	mkdir -p "$APP/$FRAMEWORK_FOLDER"
	cp "$TEMPLATE" "$APP/$FRAMEWORK_FOLDER/Info.plist"
	plutil -replace CFBundleExecutable -string "$FULL_MODULE_NAME" "$APP/$FRAMEWORK_FOLDER/Info.plist"
	plutil -replace CFBundleIdentifier -string "$(echo "org.openbf42.bf2142.$FULL_MODULE_NAME" | tr _ -)" "$APP/$FRAMEWORK_FOLDER/Info.plist"
	mv "$FULL_EXT" "$APP/$FRAMEWORK_FOLDER/$FULL_MODULE_NAME"
	echo "$FRAMEWORK_FOLDER/$FULL_MODULE_NAME" > "${FULL_EXT%.so}.fwork"
	echo "${RELATIVE_EXT%.so}.fwork" > "$APP/$FRAMEWORK_FOLDER/$FULL_MODULE_NAME.origin"
	modules=$((modules + 1))
done < <(find "$PYLIB/lib-dynload" -name '*.so')
echo "Python $PY_VER-$PY_BUILD: $modules binary modules as frameworks; standard library $(du -sh "$PYLIB" | cut -f1)"
test "$modules" -gt 0 && ls "$PYLIB/lib-dynload" | grep -q '^math\..*\.fwork$'
otool -L "$APP/OpenBF2142" | grep -i python

# Ad-hoc signatures, the frameworks first (Feather signs them again with its certificate).
find "$APP/Frameworks" -maxdepth 1 -name '*.framework' -exec codesign --force --sign - --timestamp=none {} \;
codesign --force --sign - --timestamp=none "$APP"
rm -rf build/ios/Payload "build/ios/OpenBF2142-$VERSION.ipa"
mkdir -p build/ios/Payload
cp -R "$APP" build/ios/Payload/
(cd build/ios && zip -qry "OpenBF2142-$VERSION.ipa" Payload)
ls -la "build/ios/OpenBF2142-$VERSION.ipa"
du -sh "$APP"
