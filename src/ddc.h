// Capa DDC/CI: cada monitor tiene su propio hilo, para que la interfaz nunca se bloquee.
#pragma once
#include <windows.h>
#include <physicalmonitorenumerationapi.h>
#include <lowlevelmonitorconfigurationapi.h>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <map>
#include <string>
#include <deque>
#include <chrono>
#include <algorithm>
#include "features.h"
enum { WM_DDC = WM_APP + 1 };
enum MsgKind { K_VALUE, K_CAPS, K_READY, K_MISMATCH, K_FAIL, K_NODDC, K_OK };
struct Val { int cur = 0, max = 0; bool ok = false; };
struct Mon;
struct DdcMsg { std::shared_ptr<Mon> m; MsgKind kind; int code = 0; Val v; std::string caps; };
struct Mon {
    // Fijos despues de crear
    std::wstring id, dev, name; RECT rc{}; int w = 0, h = 0, hz = 0; bool primary = false, internal = false; int nits = 0; UINT32 link = ~0u;      // link: conexion segun Windows. internal: pantalla de portatil. nits: maximo que declara el EDID
    HANDLE phys = nullptr; std::string capsCache; HWND ui = nullptr;
    // Solo hilo de interfaz
    std::map<int, Val> val; std::vector<Feat> feats; Caps caps; bool ready = false, noddc = false;
    // Compartido
    std::mutex mx; std::condition_variable cv; std::deque<std::pair<int,int>> pending; std::deque<int> reads; bool stop = false; std::vector<int> codes{0x10, 0x12}; std::set<int> lists;

    void set(int code, int v) {
        { std::lock_guard<std::mutex> l(mx);
          auto it = std::find_if(pending.begin(), pending.end(), [&](auto& p) { return p.first == code; });
          if (it != pending.end()) it->second = v; else pending.push_back({code, v}); }
        cv.notify_one();
    }
    bool busy(int code) { std::lock_guard<std::mutex> l(mx); return std::any_of(pending.begin(), pending.end(), [&](auto& p) { return p.first == code; }); }
    void refresh() {
        { std::lock_guard<std::mutex> l(mx); if (reads.empty()) for (int c : codes) reads.push_back(c); }
        cv.notify_one();
    }
    void refreshInput() { { std::lock_guard<std::mutex> l(mx); if (reads.empty() && std::count(codes.begin(), codes.end(), 0x60)) reads.push_back(0x60); } cv.notify_one(); }
    void quit() { { std::lock_guard<std::mutex> l(mx); stop = true; } cv.notify_one(); }
    bool stopped() { std::lock_guard<std::mutex> l(mx); return stop; }
};

