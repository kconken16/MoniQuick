// Que controles tiene cada modelo. Se cruza lo que declara el propio monitor (caps) con tablas por marca.
#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
enum Sec { S_IMG, S_COLOR, S_GAME, S_AXIS, S_SYS, S_EXP, S_COUNT, S_HIDE };
static const wchar_t* SEC_NAME[] = {L"Imagen", L"Color", L"Juego", L"Color por tono", L"Sistema", L"Sin identificar"};
struct Feat { int code; std::wstring label; Sec sec; bool list = false; std::vector<std::pair<int, std::wstring>> vals; };
using Caps = std::map<int, std::vector<int>>;
using Names = std::vector<std::pair<int, const wchar_t*>>;

// Codigos que la app no escribe jamas: servicio, calibracion, EEPROM, bloqueo de brillo y guardado de fabrica
inline bool forbidden(int c) {
    static const std::set<int> no = {0x00,0x01,0x02,0x0C,0x1E,0x1F,0x52,0xAC,0xAE,0xB0,0xB6,0xC0,0xC6,0xC8,0xC9,0xCA,0xDF,0xE1,0xE7,0xED,0xF1,0xFC,0xFD,0xFE,0xFF};
    return no.count(c) > 0;
}
inline bool isAction(int c) { return c == 0x04 || c == 0x05 || c == 0x08 || c == 0xD6; }
inline bool changesOthers(int c) { return c == 0xDC || c == 0x14 || c == 0x60 || c == 0xF0 || c == 0x04 || c == 0x05 || c == 0x08; }
inline std::wstring hex2(int c) { wchar_t b[8]; swprintf(b, 8, L"%02X", c); return b; }

