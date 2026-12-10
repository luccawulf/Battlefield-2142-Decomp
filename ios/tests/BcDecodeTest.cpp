// src/Texture/BcDecode's checks, built and run on the CI's Mac before the iOS
// app (.github/workflows/ios.yml): clang++ -std=c++17 -Isrc ios/tests/BcDecodeTest.cpp
// src/Texture/BcDecode.cpp src/Texture/DdsFile.cpp
#include "Texture/BcDecode.h"

#include <cstdio>
#include <cstdlib>

using namespace dice::hfe::texture;

namespace {

int g_failures = 0;

void check(bool ok, const char* what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		++g_failures;
	}
}

bool texel(const uint8_t* rgba, int p, int r, int g, int b, int a)
{
	const uint8_t* t = rgba + p * 4;
	return t[0] == r && t[1] == g && t[2] == b && t[3] == a;
}

} // namespace

int main()
{
	uint8_t out[64];

	// BC1, four colours: red (0xf800) and blue (0x001f); indices 0, 1, 2, 3 in the first row.
	const uint8_t bc1[8] = {0x00, 0xf8, 0x1f, 0x00, 0b11100100, 0, 0, 0};
	decodeBcBlock(TextureFormat::BC1, bc1, out);
	check(texel(out, 0, 255, 0, 0, 255), "BC1 colour 0");
	check(texel(out, 1, 0, 0, 255, 255), "BC1 colour 1");
	check(texel(out, 2, 170, 0, 85, 255), "BC1 two thirds of colour 0");
	check(texel(out, 3, 85, 0, 170, 255), "BC1 one third of colour 0");
	check(texel(out, 4, 255, 0, 0, 255), "BC1 index 0 elsewhere");

	// BC1, three colours (colour 0 not above colour 1): index 3 is transparent black.
	const uint8_t bc1Alpha[8] = {0x1f, 0x00, 0x00, 0xf8, 0b11100100, 0, 0, 0};
	decodeBcBlock(TextureFormat::BC1, bc1Alpha, out);
	check(texel(out, 2, 127, 0, 127, 255), "BC1 three-colour mode's middle");
	check(texel(out, 3, 0, 0, 0, 0), "BC1 three-colour mode's transparent");

	// BC2: explicit 4-bit alpha, the first texel 15 (255), the second 0, the third 8 (136).
	uint8_t bc2[16] = {0x0f, 0x08};
	for (int i = 0; i < 8; ++i) {
		bc2[8 + i] = bc1[i];
	}
	decodeBcBlock(TextureFormat::BC2, bc2, out);
	check(out[3] == 255 && out[7] == 0 && out[11] == 136, "BC2 alpha");
	check(texel(out, 1, 0, 0, 255, 0), "BC2 colour");

	// BC3: alpha 255 and 0 in the eight-step mode; indices 0, 1, 2 for the first three texels.
	uint8_t bc3[16] = {255, 0, 0b10001000, 0, 0, 0, 0, 0};
	for (int i = 0; i < 8; ++i) {
		bc3[8 + i] = bc1[i];
	}
	decodeBcBlock(TextureFormat::BC3, bc3, out);
	check(out[3] == 255 && out[7] == 0 && out[11] == 219, "BC3 alpha");

	// A 2 x 2 level keeps the block's top-left texels.
	const std::vector<uint8_t> level(bc1, bc1 + 8);
	const std::vector<uint8_t> small = decodeBcLevel(TextureFormat::BC1, level, 2, 2);
	check(small.size() == 16, "2 x 2 level's size");
	check(texel(small.data(), 0, 255, 0, 0, 255) && texel(small.data(), 1, 0, 0, 255, 255)
			&& texel(small.data(), 2, 255, 0, 0, 255),
		"2 x 2 level's texels");

	// A 2048 BC1 texture with all its levels, capped at 1024: 11 levels left, 1024 wide.
	DdsTexture big;
	big.format = TextureFormat::BC1;
	big.width = big.height = 2048;
	big.faces.resize(1);
	for (uint32_t size = 2048; size >= 1; size /= 2) {
		big.faces[0].push_back({size, size, std::vector<uint8_t>(levelSize(TextureFormat::BC1, size, size), 0)});
	}
	const DdsTexture decoded = decodeBcTexture(big, 1024);
	check(decoded.format == TextureFormat::RGBA8, "decoded format");
	check(decoded.width == 1024 && decoded.height == 1024, "decoded size capped");
	check(decoded.levelCount() == 11, "decoded levels");
	check(decoded.faces[0][0].data.size() == 1024u * 1024u * 4u, "decoded top level's bytes");
	check(decoded.faces[0].back().data.size() == 4, "decoded 1 x 1 level");

	// No cap: every level stays.
	check(decodeBcTexture(big).levelCount() == 12, "no cap keeps the levels");

	if (g_failures) {
		std::printf("%d checks failed\n", g_failures);
		return 1;
	}
	std::printf("BcDecode: all checks passed\n");
	return 0;
}
