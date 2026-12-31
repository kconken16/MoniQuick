// Version nueva: mira las publicaciones del proyecto en GitHub, baja el .exe y solo lo acepta si es identico al publicado.
// Aqui no hay interfaz: todo corre en un hilo aparte y avisa a la ventana con un mensaje.
#pragma once
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <vector>
namespace act {
using std::string; using std::wstring;
enum { NONE, CHECK, HAVE, DOWN, READY, ERR, LATEST };
enum { E_NET = 1, E_BAD, E_WRITE };      // sin conexion, archivo distinto al publicado, carpeta protegida
struct Msg { int st = NONE, err = 0, got = 0, total = 0; string tag, url, sha, notes; bool manual = false; };
static const char* const DL = "https://github.com/kconken16/MoniQuick/releases/download/";
inline wstring wide(const string& s) { int k = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); wstring w(k, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], k); return w; }

// "v2.6.0-beta" -> {2, 6, 0, 0, 0}. Sin -beta el cuarto numero es 1: la final va despues de su beta
struct Ver { int n[5]{}; bool ok = false; bool operator<(const Ver& o) const { return std::lexicographical_compare(n, n + 5, o.n, o.n + 5); } };
inline Ver ver(const string& s) {
    Ver v; size_t i = !s.empty() && (s[0] == 'v' || s[0] == 'V') ? 1 : 0; auto num = [&](int& o) { size_t a = i; long q = 0; while (i < s.size() && s[i] >= '0' && s[i] <= '9' && i - a < 6) q = q * 10 + (s[i++] - '0'); o = (int)q; return i > a; };
    for (int k = 0; k < 3; k++) { if (k && (i >= s.size() || s[i++] != '.')) return v; if (!num(v.n[k])) return v; } v.ok = i == s.size() || s[i] == '-'; v.n[3] = i == s.size(); while (i < s.size() && !(s[i] >= '0' && s[i] <= '9')) i++; if (i < s.size()) num(v.n[4]); return v;
}
inline string shortVer(const string& tag) { Ver v = ver(tag); return std::to_string(v.n[0]) + "." + std::to_string(v.n[1]) + "." + std::to_string(v.n[2]); }