inline std::vector<Feat> features(const std::wstring& id, const Caps& caps, bool capsOk) {
    const std::wstring v = id.substr(0, 3); const bool asus = v == L"AUS" || v == L"ACI", benq = v == L"BNQ", sam = v == L"SAM";
    // Las funciones de marca solo se nombran si el monitor declara justo los valores de los modelos donde se comprobaron
    auto vals = [&](int c) { auto i = caps.find(c); return i == caps.end() ? std::set<int>() : std::set<int>(i->second.begin(), i->second.end()); };
    auto within = [&](int c, std::set<int> k) { auto v = vals(c); return v.size() >= 2 && std::includes(k.begin(), k.end(), v.begin(), v.end()); };
    const bool ex240 = benq && vals(0xDC) == std::set<int>{0x00,0x0A,0x0F,0x15,0x1C,0x1D,0x1E,0x1F,0x23,0x26};
    auto dcv = vals(0xDC); const bool rog = asus && dcv.count(0x11) && dcv.count(0x12) && dcv.count(0x13);
    std::vector<Feat> out; std::set<int> used;
    auto has = [&](int c) { return caps.count(c) > 0; };
    auto slider = [&](int c, const wchar_t* n, Sec s, bool force = false) {
        if (used.count(c) || !(force || !capsOk || has(c))) return; used.insert(c); out.push_back({c, n, s, false, {}}); };
    // Lista: solo valores declarados por el monitor. unknown = nombre para los que no estan en la tabla
    auto list = [&](int c, const wchar_t* n, Sec s, const Names& names, const wchar_t* unknown = L"Opción ") {
        auto it = caps.find(c); if (used.count(c) || it == caps.end() || it->second.size() < 2) return; used.insert(c);
        Feat f{c, n, s, true, {}}; int k = 0;
        for (int x : it->second) { k++; std::wstring l; for (auto& p : names) if (p.first == x) l = p.second; f.vals.push_back({x, l.empty() ? unknown + std::to_wstring(k) : l}); }
        out.push_back(f); };
    const Names onoff = {{0, L"No"}, {1, L"Sí"}};

    slider(0x10, L"Brillo", S_IMG, true); slider(0x12, L"Contraste", S_IMG, true);
    if (ex240) { slider(0x7A, L"Black eQualizer", S_IMG); slider(0x19, L"Filtro luz azul", S_IMG); }
    slider(0x87, L"Nitidez", S_IMG); slider(0x8A, L"Saturación", S_IMG);
    if (ex240) list(0xDC, L"Modo de imagen", S_IMG, {{0x00,L"Personalizado"},{0x0A,L"sRGB"},{0x0F,L"M-Book"},{0x15,L"FPS"},{0x1C,L"Game HDRi"},{0x1D,L"Cinema HDRi"},{0x1E,L"Racing Game"},{0x1F,L"ePaper"},{0x23,L"HDR"},{0x26,L"RPG"}}, L"Modo ");
    else if (rog) list(0xDC, L"GameVisual", S_IMG, {{0x03,L"Cinema"},{0x0B,L"Scenery"},{0x0D,L"sRGB"},{0x0E,L"User"},{0x11,L"Racing"},{0x12,L"RTS/RPG"},{0x13,L"FPS"},{0x14,L"MOBA"}}, L"Modo ");
    else list(0xDC, L"Modo de imagen", S_IMG, {}, L"Modo ");
    if (rog) {
        if (within(0xEF, {0,1,2,3})) list(0xEF, L"Shadow Boost", S_IMG, {{0,L"No"},{1,L"Nivel 1"},{2,L"Nivel 2"},{3,L"Nivel 3"}});
        if (within(0xF0, {0,1,2,3,4})) list(0xF0, L"Filtro luz azul", S_IMG, {{0,L"No"},{1,L"Nivel 1"},{2,L"Nivel 2"},{3,L"Nivel 3"},{4,L"Nivel 4"}});
    }
    list(0x14, L"Temperatura", S_COLOR, {{1,L"sRGB"},{2,L"Nativa"},{3,L"4000 K"},{4,L"5000 K"},{5,L"6500 K"},{6,L"7500 K"},{7,L"8200 K"},{8,L"9300 K"},{9,L"10000 K"},{10,L"11500 K"},{11,L"Usuario"},{12,L"Usuario 2"}});
    list(0x72, L"Gamma", S_COLOR, {{80,L"1.8"},{100,L"2.0"},{120,L"2.2"},{140,L"2.4"},{150,L"2.5"},{160,L"2.6"}});
    slider(0x16, L"Rojo", S_COLOR); slider(0x18, L"Verde", S_COLOR); slider(0x1A, L"Azul", S_COLOR);
    if (rog) {
        if (within(0xEC, {0,6,7,8,9,10,11})) list(0xEC, L"Crosshair", S_GAME, {{0,L"No"},{6,L"Estilo 1"},{7,L"Estilo 2"},{8,L"Estilo 3"},{9,L"Estilo 4"},{10,L"Estilo 5"},{11,L"Estilo 6"}});
        if (within(0xF6, {0,1,2})) list(0xF6, L"Contador de FPS", S_GAME, {{0,L"No"},{1,L"Número"},{2,L"Barras"}});
        if (within(0xEE, {0,30,40,50,60,90})) list(0xEE, L"Temporizador", S_GAME, {{0,L"No"},{30,L"30 min"},{40,L"40 min"},{50,L"50 min"},{60,L"60 min"},{90,L"90 min"}});
    }
    if (rog && (used.count(0xEC) || used.count(0xF6) || used.count(0xEE))) for (int c : {0x95, 0x96, 0x97, 0x98}) slider(c, L"Posición", S_HIDE);      // crosshair X/Y (px) y contador o temporizador X/Y (%)
    const wchar_t* tone[] = {L"rojos", L"amarillos", L"verdes", L"cianes", L"azules", L"magentas"};
    for (int i = 0; i < 6; i++) slider(0x59 + i, (std::wstring(L"Sat. ") + tone[i]).c_str(), S_AXIS, false);
    for (int i = 0; i < 6; i++) slider(0x9B + i, (std::wstring(L"Tono ") + tone[i]).c_str(), S_AXIS, false);
    slider(0x62, L"Volumen", S_SYS, ex240);          // el EX240 no lo declara, pero responde y tiene altavoces
    if (ex240) { if (!used.count(0x8D)) { used.insert(0x8D); out.push_back({0x8D, L"Silencio", S_SYS, true, {{1,L"Sí"},{2,L"No"}}}); } }
    else list(0x8D, L"Silencio", S_SYS, {{1,L"Sí"},{2,L"No"}});
    if (sam) list(0x60, L"Entrada", S_SYS, {{1,L"VGA"},{5,L"HDMI 1"},{6,L"HDMI 2"},{0x0F,L"DisplayPort"}}, L"Entrada ");
    else list(0x60, L"Entrada", S_SYS, {{1,L"VGA 1"},{3,L"DVI 1"},{0x0F,L"DisplayPort 1"},{0x10,L"DisplayPort 2"},{0x11,L"HDMI 1"},{0x12,L"HDMI 2"},{0x13,L"DisplayPort 3 / USB-C"},{0x1A,L"USB-C"},{0x1B,L"USB-C"}}, L"Entrada ");
    if (rog) {
        list(0xEA, L"Luz de encendido", S_SYS, onoff); list(0xE9, L"Bloquear botones", S_SYS, onoff);
    }
    list(0x86, L"Escalado", S_SYS, {{1,L"1:1"},{2,L"Completo"},{3,L"Vertical"},{4,L"Horizontal"}});
    list(0xCC, L"Idioma del menú", S_SYS, {{1,L"Chino (trad.)"},{2,L"Inglés"},{3,L"Francés"},{4,L"Alemán"},{5,L"Italiano"},{6,L"Japonés"},{7,L"Coreano"},{8,L"Portugués"},{9,L"Ruso"},{10,L"Español"},{11,L"Sueco"},{12,L"Turco"},{13,L"Chino (simp.)"},{14,L"Portugués (BR)"},{0x11,L"Croata"},{0x12,L"Checo"},{0x14,L"Neerlandés"},{0x1A,L"Húngaro"},{0x1E,L"Polaco"},{0x1F,L"Rumano"},{0x23,L"Tailandés"},{0x24,L"Ucraniano"},{0x25,L"Vietnamita"},{0x30,L"Indonesio"},{0x31,L"Persa"}}, L"Idioma ");
    // Lo demas que el monitor declara con valores concretos, sin nombre conocido
    for (auto& [c, vs] : caps) if (!used.count(c) && !forbidden(c) && !isAction(c) && vs.size() >= 2) {
        std::wstring n = L"Código " + hex2(c); if (ex240 && c == 0x7B) n = L"7B ¿Light Tuner?"; if (rog && c == 0xE4) n = L"E4 ¿Brillo unif.?";
        used.insert(c); Feat f{c, n, S_EXP, true, {}}; for (int x : vs) f.vals.push_back({x, L"Valor " + std::to_wstring(x)}); out.push_back(f); }
    return out;
}
