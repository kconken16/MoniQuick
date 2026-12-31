// Texto: dibuja los contornos de Figtree directamente sobre la imagen (stb_truetype).
// Asi se ve igual en cualquier Windows, respeta la transparencia y no depende de fuentes instaladas.
#pragma once
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "stb_truetype.h"
#pragma GCC diagnostic pop
#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <cstdint>
struct Glyph { int w = 0, h = 0, x = 0, y = 0; std::vector<uint8_t> px; };
struct FontFace {
    stbtt_fontinfo f; bool ok = false; int asc = 0, desc = 0; std::unordered_map<uint64_t, Glyph> cache;
    void load(const void* p) { ok = p && stbtt_InitFont(&f, (const uint8_t*)p, 0); int g; if (ok) stbtt_GetFontVMetrics(&f, &asc, &desc, &g); }
    float scale(float px) { return stbtt_ScaleForMappingEmToPixels(&f, px); }
    const Glyph& get(int g, float px, int sub) {
        uint64_t k = ((uint64_t)g << 32) | ((uint64_t)lroundf(px * 16) << 4) | (uint64_t)sub; auto it = cache.find(k); if (it != cache.end()) return it->second;
        if (cache.size() > 3000) cache.clear();
        Glyph o; float s = scale(px); int x0, y0, x1, y1; stbtt_GetGlyphBitmapBoxSubpixel(&f, g, s, s, sub / 4.f, 0, &x0, &y0, &x1, &y1); o.w = x1 - x0; o.h = y1 - y0; o.x = x0; o.y = y0;
        if (o.w > 0 && o.h > 0) { o.px.resize((size_t)o.w * o.h); stbtt_MakeGlyphBitmapSubpixel(&f, o.px.data(), o.w, o.h, o.w, s, s, sub / 4.f, 0, g); }
        return cache[k] = std::move(o);
    }
    float width(const std::wstring& t, float px) { float s = scale(px), x = 0; int prev = 0; for (wchar_t c : t) { int g = stbtt_FindGlyphIndex(&f, c), a, l; if (prev) x += s * stbtt_GetGlyphKernAdvance(&f, prev, g); stbtt_GetGlyphHMetrics(&f, g, &a, &l); x += s * a; prev = g; } return x; }
};
struct Canvas { uint8_t* bits = nullptr; int w = 0, h = 0; int cl = 0, ct = 0, cr = 0, cb = 0; };
// Mezcla en BGRA premultiplicado. boost aclara el trazo: sin el, la letra fina clara sobre negro se ve apagada
inline void drawText(Canvas& c, FontFace& f, const std::wstring& t, float x, float base, float px, uint32_t argb, float boost) {
    static float last = -1; static uint8_t lut[256]; if (last != boost) { for (int i = 0; i < 256; i++) lut[i] = (uint8_t)lroundf(255 * powf(i / 255.f, boost)); last = boost; }
    float s = f.scale(px); int prev = 0, by = (int)lroundf(base); uint32_t A = argb >> 24, R = (argb >> 16) & 255, G = (argb >> 8) & 255, B = argb & 255;
    for (wchar_t ch : t) {
        int g = stbtt_FindGlyphIndex(&f.f, ch), a, l; if (prev) x += s * stbtt_GetGlyphKernAdvance(&f.f, prev, g); float fx = floorf(x); int sub = (int)((x - fx) * 4); const Glyph& q = f.get(g, px, sub);
        int ox = (int)fx + q.x, oy = by + q.y;
        for (int j = std::max(0, c.ct - oy); j < q.h && oy + j < c.cb; j++) { uint8_t* d = c.bits + ((size_t)(oy + j) * c.w + std::max(ox, c.cl)) * 4;
            for (int i = std::max(0, c.cl - ox); i < q.w && ox + i < c.cr; i++, d += 4) { uint32_t v = lut[q.px[(size_t)j * q.w + i]]; if (!v) continue; v = v * A / 255; uint32_t n = 255 - v; d[0] = (uint8_t)((B * v + d[0] * n + 127) / 255); d[1] = (uint8_t)((G * v + d[1] * n + 127) / 255); d[2] = (uint8_t)((R * v + d[2] * n + 127) / 255); d[3] = (uint8_t)((255 * v + d[3] * n + 127) / 255); } }
        stbtt_GetGlyphHMetrics(&f.f, g, &a, &l); x += s * a; prev = g;
    }
}
// Rectangulo redondeado (tambien circulos y lineas) con bordes suaves, escrito directo en la imagen.
// c0 -> c1 en horizontal (dir 1) o vertical (dir 2). stroke > 0 dibuja solo el contorno, hacia dentro.
inline void rasterRR(const Canvas& c, float x, float y, float w, float h, float rad, uint32_t c0, uint32_t c1, int dir, float stroke) {
    rad = std::max(0.f, std::min(rad, std::min(w, h) / 2)); int y0 = std::max(c.ct, (int)floorf(y)), y1 = std::min(c.cb, (int)ceilf(y + h)), x0 = std::max(c.cl, (int)floorf(x)), x1 = std::min(c.cr, (int)ceilf(x + w)); if (y0 >= y1 || x0 >= x1) return;
    float cx = x + w / 2, cy = y + h / 2, hx = w / 2 - rad, hy = h / 2 - rad; auto ch = [](uint32_t v, int s) { return (int)((v >> s) & 255); };
    for (int j = y0; j < y1; j++) {
        uint8_t* row = c.bits + (size_t)j * c.w * 4; float qy = fabsf(j + .5f - cy) - hy; uint32_t base = c0; if (dir == 2) { float t = std::max(0.f, std::min(1.f, (j + .5f - y) / h)); base = 0; for (int s = 0; s < 32; s += 8) base |= (uint32_t)lroundf(ch(c0, s) + (ch(c1, s) - ch(c0, s)) * t) << s; }
        auto cov = [&](float px) { float qx = fabsf(px - cx) - hx, ox = std::max(qx, 0.f), oy = std::max(qy, 0.f); float d = (ox > 0 && oy > 0 ? sqrtf(ox * ox + oy * oy) : std::max(ox, oy)) + std::min(std::max(qx, qy), 0.f) - rad; float a = .5f - d; if (stroke > 0) a = std::min(a, d + stroke + .5f); return a <= 0 ? 0.f : a >= 1 ? 1.f : a; };
        auto put = [&](int i, uint32_t col, float a) { uint32_t A = (uint32_t)(((col >> 24)) * a + .5f); if (!A) return; uint8_t* d = row + i * 4; if (A == 255) { d[0] = col; d[1] = col >> 8; d[2] = col >> 16; d[3] = 255; return; } uint32_t n = 255 - A; d[0] = (uint8_t)(((col & 255) * A + d[0] * n + 127) / 255); d[1] = (uint8_t)((((col >> 8) & 255) * A + d[1] * n + 127) / 255); d[2] = (uint8_t)((((col >> 16) & 255) * A + d[2] * n + 127) / 255); d[3] = (uint8_t)((255 * A + d[3] * n + 127) / 255); };
        auto colAt = [&](int i) { if (dir != 1) return base; float t = std::max(0.f, std::min(1.f, (i + .5f - x) / w)); uint32_t v = 0; for (int s = 0; s < 32; s += 8) v |= (uint32_t)(ch(c0, s) + (ch(c1, s) - ch(c0, s)) * t + .5f) << s; return v; };
        float edge = (qy > -1 ? rad : 0) + stroke + 2; int a = std::min(x1, (int)ceilf(x + edge)), b = std::max(a, (int)floorf(x + w - edge)); if (b > x1) b = x1; if (a < x0) a = x0; if (b < a) b = a;
        for (int i = x0; i < a; i++) put(i, colAt(i), cov(i + .5f)); if (b > a) { float m = cov((a + b) / 2.f); if (m > 0) for (int i = a; i < b; i++) put(i, colAt(i), m); } for (int i = b; i < x1; i++) put(i, colAt(i), cov(i + .5f));
    }
}
inline void rasterLine(const Canvas& c, float x1, float y1, float x2, float y2, uint32_t col, float w) {
    float r = w / 2, dx = x2 - x1, dy = y2 - y1, L = dx * dx + dy * dy; int a = std::max(c.cl, (int)floorf(std::min(x1, x2) - r - 1)), b = std::min(c.cr, (int)ceilf(std::max(x1, x2) + r + 1)), t = std::max(c.ct, (int)floorf(std::min(y1, y2) - r - 1)), e = std::min(c.cb, (int)ceilf(std::max(y1, y2) + r + 1)); uint32_t A0 = col >> 24;
    for (int j = t; j < e; j++) for (int i = a; i < b; i++) { float px = i + .5f - x1, py = j + .5f - y1, k = L > 0 ? std::max(0.f, std::min(1.f, (px * dx + py * dy) / L)) : 0, ex = px - k * dx, ey = py - k * dy, v = r + .5f - sqrtf(ex * ex + ey * ey); if (v <= 0) continue; if (v > 1) v = 1; uint32_t A = (uint32_t)(A0 * v + .5f), n = 255 - A; uint8_t* d = c.bits + ((size_t)j * c.w + i) * 4; for (int s = 0; s < 3; s++) d[s] = (uint8_t)((((col >> (8 * s)) & 255) * A + d[s] * n + 127) / 255); d[3] = (uint8_t)((255 * A + d[3] * n + 127) / 255); }
}
// Onda de x1 a x2 con puntas redondas. amp: altura, len: largo de cada onda, ph: fase, w: grosor. Nace plana a la izquierda
inline void rasterWave(const Canvas& c, float x1, float x2, float cy, float amp, float len, float ph, float w, uint32_t col) {
    float r = w / 2, k = 6.2831853f / len; auto Y = [&](float x) { float f = std::min(1.f, std::min(x - x1, x2 - x) / (len * .35f)); return cy + amp * std::max(0.f, f) * sinf(k * (x - x1) - ph); };
    int a = std::max(c.cl, (int)floorf(x1 - r - 1)), b = std::min(c.cr, (int)ceilf(x2 + r + 1)), t = std::max(c.ct, (int)floorf(cy - amp - r - 1)), e = std::min(c.cb, (int)ceilf(cy + amp + r + 1)); if (x2 <= x1) return;
    for (int i = a; i < b; i++) { float px = i + .5f, q = std::max(x1, std::min(x2, px)), y = Y(q), m = (Y(std::min(x2, q + .5f)) - Y(std::max(x1, q - .5f))), n1 = 1 / sqrtf(1 + m * m), out = fabsf(px - q);
        for (int j = t; j < e; j++) { float dy = fabsf(j + .5f - y) * n1, v = r + .5f - (out > 0 ? hypotf(out, dy) : dy); if (v <= 0) continue; if (v > 1) v = 1; uint32_t A = (uint32_t)((col >> 24) * v + .5f), n = 255 - A; uint8_t* d = c.bits + ((size_t)j * c.w + i) * 4; for (int s = 0; s < 3; s++) d[s] = (uint8_t)((((col >> (8 * s)) & 255) * A + d[s] * n + 127) / 255); d[3] = (uint8_t)((255 * A + d[3] * n + 127) / 255); } }
}
// Arco de radio R y grosor w, de a0 a a1 radianes desde arriba y en el sentido del reloj, con puntas redondas
inline void rasterArc(const Canvas& c, float x, float y, float R, float w, float a0, float a1, uint32_t col) {
    float r = w / 2, mid = (a0 + a1) / 2, half = (a1 - a0) / 2; if (half <= 0) return; int a = std::max(c.cl, (int)floorf(x - R - r - 1)), b = std::min(c.cr, (int)ceilf(x + R + r + 1)), t = std::max(c.ct, (int)floorf(y - R - r - 1)), e = std::min(c.cb, (int)ceilf(y + R + r + 1)); float ex[2] = {x + R * sinf(a0), x + R * sinf(a1)}, ey[2] = {y - R * cosf(a0), y - R * cosf(a1)};
    for (int j = t; j < e; j++) for (int i = a; i < b; i++) { float px = i + .5f, py = j + .5f, an = remainderf(atan2f(px - x, y - py) - mid, 6.2831853f), d = fabsf(an) <= half ? fabsf(hypotf(px - x, py - y) - R) : std::min(hypotf(px - ex[0], py - ey[0]), hypotf(px - ex[1], py - ey[1])), v = r + .5f - d; if (v <= 0) continue; if (v > 1) v = 1; uint32_t A = (uint32_t)((col >> 24) * v + .5f), n = 255 - A; uint8_t* q = c.bits + ((size_t)j * c.w + i) * 4; for (int s = 0; s < 3; s++) q[s] = (uint8_t)((((col >> (8 * s)) & 255) * A + q[s] * n + 127) / 255); q[3] = (uint8_t)((255 * A + q[3] * n + 127) / 255); }
}
// Luna: el circulo (x, y, r) menos el circulo (x2, y2, r2)
inline void rasterMoon(const Canvas& c, float x, float y, float r, float x2, float y2, float r2, uint32_t col) {
    int a = std::max(c.cl, (int)floorf(x - r - 1)), b = std::min(c.cr, (int)ceilf(x + r + 1)), t = std::max(c.ct, (int)floorf(y - r - 1)), e = std::min(c.cb, (int)ceilf(y + r + 1));
    for (int j = t; j < e; j++) for (int i = a; i < b; i++) { float px = i + .5f, py = j + .5f, v = std::min(r + .5f - hypotf(px - x, py - y), hypotf(px - x2, py - y2) - r2 + .5f); if (v <= 0) continue; if (v > 1) v = 1; uint32_t A = (uint32_t)((col >> 24) * v + .5f), n = 255 - A; uint8_t* d = c.bits + ((size_t)j * c.w + i) * 4; for (int s = 0; s < 3; s++) d[s] = (uint8_t)((((col >> (8 * s)) & 255) * A + d[s] * n + 127) / 255); d[3] = (uint8_t)((255 * A + d[3] * n + 127) / 255); }
}
