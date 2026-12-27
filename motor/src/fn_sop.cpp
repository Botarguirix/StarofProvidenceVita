// Star of Providence (rama legacyrotp, GMS2 con bytecode 17): funciones integradas que usa y que el motor no tenia.
#include "runtime.h"
#include "audio.h"
#include "bgio.h"
#include "gfx.h"
#include <dirent.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>

namespace vs {

double momoTextWidth(Game& g, const std::string& s);   // fn_draw.cpp
double sopTextWidthExt(Game& g, const std::string& s, double w);   // fn_draw.cpp
void pathCompute(Game::RPath& p);                      // fn_gms2.cpp / fn_gms1.cpp
void geomTouchObj(int obj);
extern uint64_t gGeomEpoch;
extern uint32_t gSemilla;                              // fn_momo.cpp
extern int gWinW, gWinH;                               // fn_core.cpp
static inline uint32_t col(const Value& v) { return (uint32_t)v.num() & 0xFFFFFF; }
#define NADA(f) VS_FN(f) { return Value(); }
#define IGUAL(nuevo, viejo) VS_FN(nuevo) { static BuiltinFn f = builtinRegistry()[#viejo]; return f ? f(g, c, a, n) : Value(); }

NADA(gml_release_mode) NADA(audio_channel_num) NADA(audio_falloff_set_model) NADA(gpu_set_zwriteenable) NADA(window_set_position)
IGUAL(draw_text_colour, draw_text_color) IGUAL(draw_line_colour, draw_line_color) IGUAL(draw_circle_color, draw_circle_colour)
IGUAL(gpu_set_blendmode_ext, draw_set_blend_mode_ext) IGUAL(gpu_set_texfilter, texture_set_interpolation) IGUAL(gpu_set_colorwriteenable, draw_set_colour_write_enable)
VS_FN(window_has_focus) { return Value(1.0); }
VS_FN(shaders_are_supported) { return Value(1.0); }
VS_FN(window_get_x) { return Value(0.0); }
VS_FN(window_get_y) { return Value(0.0); }
VS_FN(screen_save_part) { g.warnOnce("screen_save_part ignorado"); return Value(); }

// ---- numeros, texto, listas y mapas
VS_FN(sqr) { double v = a[0].num(); return Value(v * v); }
VS_FN(radtodeg) { return Value(a[0].num() * 180 / M_PI); }
VS_FN(dsin) { return Value(std::sin(a[0].num() * M_PI / 180)); }
VS_FN(dcos) { return Value(std::cos(a[0].num() * M_PI / 180)); }
VS_FN(arccos) { return Value(std::acos(std::clamp(a[0].num(), -1.0, 1.0))); }
VS_FN(random_get_seed) { return Value((double)gSemilla); }
VS_FN(point_in_triangle) {
    double p[8]; for (int k = 0; k < 8; k++) p[k] = a[k].num();
    auto s = [&](int i, int j) { return (p[0] - p[j]) * (p[i + 1] - p[j + 1]) - (p[i] - p[j]) * (p[1] - p[j + 1]); };
    double u = s(2, 4), v = s(4, 6), w = s(6, 2); return Value(!((u < 0 || v < 0 || w < 0) && (u > 0 || v > 0 || w > 0)));
}
VS_FN(make_color_hsv) {
    double h = a[0].num() / 255 * 6, s = std::clamp(a[1].num() / 255, 0.0, 1.0), v = std::clamp(a[2].num(), 0.0, 255.0); h = std::fmod(std::fmod(h, 6) + 6, 6);
    int i = (int)h; double f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)), R, G, B;
    switch (i) { case 0: R = v; G = t; B = p; break; case 1: R = q; G = v; B = p; break; case 2: R = p; G = v; B = t; break; case 3: R = p; G = q; B = v; break; case 4: R = t; G = p; B = v; break; default: R = v; G = p; B = q; }
    return Value((double)((int)(R + 0.5) | (int)(G + 0.5) << 8 | (int)(B + 0.5) << 16));
}
VS_FN(array_length_2d) { int k = a[1].ival(); return Value(a[0].isArr() && k >= 0 && k < (int)a[0].a->rows.size() ? (double)a[0].a->rows[k].size() : 0.0); }
VS_FN(array_height_2d) { return Value(a[0].isArr() ? (double)a[0].a->rows.size() : 0.0); }
VS_FN(string_replace_all) {
    std::string s = a[0].toString(), q = a[1].toString(), r = a[2].toString(); if (q.empty()) return Value::str(s);
    for (size_t p = 0; (p = s.find(q, p)) != std::string::npos; p += r.size()) s.replace(p, q.size(), r);
    return Value::str(std::move(s));
}
VS_FN(string_width_ext) { return Value(sopTextWidthExt(g, a[0].toString(), a[2].num())); }
VS_FN(filename_name) { std::string s = a[0].toString(); size_t p = s.find_last_of("/\\"); return Value::str(p == std::string::npos ? s : s.substr(p + 1)); }

