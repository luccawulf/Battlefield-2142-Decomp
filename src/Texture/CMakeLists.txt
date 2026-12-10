add_library(Texture STATIC
	BcDecode.cpp
	DdsFile.cpp
	TgaFile.cpp
)
target_include_directories(Texture PUBLIC ${PROJECT_SOURCE_DIR}/src)
