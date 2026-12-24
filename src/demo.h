// Monitores simulados con los datos reales del analisis (solo para pruebas)
struct Fake { std::map<int, Val> v; std::string caps; };
inline std::map<HANDLE, Fake>& fakes() { static std::map<HANDLE, Fake> f; return f; }
inline std::mutex& fmx() { static std::mutex m; return m; }
inline bool getOnce(HANDLE h, int c, Val& v, bool) { Sleep(8); std::lock_guard<std::mutex> l(fmx()); auto& f = fakes()[h]; auto i = f.v.find(c); if (i == f.v.end()) { if (c < 0x19) return false; v = {0, 100, true}; return true; } v = i->second; v.ok = true; return true; }
inline bool setOnce(HANDLE h, int c, int x) { Sleep(15); printf("SET mon%d %02X=%d\n", (int)(intptr_t)h, c, x); fflush(stdout); std::lock_guard<std::mutex> l(fmx()); auto& f = fakes()[h]; if (!f.v.count(c)) f.v[c] = {0, 100, true}; if (h == (HANDLE)3 && c == 0x16 && f.v[0x14].cur != 0x0B) return true; f.v[c].cur = x; return true; }
inline std::string capsOnce(HANDLE h) { Sleep(100); std::lock_guard<std::mutex> l(fmx()); return fakes()[h].caps; }
inline void closeH(HANDLE) {}
inline std::vector<std::shared_ptr<Mon>> enumerate() {
    static bool init = false;
    if (getenv("MQ_OTROS")) {      // equipo distinto: portatil + LG + Dell sin tablas propias
        auto mk = [](std::initializer_list<std::array<int,3>> l) { std::map<int, Val> r; for (auto& a : l) r[a[0]] = {a[1], a[2], true}; return r; };
        fakes()[(HANDLE)11] = {mk({{0x10,60,100}}), "(vcp(10))"};
        fakes()[(HANDLE)12] = {mk({{0x10,80,100},{0x12,70,100},{0x14,5,11},{0x16,50,100},{0x18,50,100},{0x1A,50,100},{0x60,17,18},{0x62,30,100},{0x87,5,10},{0xDC,3,8}}), "(prot(monitor)type(LCD)model(27GP850)cmds(01 02 03)vcp(02 04 05 08 10 12 14(05 08 0B) 16 18 1A 52 60(0F 11 12) 62 87 AC AE B2 C0 D6(01 04) DF F4 F5(00 01 02) F6(00 01 02) F7(00 01 02 03)))"};
        fakes()[(HANDLE)13] = {mk({{0x10,75,100},{0x12,75,100},{0x14,5,12},{0x60,15,27},{0xDC,0,5}}), "(prot(monitor)type(lcd)model(U2723QE)cmds(01 02 03)vcp(02 04 05 08 10 12 14(04 05 06 08 09 0B 0C) 52 60(1B 0F 11) AA(01 02 03 04) CC(02 03 04 06 09 0A 0D 0E) D6(01 04 05) DC(00 03 05) E0 E1 E2(00 02 04 0E 12 14)))"};
        auto mn = [](int n, const wchar_t* id, const wchar_t* name, RECT rc, int hz, bool p) { auto m = std::make_shared<Mon>(); m->id = id; m->dev = name; m->name = name; m->rc = rc; m->w = rc.right - rc.left; m->h = rc.bottom - rc.top; m->hz = hz; m->primary = p; m->phys = (HANDLE)(intptr_t)n; return m; };
        auto l = mn(11, L"BOE0A81#4&1&0&UID1", L"Pantalla del portátil", {0,0,1920,1200}, 60, true), g = mn(12, L"GSM5BBF#5&1&0&UID2", L"LG ULTRAGEAR", {1920,-240,4480,1200}, 165, false), d = mn(13, L"DEL4291#5&1&0&UID3", L"DELL U2723QE", {4480,-240,8320,1920}, 60, false); g->nits = 400; return {l, g, d};
    }
    if (!init) { init = true;
        auto mk = [](std::initializer_list<std::array<int,3>> l) { std::map<int, Val> r; for (auto& a : l) r[a[0]] = {a[1], a[2], true}; return r; };
        fakes()[(HANDLE)1] = {mk({{0x10,7,100},{0x12,25,100},{0x14,2,11},{0x16,50,100},{0x18,50,100},{0x1A,50,100},{0x60,5,3},{0x62,50,100},{0x87,20,25},{0xDC,6,4}}), "(prot(monitor)type(LCD)model(550)mccs_ver(2.0)vcp(04 05 08 10 12 14(03 04 02 07 08 0B) 16 18 1A 60(01 05 06) 87 B0(01 02) B6 C6 C8 C9 D6(01 04) DC(01 02 03 04 05 06 F0 F1 F2 F9 FA FB) DB(00 04 FD FE) DF EB(00 01 09 FD) EC(00 01 02 03 04 06 05) F2 F3(00 01 02) F6 F7(00 02 03) )mswhql(1))"};
        fakes()[(HANDLE)2] = {mk({{0x10,0,100},{0x12,50,100},{0x14,0,11},{0x16,100,100},{0x18,100,100},{0x1A,100,100},{0x60,15,18},{0x62,25,50},{0x72,120,160},{0x87,5,10},{0x8A,10,20},{0xDC,35,38}}), "(prot(monitor) type(LCD)model(EX240) cmds(01 02 03 07 0C E3 F3) vcp(04 10 12 14(04 05 08 0B) 16 18 19 1A 4D(00 01) 59 5A 5B 5C 5D 5E 60(0F 11 12) 72(50 64 78 8C A0) 7A 7B(00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 14) 81(00 01) 85(00 01) 87 8A 9B 9C 9D 9E 9F A0 C1 C2 C9 DC(00 0A 0F 15 1C 1D 1E 1F 23 26) FD(00 01 02) FE FF) mswhql(1)mccs_ver(2.2))"};
        fakes()[(HANDLE)3] = {mk({{0x10,70,100},{0x12,80,100},{0x14,11,11},{0x16,100,100},{0x18,100,100},{0x1A,100,100},{0x60,15,19},{0x62,50,100},{0x72,120,150},{0x87,50,100},{0x8A,50,100},{0xDC,17,32},{0xEC,0,11},{0xEE,0,90},{0xF6,0,2},{0x95,957,1914},{0x96,537,1074},{0x97,5,100},{0x98,5,100}}), "(prot(monitor)type(LCD)model(XG249CM)cmds(01 02 03 07 0C F3)vcp(02 04 05 08 10 12 14(05 06 08 0B) 16 18 1A 52 60(0F 11 13) 62 72(50 78 96) 86(02 0B) 8A 8D(01 02) 95 96 97 98 AC AE B6 C6 C8 CC(01 02 03 04 05 06 07 08 09 0A 0C 0D 11 12 14 1A 1E 1F 30 23 31) D6(01 05) DF DC(03 0B 0D 0E 11 12 13 14 20) E2(00 01 02 03 04 05) E4(00 01) E9(00 01) EA(00 01) EB(00 01) EC(00 06 07 08 09 0A 0B) EE(00 1E 28 32 3C 5A) EF(00 01 02 03) F0(00 01 02 03 04) F2(01 02 03) F4(00 01) F6(00 01 02) F8(00 01)) mccs_ver(2.2))"};
    }
    auto mk = [](int n, const wchar_t* id, const wchar_t* name, RECT rc, int hz, bool p) { auto m = std::make_shared<Mon>(); m->id = id; m->dev = name; m->name = name; m->rc = rc; m->w = rc.right - rc.left; m->h = rc.bottom - rc.top; m->hz = hz; m->primary = p; m->phys = (HANDLE)(intptr_t)n; return m; };
    return {mk(1, L"SAM7706#5&1a2b3c4d&1&UID4352", L"LS24D300G", {0,-1080,1920,0}, 100, false), mk(2, L"BNQ7FCB#5&1a2b3c4d&1&UID4353", L"BenQ EX240", {1920,-661,3000,1259}, 165, false), mk(3, L"AUS24B0#5&1a2b3c4d&1&UID4355", L"XG249CM", {0,0,1920,1080}, 270, true)};
}