static std::vector<Value>* L(Game& g, const Value& v) { int i = v.ival(); return i >= 0 && i < (int)g.dsLists.size() ? g.dsLists[i].get() : nullptr; }
static std::map<std::string, Value>* M(Game& g, const Value& v) { int i = v.ival(); return i >= 0 && i < (int)g.dsMaps.size() ? g.dsMaps[i].get() : nullptr; }
VS_FN(ds_map_replace) { if (auto* m = M(g, a[0])) (*m)[a[1].toString()] = a[2]; return Value(); }
VS_FN(ds_list_empty) { auto* l = L(g, a[0]); return Value(!l || l->empty()); }
VS_FN(ds_list_insert) { auto* l = L(g, a[0]); int k = a[1].ival(); if (l && k >= 0 && k <= (int)l->size()) l->insert(l->begin() + k, a[2]); return Value(); }
VS_FN(ds_list_shuffle) { if (auto* l = L(g, a[0])) for (size_t k = l->size(); k > 1; k--) std::swap((*l)[k - 1], (*l)[std::min(k - 1, (size_t)g.random((double)k))]); return Value(); }
VS_FN(ds_list_sort) {   // numeros antes que textos
    auto* l = L(g, a[0]); if (!l) return Value(); bool sube = a[1].truthy();
    auto menor = [](const Value& x, const Value& y) { if (x.isStr() != y.isStr()) return !x.isStr(); return x.isStr() ? x.sref() < y.sref() : x.num() < y.num(); };
    std::stable_sort(l->begin(), l->end(), [&](const Value& x, const Value& y) { return sube ? menor(x, y) : menor(y, x); }); return Value();
}
// ds_*_write / ds_*_read: el texto hexadecimal de GameMaker (cabecera, cuantos y, por valor, tipo 0 real de 8 bytes o 1 texto con su largo)
static void hx(std::string& o, const void* d, size_t n) { static const char* H = "0123456789ABCDEF"; auto* p = (const uint8_t*)d; for (size_t k = 0; k < n; k++) { o += H[p[k] >> 4]; o += H[p[k] & 15]; } }
static void hx32(std::string& o, int32_t v) { hx(o, &v, 4); }
static void hxVal(std::string& o, const Value& v) {
    if (v.isStr()) { hx32(o, 1); hx32(o, (int32_t)v.sref().size()); hx(o, v.sref().data(), v.sref().size()); }
    else { hx32(o, 0); double d = v.num(); hx(o, &d, 8); }
}
struct LeeHex {
    const std::string& s; size_t p = 0; bool mal = false;
    static int dig(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
    void bytes(void* d, size_t n) { if (n > (s.size() - p) / 2) { mal = true; std::memset(d, 0, n); return; } for (size_t k = 0; k < n; k++, p += 2) { int a = dig(s[p]), b = dig(s[p + 1]); if (a < 0 || b < 0) mal = true; ((uint8_t*)d)[k] = (uint8_t)((a & 15) << 4 | (b & 15)); } }
    int32_t i32() { int32_t v = 0; bytes(&v, 4); return v; }
    Value val() {
        int t = i32(); if (t == 1) { int n = i32(); if (n < 0 || (size_t)n > (s.size() - p) / 2) { mal = true; return Value(); } std::string r((size_t)n, 0); if (n) bytes(&r[0], (size_t)n); return Value::str(std::move(r)); }
        if (t == 0) { double d; bytes(&d, 8); return Value(d); }
        if (t == 5) return Value::undef();
        mal = true; return Value();
    }
};
VS_FN(ds_list_write) { std::string o; auto* l = L(g, a[0]); if (!l) return Value::str(""); hx32(o, 303); hx32(o, (int32_t)l->size()); for (auto& v : *l) hxVal(o, v); return Value::str(std::move(o)); }
VS_FN(ds_map_write) { std::string o; auto* m = M(g, a[0]); if (!m) return Value::str(""); hx32(o, 403); hx32(o, (int32_t)m->size()); for (auto& q : *m) { hxVal(o, Value::str(q.first)); hxVal(o, q.second); } return Value::str(std::move(o)); }
VS_FN(ds_list_read) {
    auto* l = L(g, a[0]); std::string s = a[1].toString(); LeeHex h{s}; int c0 = h.i32(), k = h.i32(); if (!l || h.mal || c0 < 301 || c0 > 303) return Value();
    std::vector<Value> r; for (; k > 0 && !h.mal; k--) r.push_back(h.val()); if (h.mal) g.warnOnce("ds_list_read: texto estropeado"); else *l = std::move(r); return Value();
}
VS_FN(ds_map_read) {
    auto* m = M(g, a[0]); std::string s = a[1].toString(); LeeHex h{s}; int c0 = h.i32(), k = h.i32(); if (!m || h.mal || c0 < 401 || c0 > 403) return Value();
    std::map<std::string, Value> r; for (; k > 0 && !h.mal; k--) { std::string q = h.val().toString(); r[q] = h.val(); } if (h.mal) g.warnOnce("ds_map_read: texto estropeado"); else *m = std::move(r); return Value();
}

// ---- base64, sha1 y buffers (el juego firma sus guardados con HMAC-SHA1)
VS_FN(base64_encode) {
    static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; const std::string s = a[0].toString(); std::string o;
    for (size_t k = 0; k < s.size(); k += 3) {
        uint32_t v = (uint8_t)s[k] << 16 | (k + 1 < s.size() ? (uint8_t)s[k + 1] << 8 : 0) | (k + 2 < s.size() ? (uint8_t)s[k + 2] : 0);
        o += T[v >> 18]; o += T[v >> 12 & 63]; o += k + 1 < s.size() ? T[v >> 6 & 63] : '='; o += k + 2 < s.size() ? T[v & 63] : '=';
    }
    return Value::str(std::move(o));
}
VS_FN(base64_decode) {
    std::string o; uint32_t v = 0; int b = 0;
    for (char ch : a[0].toString()) {
        int d = ch >= 'A' && ch <= 'Z' ? ch - 'A' : ch >= 'a' && ch <= 'z' ? ch - 'a' + 26 : ch >= '0' && ch <= '9' ? ch - '0' + 52 : ch == '+' ? 62 : ch == '/' ? 63 : -1;
        if (d < 0) { if (ch == '=') break; continue; }
        v = v << 6 | (uint32_t)d; b += 6; if (b >= 8) { b -= 8; o += (char)(v >> b & 255); }
    }
    return Value::str(std::move(o));
}
static std::string sha1(std::string m) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0}; uint64_t bits = (uint64_t)m.size() * 8;
    m += (char)0x80; while (m.size() % 64 != 56) m += (char)0; for (int k = 7; k >= 0; k--) m += (char)(bits >> (k * 8));
    auto rl = [](uint32_t x, int n) { return x << n | x >> (32 - n); };
    for (size_t p = 0; p < m.size(); p += 64) {
        uint32_t w[80]; for (int k = 0; k < 16; k++) w[k] = (uint32_t)(uint8_t)m[p + k * 4] << 24 | (uint32_t)(uint8_t)m[p + k * 4 + 1] << 16 | (uint32_t)(uint8_t)m[p + k * 4 + 2] << 8 | (uint8_t)m[p + k * 4 + 3];
        for (int k = 16; k < 80; k++) w[k] = rl(w[k - 3] ^ w[k - 8] ^ w[k - 14] ^ w[k - 16], 1);
        uint32_t A = h[0], B = h[1], C = h[2], D = h[3], E = h[4];
        for (int k = 0; k < 80; k++) {
            uint32_t f = k < 20 ? (B & C) | (~B & D) : k < 40 ? B ^ C ^ D : k < 60 ? (B & C) | (B & D) | (C & D) : B ^ C ^ D, q = k < 20 ? 0x5A827999 : k < 40 ? 0x6ED9EBA1 : k < 60 ? 0x8F1BBCDC : 0xCA62C1D6;
            uint32_t t = rl(A, 5) + f + E + q + w[k]; E = D; D = C; C = rl(B, 30); B = A; A = t;
        }
        h[0] += A; h[1] += B; h[2] += C; h[3] += D; h[4] += E;
    }
    char o[41]; std::snprintf(o, sizeof o, "%08x%08x%08x%08x%08x", (unsigned)h[0], (unsigned)h[1], (unsigned)h[2], (unsigned)h[3], (unsigned)h[4]); return o;
}
VS_FN(sha1_string_utf8) { return Value::str(sha1(a[0].toString())); }
struct Buf { std::string d; size_t p = 0; int tipo = 0; bool vivo = false; };
static std::vector<Buf> gBuf;
static Buf* bf(const Value& v) { int k = v.ival(); return k >= 0 && k < (int)gBuf.size() && gBuf[k].vivo ? &gBuf[k] : nullptr; }
static int bTam(int t) { switch (t) { case 1: case 2: case 10: return 1; case 3: case 4: return 2; case 5: case 6: case 8: return 4; case 9: case 12: return 8; } return 0; }
static std::string bBytes(int t, const Value& v) {   // 1 u8, 2 s8, 3 u16, 4 s16, 5 u32, 6 s32, 8 f32, 9 f64, 10 bool, 11 string, 12 u64, 13 text
    if (t == 11 || t == 13) { std::string s = v.toString(); if (t == 11) s += (char)0; return s; }
    double d = v.num(); std::string r((size_t)bTam(t), 0); if (r.empty()) return r;
    if (t == 8) { float f = (float)d; std::memcpy(&r[0], &f, 4); } else if (t == 9) std::memcpy(&r[0], &d, 8); else { int64_t i = (int64_t)d; std::memcpy(&r[0], &i, r.size()); } return r;
}
static void bPon(Buf& b, size_t p, const std::string& s) { if (p + s.size() > b.d.size()) { if (b.tipo == 1) b.d.resize(p + s.size()); else if (p >= b.d.size()) return; } std::memcpy(&b.d[p], s.data(), std::min(s.size(), b.d.size() - p)); }
static Value bLee(const Buf& b, size_t p, int t) {
    if (t == 11 || t == 13) return Value::str(p < b.d.size() ? std::string(b.d.c_str() + p) : ""); size_t n = (size_t)bTam(t); if (!n || p + n > b.d.size()) return Value(0.0);
    const char* q = b.d.data() + p; if (t == 8) { float f; std::memcpy(&f, q, 4); return Value((double)f); } if (t == 9) { double d; std::memcpy(&d, q, 8); return Value(d); }
    uint64_t u = 0; std::memcpy(&u, q, n); if (t == 2) return Value((double)(int8_t)u); if (t == 4) return Value((double)(int16_t)u); if (t == 6) return Value((double)(int32_t)u); return Value((double)u);
}
VS_FN(buffer_create) {
    size_t k = 0; while (k < gBuf.size() && gBuf[k].vivo) k++; if (k == gBuf.size()) gBuf.emplace_back();
    gBuf[k] = Buf(); gBuf[k].d.assign((size_t)std::max(0, a[0].ival()), 0); gBuf[k].tipo = a[1].ival(); gBuf[k].vivo = true; return Value((double)k);
}
VS_FN(buffer_delete) { if (Buf* b = bf(a[0])) *b = Buf(); return Value(); }
VS_FN(buffer_tell) { Buf* b = bf(a[0]); return Value(b ? (double)b->p : 0.0); }
VS_FN(buffer_seek) { if (Buf* b = bf(a[0])) { double p = a[2].num() + (a[1].ival() == 1 ? (double)b->p : a[1].ival() == 2 ? (double)b->d.size() : 0); b->p = (size_t)std::max(0.0, p); } return Value(); }
VS_FN(buffer_write) { if (Buf* b = bf(a[0])) { std::string s = bBytes(a[1].ival(), a[2]); bPon(*b, b->p, s); b->p += s.size(); } return Value(0.0); }
VS_FN(buffer_poke) { if (Buf* b = bf(a[0])) bPon(*b, (size_t)std::max(0, a[1].ival()), bBytes(a[2].ival(), a[3])); return Value(); }
VS_FN(buffer_peek) { Buf* b = bf(a[0]); return b ? bLee(*b, (size_t)std::max(0, a[1].ival()), a[2].ival()) : Value(0.0); }
VS_FN(buffer_sha1) { Buf* b = bf(a[0]); size_t p = (size_t)std::max(0, a[1].ival()); return Value::str(b && p <= b->d.size() ? sha1(b->d.substr(p, (size_t)std::max(0, a[2].ival()))) : ""); }

