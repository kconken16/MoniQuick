// Moni Quick: control por DDC/CI de todos los monitores conectados, con crosshair superpuesto.
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <objidl.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <functional>
#include <tuple>
using std::min; using std::max;
#include <gdiplus.h>
#include "ddc.h"
#include "glyphs.h"
#include "mira.h"
#include "miras.h"
#include "actualiza.h"
namespace gp = Gdiplus;
using std::wstring; using MonP = std::shared_ptr<Mon>;

static const wchar_t* APP = L"Moni Quick";
static const wchar_t* VERSION = L"2.6.0-beta";
static const wchar_t* CLS = L"MoniQuick_Main";
enum { WM_TRAY = WM_APP + 2, WM_UPD = WM_APP + 40, TM_REBUILD = 1, TM_NOTICE, TM_TOP, TM_SAVE, TM_ANIM, TM_NIGHT, TM_UPD, TM_UPGO, HK_BASE = 50, HK_PROFILE = 100 };

// ---------- estado ----------
static HWND W, Edit, Cross; static HINSTANCE HI; static std::vector<MonP> Mons; static wstring Ini;
static std::map<wstring, std::map<int,int>> Start;            // valores al abrir la app, para "Deshacer cambios"
static int Tab = 0, Order[3] = {0, 1, 2}; static float K = 1; static int Scroll = 0, ContentH = 0; static bool Quit = false, Tracking = false;
static wstring Notice; static bool NoticeBad = false; static POINT Mouse{-1,-1};
static act::Msg Up; static bool UpOpen = false, UpAuto = true, UpSelf = false, UpAsk = false; static int UpScroll = 0, UpMax = 0; static float UpPh = 0;
static void openUp(); static void checkUp(bool manual);
static bool AskLang = false;      // primera vez: se elige el idioma antes de mostrar nada mas
static bool ShowExp = false, WarnedExp = false, ToTray = true, StartMin = false, Eco = true; static int XTab = 0, STab = 0, Step = 5; static HICON AppIco; static ULONGLONG ApplyUntil = 0; static ULONGLONG LastRefresh = 0, LastRebuild = 0;
struct Profile { int id; wstring name; };
static std::vector<Profile> Profs, CrossSaved; static int ActiveProf = 0;
static std::map<int, bool> SecOpen{{S_IMG,true},{S_COLOR,false},{S_GAME,false},{S_AXIS,false},{S_SYS,false},{S_EXP,false}};

// ---------- configuracion (ini UTF-16) ----------
static std::unordered_map<wstring, wstring> IniCache;      // cada pintado consulta muchos nombres: el archivo se lee una sola vez por clave
static wstring iget(const wstring& s, const wstring& k, const wchar_t* d = L"") {
    static const wchar_t* none = L"\x01"; wstring c = s + L"\n" + k; auto it = IniCache.find(c); if (it == IniCache.end()) { std::vector<wchar_t> b(8192); GetPrivateProfileStringW(s.c_str(), k.c_str(), none, b.data(), (DWORD)b.size(), Ini.c_str()); it = IniCache.emplace(c, b.data()).first; } return it->second == none ? wstring(d) : it->second;
}
static int igeti(const wstring& s, const wstring& k, int d) { wstring v = iget(s, k); if (v.empty()) return d; return (int)wcstol(v.c_str(), nullptr, 10); }
static void iset(const wstring& s, const wstring& k, const wstring& v) { WritePrivateProfileStringW(s.c_str(), k.c_str(), v.c_str(), Ini.c_str()); IniCache.erase(s + L"\n" + k); }
static void iset(const wstring& s, const wstring& k, int v) { iset(s, k, std::to_wstring(v)); }
static void idel(const wstring& s, const wchar_t* k = nullptr) { WritePrivateProfileStringW(s.c_str(), k, nullptr, Ini.c_str()); IniCache.clear(); }
static std::vector<wstring> isection(const wstring& s) { std::vector<wchar_t> b(65536); DWORD n = GetPrivateProfileSectionW(s.c_str(), b.data(), (DWORD)b.size(), Ini.c_str()); std::vector<wstring> r; for (wchar_t* p = b.data(); p < b.data() + n && *p; p += wcslen(p) + 1) r.push_back(p); return r; }
static void initIni() {
    wchar_t d[MAX_PATH]; SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, d); wstring dir = wstring(d) + L"\\MoniQuick", old = wstring(d) + L"\\Monitores\\config.ini"; CreateDirectoryW(dir.c_str(), nullptr); Ini = dir + L"\\config.ini"; CopyFileW(old.c_str(), Ini.c_str(), TRUE);      // hereda la configuracion de la version anterior
    HANDLE f = CreateFileW(Ini.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) { WORD bom = 0xFEFF; DWORD n; WriteFile(f, &bom, 2, &n, nullptr); CloseHandle(f); iset(L"App", L"experimental", 0); }
}

// ---------- tema: OLED y Cristal, tomados de Zenit ----------
using Col = gp::Color;
static Col C(DWORD argb) { return Col(argb); }
static Col mix(Col a, Col b, float t) { auto f = [&](int x, int y) { return (BYTE)lroundf(x + (y - x) * t); }; return Col(255, f(a.GetR(), b.GetR()), f(a.GetG(), b.GetG()), f(a.GetB(), b.GetB())); }
static Col alpha(Col c, int a) { return Col((BYTE)a, c.GetR(), c.GetG(), c.GetB()); }
static struct Theme { bool glass = false; DWORD accent = 0xFFFF3B2F; int see = 75, size = 100, radius = 20, weight = 0; bool anim = true;
    Col bg, card, card2, border, edge, text, muted, faint, off, seg, hover, acc, onAcc, ink, tint, warn, bad; } T;
static const std::pair<DWORD, const wchar_t*> ACCENTS[] = {{0xFFFF3B2F,L"Rojo fuego"},{0xFFD7263D,L"Carmesí"},{0xFFFF6A1A,L"Ascua"},{0xFF3DDC97,L"Verde"},{0xFF5B8CFF,L"Azul"},{0xFFA78BFA,L"Violeta"},{0xFFFF9F43,L"Naranja"},{0xFFFF5C7A,L"Rojo"},{0xFF22D3EE,L"Cian"}};
static void applyTheme() {
    T.acc = C(T.accent); float lum = (0.299f*T.acc.GetR() + 0.587f*T.acc.GetG() + 0.114f*T.acc.GetB()) / 255; T.onAcc = lum > 0.55f ? C(0xFF0A0F0C) : C(0xFFFFFFFF);
    T.warn = C(0xFFF5B74A); T.bad = C(0xFFFF7B8F);
    if (T.glass) {
        float k = T.see / 100.f; T.bg = alpha(C(0xFF07080B), (int)lroundf((0.86f - 0.58f * k) * 255));
        T.card = alpha(C(0xFF101216), (int)lroundf((0.90f - 0.35f * k) * 255)); T.card2 = C(0x1CFFFFFF); T.border = C(0x1FFFFFFF); T.edge = C(0x52FFFFFF);
        T.text = C(0xFFFFFFFF); T.muted = C(0xE6FFFFFF); T.faint = C(0xB8FFFFFF); T.off = C(0x47FFFFFF); T.seg = C(0x40FFFFFF); T.hover = C(0x24FFFFFF);
        T.ink = mix(T.acc, C(0xFFFFFFFF), 0.5f); T.tint = alpha(T.acc, 0x52);
    } else {
        T.bg = C(0xFF000000); T.card = C(0xFF101114); T.card2 = C(0xFF1A1C20); T.border = T.edge = C(0xFF26231F); T.text = C(0xFFFFF1DC); T.muted = C(0xFFA89F92); T.faint = C(0xFF8A8276);
        T.off = C(0xFF35312B); T.seg = C(0xFF35312B); T.hover = C(0xFF1B1916); T.ink = T.acc; T.tint = mix(T.card, T.acc, 0.16f);
    }
}
static void applyGlass() {      // mismo metodo que Zenit: desenfoque simple de Windows, el tinte lo pinta la app
    struct BB { DWORD flags; BOOL enable; HRGN rgn; BOOL trans; }; HRGN rg = CreateRectRgn(0, 0, -1, -1);
    DWM_BLURBEHIND bb{}; bb.dwFlags = DWM_BB_ENABLE | DWM_BB_BLURREGION; bb.fEnable = T.glass; bb.hRgnBlur = rg; DwmEnableBlurBehindWindow(W, &bb); DeleteObject(rg);
    struct ACC { int state, flags; UINT color; int anim; }; struct DATA { int attr; void* p; SIZE_T n; };
    typedef BOOL(WINAPI * Fn)(HWND, DATA*); auto fn = (Fn)(void*)GetProcAddress(GetModuleHandleW(L"user32"), "SetWindowCompositionAttribute");
    if (fn) { ACC a{T.glass ? 3 : 0, 0, 0, 0}; DATA d{19, &a, sizeof a}; fn(W, &d); }
    BOOL dark = TRUE; DwmSetWindowAttribute(W, 20, &dark, sizeof dark); COLORREF bc = T.glass ? 0x40383A : 0x231E1C; DwmSetWindowAttribute(W, 34, &bc, sizeof bc); int round = 2; DwmSetWindowAttribute(W, 33, &round, sizeof round);
}
static void saveTheme() { iset(L"Tema", L"cristal", T.glass); wchar_t b[16]; swprintf(b, 16, L"%06X", (unsigned)(T.accent & 0xFFFFFF)); iset(L"Tema", L"acento", b); iset(L"Tema", L"transparencia", T.see); iset(L"Tema", L"tamano", T.size); iset(L"Tema", L"esquinas", T.radius); iset(L"Tema", L"letra", T.weight); iset(L"Tema", L"animaciones", T.anim); }
static void updateScale() { K = GetDpiForWindow(W) / 96.f * T.size / 100.f; }
static int S(float v) { return (int)lroundf(v * K); }

static std::vector<wstring> Log; static wstring LogPath; static int LogTab = 0;
static void note(const wstring& s) {      // actividad: pantalla de Registro y registro.log
    SYSTEMTIME t; GetLocalTime(&t); wchar_t b[32]; swprintf(b, 32, L"%04d-%02d-%02d %02d:%02d ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute); Log.push_back(b + s); if (Log.size() > 300) Log.erase(Log.begin());
    wstring l = Log.back() + L"\r\n"; char u[1024]; int n = WideCharToMultiByte(CP_UTF8, 0, l.c_str(), (int)l.size(), u, sizeof u, nullptr, nullptr); HANDLE f = CreateFileW(LogPath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr); if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, u, n, &w, nullptr); CloseHandle(f); }
}
static void openLog() {
    LogPath = Ini.substr(0, Ini.rfind(L'\\')) + L"\\registro.log"; HANDLE f = CreateFileW(LogPath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return; DWORD sz = GetFileSize(f, nullptr), from = sz > 24000 ? sz - 24000 : 0, n = 0; std::string b(sz - from, 0); SetFilePointer(f, from, nullptr, FILE_BEGIN); ReadFile(f, &b[0], (DWORD)b.size(), &n, nullptr); CloseHandle(f);
    if (from) { b.erase(0, b.find('\n') + 1); f = CreateFileW(LogPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f != INVALID_HANDLE_VALUE) { WriteFile(f, b.data(), (DWORD)b.size(), &n, nullptr); CloseHandle(f); } }
    int k = MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), nullptr, 0); wstring t(k, 0), l; MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), &t[0], k); for (wchar_t c : t) if (c == L'\n') { if (l.size() > 17) Log.push_back(l); l.clear(); } else if (c != L'\r') l += c;
}
static void say(const wstring& s, bool bad = false) { note(s); Notice = s; NoticeBad = bad; SetTimer(W, TM_NOTICE, 7000, nullptr); InvalidateRect(W, nullptr, FALSE); }
static void redraw() { InvalidateRect(W, nullptr, FALSE); }

// ---------- monitores ----------
static wstring model(const MonP& m) { return m->id.substr(0, m->id.find(L'#')); }
static wstring monName(const MonP& m) { return iget(L"Monitores", model(m), m->name.c_str()); }
static wstring featKey(const MonP& m, int c) { return model(m) + L":" + hex2(c); }
static wstring featName(const MonP& m, const Feat& f) { return iget(L"Nombres", featKey(m, f.code), f.label.c_str()); }
static bool hiddenF(const MonP& m, int c) { return igeti(L"Ocultos", featKey(m, c), 0) != 0; }
static const Feat* feat(const MonP& m, int c) { for (auto& f : m->feats) if (f.code == c) return &f; return nullptr; }
static bool visible(const MonP& m, const Feat& f) { auto i = m->val.find(f.code); return i != m->val.end() && i->second.ok && (f.list || i->second.max > 0); }
static float pct(const Val& v) { return v.max > 0 ? 100.f * v.cur / v.max : 0; }

// Control "Todos": por defecto mueve cada monitor lo mismo y conserva la diferencia entre ellos
struct Master { bool on = false; float base = 0, pos = 0; std::map<wstring, float> from; }; static std::map<int, Master> Ms; static bool Equal = false;
static bool masterHas(int c) { for (auto& m : Mons) if (m->val.count(c) && m->val[c].ok) return true; return false; }
static float masterPos(int c) { auto& k = Ms[c]; if (k.on) return k.pos; float s = 0; int n = 0; for (auto& m : Mons) if (m->val.count(c) && m->val[c].ok) { s += pct(m->val[c]); n++; } return n ? s / n : 0; }
static void setMon(const MonP& m, int c, int v) { auto& x = m->val[c]; if (x.ok && x.cur == v) return; x.cur = v; m->set(c, v); }
static void masterSet(int c, float p) {
    auto& k = Ms[c]; p = std::clamp(p, 0.f, 100.f);
    if (!k.on) { k.base = masterPos(c); k.from.clear(); for (auto& m : Mons) if (m->val.count(c) && m->val[c].ok) k.from[m->id] = pct(m->val[c]); k.on = true; }
    k.pos = p;
    for (auto& m : Mons) if (k.from.count(m->id) && m->val[c].max > 0) { float t = Equal ? p : std::clamp(k.from[m->id] + p - k.base, 0.f, 100.f); setMon(m, c, (int)lroundf(t * m->val[c].max / 100)); }
    ActiveProf = 0; redraw();
}
static void userSet(const MonP& m, int c, int v) { Ms[c].on = false; ActiveProf = 0; setMon(m, c, v); redraw(); }

// La app se abre en ingles; el espanol se elige en Ajustes
static void setLang(bool en) { English = en; for (auto& m : Mons) if (!m->feats.empty()) m->feats = features(m->id, m->caps, !m->caps.empty()); }
static void rebuild() {
    LastRebuild = GetTickCount64(); for (auto& m : Mons) m->quit();
    Mons = ddc::enumerate(); std::stable_sort(Mons.begin(), Mons.end(), [](const MonP& a, const MonP& b) { return a->rc.left != b->rc.left ? a->rc.left < b->rc.left : a->rc.top < b->rc.top; });
    Ms.clear();
    for (auto& m : Mons) { m->ui = W; wstring c = iget(L"Caps", m->id); m->capsCache.assign(c.begin(), c.end()); ddc::start(m); }
    LastRefresh = GetTickCount64(); redraw();
}
static bool inProfile(const Feat& f) { return f.sec != S_SYS && f.sec != S_EXP; }
static std::map<wstring, std::map<int,int>> snapshot() { std::map<wstring, std::map<int,int>> r; for (auto& m : Mons) for (auto& f : m->feats) if (inProfile(f) && visible(m, f)) r[m->id][f.code] = m->val[f.code].cur; return r; }
static int applyValues(const std::map<wstring, std::map<int,int>>& s, bool force = false) {      // force: reescribe aunque el valor guardado parezca igual
    int hit = 0; Ms.clear(); ApplyUntil = GetTickCount64() + 9000;
    for (auto& m : Mons) { auto it = s.find(m->id); if (it == s.end() || m->noddc) continue; hit++; auto& want = it->second;
        auto differs = [&](int c) { auto w = want.find(c); auto f = feat(m, c); if (w == want.end() || !f || m->val[c].cur == w->second) return false; return !f->list || std::any_of(f->vals.begin(), f->vals.end(), [&](auto& p) { return p.first == w->second; }); };
        bool all = force;                      // un cambio de modo altera lo demas: entonces se reescribe todo
        auto listed = [&](int c) { auto f = feat(m, c); return want.count(c) && f && std::any_of(f->vals.begin(), f->vals.end(), [&](auto& p) { return p.first == want.at(c); }); };
        for (int c : {0xDC, 0xF0, 0x14}) if (differs(c) || (c == 0x14 && all && listed(c))) { all = true; m->val[c].cur = want.at(c); m->set(c, want.at(c)); }
        int tone = want.count(0x14) ? want.at(0x14) : m->val[0x14].cur;
        for (auto& [c, v] : want) { if (c == 0xDC || c == 0xF0 || c == 0x14) continue; auto f = feat(m, c); if (!f || (f->list && !listed(c))) continue; bool rgb = c == 0x16 || c == 0x18 || c == 0x1A;
            if (differs(c) || (all && !(rgb && tone != 0x0B && tone != 0x0C && tone != 0))) { m->val[c].cur = v; m->set(c, v); } } }
    redraw(); return hit;
}

// ---------- crosshair ----------
using namespace mira;
static Mira X; static bool XOn = false; static wstring XMon, XPick; static int XSel = 0;      // XPick: mira elegida en la galeria. XSel: capa elegida en el diseñador
static const Pic* loadImg(const wstring& path) {      // las imagenes se leen una vez; se reducen a 512
    static std::map<wstring, Pic> cache; if (path.empty()) return nullptr; auto it = cache.find(path); if (it != cache.end()) return it->second.w ? &it->second : nullptr; Pic& p = cache[path];
    gp::Bitmap f(path.c_str()); if (f.GetLastStatus() != gp::Ok || !f.GetWidth()) { say(TR(L"No se pudo abrir la imagen del crosshair."), true); return nullptr; }
    float k = min(1.f, 512.f / max(f.GetWidth(), f.GetHeight())); int w = max(1, (int)(f.GetWidth() * k)), h = max(1, (int)(f.GetHeight() * k)); p.p.assign((size_t)w * h, 0);
    { gp::Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)p.p.data()); gp::Graphics g(&b); g.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic); g.DrawImage(&f, gp::Rect(0, 0, w, h), 0, 0, f.GetWidth(), f.GetHeight(), gp::UnitPixel); } p.w = w; p.h = h; return &p;
}
static MonP crossMon() { for (auto& m : Mons) if (m->id == XMon) return m; for (auto& m : Mons) if (m->primary) return m; return Mons.empty() ? nullptr : Mons[0]; }
static void updateCross() {
    MonP m = crossMon(); if (!XOn || !m) { ShowWindow(Cross, SW_HIDE); return; }
    int e = extent(X), n = 2 * e; BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), n, -n, 1, 32, BI_RGB, 0, 0, 0, 0, 0}; void* bits; HDC sc = GetDC(nullptr), dc = CreateCompatibleDC(sc); HBITMAP bm = CreateDIBSection(sc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bm) { Pic q; q.w = q.h = n; q.p.assign((size_t)n * n, 0); draw(q, X, e, e, 1); memcpy(bits, q.p.data(), q.p.size() * 4);
        HGDIOBJ old = SelectObject(dc, bm); POINT src{0,0}, pos{(m->rc.left + m->rc.right) / 2 - e + X.ox, (m->rc.top + m->rc.bottom) / 2 - e + X.oy}; SIZE sz{n, n}; BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(X.op * 255 / 100), AC_SRC_ALPHA};
        UpdateLayeredWindow(Cross, sc, &pos, &sz, dc, &src, 0, &bf, ULW_ALPHA); SelectObject(dc, old); DeleteObject(bm); }
    DeleteDC(dc); ReleaseDC(nullptr, sc); SetWindowPos(Cross, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void saveX(const wstring& sec) { iset(sec, L"codigo", toCode(X, true)); }
static bool readX(const wstring& sec, Mira& m) {
    if (ownCode(iget(sec, L"codigo"), m)) return true; if (iget(sec, L"largo").empty()) return false;      // guardado por una version anterior a la 2.5
    auto g = [&](const wchar_t* k, int d) { return igeti(sec, k, d); }; m = {}; m.op = std::clamp(g(L"opacidad", 100), 5, 100); m.ox = g(L"x", 0); m.oy = g(L"y", 0); int col = g(L"color", 0x00FF66) & 0xFFFFFF, out = std::clamp(g(L"borde", 1), 0, 6); auto base = [&](int t) { Layer l = make(t); l.v[P_COLOR] = col; l.v[P_OUT] = out; return l; }; auto put = [](Layer& l, int p, int v) { Range q = range(p); l.v[p] = std::clamp(v, q.lo, q.hi); };
    if (wstring f = iget(sec, L"png"); !f.empty()) { Layer l = base(M_IMG); l.img = f; put(l, P_SCALE, g(L"escala", 100)); m.L = {l}; return true; }
    if (g(L"lineas", 1)) { Layer l = base(M_CROSS); put(l, P_LEN, g(L"largo", 8)); put(l, P_THICK, g(L"grosor", 2)); put(l, P_GAP, g(L"separacion", 4)); if (g(L"t", 0)) l.v[P_SIDES] = 14; m.L.push_back(l); } if (g(L"circulo", 0)) { Layer l = base(M_RING); put(l, P_SIZE, g(L"radio", 14)); put(l, P_THICK, g(L"anillo", 2)); m.L.push_back(l); }
    if (g(L"punto", 0)) { Layer l = base(M_DOT); int d = g(L"tpunto", 4); put(l, P_SIZE, d); l.v[P_SHAPE] = d >= 4; m.L.push_back(l); } if (m.L.empty()) m.L.push_back(base(M_DOT)); return true;
}
static void CALLBACK onForeground(HWINEVENTHOOK, DWORD, HWND h, LONG, LONG, DWORD, DWORD) { if (XOn && h != W) SetTimer(W, TM_TOP, 400, nullptr); }      // solo cuando cambia la ventana activa
static std::vector<wstring> Undo, Redo; static wstring UndoNow;      // historial de codigos: cada cambio se anota medio segundo despues, para que un arrastre sea un solo paso
static void remember() { wstring c = toCode(X, true); if (c == UndoNow) return; if (!UndoNow.empty()) Undo.push_back(UndoNow); if (Undo.size() > 100) Undo.erase(Undo.begin()); Redo.clear(); UndoNow = c; }
static void crossSaved() { remember(); saveX(L"Crosshair"); iset(L"Crosshair", L"elegida", XPick); }
static void crossChanged() { XSel = std::clamp(XSel, 0, max(0, (int)X.L.size() - 1)); SetTimer(W, TM_SAVE, 500, nullptr); updateCross(); redraw(); }
static void timeTravel(bool back) { remember(); auto &a = back ? Undo : Redo, &b = back ? Redo : Undo; if (a.empty()) return; b.push_back(UndoNow); UndoNow = a.back(); a.pop_back(); ownCode(UndoNow, X); XPick.clear(); crossChanged(); }
static void useMira(const Mira& m, const wstring& pick) { remember(); int x = X.ox, y = X.oy; X = m; if (!m.ox && !m.oy) { X.ox = x; X.oy = y; } XPick = pick; XSel = 0; crossChanged(); }
static void toggleCross() { XOn = !XOn; iset(L"Crosshair", L"activo", XOn); updateCross(); redraw(); }

// ---------- listas con nombre (perfiles y crosshairs) ----------
static std::vector<Profile> loadList(const wchar_t* sec) { std::vector<Profile> r; for (auto& l : isection(sec)) { size_t e = l.find(L'='); if (e != wstring::npos) r.push_back({(int)wcstol(l.c_str(), nullptr, 10), l.substr(e + 1)}); } return r; }
static int addTo(std::vector<Profile>& l, const wchar_t* sec, const wstring& name) { int id = 1; for (auto& p : l) id = max(id, p.id + 1); l.push_back({id, name}); iset(sec, std::to_wstring(id), name); return id; }
using Vals = std::map<wstring, std::map<int,int>>;
static void saveValues(const wstring& s, const Vals& r) { idel(s); for (auto& [mid, vals] : r) for (auto& [c, v] : vals) iset(s, mid + L"|" + hex2(c), v); }
static Vals loadValues(const wstring& s) { Vals r; for (auto& l : isection(s)) { size_t e = l.rfind(L'='), b = l.rfind(L'|'); if (e == wstring::npos || b == wstring::npos || b > e) continue; r[l.substr(0, b)][(int)wcstol(l.substr(b + 1, e - b - 1).c_str(), nullptr, 16)] = (int)wcstol(l.c_str() + e + 1, nullptr, 10); } return r; }
static void saveProfile(int id) { saveValues(L"Perfil" + std::to_wstring(id), snapshot()); }

// ---------- modos Noche y Trabajo ----------
static const wchar_t* MODE_NAME[] = {L"", L"Noche", L"Trabajo", L"Día"};
struct ModeCfg { int nits, warm; }; static ModeCfg MC[4] = {{0, 0}, {50, 60}, {120, 0}, {200, 0}}; static const wchar_t* MKEY[] = {L"", L"noche", L"trabajo", L"dia"}; static int ModeOn = 0; static bool AutoNight = false; static int NightFrom = 20, NightTo = 7, NightWas = -1;
static wstring modeSec(int n) { return n == 1 ? L"ModoNoche" : n == 2 ? L"ModoTrabajo" : L"ModoDia"; }
static Vals modeSnapshot() { Vals r; for (auto& m : Mons) for (auto& f : m->feats) if ((f.sec == S_IMG || f.sec == S_COLOR) && visible(m, f)) r[m->id][f.code] = m->val[f.code].cur; return r; }
// Paneles con datos propios: luminancia (cd/m2) a brillo 0 y 100, y RGB que deja el blanco neutro.
// ASUS: medida publicada (38-370, blanco a unos 7200 K). BenQ y Samsung: maximo de su ficha; el minimo es estimado.
struct Panel { const wchar_t* model; float lo, hi; int base; float r, g, b; };
static const Panel PANELS[] = {{L"AUS24B0", 38, 370, 100, 1, .98f, .93f}, {L"BNQ7FCB", 40, 350, 100, 1, 1, 1}, {L"SAM7706", 30, 250, 50, 1, 1, 1}};
static const Panel* known(const MonP& m) { for (auto& q : PANELS) if (model(m) == q.model) return &q; return nullptr; }
// Luminancia maxima: la que ponga el usuario, la conocida, la que declare el EDID o 300 (valor tipico)
static void range(const MonP& m, float& lo, float& hi) { const Panel* p = known(m); int u = igeti(L"Panel", model(m), 0); hi = u ? (float)u : p ? p->hi : m->nits ? (float)m->nits : 300; lo = p && !u ? p->lo : hi * .12f; }
static void warmth(int w, float& g, float& b) { float k = (6500 - 35.f * w) / 100; g = std::clamp((99.4708f * logf(k) - 161.1196f) / (99.4708f * logf(65.f) - 161.1196f), 0.f, 1.f); b = std::clamp((138.5177f * logf(k - 10) - 305.0448f) / (138.5177f * logf(55.f) - 305.0448f), 0.f, 1.f); }
static Vals modeValues(int n) {      // lo que cada monitor necesita para llegar a los nits y la calidez del modo
    Vals own = loadValues(modeSec(n)); if (!own.empty()) return own; const ModeCfg& c = MC[n]; Vals before = loadValues(L"Antes"); float g, b; warmth(c.warm, g, b);
    for (auto& m : Mons) { if (m->noddc || m->feats.empty()) continue; auto& v = own[m->id]; const Panel* p = known(m); float lo, hi; range(m, lo, hi); v[0x10] = (int)lroundf(std::clamp((c.nits - lo) / (hi - lo), 0.f, 1.f) * max(1, m->val[0x10].max));
        if (p) { bool bq = model(m) == L"BNQ7FCB", as = model(m) == L"AUS24B0"; v[0x12] = as ? 80 : 50; if (bq || as) v[0x72] = 120; if (bq) { v[0xDC] = 0x00; v[0x7A] = 0; v[0x19] = 0; } if (as) { v[0xDC] = 0x11; v[0xEF] = 0; v[0xF0] = 0; }
            if (n >= 2 && (bq || as)) { v[0x8A] = bq ? 10 : 50; if (bq) v[0x87] = 5; } if (bq && c.warm == 0) { v[0x14] = 0x05; continue; }
            v[0x14] = 0x0B; v[0x16] = (int)lroundf(p->base * p->r); v[0x18] = (int)lroundf(p->base * p->g * g); v[0x1A] = (int)lroundf(p->base * p->b * b); continue; }
        // Monitor sin datos propios: parte del color que tenia antes del modo
        auto was = [&](int k) { auto i = before.find(m->id); if (i != before.end() && i->second.count(k)) return i->second.at(k); return m->val[k].cur; }; auto has = [&](int k) { auto f = feat(m, k); return f && visible(m, *f); };
        const Feat* t = has(0x14) ? feat(m, 0x14) : nullptr; auto offers = [&](int k) { return t && std::any_of(t->vals.begin(), t->vals.end(), [&](auto& q) { return q.first == k; }); }; bool rgb = has(0x16) && has(0x18) && has(0x1A);
        if (c.warm == 0) { if (t) v[0x14] = was(0x14); if (rgb) for (int k : {0x16, 0x18, 0x1A}) v[k] = was(k); }
        else if (rgb && offers(0x0B)) { v[0x14] = 0x0B; v[0x16] = was(0x16); v[0x18] = (int)lroundf(was(0x18) * g); v[0x1A] = (int)lroundf(was(0x1A) * b); }
        else if (t) for (int k : {c.warm >= 60 ? 0x03 : 0x04, 0x04, 0x05}) if (offers(k)) { v[0x14] = k; break; } }
    return own;
}
static void setMode(int n, bool again = false) {      // 0 = volver a como estaba antes del modo
    if (n && modeSnapshot().empty()) { say(TR(L"Espera a que terminen de leerse los monitores."), true); return; }
    if (n) { if (!ModeOn && !again) saveValues(L"Antes", modeSnapshot()); applyValues(modeValues(n), !again); if (!again) say(wstring(English ? L"" : L"Modo ") + TR(MODE_NAME[n]) + TR(L" activo. Púlsalo otra vez para volver a como estaba.")); }
    else { Vals b = loadValues(L"Antes"); if (!b.empty()) applyValues(b, true); say(TR(L"Valores de antes del modo.")); }
    ModeOn = n; ActiveProf = 0; iset(L"App", L"modo", n); redraw();
}
static bool allReady() { if (Mons.empty()) return false; for (auto& m : Mons) if (!m->ready && !m->noddc) return false; return true; }
static void autoNight() {      // sin sondeo: un unico temporizador hasta la proxima hora en punto
    KillTimer(W, TM_NIGHT); if (!AutoNight) return; SYSTEMTIME t; GetLocalTime(&t); SetTimer(W, TM_NIGHT, ((59 - t.wMinute) * 60 + (60 - t.wSecond)) * 1000 + 500, nullptr); if (!allReady()) return;
    int h = t.wHour, in = NightFrom == NightTo ? 0 : NightFrom < NightTo ? h >= NightFrom && h < NightTo : h >= NightFrom || h < NightTo; if (in == NightWas) return; NightWas = in; if (in && ModeOn != 1) setMode(1); else if (!in && ModeOn == 1) setMode(0);
}
static void applyProfile(int id, const wstring& name) { if (applyValues(loadValues(L"Perfil" + std::to_wstring(id)))) { ActiveProf = id; ModeOn = 0; iset(L"App", L"modo", 0); say(TR(L"Perfil aplicado: ") + name); } else say(TR(L"El perfil \"") + name + TR(L"\" es de otros monitores."), true); }

// ---------- atajos: combinacion = mods << 8 | tecla ----------
enum { HK_CROSS, HK_NIGHT, HK_WORK, HK_DAY, HK_UP, HK_DOWN, HK_N }; struct HKey { const wchar_t *name, *key; UINT def, cur; }; static int Cap = -1;
static HKey HKs[HK_N] = {{L"Crosshair en pantalla", L"crosshair", 0x300 | 'X', 0}, {L"Modo Noche", L"noche", 0x300 | 'N', 0}, {L"Modo Trabajo", L"trabajo", 0x300 | 'T', 0}, {L"Modo Día", L"dia", 0x300 | 'D', 0}, {L"Subir brillo de todos", L"subir", 0x300 | VK_PRIOR, 0}, {L"Bajar brillo de todos", L"bajar", 0x300 | VK_NEXT, 0}};
static wstring keyName(UINT vk) { if (vk == VK_PRIOR) return TR(L"Re Pág"); if (vk == VK_NEXT) return TR(L"Av Pág"); UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC); if ((vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT || vk == VK_DELETE) sc |= 0x100; wchar_t b[40] = L""; GetKeyNameTextW((LONG)(sc << 16), b, 40); return b[0] ? b : L"?"; }
static wstring comboText(const HKey& h) { if (!h.cur) return TR(L"Sin atajo"); UINT m = h.cur >> 8; return wstring(m & MOD_CONTROL ? L"Ctrl + " : L"") + (m & MOD_ALT ? L"Alt + " : L"") + (m & MOD_SHIFT ? TR(L"Mayús + ") : L"") + keyName(h.cur & 255); }
static void unhook() { for (int i = 0; i < HK_N; i++) UnregisterHotKey(W, HK_BASE + i); }
static void hook() { unhook(); wstring bad; for (int i = 0; i < HK_N; i++) if (HKs[i].cur && !RegisterHotKey(W, HK_BASE + i, (HKs[i].cur >> 8) | (i >= HK_UP ? 0 : MOD_NOREPEAT), HKs[i].cur & 255)) bad += (bad.empty() ? L"" : L", ") + comboText(HKs[i]); if (!bad.empty()) say(TR(L"Otro programa ya usa ") + bad + TR(L". Cámbialo en Ajustes."), true); }


// ---------- resolucion y frecuencia ----------
struct Scr { int w, h, hz; }; static bool operator<(const Scr& a, const Scr& b) { return std::tie(a.w, a.h, a.hz) < std::tie(b.w, b.h, b.hz); }
static std::vector<Scr> screenModes(const wstring& dev) {
    DEVMODEW c{}, d{}; c.dmSize = d.dmSize = sizeof c; EnumDisplaySettingsExW(dev.c_str(), ENUM_CURRENT_SETTINGS, &c, 0); bool tall = c.dmPelsHeight > c.dmPelsWidth; std::set<Scr> r;
    for (DWORD i = 0; EnumDisplaySettingsExW(dev.c_str(), i, &d, 0); i++) { int w = d.dmPelsWidth, h = d.dmPelsHeight; if (min(w, h) < 600 || d.dmBitsPerPel < 32 || d.dmDisplayFrequency < 24) continue; if (tall != (h > w)) std::swap(w, h); r.insert({w, h, (int)d.dmDisplayFrequency}); }
    return {r.begin(), r.end()};
}
static HRESULT CALLBACK keepProc(HWND h, UINT n, WPARAM w, LPARAM, LONG_PTR) { if (n == TDN_TIMER) { int left = 15 - (int)(w / 1000); if (left <= 0) SendMessageW(h, TDM_CLICK_BUTTON, 101, 0); else SendMessageW(h, TDM_UPDATE_ELEMENT_TEXT, TDE_CONTENT, (LPARAM)(TR(L"Si no respondes, vuelve a la anterior en ") + std::to_wstring(left) + L" s.").c_str()); } return S_OK; }
static void setScreen(wstring dev, wstring name, Scr m) {
    DEVMODEW old{}; old.dmSize = sizeof old; if (!EnumDisplaySettingsExW(dev.c_str(), ENUM_CURRENT_SETTINGS, &old, 0)) return; DEVMODEW n = old; n.dmPelsWidth = m.w; n.dmPelsHeight = m.h; n.dmDisplayFrequency = m.hz; n.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
    wstring what = std::to_wstring(m.w) + L" × " + std::to_wstring(m.h) + L" a " + std::to_wstring(m.hz) + L" Hz";
    if (ChangeDisplaySettingsExW(dev.c_str(), &n, nullptr, CDS_TEST, nullptr) != DISP_CHANGE_SUCCESSFUL || ChangeDisplaySettingsExW(dev.c_str(), &n, nullptr, 0, nullptr) != DISP_CHANGE_SUCCESSFUL) { say(name + TR(L" no admite ") + what + L".", true); return; }
    TASKDIALOG_BUTTON b[] = {{100, TR(L"Conservar")}, {101, TR(L"Volver a la anterior")}}; wstring t = TR(L"¿Conservar ") + what + TR(L" en ") + name + L"?"; TASKDIALOGCONFIG c{}; c.cbSize = sizeof c; c.hwndParent = W; c.dwFlags = TDF_CALLBACK_TIMER | TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW; c.pszWindowTitle = APP; c.pszMainInstruction = t.c_str(); c.pszContent = TR(L"Si no respondes, vuelve a la anterior en 15 s."); c.cButtons = 2; c.pButtons = b; c.nDefaultButton = 101; c.pfCallback = keepProc;
    int k = 0; HRESULT hr = TaskDialogIndirect(&c, &k, nullptr, nullptr);
    if (SUCCEEDED(hr) && k == 100) { ChangeDisplaySettingsExW(dev.c_str(), &n, nullptr, CDS_UPDATEREGISTRY, nullptr); say(name + L": " + what + L"."); }
    else { old.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY | DM_POSITION | DM_DISPLAYORIENTATION; ChangeDisplaySettingsExW(dev.c_str(), &old, nullptr, 0, nullptr); say(name + TR(L": se mantiene la configuración anterior.")); }
}
// ---------- campo de texto (valores y nombres) ----------
static std::function<void(const wstring&)> EditDone; static HBRUSH EditBr; static HFONT EditF;
static bool Editing = false;
static void endEdit(bool ok) { if (!Editing) return; Editing = false; static wchar_t b[8192]; GetWindowTextW(Edit, b, 8192); auto f = EditDone; EditDone = nullptr; ShowWindow(Edit, SW_HIDE); if (ok && f) { wstring s = b; size_t a = s.find_first_not_of(L" \t"), z = s.find_last_not_of(L" \t"); if (a != wstring::npos) { s = s.substr(a, z - a + 1); f(s); } } redraw(); }
static LRESULT CALLBACK editProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (m == WM_KEYDOWN && w == VK_RETURN) { endEdit(true); SetFocus(W); return 0; } if (m == WM_KEYDOWN && w == VK_ESCAPE) { endEdit(false); SetFocus(W); return 0; }
    if (m == WM_CHAR && (w == 13 || w == 27)) return 0; if (m == WM_KILLFOCUS) endEdit(true);
    return DefSubclassProc(h, m, w, l);
}
static void ask(RECT r, const wstring& init, std::function<void(const wstring&)> done) {
    endEdit(true); if (EditF) DeleteObject(EditF); EditF = CreateFontW(-S(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"MoniLight");
    POINT p{r.left, r.top}; ClientToScreen(W, &p); int h = S(14) + S(12); p.y += ((r.bottom - r.top) - h) / 2; SetWindowPos(Edit, HWND_TOP, p.x, p.y, max((int)(r.right - r.left), S(56)), h, SWP_SHOWWINDOW);
    SendMessageW(Edit, WM_SETFONT, (WPARAM)EditF, TRUE); SetWindowTextW(Edit, init.c_str()); EditDone = std::move(done); Editing = true; SetFocus(Edit); SendMessageW(Edit, EM_SETSEL, 0, -1);
}
static int menu(const std::vector<std::pair<int, wstring>>& items, int checked, POINT pt) {       // id < 0: separador
    HMENU h = CreatePopupMenu(); for (auto& [id, s] : items) if (id < 0) AppendMenuW(h, MF_SEPARATOR, 0, nullptr); else AppendMenuW(h, MF_STRING | (id == checked ? MF_CHECKED : 0), id + 1, s.c_str());
    int r = TrackPopupMenu(h, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, pt.x, pt.y, 0, W, nullptr); DestroyMenu(h); return r - 1;
}
static bool pickColor(DWORD& rgb) { static COLORREF cust[16]; CHOOSECOLORW c{}; c.lStructSize = sizeof c; c.hwndOwner = W; c.rgbResult = RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); c.lpCustColors = cust; c.Flags = CC_FULLOPEN | CC_RGBINIT; if (!ChooseColorW(&c)) return false; rgb = ((DWORD)GetRValue(c.rgbResult) << 16) | ((DWORD)GetGValue(c.rgbResult) << 8) | GetBValue(c.rgbResult); return true; }