static thread_local bool Lcd = false;      // este hilo maneja la pantalla de un portatil
namespace ddc {
#ifdef DEMO
#include "demo.h"
#else
// Pantalla de portatil: no tiene DDC/CI; el brillo va por el controlador de Windows (\\.\LCD)
struct LcdLevel { BYTE policy, ac, dc; };
inline bool lcdIo(HANDLE h, DWORD fn, void* in, DWORD ni, void* out, DWORD no, DWORD* got = nullptr) { DWORD n = 0; bool ok = DeviceIoControl(h, (0x23 << 16) | (fn << 2), in, ni, out, no, &n, nullptr); if (got) *got = n; return ok; }
inline bool lcdGet(HANDLE h, Val& v) { LcdLevel b{}; SYSTEM_POWER_STATUS p{}; if (!lcdIo(h, 0x126, nullptr, 0, &b, sizeof b)) return false; GetSystemPowerStatus(&p); v = {p.ACLineStatus == 0 ? b.dc : b.ac, 100, true}; return true; }
inline bool lcdSet(HANDLE h, int want) { BYTE l[256]; DWORD n = 0; int best = want; if (lcdIo(h, 0x125, nullptr, 0, l, sizeof l, &n) && n) { best = l[0]; for (DWORD i = 1; i < n; i++) if (abs(l[i] - want) < abs(best - want)) best = l[i]; } LcdLevel b{3, (BYTE)best, (BYTE)best}; return lcdIo(h, 0x127, &b, sizeof b, nullptr, 0); }
// Luminancia maxima declarada en el bloque HDR del EDID (CTA-861), o 0
inline int edidNits(const BYTE* e, size_t n) {
    for (size_t x = 128; x + 128 <= n; x += 128) { if (e[x] != 0x02) continue; size_t end = x + std::min<size_t>(e[x + 2], 127); for (size_t i = x + 4; i < end;) { int tag = e[i] >> 5, len = e[i] & 31; if (tag == 7 && len >= 4 && i + len < end + 1 && e[i + 1] == 6) { int c = len >= 5 && e[i + 5] ? e[i + 5] : e[i + 4]; if (c) return (int)std::clamp(50 * pow(2, c / 32.0), 200.0, 600.0); } i += len + 1; } }
    return 0;
}
inline int readNits(std::wstring id) { for (auto& c : id) if (c == L'#') c = L'\\'; BYTE e[1024]; DWORD n = sizeof e; if (RegGetValueW(HKEY_LOCAL_MACHINE, (L"SYSTEM\\CurrentControlSet\\Enum\\DISPLAY\\" + id + L"\\Device Parameters").c_str(), L"EDID", RRF_RT_REG_BINARY, nullptr, e, &n)) return 0; return edidNits(e, n); }
inline bool getOnce(HANDLE h, int c, Val& v, bool list) {
    if (Lcd) return c == 0x10 && lcdGet(h, v);
    DWORD cur = 0, mx = 0; MC_VCP_CODE_TYPE t;
    if (!GetVCPFeatureAndVCPFeatureReply(h, (BYTE)c, &t, &cur, &mx)) return false;
    v.cur = list ? int(cur & 0xFF) : int(cur & 0xFFFF); v.max = int(mx & 0xFFFF); v.ok = true; return true;
}
inline bool setOnce(HANDLE h, int c, int v) { if (Lcd) return c == 0x10 && lcdSet(h, v); return SetVCPFeature(h, (BYTE)c, (DWORD)v); }
inline std::string capsOnce(HANDLE h) {
    if (Lcd) return "(vcp(10))";
    DWORD n = 0; if (!GetCapabilitiesStringLength(h, &n) || !n || n > 16384) return "";
    std::string s(n + 1, 0); if (!CapabilitiesRequestAndCapabilitiesReply(h, &s[0], n)) return "";
    s.resize(strlen(s.c_str())); return s;
}
inline void closeH(HANDLE h) { if (Lcd) CloseHandle(h); else if (h) DestroyPhysicalMonitor(h); }
inline std::vector<std::shared_ptr<Mon>> enumerate() {
    std::vector<std::shared_ptr<Mon>> out;
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR hm, HDC, LPRECT, LPARAM lp) -> BOOL {
        auto& out = *reinterpret_cast<std::vector<std::shared_ptr<Mon>>*>(lp);
        MONITORINFOEXW mi; mi.cbSize = sizeof mi; if (!GetMonitorInfoW(hm, (MONITORINFO*)&mi)) return TRUE;
        auto m = std::make_shared<Mon>(); m->dev = mi.szDevice; m->rc = mi.rcMonitor; m->primary = mi.dwFlags & 1;
        DEVMODEW dm{}; dm.dmSize = sizeof dm;
        if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm)) { m->w = dm.dmPelsWidth; m->h = dm.dmPelsHeight; m->hz = dm.dmDisplayFrequency; }
        DISPLAY_DEVICEW dd{}; dd.cb = sizeof dd;
        if (EnumDisplayDevicesW(mi.szDevice, 0, &dd, EDD_GET_DEVICE_INTERFACE_NAME)) {
            m->id = dd.DeviceID; size_t a = m->id.find(L"DISPLAY#"), b = m->id.rfind(L"#{");
            if (a != std::wstring::npos && b != std::wstring::npos && b > a) m->id = m->id.substr(a + 8, b - a - 8);
            m->name = dd.DeviceString;
        }
        if (m->id.empty()) m->id = m->dev; else m->nits = readNits(m->id);
        DWORD n = 0;
        if (GetNumberOfPhysicalMonitorsFromHMONITOR(hm, &n) && n) {
            std::vector<PHYSICAL_MONITOR> p(n);
            if (GetPhysicalMonitorsFromHMONITOR(hm, n, p.data())) { m->phys = p[0].hPhysicalMonitor; for (DWORD i = 1; i < n; i++) DestroyPhysicalMonitor(p[i].hPhysicalMonitor); }
        }
        out.push_back(m); return TRUE;
    }, (LPARAM)&out);
    UINT32 np = 0, nm = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) == ERROR_SUCCESS) {
        std::vector<DISPLAYCONFIG_PATH_INFO> pa(np); std::vector<DISPLAYCONFIG_MODE_INFO> mo(nm);
        if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, pa.data(), &nm, mo.data(), nullptr) == ERROR_SUCCESS)
            for (UINT32 i = 0; i < np; i++) {
                DISPLAYCONFIG_TARGET_DEVICE_NAME t{}; t.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof t, pa[i].targetInfo.adapterId, pa[i].targetInfo.id};
                DISPLAYCONFIG_SOURCE_DEVICE_NAME s{}; s.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof s, pa[i].sourceInfo.adapterId, pa[i].sourceInfo.id};
                if (DisplayConfigGetDeviceInfo(&t.header) || DisplayConfigGetDeviceInfo(&s.header)) continue;
                for (auto& m : out) if (m->dev == s.viewGdiDeviceName) { if (t.monitorFriendlyDeviceName[0]) m->name = t.monitorFriendlyDeviceName; UINT32 o = (UINT32)t.outputTechnology; m->link = o;
                    if (o == 0x80000000u || o == 6 || o == 11 || o == 13) { HANDLE l = CreateFileW(L"\\\\.\\LCD", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr); if (!t.monitorFriendlyDeviceName[0]) m->name = TR(L"Pantalla del portátil"); Val v; if (l != INVALID_HANDLE_VALUE && lcdGet(l, v)) { if (m->phys) DestroyPhysicalMonitor(m->phys); m->phys = l; m->internal = true; } else if (l != INVALID_HANDLE_VALUE) CloseHandle(l); } }
            }
    }
    return out;
}
#endif
inline void post(std::shared_ptr<Mon> m, MsgKind k, int c = 0, Val v = {}, std::string s = "") {
    HWND ui = m->ui; auto* p = new DdcMsg{std::move(m), k, c, v, std::move(s)};
    if (!PostMessageW(ui, WM_DDC, 0, (LPARAM)p)) delete p;
}
inline bool get(HANDLE h, int c, Val& v, bool list) { for (int i = 0; i < 3; i++) { if (getOnce(h, c, v, list)) return true; Sleep(50); } return false; }