// ---- fechas y archivos
static std::tm fecha(double d) { std::time_t t = (std::time_t)std::llround((d - 25569) * 86400); return *std::localtime(&t); }
VS_FN(date_get_month) { return Value((double)fecha(a[0].num()).tm_mon + 1); }
VS_FN(date_get_day) { return Value((double)fecha(a[0].num()).tm_mday); }
VS_FN(date_compare_datetime) { double d = a[0].num() - a[1].num(); return Value(std::fabs(d) < 0.5 / 86400 ? 0.0 : d < 0 ? -1.0 : 1.0); }
static std::vector<std::string> gBusca; static size_t gBuscaK = 0;
VS_FN(file_find_first) {   // solo "carpeta/*.extension", dentro de la carpeta de guardado
    gBusca.clear(); gBuscaK = 0; std::string p = a[0].toString(); for (char& ch : p) if (ch == '\\') ch = '/';
    size_t r = p.rfind('/'); std::string dir = r == std::string::npos ? "" : p.substr(0, r), pat = r == std::string::npos ? p : p.substr(r + 1); while (!dir.empty() && dir[0] == '/') dir.erase(0, 1);
    size_t as = pat.find('*'); std::string fin = as == std::string::npos ? pat : pat.substr(as + 1);
    if (DIR* d = opendir(g.savePath(dir).c_str())) {
        while (dirent* e = readdir(d)) { std::string s = e->d_name; if (s != "." && s != ".." && s.size() >= fin.size() && !s.compare(s.size() - fin.size(), fin.size(), fin)) gBusca.push_back(s); }
        closedir(d);
    }
    std::sort(gBusca.begin(), gBusca.end()); return Value::str(gBusca.empty() ? "" : gBusca[gBuscaK++]);
}
VS_FN(file_find_next) { return Value::str(gBuscaK < gBusca.size() ? gBusca[gBuscaK++] : ""); }
VS_FN(file_find_close) { gBusca.clear(); return Value(); }
VS_FN(steam_file_exists) { return Value(0.0); }
VS_FN(steam_file_delete) { return Value(0.0); }
VS_FN(steam_file_read) { return Value::str(""); }