static bool autostart() { HKEY k; bool r = false; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &k)) { r = !RegQueryValueExW(k, L"MoniQuick", nullptr, nullptr, nullptr, nullptr); RegCloseKey(k); } return r; }
static void setAuto(bool on) { HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &k)) return; if (on) { wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); wstring c = L"\"" + wstring(p) + L"\" --tray"; RegSetValueExW(k, L"MoniQuick", 0, REG_SZ, (BYTE*)c.c_str(), (DWORD)(c.size() + 1) * 2); } else RegDeleteValueW(k, L"MoniQuick"); RegCloseKey(k); }
static void copyMira(const Mira&); static void pasteMira(RECT); static void goCross(int);
// ---------- interfaz en modo inmediato: cada pintado crea la lista de zonas con las que se interactua ----------
struct Item { wstring key; RECT r{}; bool slider = false; RECT track{}; float lo = 0, hi = 100, v = 0; std::function<void(float)> set; std::function<void()> click, right; bool scrolls = true; RECT num{}; bool vert = false; std::function<void(POINT, int)> ptr; std::function<void(int)> wheel; std::function<bool(WPARAM)> keyf; };      // ptr: 0 pulsar, 1 mover, 2 soltar
static std::vector<Item> Items; static wstring Hot, Drag, Focus; static int DragY = 0; static float DragV = 0; static bool ShowFocus = false, NoDraw = false, Moving = false; static float Dt = 0;
static gp::Graphics* G; static Canvas CV; static FontFace FLight, FReg, FMed, FBlack; static RECT Clip;
static wstring I2(int v) { return std::to_wstring(v); }
// Animaciones: solo hay temporizador mientras algo se mueve; en reposo no se ejecuta nada
static std::unordered_map<wstring, float> An;
static float anim(const wstring& k, float to, float rate = 28) {
    auto it = An.find(k); if (it == An.end()) { An[k] = to; return to; } if (!T.anim) return it->second = to; if (NoDraw) return it->second;
    if (rate > 500) return it->second = to; float d = to - it->second; if (fabsf(d) < 0.003f) return it->second = to; it->second += d * (1 - expf(-rate * Dt)); Moving = true; return it->second;
}
// Como anim, pero con rebote: se pasa un poco y vuelve
static float spring(const wstring& k, float to, float eps = .003f) {
    static std::unordered_map<wstring, float> V; auto it = An.find(k); if (it == An.end()) { An[k] = to; V[k] = 0; return to; } float& v = V[k]; if (!T.anim) { v = 0; return it->second = to; } if (NoDraw) return it->second;
    if (fabsf(to - it->second) < eps && fabsf(v) < eps * 20) { v = 0; return it->second = to; } for (int i = 0; i < 6; i++) { float d = Dt / 6; v += (300 * (to - it->second) - 24 * v) * d; it->second += v * d; } Moving = true; return it->second;
}
static float dip(float p) { return sinf(std::clamp(p, 0.f, 1.f) * 3.1416f); }      // pulsacion: baja y vuelve
static void flash(const wstring& k) { if (T.anim) An[k + L"!"] = 1; }
static bool hot(const wstring& k) { return Hot == k && Drag.empty(); }
static float hov(const wstring& k) { return anim(k + L"~", hot(k) || Drag == k ? 1.f : 0.f, 18); }
static Col fade(Col a, Col b, float t) { auto f = [&](int x, int y) { return (BYTE)lroundf(x + (y - x) * t); }; return Col(f(a.GetA(), b.GetA()), f(a.GetR(), b.GetR()), f(a.GetG(), b.GetG()), f(a.GetB(), b.GetB())); }
static bool GpUsed = false;      // solo hay que esperar a GDI+ si dibujo algo antes
static bool away(float y, float h) { return NoDraw || y >= CV.cb || y + h <= CV.ct; }      // fuera de la vista: no se dibuja
static gp::Graphics* gdi() { GpUsed = true; return G; }
static void sync() { if (GpUsed) { G->Flush(gp::FlushIntentionSync); GpUsed = false; } }
static void rrectf(float x, float y, float w, float h, float rad, const Col* fill, const Col* line = nullptr, float lw = 1) {
    if (away(y, h) || w <= 0 || h <= 0) return; sync(); if (fill) rasterRR(CV, x, y, w, h, rad, fill->GetValue(), 0, 0, 0); if (line) rasterRR(CV, x, y, w, h, rad, line->GetValue(), 0, 0, lw);
}
static void rrect(RECT r, float rad, const Col* fill, const Col* line = nullptr) { rrectf((float)r.left, (float)r.top, (float)(r.right - r.left), (float)(r.bottom - r.top), rad, fill, line); }
static FontFace& face(int b) { return b > 1 ? FBlack : b ? FMed : T.weight ? FReg : FLight; }
static int width(const wstring& s, float px, int bold = 0) { return (int)ceilf(face(bold).width(s, px * K)); }
static void text(const wstring& s0, RECT r, float px, Col c, int bold = 0, int al = 0, const RECT* only = nullptr) {      // al: 0 izquierda, 1 centro, 2 derecha
    if (s0.empty() || away((float)r.top, (float)(r.bottom - r.top))) return; FontFace& f = face(bold); float p = px * K, w = f.width(s0, p), room = (float)(r.right - r.left); wstring s = s0;
    if (w > room + 1) { while (s.size() > 1 && f.width(s + L"…", p) > room) s.pop_back(); s += L"…"; w = f.width(s, p); }
    sync(); Canvas c2 = CV; if (only) { c2.cl = max(c2.cl, (int)only->left); c2.cr = min(c2.cr, (int)only->right); }
    float lum = (0.299f * c.GetR() + 0.587f * c.GetG() + 0.114f * c.GetB()) / 255;
    drawText(c2, f, s, r.left + (al == 0 ? 0 : al == 1 ? (room - w) / 2 : room - w), (r.top + r.bottom) / 2.f + 0.35f * p, p, c.GetValue(), lum > .5f ? .70f : .95f);
}
static RECT R(int x, int y, int w, int h) { return {x, y, x + w, y + h}; }
static void ring(const wstring& k, RECT r, float rad) { if (ShowFocus && Focus == k) { InflateRect(&r, S(3), S(3)); rrectf((float)r.left, (float)r.top, (float)(r.right - r.left), (float)(r.bottom - r.top), rad + S(3), nullptr, &T.text, 1.5f * K); } }
static void dot(float cx, float cy, float r, Col c) { rrectf(cx - r, cy - r, 2 * r, 2 * r, r, &c); }
static void circle(float cx, float cy, float r, Col c, float w) { rrectf(cx - r - w / 2, cy - r - w / 2, 2 * r + w, 2 * r + w, r + w / 2, nullptr, &c, w); }
static void line(float x1, float y1, float x2, float y2, Col c, float w) { if (away(min(y1, y2) - w, fabsf(y2 - y1) + 2 * w)) return; sync(); rasterLine(CV, x1, y1, x2, y2, c.GetValue(), w); }
enum Icon { I_NONE, I_SUN, I_CONTRAST, I_MOON, I_CASE, I_PLUS, I_UNDO, I_CROSS, I_GEAR, I_SCREEN, I_CLOCK, I_DAY, I_DOTS, I_PIC, I_EYE, I_UP, I_DOWN, I_COPY, I_X, I_REDO, I_PEN, I_CORNER, I_RING, I_DOT, I_LINES, I_INFO, I_KEYS };
static void icon(int ic, float cx, float cy, float r, Col c, float t = 1) {      // t: valor 0..1, mueve el dibujo
    if (ic == I_NONE || away(cy - r, 2 * r)) return; float w = 1.6f * K;
    if (ic == I_DAY) { ic = I_SUN; t = .75f; }
    if (ic == I_PIC) { rrectf(cx - r * .85f, cy - r * .7f, r * 1.7f, r * 1.4f, r * .2f, nullptr, &c, w); dot(cx - r * .35f, cy - r * .25f, r * .17f, c); line(cx - r * .55f, cy + r * .4f, cx - r * .1f, cy, c, w); line(cx - r * .1f, cy, cx + r * .12f, cy + r * .2f, c, w); line(cx + r * .12f, cy + r * .2f, cx + r * .35f, cy - r * .1f, c, w); line(cx + r * .35f, cy - r * .1f, cx + r * .6f, cy + r * .2f, c, w); return; }
    if (ic == I_EYE) { float a = .35f + .65f * t; if (t > .5f) dot(cx, cy, r * .3f, c); gp::Pen p(c, w); p.SetStartCap(gp::LineCapRound); p.SetEndCap(gp::LineCapRound); gp::PointF q[] = {{cx - r, cy}, {cx - r * .5f, cy - r * .75f * a}, {cx + r * .5f, cy - r * .75f * a}, {cx + r, cy}}, z[] = {{cx - r, cy}, {cx - r * .5f, cy + r * .75f}, {cx + r * .5f, cy + r * .75f}, {cx + r, cy}}; if (t > .5f) gdi()->DrawBeziers(&p, q, 4); gdi()->DrawBeziers(&p, z, 4); return; }
    if (ic == I_UP || ic == I_DOWN) { float q = ic == I_UP ? -r * .3f : r * .3f; line(cx - r * .5f, cy - q, cx, cy + q, c, w); line(cx, cy + q, cx + r * .5f, cy - q, c, w); return; }
    if (ic == I_COPY) { rrectf(cx - r * .7f, cy - r * .7f, r, r, r * .15f, nullptr, &c, w); rrectf(cx - r * .3f, cy - r * .3f, r, r, r * .15f, &c); return; }
    if (ic == I_X) { float q = r * .45f; line(cx - q, cy - q, cx + q, cy + q, c, w); line(cx - q, cy + q, cx + q, cy - q, c, w); return; }
    if (ic == I_REDO) { gp::Pen p(c, w); p.SetStartCap(gp::LineCapRound); p.SetEndCap(gp::LineCapRound); float q = r * .58f; gdi()->DrawArc(&p, cx - q, cy - q, 2 * q, 2 * q, -30.f, -270.f); float ax = cx - cosf(-2.618f) * q, ay = cy + sinf(-2.618f) * q; line(ax, ay, ax + r * .05f, ay - r * .46f, c, w); line(ax, ay, ax - r * .46f, ay - r * .02f, c, w); return; }
    if (ic == I_PEN) { line(cx - r * .55f, cy + r * .55f, cx + r * .45f, cy - r * .45f, c, 2.2f * w); dot(cx - r * .65f, cy + r * .65f, .5f * w, c); return; }
    if (ic == I_CORNER) { float q = r * .7f, l = r * .45f; for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f; line(cx + sx * q, cy + sy * q, cx + sx * (q - l), cy + sy * q, c, w); line(cx + sx * q, cy + sy * q, cx + sx * q, cy + sy * (q - l), c, w); } return; }
    if (ic == I_RING) { circle(cx, cy, r * .65f, c, w); return; } if (ic == I_DOT) { dot(cx, cy, r * .35f, c); return; }
    if (ic == I_INFO) { float q = r * .8f; circle(cx, cy, q, c, w); dot(cx, cy - q * .42f, w * .62f, c); line(cx, cy - q * .02f, cx, cy + q * .45f, c, w); return; }
    if (ic == I_KEYS) { rrectf(cx - r * .95f, cy - r * .6f, r * 1.9f, r * 1.2f, r * .28f, nullptr, &c, w); for (int i = -1; i < 2; i++) dot(cx + i * r * .45f, cy - r * .18f, w * .55f, c); line(cx - r * .35f, cy + r * .24f, cx + r * .35f, cy + r * .24f, c, w); return; }
    if (ic == I_LINES) { for (int i = 0; i < 4; i++) { float a = i * 1.5708f; line(cx + cosf(a) * r * .32f, cy + sinf(a) * r * .32f, cx + cosf(a) * r * .85f, cy + sinf(a) * r * .85f, c, w); } return; }
    if (ic == I_DOTS) { Col q[] = {C(0xFFFF6B5E), C(0xFF55D98A), C(0xFF6E9BFF)}; for (int i = 0; i < 3; i++) dot(cx + (i == 0 ? 0 : i == 1 ? -r * .5f : r * .5f), cy + (i == 0 ? -r * .45f : r * .4f), r * .42f, q[i]); return; }
    if (ic == I_SUN) { dot(cx, cy, r * (.34f + .12f * t), c); float a0 = t * .9f; for (int i = 0; i < 8; i++) { float a = a0 + i * .7854f, r1 = r * .66f, r2 = r * (.72f + .30f * t); line(cx + cosf(a) * r1, cy + sinf(a) * r1, cx + cosf(a) * r2, cy + sinf(a) * r2, c, w); } }
    else if (ic == I_CONTRAST) { float q = r * .78f; circle(cx, cy, q, c, w); gp::SolidBrush b(c); gdi()->FillPie(&b, cx - q, cy - q, 2 * q, 2 * q, -90 + 180 * t, 180.f); }
    else if (ic == I_MOON) { gp::PointF p[34]; float q = r * .82f, ox = q * .48f, oy = -q * .36f; float d = sqrtf(ox * ox + oy * oy), q2 = q * .82f, base = atan2f(oy, ox); float a = acosf(std::clamp((q * q + d * d - q2 * q2) / (2 * q * d), -1.f, 1.f)), b = acosf(std::clamp((q2 * q2 + d * d - q * q) / (2 * q2 * d), -1.f, 1.f)); for (int i = 0; i < 17; i++) { float s = base + a + (6.2832f - 2 * a) * i / 16; p[i] = {cx + cosf(s) * q, cy + sinf(s) * q}; } for (int i = 0; i < 17; i++) { float s = base + 3.1416f + b - 2 * b * i / 16; s = base - 3.1416f + b - 2 * b * i / 16; p[17 + i] = {cx + ox + cosf(s) * q2, cy + oy + sinf(s) * q2}; } gp::SolidBrush br(c); gdi()->FillPolygon(&br, p, 34); }
    else if (ic == I_CASE) { rrectf(cx - r * .95f, cy - r * .48f, r * 1.9f, r * 1.4f, r * .3f, &c); rrectf(cx - r * .42f, cy - r * .9f, r * .84f, r * .8f, r * .25f, nullptr, &c, w); }
    else if (ic == I_PLUS) { line(cx - r * .55f, cy, cx + r * .55f, cy, c, w); line(cx, cy - r * .55f, cx, cy + r * .55f, c, w); }
    else if (ic == I_UNDO) { gp::Pen p(c, w); p.SetStartCap(gp::LineCapRound); p.SetEndCap(gp::LineCapRound); float q = r * .58f; gdi()->DrawArc(&p, cx - q, cy - q, 2 * q, 2 * q, -150.f, 270.f); float ax = cx + cosf(-2.618f) * q, ay = cy + sinf(-2.618f) * q; line(ax, ay, ax - r * .05f, ay - r * .46f, c, w); line(ax, ay, ax + r * .46f, ay - r * .02f, c, w); }
    else if (ic == I_CROSS) { float q = r * .5f; circle(cx, cy, q, c, w); for (int i = 0; i < 4; i++) { float a = i * 1.5708f; line(cx + cosf(a) * r * .34f, cy + sinf(a) * r * .34f, cx + cosf(a) * r * .85f, cy + sinf(a) * r * .85f, c, w); } }
    else if (ic == I_GEAR) { for (int i = -1; i < 2; i++) { float y = cy + i * r * .5f, k = i == 0 ? -.3f : .3f; line(cx - r * .7f, y, cx + r * .7f, y, c, w); dot(cx + r * k, y, r * .2f, c); } }
    else if (ic == I_CLOCK) { float q = r * .8f; circle(cx, cy, q, c, w); line(cx, cy, cx, cy - q * .55f, c, w); line(cx, cy, cx + q * .42f, cy + q * .2f, c, w); }
    else if (ic == I_SCREEN) { rrectf(cx - r * .8f, cy - r * .66f, r * 1.6f, r * 1.05f, r * .18f, nullptr, &c, w); line(cx - r * .35f, cy + r * .7f, cx + r * .35f, cy + r * .7f, c, w); }
}
// Sol, maleta y luna de los modos, del color de la letra. on 0..1: apagado o encendido (se mueven al cambiar); hv: con el mouse encima
static void modeArt(int n, float cx, float cy, float r, float on, float hv, Col c) {
    if (NoDraw) return; float live = max(on, .5f * hv), mid = sinf(on * 3.1416f);
    if (n == 3) { dot(cx, cy, r * (.44f + .06f * on + .08f * mid), c); for (int i = 0; i < 8; i++) { float a = i * .7854f + on * 1.5708f + hv * .3927f, r1 = r * (.72f + .06f * mid), r2 = r * (.88f + .14f * live + .14f * mid); line(cx + cosf(a) * r1, cy + sinf(a) * r1, cx + cosf(a) * r2, cy + sinf(a) * r2, c, r * .17f); } }
    else if (n == 2) { float w = r * 1.9f, x = cx - w / 2, y = cy - r * .42f, up = r * (.05f * hv + .32f * mid); rrectf(cx - r * .4f, y - r * .4f - up, r * .8f, r * .62f, r * .2f, nullptr, &c, r * .17f); rrectf(x, y - up, w, r * .56f, r * .16f, &c); rrectf(x, y + r * .7f, w, r * .62f, r * .16f, &c); rrectf(cx - r * .15f, y + r * .5f - up, r * .3f, r * .32f, r * .07f, &c); }
    else { if (!away(cy - 1.2f * r, 2.4f * r)) { sync(); float a = -.6f + .9f * mid; rasterMoon(CV, cx - r * .1f, cy, r * .86f, cx - r * .1f + cosf(a) * r * .47f, cy + sinf(a) * r * .47f, r * .72f, c.GetValue()); } auto star = [&](float x, float y, float q) { line(x - q, y, x + q, y, c, r * .11f); line(x, y - q, x, y + q, c, r * .11f); }; star(cx + r * .52f, cy - r * .38f, r * (.2f + .06f * live + .16f * mid)); star(cx + r * .86f, cy + r * .2f, r * (.11f + .05f * live + .14f * mid)); }
}
// Barra como la del reproductor de Android: la parte llena es una onda que corre mientras el valor cambia y se calma sola. z..px: tramo lleno
static std::unordered_map<wstring, std::pair<float, float>> Wave;      // ultimo valor y fase
static float flow01(const wstring& k, float target) { if (NoDraw) return 0; auto it = Wave.find(k); bool nw = it == Wave.end(), ht = hot(k); if (nw) it = Wave.insert({k, {target, 0.f}}).first; bool ch = fabsf(it->second.first - target) > .0005f; it->second.first = target; wstring e = k + L"w"; float& was = An[k + L"h"]; if (T.anim && (ch || nw || Drag == k)) An[e] = 1; else if (T.anim && ht && was < .5f) An[e] = max(An[e], .7f); else if (An.find(e) == An.end()) An[e] = 0; An[k + L"h"] = ht ? 1.f : 0.f; float v = anim(e, Drag == k && T.anim ? 1.f : 0.f, 2.4f); if (Drag == k && T.anim) Moving = true; it->second.second = fmodf(it->second.second + Dt * 9 * v, 6.2831853f); return v; }
static void wave(const wstring& k, float x, float w, float cy, float z, float px, float th, float grow, Col fill, Col rest, Col thumb, float fl) {
    float h2 = th / 2, gap = th / 2 + 4 * K, tw = 4 * K; px = std::clamp(px, x + tw / 2, x + w - tw / 2); float a = min(z, px), b = max(px, z); auto it = Wave.find(k); float ph = it == Wave.end() ? 0 : it->second.second;
    if (z > x + 1) { if (a - gap > x) rrectf(x, cy - h2, a - x - (px <= z ? gap : 0), th, h2, &rest); if (x + w > b + gap) rrectf(b + (px >= z ? gap : 0), cy - h2, x + w - b - (px >= z ? gap : 0), th, h2, &rest); }
    else if (x + w - px - gap > th) rrectf(px + gap, cy - h2, x + w - px - gap, th, h2, &rest);
    float f1 = a + (px <= z ? gap : h2), f2 = b - (px >= z ? gap : h2); if (f2 > f1 && !away(cy - 12 * K, 24 * K)) { sync(); rasterWave(CV, f1, f2, cy, (th * .62f + .5f * K) * (.8f + .5f * fl), th * 3 + 11 * K, ph, th, fill.GetValue()); }
    float hh = th * 2 + (6 + 5 * grow) * K; rrectf(px - tw / 2, cy - hh / 2, tw, hh, tw / 2, &thumb);
}
// Diseño "Luz": casi todo es texto y lo activo esta encendido. Sin cajas, bordes ni degradados
static float BtnPx = 13.5f;
static int bw(const wstring& s, bool ic = false, bool = true) { return width(s, BtnPx, BtnPx > 20 ? 2 : 1) + S(18) + (ic ? S(BtnPx > 20 ? BtnPx * 1.4f : 24) : 0); }
// estilos: 0 opcion apagada, 1 accion principal, 2 opcion encendida, 3 discreto, 4 pestaña activa, 5 accion
static void button(const wstring& k, RECT r, const wstring& s, std::function<void()> f, int style = 0, std::function<void()> right = nullptr, bool scrolls = true, int ic = I_NONE) {
    Item i; i.key = k; i.r = r; i.click = std::move(f); i.right = std::move(right); i.scrolls = scrolls; Items.push_back(i); if (NoDraw) return;
    float h = hov(k), p = anim(k + L"!", 0, 8), on = anim(k + L"=", style == 2 || style == 4 ? 1.f : 0.f, 12), px = BtnPx * (1 - .09f * dip(p)); int W0 = r.right - r.left, al = s.size() == 1 || style == 1 ? 1 : k.rfind(L"hk", 0) == 0 || k.rfind(L"ma", 0) == 0 ? 2 : 0; ring(k, r, 3 * K);
    if (style == 1) {      // accion principal: palabra encendida y una flecha que se adelanta
        int tw = width(s, px + 2.5f, 2); text(s, r, px + 2.5f, fade(T.text, T.acc, p), 2); float cx = r.left + tw + (12 + 5 * h - 5 * dip(p)) * K, cy = (r.top + r.bottom) / 2.f + K, a = 4.6f * K, uy = cy + 14 * K; line(cx - a / 2, cy - a, cx + a / 2, cy, T.acc, 2.4f * K); line(cx + a / 2, cy, cx - a / 2, cy + a, T.acc, 2.4f * K); rrectf((float)r.left, uy, min((float)tw, 20 * K) + (tw - min((float)tw, 20 * K)) * h, 3 * K, 1.5f * K, &T.acc); return; }
    Col tc = style == 5 ? T.text : style == 3 ? fade(T.muted, T.text, h) : fade(fade(T.faint, T.text, .75f * h), T.text, on); if (p > .02f) tc = fade(tc, T.acc, p);
    if (s.empty()) { if (ic) icon(ic, (r.left + r.right) / 2.f, (r.top + r.bottom) / 2.f, 9 * K, tc, 1); else if (h > .02f) { Col c = fade(alpha(T.hover, 0), T.hover, h); rrect(r, 3 * K, &c); } return; }
    if (ic) { float q = BtnPx > 20 ? BtnPx * .52f : 8, cx = r.left + q * K, cy = (r.top + r.bottom) / 2.f; if (BtnPx > 20) modeArt(ic == I_DAY ? 3 : ic == I_CASE ? 2 : 1, cx, cy + K, q * K, anim(k + L"a", style == 2 ? 1.f : 0.f, 6), h, tc); else icon(ic, cx, cy, q * K, fade(tc, T.acc, max(on, h * .6f)), .5f + .3f * h); r.left += S(BtnPx > 20 ? BtnPx * 1.4f : 24); }
    int bold = BtnPx > 20 ? 2 : style == 3 ? 0 : 1, tw = width(s, BtnPx, bold); text(s, r, px, tc, bold, al); float x = al == 0 ? (float)r.left : al == 2 ? (float)(r.right - tw) : r.left + (W0 - tw) / 2.f, uy = (r.top + r.bottom) / 2.f + (BtnPx * .62f + 3) * K;
    // La raya de lo elegido viaja de una opcion a otra dentro del mismo grupo
    static std::unordered_map<wstring, wstring> Sel; wstring gr = iswxdigit(k.back()) ? k.substr(0, k.size() - 1) : k; bool sel = style == 2 || style == 4; float lw = min((float)tw, 20 * K);
    if (sel) { wstring& o = Sel[gr]; if (o != k) { if (!o.empty() && An[o + L"="] < .05f) An.erase(gr + L"@"); o = k; } float rel = spring(gr + L"@", x, .3f), st = min(1.f, fabsf(rel - x) / (60 * K)); rrectf(rel - 5 * K * st, uy, lw * on + 10 * K * st, 3 * K, 1.5f * K, &T.acc); }
    else if (style == 5) { if (s.size() > 1) { rrectf(x, uy, (float)tw, 1.5f * K, 0, &T.off); if (h > .02f) rrectf(x, uy, tw * h, 1.5f * K, 0, &T.acc); } }
    else if (on > .02f && Sel[gr] == k) rrectf(x, uy, lw * on, 3 * K, 1.5f * K, &T.acc); else if (h > .02f && s.size() > 1) rrectf(x, uy, lw * h, 3 * K, 1.5f * K, &T.off);
}
// Fila con valor: nombre a la izquierda, numero a la derecha y debajo la linea que se arrastra. big: brillo y contraste
static void enter(const wstring& k, float from = 0) { if (T.anim && An.find(k + L"v") == An.end()) An[k + L"v"] = from; }      // la primera vez las barras se llenan desde cero
static void line2(const wstring& k, int x, int y, int w, int h, const wstring& name, float lo, float hi, float v, const wstring& val, Col fill, bool big, std::function<void(float)> set, std::function<void()> right, int ic = 0) {
    Item i; i.key = k; i.r = R(x, y, w, h); i.slider = true; i.track = R(x, y, w, h); i.lo = lo; i.hi = hi; i.v = v; i.set = std::move(set); i.right = std::move(right); int nw = max(S(40), width(val, big ? 24.f : 14.f, 2) + S(8)), th = h - S(16); i.num = R(x + w - nw, y, nw, th); Items.push_back(i); if (NoDraw) return;
    float to = std::clamp((v - lo) / (hi - lo), 0.f, 1.f), hv = hov(k), dg = anim(k + L"d", Drag == k ? 1.f : 0.f, 18), t = (enter(k, lo < 0 ? -lo / (hi - lo) : 0), anim(k + L"v", to, Drag.empty() ? 9.f : Drag == k ? 90.f : 1000.f)), fl = flow01(k, to), ly = y + h - 9 * K, z = x + (lo < 0 ? -lo / (hi - lo) : 0) * w;
    int io = ic ? S(26) : 0; if (ic) icon(ic, x + S(9.f), y + th / 2.f + K, (9 + 1.5f * fl) * K, T.text, t); text(name, R(x + io, y, w - nw - io, th), big ? 15.f : 13.5f, fade(T.muted, T.text, hv)); text(val == I2((int)lroundf(v)) ? I2((int)lroundf(lo + t * (hi - lo))) : val, i.num, big ? 24.f + 3 * dg : 14.f, T.text, big ? 2 : 1, 2);
    wave(k, (float)x, (float)w, ly, z, x + t * w, (big ? 4 : 3) * K, max(hv, dg), fill, T.off, T.text, fl); ring(k, i.r, 3 * K);
}
static void bar(const wstring& k, int x, int y, int w, const wstring& name, int ic, float lo, float hi, float v, const wstring& val, bool, std::function<void(float)> set, std::function<void()> right = nullptr) { line2(k, x, y, w, S(50), name, lo, hi, v, val, T.text, true, std::move(set), std::move(right), ic); }
static const int ROW = 38;
static void slider(const wstring& k, int x, int y, int w, const wstring& name, float lo, float hi, float v, const wstring& val, Col fill, std::function<void(float)> set, std::function<void()> right = nullptr, int = 0) { line2(k, x, y, w, S(ROW), name, lo, hi, v, val, fill.GetValue() == T.acc.GetValue() ? T.text : fill, false, std::move(set), std::move(right)); }
static void combo(const wstring& k, int x, int y, int w, const wstring& name, const wstring& cur, std::function<void(RECT)> open, std::function<void()> right = nullptr, int labelW = 118) {
    int h = S(ROW), lw = S((float)labelW); RECT b = R(x + lw, y + S(2), w - lw, h - S(4)); Item i; i.key = k; i.r = b; i.click = [=] { open(b); }; i.right = std::move(right); Items.push_back(i); if (NoDraw) return;
    float hv = hov(k); (void)anim(k + L"!", 0, 9); text(name, R(x, y, w / 2, h), 13.5f, fade(T.muted, T.text, hv)); int tw = min(width(cur, 13.5f, 1), (int)(b.right - b.left) - S(16)), tx = b.right - S(14) - tw; text(cur, R(tx, y, tw + S(2), h), 13.5f, T.text, 1);
    if (hv > .02f) rrectf((float)tx, y + h - 6 * K, tw * hv, 2 * K, 0, &T.acc); float cx = b.right - 5 * K + (3 * hv - 4 * dip(An[k + L"!"])) * K, cy = y + h / 2.f + K, a = 3.6f * K; line(cx - a / 2, cy - a, cx + a / 2, cy, T.acc, 1.9f * K); line(cx + a / 2, cy, cx - a / 2, cy + a, T.acc, 1.9f * K); ring(k, b, 3 * K);
}
static void toggle(const wstring& k, int x, int y, int w, const wstring& name, bool on, std::function<void()> f, const wstring& sub = L"") {
    int h = S(sub.empty() ? ROW : 48); Item i; i.key = k; i.r = R(x, y, w, h); i.click = std::move(f); Items.push_back(i); if (NoDraw) return; float hv = hov(k), t = anim(k + L"t", on ? 1.f : 0.f, 8);
    if (sub.empty()) text(name, R(x, y, w - S(54), h), 13.5f, fade(T.muted, T.text, hv)); else { text(name, R(x, y + S(4), w - S(54), S(22)), 14, T.text); text(sub, R(x, y + S(24), w - S(54), S(20)), 12, T.faint); }
    float bwf = 34 * K, bh = 20 * K, bx = x + w - bwf, by = y + (h - bh) / 2, q = 1.6f * K * dip(t); Col fr = fade(fade(T.faint, T.muted, hv), T.text, t); rrectf(bx - q, by - q, bwf + 2 * q, bh + 2 * q, 3 * K, nullptr, &fr, 2 * K);      // una pantallita: la luz sale del centro, primero a lo ancho y luego a lo alto
    if (t > .01f) { float a = min(1.f, t * 2), b = max(0.f, t * 2 - 1), iw = (bwf - 2 * K) * (1 - (1 - a) * (1 - a)), ih = 2.5f * K + (bh - 4.5f * K) * b * b * (3 - 2 * b); rrectf(bx + (bwf - iw) / 2, by + (bh - ih) / 2, iw, ih, 2 * K, &T.text); } ring(k, {(LONG)bx, (LONG)by, (LONG)(bx + bwf), (LONG)(by + bh)}, 3 * K);      // una pantallita: apagada o encendida
}
// Tarjeta que se mide sola: primero sin dibujar, despues con su altura
static int box(int x, int y, int w, const std::function<int(int, int, int)>& f, int force = 0) {
    int p = 0; bool nd = NoDraw; NoDraw = true; size_t n = Items.size(); int h = max(force, f(x + p, y + S(14), w - 2 * p) + S(14) - y); Items.resize(n); NoDraw = nd; f(x + p, y + S(14), w - 2 * p); return h;
}
// Parrafo con salto de linea; devuelve donde termina
static int para(const wstring& s, int x, int y, int w, float px, Col c, bool bold = false, float lh = 1.5f) {
    int h = S(px * lh); FontFace& f = face(bold); wstring ln; size_t i = 0; while (i < s.size()) { size_t e = s.find(L' ', i); if (e == wstring::npos) e = s.size(); wstring wd = s.substr(i, e - i), t = ln.empty() ? wd : ln + L" " + wd; if (!ln.empty() && f.width(t, px * K) > w) { text(ln, R(x, y, w + S(8), h), px, c, bold); y += h; ln = wd; } else ln = t; i = e + 1; }
    if (!ln.empty()) { text(ln, R(x, y, w + S(8), h), px, c, bold); y += h; } return y;
}
static int title(int x, int y, int w, const wstring& s, const wstring& sub = L"") { text(s, R(x, y, w, S(32)), 24, T.text, 2); if (!sub.empty()) { text(sub, R(x, y + S(32), w, S(20)), 12.5f, T.muted); return y + S(62); } return y + S(44); }
static POINT below(RECT b) { POINT p{b.left, b.bottom + S(3)}; ClientToScreen(W, &p); return p; }
static POINT cursor() { POINT p; GetCursorPos(&p); return p; }
static void flow(int& x, int& y, int x0, int xmax, int w, int h = 40) { if (x + w > xmax && x > x0) { x = x0; y += S((float)h); } }