// Lector de JSON minimo, lo justo para la respuesta de GitHub
struct J { char t = 0; string s; std::vector<J> a; std::map<string, J> o; const J& operator[](const char* k) const { static const J none; auto i = o.find(k); return i == o.end() ? none : i->second; } };
struct Parser {
    const string& b; size_t i = 0; bool bad = false; void ws() { while (i < b.size() && strchr(" \t\r\n", b[i])) i++; } bool eat(char c) { ws(); if (i < b.size() && b[i] == c) { i++; return true; } return false; }
    static void utf8(string& o, unsigned c) { if (c < 0x80) o += (char)c; else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } }
    unsigned hex() { unsigned v = 0; for (int k = 0; k < 4; k++) { char c = i < b.size() ? b[i++] : 0; v = v * 16 + (c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : (bad = true, 0)); } return v; }
    string str() { string o; while (i < b.size() && b[i] != '"') { char c = b[i++]; if (c != '\\') { o += c; continue; } if (i >= b.size()) break; c = b[i++]; if (c == 'u') { unsigned u = hex(); if (u >= 0xD800 && u < 0xDC00 && b.compare(i, 2, "\\u") == 0) { i += 2; u = 0x10000 + ((u - 0xD800) << 10) + ((hex() - 0xDC00) & 0x3FF); } utf8(o, u); } else o += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' || c == 'f' ? ' ' : c; } if (i >= b.size()) bad = true; else i++; return o; }
    J val(int deep = 0) { J r; ws(); if (deep > 40 || i >= b.size()) { bad = true; return r; } char c = b[i];
        if (c == '"') { i++; r.t = 's'; r.s = str(); } else if (c == '[') { i++; r.t = 'a'; if (!eat(']')) do r.a.push_back(val(deep + 1)); while (!bad && eat(',')); else return r; if (!eat(']')) bad = true; }
        else if (c == '{') { i++; r.t = 'o'; if (eat('}')) return r; do { if (!eat('"')) { bad = true; break; } string k = str(); if (!eat(':')) { bad = true; break; } r.o[k] = val(deep + 1); } while (!bad && eat(',')); if (!eat('}')) bad = true; }
        else { r.t = 'n'; while (i < b.size() && !strchr(",]} \t\r\n", b[i])) r.s += b[i++]; if (r.s.empty()) bad = true; } return r; }
};

struct Handle { HINTERNET h; Handle(HINTERNET x) : h(x) {} ~Handle() { if (h) WinHttpCloseHandle(h); } operator HINTERNET() const { return h; } };
// GET. Devuelve el codigo HTTP, o 0 si no hubo conexion o llego cortado. Solo https (la version de prueba acepta su servidor local)
inline int get(const wstring& url, const std::function<bool(const BYTE*, DWORD, DWORD)>& f) {
    URL_COMPONENTS c{}; c.dwStructSize = sizeof c; wchar_t host[256]; c.lpszHostName = host; c.dwHostNameLength = 256; c.dwUrlPathLength = c.dwExtraInfoLength = (DWORD)-1; if (!WinHttpCrackUrl(url.c_str(), 0, 0, &c)) return 0; bool tls = c.nScheme == INTERNET_SCHEME_HTTPS;
#ifndef DEMO
    if (!tls) return 0;
#endif
    wstring path(c.lpszUrlPath, c.dwUrlPathLength + c.dwExtraInfoLength); Handle s(WinHttpOpen(L"MoniQuick", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)); if (!s) return 0; WinHttpSetTimeouts(s, 8000, 8000, 12000, 20000); Handle k(WinHttpConnect(s, host, c.nPort, 0)); if (!k) return 0;
    Handle r(WinHttpOpenRequest(k, L"GET", path.c_str(), nullptr, nullptr, nullptr, tls ? WINHTTP_FLAG_SECURE : 0)); if (!r) return 0; DWORD pol = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP; WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &pol, sizeof pol);
    if (!WinHttpSendRequest(r, L"Accept: application/vnd.github+json, */*\r\n", (DWORD)-1, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) return 0; DWORD code = 0, n = sizeof code; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr); if (code != 200) return (int)code;
    DWORD total = 0, got = 0; n = sizeof total; if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &total, &n, nullptr)) total = 0; std::vector<BYTE> b(32768);
    for (;;) { DWORD q = 0; if (!WinHttpReadData(r, b.data(), (DWORD)b.size(), &q)) return 0; if (!q) break; got += q; if (!f(b.data(), q, total)) return -1; } return total && got != total ? 0 : 200;
}
inline int fetch(const wstring& url, string& out, size_t cap) { out.clear(); return get(url, [&](const BYTE* p, DWORD n, DWORD) { out.append((const char*)p, n); return out.size() <= cap; }); }
#ifdef DEMO
inline string feed() { char b[256]; DWORD n = GetEnvironmentVariableA("MQ_FEED", b, 256); return n && n < 256 ? b : ""; }
#else
inline string feed() { return ""; }
#endif
inline bool ownUrl(const string& u) { string f = feed(), p = f.empty() ? DL : f; return u.size() > p.size() && _strnicmp(u.c_str(), p.c_str(), p.size()) == 0; }