// ---- entrada, instancias y ventana
VS_FN(io_clear) {   // lo que sigue apretado no vuelve a contar como recien apretado
    std::memset(g.in.pressed, 0, sizeof g.in.pressed); std::memset(g.in.released, 0, sizeof g.in.released); std::memset(g.in.gpPressed, 0, sizeof g.in.gpPressed); std::memset(g.in.gpReleased, 0, sizeof g.in.gpReleased);
    bool nada = g.in.down[0]; std::memset(g.in.down, 0, sizeof g.in.down); g.in.down[0] = nada; for (int k = 2; k < 256; k++) g.in.down[k] = g.in.phys[k] || g.in.virt[k]; return Value();
}
VS_FN(instance_change) {   // cambia de objeto y conserva las variables
    Instance* i = c.self; int o = a[0].ival(); if (!i || o < 0 || o >= (int)g.d.objects.size()) return Value(); bool ev = a[1].truthy();
    if (ev) g.fireEvent(i, EV_DESTROY, 0);
    std::vector<std::pair<int, Value>> v; i->vars.forEach([&](int k, const Value& q) { v.emplace_back(k, q); });
    geomTouchObj(i->obj); const auto& O = g.d.objects[o]; i->obj = o; i->vars.bind(o); for (auto& q : v) i->vars[q.first] = q.second;
    i->sprite = O.sprite; i->mask = O.mask; i->depth = O.depth; i->visible = O.visible; i->solid = O.solid; i->persistent = O.persistent; i->bbc.m = -2;
    gGeomEpoch++; geomTouchObj(o); g.byObjDirty = true; ++g.serial; if (ev) g.fireEvent(i, EV_CREATE, 0); return Value();
}
VS_FN(sprite_get_bbox_bottom) { int s = a[0].ival(); return Value(s >= 0 && s < (int)g.sprites.size() ? (double)g.sprites[s].bb : 0.0); }
VS_FN(application_get_position) {   // donde cae la imagen del juego dentro de la ventana, sin deformarla
    double w = g.appW > 0 ? g.appW : gWinW, h = g.appH > 0 ? g.appH : gWinH, e = std::min(gWinW / w, gWinH / h), x = (gWinW - w * e) / 2, y = (gWinH - h * e) / 2;
    Value r = Value::newArr(); r.set(0, 0, Value(x)); r.set(0, 1, Value(y)); r.set(0, 2, Value(x + w * e)); r.set(0, 3, Value(y + h * e)); return r;
}