static void renameFeat(const MonP& m, const Feat& f, RECT r) { wstring key = featKey(m, f.code), def = f.label; ask(r, featName(m, f), [=](const wstring& s) { if (s == def) idel(L"Nombres", key.c_str()); else iset(L"Nombres", key, s); }); }
static void featMenu(const MonP& m, const Feat& f, RECT r) { int k = menu({{0, TR(L"Renombrar")}, {1, TR(L"Ocultar")}}, -1, cursor()); if (k == 0) renameFeat(m, f, r); else if (k == 1) { iset(L"Ocultos", featKey(m, f.code), 1); say(TR(L"Oculto. Vuelve a mostrarlo desde el menú ··· del monitor.")); } }
// ---------- entradas de video ----------
static const wchar_t* PORT[] = {L"HDMI", L"DisplayPort", L"USB-C", L"DVI", L"VGA"};
static int portType(const wstring& s) { for (int i = 0; i < 5; i++) if (s.compare(0, wcslen(PORT[i]), PORT[i]) == 0) return i; return -1; }
static wstring portKey(const MonP& m, int t) { return model(m) + L":" + I2(t); }
static std::map<wstring, std::pair<int, ULONGLONG>> InputTo;      // entrada pedida y cuando
static void setInput(const MonP& m, const Feat& f, int v) { InputTo[m->id] = {v, GetTickCount64()}; for (auto& p : f.vals) if (p.first == v) { int t = portType(p.second); if (t >= 0) iset(L"Puertos", portKey(m, t), v); } userSet(m, 0x60, v); }
static const Feat* inputOf(const MonP& m) { auto f = feat(m, 0x60); return f && f->list && visible(m, *f) && !hiddenF(m, 0x60) ? f : nullptr; }
static int inputCount() { int n = 0; for (auto& m : Mons) n += inputOf(m) != nullptr; return n; }
// Cambia todos los monitores que tengan ese tipo de puerto; si hay varios, usa el ultimo elegido en ese monitor
static void allInputs(RECT b) {
    std::vector<std::pair<int, wstring>> it; for (int t = 0; t < 5; t++) for (auto& m : Mons) { auto f = inputOf(m); if (f && std::any_of(f->vals.begin(), f->vals.end(), [&](auto& p) { return portType(p.second) == t; })) { it.push_back({t, PORT[t]}); break; } }
    int t = menu(it, -1, below(b)); if (t < 0) return; std::vector<std::pair<MonP, int>> go; wstring msg;
    for (auto& m : Mons) { auto f = inputOf(m); if (!f) continue; int cur = m->val[0x60].cur, want = igeti(L"Puertos", portKey(m, t), -1), pick = -1; bool there = false; wstring name;
        for (auto& p : f->vals) if (portType(p.second) == t) { there |= p.first == cur; if (pick < 0 || p.first == want) { pick = p.first; name = p.second; } }
        if (pick >= 0 && !there) { go.push_back({m, pick}); msg += monName(m) + L": " + name + L"\n"; } }
    if (go.empty()) { say(wstring(TR(L"Los monitores con ese puerto ya lo están usando: ")) + PORT[t] + L"."); return; }
    if (MessageBoxW(W, (msg + L"\n" + TR(L"Estas pantallas dejarán de mostrar lo que hay ahora. Si no hay nada conectado en la otra entrada, vuelve con los botones del monitor.\n\n¿Cambiar?")).c_str(), TR(L"Entrada de todos"), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    for (auto& g : go) if (std::find(Mons.begin(), Mons.end(), g.first) != Mons.end()) if (auto f = feat(g.first, 0x60)) setInput(g.first, *f, g.second);
}
static void chooseList(const MonP& m, const Feat& f, RECT b) {
    std::vector<std::pair<int, wstring>> it; for (auto& p : f.vals) it.push_back({p.first, p.second + (f.sec == S_EXP ? L"  (" + hex2(p.first) + L")" : L"")}); int cur = m->val[f.code].cur, k = menu(it, cur, below(b)); if (k < 0 || k == cur) return;
    if (f.code == 0x60 && MessageBoxW(W, TR(L"Ese monitor dejará de mostrar esta PC. Si no hay nada conectado en la otra entrada, vuelve con los botones del propio monitor.\n\n¿Cambiar de entrada?"), monName(m).c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    if (f.sec == S_EXP && !WarnedExp) { if (MessageBoxW(W, TR(L"El monitor declara esta función, pero el fabricante no documenta qué hace. Solo se envían valores que el monitor dice aceptar.\n\nSi algo se ve mal, vuelve al valor anterior o usa el menú del monitor.\n\n¿Probar?"), featName(m, f).c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return; WarnedExp = true; }
    if (f.sec == S_EXP) say(featName(m, f) + TR(L": antes ") + I2(cur) + TR(L", ahora ") + I2(k) + TR(L". Clic derecho para ponerle nombre."));
    if (f.code == 0x60) setInput(m, f, k); else userSet(m, f.code, k);
}
// ---------- reportes ----------
// El reporte no se envia solo: arma el texto, lo copia y abre GitHub en el navegador para que la persona lo revise y lo envie
static const wchar_t* ISSUES = L"https://github.com/kconken16/MoniQuick/issues/new"; static std::map<wstring, int> Tries;      // veces que se pulso Reintentar en cada modelo
static wstring linkName(UINT32 o) { switch (o) { case 0: return L"VGA"; case 4: return L"DVI"; case 5: return L"HDMI"; case 10: return L"DisplayPort / USB-C"; case 6: case 11: case 13: case 0x80000000u: return L"internal"; case 15: return L"Miracast"; case ~0u: return L"unknown"; } return L"other (" + std::to_wstring(o) + L")"; }
static wstring reportOne(const MonP& m) {
    DISPLAY_DEVICEW dd{}; wstring gpu = L"unknown"; for (DWORD i = 0; dd.cb = sizeof dd, EnumDisplayDevicesW(nullptr, i, &dd, 0); i++) if (m->dev == dd.DeviceName) gpu = dd.DeviceString;
    wstring caps = iget(L"Caps", m->id, L""); return L"Monitor: " + m->name + L" (" + model(m) + L")\nConnection: " + linkName(m->link) + L"\nGPU: " + gpu + L"\nMode: " + I2(m->w) + L"x" + I2(m->h) + L" " + I2(m->hz) + L" Hz\nDDC/CI: " + (m->internal ? L"laptop display" : m->noddc ? L"no response" : m->ready ? L"OK" : L"still reading") + L"\nCapabilities: " + (caps.empty() ? L"none" : caps) + L"\n";
}
static wstring urlEnc(const wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr); std::string u(n, 0); WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &u[0], n, nullptr, nullptr); wstring r; for (unsigned char c : u) if (c < 128 && (isalnum(c) || strchr("-_.~", c))) r += (wchar_t)c; else { wchar_t b[4]; swprintf(b, 4, L"%%%02X", c); r += b; } return r; }
static bool copyText(const wstring& s) { wstring t; for (wchar_t c : s) { if (c == L'\n') t += L'\r'; t += c; } if (!OpenClipboard(W)) return false; EmptyClipboard(); size_t n = (t.size() + 1) * sizeof(wchar_t); HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n); bool ok = false; if (h) { if (void* p = GlobalLock(h)) { memcpy(p, t.c_str(), n); GlobalUnlock(h); ok = SetClipboardData(CF_UNICODETEXT, h) != nullptr; } if (!ok) GlobalFree(h); } CloseClipboard(); return ok; }
static void report(const MonP& m) {      // sin monitor: todos los que se ven
    wchar_t build[32] = L"?"; DWORD n = sizeof build; RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"CurrentBuildNumber", RRF_RT_REG_SZ, nullptr, build, &n);
    wstring t = wstring(L"Moni Quick ") + VERSION + L"\nWindows build: " + build + L"\n"; if (m) t += L"\n" + reportOne(m); else { if (Mons.empty()) t += L"\nNo monitors detected\n"; for (auto& q : Mons) t += L"\n" + reportOne(q); }
    const wstring ask = TR(L"¿Qué pasa? Escribe aquí la marca y el modelo del monitor, y qué falla:"), title = m ? L"[Monitor] " + m->name + L" (" + model(m) + L")" + (m->noddc ? L": no response" : L"") : wstring(L"[Problem] ");
    bool ok = copyText(t); wstring url = wstring(ISSUES) + L"?title=" + urlEnc(title) + L"&body=", full = url + urlEnc(ask + L"\n\n\n```\n" + t + L"```\n"); if (full.size() > 2000) full = url + urlEnc(ask + L"\n\n\n" + TR(L"Pega aquí el reporte (Ctrl + V):") + L"\n");
    wstring msg = wstring(TR(L"Envíame los datos de tu monitor para revisarlo y agregarlo a Moni Quick.\n\n1. Se abre GitHub. Solo tienes que iniciar sesión o crear una cuenta gratis.\n2. Al entrar vuelves al reporte, ya escrito. Si no aparece, regresa aquí y pulsa Reportar otra vez.\n3. Escribe la marca y el modelo, y envíalo.")) + L"\n\n" + (ok ? TR(L"El reporte también está copiado, por si hay que pegarlo (Ctrl + V).") + wstring(L"\n\n") : L"") + TR(L"Será público. No lleva el número de serie ni datos tuyos. Esto es lo que se envía:") + L"\n\n" + t + L"\n" + TR(L"¿Abrir GitHub?");
    if (MessageBoxW(W, msg.c_str(), TR(L"Reportar un problema"), MB_YESNO | MB_ICONINFORMATION) != IDYES) return;
#ifdef DEMO
    printf("URL %ls\n", full.c_str()); fflush(stdout);
#else
    if ((INT_PTR)ShellExecuteW(W, L"open", full.c_str(), nullptr, nullptr, SW_SHOWNORMAL) <= 32) say(TR(L"No se pudo abrir el navegador. El reporte está copiado."), true);
#endif
}
static void monMenu(const MonP& m, RECT nameR) {
    std::vector<std::pair<int, wstring>> it{{0, TR(L"Renombrar monitor")}, {1, TR(L"Volver a leer")}, {7, TR(L"Nits máximos del panel…")}}; std::vector<int> hid; for (auto& f : m->feats) if (visible(m, f) && hiddenF(m, f.code)) hid.push_back(f.code); if (!hid.empty()) it.push_back({2, TR(L"Mostrar ocultos (") + I2((int)hid.size()) + L")"});
    it.push_back({-1, L""}); if (m->caps.count(0x05)) it.push_back({3, TR(L"Restablecer brillo y contraste…")}); if (m->caps.count(0x08)) it.push_back({4, TR(L"Restablecer color…")}); if (m->caps.count(0x04)) it.push_back({5, TR(L"Restablecer de fábrica…")}); if (m->caps.count(0xD6)) it.push_back({6, TR(L"Apagar pantalla…")}); if (it.back().first >= 0) it.push_back({-1, L""}); it.push_back({8, TR(L"Reportar un problema…")});
    int k = menu(it, -1, cursor()); auto sure = [&](const wchar_t* s) { return MessageBoxW(W, s, monName(m).c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES; };
    if (k == 8) { report(m); return; }
    if (k == 0) ask(nameR, monName(m), [=](const wstring& s) { iset(L"Monitores", model(m), s); }); else if (k == 7) { float lo, hi; range(m, lo, hi); say(TR(L"Escribe los nits (cd/m²) de la ficha del monitor. 0 vuelve al automático.")); ask(nameR, I2((int)hi), [=](const wstring& s) { int v = (int)wcstol(s.c_str(), nullptr, 10); if (v <= 0) idel(L"Panel", model(m).c_str()); else iset(L"Panel", model(m), std::clamp(v, 100, 2000)); if (ModeOn) setMode(ModeOn, true); }); } else if (k == 1) { m->refresh(); say(TR(L"Leyendo ") + monName(m) + L"…"); } else if (k == 2) { for (int c : hid) idel(L"Ocultos", featKey(m, c).c_str()); }
    else if (k == 3 && sure(TR(L"El brillo y el contraste vuelven a los valores de fábrica. ¿Continuar?"))) m->set(0x05, 1); else if (k == 4 && sure(TR(L"El color vuelve a los valores de fábrica. ¿Continuar?"))) m->set(0x08, 1);
    else if (k == 5 && sure(TR(L"Se borran TODOS los ajustes guardados en este monitor. No se puede deshacer.\n\n¿Restablecer de fábrica?"))) m->set(0x04, 1);
    else if (k == 6 && sure(TR(L"Se apaga esta pantalla. Para encenderla usa el botón del monitor.\n\n¿Apagar?"))) { auto& v = m->caps[0xD6]; m->set(0xD6, std::count(v.begin(), v.end(), 4) ? 4 : 5); }
}
static wstring listText(const MonP& m, const Feat& f, int v) { for (auto& o : f.vals) if (o.first == v) return o.second; if (f.sec == S_EXP) return TR(L"Valor ") + I2(v); if (f.code == 0x14 && v == 0) return TR(L"La del modo"); return TR(L"Otro (") + hex2(v) + L")"; }
static void section(int x, int& y, int w, const wstring& s, int ic = 0) { int o = ic ? S(26) : 0; if (ic) icon(ic, x + S(9.f), y + S(23.f), 8.5f * K, T.ink, .6f); text(s, R(x + o, y + S(10), w - o, S(26)), 15, T.text, 2); y += S(40); }
static void screenRows(const MonP& m, const wstring& K0, int cx, int& y, int cw) {
    section(cx, y, cw, TR(L"Pantalla"), I_SCREEN); Scr now{m->w, m->h, m->hz}; wstring dev = m->dev, nm = monName(m);
    combo(K0 + L"res", cx, y, cw, TR(L"Resolución"), I2(now.w) + L" × " + I2(now.h), [=](RECT b) { auto l = screenModes(dev); std::vector<Scr> u; for (auto& q : l) if (u.empty() || u.back().w != q.w || u.back().h != q.h) u.push_back(q); std::stable_sort(u.begin(), u.end(), [](const Scr& a, const Scr& c) { return a.w * a.h > c.w * c.h; }); std::vector<std::pair<int, wstring>> it; int cur = -1; for (size_t i = 0; i < u.size(); i++) { it.push_back({(int)i, I2(u[i].w) + L" × " + I2(u[i].h)}); if (u[i].w == now.w && u[i].h == now.h) cur = (int)i; }
        int k = menu(it, cur, below(b)); if (k < 0 || k == cur) return; Scr t{u[k].w, u[k].h, 0}; for (auto& q : l) if (q.w == t.w && q.h == t.h && (t.hz != now.hz) && (q.hz == now.hz || q.hz > t.hz)) t.hz = q.hz; setScreen(dev, nm, t); }); y += S(36);
    combo(K0 + L"hz", cx, y, cw, TR(L"Frecuencia"), I2(now.hz) + L" Hz", [=](RECT b) { std::vector<std::pair<int, wstring>> it; for (auto& q : screenModes(dev)) if (q.w == now.w && q.h == now.h) it.insert(it.begin(), {q.hz, I2(q.hz) + L" Hz"}); int k = menu(it, now.hz, below(b)); if (k > 0 && k != now.hz) setScreen(dev, nm, {now.w, now.h, k}); }); y += S(36);
    if (auto p = inputOf(m)) { Feat f = *p; RECT rr = R(cx, y, S(200), S(30)); combo(K0 + L"60", cx, y, cw, featName(m, f), listText(m, f, m->val[0x60].cur), [=](RECT b) { chooseList(m, f, b); }, [=] { featMenu(m, f, rr); }); y += S(36); }
    y += S(6);
}
// El monitor como una pantalla encendida segun su brillo: se arrastra hacia arriba o abajo, o se escribe el numero
static void screen(const MonP& m, const wstring& K0, int x, int y, int w, int h, RECT nr) {
    auto v = m->val.find(0x10); bool has = v != m->val.end() && v->second.ok && v->second.max && !hiddenF(m, 0x10); wstring key = K0 + hex2(0x10), t = has ? I2(v->second.cur) : L""; float px = min(78.f, w / K * .23f), tw = (float)width(t, px, 2);
    if (has) { auto f = feat(m, 0x10); Feat ff = f ? *f : Feat{0x10, TR(L"Brillo"), S_IMG, false, {}}; Item i; i.key = key; i.r = R(x, y, w, h); i.slider = i.vert = true; i.track = i.r; i.lo = 0; i.hi = (float)v->second.max; i.v = (float)v->second.cur; i.num = R(x + S(10), y + h - S(58), (int)tw + S(12), S(42)); i.set = [m](float q) { userSet(m, 0x10, (int)lroundf(q)); }; RECT rr = R(x + S(16), y + S(40), S(200), S(30)); i.right = [=] { featMenu(m, ff, rr); }; Items.push_back(i); }
    int yb = y + h - S(34); wstring kb = key + L"b"; if (has) { Items.back().num = R(x + S(10), yb - S(58), (int)tw + S(12), S(42)); Item q = Items.back(); q.key = kb; q.vert = false; q.num = RECT{}; q.r = R(x + S(8), yb - S(4), w - S(16), S(34)); q.track = R(x + S(16), yb, w - S(32), S(28)); Items.push_back(q); }
    Item b; b.key = K0 + L"menu"; b.r = R(x + w - S(44), y + S(6), S(36), S(32)); b.click = [=] { monMenu(m, nr); }; Items.push_back(b); if (NoDraw) return;
    if (has) enter(key);
    float l = anim(key + L"v", has ? (float)v->second.cur / v->second.max : 0.f, Drag == key || Drag == kb ? 90.f : Drag.empty() ? 8.f : 40.f), hb = hov(kb), hv = max(hov(key), hb), dg = anim(key + L"d", Drag == key || Drag == kb ? 1.f : 0.f, 24), fl = flow01(kb, has ? (float)v->second.cur / v->second.max : 0.f); if (has) { t = I2((int)lroundf(l * v->second.max)); tw = (float)width(t, px, 2); } Col lit = T.glass ? C(0xFFEFF2F6) : C(0xFFFFF1DC), dark = T.glass ? C(0xFF16181B) : C(0xFF171512), bg = alpha(mix(dark, lit, powf(l, .8f)), T.glass ? (int)(130 + 110 * l) : 255), ink = l > (T.glass ? .58f : .36f) ? C(0xFF14100B) : lit, soft = alpha(ink, 215);
    rrect(R(x, y, w, h), 4 * K, &bg); if (hv + dg > .02f) { Col o = alpha(T.acc, (int)(255 * min(1.f, .7f * hv + dg))); float q = 5 * K; rrectf(x - q, y - q, w + 2 * q, h + 2 * q, 7 * K, nullptr, &o, 2.5f * K); }
    text(monName(m), nr, 19, ink, 2); text(I2(m->w) + L" × " + I2(m->h) + L" · " + I2(m->hz) + L" Hz" + (m->primary ? TR(L" · principal") : L""), R(x + S(16), y + S(37), w - S(32), S(18)), 12.5f, soft); float mh = hov(b.key); for (int d = -1; d < 2; d++) dot((b.r.left + b.r.right) / 2.f + d * 6 * K, (b.r.top + b.r.bottom) / 2.f, (1.7f + .7f * mh) * K, ink);
    if (has) { text(t, R(x + S(16) - (int)(px * .05f * K), (int)(yb - px * 1.02f * K), (int)tw + S(20), (int)(px * K)), px, ink, 2); int bx = x + S(24) + (int)tw; icon(I_SUN, bx + S(8.f), yb - S(46.f), (9 + 2 * fl) * K, ink, l + .5f * fl); text(TR(L"Brillo"), R(bx, yb - S(34), S(80), S(22)), 13, soft);
        wave(kb, x + 16.f * K, w - 32 * K, yb + 14 * K, x + 16.f * K, x + 16 * K + l * (w - 32 * K), 4 * K, max(hb, dg), ink, alpha(ink, 60), ink, fl); }
    else if (m->noddc) text(TR(L"No responde."), R(x + S(16), y + h - S(42), w - S(32), S(26)), 16, T.warn, 1);
    if (Mons.size() > 1) { RECT u{}; for (auto& o : Mons) UnionRect(&u, &u, &o->rc); float mw = 76 * K, mh2 = 58 * K, k = min(mw / max(1L, u.right - u.left), mh2 / max(1L, u.bottom - u.top)), ox = x + w - 16 * K - (u.right - u.left) * k, oy = yb - 12 * K - (u.bottom - u.top) * k;      // donde esta esta pantalla entre las demas
        for (auto& o : Mons) { float X = ox + (o->rc.left - u.left) * k + K, Y = oy + (o->rc.top - u.top) * k + K, W1 = (o->rc.right - o->rc.left) * k - 2 * K, H1 = (o->rc.bottom - o->rc.top) * k - 2 * K; Col ln = alpha(ink, 120); if (o == m) rrectf(X, Y, W1, H1, 2 * K, &ink); else rrectf(X, Y, W1, H1, 2 * K, nullptr, &ln, 1.3f * K); } }
    ring(key, R(x, y, w, h), 4 * K); ring(b.key, b.r, 3 * K);
}
static int monBody(const MonP& m, int idx, int cx, int y, int cw) {
    wstring K0 = L"m" + I2(idx) + L":"; RECT nr = R(cx + S(16), y + S(10), cw - S(62), S(28)); screen(m, K0, cx, y, cw, S(200), nr); y += S(200 + 14);
    if (m->noddc) { y -= S(20); text(TR(L"Activa DDC/CI en su menú y pulsa Reintentar."), R(cx, y + S(22), cw, S(20)), 13, T.muted); text(TR(L"Algunas TV, docks y adaptadores no lo permiten."), R(cx, y + S(42), cw, S(20)), 13, T.muted); button(K0 + L"retry", R(cx, y + S(72), S(120), S(36)), TR(L"Reintentar"), [m] { Tries[model(m)]++; rebuild(); }, Tries[model(m)] > 0 ? 5 : 1); y += S(122);
        if (Tries[model(m)] > 0) { text(TR(L"¿Sigue sin responder?"), R(cx, y, cw, S(22)), 14, T.text, true); text(TR(L"Envíame el modelo para agregarlo."), R(cx, y + S(22), cw, S(20)), 13, T.muted); wstring s = TR(L"Reportar monitor"); button(K0 + L"report", R(cx, y + S(50), bw(s) + S(18), S(36)), s, [m] { report(m); }, 1); y += S(102); }
        screenRows(m, K0, cx, y, cw); return y; }
    if (m->feats.empty() && m->val.empty()) { text(TR(L"Leyendo el monitor…"), R(cx, y, cw, S(30)), 13.5f, T.faint); return y + S(40); }
    for (int c : {0x12}) { auto it = m->val.find(c); if (it == m->val.end() || !it->second.ok || hiddenF(m, c)) continue; auto v = it->second; auto f = feat(m, c); Feat ff = f ? *f : Feat{c, c == 0x10 ? TR(L"Brillo") : TR(L"Contraste"), S_IMG, false, {}}; RECT rr = R(cx + S(42), y + S(6), S(150), S(30));
        bar(K0 + hex2(c), cx, y, cw, featName(m, ff), c == 0x10 ? I_SUN : I_CONTRAST, 0, (float)v.max, (float)v.cur, I2(v.cur), c == 0x10, [=](float n) { userSet(m, c, (int)lroundf(n)); }, [=] { featMenu(m, ff, rr); }); y += S(56); }
    y += S(4); screenRows(m, K0, cx, y, cw);
    for (int s = 0; s < S_COUNT; s++) { if (s == S_EXP && !ShowExp) continue;
        std::vector<Feat> in; for (auto& f : m->feats) if (f.sec == s && f.code != 0x10 && f.code != 0x12 && f.code != 0x60 && visible(m, f) && !hiddenF(m, f.code)) in.push_back(f); if (in.empty()) continue;
        static const int SI[] = {I_PIC, I_DOTS, I_CROSS, I_DOTS, I_GEAR, I_NONE}; section(cx, y, cw, TR(SEC_NAME[s]), SI[s]);
        for (auto& f : in) { auto v = m->val[f.code]; wstring k = K0 + hex2(f.code); RECT rr = R(cx, y, S(200), S(30)); auto rm = [=] { featMenu(m, f, rr); };
            if (f.list) combo(k, cx, y, cw, featName(m, f), listText(m, f, v.cur), [=](RECT b) { chooseList(m, f, b); }, rm);
            else { Col c = f.code == 0x16 ? C(0xFFFF5C5C) : f.code == 0x18 ? C(0xFF4CD483) : f.code == 0x1A ? C(0xFF5B8CFF) : T.acc; slider(k, cx, y, cw, featName(m, f), 0, (float)v.max, (float)v.cur, I2(v.cur), c, [=](float n) { userSet(m, f.code, (int)lroundf(n)); }, rm); y += S(9); }
            y += S(36); }
        y += S(6);
    }
    if (!m->ready) { text(TR(L"Leyendo el resto…"), R(cx, y, cw, S(24)), 12.5f, T.faint); y += S(26); }
    return y;
}
static const int MICON[] = {I_NONE, I_MOON, I_CASE, I_DAY};
static void modeMenu(int n) { bool own = !isection(modeSec(n)).empty(); std::vector<std::pair<int, wstring>> it{{0, TR(L"Guardar los valores actuales en este modo")}}; if (own) it.push_back({1, TR(L"Volver a lo recomendado")}); it.push_back({2, TR(L"Ajustar en Ajustes")}); int k = menu(it, -1, cursor());
    if (k == 0) { saveValues(modeSec(n), modeSnapshot()); ModeOn = n; iset(L"App", L"modo", n); say(wstring(TR(MODE_NAME[n])) + TR(L" guarda ahora tus valores.")); } else if (k == 1) { idel(modeSec(n)); if (ModeOn == n) { ModeOn = 0; setMode(n, true); } say(wstring(TR(MODE_NAME[n])) + TR(L" vuelve a lo recomendado.")); } else if (k == 2) { Tab = 2; Scroll = 0; } }
static int pageMonitors(int x0, int y, int w) {
    int g = S(14); bool two = w > S(760);
    y += box(x0, y, w, [&](int x, int yy, int cw) { int lw = S(110), tw = S(150), sw = two ? (cw - lw - tw - S(68)) / 2 : cw; if (two) text(TR(L"Todos"), R(x, yy, lw, S(42)), 24, T.text, 2);
        auto one = [&](int c, const wchar_t* n, int bx, int by) { if (!masterHas(c)) return; float v = masterPos(c); bar(L"all" + hex2(c), bx, by, sw, two ? n : wstring(n) + TR(L" de todos"), c == 0x10 ? I_SUN : I_CONTRAST, 0, 100, v, I2((int)lroundf(v)), c == 0x10, [=](float t) { masterSet(c, roundf(t)); }); };
        one(0x10, TR(L"Brillo"), two ? x + lw : x, yy); one(0x12, TR(L"Contraste"), two ? x + lw + sw + S(34) : x, two ? yy : yy + S(50)); int ty = two ? yy + S(4) : yy + S(100);
        toggle(L"equal", two ? x + cw - tw : x, ty, two ? tw : cw, TR(L"Mismo valor"), Equal, [] { Equal = !Equal; Ms.clear(); iset(L"App", L"igual", Equal); say(Equal ? TR(L"\"Todos\" pone el mismo valor en cada monitor.") : TR(L"\"Todos\" conserva la diferencia entre monitores.")); }); return two ? yy + S(42) : ty + S(ROW); }) + g;
    int x = x0, bh = S(48); BtnPx = w > S(560) ? 34 : 26;
    for (int n : {3, 2, 1}) { int b = bw(TR(MODE_NAME[n]), true); flow(x, y, x0, x0 + w, b, 46); button(L"mode" + I2(n), R(x, y, b, bh), TR(MODE_NAME[n]), [n] { setMode(ModeOn == n ? 0 : n); }, ModeOn == n ? 2 : 0, [n] { modeMenu(n); }, true, MICON[n]); x += b + S(10); } BtnPx = 13.5f; x += S(18);
    for (size_t i = 0; i < Profs.size(); i++) { auto pr = Profs[i]; int b = bw(pr.name); flow(x, y, x0, x0 + w, b, 46); RECT r = R(x, y, b, bh);
        button(L"p" + I2(pr.id), r, pr.name, [=] { applyProfile(pr.id, pr.name); }, ActiveProf == pr.id ? 2 : 0, [=] { int k = menu({{0, TR(L"Guardar los valores actuales aquí")}, {1, TR(L"Renombrar")}, {2, TR(L"Eliminar")}}, -1, cursor());
            if (k == 0) { saveProfile(pr.id); ActiveProf = pr.id; say(TR(L"Perfil actualizado: ") + pr.name); } else if (k == 1) ask(r, pr.name, [=](const wstring& s) { for (auto& q : Profs) if (q.id == pr.id) q.name = s; iset(L"Perfiles", I2(pr.id), s); }); else if (k == 2 && MessageBoxW(W, (TR(L"¿Eliminar el perfil \"") + pr.name + L"\"?").c_str(), APP, MB_YESNO | MB_ICONQUESTION) == IDYES) { idel(L"Perfiles", I2(pr.id).c_str()); idel(L"Perfil" + I2(pr.id)); Profs.erase(std::remove_if(Profs.begin(), Profs.end(), [&](auto& q) { return q.id == pr.id; }), Profs.end()); } }); x += b + S(8); }
    int b = bw(TR(L"Guardar perfil"), true, false); flow(x, y, x0, x0 + w, b, 46); RECT sr = R(x, y, b, bh); button(L"psave", sr, TR(L"Guardar perfil"), [=] { if (snapshot().empty()) { say(TR(L"Espera a que terminen de leerse los monitores."), true); return; } ask(sr, TR(L"Perfil ") + I2((int)Profs.size() + 1), [](const wstring& s) { int id = addTo(Profs, L"Perfiles", s); saveProfile(id); ActiveProf = id; say(TR(L"Perfil guardado: ") + s); }); }, 3, nullptr, true, I_PLUS); x += b + S(8);
    if (inputCount() > 1) { b = bw(TR(L"Entrada de todos"), true, false); flow(x, y, x0, x0 + w, b, 46); RECT ir = R(x, y, b, bh); button(L"allin", ir, TR(L"Entrada de todos"), [=] { allInputs(ir); }, 3, nullptr, true, I_SCREEN); x += b + S(8); }
    b = bw(TR(L"Deshacer cambios"), true, false); if (!ModeOn && !Start.empty() && snapshot() != Start) { flow(x, y, x0, x0 + w, b, 46); button(L"undo", R(max(x, x0 + w - b), y, b, bh), TR(L"Deshacer cambios"), [] { applyValues(Start, true); ActiveProf = 0; say(TR(L"Valores de cuando abriste la app.")); }, 3, nullptr, true, I_UNDO); }
    y += bh + g; if (Mons.empty()) { text(TR(L"No se detectó ningún monitor."), R(x0, y, w, S(40)), 14, T.muted); wstring s = TR(L"Reportar un problema"); button(L"rep0", R(x0, y + S(46), bw(s), S(38)), s, [] { report(nullptr); }, 5); return y + S(100); }
    int n = (int)Mons.size(), g2 = S(30), cols = std::clamp((w + g2) / (S(290) + g2), 1, n), cw = (w - g2 * (cols - 1)) / cols; y += S(12);
    for (int r = 0; r < n; r += cols) { int e = min(n, r + cols), hh = 0; for (int i = r; i < e; i++) hh = max(hh, monBody(Mons[i], i, x0 + (i - r) * (cw + g2), y, cw) - y); y += hh + S(36); }
    return y;
}
static int swatches(const wstring& k0, int x, int y, const std::vector<DWORD>& cs, DWORD cur, std::function<void(DWORD)> f, int xmax, bool none = false) {      // none: ningun color elegido
    int x0 = x; bool found = none; auto one = [&](const wstring& k, DWORD c, bool sel, std::function<void()> cl) { if (x + S(30) > xmax) { x = x0; y += S(36); } Item i; i.key = k; i.r = R(x, y, S(32), S(34)); i.click = cl; Items.push_back(i); if (!NoDraw) { float hv = hov(k), s = anim(k + L"=", sel ? 1.f : 0.f), cx = x + S(15.f), cy = y + S(17.f); Col col = C(0xFF000000 | c); float q = (10 + hv) * K; rrectf(cx - q, cy - q, 2 * q, 2 * q, 3 * K, &col); if (col.GetR() + col.GetG() + col.GetB() < 90) rrectf(cx - q, cy - q, 2 * q, 2 * q, 3 * K, nullptr, &T.faint, 1.5f * K); if (s > .02f) rrectf(cx - q * s, cy + q + 3 * K, 2 * q * s, 3 * K, 0, &T.text); ring(k, R(x + S(3), y + S(5), S(24), S(24)), (float)S(12)); } x += S(35); };
    for (size_t i = 0; i < cs.size(); i++) { bool sel = !none && (cs[i] & 0xFFFFFF) == (cur & 0xFFFFFF); found |= sel; DWORD c = cs[i]; one(k0 + I2((int)i), c, sel, [=] { f(c & 0xFFFFFF); }); }
    if (!found) one(k0 + L"cur", cur, true, [] {}); if (x + S(72) > xmax) { x = x0; y += S(36); } button(k0 + L"more", R(x + S(2), y + S(2), S(70), S(30)), TR(L"Otro…"), [=] { DWORD c = cur & 0xFFFFFF; if (pickColor(c)) f(c); }, 5); return y + S(42);
}
// Lo que dibuja el propio monitor (GamePlus en ASUS)
// La posicion es la esquina del dibujo, no su centro: medido en un XG249CM, el centro de 1920 x 1080 es 942, 513
static std::pair<int, int> crossCenter(const MonP& m) { int mx = m->val[0x95].max, my = m->val[0x96].max; bool hd = mx == 1920 && my == 1080; return {std::clamp(igeti(L"Centro", (model(m) + L":x").c_str(), hd ? 942 : mx / 2), 0, mx), std::clamp(igeti(L"Centro", (model(m) + L":y").c_str(), hd ? 513 : my / 2), 0, my)}; }
static int nativeBody(const MonP& m, int idx, int x, int y, int w) {
    wstring k0 = L"n" + I2(idx); y = title(x, y, w, monName(m), TR(L"Lo dibuja el monitor: sigue con la app cerrada y en cualquier juego o consola."));
    auto on = [&](int c) { auto i = m->val.find(c); return i != m->val.end() && i->second.ok && i->second.cur != 0; };
    auto pick = [&](int c, const wchar_t* name, int ic) { auto f = feat(m, c); if (!f || !visible(m, *f)) return false; icon(ic, x + S(10.f), y + S(14.f), 9 * K, T.ink); text(name, R(x + S(28), y, w, S(28)), 14.5f, T.text, true); y += S(36); int bx = x; for (auto& p : f->vals) { int b = max(S(46), bw(p.second, false, m->val[c].cur == p.first)); flow(bx, y, x, x + w, b, 42); int v = p.first; button(k0 + hex2(c) + I2(v), R(bx, y, b, S(34)), p.second, [=] { if (c == 0xEC && v && XOn) { toggleCross(); say(TR(L"Se quitó el de pantalla para no ver dos.")); } userSet(m, c, v); }, m->val[c].cur == v ? 2 : 0); bx += b + S(8); } y += S(44); return true; };
    auto valid = [&](int cx, int cy) { auto a = m->val.find(cx), b = m->val.find(cy); return a != m->val.end() && b != m->val.end() && a->second.ok && b->second.ok && a->second.max >= 10 && b->second.max >= 10; };
    auto place = [&](int cx, int cy, bool px) { if (!valid(cx, cy)) { text(TR(L"El monitor no da la posición. Prueba Volver a leer en su menú ···."), R(x, y, w, S(22)), 13, T.muted); y += S(28); return; }
        auto c0 = px ? crossCenter(m) : std::pair<int, int>{0, 0};
        for (int c : {cx, cy}) { auto v = m->val[c]; int mid = c == cx ? c0.first : c0.second; auto put = [=](int t) { userSet(m, c, std::clamp(t, 0, v.max)); redraw(); }; int sw = px ? w - S(84) : w;
            slider(k0 + hex2(c), x, y, sw, wstring(c == cx ? L"Horizontal" : L"Vertical"), (float)-mid, (float)(v.max - mid), (float)(v.cur - mid), I2(v.cur - mid), T.acc, [=](float t) { put(mid + (int)lroundf(t)); });
            if (px) { button(k0 + hex2(c) + L"-", R(x + w - S(74), y, S(34), S(32)), L"−", [=] { put(v.cur - 1); }, 5); button(k0 + hex2(c) + L"+", R(x + w - S(34), y, S(34), S(32)), L"+", [=] { put(v.cur + 1); }, 5); } y += S(45); }
        if (px) { wstring s1 = TR(L"Centrar"), s2 = TR(L"Usar esta posición como centro"); button(k0 + L"center", R(x, y, S(110), S(34)), s1, [=] { userSet(m, cx, c0.first); userSet(m, cy, c0.second); }, 5);
            if (m->val[cx].cur != c0.first || m->val[cy].cur != c0.second) button(k0 + L"setc", R(x + S(118), y, bw(s2, false, false), S(34)), s2, [=] { iset(L"Centro", model(m) + L":x", m->val[cx].cur); iset(L"Centro", model(m) + L":y", m->val[cy].cur); say(TR(L"Centro guardado para este monitor.")); redraw(); }, 3); y += S(42); } };
    if (pick(0xEC, L"Crosshair", I_CROSS)) { if (on(0xEC)) place(0x95, 0x96, true); else { text(TR(L"Elige un estilo para poder moverlo."), R(x, y, w, S(22)), 13, T.muted); y += S(26); } y += S(6); }
    bool t = pick(0xEE, TR(L"Temporizador"), I_CLOCK), f = pick(0xF6, TR(L"Contador de FPS"), I_SCREEN); if ((t || f) && (on(0xEE) || on(0xF6))) { text(on(0xEE) ? TR(L"Posición del temporizador") : TR(L"Posición del contador"), R(x, y, w, S(26)), 13.5f, T.muted); y += S(30); place(0x97, 0x98, false); }
    if (!NoDraw) line((float)x, (float)y + S(4), (float)(x + w), (float)y + S(4), T.border, 1); y += S(14);
    text(TR(L"Este monitor solo deja cambiar el estilo y la posición."), R(x, y, w, S(22)), 13, T.muted); y += S(22); text(TR(L"Para el tamaño, el color o la transparencia, haz uno a tu medida."), R(x, y, w, S(22)), 13, T.muted); y += S(30);
    wstring own = TR(L"Hacer uno a mi medida"); button(k0 + L"own", R(x, y, bw(own), S(34)), own, [] { goCross(2); redraw(); }, 5); return y + S(40);
}
// ---------- crosshair en pantalla: galeria y diseñador ----------
static void goCross(int i) { XTab = i; Scroll = 0; iset(L"App", L"crosstab", i); if (T.anim) An[L"page"] = 1; }
static void copyMira(const Mira& m) { wstring c = toCode(m); if (c.size() < 6) { say(TR(L"Las imágenes no se pueden compartir como código."), true); return; } if (copyText(c)) say(TR(L"Código copiado. Quien use Moni Quick puede pegarlo.")); }
static wstring clipText() { wstring r; if (!OpenClipboard(W)) return r; if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (auto p = (const wchar_t*)GlobalLock(h)) { r.assign(p, wcsnlen(p, 8000)); GlobalUnlock(h); } CloseClipboard(); return r; }
static void saveMine(const wstring& name) { int id = addTo(CrossSaved, L"Crosshairs", name); saveX(L"Cross" + I2(id)); XPick = L"xm" + I2(id); say(TR(L"Crosshair guardado: ") + name); }
static bool importMira(const wstring& s) {
    MonP m = crossMon(); Mira q; int k = fromCode(s, q, m ? (int)(m->rc.bottom - m->rc.top) : 1080); if (!k) return false; useMira(q, L""); const wchar_t* n = k == 2 ? L"Valorant" : k == 3 ? L"CS2" : TR(L"Pegada"); int c = 1; for (auto& p : CrossSaved) if (!p.name.compare(0, wcslen(n), n)) c++; saveMine(wstring(n) + L" " + I2(c)); return true;
}
static void pasteMira(RECT r) {      // si lo copiado es un codigo, entra directo; si no, abre una caja para escribirlo
    if (importMira(clipText())) return; if (r.right <= r.left) { say(TR(L"Lo copiado no es un código de Valorant, CS2 ni Moni Quick."), true); return; }
    r.right = r.left + S(320); ask(r, L"", [](const wstring& s) { if (!importMira(s)) say(TR(L"Ese código no es de Valorant, CS2 ni Moni Quick."), true); }); say(TR(L"Pega aquí el código y pulsa Enter."));
}
// Dibujos ya hechos, para no repetirlos en cada cuadro
static const Pic& miraPic(const wstring& code, int w, int h, int z, int only = -1, int recolor = -1) {
    static std::map<wstring, Pic> cache; if (cache.size() > 260) cache.clear(); Pic& p = cache[code + L"\n" + I2(w) + L"," + I2(h) + L"," + I2(z) + L"," + I2(only) + L"," + I2(recolor)]; if (p.w) return p; p.w = w; p.h = h; p.p.assign((size_t)w * h, 0); Mira m; if (ownCode(code, m)) { if (recolor >= 0) for (auto& l : m.L) l.v[P_COLOR] = recolor; draw(p, m, w / 2, h / 2, z, only); } return p;
}
static void blit(const Pic& p, int x, int y, int op = 100) {
    if (away((float)y, (float)p.h)) return; sync(); int A = op * 256 / 100; for (int j = max(0, CV.ct - y); j < min(p.h, CV.cb - y); j++) { auto d = (uint32_t*)CV.bits + (size_t)(y + j) * CV.w; auto s = p.p.data() + (size_t)j * p.w; for (int i = max(0, CV.cl - x); i < min(p.w, CV.cr - x); i++) { uint32_t c = s[i]; if (!c) continue; uint32_t& t = d[x + i]; int n = 255 - (int)((c >> 24) * A >> 8); uint32_t o = 0; for (int h = 0; h < 32; h += 8) o |= (uint32_t)min(255, (int)(((c >> h) & 255) * A >> 8) + (int)(((t >> h) & 255) * n + 127) / 255) << h; t = o; } }
}
static int fitZoom(const Mira& m, int side, int hi) { return std::clamp(side / max(1, 2 * extent(m)), 1, hi); }
static void delMine(int id) { idel(L"Crosshairs", I2(id).c_str()); idel(L"Cross" + I2(id)); CrossSaved.erase(std::remove_if(CrossSaved.begin(), CrossSaved.end(), [&](auto& q) { return q.id == id; }), CrossSaved.end()); if (XPick == L"xm" + I2(id)) XPick.clear(); }
// Encender la mira: el simbolo se ilumina dando la vuelta
static int powerButton(int x, int y) {
    const wchar_t *a = TR(L"Activar"), *o = TR(L"Activado"); int w = S(46) + max(width(a, 20, 2), width(o, 20, 2)) + S(4); Item i; i.key = L"xon"; i.r = R(x, y - S(3), w, S(44)); i.click = toggleCross; Items.push_back(i); if (NoDraw) return w;
    float h = hov(i.key), p = dip(anim(L"xon!", 0, 7)), on = anim(L"xon=", XOn ? 1.f : 0.f, 6), cx = x + 18 * K, cy = y + 19 * K, Q = (12.5f - 1.6f * p) * K, w3 = 3 * K, gap = .62f, full = 6.2831853f - 2 * gap; Col base = fade(T.faint, T.text, h * (1 - on)), lit = T.acc;
    if (on > .01f) for (int q = 3; q > 0; q--) dot(cx, cy, (12 + 3.4f * q + 2 * dip(on)) * K, alpha(T.acc, (int)(20 * on)));      // halo
    if (!away(cy - 24 * K, 48 * K)) { sync(); rasterArc(CV, cx, cy, Q, w3, gap, gap + full, base.GetValue()); float e = full * max(on, .0f); if (e > .02f) rasterArc(CV, cx, cy, Q, w3, gap, gap + e, lit.GetValue()); } line(cx, cy - Q - 1.5f * K, cx, cy - Q * .28f, fade(base, lit, on), w3);
    text(XOn ? o : a, R(x + S(44), y, w - S(44), S(38)), 20 * (1 - .06f * p), fade(fade(T.muted, T.text, h), T.text, on), 2); ring(i.key, i.r, 4 * K); return w;
}
// Fila comun: encender, pantalla y codigos
static int crossBar(int x0, int y, int w) {
    int x = x0; int b = powerButton(x, y); x += b + S(26);
    if (Mons.size() > 1) { MonP cm = crossMon(); int c = S(200); flow(x, y, x0, x0 + w, c, 46); combo(L"xmon", x, y, c, TR(L"Pantalla"), cm ? monName(cm) : L"—", [](RECT b) { std::vector<std::pair<int, wstring>> it; int cur = -1; for (size_t i = 0; i < Mons.size(); i++) { it.push_back({(int)i, monName(Mons[i])}); if (Mons[i] == crossMon()) cur = (int)i; } int k = menu(it, cur, below(b)); if (k >= 0) { XMon = Mons[k]->id; iset(L"Crosshair", L"monitor", XMon); updateCross(); } }, nullptr, 70); x += c + S(28); }
    auto act = [&](const wchar_t* k, const wchar_t* n, int ic, std::function<void(RECT)> f) { int b = bw(n, true); flow(x, y, x0, x0 + w, b, 46); RECT q = R(x, y, b, S(38)); button(k, q, n, [=] { f(q); }, 3, nullptr, true, ic); x += b + S(12); };
    act(L"xpaste", TR(L"Pegar código"), I_PLUS, [](RECT r) { pasteMira(r); }); act(L"xcopy", TR(L"Copiar código"), I_COPY, [](RECT) { copyMira(X); }); act(L"xsave", TR(L"Guardar"), I_CASE, [](RECT r) { r.right = max(r.right, r.left + (LONG)S(180)); ask(r, TR(L"Mi crosshair"), saveMine); });
    y += S(42); const wchar_t *h1 = TR(L"Pega códigos de Valorant o de CS2, como los que publican los jugadores profesionales."); text(h1, R(x0, y, w, S(20)), 12.5f, T.faint); return y + S(34);
}
static int GalCat = 0, GalCol = -1;
static int galleryPage(int x0, int y, int w) {
    static const wchar_t cats[] = {0, 'P', 'S', 'D', 'O', 'F', 'M'}; const wchar_t* names[] = {TR(L"Todas"), TR(L"Precisión"), TR(L"Escopeta"), TR(L"Puntos"), TR(L"Círculos"), TR(L"Divertidas"), TR(L"Mías")}; int x = x0; BtnPx = 18;
    for (int i = 0; i < 7; i++) { int b = bw(names[i]); flow(x, y, x0, x0 + w, b, 44); button(L"xg" + I2(i), R(x, y, b, S(40)), names[i], [i] { GalCat = i; }, GalCat == i ? 2 : 0); x += b + S(8); } BtnPx = 13.5f; y += S(52);
    { int b = bw(TR(L"Su color")); button(L"xown", R(x0, y, b, S(34)), TR(L"Su color"), [] { GalCol = -1; }, GalCol < 0 ? 2 : 0); y = swatches(L"xgs", x0 + b + S(8), y, {0x00FF66, 0x00FFFF, 0xFF2D2D, 0xFFFF00, 0xFF3DF2, 0xFFFFFF, 0xFF9F1A}, GalCol < 0 ? 0x00FF66 : (DWORD)GalCol, [](DWORD c) { GalCol = (int)c; }, x0 + w, GalCol < 0) + S(12); }
    struct Tile { wstring key, name, code; int id; }; std::vector<Tile> v; wchar_t cat = cats[GalCat];
    if (!cat || cat == 'M') for (auto& p : CrossSaved) { Mira m; if (readX(L"Cross" + I2(p.id), m)) v.push_back({L"xm" + I2(p.id), p.name, toCode(m, true), p.id}); }
    if (cat != 'M') for (size_t i = 0; i < sizeof GALLERY / sizeof *GALLERY; i++) if (!cat || GALLERY[i].cat == cat) v.push_back({L"xq" + I2((int)i), English ? GALLERY[i].en : GALLERY[i].es, GALLERY[i].code, 0});
    if (v.empty()) { text(TR(L"Aquí salen las miras que guardes o pegues."), R(x0, y, w, S(24)), 14, T.muted); wstring s = TR(L"Diseñar una"); button(L"xnew", R(x0, y + S(32), bw(s), S(34)), s, [] { goCross(2); }, 5); return y + S(90); }
    int g = S(14), cols = max(2, (w + g) / (S(158) + g)), tw = (w - g * (cols - 1)) / cols, th = S(116), rowh = th + S(40);
    for (size_t i = 0; i < v.size(); i++) { auto t = v[i]; int X0 = x0 + (int)(i % cols) * (tw + g), Y0 = y + (int)(i / cols) * rowh; int rc = t.id ? -1 : GalCol; auto get = [=] { Mira m; ownCode(t.code, m); if (rc >= 0) for (auto& l : m.L) l.v[P_COLOR] = rc; return m; };
        Item it; it.key = t.key; it.r = R(X0, Y0, tw, th + S(28)); it.click = [=] { useMira(get(), t.key); say(t.name + (XOn ? L"" : TR(L". Pulsa Activar para verla en el juego."))); };
        it.right = [=] { std::vector<std::pair<int, wstring>> o{{0, TR(L"Abrir en el diseñador")}, {1, TR(L"Copiar código")}}; if (t.id) { o.push_back({-1, L""}); o.push_back({2, TR(L"Guardar el actual aquí")}); o.push_back({3, TR(L"Cambiar nombre")}); o.push_back({4, TR(L"Eliminar")}); } int k = menu(o, -1, cursor());
            if (k == 0) { useMira(get(), t.key); goCross(2); } else if (k == 1) copyMira(get()); else if (k == 2) { saveX(L"Cross" + I2(t.id)); XPick = t.key; say(TR(L"Crosshair actualizado: ") + t.name); } else if (k == 3) ask(R(X0, Y0 + th, tw, S(28)), t.name, [t](const wstring& s) { iset(L"Crosshairs", I2(t.id), s); for (auto& p : CrossSaved) if (p.id == t.id) p.name = s; }); else if (k == 4) delMine(t.id); };
        Items.push_back(it); if (NoDraw || away((float)Y0 - 8 * K, (float)rowh + 16 * K)) continue;
        float hv = hov(t.key), p = anim(t.key + L"!", 0, 7), on = spring(t.key + L"=", XPick == t.key ? 1.f : 0.f), q = 4 * K * hv - 5 * K * dip(p); Col bg = mix(T.glass ? C(0xFF16181B) : C(0xFF171512), T.glass ? C(0xFFEFF2F6) : C(0xFFFFF1DC), .10f * hv + .06f * std::clamp(on, 0.f, 1.f)); bg = alpha(bg, T.glass ? 170 : 255); rrectf(X0 - q, Y0 - q, tw + 2 * q, th + 2 * q, 4 * K, &bg);
        if (on > .02f) { float e = 5 * K * on + q; Col o = alpha(T.acc, (int)(255 * std::clamp(on, 0.f, 1.f))); rrectf(X0 - e, Y0 - e, tw + 2 * e, th + 2 * e, 7 * K, nullptr, &o, 2.5f * K); }
        Mira m; ownCode(t.code, m); int side = min(tw, th) - S(12), z = fitZoom(m, side, max(2, (int)lroundf(2.4f * K))); blit(miraPic(t.code, (tw - 2) & ~1, (th - 2) & ~1, z, -1, rc), X0 + 1, Y0 + 1); text(t.name, R(X0, Y0 + th + S(5), tw, S(22)), 13.5f, fade(fade(T.muted, T.text, hv), T.text, std::clamp(on, 0.f, 1.f)), XPick == t.key); ring(t.key, R(X0, Y0, tw, th), 4 * K); }
    return y + (int)((v.size() + cols - 1) / cols) * rowh + S(10);
}
static const wchar_t* TYPE_NAME[] = {L"Líneas", L"Punto", L"Círculo", L"Esquinas", L"Dibujo", L"Imagen"}; static const int TYPE_ICON[] = {I_LINES, I_DOT, I_RING, I_CORNER, I_PEN, I_PIC};
static void addLayer(int t) {
    if (X.L.size() >= MAXL) { say(TR(L"Hasta 12 capas por mira."), true); return; } Layer l = make(t); if (XSel < (int)X.L.size()) l.v[P_COLOR] = X.L[XSel].v[P_COLOR];
    if (t == M_IMG) { static wchar_t f[MAX_PATH]; f[0] = 0; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = W; o.lpstrFilter = English ? L"Images\0*.png;*.gif;*.bmp;*.ico;*.jpg\0" : L"Imágenes\0*.png;*.gif;*.bmp;*.ico;*.jpg\0"; o.lpstrFile = f; o.nMaxFile = MAX_PATH; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; if (!GetOpenFileNameW(&o)) return; l.img = f; auto p = loadImg(f); if (!p) return; l.v[P_SCALE] = std::clamp(6400 / max(p->w, p->h), 5, 100); }
    remember(); X.L.push_back(l); XSel = (int)X.L.size() - 1; crossChanged();
}
static int CvBg = 0, CvZoom = 0; static bool Mirror = true;      // CvZoom 0: se ajusta solo
static void canvas(int x, int y, int w, int h) {
    static int z = 8; static Pic pic; static wstring made; static int mode = 0, gx = 0, gy = 0, paintTo = 1; static std::array<int, P_N> was;
    int cx = w / 2, cy = h / 2; if (Drag != L"cv") z = CvZoom ? CvZoom : std::clamp(min(w, h) / (2 * extent(X) + 8), 3, 28); XSel = std::clamp(XSel, 0, max(0, (int)X.L.size() - 1)); Layer* L = X.L.empty() ? nullptr : &X.L[XSel]; bool od = odd(X); float hf = L ? pivot(*L, od) : 0;
    // Puntos de agarre de la capa, en pixeles de la mira: 1 largo, 2 separacion, 3 tamaño, 4 alto
    struct H { int id; float x, y; }; std::vector<H> hs; if (L && L->v[P_ON]) { auto& v = L->v; float q = (float)(v[P_THICK] & 1); if (L->t == M_CROSS) { float V = (float)(v[P_VLEN] < 0 ? v[P_LEN] : v[P_VLEN]); hs = {{2, v[P_GAP] + q, hf}, {1, v[P_GAP] + q + v[P_LEN], hf}, {4, hf, v[P_GAP] + q + V}}; } else if (L->t == M_DOT) hs = {{3, hf + v[P_SIZE] / 2.f, hf + v[P_SIZE] / 2.f}}; else if (L->t == M_RING) hs = {{3, hf + v[P_SIZE], hf}}; else if (L->t == M_CORNER) hs = {{3, hf * 2 + v[P_SIZE], hf * 2 + v[P_SIZE]}};
        float a = v[P_ROT] * .01745329f, c = cosf(a), s = sinf(a); for (auto& i : hs) { float X1 = i.x - hf, Y1 = i.y - hf; i.x = (X1 * c - Y1 * s + hf + v[P_X]); i.y = (X1 * s + Y1 * c + hf + v[P_Y]); } }
    Item it; it.key = L"cv"; it.r = R(x, y, w, h); it.wheel = [](int d) { CvZoom = std::clamp((CvZoom ? CvZoom : z) + d, 2, 40); };
    it.ptr = [=](POINT p, int ph) { if (X.L.empty()) return; Layer& l = X.L[XSel]; auto& v = l.v; float mx = (p.x - x - cx) / (float)z, my = (p.y - y - cy) / (float)z; if (!v[P_ON]) return;
        if (l.t == M_DRAW) { if (ph == 2) return; int t = v[P_THICK], m = DW / 2, a = (int)floorf((mx - v[P_X]) / t) + m, b = (int)floorf((my - v[P_Y]) / t) + m; if (ph == 0) { gx = a; gy = b; paintTo = a >= 0 && b >= 0 && a < DW && b < DW ? !l.px[b * DW + a] : 1; } int n = max(1, max(abs(a - gx), abs(b - gy))); bool ch = false;
            for (int i = 0; i <= n; i++) { int c = gx + (a - gx) * i / n, d = gy + (b - gy) * i / n; for (int k = 0; k < (Mirror ? 4 : 1); k++) { int e = k & 1 ? DW - 1 - c : c, f = k & 2 ? DW - 1 - d : d; if (e >= 0 && f >= 0 && e < DW && f < DW && l.px[f * DW + e] != paintTo) { l.px[f * DW + e] = (uint8_t)paintTo; ch = true; } } } gx = a; gy = b; if (ch) { XPick.clear(); crossChanged(); } return; }
        if (ph == 0) { mode = 0; was = v; gx = p.x; gy = p.y; float best = 12 * K; for (auto& i : hs) { float d = hypotf(x + cx + i.x * z - p.x, y + cy + i.y * z - p.y); if (d < best) { best = d; mode = i.id; } } if (!mode) { for (int i = (int)X.L.size() - 1; i >= 0; i--) { auto& o = X.L[i]; if (!o.v[P_ON] || o.t == M_DRAW || o.t == M_IMG) continue; if (dist(o, mx - o.v[P_X], my - o.v[P_Y], (float)o.v[P_OUT] + 3 * K / z, pivot(o, od)) < 0) { if (i != XSel) { XSel = i; was = X.L[i].v; } break; } } } return; }
        if (ph == 2) return; float a = v[P_ROT] * -.01745329f, dx = (p.x - gx) / (float)z, dy = (p.y - gy) / (float)z, rx = dx * cosf(a) - dy * sinf(a), ry = dx * sinf(a) + dy * cosf(a); auto put = [&](int k, float n) { Range q = range(k); v[k] = std::clamp((int)lroundf(n), q.lo, q.hi); }; auto old = v;
        if (mode == 0) { put(P_X, was[P_X] + dx); put(P_Y, was[P_Y] + dy); } else if (mode == 1) put(P_LEN, max(0.f, was[P_LEN] + rx)); else if (mode == 2) put(P_GAP, was[P_GAP] + rx); else if (mode == 4) { if (was[P_VLEN] < 0) put(P_LEN, max(0.f, was[P_LEN] + ry)); else put(P_VLEN, max(0.f, was[P_VLEN] + ry)); } else put(P_SIZE, was[P_SIZE] + (l.t == M_DOT ? rx + ry : l.t == M_CORNER ? (rx + ry) / 2 : rx)); if (old != v) { XPick.clear(); crossChanged(); } };
    it.keyf = [](WPARAM k) { if (X.L.empty()) return false; auto& v = X.L[XSel].v; int dx = k == VK_LEFT ? -1 : k == VK_RIGHT ? 1 : 0, dy = k == VK_UP ? -1 : k == VK_DOWN ? 1 : 0; if (k == VK_DELETE && X.L.size() > 1) { remember(); X.L.erase(X.L.begin() + XSel); XPick.clear(); crossChanged(); return true; } if (!dx && !dy) return false; v[P_X] = std::clamp(v[P_X] + dx, -150, 150); v[P_Y] = std::clamp(v[P_Y] + dy, -150, 150); XPick.clear(); crossChanged(); return true; };
    Items.push_back(it); if (NoDraw) return;
    wstring key = toCode(X, true) + L"\n" + I2(w) + L"," + I2(h) + L"," + I2(z) + L"," + I2(CvBg);
    if (key != made) { made = key; pic.w = w; pic.h = h; pic.p.assign((size_t)w * h, 0); static const uint32_t bgs[] = {0xFF131210, 0xFF5E7A48, 0xFFC4B083, 0xFFE6EBF0}; bool light = CvBg > 1; uint32_t bg = bgs[CvBg]; int inset = S(92);
        auto shade = [&](int k) { uint32_t r = 0xFF000000; for (int s = 0; s < 24; s += 8) r |= (uint32_t)std::clamp((int)((bg >> s) & 255) + (light ? -k : k), 0, 255) << s; return r; }; uint32_t g1 = shade(CvBg ? 9 : 12), g5 = shade(CvBg ? 18 : 24), g0 = shade(CvBg ? 34 : 48);
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int a = i - cx, b = j - cy; auto lv = [&](int q) { if (((q % z) + z) % z) return 0; int n = q / z; return n == 0 ? 3 : n % 5 == 0 ? 2 : z >= 6 ? 1 : 0; }; int n = max(lv(a), lv(b)); pic.p[(size_t)j * w + i] = n == 3 ? g0 : n == 2 ? g5 : n ? g1 : bg; }
        Pic q; q.w = w; q.h = h; q.p.assign((size_t)w * h, 0); draw(q, X, cx, cy, z); auto lay = [&](const Pic& s, int ox, int oy) { for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { uint32_t c = s.p[(size_t)j * s.w + i]; if (!c) continue; uint32_t& t = pic.p[(size_t)(j + oy) * w + i + ox]; int A = X.op * 256 / 100, n = 255 - (int)((c >> 24) * A >> 8); uint32_t o = 0; for (int e = 0; e < 32; e += 8) o |= (uint32_t)min(255, (int)(((c >> e) & 255) * A >> 8) + (int)(((t >> e) & 255) * n + 127) / 255) << e; t = o; } }; lay(q, 0, 0);
        if (w > 3 * inset && h > 2 * inset) { int ox = w - inset - S(10), oy = h - inset - S(10); for (int j = -1; j <= inset; j++) for (int i = -1; i <= inset; i++) pic.p[(size_t)(j + oy) * w + i + ox] = i < 0 || j < 0 || i == inset || j == inset ? g0 : bg; Pic r; r.w = r.h = inset; r.p.assign((size_t)inset * inset, 0); draw(r, X, inset / 2, inset / 2, 1); lay(r, ox, oy); } }
    blit(pic, x, y); bool light = CvBg > 1; Col ink = light ? C(0xFF14100B) : C(0xFFFFF1DC); if (w > 3 * S(92) && h > 2 * S(92)) text(TR(L"Tamaño real"), R(x + w - S(102), y + h - S(122), S(92), S(18)), 11.5f, alpha(ink, 170), 0, 2); text(L"×" + I2(z), R(x + S(12), y + h - S(28), S(60), S(20)), 12.5f, alpha(ink, 170), 1);
    float hv = hov(L"cv"); if (L && L->t == M_DRAW && L->v[P_ON]) { float q = DW / 2.f * L->v[P_THICK] * z, X1 = x + cx + (L->v[P_X] + .5f * L->v[P_THICK]) * z - q, Y1 = y + cy + (L->v[P_Y] + .5f * L->v[P_THICK]) * z - q; Col o = alpha(T.acc, 120); if (2 * q < w && 2 * q < h) rrectf(X1, Y1, 2 * q, 2 * q, 0, nullptr, &o, 1.5f * K); }
    for (auto& i : hs) { float X1 = x + cx + i.x * z, Y1 = y + cy + i.y * z; if (X1 < x || Y1 < y || X1 > x + w || Y1 > y + h) continue; bool near1 = hypotf(X1 - Mouse.x, Y1 - Mouse.y) < 12 * K; float r = (5 + 2.5f * anim(L"cvh" + I2(i.id), near1 ? 1.f : 0.f, 18)) * K * (.75f + .25f * hv); dot(X1, Y1, r, C(0xFFFFFFFF)); circle(X1, Y1, r, T.acc, 2 * K); }
    if (ShowFocus && Focus == L"cv") rrectf((float)x, (float)y, (float)w, (float)h, 0, nullptr, &T.text, 1.5f * K);
}
static int designerPage(int x0, int y, int w) {
    if (X.L.empty()) X.L.push_back(make(M_CROSS)); XSel = std::clamp(XSel, 0, (int)X.L.size() - 1); bool two = w > S(760); int g = S(40), cw = two ? (w - g) * 54 / 100 : w, ch = two ? std::clamp((int)(Clip.bottom - Clip.top) - S(262), S(300), S(600)) : S(330), px = two ? x0 + cw + g : x0, pw = two ? w - cw - g : w, top = y;
    canvas(x0, y, cw, ch); int yy = y + ch + S(8), x = x0; auto word = [&](const wstring& k, const wstring& n, std::function<void()> f, int st, int ic = I_NONE) { int b = n.empty() ? S(34) : bw(n, ic != I_NONE); flow(x, yy, x0, x0 + cw, b, 38); button(k, R(x, yy, b, S(34)), n, f, st, nullptr, true, ic); x += b + S(6); };
    word(L"xundo", L"", [] { timeTravel(true); }, 3, I_UNDO); word(L"xredo", L"", [] { timeTravel(false); }, 3, I_REDO); x += S(14); const wchar_t* bn[] = {TR(L"Oscuro"), TR(L"Pasto"), TR(L"Arena"), TR(L"Nieve")}; for (int i = 0; i < 4; i++) word(L"xbg" + I2(i), bn[i], [i] { CvBg = i; }, CvBg == i ? 2 : 0); x += S(14);
    word(L"xzm", L"−", [] { CvZoom = max(2, (CvZoom ? CvZoom : 10) - 2); }, 5); word(L"xzp", L"+", [] { CvZoom = min(40, (CvZoom ? CvZoom : 10) + 2); }, 5); word(L"xzz", TR(L"Ajustar"), [] { CvZoom = 0; }, 3); yy += S(38);
    text(X.L[XSel].t == M_DRAW ? TR(L"Pinta en la cuadrícula. Si empiezas en un pixel pintado, borra.") : TR(L"Arrastra los puntos para cambiar el tamaño, o la figura para moverla. Rueda: acercar."), R(x0, yy, cw, S(20)), 12.5f, T.faint); yy += S(28); int left = yy; if (!two) y = yy + S(8);
    // Capas: la de arriba de la lista tapa a las demas
    text(TR(L"Capas"), R(px, y, pw, S(28)), 18, T.text, 2); { wstring s = TR(L"Empezar de cero"); int b = bw(s); button(L"xnew", R(px + pw - b, y, b, S(28)), s, [] { remember(); X = {}; X.L = {make(M_CROSS)}; XPick.clear(); XSel = 0; crossChanged(); }, 3); } y += S(36);
    wstring code = toCode(X, true); for (int i = (int)X.L.size() - 1; i >= 0; i--) { auto& l = X.L[i]; wstring k = L"xl" + I2(i) + L"_"; bool sel = i == XSel; int rh = S(38); Item it; it.key = k; it.r = R(px + S(34), y, pw - S(34), rh); it.click = [i] { XSel = i; }; Items.push_back(it); if (!NoDraw) { float hv = hov(k), on = anim(k + L"=", sel ? 1.f : 0.f, 14); Col c = alpha(T.text, (int)(16 * on + 8 * hv)); rrectf((float)px, (float)y, (float)pw, (float)rh, 3 * K, &c); if (on > .02f) rrectf((float)px - S(8), y + rh / 2.f - rh * .3f * on, 3 * K, rh * .6f * on, 1.5f * K, &T.acc);
            icon(TYPE_ICON[l.t], px + 48 * K, y + rh / 2.f, 9 * K, C(0xFF000000 | l.v[P_COLOR])); int n = 0, c2 = 0; for (int q = 0; q < (int)X.L.size(); q++) if (X.L[q].t == l.t) { c2++; if (q <= i) n++; } text(wstring(TR(TYPE_NAME[l.t])) + (c2 > 1 ? L" " + I2(n) : L""), R(px + S(66), y, pw - S(220), rh), 14, l.v[P_ON] ? fade(fade(T.muted, T.text, hv), T.text, on) : T.faint, sel); ring(k, it.r, 3 * K); }
        auto ib = [&](const wchar_t* q, int xx, int ic, std::function<void()> f) { Item b; b.key = k + q; b.r = R(xx, y + S(3), S(32), rh - S(6)); b.click = f; Items.push_back(b); if (NoDraw) return; float hv = hov(b.key), p = dip(anim(b.key + L"!", 0, 8)); icon(ic, xx + S(16.f), y + rh / 2.f, (8 + hv - 2 * p) * K, fade(T.muted, T.text, hv), ic == I_EYE && !l.v[P_ON] ? 0.f : 1.f); ring(b.key, b.r, 3 * K); };
        ib(L"o", px, I_EYE, [i] { X.L[i].v[P_ON] ^= 1; XPick.clear(); crossChanged(); }); if (sel) { int bx = px + pw - S(32) * (X.L.size() > 1 ? 4 : 1) - S(4); auto mv = [i](int d) { int j = i + d; if (j < 0 || j >= (int)X.L.size()) return; std::swap(X.L[i], X.L[j]); XSel = j; XPick.clear(); crossChanged(); }; if (X.L.size() > 1) { ib(L"u", bx, I_UP, [=] { mv(1); }); ib(L"d", bx + S(32), I_DOWN, [=] { mv(-1); }); }
            ib(L"c", px + pw - S(32) * (X.L.size() > 1 ? 2 : 1) - S(4), I_COPY, [i] { if (X.L.size() >= MAXL) return; remember(); Layer l = X.L[i]; X.L.insert(X.L.begin() + i + 1, l); XSel = i + 1; XPick.clear(); crossChanged(); }); if (X.L.size() > 1) ib(L"x", px + pw - S(36), I_X, [i] { remember(); X.L.erase(X.L.begin() + i); XPick.clear(); crossChanged(); }); } y += rh + S(2); }
    y += S(6); { int xx = px; for (int t = 0; t < M_TYPES; t++) { const wchar_t* n = TR(TYPE_NAME[t]); int b = bw(n, true); flow(xx, y, px, px + pw, b, 36); button(L"xadd" + wstring(1, L'k' + t), R(xx, y, b, S(32)), n, [t] { addLayer(t); }, 3, nullptr, true, I_PLUS); xx += b + S(4); } y += S(46); }
    // Datos de la capa elegida
    int s = XSel; Layer& l = X.L[s]; auto& v = l.v; text(TR(TYPE_NAME[l.t]), R(px, y, pw, S(28)), 18, T.text, 2); y += S(34); auto set = [s](int p) { return [s, p](float q) { if (s < (int)X.L.size()) { X.L[s].v[p] = (int)lroundf(q); XPick.clear(); crossChanged(); } }; }; if (l.t != M_IMG) y = swatches(L"xc", px, y, {0x00FF66, 0x00FFFF, 0xFF2D2D, 0xFFFF00, 0xFF3DF2, 0xFFFFFF, 0xFF9F1A}, (DWORD)v[P_COLOR], [s](DWORD c) { X.L[s].v[P_COLOR] = (int)c; XPick.clear(); crossChanged(); }, px + pw) + S(4);
    int cg = S(26), hw = pw > S(330) ? (pw - cg) / 2 : pw, col = 0; auto num = [&](const wstring& k, const wchar_t* n, int lo, int hi, int cur, std::function<void(float)> f) { slider(k, px + (col ? hw + cg : 0), y, hw, n, (float)lo, (float)hi, (float)cur, I2(cur), T.acc, f); if (hw == pw || col) { y += S(46); col = 0; } else col = 1; }; auto sl = [&](int p, const wchar_t* n, int lo = -9999, int hi = -9999) { Range q = range(p); num(L"xp" + I2(l.t) + wstring(1, L'k' + p), n, lo == -9999 ? q.lo : lo, hi == -9999 ? q.hi : hi, v[p], set(p)); }; auto nl = [&] { if (col) { y += S(46); col = 0; } };
    auto pick = [&](const wchar_t* k, std::initializer_list<const wchar_t*> ns, int cur, std::function<void(int)> f) { nl(); int xx = px, i = 0; for (auto n : ns) { int b = bw(n); flow(xx, y, px, px + pw, b, 36); button(k + I2(i), R(xx, y, b, S(32)), n, [f, i] { f(i); }, cur == i ? 2 : 0); xx += b + S(6); i++; } y += S(42); };
    if (l.t == M_CROSS) { sl(P_LEN, TR(L"Largo")); sl(P_THICK, TR(L"Grosor")); sl(P_GAP, TR(L"Separación"), -10, 60); if (v[P_VLEN] >= 0) sl(P_VLEN, TR(L"Alto"), 0); nl(); toggle(L"xvl", px, y, pw, TR(L"Alto distinto del ancho"), v[P_VLEN] >= 0, [s] { auto& q = X.L[s].v; q[P_VLEN] = q[P_VLEN] >= 0 ? -1 : q[P_LEN]; XPick.clear(); crossChanged(); }); y += S(38);
        const wchar_t* sn[] = {TR(L"Arriba"), TR(L"Abajo"), TR(L"Izquierda"), TR(L"Derecha")}; const int bit[] = {1, 4, 8, 2}; int xx = px; for (int i = 0; i < 4; i++) { int b = bw(sn[i]); flow(xx, y, px, px + pw, b, 36); int m = bit[i]; button(L"xside" + wstring(1, L'k' + i), R(xx, y, b, S(32)), sn[i], [s, m] { X.L[s].v[P_SIDES] ^= m; XPick.clear(); crossChanged(); }, v[P_SIDES] & m ? 2 : 0); xx += b + S(6); } y += S(42); }
    else if (l.t == M_DOT) { pick(L"xshape", {TR(L"Cuadrado"), TR(L"Redondo"), TR(L"Rombo")}, v[P_SHAPE], [s](int i) { X.L[s].v[P_SHAPE] = i; XPick.clear(); crossChanged(); }); sl(P_SIZE, TR(L"Tamaño"), 1, 60); }
    else if (l.t == M_RING) { sl(P_SIZE, TR(L"Radio"), 2, 100); sl(P_THICK, TR(L"Grosor"), 1, 20); sl(P_ARCS, TR(L"Tramos")); if (v[P_ARCS] > 1) sl(P_ARCGAP, TR(L"Hueco entre tramos")); }
    else if (l.t == M_CORNER) { sl(P_SIZE, TR(L"Tamaño"), 2, 80); sl(P_LEN, TR(L"Largo"), 1, 60); sl(P_THICK, TR(L"Grosor"), 1, 20); }
    else if (l.t == M_DRAW) { sl(P_THICK, TR(L"Tamaño del pixel"), 1, 6); nl(); toggle(L"xmir", px, y, pw, TR(L"Espejo: pinta los cuatro lados a la vez"), Mirror, [] { Mirror = !Mirror; }); y += S(38); wstring c = TR(L"Borrar el dibujo"); button(L"xclr", R(px, y, bw(c), S(32)), c, [s] { remember(); std::fill(X.L[s].px.begin(), X.L[s].px.end(), (uint8_t)0); XPick.clear(); crossChanged(); }, 5); y += S(42); }
    else sl(P_SCALE, TR(L"Tamaño")); if (l.t != M_RING || v[P_ARCS] > 1) sl(P_ROT, TR(L"Giro")); sl(P_ALPHA, TR(L"Opacidad")); if (l.t != M_IMG) sl(P_OUT, TR(L"Borde")); sl(P_X, L"Horizontal", -100, 100); sl(P_Y, L"Vertical", -100, 100); nl();
    if (l.t != M_IMG && v[P_OUT]) { text(TR(L"Color del borde"), R(px, y, pw, S(24)), 13.5f, T.muted); y += S(26); y = swatches(L"xo", px, y, {0x000000, 0xFFFFFF}, (DWORD)v[P_OUTC], [s](DWORD c) { X.L[s].v[P_OUTC] = (int)c; XPick.clear(); crossChanged(); }, px + pw); }
    y += S(8); text(TR(L"Toda la mira"), R(px, y, pw, S(28)), 18, T.text, 2); y += S(34); auto all = [&](const wchar_t* k, const wchar_t* n, int lo, int hi, int& r) { int* q = &r; num(k, n, lo, hi, r, [q](float f) { *q = (int)lroundf(f); crossChanged(); }); }; all(L"xgop", TR(L"Opacidad"), 5, 100, X.op); all(L"xgox", L"Horizontal", -200, 200, X.ox); all(L"xgoy", L"Vertical", -200, 200, X.oy); nl(); (void)top; (void)code; return max(left, y) + S(20);
}
static bool hasNative(const MonP& m) { for (int c : {0xEC, 0xEE, 0xF6}) { auto f = feat(m, c); if (f && f->sec == S_GAME) return true; } return false; }
static int pageCross(int x0, int y, int w) {
    std::vector<int> nat; for (size_t i = 0; i < Mons.size(); i++) if (hasNative(Mons[i])) nat.push_back((int)i); int g = S(14); y += S(8);
    { const wchar_t* n[] = {TR(L"En el monitor (nativo)"), TR(L"Galería"), TR(L"Diseñador")}; const int ic[] = {I_SCREEN, I_CROSS, I_PEN}; if (nat.empty() && !XTab) XTab = 1; int x = x0; for (int i = nat.empty() ? 1 : 0; i < 3; i++) { int b = bw(n[i], true); flow(x, y, x0, x0 + w, b, 46); button(L"xt" + I2(i), R(x, y, b, S(38)), n[i], [i] { goCross(i); }, XTab == i ? 2 : 0, nullptr, true, ic[i]); x += b + S(8); }
        // La mira en pantalla no se ve con el juego en pantalla completa exclusiva: se dice donde hay sitio, a la derecha
        if (XTab) { const wchar_t *a = TR(L"Pon el juego en ventana sin bordes"), *b = TR(L"Borderless. En pantalla completa la mira no se ve."); int bwd = S(46) + max(width(a, 14, 2), width(b, 12.5f)) + S(6), by = y - S(3), bx = x0 + w - bwd; if (bx < x + S(10)) { y += S(48); by = y; bx = x0; } if (!NoDraw) { Col q = T.warn, bg = alpha(T.warn, 34); float X = (float)bx, Y = by + 2 * K; rrectf(X, Y, 34 * K, 34 * K, 5 * K, &bg); rrectf(X + 8 * K, Y + 9 * K, 18 * K, 13 * K, 2 * K, nullptr, &q, 1.8f * K); line(X + 17 * K, Y + 12.5f * K, X + 17 * K, Y + 18.5f * K, q, 1.6f * K); line(X + 14 * K, Y + 15.5f * K, X + 20 * K, Y + 15.5f * K, q, 1.6f * K); line(X + 13 * K, Y + 26 * K, X + 21 * K, Y + 26 * K, q, 1.8f * K); }
            text(a, R(bx + S(46), by, bwd, S(21)), 14, T.text, 2); text(b, R(bx + S(46), by + S(20), bwd, S(19)), 12.5f, T.muted); if (by == y) y += S(4); }
        y += S(38) + g; }
    if (XTab) { y = crossBar(x0, y, w); return XTab == 1 ? galleryPage(x0, y, w) : designerPage(x0, y, w); }
    for (int i : nat) y += box(x0, y, min(w, S(820)), [&](int a, int b, int c) { return nativeBody(Mons[i], i, a, b, c); }) + g; return y;
}
using Body = std::function<int(int, int, int)>;
// Fila de tarjetas con el mismo ancho y la misma altura
static int row(int x0, int y, int w, const std::vector<Body>& fs) {
    int g = S(56), n = (int)fs.size(); if (w < S(760)) { for (auto& f : fs) y += box(x0, y, w, f) + g; return y; } int cw = (w - g * (n - 1)) / n, hh = 0; bool nd = NoDraw; NoDraw = true; size_t k = Items.size(); for (auto& f : fs) hh = max(hh, f(0, 0, cw - 2 * S(18)) + S(28)); Items.resize(k); NoDraw = nd;
    for (int i = 0; i < n; i++) box(x0 + i * (cw + g), y, i == n - 1 ? w - i * (cw + g) : cw, fs[i], hh); return y + hh + g;
}
// Ajustes: una pestaña por tema, y la primera presenta el programa
static void goSet(int i) { STab = i; Tab = 2; Scroll = 0; if (T.anim) An[L"page"] = 1; }
static int aboutPage(int x0, int y, int w);
static Col litCol() { return T.glass ? C(0xFFEFF2F6) : C(0xFFFFF1DC); }
static Col darkCol() { return T.glass ? C(0xFF16181B) : C(0xFF171512); }
// Muestra en pequeño como queda la app con cada tema
static void themeTile(const wstring& k, int x, int y, int w, int h, bool gl, const wstring& name, const wstring& sub) {
    Item it; it.key = k; it.r = R(x, y, w, h + S(52)); it.click = [gl] { T.glass = gl; applyTheme(); applyGlass(); saveTheme(); }; Items.push_back(it); if (NoDraw) return; bool sel = T.glass == gl; float hv = hov(k), on = anim(k + L"=", sel ? 1.f : 0.f, 9), p = dip(anim(k + L"!", 0, 7)) * 3 * K; float X = x + p, Y = y + p, Wd = w - 2 * p, H = h - 2 * p;
    if (gl && !away(Y, H)) { sync(); rasterRR(CV, X, Y, Wd, H, 5 * K, 0xFF6A3B8F, 0xFF1F6F86, 1, 0); Col a = C(0xFFFF8A5C); dot(X + Wd * .80f, Y + H * .30f, H * .17f, a); Col v = C(0x9E0E1014); rrectf(X, Y, Wd, H, 5 * K, &v); } else { Col b = C(0xFF000000); rrectf(X, Y, Wd, H, 5 * K, &b); } Col ed = fade(fade(T.off, T.muted, hv), T.acc, on); rrectf(X, Y, Wd, H, 5 * K, nullptr, &ed, (1 + on) * K);
    Col l = gl ? C(0xFFEFF2F6) : C(0xFFFFF1DC), d = alpha(l, 90); float m = 12 * K, sw = (Wd - 2 * m - 16 * K) / 3; rrectf(X + m, Y + m, Wd * .22f, 4 * K, 2 * K, &l); rrectf(X + m + Wd * .28f, Y + m, Wd * .12f, 4 * K, 2 * K, &T.acc); const float lv[] = {.95f, .55f, .28f}; for (int i = 0; i < 3; i++) { Col c = alpha(l, (int)(255 * lv[i])); float sx = X + m + i * (sw + 8 * K); rrectf(sx, Y + m + 16 * K, sw, H * .40f, 2 * K, &c); rrectf(sx, Y + m + 24 * K + H * .40f, sw * .8f, 3 * K, 1.5f * K, &d); }
    text(name, R(x, y + h + S(7), w, S(24)), 15, fade(fade(T.muted, T.text, hv), T.text, on), 2); text(sub, R(x, y + h + S(29), w, S(20)), 12.5f, T.faint); ring(k, R(x, y, w, h), 5 * K);
}
static int appearance(int x0, int y, int w) {
    Body theme = [&](int x, int cy, int c) { cy = title(x, cy, c, TR(L"Tema")); int g = S(14), tw = (c - g) / 2, th = min(S(132), tw * 5 / 8); themeTile(L"tO", x, cy, tw, th, false, TR(L"Negro OLED"), TR(L"Fondo negro puro")); themeTile(L"tG", x + tw + g, cy, c - tw - g, th, true, TR(L"Cristal"), TR(L"Se ve tu fondo detrás")); cy += th + S(68);
        if (T.glass) { slider(L"see", x, cy, c, TR(L"Transparencia"), 0, 100, (float)T.see, I2(T.see), T.acc, [](float v) { T.see = (int)lroundf(v); applyTheme(); saveTheme(); }); cy += S(48); }
        text(TR(L"Color de los detalles"), R(x, cy, c, S(24)), 13.5f, T.muted); cy += S(30); std::vector<DWORD> cs; for (auto& a : ACCENTS) cs.push_back(a.first); return swatches(L"ac", x, cy, cs, T.accent, [](DWORD q) { T.accent = 0xFF000000 | q; applyTheme(); saveTheme(); }, x + c); };
    Body rest = [&](int x, int cy, int c) { cy = title(x, cy, c, TR(L"Texto y formas"));
        combo(L"lang", x, cy, c, TR(L"Idioma"), English ? L"English" : L"Español", [](RECT b) { int k = menu({{1, L"English"}, {0, L"Español"}}, English, below(b)); if (k >= 0) { setLang(k == 1); iset(L"App", L"idioma", k ? L"en" : L"es"); } }); cy += S(42);
        combo(L"size", x, cy, c, TR(L"Tamaño de todo"), I2(T.size) + L" %", [](RECT b) { std::vector<std::pair<int, wstring>> it; for (int s : {80, 90, 100, 110, 125, 150}) it.push_back({s, I2(s) + L" %"}); int k = menu(it, T.size, below(b)); if (k > 0) { T.size = k; saveTheme(); updateScale(); } }, nullptr, 150); cy += S(42);
        combo(L"wght", x, cy, c, TR(L"Grosor de la letra"), T.weight ? L"Normal" : TR(L"Fina"), [](RECT b) { int k = menu({{0, TR(L"Fina")}, {1, L"Normal"}}, T.weight, below(b)); if (k >= 0) { T.weight = k; saveTheme(); } }, nullptr, 150); cy += S(46);
        slider(L"rad", x, cy, c, TR(L"Esquinas redondas"), 0, 28, (float)T.radius, I2(T.radius), T.acc, [](float v) { T.radius = (int)lroundf(v); saveTheme(); }); cy += S(50);
        toggle(L"anim", x, cy, c, TR(L"Animaciones"), T.anim, [] { T.anim = !T.anim; saveTheme(); }, TR(L"Apágalas si prefieres que todo cambie de golpe.")); return cy + S(50); };
    return row(x0, y, w, {theme, rest});
}
static int general(int x0, int y, int w) {
    static bool as = autostart(); const int st = S(56);
    Body open = [&](int x, int cy, int c) { cy = title(x, cy, c, TR(L"Al abrir"));
        toggle(L"auto", x, cy, c, TR(L"Iniciar con Windows"), as, [] { setAuto(!as); as = autostart(); }, TR(L"Se abre sola al encender la PC, sin mostrar la ventana.")); cy += st;
        toggle(L"tray0", x, cy, c, TR(L"Abrir siempre minimizado"), StartMin, [] { StartMin = !StartMin; iset(L"App", L"minimizado", StartMin); }, TR(L"Queda junto al reloj aunque la abras tú.")); return cy + st; };
    Body close = [&](int x, int cy, int c) { cy = title(x, cy, c, TR(L"Al cerrar"));
        toggle(L"cls", x, cy, c, TR(L"Seguir junto al reloj"), ToTray, [] { ToTray = !ToTray; iset(L"App", L"bandeja", ToTray); }, TR(L"Hace falta para los atajos y el crosshair en pantalla.")); cy += st;
        toggle(L"eco", x, cy, c, TR(L"Gastar lo mínimo"), Eco, [] { Eco = !Eco; iset(L"App", L"eco", Eco); }, TR(L"Con la ventana cerrada, suelta memoria y casi no usa el procesador.")); return cy + st; };
    y = row(x0, y, w, {open, close}); bool wide = w >= S(760); int c = wide ? (w - S(56)) / 2 : w;
    y += box(x0, y, w, [&](int x, int cy, int) { cy = title(x, cy, c, TR(L"Avanzado")); toggle(L"exp", x, cy, c, TR(L"Mostrar funciones sin identificar"), ShowExp, [] { ShowExp = !ShowExp; iset(L"App", L"experimental", ShowExp); }, TR(L"Opciones que tu monitor trae y nadie explica. Mejor apagado.")); return cy + st; });
    text(TR(L"Las pestañas de arriba se pueden arrastrar. La primera es la que se abre."), R(x0, y + S(4), w, S(24)), 13.5f, T.muted); return y + S(40);
}
static int modesPage(int x0, int y, int w) {
    bool wide = w >= S(760); int g = S(28), cw = wide ? (w - 2 * g) / 3 : w, i = 0, y0 = y; y0 = para(TR(L"Un clic cambia todos tus monitores a la vez. Otro clic los deja como estaban."), x0, y + S(12), w, 14, T.muted) + S(14); int cy = y0; const wchar_t* why[] = {L"", TR(L"Tenue y cálida, para no cansar la vista."), TR(L"Cómodo para muchas horas."), TR(L"Fuerte, para cuartos con mucha luz.")};
    for (int n : {3, 2, 1}) { int x = wide ? x0 + i * (cw + g) : x0, yy = wide ? y0 : cy, ph = S(wide ? 176.f : 152.f); wstring k = L"ma" + I2(n); Item it; it.key = k; it.r = R(x, yy, cw, ph); it.click = [n] { setMode(ModeOn == n ? 0 : n); }; Items.push_back(it);
        if (!NoDraw) { bool on = ModeOn == n; float hv = hov(k), a = anim(k + L"=", on ? 1.f : 0.f, 7), p = dip(anim(k + L"!", 0, 7)) * 4 * K, lv = anim(k + L"l", .16f + .84f * std::clamp((MC[n].nits - 40) / 210.f, 0.f, 1.f), 12); Col bg = mix(darkCol(), litCol(), lv), warm = mix(bg, C(0xFFFF9F43), .30f * MC[n].warm / 100.f), ink = lv > .46f ? darkCol() : litCol(); if (hv > .01f) warm = mix(warm, litCol(), .08f * hv); rrectf(x + p, yy + p, cw - 2 * p, ph - 2 * p, 4 * K, &warm); if (a > .02f) rrectf(x - 5 * K * a, yy - 5 * K * a, cw + 10 * K * a, ph + 10 * K * a, 8 * K, nullptr, &T.acc, 2 * K * a);
            modeArt(n, x + S(38.f), yy + S(42.f), 19 * K, on, hv, ink); text(on ? TR(L"Activo") : TR(L"Activar"), R(x, yy + S(22), cw - S(20), S(26)), 14, ink, 1, 2); text(TR(MODE_NAME[n]), R(x + S(20), yy + ph - S(74), cw - S(40), S(38)), 27, ink, 2); text(I2(MC[n].nits) + L" nits", R(x + S(20), yy + ph - S(38), cw, S(22)), 14, ink, 1); ring(k, it.r, 5 * K); }
        yy += ph + S(12); yy = para(why[n], x, yy, cw, 13.5f, T.muted) + S(8); auto live = [n] { iset(L"Modos", wstring(MKEY[n]) + L"Nits", MC[n].nits); iset(L"Modos", wstring(MKEY[n]) + L"Calor", MC[n].warm); idel(modeSec(n)); if (ModeOn == n) setMode(n, true); };
        slider(L"mn" + I2(n), x, yy, cw, TR(L"Luz (nits aprox.)"), 40, 300, (float)MC[n].nits, I2(MC[n].nits), T.acc, [=](float v) { MC[n].nits = (int)lroundf(v); live(); }, nullptr, 84); yy += S(44); slider(L"mw" + I2(n), x, yy, cw, TR(L"Tono cálido"), 0, 100, (float)MC[n].warm, I2(MC[n].warm), C(0xFFFF9F43), [=](float v) { MC[n].warm = (int)lroundf(v); live(); }, nullptr, 84); cy = yy + S(wide ? 58.f : 64.f); i++; }
    int c = wide ? (w - S(56)) / 2 : w; toggle(L"an", x0, cy, c, TR(L"Noche automática"), AutoNight, [] { AutoNight = !AutoNight; iset(L"Modos", L"auto", AutoNight); NightWas = -1; autoNight(); }, TR(L"Pone el modo Noche sola, a la hora que elijas.")); cy += S(56);
    if (AutoNight) { auto hour = [&](const wchar_t* k, const wchar_t* n, int& v, const wchar_t* ik, int x) { int* pv = &v; combo(k, x, cy, (c - S(34)) / 2, n, I2(v) + L":00", [=](RECT b) { std::vector<std::pair<int, wstring>> it; for (int i = 0; i < 24; i++) it.push_back({i, I2(i) + L":00"}); int q = menu(it, *pv, below(b)); if (q >= 0) { *pv = q; iset(L"Modos", ik, q); NightWas = -1; autoNight(); } }, nullptr, 84); }; hour(L"h1", TR(L"Desde"), NightFrom, L"desde", x0); hour(L"h2", TR(L"Hasta"), NightTo, L"hasta", x0 + (c + S(34)) / 2); cy += S(48); } return cy + S(8);
}
static int keysPage(int x0, int y, int w) {
    y = para(TR(L"Funcionan aunque estés en un juego. Haz clic en uno y pulsa las teclas nuevas. Esc cancela y Supr lo quita."), x0, y + S(12), w, 14, T.muted) + S(14); bool wide = w >= S(760); int g = S(56), cw = wide ? (w - g) / 2 : w, n = HK_N + 1, half = (n + 1) / 2, i = 0; auto cell = [&](int k) { return POINT{wide ? x0 + (k / half) * (cw + g) : x0, y + (wide ? k % half : k) * S(48)}; };
    for (; i < HK_N; i++) { POINT p = cell(i); text(TR(HKs[i].name), R(p.x, p.y, cw - S(176), S(38)), 14, T.text); button(L"hk" + I2(i), R(p.x + cw - S(168), p.y, S(168), S(38)), Cap == i ? TR(L"Pulsa las teclas…") : comboText(HKs[i]), [i] { Cap = i; unhook(); }, Cap == i ? 2 : 5); }
    POINT p = cell(i); text(TR(L"Perfiles 1 a 9"), R(p.x, p.y, cw - S(176), S(38)), 14, T.text); text(L"Ctrl + Alt + F1 … F9", R(p.x + cw - S(190), p.y, S(190), S(38)), 13.5f, T.muted, false, 2); y += (wide ? half : n) * S(48) + S(18);
    slider(L"stp", x0, y, cw, TR(L"Cuánto cambia el brillo con cada toque"), 1, 20, (float)Step, I2(Step), T.acc, [](float v) { Step = (int)lroundf(v); iset(L"App", L"paso", Step); }); return y + S(52);
}
static int pageSettings(int x0, int y, int w) {
    y += S(8); const wchar_t* n[] = {TR(L"Acerca de"), TR(L"Apariencia"), L"General", TR(L"Modos"), TR(L"Atajos")}; const int ic[] = {I_INFO, I_PEN, I_GEAR, I_MOON, I_KEYS}; int x = x0; for (int i = 0; i < 5; i++) { int b = bw(n[i], true); flow(x, y, x0, x0 + w, b, 46); button(L"st" + I2(i), R(x, y, b, S(38)), n[i], [i] { goSet(i); }, STab == i ? 2 : 0, nullptr, true, ic[i]); x += b + S(10); } y += S(48);
    return STab == 0 ? aboutPage(x0, y, w) : STab == 1 ? appearance(x0, y, w) : STab == 2 ? general(x0, y, w) : STab == 3 ? modesPage(x0, y, w) : keysPage(x0, y, w);
}
// Registro: novedades de cada version y actividad de la app
static int pageLog(int x0, int y, int w) {
    y += S(8);
    const wchar_t* n[] = {TR(L"Novedades"), TR(L"Actividad")}; int x = x0; for (int i = 0; i < 2; i++) { int b = bw(n[i]); button(L"lg" + I2(i), R(x, y, b, S(38)), n[i], [i] { LogTab = i; Scroll = 0; }, LogTab == i ? 2 : 0); x += b + S(8); } { wstring s = TR(L"Reportar un problema"); button(L"rep1", R(x, y, bw(s), S(38)), s, [] { report(nullptr); }, 3); }
    if (LogTab == 1) { int b = bw(TR(L"Abrir archivo")); button(L"lgo", R(x0 + w - b, y, b, S(38)), TR(L"Abrir archivo"), [] { ShellExecuteW(W, L"open", LogPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }, 5); } y += S(52);
    if (LogTab == 1) return y + box(x0, y, w, [&](int a, int cy, int c) { if (Log.empty()) { text(TR(L"Sin actividad todavía."), R(a, cy, c, S(28)), 13.5f, T.muted); return cy + S(28); } for (size_t i = Log.size(); i-- > 0;) { text(Log[i].substr(0, 16), R(a, cy, S(124), S(26)), 13, T.faint); text(Log[i].substr(min((size_t)17, Log[i].size())), R(a + S(132), cy, c - S(132), S(26)), 13.5f, T.text); cy += S(27); } return cy; }) + S(14);
    static std::vector<wstring> lines; static bool inEn; if (inEn != English) { inEn = English; lines.clear(); } if (lines.empty()) { HRSRC r = FindResourceW(HI, MAKEINTRESOURCEW(English ? 111 : 110), RT_RCDATA); const char* p = (const char*)LockResource(LoadResource(HI, r)); int sz = (int)SizeofResource(HI, r), k = MultiByteToWideChar(CP_UTF8, 0, p, sz, nullptr, 0); wstring t(k, 0); MultiByteToWideChar(CP_UTF8, 0, p, sz, &t[0], k); wstring l; for (wchar_t ch : t + L"\n") if (ch == L'\n') { if (!l.empty()) lines.push_back(l); l.clear(); } else if (ch != L'\r') l += ch; }
    for (size_t i = 0; i < lines.size();) { if (lines[i].rfind(L"## ", 0)) { i++; continue; } size_t e = i + 1; while (e < lines.size() && lines[e].rfind(L"## ", 0)) e++;
        y += box(x0, y, w, [&](int a, int cy, int c) { wstring h = lines[i]; size_t q = h.find(L']'); wstring v = L"v" + h.substr(4, q - 4), d = h.substr(min(h.size(), q + 4)); text(v, R(a, cy, c, S(28)), 17, T.text, true); int vx = a + width(v, 17, true) + S(12); if (v == wstring(L"v") + VERSION) { int tw = width(TR(L"Instalada"), 12, true) + S(18); text(TR(L"Instalada"), R(vx, cy + S(4), tw, S(21)), 12, T.ink, true, 1); } text(d, R(a, cy, c, S(28)), 12.5f, T.faint, false, 2); cy += S(36);
            for (size_t k = i + 1; k < e; k++) { wstring l = lines[k].rfind(L"- ", 0) == 0 ? lines[k].substr(2) : lines[k]; dot(a + 5 * K, cy + 11 * K, 2.4f * K, T.acc); cy = para(l, a + S(18), cy, c - S(18), 14, T.text) + S(5); } return cy; }) + S(14); i = e; }
    return y;
}
static void saveOrder() { iset(L"App", L"orden", I2(Order[0]) + I2(Order[1]) + I2(Order[2])); }
static Item* byKey(const wstring& k);
static void pickLang(bool en) { setLang(en); iset(L"App", L"idioma", en ? L"en" : L"es"); AskLang = false; Tab = Order[0]; Scroll = 0; if (T.anim) An[L"page"] = 1; redraw(); }
static void winButtons(int w) {
    button(L"close", R(w - S(14) - S(36), S(13), S(36), S(34)), L"", [] { SendMessageW(W, WM_CLOSE, 0, 0); }, 3, nullptr, false); button(L"min", R(w - S(14) - S(76), S(13), S(36), S(34)), L"", [] { ShowWindow(W, SW_MINIMIZE); }, 3, nullptr, false);
    float cx = w - 32 * K, cy = 30 * K, a = 5 * K, p = 1.6f * K; line(cx - a, cy - a, cx + a, cy + a, T.muted, p); line(cx - a, cy + a, cx + a, cy - a, T.muted, p); cx -= 40 * K; line(cx - a, cy, cx + a, cy, T.muted, p);
}
static void welcome(int w, int h) {
    int y = max(S(56), (h - S(310)) / 2), ic = S(96);
    if (AppIco) { gp::Bitmap q(AppIco); auto gg = gdi(); auto old = gg->GetInterpolationMode(); gg->SetInterpolationMode(gp::InterpolationModeHighQualityBicubic); gg->DrawImage(&q, (w - ic) / 2, y, ic, ic); gg->SetInterpolationMode(old); } y += ic + S(16);
    text(APP, R(0, y, w, S(34)), 24, T.text, true, 1); y += S(38); text(L"Choose your language · Elige tu idioma", R(0, y, w, S(26)), 14.5f, T.muted, false, 1); y += S(44);
    float px = w > S(560) ? 46.f : 32.f; const wchar_t *n[] = {L"English", L"Español"}, *go[] = {L"Start", L"Empezar"}; int g = S(76), wa = width(n[0], px, 2), wb = width(n[1], px, 2), x = (w - wa - wb - g) / 2;      // dos palabras grandes que se encienden
    for (int i = 0; i < 2; i++) { int X0 = i ? x + wa + g : x, W0 = i ? wb : wa; Item it; it.key = i ? L"lang0" : L"lang1"; it.r = R(X0 - S(14), y, W0 + S(28), S(94)); it.scrolls = false; it.click = [i] { pickLang(!i); }; Items.push_back(it); if (NoDraw) continue; float hv = hov(it.key), p = dip(anim(it.key + L"!", 0, 7)); text(n[i], R(X0, y, W0 + S(6), S(58)), px * (1 - .05f * p), fade(fade(T.muted, T.text, .25f), T.text, hv), 2); rrectf((float)X0, y + 61 * K, 22 * K + (W0 - 22 * K) * hv, 4 * K, 2 * K, &T.acc);
        text(go[i], R(X0, y + S(70), W0, S(22)), 14, fade(T.faint, T.text, hv), 1); float cx = X0 + width(go[i], 14, 1) + (10 + 5 * hv) * K, cy = y + 82 * K, a = 3.8f * K; line(cx - a / 2, cy - a, cx + a / 2, cy, T.acc, 2 * K); line(cx + a / 2, cy, cx - a / 2, cy + a, T.acc, 2 * K); ring(it.key, it.r, 4 * K); }
    y += S(118);
    text(L"You can change it later in Settings · Puedes cambiarlo en Ajustes", R(0, y, w, S(22)), 12.5f, T.faint, false, 1);
}
static void tray(DWORD op, const wchar_t* info = nullptr) { NOTIFYICONDATAW n{}; n.cbSize = sizeof n; n.hWnd = W; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; n.uCallbackMessage = WM_TRAY; n.hIcon = (HICON)LoadImageW(HI, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED); lstrcpynW(n.szTip, APP, 64); if (info) { n.uFlags |= NIF_INFO; lstrcpynW(n.szInfo, info, 256); lstrcpynW(n.szInfoTitle, APP, 64); } Shell_NotifyIconW(op, &n); }
// ---------- version nueva: aviso en la esquina y ventana encima ----------
static int UpLast = 0; static wstring UpWhen;      // ultima busqueda: 1 al dia, 2 sin conexion
static std::vector<uint32_t> UpBack, UpBlur;      // lo que habia detras y su copia desenfocada: mientras el aviso esta abierto no se vuelve a pintar el resto
static std::string myVer() { std::string o; for (const wchar_t* c = VERSION; *c; c++) o += (char)*c; return o; }
static wstring upVer() { return act::wide(act::shortVer(Up.tag)); }
static wstring sizeText(int b) { wchar_t t[32]; if (b < 1000000) swprintf(t, 32, L"%d KB", b / 1000); else { swprintf(t, 32, L"%d%c%d MB", b / 1000000, English ? L'.' : L',', b / 100000 % 10); } return t; }
static void openUp() { if (UpOpen || AskLang) return; UpOpen = true; UpScroll = 0; UpBack.clear(); if (T.anim) { An[L"upT"] = 0; An[L"upM"] = .35f; An[L"upL"] = 0; } redraw(); }
static void closeUp() { UpOpen = false; if (Up.st == act::HAVE) iset(L"App", L"luego", act::wide(Up.tag)); redraw(); }
static void checkUp(bool manual) { if (Up.st == act::CHECK || Up.st == act::DOWN || Up.st == act::READY) { if (manual && Up.st != act::CHECK) openUp(); return; } if (manual) say(TR(L"Buscando una versión nueva…")); UpAsk = manual; Up = {}; Up.st = act::CHECK; act::check(W, WM_UPD, myVer(), English, manual); redraw(); }
static void startUp() { if (Up.url.empty()) return checkUp(true); Up.st = act::DOWN; Up.got = 0; act::download(W, WM_UPD, Up); redraw(); }
static void upPage() { ShellExecuteW(W, L"open", L"https://github.com/kconken16/MoniQuick/releases", nullptr, nullptr, SW_SHOWNORMAL); }
// Cambia el .exe, abre el nuevo y sale. El nuevo espera a que este termine
static void finishUp() {
    KillTimer(W, TM_UPGO); if (Up.st != act::READY) return; wstring p = act::self(); if (!act::swap()) { Up.st = act::ERR; Up.err = act::E_WRITE; redraw(); return; } bool vis = IsWindowVisible(W); if (!act::launch(p, wstring(L"--updated") + (vis ? L"" : L" --tray"))) { act::undo(p); Up.st = act::ERR; Up.err = act::E_WRITE; redraw(); return; }
    note(TR(L"Actualizando a ") + upVer()); Quit = true; DestroyWindow(W);
}
static void onUpd(act::Msg* m) {
    int was = Up.st; if (m->st == act::DOWN && was != act::DOWN) return; if (was == act::CHECK) { UpLast = m->st == act::ERR ? 2 : 1; SYSTEMTIME t; GetLocalTime(&t); wchar_t z[16]; swprintf(z, 16, L"%d:%02d", t.wHour, t.wMinute); UpWhen = z; if (T.anim && m->manual && m->st == act::LATEST) An[L"abM"] = .72f; } Up = *m; wstring tag = act::wide(Up.tag);
    if (Up.st == act::HAVE) { if (was != act::HAVE) note(TR(L"Hay una versión nueva: ") + upVer()); bool vis = IsWindowVisible(W) && !IsIconic(W);
        if (UpSelf && !UpAsk && !XOn) { if (vis) openUp(); startUp(); } else if (UpAsk || (vis && iget(L"App", L"luego") != tag)) openUp(); else if (!vis && iget(L"App", L"avisada") != tag) { iset(L"App", L"avisada", tag); tray(NIM_MODIFY, (TR(L"Hay una versión nueva: ") + upVer() + TR(L". Abre la app para actualizar.")).c_str()); } }
    else if (Up.st == act::READY) { if (UpOpen || !IsWindowVisible(W)) SetTimer(W, TM_UPGO, UpOpen ? 1500 : 50, nullptr); }
    else if (Up.st == act::LATEST) { if (m->manual) say(TR(L"Ya tienes la última versión.")); }
    else if (Up.st == act::ERR) { note(Up.url.empty() ? TR(L"No se pudo buscar versiones nuevas") : TR(L"No se pudo actualizar")); if (Up.url.empty()) { if (m->manual) say(TR(L"No se pudo conectar con GitHub. Revisa tu internet."), true); Up = {}; } }
    redraw();
}
// Copia lo pintado, desenfocada y oscurecida
static void blurBack(int w, int h) {
    sync(); G->Flush(gp::FlushIntentionSync); const uint32_t* s = (const uint32_t*)CV.bits; UpBack.assign(s, s + (size_t)w * h); UpBlur.resize(UpBack.size()); const int q = 8; int a = (w + q - 1) / q, b = (h + q - 1) / q; std::vector<float> m((size_t)a * b * 4), n(m.size());
    for (int j = 0; j < b; j++) for (int i = 0; i < a; i++) { int c[4] = {}, k = 0; for (int y = j * q; y < min(h, j * q + q); y += 2) for (int x = i * q; x < min(w, i * q + q); x += 2, k++) { uint32_t v = s[(size_t)y * w + x]; for (int z = 0; z < 4; z++) c[z] += v >> (8 * z) & 255; } for (int z = 0; z < 4; z++) m[((size_t)j * a + i) * 4 + z] = (float)c[z] / k; }
    for (int pass = 0; pass < 4; pass++) { bool hz = pass % 2 == 0; for (int j = 0; j < b; j++) for (int i = 0; i < a; i++) for (int z = 0; z < 4; z++) { float t = 0; for (int d = -2; d < 3; d++) { int x = hz ? std::clamp(i + d, 0, a - 1) : i, y = hz ? j : std::clamp(j + d, 0, b - 1); t += m[((size_t)y * a + x) * 4 + z]; } n[((size_t)j * a + i) * 4 + z] = t / 5; } m.swap(n); }
    const float dim = .58f; for (int y = 0; y < h; y++) { float v = std::clamp((y + .5f) / q - .5f, 0.f, b - 1.f); int j = min((int)v, max(0, b - 2)); v -= j; int j2 = min(j + 1, b - 1); for (int x = 0; x < w; x++) { float u = std::clamp((x + .5f) / q - .5f, 0.f, a - 1.f); int i = min((int)u, max(0, a - 2)); u -= i; int i2 = min(i + 1, a - 1); const float *p = &m[((size_t)j * a + i) * 4], *p2 = &m[((size_t)j * a + i2) * 4], *r = &m[((size_t)j2 * a + i) * 4], *r2 = &m[((size_t)j2 * a + i2) * 4]; uint32_t o = 0;
            for (int z = 0; z < 4; z++) { float g = (p[z] * (1 - u) + p2[z] * u) * (1 - v) + (r[z] * (1 - u) + r2[z] * u) * v; g *= dim; if (z == 3) g += 255 * (1 - dim); o |= (uint32_t)min(255.f, g + .5f) << (8 * z); } UpBlur[(size_t)y * w + x] = o; } }
}
// Paisaje de noche con el color elegido: cielo, sol y tres filas de cerros. lv 0..1: el sol sale y aclara. ph mueve los cerros
static void scene(float x, float y, float w, float h, float rad, float sx, float sy, float sr, float lv, float ph) {
    if (away(y, h)) return; sync(); auto rgb = [](Col a, Col b, float t, float* o) { o[0] = a.GetB() + (b.GetB() - a.GetB()) * t; o[1] = a.GetG() + (b.GetG() - a.GetG()) * t; o[2] = a.GetR() + (b.GetR() - a.GetR()) * t; }; Col bk = C(0xFF0B090A); float k = .40f + .60f * lv, s0[3], s1[3], hl[3][3], sn[3], gl[3]; rgb(bk, T.acc, .06f, s0); rgb(bk, T.acc, .40f * k, s1); rgb(bk, T.acc, .27f * k, hl[0]); rgb(bk, T.acc, .17f * k, hl[1]); rgb(bk, T.acc, .08f, hl[2]); rgb(T.acc, C(0xFFFFE3B8), .34f, sn); rgb(bk, T.acc, .85f, gl);
    static const uint8_t bay[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; int x0 = max(CV.cl, (int)floorf(x)), x1 = min(CV.cr, (int)ceilf(x + w)), y0 = max(CV.ct, (int)floorf(y)), y1 = min(CV.cb, (int)ceilf(y + h)); float R1 = sr * 3.2f;
    for (int i = x0; i < x1; i++) { float px = i + .5f, u = (px - x) / K, e = max(max(x + rad - px, px - (x + w - rad)), 0.f), in = rad - sqrtf(max(0.f, rad * rad - e * e)), side = std::clamp(min(px - x, x + w - px) + .5f, 0.f, 1.f), tp[3];
        tp[0] = y + h * (.60f + .055f * sinf(u / 74 + 1.1f + ph * .10f) + .030f * sinf(u / 31 + ph * .16f)); tp[1] = y + h * (.70f + .050f * sinf(u / 93 + 3.4f + ph * .26f) + .022f * sinf(u / 37 + 2 + ph * .34f)); tp[2] = y + h * (.80f + .034f * sinf(u / 118 + 5.2f + ph * .52f) + .012f * sinf(u / 45 + 1 + ph * .60f));
        for (int j = y0; j < y1; j++) { float py = j + .5f, m = side * std::clamp(min(py - (y + in), y + h - in - py) + .5f, 0.f, 1.f); if (m <= 0) continue; float c[3], t = std::clamp((py - y) / (h * .68f), 0.f, 1.f); t *= t * (1.6f - .6f * t); for (int z = 0; z < 3; z++) c[z] = s0[z] + (s1[z] - s0[z]) * t;
            float dx = px - sx, dy = py - sy, d2 = dx * dx + dy * dy; if (d2 < R1 * R1) { float d = sqrtf(d2), g = 1 - d / R1, q = std::clamp(sr - d + .5f, 0.f, 1.f); g = .42f * g * g * (.35f + .65f * lv); for (int z = 0; z < 3; z++) { c[z] += (gl[z] - c[z]) * g; c[z] += (sn[z] - c[z]) * q; } }
            for (int l = 0; l < 3; l++) { float q = std::clamp(py - tp[l] + .5f, 0.f, 1.f); if (q > 0) for (int z = 0; z < 3; z++) c[z] += (hl[l][z] - c[z]) * q; } float n = (bay[(j & 3) * 4 + (i & 3)] + .5f) / 16; uint8_t* d = CV.bits + ((size_t)j * CV.w + i) * 4; for (int z = 0; z < 3; z++) d[z] = (uint8_t)std::clamp(d[z] * (1 - m) + c[z] * m + n, 0.f, 255.f); d[3] = (uint8_t)std::clamp(d[3] * (1 - m) + 255 * m + .5f, 0.f, 255.f); } }
}
static void mascot(float cx, float cy, float sz) {
    static gp::Bitmap* b; if (!b) { b = new gp::Bitmap(256, 256, PixelFormat32bppPARGB); HRSRC gr = FindResourceW(HI, MAKEINTRESOURCEW(1), (LPCWSTR)RT_GROUP_ICON); BYTE* gd = gr ? (BYTE*)LockResource(LoadResource(HI, gr)) : nullptr; int id = gd ? LookupIconIdFromDirectoryEx(gd, TRUE, 256, 256, LR_DEFAULTCOLOR) : 0; HRSRC r = id ? FindResourceW(HI, MAKEINTRESOURCEW(id), (LPCWSTR)RT_ICON) : nullptr;      // el PNG de 256 del icono, con su borde suave
        if (r) { DWORD n = SizeofResource(HI, r); HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, n); memcpy(GlobalLock(m), LockResource(LoadResource(HI, r)), n); GlobalUnlock(m); IStream* st = nullptr; if (CreateStreamOnHGlobal(m, TRUE, &st) == S_OK) { { gp::Bitmap t(st); gp::Graphics q(b); q.DrawImage(&t, 0, 0, 256, 256); } st->Release(); } } }
    auto g = gdi(); auto old = g->GetInterpolationMode(); g->SetInterpolationMode(gp::InterpolationModeHighQualityBicubic); g->DrawImage(b, gp::RectF(cx - sz / 2, cy - sz / 2, sz, sz)); g->SetInterpolationMode(old);
}
// Portada de Ajustes: la gata, la version y las actualizaciones
static int aboutPage(int x0, int y, int w) {
    y += S(12); bool wide = w >= S(700); int ph = S(wide ? 290.f : 330.f); Item it; it.key = L"abp"; it.r = R(x0, y, w, ph); it.click = [] { if (T.anim) An[L"abM"] = .72f; }; Items.push_back(it); wstring v = VERSION, num = v.substr(0, v.find(L'-')), tag = v.size() > num.size() ? v.substr(num.size() + 1) : L"";
    if (!NoDraw) { Col lit = litCol(), soft = mix(T.acc, lit, .78f); float hv = hov(L"abp"), pop = spring(L"abM", 1), sz = (wide ? 176 : 138) * K, cx = wide ? x0 + 180 * K : x0 + w / 2.f, cy = y + (wide ? .45f * ph : 96 * K); scene((float)x0, (float)y, (float)w, (float)ph, max(5.f, T.radius * .7f) * K, cx, cy - 4 * K * hv, sz * (.63f + .02f * hv), 1, 1.4f); if (!away((float)y, (float)ph)) mascot(cx, cy - 5 * K * hv, sz * pop);
        int tx = wide ? x0 + S(350) : x0, tw = wide ? x0 + w - tx - S(20) : w, al = wide ? 0 : 1, ty = y + S(wide ? 62.f : 184.f); text(APP, R(tx, ty, tw, S(60)), wide ? 50.f : 38.f, lit, 2, al); ty += S(wide ? 62.f : 50.f); text(TR(L"Tu crosshair y todos tus monitores, en un solo programa."), R(tx, ty, tw, S(24)), wide ? 15.5f : 13.5f, soft, 0, al); ty += S(wide ? 42.f : 32.f); wstring vs = num + (tag.empty() ? L"" : L" " + tag); text(vs, R(tx, ty, tw, S(36)), wide ? 25.f : 21.f, lit, 2, al); }
    int g = S(56), x = x0, c = wide ? (w - g) / 2 : w, cy = y + ph + S(26), y1 = cy;
    // Estado de la version y que se puede hacer ahora
    bool have = Up.st == act::HAVE || Up.st == act::READY || Up.st == act::ERR, dn = Up.st == act::DOWN, ck = Up.st == act::CHECK; Col st = have || dn ? T.acc : ck ? T.faint : UpLast == 1 ? C(0xFF3DDC97) : UpLast == 2 ? T.warn : T.faint;
    wstring a = have ? TR(L"Hay una versión nueva: ") + upVer() : dn ? wstring(TR(L"Descargando…")) : ck ? TR(L"Buscando una versión nueva…") : UpLast == 1 ? TR(L"Tienes la última versión") : UpLast == 2 ? TR(L"No se pudo conectar con GitHub") : TR(L"Todavía no se ha buscado"), b = ck || dn || have || UpWhen.empty() ? L"" : TR(L"Última búsqueda: ") + UpWhen;
    dot(x + 6 * K, cy + 13 * K, 5 * K, st); text(a, R(x + S(24), cy, c - S(24), S(26)), 17, T.text, 2); cy += S(28); if (!b.empty()) { text(b, R(x + S(24), cy, c - S(24), S(20)), 12.5f, T.faint); cy += S(22); } cy += S(8); const wchar_t* go = have ? TR(L"Actualizar ahora") : dn ? TR(L"Ver descarga") : TR(L"Buscar actualización"); BtnPx = 15; int gw = width(go, BtnPx + 2.5f, 2) + S(32); if (!ck) button(L"upn", R(x, cy, gw, S(40)), go, [] { if (Up.st == act::HAVE || Up.st == act::DOWN || Up.st == act::READY || Up.st == act::ERR) openUp(); else checkUp(true); }, 1); BtnPx = 13.5f; cy += S(56); int left = cy; if (wide) { x = x0 + c + g; cy = y1 - S(6); }
    toggle(L"upa", x, cy, c, TR(L"Buscar actualizaciones sola"), UpAuto, [] { UpAuto = !UpAuto; iset(L"App", L"buscar", UpAuto); if (UpAuto) checkUp(false); }, TR(L"Al abrir y cada 6 horas. Solo consulta GitHub, no envía datos tuyos.")); cy += S(56);
    if (UpAuto) { toggle(L"ups", x, cy, c, TR(L"Instalarlas sin preguntar"), UpSelf, [] { UpSelf = !UpSelf; iset(L"App", L"actualizar", UpSelf); }, TR(L"Al abrir la app. Espera si el crosshair está activado.")); cy += S(56); } cy = max(cy, left) + S(14);
    static auto web = [](const wchar_t* u) { ShellExecuteW(W, L"open", u, nullptr, nullptr, SW_SHOWNORMAL); }; auto log = [](int t) { LogTab = t; Tab = 3; Scroll = 0; if (T.anim) An[L"page"] = 1; }; std::vector<std::pair<const wchar_t*, std::function<void()>>> ls{{TR(L"Novedades"), [=] { log(0); }}, {TR(L"Actividad"), [=] { log(1); }}, {TR(L"Reportar un problema"), [] { report(nullptr); }}, {L"GitHub", [] { web(L"https://github.com/kconken16/MoniQuick"); }}, {TR(L"Invítame un café"), [] { web(L"https://ko-fi.com/keconken"); }}};
    int lx = x0; for (size_t i = 0; i < ls.size(); i++) { int lw = width(ls[i].first, 13.5f, 1) + S(4); flow(lx, cy, x0, x0 + w, lw, 42); button(L"abl" + I2((int)i), R(lx, cy, lw, S(34)), ls[i].first, ls[i].second, 5); lx += lw + S(28); } cy += S(46); text(TR(L"Gratis. Hecho por kconken16 con ayuda de Claude."), R(x0, cy, w, S(22)), 12.5f, T.faint); return cy + S(34);
}
static void updateCard(int w, int h) {
    float t = std::clamp(An.count(L"upT") ? An[L"upT"] : 1.f, 0.f, 1.f), so = 1 - (1 - t) * (1 - t); bool wide = w >= S(660); int top = S(62), cw = min(w - 2 * S(20), S(wide ? 780.f : 440.f)), ch = min(h - top - S(24), S(wide ? 430.f : 540.f)), x = (w - cw) / 2, y = top + (h - top - S(12) - ch) / 2 + (int)((1 - so) * 44 * K);
    Item bk; bk.key = L"upbk"; bk.r = R(0, top, w, h - top); bk.scrolls = false; bk.click = closeUp; Items.push_back(bk); Item cd; cd.key = L"upcd"; cd.r = R(x, y, cw, ch); cd.scrolls = false; cd.click = [] {}; cd.wheel = [](int d) { UpScroll = std::clamp(UpScroll - d * S(54), 0, UpMax); }; Items.push_back(cd);
    float rad = max(6.f, T.radius * 1.f) * K; Col edge = C(0x2EFFFFFF), lit = litCol(), soft = mix(T.acc, lit, .78f); for (int i = 6; i > 0; i--) { Col sh = C(0x0E000000); rrectf(x - i * 5 * K, y - i * 3 * K, cw + i * 10 * K, ch + i * 9 * K, rad + i * 5 * K, &sh); } 
    // El sol esta arriba cuando hay version, se pone al empezar a bajar y sale con lo descargado
    int g = S(14), pw = wide ? S(296) : cw - 2 * g, ph = wide ? ch - 2 * g : min(S(210), ch * 2 / 5); float X = (float)x + g, Y = (float)y + g, goal = Up.st == act::DOWN ? (Up.total ? min(1.f, (float)Up.got / Up.total) : 0.f) : Up.st == act::ERR ? 0.f : 1.f, lv = anim(L"upL", goal, Up.st == act::DOWN ? 7.f : 4.f), fl = anim(L"upF", Up.st == act::DOWN ? 1.f : 0.f, 6);
    if (T.anim && fl > .01f) { UpPh += Dt * 2.6f * fl; Moving = true; } float pop = spring(L"upM", 1), sz = min(ph * .50f, 178 * K), cx = X + pw / 2.f, cy = Y + ph * (wide ? .40f : .37f), sr = sz * .62f, sy = cy + ((wide ? y + ch * .62f : Y + ph * .62f) + sr * 1.15f - cy) * (1 - lv);
    scene((float)x, (float)y, (float)cw, (float)ch, rad, cx, sy, sr, lv, UpPh); rrectf((float)x, (float)y, (float)cw, (float)ch, rad, nullptr, &edge, max(1.f, K)); mascot(cx, cy - fabsf(sinf(UpPh * 1.6f)) * 7 * K * fl, sz * pop);
    { bool dn = Up.st == act::DOWN; wstring s = dn ? I2((int)lroundf(lv * 100)) + L" %" : Up.st == act::ERR ? L"" : upVer(); float px = wide ? 56.f : 38.f; RECT r = R((int)X, (int)(Y + ph - (wide ? 112 : 66) * K), pw, S(wide ? 72.f : 48.f)); text(s, r, px, lit, 2, 1); if (!dn && Up.tag.find("beta") != std::string::npos && Up.st != act::ERR) text(L"beta", R(r.left, r.bottom - S(wide ? 6.f : 8.f), pw, S(20)), 14, soft, 1, 1); }
    // Texto y novedades
    int tx = wide ? x + g + pw + S(30) : x + S(24), tw = x + cw - S(26) - tx, ty = wide ? y + S(30) : y + g + ph + S(16), by = y + ch - S(60); const wchar_t* hd = Up.st == act::DOWN ? TR(L"Descargando…") : Up.st == act::READY ? TR(L"Lista para usar") : Up.st == act::ERR ? TR(L"No se pudo actualizar") : TR(L"Hay una versión nueva");
    text(hd, R(tx, ty, tw, S(38)), wide ? 27.f : 23.f, lit, 2); ty += S(wide ? 40.f : 34.f); wstring have = VERSION; have = have.substr(0, have.find(L'-')); text(Up.st == act::DOWN ? sizeText(Up.got) + TR(L" de ") + sizeText(Up.total) : TR(L"Tienes la ") + have + (Up.total ? L"  ·  " + sizeText(Up.total) : L""), R(tx, ty, tw, S(24)), 14, soft); ty += S(36);
    if (Up.st == act::ERR) para(Up.err == act::E_WRITE ? TR(L"Windows no deja escribir en la carpeta donde está el programa. Muévelo al Escritorio o a Documentos, o descárgalo de GitHub.") : Up.err == act::E_BAD ? TR(L"El archivo que llegó no es igual al publicado, así que se borró. Tu versión sigue intacta.") : TR(L"Se cortó la conexión con GitHub. Tu versión sigue intacta."), tx, ty, tw, 14.5f, lit);
    else { int c0 = CV.ct, c1 = CV.cb, vh = by - S(10) - ty, q = ty - UpScroll; CV.ct = max(c0, ty); CV.cb = max(CV.ct, by - S(10)); std::vector<wstring> ls; { wstring l; for (wchar_t c : act::wide(Up.notes) + L"\n") if (c == L'\n') { if (!l.empty()) ls.push_back(l); l.clear(); } else l += c; } int heads = 0; for (auto& l : ls) heads += l.rfind(L"## ", 0) == 0;
        if (ls.empty()) q = para(TR(L"Las novedades están en GitHub."), tx, q, tw, 14, soft); for (auto& l : ls) { if (l.rfind(L"## ", 0) == 0) { if (heads > 1) { size_t e = l.find(L']'); text(l.substr(4, e == wstring::npos ? 12 : e - 4), R(tx, q, tw, S(26)), 13.5f, soft, 2); q += S(28); } continue; } dot(tx + 4 * K, q + 10.5f * K, 2.4f * K, soft); q = para(l.rfind(L"- ", 0) == 0 ? l.substr(2) : l, tx + S(18), q, tw - S(26), 14, lit) + S(6); }
        UpMax = max(0, q + UpScroll - ty - vh); if (UpScroll > UpMax) UpScroll = UpMax; CV.ct = c0; CV.cb = c1; if (UpMax > 0) { int bh = max(S(26), vh * vh / (vh + UpMax)); rrect(R(x + cw - S(14), ty + (vh - bh) * UpScroll / UpMax, S(4), bh), (float)S(2), &edge); } }
    BtnPx = wide ? 17.f : 15.f; const wchar_t *go = Up.st == act::ERR ? TR(L"Reintentar") : Up.st == act::READY ? TR(L"Reiniciar ahora") : TR(L"Actualizar ahora"), *no = Up.st == act::DOWN ? TR(L"Seguir en segundo plano") : Up.st == act::ERR ? TR(L"Abrir GitHub") : TR(L"Más tarde"); bool main = Up.st != act::DOWN;
    if (main) button(L"upgo", R(tx, by, width(go, BtnPx + 2.5f, 2) + S(30), S(42)), go, [] { if (Up.st == act::READY) finishUp(); else startUp(); }, 1, nullptr, false); BtnPx = 13.5f; int nw = width(no, 13.5f, 0) + S(6); button(L"upno", R(main ? x + cw - S(26) - nw : tx, by, nw, S(42)), no, [] { if (Up.st == act::ERR) upPage(); KillTimer(W, TM_UPGO); closeUp(); }, 3, nullptr, false);
}
// Aviso junto a los botones de la ventana. left: donde terminan las pestañas
static void updateChip(int w, int left) {
    if (Up.st != act::HAVE && Up.st != act::DOWN && Up.st != act::READY && !(Up.st == act::ERR && !Up.url.empty())) return; const wchar_t* s = Up.st == act::READY ? TR(L"Reiniciar") : TR(L"Actualizar"); wstring sub = Up.st == act::DOWN ? I2(Up.total ? (int)(100.f * Up.got / Up.total) : 0) + L" %" : upVer(); int full = S(40) + width(s, 14.5f, 2) + S(8), end = w - S(100); bool lab = end - full > left + S(8); int cw = lab ? full : S(38), x = end - cw; if (x < left) return;
    Item i; i.key = L"upchip"; i.r = R(x, S(9), cw, S(44)); i.scrolls = false; i.click = openUp; Items.push_back(i); float in = spring(L"upC", 1), hv = hov(i.key), cx = x + 18 * K, cy = 31 * K, Q = 13 * K * in, a = 4.4f * K, d = 2 * K * hv; Col on = Up.st == act::ERR ? T.warn : T.acc, bg = alpha(on, (int)(48 + 40 * hv)); dot(cx, cy, Q + 3 * K * hv, bg); sync(); float f = Up.st == act::DOWN ? anim(L"upR", Up.total ? (float)Up.got / Up.total : 0.f, 8) : 1.f; if (f > .01f) rasterArc(CV, cx, cy, Q, 2.2f * K, 0, 6.2831853f * f, on.GetValue());
    line(cx, cy - 5.5f * K + d, cx, cy + 5 * K + d, T.text, 2 * K); line(cx - a, cy + .8f * K + d, cx, cy + 5.2f * K + d, T.text, 2 * K); line(cx + a, cy + .8f * K + d, cx, cy + 5.2f * K + d, T.text, 2 * K); if (lab) { text(s, R(x + S(40), S(11), cw, S(22)), 14.5f, T.text, 2); text(sub, R(x + S(40), S(32), cw, S(18)), 12, fade(T.faint, on, .5f + .5f * hv), 1); } ring(i.key, i.r, 4 * K);
}
static void paint(gp::Graphics& g, int w, int h) {
    static LARGE_INTEGER fq, last; if (!fq.QuadPart) QueryPerformanceFrequency(&fq); LARGE_INTEGER now; QueryPerformanceCounter(&now); Dt = Moving ? min(.05f, (float)(now.QuadPart - last.QuadPart) / fq.QuadPart) : .016f; last = now; Moving = false;
    G = &g; NoDraw = false; Items.clear(); g.SetSmoothingMode(gp::SmoothingModeAntiAlias); g.SetPixelOffsetMode(gp::PixelOffsetModeHalf); { int al = T.bg.GetA(); uint32_t px = ((uint32_t)al << 24) | ((T.bg.GetR() * al / 255) << 16) | ((T.bg.GetG() * al / 255) << 8) | (T.bg.GetB() * al / 255); std::fill_n((uint32_t*)CV.bits, (size_t)w * h, px); }
    if (AskLang) { CV.cl = 0; CV.cr = w; CV.ct = 0; CV.cb = h; Clip = {0, 0, w, h}; ContentH = 0; welcome(w, h); winButtons(w); if (Moving) SetTimer(W, TM_ANIM, 30, nullptr); else KillTimer(W, TM_ANIM); return; }
    // Con el aviso de version encima solo se pinta el aviso sobre la copia de lo que habia
    float ut = An.count(L"upT") || UpOpen ? anim(L"upT", UpOpen ? 1.f : 0.f, UpOpen ? 9.f : 14.f) : 0.f; bool over = UpOpen || ut > .01f; if (!over && !UpBack.empty()) { UpBack = {}; UpBlur = {}; }
    auto modal = [&] { size_t n = (size_t)w * h; Items.clear(); Clip = {0, 0, w, h}; g.ResetClip(); CV.cl = CV.ct = 0; CV.cr = w; CV.cb = h; memcpy(CV.bits, UpBlur.data(), n * 4); updateCard(w, h); winButtons(w); sync(); g.Flush(gp::FlushIntentionSync); if (!UpOpen) Items.clear();
        if (ut < 1) { uint8_t* d = CV.bits; const uint8_t* s = (const uint8_t*)UpBack.data(); int a = (int)(ut * 256); for (size_t i = 0; i < n * 4; i++) d[i] = (uint8_t)((d[i] * a + s[i] * (256 - a)) >> 8); } if (Moving) SetTimer(W, TM_ANIM, 30, nullptr); else KillTimer(W, TM_ANIM); };
    if (over && UpBack.size() == (size_t)w * h) { modal(); return; }
    int top = S(62), foot = S(32), m = S(28); Clip = {0, top, w, h - foot}; g.SetClip(gp::Rect(0, top, w, max(1, h - foot - top))); CV.cl = 0; CV.cr = w; CV.ct = top; CV.cb = h - foot;
    int slide = (int)(anim(L"page", 0, 11) * 34 * K), y = top - Scroll + slide; int end = Tab == 0 ? pageMonitors(m, y, w - 2 * m) : Tab == 1 ? pageCross(m, y, w - 2 * m) : Tab == 2 ? pageSettings(m, y, w - 2 * m) : pageLog(m, y, w - 2 * m); ContentH = end - slide + Scroll - top;
    int view = h - foot - top, mx = max(0, ContentH - view); if (Scroll > mx) { Scroll = mx; redraw(); }
    if (mx > 0) { int bh = max(S(30), view * view / ContentH), by = top + (view - bh) * Scroll / mx; rrect(R(w - S(9), by, S(5), bh), (float)S(3), &T.off); }
    g.ResetClip(); CV.ct = 0; CV.cb = h; int x = m; const wchar_t* tabs[] = {TR(L"Monitores"), L"Crosshair", TR(L"Ajustes")}; const int ti[] = {I_SCREEN, I_CROSS, I_GEAR};
    if (AppIco) { static gp::Bitmap* ico; static int sz; if (!ico || sz != S(34)) { delete ico; sz = S(34); ico = new gp::Bitmap(sz, sz, PixelFormat32bppPARGB); gp::Bitmap b(AppIco); gp::Graphics q(ico); q.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic); q.DrawImage(&b, 0, 0, sz, sz); } gdi()->DrawImage(ico, x, S(13), sz, sz); x += S(44); } if (w > S(620)) { text(APP, R(x, S(9), S(140), S(24)), 18, T.text, 2); wstring v = wstring(L"v") + VERSION; int vw = width(v, 11.5f, true) + S(14); RECT vr = R(x, S(34), vw, S(18)); Item it; it.key = L"ver"; it.r = R(x - S(2), S(8), width(APP, 18, 2) + S(4), S(46)); it.scrolls = false; it.click = [] { goSet(0); }; Items.push_back(it);
        float hv = hov(L"ver"); Col bg = fade(T.tint, mix(T.card, T.acc, .34f), hv); (void)bg; text(v, R(vr.left, vr.top - S(1), vw, S(18)), 12, fade(T.faint, T.acc, hv), true); ring(L"ver", vr, (float)S(7)); x += width(APP, 18, 2) + S(34); }
    // Las pestañas se pueden arrastrar para cambiar su orden. La primera es la que se abre
    { static int held = -1, from = 0, grab = 0; static bool moved = false; bool lab = w > S(520); int tw[3], tx[3], at0 = x; for (int k = 0; k < 3; k++) { int i = Order[k]; BtnPx = 15; tw[i] = lab ? bw(tabs[i], true) : S(44); tx[i] = at0; at0 += tw[i] + S(8); }
        for (int z = 0; z < 2; z++) for (int k = 0; k < 3; k++) { int i = Order[k]; bool drag = held == i && moved && Drag == L"tab" + I2(i); if (drag != (z == 1)) continue; wstring key = L"tab" + I2(i); if (drag) An[L"tx" + I2(i)] = (float)std::clamp((int)Mouse.x - grab, x - S(6), max(x, at0 - tw[i])); float X0 = drag ? An[L"tx" + I2(i)] : spring(L"tx" + I2(i), (float)tx[i], .3f);
            if (drag && !NoDraw) { Col c = alpha(T.text, 22); rrectf(X0 - 8 * K, 11 * K, tw[i] - 2 * K, 38 * K, 4 * K, &c); }
            button(key, R((int)X0, S(12), tw[i], S(36)), lab ? tabs[i] : L"", [i] { if (Tab != i) { Tab = i; Scroll = 0; if (T.anim) An[L"page"] = 1; } }, Tab == i || (Tab == 3 && i == 2) ? 4 : 0, [i] { std::vector<std::pair<int, wstring>> o{{0, TR(L"Poner primero")}}; if (menu(o, -1, cursor()) == 0) { std::vector<int> v{i}; for (int q : Order) if (q != i) v.push_back(q); std::copy(v.begin(), v.end(), Order); saveOrder(); } }, false, ti[i]);
            int mine = tx[i]; std::array<int, 3> cw{tw[0], tw[1], tw[2]}, cx{tx[0], tx[1], tx[2]}; Items.back().ptr = [=](POINT p, int ph) { if (ph == 0) { held = i; from = p.x; grab = p.x - mine; moved = false; auto it = byKey(L"tab" + I2(i)); if (it && it->click) { auto f = it->click; f(); } return; } if (ph == 2) { held = -1; if (moved) saveOrder(); return; } if (!moved && abs(p.x - from) < S(8)) return; moved = true;
                int at = 0; for (int q = 0; q < 3; q++) if (Order[q] == i) at = q; int left = p.x - grab, right = left + cw[i]; if (at > 0) { int n = Order[at - 1]; if (left < cx[n] + cw[n] / 2) std::swap(Order[at], Order[at - 1]); } if (at < 2) { int n = Order[at + 1]; if (right > cx[n] + cw[n] / 2) std::swap(Order[at], Order[at + 1]); } }; }
        BtnPx = 13.5f; x = at0; }
    updateChip(w, x); winButtons(w);
    text(!Notice.empty() ? Notice : Tab == 0 ? TR(L"Arrastra una pantalla hacia arriba o abajo para cambiar su brillo · Clic en un número para escribirlo · Clic derecho en un control, modo o perfil para más opciones") : L"", R(m, h - foot, w - 2 * m, foot - S(4)), 12.5f, Notice.empty() ? T.faint : NoticeBad ? T.warn : T.text);
    if (over) { blurBack(w, h); modal(); return; }
    if (Moving) SetTimer(W, TM_ANIM, 30, nullptr); else KillTimer(W, TM_ANIM);
}
static HDC BufDC; static HBITMAP BufBm; static int BufW, BufH;
static void sleepMode(bool on) {      // ventana oculta: suelta el lienzo y la memoria, y pide a Windows el modo eficiente
    if (on && !Eco) return; if (on) { if (BufDC) { DeleteDC(BufDC); BufDC = nullptr; } if (BufBm) { DeleteObject(BufBm); BufBm = nullptr; } BufW = BufH = 0; KillTimer(W, TM_ANIM); for (auto f : {&FLight, &FReg, &FMed, &FBlack}) f->cache.clear(); An.clear(); }
    struct { ULONG ver, ctl, st; } p{1, 1, on ? 1u : 0u}; typedef BOOL(WINAPI * Fn)(HANDLE, int, void*, DWORD); static auto fn = (Fn)(void*)GetProcAddress(GetModuleHandleW(L"kernel32"), "SetProcessInformation"); if (fn) fn(GetCurrentProcess(), 4, &p, sizeof p); if (on) SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}
static void onPaint(HWND h) {
#ifdef PAINTMS
    struct TT { LARGE_INTEGER a, f; TT() { QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a); } ~TT() { LARGE_INTEGER b; QueryPerformanceCounter(&b); printf("paint %.1f ms\n", 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart); fflush(stdout); } } tt;
#endif
    PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); int w = max(1L, r.right), hh = max(1L, r.bottom);
    static void* bits; int &bw = BufW, &bh = BufH; HDC& mdc = BufDC; HBITMAP& bm = BufBm; if (!mdc) mdc = CreateCompatibleDC(dc);
    if (w != bw || hh != bh) { BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -hh, 1, 32, BI_RGB, 0, 0, 0, 0, 0}; void* nb; HBITMAP n = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &nb, nullptr, 0); if (!n) { EndPaint(h, &ps); return; } SelectObject(mdc, n); if (bm) DeleteObject(bm); bm = n; bits = nb; bw = w; bh = hh; }
    CV.bits = (uint8_t*)bits; CV.w = w; CV.h = hh; { gp::Bitmap b(w, hh, w * 4, PixelFormat32bppPARGB, (BYTE*)bits); gp::Graphics g(&b); paint(g, w, hh); } GdiFlush(); BitBlt(dc, 0, 0, w, hh, mdc, 0, 0, SRCCOPY); EndPaint(h, &ps);
}
static Item* at(POINT p) { for (size_t i = Items.size(); i-- > 0;) if (PtInRect(&Items[i].r, p) && (!Items[i].scrolls || PtInRect(&Clip, p))) return &Items[i]; return nullptr; }
static Item* byKey(const wstring& k) { for (auto& i : Items) if (i.key == k) return &i; return nullptr; }
static void slideTo(Item* i, int x) { float t = std::clamp((x - i->track.left) / (float)max(1L, i->track.right - i->track.left), 0.f, 1.f), v = roundf(i->lo + t * (i->hi - i->lo)); if (v != i->v) { i->v = v; auto f = i->set; f(v); redraw(); } }
static void nudge(Item* i, float d) { float v = std::clamp(i->v + d, i->lo, i->hi); if (v != i->v) { i->v = v; auto f = i->set; f(v); redraw(); } }

