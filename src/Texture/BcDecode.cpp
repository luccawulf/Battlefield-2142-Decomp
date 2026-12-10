#include "BcDecode.h"

#include <algorithm>
#include <cstring>

namespace dice::hfe::texture {

namespace {

uint16_t read16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

void rgb565(uint16_t c, uint8_t out[3])
{
	const int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
	out[0] = static_cast<uint8_t>((r << 3) | (r >> 2));
	out[1] = static_cast<uint8_t>((g << 2) | (g >> 4));
	out[2] = static_cast<uint8_t>((b << 3) | (b >> 2));
}

// The colour half of a block. BC1 alone has the three-colour mode (colour 0
// not above colour 1) whose fourth entry is transparent black; BC2/BC3
// always use four colours.
void decodeColour(const uint8_t* block, bool bc1, uint8_t rgba[64])
{
	const uint16_t c0 = read16(block), c1 = read16(block + 2);
	uint8_t palette[4][4];
	rgb565(c0, palette[0]);
	rgb565(c1, palette[1]);
	palette[0][3] = palette[1][3] = 255;
	if (!bc1 || c0 > c1) {
		for (int i = 0; i < 3; ++i) {
			palette[2][i] = static_cast<uint8_t>((2 * palette[0][i] + palette[1][i] + 1) / 3);
			palette[3][i] = static_cast<uint8_t>((palette[0][i] + 2 * palette[1][i] + 1) / 3);
		}
		palette[2][3] = palette[3][3] = 255;
	} else {
		for (int i = 0; i < 3; ++i) {
			palette[2][i] = static_cast<uint8_t>((palette[0][i] + palette[1][i]) / 2);
			palette[3][i] = 0;
		}
		palette[2][3] = 255;
		palette[3][3] = 0;
	}
	const uint32_t indices = static_cast<uint32_t>(block[4]) | (static_cast<uint32_t>(block[5]) << 8)
		| (static_cast<uint32_t>(block[6]) << 16) | (static_cast<uint32_t>(block[7]) << 24);
	for (int p = 0; p < 16; ++p) {
		std::memcpy(rgba + p * 4, palette[(indices >> (2 * p)) & 3], 4);
	}
}

} // namespace

void decodeBcBlock(TextureFormat format, const uint8_t* block, uint8_t rgba[64])
{
	switch (format) {
	case TextureFormat::BC1:
		decodeColour(block, true, rgba);
		return;
	case TextureFormat::BC2:
		decodeColour(block + 8, false, rgba);
		for (int p = 0; p < 16; ++p) {
			const int nibble = (block[p / 2] >> ((p & 1) * 4)) & 15;
			rgba[p * 4 + 3] = static_cast<uint8_t>(nibble * 17);
		}
		return;
	case TextureFormat::BC3: {
		decodeColour(block + 8, false, rgba);
		const int a0 = block[0], a1 = block[1];
		uint8_t alpha[8];
		alpha[0] = static_cast<uint8_t>(a0);
		alpha[1] = static_cast<uint8_t>(a1);
		if (a0 > a1) {
			for (int i = 1; i < 7; ++i) {
				alpha[i + 1] = static_cast<uint8_t>(((7 - i) * a0 + i * a1 + 3) / 7);
			}
		} else {
			for (int i = 1; i < 5; ++i) {
				alpha[i + 1] = static_cast<uint8_t>(((5 - i) * a0 + i * a1 + 2) / 5);
			}
			alpha[6] = 0;
			alpha[7] = 255;
		}
		uint64_t bits = 0;
		for (int i = 0; i < 6; ++i) {
			bits |= static_cast<uint64_t>(block[2 + i]) << (8 * i);
		}
		for (int p = 0; p < 16; ++p) {
			rgba[p * 4 + 3] = alpha[(bits >> (3 * p)) & 7];
		}
		return;
	}
	case TextureFormat::RGBA8:
		break;
	}
	std::memset(rgba, 0, 64);
}

std::vector<uint8_t> decodeBcLevel(TextureFormat format, const std::vector<uint8_t>& data, uint32_t width, uint32_t height)
{
	std::vector<uint8_t> out(static_cast<size_t>(width) * height * 4, 0);
	const size_t blockBytes = format == TextureFormat::BC1 ? 8 : 16;
	const uint32_t blocksWide = std::max(1u, (width + 3) / 4);
	const uint32_t blocksHigh = std::max(1u, (height + 3) / 4);
	uint8_t texels[64];
	for (uint32_t by = 0; by < blocksHigh; ++by) {
		for (uint32_t bx = 0; bx < blocksWide; ++bx) {
			const size_t at = (static_cast<size_t>(by) * blocksWide + bx) * blockBytes;
			if (at + blockBytes > data.size()) {
				return out;
			}
			decodeBcBlock(format, data.data() + at, texels);
			// A level smaller than a block (2 x 2, 1 x 1) keeps its top-left texels.
			for (uint32_t y = 0; y < 4 && by * 4 + y < height; ++y) {
				const uint32_t columns = std::min(4u, width - bx * 4);
				std::memcpy(&out[(static_cast<size_t>(by * 4 + y) * width + bx * 4) * 4], texels + y * 16, columns * 4);
			}
		}
	}
	return out;
}

DdsTexture decodeBcTexture(const DdsTexture& texture, uint32_t maxSize)
{
	DdsTexture out;
	out.format = TextureFormat::RGBA8;
	out.cube = texture.cube;
	out.depth = texture.depth;
	// Levels to drop: halve while the largest side is above maxSize and a level is left.
	uint32_t skip = 0;
	if (maxSize > 0) {
		uint32_t w = texture.width, h = texture.height;
		while (std::max(w, h) > maxSize && skip + 1 < texture.levelCount()) {
			w = std::max(1u, w / 2);
			h = std::max(1u, h / 2);
			++skip;
		}
	}
	out.faces.resize(texture.faces.size());
	for (size_t f = 0; f < texture.faces.size(); ++f) {
		const auto& levels = texture.faces[f];
		for (size_t i = skip; i < levels.size(); ++i) {
			const TextureLevel& level = levels[i];
			TextureLevel decoded {level.width, level.height, {}, level.depth};
			if (texture.format == TextureFormat::RGBA8) {
				decoded.data = level.data;
			} else {
				// A volume level's slices follow one another, each a whole 2D level.
				const size_t slice = levelSize(texture.format, level.width, level.height);
				for (uint32_t d = 0; d < level.depth; ++d) {
					const size_t begin = std::min(level.data.size(), slice * d);
					const size_t end = std::min(level.data.size(), begin + slice);
					const std::vector<uint8_t> part(level.data.begin() + static_cast<std::ptrdiff_t>(begin),
						level.data.begin() + static_cast<std::ptrdiff_t>(end));
					const std::vector<uint8_t> texels = decodeBcLevel(texture.format, part, level.width, level.height);
					decoded.data.insert(decoded.data.end(), texels.begin(), texels.end());
				}
			}
			out.faces[f].push_back(std::move(decoded));
		}
	}
	if (!out.faces.empty() && !out.faces[0].empty()) {
		out.width = out.faces[0][0].width;
		out.height = out.faces[0][0].height;
		out.depth = out.faces[0][0].depth;
	}
	return out;
}

} // namespace dice::hfe::texture