// ---- caminos
static Game::RPath* cam(Game& g, const Value& v) { int k = v.ival(); return k >= 0 && k < (int)g.paths.size() ? &g.paths[k] : nullptr; }
VS_FN(path_get_x) { float x = 0, y = 0, s = 0; g.pathPos(a[0].ival(), (float)a[1].num(), x, y, s); return Value((double)x); }
VS_FN(path_get_y) { float x = 0, y = 0, s = 0; g.pathPos(a[0].ival(), (float)a[1].num(), x, y, s); return Value((double)y); }
VS_FN(path_get_number) { auto* p = cam(g, a[0]); return Value(p ? (double)p->px.size() : 0.0); }
VS_FN(path_assign) { auto *p = cam(g, a[0]), *q = cam(g, a[1]); if (p && q && p != q) { std::string s = p->name; *p = *q; p->name = s; } return Value(); }
VS_FN(draw_path) {   // absoluto: en sus coordenadas; si no, empezando en (x, y)
    auto* p = cam(g, a[0]); if (!p || p->x.empty()) return Value(); float dx = 0, dy = 0; if (!a[3].truthy()) { dx = (float)a[1].num() - p->x[0]; dy = (float)a[2].num() - p->y[0]; }
    for (size_t k = 1; k < p->x.size(); k++) gfx::line(p->x[k - 1] + dx, p->y[k - 1] + dy, p->x[k] + dx, p->y[k] + dy, g.drawColour, g.drawColour, (float)g.drawAlpha, 1); return Value();
}