static void onDdc(DdcMsg* d) {
    auto& m = d->m; if (std::find(Mons.begin(), Mons.end(), m) == Mons.end()) return; auto f = feat(m, d->code); wstring n = f ? featName(m, *f) : d->code == 0x10 ? TR(L"Brillo") : d->code == 0x12 ? TR(L"Contraste") : L"";
    int idx = (int)(std::find(Mons.begin(), Mons.end(), m) - Mons.begin()); wstring key = L"m" + I2(idx) + L":" + hex2(d->code), nk = L"n" + I2(idx) + hex2(d->code);
    switch (d->kind) {
    case K_VALUE: if (auto q = InputTo.find(m->id); d->code == 0x60 && f && q != InputTo.end()) { ULONGLONG t = GetTickCount64() - q->second.second; int want = q->second.first;
            if (t > 60000) InputTo.erase(q); else if (t > 3500 && d->v.cur != want) { InputTo.erase(q); say(monName(m) + TR(L" está en ") + listText(m, *f, d->v.cur) + TR(L". Mira si hay algo encendido y conectado en ") + listText(m, *f, want) + L".", true); } }
        if (!m->busy(d->code) && Drag != key && Drag != nk) { m->val[d->code] = d->v; } break;
    case K_OK: if (!m->busy(d->code) && Drag != key && Drag != nk) m->val[d->code] = d->v; if (!n.empty()) note(monName(m) + L" · " + n + L": " + (f && f->list ? listText(m, *f, d->v.cur) : I2(d->v.cur))); break;
    case K_MISMATCH: { if (d->code == 0x60) { m->val[d->code] = d->v; break; } if (m->busy(d->code) || Drag == key || Drag == nk) break; m->val[d->code] = d->v; if (GetTickCount64() > ApplyUntil) { Ms[d->code].on = false; ActiveProf = 0; } bool rgb = d->code == 0x16 || d->code == 0x18 || d->code == 0x1A; say(monName(m) + TR(L" no aceptó ") + n + (rgb ? TR(L". Pon Temperatura en Usuario.") : TR(L". El modo de imagen actual lo bloquea.")), true); break; }
    case K_CAPS: m->caps = ddc::parseCaps(d->caps); m->feats = features(m->id, m->caps, !d->caps.empty()); if (!d->caps.empty()) iset(L"Caps", m->id, wstring(d->caps.begin(), d->caps.end())); break;
    case K_READY: m->ready = true; note(monName(m) + TR(L" leído: ") + I2((int)m->feats.size()) + TR(L" controles")); { auto s = snapshot(); if (!Start.count(m->id) && s.count(m->id)) Start[m->id] = s[m->id]; } autoNight(); break;
    case K_NODDC: m->noddc = true; note(monName(m) + TR(L" no responde por DDC/CI")); autoNight(); break;
    case K_FAIL: if (d->code != 0x60) say(monName(m) + TR(L" no respondió a ") + n + L".", true); if (GetTickCount64() - LastRebuild > 20000) SetTimer(W, TM_REBUILD, 1500, nullptr); break; }
    redraw();
}
static void showMain() { sleepMode(false); ShowWindow(W, IsIconic(W) ? SW_RESTORE : SW_SHOW); SetForegroundWindow(W); if (Up.st == act::HAVE && iget(L"App", L"luego") != act::wide(Up.tag)) openUp(); }
static void trayMenu() { SetForegroundWindow(W); std::vector<std::pair<int, wstring>> it{{0, TR(L"Abrir")}, {1, TR(L"Crosshair en pantalla")}, {-1, L""}, {5, TR(L"Día")}, {4, TR(L"Trabajo")}, {3, TR(L"Noche")}, {-1, L""}}; for (auto& p : Profs) it.push_back({100 + p.id, p.name}); if (!Profs.empty()) it.push_back({-1, L""}); it.push_back({2, TR(L"Salir")}); int k = menu(it, XOn ? 1 : -1, cursor()); if (k == 0) showMain(); else if (k == 1) toggleCross(); else if (k >= 3 && k <= 5) setMode(ModeOn == k - 2 ? 0 : k - 2); else if (k == 2) { Quit = true; DestroyWindow(W); } else if (k > 100) for (auto& p : std::vector<Profile>(Profs)) if (p.id == k - 100) applyProfile(p.id, p.name); }