// "...vcp(10 12 14(05 06) ...)..." -> {10:[],12:[],14:[5,6]}
inline std::map<int, std::vector<int>> parseCaps(const std::string& s) {
    std::map<int, std::vector<int>> r; size_t p = std::string::npos;
    for (size_t i = 0; i + 4 <= s.size(); i++) if (_strnicmp(s.c_str() + i, "vcp(", 4) == 0 && (i == 0 || !(isalnum((unsigned char)s[i-1]) || s[i-1] == '_') || s[i-1] == ')')) { p = i + 4; break; }
    if (p == std::string::npos) return r;
    int depth = 1, last = -1;
    while (p < s.size() && depth > 0) {
        char c = s[p];
        if (c == '(') { depth++; p++; } else if (c == ')') { depth--; p++; }
        else if (isxdigit((unsigned char)c) && p + 1 < s.size() && isxdigit((unsigned char)s[p+1])) {
            int v = std::stoi(s.substr(p, 2), nullptr, 16); p += 2;
            if (depth == 1) { last = v; r[v]; } else if (depth == 2 && last >= 0) r[last].push_back(v);
        } else p++;
    }
    return r;
}

inline void worker(std::shared_ptr<Mon> m) {
    Lcd = m->internal; using clk = std::chrono::steady_clock; using ms = std::chrono::milliseconds;
    std::map<int,int> verify; auto quiet = clk::now(); bool full = false, any = false; int osd = 0; auto osdAt = clk::now();
    // El monitor puede volver solo a la entrada anterior si en la nueva no hay senal: se relee varias veces tras cada cambio
    static const int LOOK[] = {2, 4, 6, 9, 13, 18, 25, 35, 50}; const size_t NLOOK = sizeof LOOK / sizeof *LOOK; size_t look = NLOOK; auto since = clk::now();
    // Vacia lo pendiente; las lecturas largas la llaman entre medias para que el control responda siempre
    auto drain = [&] {
        for (;;) {
            std::pair<int,int> p; { std::lock_guard<std::mutex> l(m->mx); if (m->stop || m->pending.empty()) return; p = m->pending.front(); m->pending.pop_front(); }
            bool ok = false; for (int i = 0; i < 3 && !ok; i++) { ok = setOnce(m->phys, p.first, p.second); if (!ok) Sleep(60); }
            if (!ok) { post(m, K_FAIL, p.first); quiet = clk::now(); continue; }
            if (p.first == 0x60) { look = 0; since = clk::now(); }
            if (!isAction(p.first)) verify[p.first] = p.second;
            if (p.first == 0xEC || p.first == 0xEE || p.first == 0xF6) { osd = 2; osdAt = clk::now() + ms(600); }      // cambian que posicion se puede mover
            if (changesOthers(p.first)) { full = true; Sleep(isAction(p.first) ? 1500 : 350); } else Sleep(20);
            quiet = clk::now();
        }
    };
    auto read = [&](int c) { Val v; if (get(m->phys, c, v, m->lists.count(c) > 0)) { any = true; if (!m->busy(c)) post(m, K_VALUE, c, v); } };
    if (m->phys) {
        read(0x10); drain(); read(0x12); drain();
        std::string caps = m->capsCache;
        for (int i = 0; i < 4 && caps.empty() && !m->stopped(); i++) { caps = capsOnce(m->phys); drain(); if (caps.empty()) Sleep(150); }
        if (!caps.empty()) any = true;
        { Caps cp = parseCaps(caps); std::vector<int> cs; std::set<int> ls;
          for (auto& f : features(m->id, cp, !cp.empty())) { cs.push_back(f.code); if (f.list) ls.insert(f.code); }
          std::lock_guard<std::mutex> l(m->mx); m->codes = cs; m->lists = ls; }     // lists solo lo toca este hilo
        post(m, K_CAPS, 0, {}, caps);
        const auto all = m->codes;
        for (int c : all) if (c != 0x10 && c != 0x12) { if (m->stopped()) break; read(c); drain(); }
    }
    if (m->lists.count(0x60)) { look = 0; since = clk::now(); }
    post(m, any ? K_READY : K_NODDC);
    while (!m->stopped()) {
        int rd = -1;
        { std::unique_lock<std::mutex> l(m->mx);
          auto wake = [&] { return m->stop || !m->pending.empty() || !m->reads.empty(); };
          if (verify.empty() && !full && osd) m->cv.wait_until(l, osdAt, wake); else if (verify.empty() && !full) { if (look < NLOOK) m->cv.wait_until(l, since + ms(LOOK[look] * 1000), wake); else m->cv.wait(l, wake); } else m->cv.wait_until(l, quiet + ms(600), [&] { return m->stop || !m->pending.empty(); });
          if (m->stop) break;
          if (m->pending.empty() && verify.empty() && !full && !m->reads.empty()) { rd = m->reads.front(); m->reads.pop_front(); } }
        drain();
        if (!verify.empty() && clk::now() >= quiet + ms(600)) {
            auto chk = std::move(verify); verify.clear();
            for (auto& [c, want] : chk) { Val v; if (!get(m->phys, c, v, m->lists.count(c) > 0) || m->busy(c)) continue; post(m, v.cur == want || (Lcd && abs(v.cur - want) <= 10) ? K_OK : K_MISMATCH, c, v); drain(); }
            
        }
        if (osd && verify.empty() && clk::now() >= osdAt) { osd--; osdAt = clk::now() + ms(2500);      // dos lecturas: algunos tardan en dar la posicion
            std::lock_guard<std::mutex> l(m->mx); for (int c : m->codes) if (c == 0xEC || c == 0xEE || c == 0xF6 || (c >= 0x95 && c <= 0x98)) m->reads.push_back(c); }
        if (full && clk::now() >= quiet + ms(600)) { full = false; m->refresh(); }
        if (look < NLOOK && clk::now() >= since + ms(LOOK[look] * 1000)) { look++; if (verify.empty()) read(0x60); }
        if (rd >= 0) read(rd);
    }
    closeH(m->phys);
}
inline void start(std::shared_ptr<Mon> m) { std::thread(worker, m).detach(); }

}