// ---- dibujo
VS_FN(gpu_set_blendenable) { if (a[0].truthy()) gfx::setBlend(g.blendMode); else gfx::setBlendExt(2, 1); return Value(); }   // sin mezcla: uno, cero
VS_FN(gpu_set_blendmode_ext_sepalpha) { gfx::setBlendExt(a[0].ival(), a[1].ival()); return Value(); }
NADA(gpu_set_alphatestenable)   // el umbral por defecto es 0: solo descartaria pixeles invisibles
VS_FN(gpu_set_fog) { gfx::setFog(a[0].truthy(), (uint32_t)a[1].ival() & 0xFFFFFF); return Value(); }
VS_FN(draw_triangle_color) {
    float xy[6]; for (int k = 0; k < 6; k++) xy[k] = (float)a[k].num(); uint32_t cc[3] = {col(a[6]), col(a[7]), col(a[8])}; float d = (float)g.drawAlpha, al[3] = {d, d, d};
    if (a[9].truthy()) for (int k = 0; k < 3; k++) { int q = (k + 1) % 3; gfx::line(xy[k * 2], xy[k * 2 + 1], xy[q * 2], xy[q * 2 + 1], cc[k], cc[q], d, 1); } else gfx::tris(-1, 3, xy, nullptr, cc, al);
    return Value();
}
VS_FN(draw_line_width_color) { gfx::line((float)a[0].num(), (float)a[1].num(), (float)a[2].num(), (float)a[3].num(), col(a[5]), col(a[6]), (float)g.drawAlpha, (float)a[4].num()); return Value(); }
VS_FN(draw_ellipse_color) {
    const int N = 24; double x = (a[0].num() + a[2].num()) / 2, y = (a[1].num() + a[3].num()) / 2, rx = std::fabs(a[2].num() - a[0].num()) / 2, ry = std::fabs(a[3].num() - a[1].num()) / 2;
    uint32_t c1 = col(a[4]), c2 = col(a[5]), cc[N * 3]; float xy[N * 6], al[N * 3], d = (float)g.drawAlpha; bool borde = a[6].truthy();
    for (int k = 0; k < N; k++) {
        double p = k * 2 * M_PI / N, q = (k + 1) * 2 * M_PI / N; float v[6] = {(float)x, (float)y, (float)(x + rx * std::cos(p)), (float)(y + ry * std::sin(p)), (float)(x + rx * std::cos(q)), (float)(y + ry * std::sin(q))};
        if (borde) { gfx::line(v[2], v[3], v[4], v[5], c2, c2, d, 1); continue; }
        std::memcpy(xy + k * 6, v, sizeof v); cc[k * 3] = c1; cc[k * 3 + 1] = cc[k * 3 + 2] = c2; al[k * 3] = al[k * 3 + 1] = al[k * 3 + 2] = d;
    }
    if (!borde) gfx::tris(-1, N * 3, xy, nullptr, cc, al); return Value();
}
VS_FN(draw_sprite_tiled) {   // solo las copias que se ven
    int s = a[0].ival(); if (s < 0 || s >= (int)g.sprites.size() || g.sprites[s].w <= 0 || g.sprites[s].h <= 0) return Value(); const double w = g.sprites[s].w, h = g.sprites[s].h, ox = g.sprites[s].ox, oy = g.sprites[s].oy;
    double r[4]; if (!gfx::cameraRect(r)) { r[0] = r[1] = 0; r[2] = g.roomW; r[3] = g.roomH; }
    double x0 = a[2].num() - ox, y0 = a[3].num() - oy; x0 -= std::ceil((x0 - r[0]) / w) * w; y0 -= std::ceil((y0 - r[1]) / h) * h;
    for (double y = y0; y < r[3]; y += h) for (double x = x0; x < r[2]; x += w) g.drawSpriteFrame(s, a[1].num(), x + ox, y + oy, 1, 1, 0, 0xFFFFFF, g.drawAlpha);
    return Value();
}

// ---- capas de fondo: solo las tocan los guiones de compatibilidad, que en este juego nadie llama con un fondo
#define CAPA(f) VS_FN(f) { g.warnOnce(#f " sin efecto"); return Value(-1.0); }
CAPA(layer_create) CAPA(layer_destroy) CAPA(layer_depth) CAPA(layer_x) CAPA(layer_y) CAPA(layer_hspeed) CAPA(layer_vspeed) VS_FN(layer_get_name) { return Value::str(""); }
CAPA(layer_background_create) CAPA(layer_background_visible) CAPA(layer_background_htiled) CAPA(layer_background_vtiled) CAPA(layer_background_xscale)
CAPA(layer_background_yscale) CAPA(layer_background_stretch) CAPA(layer_background_blend) CAPA(layer_background_alpha)
} // namespace vs
