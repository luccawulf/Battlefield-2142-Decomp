# The iOS/iPadOS app, OpenBF2142 (ios/README.md): the bf2142 executable as
# OpenBF2142.app. Included from src/Main/CMakeLists.txt when IOS.
set(OPENBF2142_VERSION "0.1.0" CACHE STRING "OpenBF2142's version (CFBundleShortVersionString)")
set(OPENBF2142_BUILD "1" CACHE STRING "OpenBF2142's build number (CFBundleVersion)")

target_sources(bf2142 PRIVATE ${PROJECT_SOURCE_DIR}/ios/IosLaunch.cpp ${PROJECT_SOURCE_DIR}/ios/IosMain.cpp)
target_include_directories(bf2142 PRIVATE ${PROJECT_SOURCE_DIR}/ios)
target_compile_definitions(bf2142 PRIVATE OPENBF2142_VERSION="${OPENBF2142_VERSION}"
	OPENBF2142_BUILD="${OPENBF2142_BUILD}")
set_target_properties(bf2142 PROPERTIES
	OUTPUT_NAME OpenBF2142
	MACOSX_BUNDLE TRUE
	MACOSX_BUNDLE_INFO_PLIST ${PROJECT_SOURCE_DIR}/ios/Info.plist.in
	MACOSX_BUNDLE_GUI_IDENTIFIER org.openbf42.bf2142
	MACOSX_BUNDLE_BUNDLE_NAME OpenBF2142
	MACOSX_BUNDLE_SHORT_VERSION_STRING ${OPENBF2142_VERSION}
	MACOSX_BUNDLE_BUNDLE_VERSION ${OPENBF2142_BUILD})

# Inside the app: the engine's console tables (found by IosLaunch.cpp) and the icons.
add_custom_command(TARGET bf2142 POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/symbols $<TARGET_BUNDLE_DIR:bf2142>/symbols
	COMMAND ${CMAKE_COMMAND} -E copy
		${PROJECT_SOURCE_DIR}/ios/icons/AppIcon60x60@2x.png
		${PROJECT_SOURCE_DIR}/ios/icons/AppIcon60x60@3x.png
		${PROJECT_SOURCE_DIR}/ios/icons/AppIcon76x76@2x~ipad.png
		${PROJECT_SOURCE_DIR}/ios/icons/AppIcon83.5x83.5@2x~ipad.png
		$<TARGET_BUNDLE_DIR:bf2142>/
	VERBATIM)
