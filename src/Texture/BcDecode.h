// BC1/BC2/BC3 (DXT1/3/5) to RGBA8, for GPUs that can't sample block-compressed
// textures (port addition: the iOS app on an A10X or older iPad; see
// ios/README.md). The game's DDS files stay as they are on disk; only what is
// uploaded changes.
#pragma once

#include "DdsFile.h"

#include <cstdint>

namespace dice::hfe::texture {

// One 4 x 4 block (8 bytes for BC1, 16 for BC2/BC3) to 16 RGBA8 texels, row by row.
void decodeBcBlock(TextureFormat format, const uint8_t* block, uint8_t rgba[64]);

// A whole mip level of `width` x `height` texels to width * height * 4 bytes.
// Blocks past the end of `data` decode as transparent black.
std::vector<uint8_t> decodeBcLevel(TextureFormat format, const std::vector<uint8_t>& data, uint32_t width, uint32_t height);

// The texture as RGBA8, every face and level decoded, with its top levels
// dropped while the largest side is above `maxSize` (0: none dropped) and a
// smaller level is left, to keep the larger RGBA8 textures within memory.
// An RGBA8 texture comes back as it is (its levels capped the same way).
DdsTexture decodeBcTexture(const DdsTexture& texture, uint32_t maxSize = 0);

} // namespace dice::hfe::texture