// La publicacion mas alta que supere a la instalada y traiga el .exe con su huella
inline bool pick(const J& list, const string& mine, Msg& m) {
    Ver best = ver(mine); bool ok = false; for (auto& r : list.a) { if (r["draft"].s == "true") continue; Ver v = ver(r["tag_name"].s); if (!v.ok || !(best < v)) continue;
        for (auto& x : r["assets"].a) { string n = x["name"].s, u = x["browser_download_url"].s, d = x["digest"].s; if (n.rfind("MoniQuick", 0) || n.size() < 13 || n.compare(n.size() - 4, 4, ".exe") || !ownUrl(u) || d.size() != 71 || d.rfind("sha256:", 0)) continue; best = v; ok = true; m.tag = r["tag_name"].s; m.url = u; m.sha = d.substr(7); m.total = atoi(x["size"].s.c_str()); break; } } return ok;
}
// Del CHANGELOG de la version nueva, solo lo que falta desde la instalada
inline string newer(const string& log, const string& mine) { string o, l; bool on = false; Ver me = ver(mine); for (char c : log + "\n") { if (c == '\r') continue; if (c != '\n') { l += c; continue; } if (l.rfind("## [", 0) == 0) on = me < ver(l.substr(4, l.find(']') - 4)); if (on && !l.empty() && o.size() < 20000) o += l + "\n"; l.clear(); } return o; }
inline void post(HWND w, UINT id, Msg m) { auto* p = new Msg(std::move(m)); if (!PostMessageW(w, id, 0, (LPARAM)p)) delete p; }
inline void check(HWND w, UINT id, string mine, bool english, bool manual) {
    std::thread([=] { Msg m; m.manual = manual; string t, f = feed(); int c = fetch(f.empty() ? L"https://api.github.com/repos/kconken16/MoniQuick/releases?per_page=20" : wide(f + "releases"), t, 4 << 20); if (c != 200) { m.st = ERR; m.err = E_NET; return post(w, id, m); }
        Parser p{t}; J j = p.val(); if (p.bad || j.t != 'a') { m.st = ERR; m.err = E_NET; return post(w, id, m); } if (!pick(j, mine, m)) { m.st = LATEST; return post(w, id, m); }
        string file = english ? "CHANGELOG.md" : "CHANGELOG.es.md"; if (fetch(wide(f.empty() ? "https://raw.githubusercontent.com/kconken16/MoniQuick/" + m.tag + "/src/" + file : f + file), t, 1 << 20) == 200) m.notes = newer(t, mine); m.st = HAVE; post(w, id, m); }).detach();
}
inline wstring self() { wchar_t p[1024]; DWORD n = GetModuleFileNameW(nullptr, p, 1024); return wstring(p, n); }
// Baja junto al programa, comprueba la huella y que el numero de version de dentro sea el anunciado
inline void download(HWND w, UINT id, Msg m) {
    std::thread([=]() mutable { wstring f = self() + L".new"; auto fail = [&](int e) { DeleteFileW(f.c_str()); m.st = ERR; m.err = e; post(w, id, m); }; HANDLE o = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (o == INVALID_HANDLE_VALUE) { m.st = ERR; m.err = E_WRITE; return post(w, id, m); }
        BCRYPT_ALG_HANDLE al = nullptr; BCRYPT_HASH_HANDLE ha = nullptr; bool ok = !BCryptOpenAlgorithmProvider(&al, BCRYPT_SHA256_ALGORITHM, nullptr, 0) && !BCryptCreateHash(al, &ha, nullptr, 0, nullptr, 0, 0), wr = true; m.st = DOWN; m.got = 0; ULONGLONG last = 0;
        int c = !ok ? 0 : get(wide(m.url), [&](const BYTE* b, DWORD n, DWORD t) { DWORD k = 0; if (!WriteFile(o, b, n, &k, nullptr) || k != n) return wr = false; BCryptHashData(ha, (PUCHAR)b, n, 0); m.got += n; if (t) m.total = (int)t; if (GetTickCount64() - last > 40) { last = GetTickCount64(); post(w, id, m); }
#ifdef DEMO
            Sleep(60);
#endif
            return m.got < 100000000; }); CloseHandle(o);
        BYTE q[32]; string hex; if (c == 200 && !BCryptFinishHash(ha, q, 32, 0)) for (BYTE x : q) { char z[3]; sprintf(z, "%02x", x); hex += z; } if (ha) BCryptDestroyHash(ha); if (al) BCryptCloseAlgorithmProvider(al, 0);
        if (!wr) return fail(E_WRITE); if (c != 200) return fail(E_NET); if (_stricmp(hex.c_str(), m.sha.c_str())) return fail(E_BAD);
        DWORD z = 0, n = GetFileVersionInfoSizeW(f.c_str(), &z); std::vector<BYTE> b(n + 1); VS_FIXEDFILEINFO* i = nullptr; UINT l = 0; Ver v = ver(m.tag); if (!n || !GetFileVersionInfoW(f.c_str(), 0, n, b.data()) || !VerQueryValueW(b.data(), L"\\", (void**)&i, &l) || !i || HIWORD(i->dwFileVersionMS) != v.n[0] || LOWORD(i->dwFileVersionMS) != v.n[1] || HIWORD(i->dwFileVersionLS) != v.n[2]) return fail(E_BAD);
        m.st = READY; m.got = m.total; post(w, id, m); }).detach();
}
// Un .exe abierto no se puede sobrescribir, pero si renombrar: el viejo pasa a .old y el nuevo toma su nombre, asi los accesos directos siguen sirviendo
inline bool swap() { wstring p = self(), o = p + L".old", n = p + L".new"; if (!MoveFileExW(p.c_str(), o.c_str(), MOVEFILE_REPLACE_EXISTING)) return false; if (MoveFileExW(n.c_str(), p.c_str(), 0)) return true; MoveFileExW(o.c_str(), p.c_str(), 0); return false; }
inline bool launch(const wstring& path, const wstring& args) { wstring c = L"\"" + path + L"\" " + args; STARTUPINFOW s{}; s.cb = sizeof s; PROCESS_INFORMATION p{}; if (!CreateProcessW(path.c_str(), &c[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &s, &p)) return false; AllowSetForegroundWindow(p.dwProcessId); CloseHandle(p.hThread); CloseHandle(p.hProcess); return true; }
inline void undo(const wstring& path) { MoveFileExW(path.c_str(), (path + L".new").c_str(), MOVEFILE_REPLACE_EXISTING); MoveFileExW((path + L".old").c_str(), path.c_str(), 0); }
inline void clean() { wstring p = self(); DeleteFileW((p + L".old").c_str()); DeleteFileW((p + L".new").c_str()); }
}
