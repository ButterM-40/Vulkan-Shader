#pragma once

// Declarations only - the implementation is compiled once in src/stb_impl.cpp
// (STB_TRUETYPE_IMPLEMENTATION must be defined in exactly one translation
// unit, and Font.h is included from more than one .cpp here).
#include <stb_truetype.h>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct GlyphInfo {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;  // atlas UV rect
    float width = 0, height = 0;           // glyph quad size in raster pixels
    float xoff = 0, yoff = 0;              // pen-to-quad-top-left offset, in raster pixels
    float advance = 0;                     // horizontal advance to the next glyph, in raster pixels
};

// Rasterizes a signed-distance-field atlas for a TTF's printable ASCII range
// via stb_truetype, so text can be drawn at any on-screen size from one atlas
// with crisp anti-aliased fill/outline effects (see shaders/text.frag).
class FontAtlas {
public:
    FontAtlas(const std::string& ttfPath, float pixelHeight, int firstChar = 32, int charCount = 95, int sdfPadding = 6) {
        std::ifstream file(ttfPath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            throw std::runtime_error("failed to open font: " + ttfPath);
        }
        size_t size = static_cast<size_t>(file.tellg());
        fontData.resize(size);
        file.seekg(0);
        file.read(reinterpret_cast<char*>(fontData.data()), static_cast<std::streamsize>(size));

        stbtt_fontinfo font{};
        if (!stbtt_InitFont(&font, fontData.data(), stbtt_GetFontOffsetForIndex(fontData.data(), 0))) {
            throw std::runtime_error("failed to parse font: " + ttfPath);
        }

        float scale = stbtt_ScaleForPixelHeight(&font, pixelHeight);
        int ascentRaw, descentRaw, lineGapRaw;
        stbtt_GetFontVMetrics(&font, &ascentRaw, &descentRaw, &lineGapRaw);
        ascent = ascentRaw * scale;
        lineHeight = (ascentRaw - descentRaw + lineGapRaw) * scale;

        struct Raster {
            int codepoint;
            unsigned char* bitmap;
            int w, h, xoff, yoff;
            float advance;
            int atlasX, atlasY;
        };
        std::vector<Raster> rasters;
        rasters.reserve(static_cast<size_t>(charCount));

        const int maxAtlasWidth = 512;
        int cursorX = 0, cursorY = 0, rowHeight = 0;

        for (int i = 0; i < charCount; ++i) {
            int codepoint = firstChar + i;
            int advanceInt, lsb;
            stbtt_GetCodepointHMetrics(&font, codepoint, &advanceInt, &lsb);

            int w = 0, h = 0, xoff = 0, yoff = 0;
            unsigned char* bitmap = stbtt_GetCodepointSDF(&font, scale, codepoint, sdfPadding, 128, 32.0f, &w, &h, &xoff, &yoff);

            int px = 0, py = 0;
            if (bitmap) {
                if (cursorX + w > maxAtlasWidth) {
                    cursorX = 0;
                    cursorY += rowHeight + 1;
                    rowHeight = 0;
                }
                px = cursorX;
                py = cursorY;
                cursorX += w + 1;
                rowHeight = std::max(rowHeight, h);
            }

            rasters.push_back({codepoint, bitmap, w, h, xoff, yoff, advanceInt * scale, px, py});
        }

        atlasWidth = static_cast<uint32_t>(maxAtlasWidth);
        atlasHeight = static_cast<uint32_t>(cursorY + rowHeight + 1);
        atlasPixels.assign(static_cast<size_t>(atlasWidth) * atlasHeight, 0);

        for (const auto& r : rasters) {
            GlyphInfo info{};
            if (r.bitmap) {
                for (int y = 0; y < r.h; ++y) {
                    for (int x = 0; x < r.w; ++x) {
                        atlasPixels[static_cast<size_t>(r.atlasY + y) * atlasWidth + (r.atlasX + x)] = r.bitmap[y * r.w + x];
                    }
                }
                info.u0 = static_cast<float>(r.atlasX) / static_cast<float>(atlasWidth);
                info.v0 = static_cast<float>(r.atlasY) / static_cast<float>(atlasHeight);
                info.u1 = static_cast<float>(r.atlasX + r.w) / static_cast<float>(atlasWidth);
                info.v1 = static_cast<float>(r.atlasY + r.h) / static_cast<float>(atlasHeight);
                info.width = static_cast<float>(r.w);
                info.height = static_cast<float>(r.h);
                info.xoff = static_cast<float>(r.xoff);
                info.yoff = static_cast<float>(r.yoff);
                stbtt_FreeSDF(r.bitmap, nullptr);
            }
            info.advance = r.advance;
            glyphs[r.codepoint] = info;
        }
    }

    const GlyphInfo* glyph(int codepoint) const {
        auto it = glyphs.find(codepoint);
        return it != glyphs.end() ? &it->second : nullptr;
    }

    float measureWidth(const std::string& text) const {
        float w = 0.0f;
        for (unsigned char c : text) {
            if (const GlyphInfo* g = glyph(static_cast<int>(c))) {
                w += g->advance;
            }
        }
        return w;
    }

    float lineHeightPx() const { return lineHeight; }
    float ascentPx() const { return ascent; }

    uint32_t atlasWidth = 0;
    uint32_t atlasHeight = 0;
    std::vector<uint8_t> atlasPixels;  // single-channel SDF, row-major, atlasWidth * atlasHeight bytes

private:
    std::vector<uint8_t> fontData;
    std::unordered_map<int, GlyphInfo> glyphs;
    float lineHeight = 0.0f;
    float ascent = 0.0f;
};
