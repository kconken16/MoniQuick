// Miras: capas, dibujo propio (sin GDI+) y codigos para compartir. Tambien lee codigos de Valorant y CS2
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <map>
#include <string>
#include <vector>
namespace mira {
using std::wstring;
enum { M_CROSS, M_DOT, M_RING, M_CORNER, M_DRAW, M_IMG, M_TYPES };
enum { P_ON, P_X, P_Y, P_ROT, P_LEN, P_VLEN, P_THICK, P_GAP, P_SIDES, P_SIZE, P_SHAPE, P_ARCS, P_ARCGAP, P_OUT, P_OUTC, P_OUTA, P_COLOR, P_ALPHA, P_SCALE, P_N };
static const wchar_t TYPES[] = L"cdkrwi", KEYS[] = L"oxyrlvtgszfahbkqcpe";      // una letra por tipo y por dato en el codigo
static const int DW = 33, MAXL = 12;      // lado del dibujo a pulso y tope de capas
struct Range { int lo, hi; };
inline Range range(int p) { static const Range r[P_N] = {{0,1},{-150,150},{-150,150},{0,359},{0,80},{-1,80},{1,30},{-20,80},{0,15},{1,120},{0,2},{1,12},{5,170},{0,6},{0,0xFFFFFF},{0,100},{0,0xFFFFFF},{5,100},{5,400}}; return r[p]; }
struct Layer { int t = M_CROSS; std::array<int, P_N> v{}; std::vector<uint8_t> px; wstring img; };
struct Mira { std::vector<Layer> L; int op = 100, ox = 0, oy = 0; };
inline Layer make(int t) { Layer l; l.t = t; l.v = {1,0,0,0,8,-1,2,4,15,t == M_DOT ? 3 : 12,0,1,40,1,0,100,0x00FF66,100,100}; if (t == M_DRAW) { l.px.assign(DW * DW, 0); l.v[P_THICK] = 1; } if (t == M_CORNER) l.v[P_LEN] = 5; return l; }
struct Pic { int w = 0, h = 0; std::vector<uint32_t> p; };      // BGRA premultiplicado
inline std::function<const Pic*(const wstring&)>& images() { static std::function<const Pic*(const wstring&)> f; return f; }

// ---------- codigo propio: MQ1|c:l8,t2,cFF0000|d:z3 ----------
inline wstring hexs(int v) { wchar_t b[16]; swprintf(b, 16, L"%06X", v & 0xFFFFFF); return b; }
inline wstring toCode(const Mira& m, bool local = false) {      // local: incluye las imagenes, que solo existen en esta PC
    wstring s = L"MQ1"; if (m.op != 100 || m.ox || m.oy) s += L"|g:p" + std::to_wstring(m.op) + L",x" + std::to_wstring(m.ox) + L",y" + std::to_wstring(m.oy);
    for (auto& l : m.L) { if (l.t == M_IMG && !local) continue; Layer d = make(l.t); s += L"|"; s += TYPES[l.t]; s += L":"; bool first = true; auto add = [&](const wstring& q) { if (!first) s += L","; first = false; s += q; };
        for (int i = 0; i < P_N; i++) if (l.v[i] != d.v[i]) add(wstring(1, KEYS[i]) + (i == P_COLOR || i == P_OUTC ? hexs(l.v[i]) : std::to_wstring(l.v[i])));
        if (l.t == M_DRAW) { wstring h; for (int i = 0; i < DW * DW; i += 4) { int n = 0; for (int j = 0; j < 4; j++) if (i + j < DW * DW && l.px[i + j]) n |= 8 >> j; h += L"0123456789ABCDEF"[n]; }      // los ceros seguidos se cuentan: Z5.
            wstring z; for (size_t i = 0; i < h.size();) { size_t j = i; while (j < h.size() && h[j] == L'0') j++; if (j - i > 3) { if (j == h.size()) break; z += L"Z" + std::to_wstring(j - i) + L"."; i = j; } else z += h[i++]; } add(L"w" + z); }
        if (l.t == M_IMG) add(L"i" + l.img); }
    return s;
}
inline bool ownCode(const wstring& s, Mira& out) {
    if (s.compare(0, 3, L"MQ1") || s.size() < 6 || s.size() > 7000) return false; Mira m; size_t i = 3;
    while (i < s.size() && s[i] == L'|') { size_t e = s.find(L'|', i + 1); if (e == wstring::npos) e = s.size(); if (e - i < 3 || s[i + 2] != L':') return false; wchar_t k = s[i + 1]; size_t a = i + 3; const wchar_t* tp = wcschr(TYPES, k); if (!tp && k != L'g') return false; Layer l = make(tp ? (int)(tp - TYPES) : 0);
        while (a < e) { wchar_t f = s[a++]; size_t c = s.find(L',', a); if (c == wstring::npos || c > e || f == L'i') c = e; wstring val = s.substr(a, c - a); a = c + 1;
            if (k == L'g') { int n = (int)wcstol(val.c_str(), nullptr, 10); if (f == L'p') m.op = std::clamp(n, 5, 100); else if (f == L'x') m.ox = std::clamp(n, -400, 400); else if (f == L'y') m.oy = std::clamp(n, -400, 400); continue; }
            if (f == L'w' && l.t == M_DRAW) { size_t n = 0; auto put = [&](int q) { for (int j = 0; j < 4; j++, n++) if (n < l.px.size()) l.px[n] = (q >> (3 - j)) & 1; }; for (size_t q = 0; q < val.size() && n < l.px.size(); q++) { if (val[q] == L'Z') { wchar_t* z; long r = wcstol(val.c_str() + q + 1, &z, 10); n += 4 * (size_t)std::clamp(r, 0L, 300L); q = z - val.c_str(); } else if (iswxdigit(val[q])) put((int)wcstol(wstring(1, val[q]).c_str(), nullptr, 16)); } continue; }
            if (f == L'i') { l.img = val; continue; } const wchar_t* p = wcschr(KEYS, f); if (!p || !f) continue; int n = (int)(p - KEYS); Range r = range(n); l.v[n] = std::clamp((int)wcstol(val.c_str(), nullptr, n == P_COLOR || n == P_OUTC ? 16 : 10), r.lo, r.hi); }
        if (k != L'g' && m.L.size() < MAXL) m.L.push_back(l); i = e; }
    if (m.L.empty()) return false; out = m; return true;
}
// ---------- codigos de otros juegos ----------
inline bool valorant(const wstring& s, Mira& out) {      // solo el perfil principal (P)
    std::vector<wstring> t; size_t a = 0; while (a <= s.size()) { size_t e = s.find(L';', a); if (e == wstring::npos) e = s.size(); t.push_back(s.substr(a, e - a)); a = e + 1; } if (t.size() < 4 || t[0] != L"0") return false;
    std::map<wstring, wstring> v; bool in = false, any = false; for (size_t i = 1; i < t.size();) { if (t[i] == L"P") { in = any = true; i++; continue; } if (t[i] == L"A" || t[i] == L"S") { in = false; i++; continue; } if (i + 1 >= t.size()) break; if (in) v[t[i]] = t[i + 1]; i += 2; } if (!any) return false;
    auto f = [&](const wchar_t* k, float d) { auto i = v.find(k); return i == v.end() ? d : (float)wcstod(i->second.c_str(), nullptr); }; auto n = [&](const wchar_t* k, int d) { return (int)lroundf(f(k, (float)d)); }; auto pc = [](float x) { return std::clamp((int)lroundf(x * 100), 0, 100); };
    static const int col[] = {0xFFFFFF, 0x00FF00, 0x7FFF00, 0xDFFF00, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFF0000}; int c = n(L"c", 0), rgb = c >= 0 && c < 8 ? col[c] : 0xFFFFFF; if (c == 8 && v.count(L"u")) rgb = (int)(wcstoul(v[L"u"].substr(0, 6).c_str(), nullptr, 16) & 0xFFFFFF);
    Mira m; int o = n(L"h", 1) ? std::clamp(n(L"t", 1), 0, 6) : 0, oa = pc(f(L"o", .5f)); auto base = [&](int type, float al) { Layer l = make(type); l.v[P_COLOR] = rgb; l.v[P_OUT] = oa ? o : 0; l.v[P_OUTA] = std::max(oa, 1); l.v[P_ALPHA] = std::max(5, pc(al)); return l; };
    for (int k = 1; k >= 0; k--) { wstring q = k ? L"1" : L"0"; auto g = [&](const wchar_t* x, int d) { return n((q + x).c_str(), d); }; float al = f((q + L"a").c_str(), k ? .35f : .8f); int len = g(L"l", k ? 2 : 6), ver = g(L"g", 0) ? g(L"v", k ? 2 : 6) : len, th = g(L"t", 2); if (!g(L"b", 1) || !(len || ver) || th < 1 || al < .02f) continue;
        Layer l = base(M_CROSS, al); l.v[P_LEN] = std::clamp(len, 0, 80); l.v[P_VLEN] = ver == len ? -1 : std::clamp(ver, 0, 80); l.v[P_THICK] = std::clamp(th, 1, 30); l.v[P_GAP] = std::clamp(g(L"o", k ? 10 : 3), -20, 80); m.L.push_back(l); }
    if (n(L"d", 0) && f(L"a", 1) > .02f) { Layer l = base(M_DOT, f(L"a", 1)); l.v[P_SIZE] = std::clamp(n(L"z", 2), 1, 120); m.L.push_back(l); }
    if (m.L.empty()) return false; out = m; return true;
}
inline bool base57(const wstring& s, std::vector<int>& b, size_t bytes) {
    static const wstring D = L"ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789"; b.assign(bytes, 0); for (size_t i = s.size(); i-- > 0;) { size_t d = D.find(s[i]); if (d == wstring::npos) return false; int c = (int)d; for (size_t j = bytes; j-- > 0;) { c += b[j] * 57; b[j] = c & 255; c >>= 8; } if (c) return false; }
    int sum = 0; for (size_t i = 1; i < bytes; i++) sum += b[i]; return (sum & 255) == b[0];
}
inline bool counter(const wstring& s0, Mira& out, int H) {      // H: alto de la pantalla. Los tamaños de CS dependen de ella
    std::vector<int> b; bool now = false; wstring s = s0; if (!s.compare(0, 4, L"CSGO")) { s = s.substr(4); s.erase(std::remove(s.begin(), s.end(), L'-'), s.end()); if (s.size() != 25 || !base57(s, b, 18)) return false; } else if (!s.compare(0, 2, L"CS") && s.size() == 46) { if (!base57(s.substr(2), b, 32)) return false; now = true; } else return false;
    int style, r, g, bl, al, o = 0, oc = 0, len, th; float gap; bool dotOn, T; auto s8 = [](int x) { return x > 127 ? x - 256 : x; };
    if (now) { if (b[1] != 1) return false; int sh = std::max(240, b[2] | b[3] << 8); float k = (float)H / sh; style = b[4] & 31; dotOn = b[4] & 64; T = b[4] & 128; r = b[5]; g = b[6]; bl = b[7]; al = b[8]; oc = b[9] << 16 | b[10] << 8 | b[11]; o = b[13] >> 6 ? 1 : 0; int q = b[14] | b[15] << 8; if (q > 32767) q -= 65536; gap = q * k; len = (int)lroundf(b[16] * k); th = std::max(1, (int)lroundf((b[13] & 63) * k)); }
    else if (b[1] == 1) { float k = H / 480.f; static const int col[] = {0xFA3232, 0x32FA32, 0xFAFA32, 0x3232FA, 0x32FAFA}; gap = s8(b[2]) / 10.f + 4; r = b[4]; g = b[5]; bl = b[6]; al = b[13] >> 4 & 4 ? b[7] : 200; int c = b[10] & 7; if (c < 5) { r = col[c] >> 16; g = col[c] >> 8 & 255; bl = col[c] & 255; } if (b[10] & 8) o = std::max(1, (int)lroundf(b[3] / 2.f)); th = std::max(1, (int)lroundf(b[12] / 10.f * k)); dotOn = b[13] >> 4 & 1; T = b[13] >> 4 & 8; style = (b[13] & 15) >> 1; if (style != 1 && style != 3) style = 4; len = (int)lroundf((b[14] + (b[15] & 31) * 256) / 10.f * k); }
    else if (b[1] == 3 || b[1] == 4) { int sh = std::max(240, b[14] | b[15] << 8); float k = (float)H / sh; style = b[2] & 15; dotOn = b[2] & 64; T = b[2] & 128; r = b[3]; g = b[4]; bl = b[5]; al = b[6]; gap = b[7] * k; len = (int)lroundf(b[8] * k); int bits = b[10] | b[11] << 8 | b[12] << 16 | b[13] << 24; th = std::max(1, (int)lroundf((bits >> 23 & 31) * k)); o = b[1] == 3 ? (b[2] & 32 ? 1 : 0) : (b[13] >> 4 & 3 ? 1 : 0); }
    else return false;
    Mira m; auto base = [&](int t) { Layer l = make(t); l.v[P_COLOR] = r << 16 | g << 8 | bl; l.v[P_ALPHA] = std::clamp((int)lroundf(al / 2.55f), 5, 100); l.v[P_OUT] = std::min(o, 6); l.v[P_OUTC] = oc; l.v[P_THICK] = std::clamp(th, 1, 30); return l; }; int G = std::clamp((int)lroundf(gap), -20, 80);
    if (style == 1 || style == 3) { Layer l = base(M_RING); l.v[P_SIZE] = std::clamp(G + len, 2, 120); m.L.push_back(l); } else if (style == 7 || style == 8 || style == 9) { Layer l = base(M_CORNER); l.v[P_SIZE] = std::clamp(G + len, 2, 120); l.v[P_LEN] = style == 8 ? std::clamp(G + len, 1, 80) : std::clamp(len, 1, 80); m.L.push_back(l); }
    else if (style != 6 && len > 0) { Layer l = base(M_CROSS); l.v[P_LEN] = std::min(len, 80); l.v[P_GAP] = G; if (T) l.v[P_SIDES] = 14; m.L.push_back(l); }
    if (dotOn || style == 6 || m.L.empty()) { Layer l = base(M_DOT); l.v[P_SIZE] = std::clamp(th, 1, 120); m.L.push_back(l); } out = m; return true;
}
inline int fromCode(wstring s, Mira& m, int H) {      // 0 no es un codigo, 1 propio, 2 Valorant, 3 CS2
    auto ws = [](wchar_t c) { return c <= L' ' || c == L'"' || c == 0xA0; }; while (!s.empty() && ws(s.back())) s.pop_back(); size_t a = 0; while (a < s.size() && ws(s[a])) a++; s = s.substr(a); return ownCode(s, m) ? 1 : valorant(s, m) ? 2 : counter(s, m, H) ? 3 : 0;
}

// ---------- dibujo por distancia: bordes rectos exactos al pixel y curvas suaves ----------
// El pixel central es el de abajo a la derecha del centro. Con grosor impar la figura se centra en el
inline bool odd(const Mira& m) { for (auto& l : m.L) if (l.v[P_ON] && !l.v[P_X] && !l.v[P_Y]) { if (l.t == M_CROSS || l.t == M_CORNER) return l.v[P_THICK] & 1; if (l.t == M_DOT) return l.v[P_SIZE] & 1; if (l.t == M_DRAW) return true; } return false; }
inline float pivot(const Layer& l, bool od) { return ((l.t == M_CROSS ? l.v[P_THICK] & 1 : l.t == M_DOT ? l.v[P_SIZE] & 1 : l.t == M_DRAW ? 1 : od) ? .5f : 0.f); }
inline float reach(const Layer& l) { auto& v = l.v; float e = 0; if (l.t == M_CROSS) e = std::hypot((float)std::max(1, std::abs(v[P_GAP]) + std::max(v[P_LEN], v[P_VLEN])) + 1, (float)v[P_THICK]); else if (l.t == M_DOT) e = v[P_SIZE] * .72f + 1; else if (l.t == M_RING) e = v[P_SIZE] + v[P_THICK] / 2.f + 1; else if (l.t == M_CORNER) e = v[P_SIZE] * 1.42f + 2;
    else if (l.t == M_DRAW) { int q = 0; for (int i = 0; i < DW * DW; i++) if (l.px[i]) q = std::max({q, std::abs(i % DW - DW / 2), std::abs(i / DW - DW / 2)}); e = (q + 1) * 1.42f * v[P_THICK] + 1; } else if (auto p = images() ? images()(l.img) : nullptr) e = std::hypot((float)p->w, (float)p->h) * v[P_SCALE] / 200.f + 1; return e + v[P_OUT] * 1.42f; }
inline int extent(const Mira& m) { float e = 2; for (auto& l : m.L) if (l.v[P_ON]) e = std::max(e, reach(l) + std::max(std::abs(l.v[P_X]), std::abs(l.v[P_Y]))); return (int)ceilf(e) + 1; }
inline float boxd(float x, float y, float x0, float y0, float x1, float y1, float o) { return std::max({x0 - o - x, x - x1 - o, y0 - o - y, y - y1 - o}); }
inline float dist(const Layer& l, float x, float y, float o, float hf) {      // en pixeles; negativo por dentro
    auto& v = l.v; float d = 1e9f; int t = v[P_THICK];
    if (l.t == M_CROSS) { float a = (float)(t / 2), G = (float)v[P_GAP], L = (float)v[P_LEN], V = (float)(v[P_VLEN] < 0 ? v[P_LEN] : v[P_VLEN]), q = (float)(t & 1); int s = v[P_SIDES]; if (V > 0) { if (s & 1) d = std::min(d, boxd(x, y, -a, -G - V, -a + t, -G, o)); if (s & 4) d = std::min(d, boxd(x, y, -a, G + q, -a + t, G + q + V, o)); } if (L > 0) { if (s & 2) d = std::min(d, boxd(x, y, G + q, -a, G + q + L, -a + t, o)); if (s & 8) d = std::min(d, boxd(x, y, -G - L, -a, -G, -a + t, o)); } }
    else if (l.t == M_DOT) { int S = v[P_SIZE]; float a = (float)(S / 2); if (v[P_SHAPE] == 0) d = boxd(x, y, -a, -a, -a + S, -a + S, o); else { float X = x - hf, Y = y - hf; d = v[P_SHAPE] == 1 ? std::hypot(X, Y) - S / 2.f - o : (fabsf(X) + fabsf(Y) - S * .7071f) * .7071f - o; } }
    else if (l.t == M_RING) { float X = x - hf, Y = y - hf, r = std::hypot(X, Y); d = fabsf(r - v[P_SIZE]) - t / 2.f - o; int n = v[P_ARCS]; if (n > 1) { float st = 6.2831853f / n, an = atan2f(Y, X); an = an - floorf(an / st) * st - st / 2; float half = (st - std::min(v[P_ARCGAP] * .01745329f, st * .9f)) / 2; d = std::max(d, (fabsf(an) - half) * r - o); } }
    else if (l.t == M_CORNER) { float S = (float)v[P_SIZE], q = hf * 2, L = std::min((float)std::max(v[P_LEN], t), S + hf), X = x > hf ? q - x : x, Y = y > hf ? q - y : y; d = std::min(boxd(X, Y, -S, -S, -S + L, -S + t, o), boxd(X, Y, -S, -S, -S + t, -S + L, o)); }
    else if (l.t == M_DRAW) { int m = DW / 2, cx = (int)floorf(x / t) + m, cy = (int)floorf(y / t) + m, k = (int)ceilf(o / t) + 1; for (int j = std::max(0, cy - k); j <= std::min(DW - 1, cy + k); j++) for (int i = std::max(0, cx - k); i <= std::min(DW - 1, cx + k); i++) if (l.px[j * DW + i]) d = std::min(d, boxd(x, y, (float)(i - m) * t, (float)(j - m) * t, (float)(i - m + 1) * t, (float)(j - m + 1) * t, o)); }
    return d;
}
inline void over(uint32_t& d, uint32_t c, float a) { if (a <= 0) return; uint32_t A = (uint32_t)(a * 255 + .5f); if (!A) return; uint32_t n = 255 - A, r = 0; for (int s = 0; s < 24; s += 8) r |= ((((c >> s) & 255) * A + ((d >> s) & 255) * n + 127) / 255) << s; d = r | ((255 * A + (d >> 24) * n + 127) / 255) << 24; }
inline void draw(Pic& p, const Mira& m, int cx, int cy, int z, int only = -1) {
    bool od = odd(m); for (size_t q = 0; q < m.L.size(); q++) { auto& l = m.L[q]; auto& v = l.v; if ((only >= 0 && only != (int)q) || (!v[P_ON] && only < 0)) continue; float X = (float)(only < 0 ? v[P_X] : 0), Y = (float)(only < 0 ? v[P_Y] : 0), e = reach(l) + 1, hf = pivot(l, od), al = v[P_ALPHA] / 100.f, cs = cosf(v[P_ROT] * -.01745329f), sn = sinf(v[P_ROT] * -.01745329f), iz = 1.f / z; const Pic* im = l.t == M_IMG && images() ? images()(l.img) : nullptr; if (l.t == M_IMG && !im) continue;
        int x0 = std::max(0, cx + (int)floorf((X - e) * z)), x1 = std::min(p.w, cx + (int)ceilf((X + e) * z)), y0 = std::max(0, cy + (int)floorf((Y - e) * z)), y1 = std::min(p.h, cy + (int)ceilf((Y + e) * z));
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { float x = (i + .5f - cx) * iz - X, y = (j + .5f - cy) * iz - Y; if (v[P_ROT]) { float a = x - hf, b = y - hf; x = a * cs - b * sn + hf; y = a * sn + b * cs + hf; } uint32_t& d = p.p[(size_t)j * p.w + i];
            if (im) { float k = 100.f / v[P_SCALE], u = x * k + im->w / 2.f - .5f, w = y * k + im->h / 2.f - .5f; int a = (int)floorf(u), b = (int)floorf(w); if (a < -1 || b < -1 || a >= im->w || b >= im->h) continue; float fu = u - a, fv = w - b, c[4] = {}; for (int n = 0; n < 4; n++) { int xx = a + (n & 1), yy = b + (n >> 1); if (xx < 0 || yy < 0 || xx >= im->w || yy >= im->h) continue; uint32_t s = im->p[(size_t)yy * im->w + xx]; float g = (n & 1 ? fu : 1 - fu) * (n >> 1 ? fv : 1 - fv); for (int h = 0; h < 4; h++) c[h] += ((s >> (8 * h)) & 255) * g; }
                uint32_t r = 0; for (int h = 0; h < 4; h++) r |= (uint32_t)std::min(255.f, c[h] * al + ((d >> (8 * h)) & 255) * (1 - c[3] * al / 255) + .5f) << (8 * h); d = r; continue; }
            float f = std::clamp(.5f - dist(l, x, y, 0, hf) * z, 0.f, 1.f), o = v[P_OUT] ? std::clamp(.5f - dist(l, x, y, (float)v[P_OUT], hf) * z, 0.f, 1.f) * v[P_OUTA] / 100.f : 0; if (f <= 0 && o <= 0) continue; uint32_t s = 0; over(s, v[P_OUTC], o); over(s, v[P_COLOR], f); uint32_t r = 0; float na = 1 - (s >> 24) * al / 255; for (int h = 0; h < 32; h += 8) r |= (uint32_t)std::min(255.f, ((s >> h) & 255) * al + ((d >> h) & 255) * na + .5f) << h; d = r; } }
}
}
