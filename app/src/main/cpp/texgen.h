// Generator tekstur prosedural (tanpa aset gambar): lapisan RGBA tileable untuk tekstur array
#pragma once
#include <cstdint>
#include <vector>
constexpr int TEX_SIZE = 128;
// Mengisi `out` dengan MT_COUNT lapisan (TEX_SIZE x TEX_SIZE x 4 byte). Alpha = mask khusus (jendela pada fasad).
void genTextures(std::vector<uint8_t>& out);