static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    static UINT tbc = RegisterWindowMessageW(L"TaskbarCreated"), show = RegisterWindowMessageW(L"MoniQuick_Show"); if (msg == tbc) { tray(NIM_ADD); return 0; } if (msg == show) { showMain(); return 0; }
    switch (msg) {
    case WM_NCCALCSIZE: if (w) { auto* p = (NCCALCSIZE_PARAMS*)l; LONG top = p->rgrc[0].top; DefWindowProcW(h, msg, w, l); p->rgrc[0].top = top + (IsZoomed(h) ? GetSystemMetricsForDpi(SM_CYSIZEFRAME, GetDpiForWindow(h)) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, GetDpiForWindow(h)) : 0); return 0; } break;
    case WM_NCHITTEST: { LRESULT r = DefWindowProcW(h, msg, w, l); if (r != HTCLIENT) return r; POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ScreenToClient(h, &p); if (at(p)) return HTCLIENT; if (p.y < 6 && !IsZoomed(h)) return HTTOP; return p.y < S(62) ? HTCAPTION : HTCLIENT; }
    case WM_NCACTIVATE: return DefWindowProcW(h, msg, w, -1);
    case WM_ERASEBKGND: return 1; case WM_PAINT: onPaint(h); return 0; case WM_SIZE: endEdit(true); redraw(); return 0; case WM_MOVE: endEdit(true); return 0;
    case WM_DPICHANGED: { updateScale(); RECT* r = (RECT*)l; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); redraw(); return 0; }
    case WM_GETMINMAXINFO: { auto* m = (MINMAXINFO*)l; m->ptMinTrackSize = {S(400), S(420)}; return 0; }
    case WM_UPD: { std::unique_ptr<act::Msg> d((act::Msg*)l); onUpd(d.get()); return 0; }
    case WM_DDC: { std::unique_ptr<DdcMsg> d((DdcMsg*)l); onDdc(d.get()); return 0; }
    case WM_MOUSEMOVE: { Mouse = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; if (!Tracking) { TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); Tracking = true; }
        if (!Drag.empty()) { if (auto i = byKey(Drag)) { if (i->ptr) { auto f = i->ptr; f(Mouse, 1); } else if (i->vert) nudge(i, roundf(DragV + (DragY - Mouse.y) * (i->hi - i->lo) / (float)max(1L, i->r.bottom - i->r.top)) - i->v); else slideTo(i, Mouse.x); UpdateWindow(h); } return 0; } auto i = at(Mouse); wstring k = i ? i->key : L""; if (k != Hot) { Hot = k; redraw(); } return 0; }
    case WM_MOUSELEAVE: Tracking = false; if (!Hot.empty()) { Hot.clear(); redraw(); } return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { POINT p; GetCursorPos(&p); ScreenToClient(h, &p); auto i = at(p); SetCursor(LoadCursorW(nullptr, i && i->slider && PtInRect(&i->num, p) ? IDC_IBEAM : i && i->ptr && i->key == L"cv" ? IDC_CROSS : i ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { SetFocus(h); endEdit(true); ShowFocus = false; POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; auto i = at(p); if (!i) { redraw(); return 0; } Focus = i->key; if (Cap >= 0) { Cap = -1; hook(); }
        if (i->ptr) { Drag = i->key; SetCapture(h); auto f = i->ptr; f(p, 0); redraw(); return 0; }
        if (i->vert && !PtInRect(&i->num, p)) { DragY = p.y; DragV = i->v; wstring dk = i->key; if (i->click) { auto f = i->click; f(); } Drag = dk; SetCapture(h); redraw(); return 0; }
        if (i->slider) { if (PtInRect(&i->num, p)) { auto set = i->set; float lo = i->lo, hi = i->hi; RECT r = i->num; r.left -= S(16); ask(r, I2((int)lroundf(i->v)), [=](const wstring& s) { wchar_t* e; long v = wcstol(s.c_str(), &e, 10); if (e != s.c_str()) set(std::clamp((float)v, lo, hi)); }); }
            else if (p.x >= i->track.left - S(10)) { Drag = i->key; SetCapture(h); slideTo(i, p.x); } } else if (i->click) { flash(i->key); auto f = i->click; f(); } redraw(); return 0; }
    case WM_LBUTTONUP: if (!Drag.empty()) { auto i = byKey(Drag); if (i && i->ptr) { auto f = i->ptr; f({GET_X_LPARAM(l), GET_Y_LPARAM(l)}, 2); } Drag.clear(); ReleaseCapture(); redraw(); } return 0; case WM_CAPTURECHANGED: Drag.clear(); return 0;
    case WM_RBUTTONUP: { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; auto i = at(p); if (i && i->right) { auto f = i->right; f(); redraw(); } return 0; }
    case WM_MOUSEWHEEL: { endEdit(true); int d = GET_WHEEL_DELTA_WPARAM(w); { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ScreenToClient(h, &p); auto i = at(p); if (i && i->wheel) { auto f = i->wheel; f(d > 0 ? 1 : -1); redraw(); return 0; } } RECT r; GetClientRect(h, &r); int mx = max(0, ContentH - (int)(Clip.bottom - Clip.top)); if (mx > 0) { Scroll = std::clamp(Scroll - d * S(60) / WHEEL_DELTA, 0, mx); redraw(); } else { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ScreenToClient(h, &p); auto i = at(p); if (i && i->slider) nudge(i, d > 0 ? 1.f : -1.f); } return 0; }
    case WM_SYSKEYDOWN: if (Cap < 0) break; [[fallthrough]];
    case WM_KEYDOWN: { if (Cap >= 0) { if (w == VK_CONTROL || w == VK_MENU || w == VK_SHIFT || w == VK_LWIN || w == VK_RWIN) return 0; UINT md = (GetKeyState(VK_CONTROL) < 0 ? MOD_CONTROL : 0) | (GetKeyState(VK_MENU) < 0 ? MOD_ALT : 0) | (GetKeyState(VK_SHIFT) < 0 ? MOD_SHIFT : 0); HKey& q = HKs[Cap];
            if (w != VK_ESCAPE || md) { if (w == VK_DELETE && !md) q.cur = 0; else if (!(md & (MOD_CONTROL | MOD_ALT)) && !(w >= VK_F1 && w <= VK_F24)) { say(TR(L"Usa Ctrl o Alt con otra tecla, o una tecla F."), true); return 0; } else { q.cur = (md << 8) | (UINT)w; for (int i = 0; i < HK_N; i++) if (i != Cap && HKs[i].cur == q.cur) { HKs[i].cur = 0; iset(L"Atajos", HKs[i].key, 0); } } iset(L"Atajos", q.key, (int)q.cur); } Cap = -1; hook(); redraw(); return 0; }
        if (UpOpen && w == VK_ESCAPE) { closeUp(); return 0; }
        if (!UpOpen && Tab == 1 && XTab && GetKeyState(VK_CONTROL) < 0) { if (w == 'Z' || w == 'Y') { timeTravel(w == 'Z'); return 0; } if (w == 'C') { copyMira(X); return 0; } if (w == 'V') { pasteMira({}); return 0; } }
        if (auto q = byKey(Focus); q && q->keyf) { auto f = q->keyf; if (f(w)) { redraw(); return 0; } }
        ShowFocus = true; int n = (int)Items.size(), c = -1; for (int i = 0; i < n; i++) if (Items[i].key == Focus) c = i; Item* i = c >= 0 ? &Items[c] : nullptr;
        if (w == VK_TAB && n) { c = GetKeyState(VK_SHIFT) < 0 ? (c <= 0 ? n - 1 : c - 1) : (c + 1) % n; Focus = Items[c].key; if (Items[c].scrolls) { if (Items[c].r.top < Clip.top) Scroll = max(0, Scroll - (int)(Clip.top - Items[c].r.top) - S(10)); else if (Items[c].r.bottom > Clip.bottom) Scroll += Items[c].r.bottom - Clip.bottom + S(10); } }
        else if (i && i->slider && (w == VK_LEFT || w == VK_DOWN)) nudge(i, -1); else if (i && i->slider && (w == VK_RIGHT || w == VK_UP)) nudge(i, 1); else if (i && i->slider && w == VK_PRIOR) nudge(i, 10); else if (i && i->slider && w == VK_NEXT) nudge(i, -10);
        else if (i && (w == VK_RETURN || w == VK_SPACE)) { if (i->click) { auto f = i->click; f(); } } else if (i && w == VK_APPS && i->right) { auto f = i->right; f(); } redraw(); return 0; }
    case WM_HOTKEY: { int q = (int)w - HK_BASE; if (q == HK_CROSS) toggleCross(); else if (q == HK_NIGHT) setMode(ModeOn == 1 ? 0 : 1); else if (q == HK_WORK) setMode(ModeOn == 2 ? 0 : 2); else if (q == HK_DAY) setMode(ModeOn == 3 ? 0 : 3); else if (q == HK_UP) masterSet(0x10, masterPos(0x10) + Step); else if (q == HK_DOWN) masterSet(0x10, masterPos(0x10) - Step); else if (w >= HK_PROFILE && w - HK_PROFILE < Profs.size()) { auto p = Profs[w - HK_PROFILE]; applyProfile(p.id, p.name); } return 0; }
    case WM_DISPLAYCHANGE: SetTimer(h, TM_REBUILD, 1500, nullptr); return 0; case WM_POWERBROADCAST: if (w == PBT_APMRESUMEAUTOMATIC) SetTimer(h, TM_REBUILD, 4000, nullptr); return TRUE;
    case WM_ACTIVATE: if (LOWORD(w) != WA_INACTIVE) for (auto& m : Mons) if (m->ready) m->refreshInput(); if (LOWORD(w) != WA_INACTIVE && GetTickCount64() - LastRefresh > 60000) { LastRefresh = GetTickCount64(); for (auto& m : Mons) if (m->ready) m->refresh(); } return 0;
    case WM_TIMER: if (w == TM_UPD) { SetTimer(h, TM_UPD, 6 * 3600 * 1000, nullptr); if (UpAuto && !UpOpen && Up.st != act::HAVE) checkUp(false); } else if (w == TM_UPGO) finishUp(); else if (w == TM_REBUILD) { KillTimer(h, w); rebuild(); updateCross(); } else if (w == TM_NOTICE) { KillTimer(h, w); Notice.clear(); redraw(); } else if (w == TM_ANIM) redraw(); else if (w == TM_NIGHT) autoNight(); else if (w == TM_TOP) { KillTimer(h, w); if (XOn) SetWindowPos(Cross, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else if (w == TM_SAVE) { KillTimer(h, w); crossSaved(); } return 0;
    case WM_CTLCOLOREDIT: SetTextColor((HDC)w, RGB(242, 242, 244)); SetBkColor((HDC)w, RGB(26, 28, 32)); return (LRESULT)EditBr;
    case WM_TRAY: if (LOWORD(l) == WM_LBUTTONUP) showMain(); else if (LOWORD(l) == WM_RBUTTONUP) trayMenu(); return 0;
    case WM_CLOSE: endEdit(true); if (!Quit && ToTray) { ShowWindow(h, SW_HIDE); sleepMode(true); if (!igeti(L"App", L"avisado", 0)) { iset(L"App", L"avisado", 1); tray(NIM_MODIFY, TR(L"Sigue en la bandeja para que funcionen los atajos y el crosshair. Clic derecho en el icono para salir.")); } return 0; } break;
    case WM_QUERYENDSESSION: return TRUE;
    case WM_DESTROY: { WINDOWPLACEMENT p{}; p.length = sizeof p; if (GetWindowPlacement(h, &p)) { auto& r = p.rcNormalPosition; iset(L"App", L"x", r.left); iset(L"App", L"y", r.top); iset(L"App", L"w", r.right - r.left); iset(L"App", L"h", r.bottom - r.top); } saveX(L"Crosshair"); tray(NIM_DELETE); for (auto& m : Mons) m->quit(); PostQuitMessage(0); return 0; }
    }
    return DefWindowProcW(h, msg, w, l);
}
static void loadFonts() { std::pair<int, FontFace*> l[] = {{101, &FLight}, {102, &FMed}, {103, &FReg}, {104, &FBlack}}; for (auto& [id, f] : l) { HRSRC r = FindResourceW(HI, MAKEINTRESOURCEW(id), RT_RCDATA); void* p = LockResource(LoadResource(HI, r)); f->load(p); DWORD c; if (id == 101) AddFontMemResourceEx(p, SizeofResource(HI, r), nullptr, &c); } }
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR cmd, int) {
    HI = hi; HANDLE one = CreateMutexW(nullptr, TRUE, L"MoniQuick_Unico"); bool dup = GetLastError() == ERROR_ALREADY_EXISTS, fresh = cmd && wcsstr(cmd, L"--updated"); if (dup && fresh) { WaitForSingleObject(one, 10000); dup = false; }      // recien actualizada: espera a que la anterior termine
    act::clean(); if (dup) {
        HWND o = FindWindowW(CLS, nullptr); wchar_t mine[MAX_PATH], other[MAX_PATH] = L""; GetModuleFileNameW(nullptr, mine, MAX_PATH); DWORD pid = 0, tid = GetWindowThreadProcessId(o, &pid), n = MAX_PATH; HANDLE pr = o ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid) : nullptr; if (pr) QueryFullProcessImageNameW(pr, 0, other, &n);
        if (pr && other[0] && lstrcmpiW(mine, other)) { PostThreadMessageW(tid, WM_QUIT, 0, 0); WaitForSingleObject(pr, 5000); CloseHandle(pr); WaitForSingleObject(one, 1000); }      // otro archivo de la app (una version anterior): se releva
        else { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(o, RegisterWindowMessageW(L"MoniQuick_Show"), 0, 0); return 0; } }
    if (HWND o = FindWindowW(L"KP_Monitores_Main", nullptr)) PostThreadMessageW(GetWindowThreadProcessId(o, nullptr), WM_QUIT, 0, 0);      // cierra la version anterior (Monitores.exe) para no duplicar atajos
    if (HMODULE u = LoadLibraryW(L"uxtheme.dll")) { typedef int(WINAPI * A)(int); if (auto f = (A)(void*)GetProcAddress(u, MAKEINTRESOURCEA(135))) f(2); }      // menus oscuros
    gp::GdiplusStartupInput si; ULONG_PTR tk; gp::GdiplusStartup(&tk, &si, nullptr); initIni(); { wstring l = iget(L"App", L"idioma", L""); AskLang = l.empty(); setLang(AskLang ? PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_SPANISH : l == L"en"); } openLog(); loadFonts(); note(wstring(APP) + L" " + VERSION + TR(L" iniciado"));
    T.glass = igeti(L"Tema", L"cristal", 0); T.accent = 0xFF000000 | (wcstoul(iget(L"Tema", L"acento", L"FF3B2F").c_str(), nullptr, 16) & 0xFFFFFF); T.see = std::clamp(igeti(L"Tema", L"transparencia", 75), 0, 100); T.size = std::clamp(igeti(L"Tema", L"tamano", 100), 80, 150); T.radius = std::clamp(igeti(L"Tema", L"esquinas", 20), 0, 28); T.weight = igeti(L"Tema", L"letra", 0) != 0; T.anim = igeti(L"Tema", L"animaciones", 1);
    ToTray = igeti(L"App", L"bandeja", 1); StartMin = igeti(L"App", L"minimizado", 0); Eco = igeti(L"App", L"eco", 1); XTab = std::clamp(igeti(L"App", L"crosstab", 0), 0, 2); { wstring o = iget(L"App", L"orden"); if (o.size() == 3 && o.find(L'0') != wstring::npos && o.find(L'1') != wstring::npos && o.find(L'2') != wstring::npos) for (int i = 0; i < 3; i++) Order[i] = o[i] - L'0'; Tab = Order[0]; } Step = std::clamp(igeti(L"App", L"paso", 5), 1, 20); ModeOn = std::clamp(igeti(L"App", L"modo", 0), 0, 3); for (int i = 1; i < 4; i++) MC[i] = {std::clamp(igeti(L"Modos", wstring(MKEY[i]) + L"Nits", MC[i].nits), 40, 300), std::clamp(igeti(L"Modos", wstring(MKEY[i]) + L"Calor", MC[i].warm), 0, 100)}; AutoNight = igeti(L"Modos", L"auto", 0); NightFrom = std::clamp(igeti(L"Modos", L"desde", 20), 0, 23); NightTo = std::clamp(igeti(L"Modos", L"hasta", 7), 0, 23); for (auto& q : HKs) q.cur = (UINT)igeti(L"Atajos", q.key, (int)q.def);
    AppIco = (HICON)LoadImageW(hi, MAKEINTRESOURCEW(1), IMAGE_ICON, 128, 128, 0); applyTheme();
    Equal = igeti(L"App", L"igual", 0); ShowExp = igeti(L"App", L"experimental", 1); Profs = loadList(L"Perfiles"); CrossSaved = loadList(L"Crosshairs"); for (int s = 0; s < S_COUNT; s++) SecOpen[s] = igeti(L"Secciones", I2(s), SecOpen[s]); XOn = igeti(L"Crosshair", L"activo", 0); XMon = iget(L"Crosshair", L"monitor");
    WNDCLASSEXW c{}; c.cbSize = sizeof c; c.lpfnWndProc = proc; c.hInstance = hi; c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); c.hIconSm = c.hIcon; c.lpszClassName = CLS; c.style = CS_DBLCLKS; RegisterClassExW(&c); WNDCLASSEXW x{}; x.cbSize = sizeof x; x.lpfnWndProc = DefWindowProcW; x.hInstance = hi; x.lpszClassName = L"MoniQuick_Cross"; RegisterClassExW(&x);
    int dpi = GetDpiForSystem(); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int ww = igeti(L"App", L"w", min(MulDiv(1120, dpi, 96), (int)(wa.right - wa.left) - 40)), wh = igeti(L"App", L"h", min(MulDiv(800, dpi, 96), (int)(wa.bottom - wa.top) - 40)); int wx = igeti(L"App", L"x", wa.left + (wa.right - wa.left - ww) / 2), wy = igeti(L"App", L"y", wa.top + (wa.bottom - wa.top - wh) / 2); RECT t{wx, wy, wx + ww, wy + 60}; if (!MonitorFromRect(&t, MONITOR_DEFAULTTONULL)) { wx = wa.left + 40; wy = wa.top + 40; }
    W = CreateWindowExW(0, CLS, APP, WS_OVERLAPPED | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME, wx, wy, ww, wh, nullptr, nullptr, hi, nullptr);
    Cross = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"MoniQuick_Cross", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, hi, nullptr);
    EditBr = CreateSolidBrush(RGB(26, 28, 32)); Edit = CreateWindowExW(WS_EX_TOOLWINDOW, L"EDIT", L"", WS_POPUP | WS_BORDER | ES_AUTOHSCROLL | ES_CENTER, 0, 0, 10, 10, W, nullptr, hi, nullptr); SendMessageW(Edit, EM_SETLIMITTEXT, 7500, 0); SetWindowSubclass(Edit, editProc, 1, 0);
    updateScale(); applyGlass(); SetWindowPos(W, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); tray(NIM_ADD); images() = loadImg; if (!readX(L"Crosshair", X)) X.L = {make(M_CROSS)}; UndoNow = toCode(X, true); XPick = iget(L"Crosshair", L"elegida"); rebuild(); updateCross();
    if (autostart()) setAuto(true);      // el inicio con Windows apunta siempre al archivo en uso
    hook(); for (int i = 0; i < 9; i++) RegisterHotKey(W, HK_PROFILE + i, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_F1 + i); SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, onForeground, 0, 0, WINEVENT_OUTOFCONTEXT);
    UpAuto = igeti(L"App", L"buscar", 1); UpSelf = igeti(L"App", L"actualizar", 0); SetTimer(W, TM_UPD, 4000, nullptr);
    if ((fresh || !StartMin) && (!cmd || !wcsstr(cmd, L"--tray"))) showMain(); else sleepMode(true); if (fresh) say(wstring(TR(L"Listo. Ya tienes la versión ")) + VERSION + L".");
    MSG m; for (;;) {      // con animacion en curso pinta al ritmo de la pantalla; si no, duerme hasta el proximo mensaje
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) ExitProcess(0); TranslateMessage(&m); DispatchMessageW(&m); }
        if (Moving && IsWindowVisible(W) && !IsIconic(W)) { ULONGLONG t; QueryUnbiasedInterruptTime(&t); static ULONGLONG last; if (t - last < 40000) Sleep(3); DwmFlush(); QueryUnbiasedInterruptTime(&last); InvalidateRect(W, nullptr, FALSE); UpdateWindow(W); } else WaitMessage();
    }
}
