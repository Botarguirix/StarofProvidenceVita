#include <unordered_map>
#include <map>
// Modos de prueba de rendimiento (archivos en la carpeta save/; no afectan al juego normal si no existen):
//   tour.txt   recorrido: primera linea "FRAMES n" (opcional, 360 por defecto) y luego una sala por linea. Cuando se
//              llega a una sala de juego, salta a cada sala de la lista y se queda n frames. Al salir de cada una
//              escribe una linea [recorrido] con fps, peor frame, frames de mas de 16,7 ms e instancias.
//   stress.txt estres: "SALA CADA_FRAMES CUANTOS MAXIMO OBJ1 [OBJ2 ...]". En SALA crea CUANTOS enemigos cada
//              CADA_FRAMES frames junto al jugador (alternando los objetos) hasta MAXIMO, y por cada tanda escribe una
//              linea [estres] con el coste medido.
//   monkey     botones al azar en las salas de juego (prueba de estabilidad de cada personaje)
//   unlockchars  personajes desbloqueados en la seleccion (global.unlock_char = 1 en cada frame)
//   bossrush.txt  Boss Rush de prueba: "SALA FRAMES JEFE1 JEFE2 ...". Va a SALA y saca los jefes de uno en uno
//              (FRAMES frames cada uno, con monkey y godmode tiene combate real). Linea [jefe] por cada uno: coste,
//              frames perdidos, instancias, si sigue vivo y avisos nuevos.
//   godmode    el jugador no muere en combate: hp a 999999 en cada frame (un foso si puede matarlo; el
//              recorrido sigue en la sala siguiente). OJO: el autoguardado puede guardar ese hp: restaurar las partidas. (Reiniciar tambien el contador "death"
//              dejaba al jugador atrapado en un bucle de golpes que repetia un sonido sin parar.)
#include "debugtour.h"
#include "runtime.h"
#include "gfx.h"
#include "yyc.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <cstdlib>
#include <dirent.h>

namespace vs {
extern int gWinW, gWinH;   // fn_draw.cpp
extern long gWarnCount;   // vm.cpp: avisos distintos emitidos
extern bool gMomoDraw;    // fn_draw.cpp: Momodora (ruta mixta)
void geomTouchObj(int obj); extern uint64_t gGeomEpoch;   // runtime.cpp

extern int gTextoFuente; extern double gTextoMult;
std::string gVerInstObj;   // save/verinst_XX: objeto cuyas instancias se anotan
std::string gLogColObj;   // objeto cuyas colisiones se anotan (runtime.cpp)
namespace {
struct Stats {
    int frames = 0, over = 0, maxInst = 0;
    double cpuSum = 0, cpuMax = 0, stepSum = 0, stepMax = 0, drawSum = 0, drawMax = 0, frameMax = 0, entryMax = 0, wallSum = 0;
    void add(double step, double draw, double frame, int inst, bool entry) {
        double cpu = step + draw;
        if (entry) { entryMax = std::max(entryMax, std::max(cpu, frame)); return; }
        frames++; wallSum += frame; cpuSum += cpu; stepSum += step; drawSum += draw;
        cpuMax = std::max(cpuMax, cpu); stepMax = std::max(stepMax, step); drawMax = std::max(drawMax, draw);
        frameMax = std::max(frameMax, frame);
        if (frame > 17.5) over++;   // un frame de vsync son 16,7 ms; >17,5 = se perdio al menos un refresco
        maxInst = std::max(maxInst, inst);
    }
};
const int kEntryFrames = 20;   // los primeros frames de cada sala/tanda se cuentan aparte (carga)

bool gGod = false; bool gMonkey = false; bool gUnlockChars = false; int gVarUnlockChar = -1; int gVarHp = -1, gVarHpMax = -1, gVarDeath = -1, gObjPlayer = -1;
// recorrido
std::vector<std::string> gTour; int gTourFrames = 360; int gTourIdx = -1; int gTourAt = 0; Stats gTourSt; bool gTourOn = false;
// estres
struct StressCfg { std::string room; int every = 300, add = 2, max = 60; std::vector<int> objs; } gStress; bool gStressOn = false;
int gStressCount = 0, gStressAt = -1, gStressNext = 0; Stats gStressSt; uint32_t gRand = 12345;

bool isMenuRoom(const std::string& n) {
    if (gMomoDraw) {   // Momodora: menus, intro, creditos y salas de prueba o descartadas
        static const char* mm[] = {"rmInit", "rmMenu", "rmIntro", "rmCellsTest", "rmDev01", "rmDev02"};
        for (const char* m : mm) if (n == m) return true;
        return n.compare(0, 6, "rmTest") == 0 || n.compare(0, 11, "rmStaffRoll") == 0 || n.find("_OLD") != std::string::npos
            || (n.size() > 3 && n.compare(n.size() - 3, 3, "Old") == 0) || n.find("Debug") != std::string::npos;
    }
    static const char* menus[] = {"start_game", "status_room", "control_room", "store_room", "spell_room", "eqp_room", "profile_room",
                                  "lore_room", "char_room", "death_room", "after_life", "attract_room", "ship_room", "ending_room", "end_demo"};
    for (const char* m : menus) if (n == m) return true;
    return false;
}
int roomByName(Game& g, const std::string& n) { for (size_t r = 0; r < g.d.rooms.size(); r++) if (g.d.rooms[r].name == n) return (int)r; return -1; }
int objByName(Game& g, const std::string& n) { for (size_t o = 0; o < g.d.objects.size(); o++) if (g.d.objects[o].name == n) return (int)o; return -1; }
int varByName(Game& g, const char* n) { for (size_t v = 0; v < g.d.varNames.size(); v++) if (g.d.varNames[v] == n) return (int)v; return -1; }
bool fileExists(const std::string& p) { if (FILE* f = std::fopen(p.c_str(), "r")) { std::fclose(f); return true; } return false; }
// Archivos de prueba en save/: vale el nombre exacto ("godmode", "keys.txt") o con un sufijo "_loquesea" antes de la
// extension ("godmode_0815", "keys_0815.txt"). vita-agent no deja volver a crear un archivo en una ruta de la que antes
// movio otro (la subida dice "completa" pero el archivo no aparece): cada prueba sube los suyos con nombres nuevos.
std::vector<std::string> gSaveList; std::string gSaveListDir;
std::string testPath(const std::string& dir, const std::string& base) {
#ifdef VS_PUBLICO
    (void)dir; (void)base; return "";   // build publico: sin modos de prueba (modo sin morir, saltos de sala, objetos creados)
#endif
    if (fileExists(dir + "/" + base)) return dir + "/" + base;
    if (gSaveListDir != dir) {
        gSaveListDir = dir; gSaveList.clear();
        if (DIR* d = opendir(dir.c_str())) { while (dirent* e = readdir(d)) gSaveList.push_back(e->d_name); closedir(d); }
        std::sort(gSaveList.begin(), gSaveList.end());
    }
    size_t dot = base.rfind('.'); std::string stem = base.substr(0, dot), ext = dot == std::string::npos ? "" : base.substr(dot);
    for (auto it = gSaveList.rbegin(); it != gSaveList.rend(); ++it) {   // el mas reciente por nombre
        const std::string& n = *it;
        // "_off_" / "_old_": archivos apagados a proposito (renombrados) o restos de subidas: no cuentan como activos
        if (n.find("_off_") != std::string::npos || n.find("_old_") != std::string::npos) continue;
        if (ext.empty() && n.find('.') != std::string::npos) continue;   // "gpudebug" no es "gpudebug_0125.log"
        if (n.size() > stem.size() + 1 + ext.size() && n.compare(0, stem.size() + 1, stem + "_") == 0 &&
            n.compare(n.size() - ext.size(), ext.size(), ext) == 0) return dir + "/" + n;
    }
    return "";
}
bool testExists(const std::string& dir, const std::string& base) { return !testPath(dir, base).empty(); }
}  // namespace (reabierto abajo)
bool testFileExists(const std::string& dir, const std::string& base) { return testExists(dir, base); }
std::string testFilePath(const std::string& dir, const std::string& base) { return testPath(dir, base); }
namespace {

void logStats(const char* tag, const std::string& what, const Stats& s) {
    if (s.frames == 0) { logf("%s %s: sin frames medidos\n", tag, what.c_str()); return; }
    double cpu = s.cpuSum / s.frames;
    const char* lim = s.over == 0 ? "[OK]" : (s.stepSum > s.drawSum ? "[CPU-bound]" : "[CPU-bound dibujo]");
    double steps = s.wallSum > 0 ? s.frames * 1000.0 / s.wallSum : 0;   // pasos de logica por segundo (60 = velocidad normal)
    logf("%s %s %s | %.0f pasos/s | %d frames, %d perdidos (%.1f%%) | cpu media %.1f ms, max %.1f | logica %.1f/%.1f | dibujo %.1f/%.1f | peor frame %.1f ms | entrada %.0f ms | instancias %d\n",
         tag, lim, what.c_str(), steps, s.frames, s.over, 100.0 * s.over / s.frames, cpu, s.cpuMax, s.stepSum / s.frames, s.stepMax,
         s.drawSum / s.frames, s.drawMax, s.frameMax, s.entryMax, s.maxInst);
}

// Monkey: botones al azar (moverse, saltar, atacar, magia, bloquear) para ejercitar el codigo de cada personaje en
// todas las salas. Nunca pausa ni mapa. Mando: botones 0 salto, 1 bloqueo, 2 ataque, 3 ataque 2, 7 magia, 14/15
// izquierda/derecha; teclado (PC): flechas, D, A, S, W.
struct Monkey { int dir = 0, dirLeft = 0; int hold[8] = {}; } gMk;
uint32_t mkRand() { gRand = gRand * 1103515245u + 12345u; return gRand >> 16; }
void monkeyStep(Game& g) {
    auto& in = g.in;
    if (gMk.dirLeft-- <= 0) { gMk.dir = (int)(mkRand() % 3) - 1; gMk.dirLeft = 30 + (int)(mkRand() % 90); }
    const int btn[5] = {0, 1, 2, 3, 7}; const int key[5] = {38, 65, 68, 87, 83};
    const int chance[5] = {40, 120, 8, 30, 90};   // 1 de cada N frames empieza a pulsarlo
    for (int k = 0; k < 5; k++) {
        if (gMk.hold[k] > 0) gMk.hold[k]--;
        else if (mkRand() % chance[k] == 0) gMk.hold[k] = 2 + (int)(mkRand() % (k == 1 ? 40 : 8));
    }
    // magia + bloqueo a la vez abre el menu de hechizos (general_control Step): nunca juntos
    if (gMk.hold[1] > 0 && gMk.hold[4] > 0) gMk.hold[4] = 0;
    auto setKey = [&](int kc, bool on) { in.down[kc] = on; in.pressed[kc] = on && !in.prev[kc]; in.released[kc] = !on && in.prev[kc]; };
    for (int k = 0; k < 5; k++) { in.gpBtn[btn[k]] = gMk.hold[k] > 0; setKey(key[k], gMk.hold[k] > 0); }
    in.gpBtn[14] = gMk.dir < 0; in.gpBtn[15] = gMk.dir > 0; in.gpAxis[0] = (float)gMk.dir;
    setKey(37, gMk.dir < 0); setKey(39, gMk.dir > 0);
}

// ---- Teclas programadas (save/keys.txt), lo mismo que --key / --onroom del PC pero en cualquier plataforma.
// Codigo 256+N = boton N del mando (265 = Start).
// Lineas: "at FRAME TECLA" o "onroom SALA RETRASO TECLA" (codigos de tecla de GMS: 68 = D, 39 = derecha, 13 = Enter).
// Cada linea se dispara una sola vez (onroom: RETRASO frames despues de entrar en SALA).
struct KeyEv { bool onroom = false, pos = false, crear = false; int obj = -1; int room = -1, at = 0, key = 0, x = 0, y = 0; bool done = false; };
std::vector<KeyEv> gKeys; int gKeyHold[288] = {}; int gKeysRoomAt = -1, gKeysLastRoom = -1;
void keysInit(Game& g, const std::string& saveDir) {
    {   // save/textofuente_XX: "INDICE_FUENTE MULTIPLICADOR" para los menus del runner
        std::string tp = testPath(saveDir, "textofuente");
        if (!tp.empty()) if (FILE* tf = std::fopen(tp.c_str(), "r")) { int fi = -1; double m = 1; if (std::fscanf(tf, "%d %lf", &fi, &m) >= 1) { gTextoFuente = fi; gTextoMult = m; } std::fclose(tf); }
    }
    if (const char* si = std::getenv("VS_SALAINFO")) {   // pruebas (PC): fondos, color y vistas de una sala
        for (auto& r : g.d.rooms) if (r.name == si || !strcmp(si, "*")) {
            logf("[salainfo] %s %ux%u drawbg %d flags %x bgcolor %06x insts %d tiles %d%c", r.name.c_str(), r.w, r.h, (int)r.drawbg, r.flags, r.bgcolor, (int)r.insts.size(), (int)r.tiles.size(), 10);
            for (auto& bg : r.bgs) logf("[salainfo]   fondo en %d prim %d bg %d %s pos %d,%d tile %d,%d vel %d,%d estirar %d%c", (int)bg.enabled, (int)bg.foreground, bg.bg, bg.bg >= 0 && bg.bg < (int)g.d.backgrounds.size() ? g.d.backgrounds[bg.bg].name.c_str() : "-", bg.x, bg.y, (int)bg.htiled, (int)bg.vtiled, bg.hspeed, bg.vspeed, (int)bg.stretch, 10);
            std::map<std::string, int> cnt; for (auto& in : r.insts) if (in.obj >= 0) cnt[g.d.objects[in.obj].name]++;
            std::string t; for (auto& kv : cnt) t += kv.first + "x" + std::to_string(kv.second) + " "; logf("[salainfo]   objetos: %s%c", t.c_str(), 10);
        }
    }
    if (const char* sc = std::getenv("VS_SALASCON")) {   // pruebas (PC): salas que traen (en su definicion) alguno de esos objetos "a,b,c"
        std::string l = sc; size_t q = 0; std::vector<int> ids;
        while (q <= l.size()) { size_t w = l.find(',', q); if (w == std::string::npos) w = l.size(); int o = objByName(g, l.substr(q, w - q)); if (o >= 0) ids.push_back(o); q = w + 1; }
        for (auto& r : g.d.rooms) for (auto& bg : r.bgs) if (bg.enabled && bg.foreground) logf("[salascon] %s: fondo en primer plano bg %d %s (%d,%d) vel %d,%d%c", r.name.c_str(), bg.bg, bg.bg >= 0 && bg.bg < (int)g.d.backgrounds.size() ? "" : "?", bg.x, bg.y, bg.hspeed, bg.vspeed, 10);
        for (auto& r : g.d.rooms) { std::string t; for (auto& in : r.insts) for (int o : ids) if (in.obj == o) { t += " " + g.d.objects[o].name; break; } if (!t.empty()) logf("[salascon] %s:%s%c", r.name.c_str(), t.c_str(), 10); }
    }
    {   // save/verinst_XX (texto: nombre del objeto)
        std::string vp = testPath(saveDir, "verinst");
        if (!vp.empty()) if (FILE* vf = std::fopen(vp.c_str(), "r")) { char nb[128] = {}; if (std::fscanf(vf, "%127s", nb) == 1) gVerInstObj = nb; std::fclose(vf); }
    }
    {   // save/logcol_XX (texto: nombre del objeto): anota sus colisiones (como VS_LOGCOL del PC)
        std::string lp = testPath(saveDir, "logcol");
        if (!lp.empty()) if (FILE* lf = std::fopen(lp.c_str(), "r")) { char nb[128] = {}; if (std::fscanf(lf, "%127s", nb) == 1) gLogColObj = nb; std::fclose(lf); }
    }
    FILE* f = std::fopen(testPath(saveDir, "keys.txt").c_str(), "r");
    if (!f) return;
    char w[128], room[128], ob2[128];
    while (std::fscanf(f, "%127s", w) == 1) {
        KeyEv e;
        if (!std::strcmp(w, "at") && std::fscanf(f, "%d %d", &e.at, &e.key) == 2) gKeys.push_back(e);
        else if (!std::strcmp(w, "pos") && std::fscanf(f, "%127s %d %d %d", room, &e.at, &e.x, &e.y) == 4) {   // pos SALA RETRASO X Y: mueve a oPlayer
            e.onroom = true; e.pos = true; e.room = roomByName(g, room);
            if (e.room >= 0) gKeys.push_back(e); else logf("[teclas] sala desconocida: %s%c", room, 10);
        }
        else if (!std::strcmp(w, "crear") && std::fscanf(f, "%127s %d %127s %d %d", room, &e.at, ob2, &e.x, &e.y) == 5) {   // crear SALA RETRASO OBJETO X Y
            e.onroom = true; e.crear = true; e.room = roomByName(g, room); e.obj = objByName(g, ob2);
            if (e.room >= 0 && e.obj >= 0) gKeys.push_back(e); else logf("[teclas] crear: sala u objeto desconocido%c", 10);
        }
        else if (!std::strcmp(w, "onroom") && std::fscanf(f, "%127s %d %d", room, &e.at, &e.key) == 3) {
            e.onroom = true; e.room = roomByName(g, room);
            if (e.room >= 0) gKeys.push_back(e); else logf("[teclas] sala desconocida: %s\n", room);
        }
    }
    std::fclose(f);
    logf("[teclas] %d pulsaciones programadas\n", (int)gKeys.size());
}
void keysStep(Game& g) {
    if (const char* hj = std::getenv("VS_HIJOS")) {   // pruebas: objetos cuyo padre es ese
        static bool hecho = false; int o = objByName(g, hj);
        if (!hecho && o >= 0) { hecho = true; std::string l; for (size_t k = 0; k < g.d.objects.size(); k++) if (g.d.objects[k].parent == o) l += g.d.objects[k].name + "(" + std::to_string(k) + ") "; logf("[hijos] %s (%d): %s%c", hj, o, l.c_str(), 10); }
    }
    const char* obv = std::getenv("VS_VERINST"); if (!obv && !gVerInstObj.empty()) obv = gVerInstObj.c_str();
    if (const char* ob = obv) {   // pruebas (PC o save/verinst_XX): estado de las instancias de un objeto en cada frame que cambia (alarmas, posicion)
        static std::string ult; int o = objByName(g, ob);
        if (o >= 0) for (Instance* in : g.instancesOf(o)) {
            char b[200]; std::snprintf(b, sizeof b, "x %g y %g a0 %g a1 %g a2 %g a3 %g spr %d img %g", (double)in->x, (double)in->y, (double)in->alarm[0], (double)in->alarm[1], (double)in->alarm[2], (double)in->alarm[3], in->sprite, (double)in->image_index);
            if (ult != b) { ult = b; logf("[inst] f%d %s id %d %s%c", g.frame, ob, in->id, b, 10); }
        }
    }
    if (const char* bus = std::getenv("VS_BUSCAR")) {   // pruebas (PC): anota las salas que tienen una instancia de ese objeto (nombre exacto)
        static int ult = -1;
        if (g.room != ult && g.frame > 2) { ult = g.room; int n = 0; for (auto& p : g.insts) if (p->alive && g.d.objects[p->obj].name == bus) { n++; logf("[buscar] %s: %s (obj %d) en %g,%g%c", g.d.rooms[g.room].name.c_str(), bus, p->obj, (double)p->x, (double)p->y, 10); } }
    }
    if (gKeys.empty()) return;
    if (g.room != gKeysLastRoom) { gKeysLastRoom = g.room; gKeysRoomAt = g.frame; }
    for (auto& e : gKeys) {
        if (e.done) continue;
        bool fire = e.onroom ? (g.room == e.room && g.frame - gKeysRoomAt >= e.at) : g.frame >= e.at;
        if (fire && e.crear) { e.done = true; if (Instance* n = g.createInstance(e.x, e.y, e.obj); n && g.d.objects[e.obj].name == "obj_laser") { n->setDirection(90); n->setSpeed(8); } logf("[teclas] frame %d creado %s en %d,%d%c", g.frame, g.d.objects[e.obj].name.c_str(), e.x, e.y, 10); continue; }
        if (fire && e.pos) {
            e.done = true; int o = objByName(g, "oPlayer");
            if (o >= 0) for (Instance* in : g.instancesOf(o)) { in->x = e.x; in->y = e.y; geomTouchObj(in->obj); gGeomEpoch++; }
            logf("[teclas] frame %d oPlayer a %d,%d%c", g.frame, e.x, e.y, 10); continue;
        }
        if (fire) { e.done = true; if (e.key > 0 && e.key < 288) gKeyHold[e.key] = 6; logf("[teclas] frame %d tecla %d\n", g.frame, e.key); }
    }
    // como una tecla fisica: entra en el siguiente inputBeginFrame (tambien vk_anykey, que pide el titulo)
    for (int k = 1; k < 288; k++) {
        bool* dst = k < 256 ? &g.in.phys[k] : &g.in.gpBtn[k - 256];
        if (k >= 256 && gKeyHold[k] > 0) g.in.gpConnected = true;
        if (gKeyHold[k] > 0) { *dst = true; if (--gKeyHold[k] == 0) gKeyHold[k] = -1; }
        else if (gKeyHold[k] < 0) { *dst = false; gKeyHold[k] = 0; }
    }
}

// ---- Boss Rush de prueba
// bossrush.txt, dos formatos:
//   "SALA FRAMES JEFE1 JEFE2 ..."          todos los jefes en la misma sala (la Arena del pueblo, 19-11)
//   "salas FRAMES" + lineas "JEFE SALA"     cada jefe en su propia sala de combate (decision del usuario, 20-11)
struct BossRush { int frames = 1800; std::vector<int> objs, rooms; int idx = -1, at = 0, enteredAt = -1, lastRoom = -1; long warn0 = 0; Stats st; } gBR;
bool gBROn = false;
std::string gBRSaveDir;
void bossRushInit(Game& g, const std::string& saveDir) {
    gBRSaveDir = saveDir;
    FILE* f = std::fopen(testPath(saveDir, "bossrush.txt").c_str(), "r");
    if (!f) return;
    char room[128], ob[128];
    if (std::fscanf(f, "%127s %d", room, &gBR.frames) == 2) {
        if (!std::strcmp(room, "salas")) {
            while (std::fscanf(f, "%127s %127s", ob, room) == 2) {
                int o = objByName(g, ob), r = roomByName(g, room);
                if (o >= 0 && r >= 0) { gBR.objs.push_back(o); gBR.rooms.push_back(r); }
                else logf("[jefe] desconocido: %s en %s\n", ob, room);
            }
        } else {
            int r = roomByName(g, room);
            while (std::fscanf(f, "%127s", ob) == 1) {
                int o = objByName(g, ob);
                if (o >= 0 && r >= 0) { gBR.objs.push_back(o); gBR.rooms.push_back(r); } else logf("[jefe] objeto desconocido: %s\n", ob);
            }
        }
    }
    std::fclose(f);
    gBROn = !gBR.objs.empty();
    if (gBROn) logf("[jefe] Boss Rush de prueba: %d jefes, %d frames cada uno\n", (int)gBR.objs.size(), gBR.frames);
}
void bossRushStep(Game& g) {
    if (!gBROn || g.pendingRoom >= 0) return;
    const std::string& rn = g.d.rooms[g.room].name;
    if (g.room != gBR.lastRoom) { gBR.lastRoom = g.room; gBR.enteredAt = g.frame; }
    if (gBR.idx < 0) {
        if (isMenuRoom(rn) || g.frame < 60) return;
        gBR.idx = 0; gBR.at = 0;
    }
    int target = gBR.rooms[gBR.idx], o = gBR.objs[gBR.idx];
    if (g.room != target) {   // a la sala del jefe (o de vuelta, si una puerta o una muerte lo saca)
        if (gBR.at != 0) logf("[jefe] %s: el jugador salio de %s, se repite\n", g.d.objects[o].name.c_str(), g.d.rooms[target].name.c_str());
        gBR.at = 0; g.pendingRoom = target; return;
    }
    if (gBR.at == 0) {
        if (g.frame - gBR.enteredAt < 90) return;   // que la sala termine de cargar y de colocar a todos
        Instance* pl = gObjPlayer >= 0 ? g.firstOf(gObjPlayer) : nullptr;
        if (pl) {   // dentro de los limites de la sala
            pl->x = std::max(48.0, std::min((double)pl->x, (double)g.roomW - 48));
            pl->y = std::max(48.0, std::min((double)pl->y, (double)g.roomH - 96));
        }
        double px = pl ? pl->x : g.roomW / 2.0, py = pl ? pl->y : g.roomH / 2.0;
        gBR.warn0 = gWarnCount;
        logf("[jefe] sale %s en %s\n", g.d.objects[o].name.c_str(), rn.c_str());
        double bx = px + 220 < g.roomW - 64 ? px + 220 : px - 220;
        bool placed = false; for (Instance* i : g.instancesOf(o)) if (i->alive) placed = true;
        if (placed) logf("[jefe] %s ya esta colocado en la sala: no se crea otro\n", g.d.objects[o].name.c_str());
        else g.createInstance(bx, py - 60, o, true);
        gBR.at = g.frame; gBR.st = Stats{};
        return;
    }
    static std::string brCrea = [] { const char* e = std::getenv("VS_BRCREA"); if (e) return std::string(e);
        char w[160] = {0}; if (FILE* f = std::fopen(testPath(gBRSaveDir, "brcrea").c_str(), "r")) { if (std::fscanf(f, "%159s", w) != 1) w[0] = 0; std::fclose(f); } return std::string(w); }();
    if (!brCrea.empty()) {   // pruebas: VS_BRCREA o save/brcrea "DT:OBJETO:N:CADA" crea N instancias junto al jugador a los DT frames del jefe, y cada CADA frames
        const char* cr = brCrea.c_str();
        static int dt = -1, n = 1, cada = 0, obj = -2;
        if (obj == -2) { char on[128] = {0}; obj = -1;
            if (std::sscanf(cr, "%d:%127[^:]:%d:%d", &dt, on, &n, &cada) >= 2) obj = objByName(g, on);
            logf("[jefe] VS_BRCREA %s -> objeto %d%c", cr, obj, 10); }
        int t = g.frame - gBR.at;
        if (obj >= 0 && t >= dt && (t == dt || (cada > 0 && (t - dt) % cada == 0))) {
            Instance* pl = gObjPlayer >= 0 ? g.firstOf(gObjPlayer) : nullptr;
            double px = pl ? pl->x : g.roomW / 2.0, py = pl ? pl->y : g.roomH / 2.0;
            for (int k = 0; k < n; k++) g.createInstance(px - 60 + 60 * (k % 3), py - 16, obj, true);
            logf("[jefe] VS_BRCREA: %d instancias en el frame %d%c", n, g.frame, 10);
        }
    }
    if (g.frame - gBR.at >= gBR.frames) {   // cerrar el jefe actual
        int alive = 0;
        for (Instance* i : g.instancesOf(o)) if (i->alive) alive++;
        logStats("[jefe]", std::to_string(gBR.idx + 1) + "/" + std::to_string(gBR.objs.size()) + " " + g.d.objects[o].name + " en " + rn +
                 (alive ? " (sigue vivo)" : " (derrotado)") + " avisos nuevos " + std::to_string(gWarnCount - gBR.warn0), gBR.st);
        for (Instance* i : g.instancesOf(o)) if (i->alive) g.destroyInstance(i, false);
        gBR.idx++; gBR.at = 0;
        if (gBR.idx >= (int)gBR.objs.size()) { logf("[jefe] Boss Rush terminado\n"); gBROn = false; }
    }
}
} // namespace

std::string gSaveDir; double gLastStep = 0, gLastDraw = 0;
void cheatsInit(Game& g);
void debugTourInit(Game& g, const std::string& saveDir) {
    gSaveDir = saveDir;
    { void logrosPrecarga(const std::string&); logrosPrecarga(g.dataDir); }
    gGod = testExists(saveDir, "godmode");
    gMonkey = testExists(saveDir, "monkey");
    bossRushInit(g, saveDir);
    keysInit(g, saveDir);
    { extern int gGpuDebug; extern std::string gGpuDbgRoom; if (testExists(saveDir, "gpudebug")) { gGpuDebug = 120;
        if (FILE* f = std::fopen(testPath(saveDir, "gpudebug").c_str(), "r")) { char w[128]; if (std::fscanf(f, "%127s", w) == 1) gGpuDbgRoom = w; std::fclose(f); }   // primera palabra: solo esa sala
        logf("[prueba] gpudebug: eventos Draw de los primeros 60 frames de cada sala en save/gpudebug.log%c", 10); } }
    if (FILE* f = std::fopen(testPath(saveDir, "sindibujo").c_str(), "r")) {   // diagnostico: objetos sin evento Draw
        extern std::vector<int> gSinDibujo, gSinDibujoSub; char w[128];
        while (std::fscanf(f, "%127s", w) == 1) {   // "OBJETO" (todos sus Draw) u "OBJETO:SUBTIPO" (oMain:77 = solo Post Draw)
            int sub = -1; if (char* c = std::strchr(w, ':')) { *c = 0; sub = std::atoi(c + 1); }
            int o = objByName(g, w); if (o >= 0) { gSinDibujo.push_back(o); gSinDibujoSub.push_back(sub); logf("[prueba] sin Draw: %s subtipo %d%c", w, sub, 10); }
        }
        std::fclose(f);
    }
    if (testExists(saveDir, "gfxcheck") || std::getenv("VS_GFXCHECK")) { gfx::gGfxCheck = true; logf("[prueba] comprobacion de vertices y uniformes activa%c", 10); }
    if (testExists(saveDir, "sincopia")) { gfx::gNoSelfCopy = true; logf("[prueba] sin copia previa al dibujar una superficie sobre si misma%c", 10); }
    { extern int gDrawDebug; if (testExists(saveDir, "drawdebug")) gDrawDebug = 400; }
    if (testExists(saveDir, "drawdebug")) gfx::gUploadDebug = true;
    gUnlockChars = testExists(saveDir, "unlockchars"); gVarUnlockChar = varByName(g, "unlock_char");
    if (gUnlockChars) logf("[prueba] personajes desbloqueados (global.unlock_char = 1, variable %d)\n", gVarUnlockChar);
    gVarHp = varByName(g, "hp"); gVarHpMax = varByName(g, "hp_max"); gVarDeath = varByName(g, "death"); gObjPlayer = objByName(g, "player_wyatt"); if (gObjPlayer < 0) gObjPlayer = objByName(g, "oPlayer");
    cheatsInit(g);
    if (gGod) logf("[prueba] modo sin morir activo (hp=%d hp_max=%d jugador=%d)\n", gVarHp, gVarHpMax, gObjPlayer);
    if (FILE* f = std::fopen(testPath(saveDir, "tour.txt").c_str(), "r")) {
        char w[128];
        while (std::fscanf(f, "%127s", w) == 1) {
            if (!std::strcmp(w, "FRAMES")) { int n; if (std::fscanf(f, "%d", &n) == 1) gTourFrames = std::max(60, n); continue; }
            if (!std::strcmp(w, "DESDE")) { int n; if (std::fscanf(f, "%d", &n) == 1 && n > 1 && n <= (int)gTour.size()) gTour.erase(gTour.begin(), gTour.begin() + (n - 1)); continue; }
            if (roomByName(g, w) >= 0) gTour.push_back(w); else logf("[recorrido] sala desconocida: %s\n", w);
        }
        std::fclose(f);
        gTourOn = !gTour.empty();
        if (gTourOn) logf("[recorrido] %d salas, %d frames cada una (%.0f min)\n", (int)gTour.size(), gTourFrames, gTour.size() * gTourFrames / 3600.0);
    }
    if (FILE* f = std::fopen(testPath(saveDir, "stress.txt").c_str(), "r")) {
        char room[128], ob[128];
        if (std::fscanf(f, "%127s %d %d %d", room, &gStress.every, &gStress.add, &gStress.max) == 4) {
            gStress.room = room;
            while (std::fscanf(f, "%127s", ob) == 1) { int o = objByName(g, ob); if (o >= 0) gStress.objs.push_back(o); else logf("[estres] objeto desconocido: %s\n", ob); }
            gStressOn = !gStress.objs.empty() && roomByName(g, room) >= 0;
            if (gStressOn) logf("[estres] en %s: %d enemigos cada %d frames hasta %d (%d tipos)\n", room, gStress.add, gStress.every, gStress.max, (int)gStress.objs.size());
        }
        std::fclose(f);
    }
}

void cheatsStep(Game& g);
// Vita: la lectura del mando pisa gpBtn en cada frame antes de inputBeginFrame, asi que lo inyectado por keysStep (que llega
// despues) nunca se veia. Se llama justo despues de leer el mando: reaplica los botones del mando que keys.txt mantiene pulsados.
void keysApplyPad(Game& g) {
    for (int k = 256; k < 288; k++) if (gKeyHold[k] > 0) { g.in.gpBtn[k - 256] = true; g.in.gpConnected = true; }
}
// Iconos de boton: el juego trae los de PlayStation (los usaria en "PS4" y "VITA"), pero el binario del Mac elige los de Xbox o los de
// teclado. Se cambian los fotogramas de esos sprites por los de sSony_1Keys (0 cruceta, 1 cruz, 2 cuadrado, 3 triangulo, 4 circulo,
// 5 L1, 6 L2, 7 R1, 8 R2, 9 options), cada uno segun el boton de su accion (gMods.mando). La Vita no tiene L1 ni R1: L y R, y
// "abajo + saltar" cuando saltar no es cruz, se dibujan aqui (Lienzo).
enum { A_SALTAR, A_GOLPEAR, A_ARCO, A_ESQUIVAR, A_USAR, A_CAMBIAR };
static const int kBotonSony[6] = {1, 4, 2, 3, 5, 7};   // cruz, circulo, cuadrado, triangulo, L, R -> fotograma de sSony_1Keys
typedef decltype(RSprite::frames) Fotogramas;
static Fotogramas gBotones;   // sSony_1Keys con L y R
struct Lienzo {   // 32x24, como los iconos del juego
    uint32_t px[24][32] = {};
    void p(int x, int y, uint32_t c) { if (x >= 0 && x < 32 && y >= 0 && y < 24) px[y][x] = c; }
    void marco(int x0, int y0, int x1, int y1, uint32_t c) { for (int x = x0; x <= x1; x++) p(x, y0, c), p(x, y1, c); for (int y = y0; y <= y1; y++) p(x0, y, c), p(x1, y, c); }
    void pix(int x, int y, const char* const* f, int n, uint32_t c) { for (int j = 0; j < n; j++) for (int i = 0; f[j][i]; i++) if (f[j][i] == '#') p(x + i, y + j, c); }
    void letra(int x, int y, bool r, uint32_t c) {   // L o R en su recuadro de 12x8
        static const char* const L[4] = {"#..", "#..", "#..", "###"}; static const char* const R[4] = {"###", "#.#", "##.", "#.#"};
        marco(x, y, x + 10, y + 7, c); pix(x + 4, y + 2, r ? R : L, 4, c);
    }
};
static void momoIconos(Game& g, const int* m) {
    auto spr = [&](const char* n) { for (size_t k = 0; k < g.d.sprites.size() && k < g.sprites.size(); k++) if (g.d.sprites[k].name == n) return &g.sprites[k]; return (decltype(&g.sprites[0]))nullptr; };
    auto* sony = spr("sSony_1Keys"); auto* tut = spr("sTutorialSony_1");
    if (!sony || !tut || sony->frames.size() < 10 || tut->frames.size() < 9) return;
    const uint32_t kCrema = 0xFF84AFB7, kGris = 0xFF2B3740;   // ABGR
    auto foto = [](const Lienzo& l, int x, int y) {   // x, y: donde cae en el icono
        SFrame f; f.tex = gfx::createDynamic((const unsigned char*)l.px, 32, 24, false); f.texW = 32; f.texH = 24;
        f.sw = 32 - x; f.sh = 24 - y; f.tx = x; f.ty = y; f.bw = 32; f.bh = 24; return f;
    };
    static SFrame abajo[6]; static bool hecho = false;
    if (!hecho) {
        hecho = true; gBotones = sony->frames;
        Lienzo l, r; l.letra(1, 0, false, kCrema); r.letra(1, 0, true, kCrema);
        const SFrame fl = foto(l, gBotones[5].tx, gBotones[5].ty), fr = foto(r, gBotones[7].tx, gBotones[7].ty);
        if (fl.tex != -1 && fr.tex != -1) { gBotones[5] = gBotones[6] = fl; gBotones[7] = gBotones[8] = fr; }
        abajo[0] = tut->frames[2];
        for (int b = 1; b < 6; b++) {   // abajo + boton
            static const char* const kFlecha[3] = {"###", "###", ".#."}; static const char* const kMas[5] = {"..#..", "..#..", "#####", "..#..", "..#.."};
            static const char* const kSim[3][5] = {{".###.", "#...#", "#...#", "#...#", ".###."}, {"#####", "#...#", "#...#", "#...#", "#####"}, {"..#..", ".#.#.", ".#.#.", "#...#", "#####"}};
            static const char* const kAro[12] = {"....#####....", "..##.....##..", ".#.........#.", ".#.........#.", "#...........#", "#...........#", "#...........#", "#...........#", ".#.........#.", ".#.........#.", "..##.....##..", "....#####...."};
            static const uint32_t kCol[3] = {0xFF2222CC, 0xFFC45CE8, 0xFF5CDE7C};
            Lienzo c;
            c.pix(0, 3, kFlecha, 2, kGris); c.pix(6, 3, kFlecha, 2, kGris); c.pix(3, 0, kFlecha, 2, kGris); c.pix(3, 7, kFlecha, 3, kCrema);
            c.pix(12, 4, kMas, 5, kCrema);
            if (b < 4) { c.pix(19, 0, kAro, 12, kCrema); c.pix(23, 3, kSim[b - 1], 5, kCol[b - 1]); } else c.letra(20, 2, b == 5, kCrema);
            abajo[b] = foto(c, abajo[0].tx, abajo[0].ty); if (abajo[b].tex == -1) abajo[b] = abajo[0];
        }
    }
    auto de = [&](int accion) { return gBotones[kBotonSony[m[accion]]]; };
    auto tutorial = tut->frames;   // 1 saltar, 2 abajo + saltar, 4 usar objeto, 5 golpear, 6 arco, 7 esquivar
    tutorial[1] = de(A_SALTAR); tutorial[2] = abajo[m[A_SALTAR]]; tutorial[4] = de(A_USAR); tutorial[5] = de(A_GOLPEAR); tutorial[6] = de(A_ARCO); tutorial[7] = de(A_ESQUIVAR);
    int n = 0;
    for (const char* s : {"s360_1Keys", "s360_2Keys"}) if (auto* p = spr(s); p && p->frames.size() == gBotones.size()) { p->frames = gBotones; n++; }
    for (const char* s : {"sTutorialPC", "sTutorial360_1", "sTutorial360_2"}) if (auto* p = spr(s); p && p->frames.size() == tutorial.size()) { p->frames = tutorial; n++; }
    const Fotogramas tec = {gBotones[0], de(A_SALTAR), de(A_ARCO), de(A_ESQUIVAR), de(A_GOLPEAR), de(A_USAR), de(A_CAMBIAR), gBotones[9]};
    if (auto* p = spr("sPCKeys"); p && p->frames.size() == tec.size()) { p->frames = tec; n++; }
    logf("[mandos] iconos de la Vita en %d sprites%c", n, 10);
}
// Momodora: mandos. Por defecto, los elegidos por el usuario (06-12): L esquivar, R arco, circulo cambiar de objeto (cruz saltar,
// cuadrado golpear, triangulo usar objeto, SELECT mapa y START menu ya eran asi); se cambian desde la ficha de controles (gMods.mando). Se cambia el boton de cada accion en las globales del juego y no el
// mando, para que circulo siga siendo "cancelar" en los menus. Vale para cualquier perfil de mando del juego (la Vita arranca con
// otros valores que el PC); las teclas tienen sus propias globales y no se tocan.
// Con monkey no se aplica (mismos botones al azar que en las medidas anteriores). En PC, solo con VS_MANDOVITA.
static Game* gMomoG = nullptr;   // lo pone momoMandos en el primer paso
static bool momoMandosOn() {
#ifdef __vita__
    return gMomoDraw && !gMonkey;
#else
    static const bool on = std::getenv("VS_MANDOVITA") != nullptr;
    return on && gMomoDraw;
#endif
}
// Tipo de control (global 70 del juego): 2 mando, 3 mando alternativo. 1 (teclado) se quita (pedido por el usuario): al cargar pasa a 2,
// y en los menus el selector salta de uno a otro tambien hacia la izquierda. Devuelve el tipo, o 0 si no hay que tocar nada.
int momoTipoDe(double v, int& ultimo) {
    if (!gMomoG || !momoMandosOn()) return 0;
    const auto& in = gMomoG->in;
    if (v != 2 && v != 3) v = ultimo == 2 && (in.gpBtn[14] || in.gpAxis[0] < -0.3) ? 3 : 2;
    return ultimo = (int)v;
}
int momoTipo() {
    static int ultimo = 0;
    double v; if (!yycGlobalGet(70, v)) return 0;
    const int t = momoTipoDe(v, ultimo);
    if (t && t != v) yycGlobalSet(70, t);
    return t;
}
static void momoMandos(Game& g) {
    gMomoG = &g;
    if (!momoMandosOn()) return;
    const int tipo = momoTipo(); if (!tipo) return;
    const int* m = gMods.mando[tipo == 3];
    static int conIconos[6] = {-1};
    if (!std::equal(m, m + 6, conIconos)) { std::copy(m, m + 6, conIconos); momoIconos(g, m); }
    enum { A = 32769, B, X, Y, LB, RB, LT, RT, SEL, START };   // gp_face1...; LT y RT: L y R de la Vita (main_vita.cpp)
    static const int kB[6] = {A, B, X, Y, LT, RT};
    const struct { int casilla, boton; } kM[] = {{32, kB[m[A_SALTAR]]}, {34, kB[m[A_ESQUIVAR]]}, {42, kB[m[A_GOLPEAR]]}, {44, kB[m[A_ARCO]]}, {38, kB[m[A_USAR]]}, {40, kB[m[A_CAMBIAR]]}, {36, SEL}, {17, START}, {66, LB}};
    std::string antes, ahora; bool cambia = false;
    for (auto& k : kM) {
        double v; if (!yycGlobalGet(k.casilla, v)) return;   // el juego aun no las ha puesto
        cambia |= v != k.boton; antes += " " + std::to_string((int)v - A); ahora += " " + std::to_string(k.boton - A);
    }
    if (!cambia) return;
    for (auto& k : kM) yycGlobalSet(k.casilla, k.boton);
    logf("[mandos] tipo %d, saltar esquivar golpear arco usar cambiar mapa menu -:%s (antes:%s)%c", tipo, ahora.c_str(), antes.c_str(), 10);
}
void debugTourBeforeStep(Game& g) {
    momoMandos(g);
    bossRushStep(g);
    keysStep(g);
    if (gMonkey && !isMenuRoom(g.d.rooms[g.room].name)) monkeyStep(g);
    {   // pruebas (9.13, save/monkeypausa): ademas de monkey, abre la pausa cada ~15 s, cambia de pestaña con L/R unas
        // veces y sale con START (el ultimo error de GPU fue con la pausa abierta)
        static int st = -1, t = 0;
        if (st < 0) st = testExists(gSaveDir, "monkeypausa") ? 1 : 0;
        if (st) {
            bool menu = g.d.rooms[g.room].name == "status_room";
            t++;
            if (!menu) { if (t > 900) { t = 0; } if (t >= 897) g.in.gpBtn[9] = true; }
            else {
                if (t > 600) t = 0;
                if (t >= 60 && t < 420 && t % 45 < 3) g.in.gpBtn[(t / 45) % 2 ? 7 : 6] = true;   // L / R: pestañas
                if (t >= 597) g.in.gpBtn[9] = true;                                          // START: salir
            }
        }
    }
    // unlockchars: el juego pone global.unlock_char = 1 al desbloquear el lore 63 (general_control Step) y lo vuelve a 0
    // en room_settings; aqui se mantiene a 1 para poder elegir a Gilda y Vladyn sin la partida completa
    if (gUnlockChars && gVarUnlockChar >= 0) g.globals[gVarUnlockChar] = Value(1.0);
    if (gMomoDraw) gYycSinGolpes = gGod;   // modo dios = sin golpes ni empujones (playerHit/playerHurt envueltos)
    if (gGod && gMomoDraw) {   // Momodora: global.hp (casilla 0) = global.maxhp (casilla 10), las de saveGame
        double mx = 0;
        if (yycGlobalGet(10, mx) && mx >= 1 && mx <= 999) yycGlobalSet(0, mx);
    }
    if (gGod && gObjPlayer >= 0 && gVarHp >= 0)
        for (Instance* p : g.instancesOf(gObjPlayer)) if (p->alive) {
            p->vars[gVarHp] = Value(999999.0);   // el jugador no tiene hp_max (usa otros nombres): hp directo
        }
    cheatsStep(g);
    const std::string& rn = g.d.rooms[g.room].name;
    if (gTourOn && g.pendingRoom < 0) {
        static int stableRoom = -1, stableSince = 0;   // empieza tras 300 frames seguidos en una sala jugable (no en una cinematica de paso)
        if (g.room != stableRoom) { stableRoom = g.room; stableSince = g.frame; }
        bool start = gTourIdx < 0 && !isMenuRoom(rn) && g.frame - stableSince > 300 && (gObjPlayer < 0 || g.firstOf(gObjPlayer));
        bool next = gTourIdx >= 0 && g.frame - gTourAt >= gTourFrames + kEntryFrames;
        if (start || next) {
            if (gTourIdx >= 0) logStats("[recorrido]", std::to_string(gTourIdx + 1) + "/" + std::to_string(gTour.size()) + " " + gTour[gTourIdx], gTourSt);
            gTourIdx++;
            if (gTourIdx >= (int)gTour.size()) { logf("[recorrido] terminado\n"); gTourOn = false; }
            else { g.pendingRoom = roomByName(g, gTour[gTourIdx]); gTourAt = g.frame + 1; gTourSt = Stats{}; }
        }
    }
    // estres: si se arranca en otra sala de juego (o una puerta lo saca), vuelve solo a la suya (como el Boss Rush)
    if (gStressOn && !gTourOn && rn != gStress.room && !isMenuRoom(rn) && g.frame > 60 && g.pendingRoom < 0)
        g.pendingRoom = roomByName(g, gStress.room);
    if (gStressOn && rn == gStress.room && !gTourOn) {
        if (gStressAt < 0) { gStressAt = g.frame; gStressNext = g.frame + gStress.every; gStressSt = Stats{}; logf("[estres] empieza en %s\n", rn.c_str()); }
        if (g.frame >= gStressNext && gStressCount < gStress.max) {
            logStats("[estres]", "enemigos " + std::to_string(gStressCount), gStressSt);
            Instance* pl = gObjPlayer >= 0 ? g.firstOf(gObjPlayer) : nullptr;
            double px = pl ? pl->x : g.roomW / 2.0, py = pl ? pl->y : g.roomH / 2.0;
            for (int k = 0; k < gStress.add && gStressCount < gStress.max; k++) {
                gRand = gRand * 1103515245u + 12345u;
                double dx = ((int)((gRand >> 16) % 500) - 250);
                if (std::abs(dx) < 60) dx = dx < 0 ? -60 : 60;
                int obj = gStress.objs[gStressCount % gStress.objs.size()];
                g.createInstance(px + dx, py - 40, obj, true);
                gStressCount++;
            }
            gStressNext = g.frame + gStress.every; gStressAt = g.frame; gStressSt = Stats{};
        } else if (g.frame >= gStressNext && gStressCount >= gStress.max) {
            logStats("[estres]", "enemigos " + std::to_string(gStressCount) + " (final)", gStressSt);
            gStressOn = false;
        }
    }
}

void debugTourAfterFrame(Game& g, double stepMs, double drawMs, double frameMs) {
    if (static const char* tr = std::getenv("VS_TRAZA_OBJ"); tr) {   // pruebas (PC): posicion de las instancias de ese objeto en cada frame
        static int o = objByName(g, tr);
        for (auto& p : g.insts) if (p->alive && p->obj == o)
            logf("[traza] f%d %s %s x %.2f y %.2f spr %s%c", g.frame, g.d.rooms[g.room].name.c_str(), tr, (double)p->x, (double)p->y,
                 p->sprite >= 0 && p->sprite < (int)g.d.sprites.size() ? g.d.sprites[p->sprite].name.c_str() : "-", 10);
    }
    if (static const char* me = std::getenv("VS_MEDIA_OBJ"); me) {   // pruebas (PC) "DESDE:HASTA": media y maximo de instancias vivas y altas por objeto
        static int f0 = std::atoi(me), f1 = std::strchr(me, ':') ? std::atoi(std::strchr(me, ':') + 1) : f0 + 600; static int ultId = 0;
        struct M { long sum = 0; int mx = 0, altas = 0; }; static std::map<int, M> tot;
        if (g.frame >= f0 && g.frame < f1) {
            std::map<int, int> n; for (auto& p : g.insts) if (p->alive) { n[p->obj]++; if (g.frame > f0 && p->id > ultId) tot[p->obj].altas++; }
            for (auto& [o, k] : n) { M& m = tot[o]; m.sum += k; m.mx = std::max(m.mx, k); }
        }
        ultId = g.nextId;
        if (g.frame == f1) for (auto& [o, m] : tot) logf("[media] %7.1f vivas, max %4d, altas %5d  %s%c", (double)m.sum / (f1 - f0), m.mx, m.altas, g.d.objects[o].name.c_str(), 10);
    }
    if (static const char* co = std::getenv("VS_CUENTA_OBJ"); co && g.frame == std::atoi(co)) {   // pruebas (PC): instancias por objeto
        std::map<int, int> n; int tot = 0;
        if (const char* on = std::getenv("VS_OBJN")) { int k = std::atoi(on); logf("[cuenta] objeto %d = %s%c", k, k >= 0 && k < (int)g.d.objects.size() ? g.d.objects[k].name.c_str() : "?", 10); }
        for (auto& p : g.insts) if (p->alive) { n[p->obj]++; tot++; }
        std::vector<std::pair<int, int>> v(n.begin(), n.end());
        std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second > b.second; });
        logf("[cuenta] frame %d sala %s: %d instancias (activas o no), %d objetos%c", g.frame, g.d.rooms[g.room].name.c_str(), tot, (int)v.size(), 10);
        for (auto& [o, k] : v) {
            const auto& f = g.fastEv[o];
            logf("[cuenta] %5d %-34s step %d begin %d end %d draw %d%c", k, g.d.objects[o].name.c_str(), f[0].code >= 0, f[1].code >= 0, f[2].code >= 0, f[3].code >= 0, 10);
            if (k <= 3) for (auto& p : g.insts) if (p->alive && p->obj == o)   // posicion y sprite de los objetos sueltos
                logf("[cuenta]         x %.0f y %.0f sprite %s visible %d activa %d%c", (double)p->x, (double)p->y,
                     p->sprite >= 0 && p->sprite < (int)g.d.sprites.size() ? g.d.sprites[p->sprite].name.c_str() : "-", (int)p->visible, (int)p->active, 10);
            if (std::getenv("VS_CUENTA_MASK")) for (auto& p : g.insts) if (p->alive && p->obj == o) {   // mascara de colision de la primera
                int m = g.maskOf(p.get()); if (m < 0 || m >= (int)g.sprites.size()) break;
                const auto& S = g.sprites[m];
                logf("[cuenta]         mascara %s precisa %d tipo %d mascaras %d caja %d,%d-%d,%d origen %d,%d escala %.2f,%.2f%c", S.name.c_str(), (int)S.precise, S.kind,
                     (int)S.masks.size(), S.bl, S.bt, S.br, S.bb, S.ox, S.oy, (double)p->xscale, (double)p->yscale, 10);
                if (S.precise && !S.masks.empty() && S.masks[0].w <= 64 && S.masks[0].h <= 64)
                    for (uint32_t yy = 0; yy < S.masks[0].h; yy++) { std::string row; for (uint32_t xx = 0; xx < S.masks[0].w; xx++) row += S.masks[0].get(xx, yy) ? '#' : '.'; logf("[cuenta]           %s%c", row.c_str(), 10); }
                break;
            }
        }
    }
    {   // diagnostico (save/surfstress N [modo] [porframe]): crea y borra N superficies (limpias) esperando a la GPU tras cada
        // una; anota cada numero en save/surfstress.log en el acto. modo 0: crear y borrar de verdad; 1: reutilizacion normal
        // (320x240); 2: reutilizacion con tamanos distintos. porframe 1: una vuelta por frame (vitaGL purga lo borrado al
        // cambiar de frame), si no todas en el frame 30.
        static int sN = 0, sPool = 0, sPorFrame = 0, sK = -1;
        static std::string lp;
        auto w = [&](const char* s) { if (FILE* o = std::fopen(lp.c_str(), "a")) { std::fputs(s, o); std::fflush(o); std::fclose(o); } };
        if (sK < 0 && g.frame == 30) {
            sK = 1 << 30;
            if (FILE* f = std::fopen(testPath(g.saveDir, "surfstress").c_str(), "r")) {
                sN = 200; if (std::fscanf(f, "%d %d %d", &sN, &sPool, &sPorFrame) < 1) sN = 200; std::fclose(f);
                lp = g.saveDir + "/surfstress.log"; sK = 0;
                char b[96]; std::snprintf(b, sizeof b, "inicio: %d vueltas, modo %d, por frame %d@", sN, sPool, sPorFrame); b[std::strlen(b) - 1] = 10; w(b);
            }
        }
        if (sK >= 0 && sK < sN) {
            bool old = gfx::gNoSurfPool; gfx::gNoSurfPool = sPool == 0;
            int hasta = sPorFrame ? sK + 1 : sN;
            for (; sK < hasta; sK++) {
                char b[64]; std::snprintf(b, sizeof b, "%d (fbos %d)@", sK, gfx::gFbosCreated); b[std::strlen(b) - 1] = 10; w(b);
                int h = gfx::surfaceCreate(sPool == 2 ? 300 + (sK % 13) * 7 : 320, 240); gfx::finishGpu();
                gfx::surfaceFree(h); gfx::finishGpu();
            }
            gfx::gNoSurfPool = old;
            if (sK >= sN) { w("fin\x0a"); logf("[prueba] surfstress: %d superficies creadas y borradas sin caer%c", sN, 10); }
        }
    }
    {   // diagnostico: instancias con valores no finitos o enormes (geometria rota que puede colgar la GPU de la Vita)
        static int avisos = 0;
        // sin orderedAlive(): ordenaba todas las instancias en cada frame solo para esto (4-5 % del tiempo del ejecutable en PC)
        if (avisos < 40) for (auto& up : g.insts) { Instance* i = up.get();
            if (!i || !i->alive) continue;
            float v[9] = {i->x, i->y, i->xscale, i->yscale, i->angle, i->alpha, i->image_index, i->hspeed, i->vspeed};
            bool raro = false; for (float f : v) if (!std::isfinite(f) || std::fabs(f) > 1e6f) raro = true;
            if (raro) { avisos++; logf("[raro] frame %d sala %s %s id %d: x %g y %g xs %g ys %g ang %g alfa %g img %g hsp %g vsp %g%c", g.frame,
                g.d.rooms[g.room].name.c_str(), g.d.objects[i->obj].name.c_str(), i->id, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], 10); }
        }
    }
    static const char* vst = std::getenv("VS_VARSTATS"); static const char* vdu = std::getenv("VS_VARDUMP");
    if (vst && g.frame == std::atoi(vst)) {   // TEMPORAL: variables por instancia
        std::vector<std::pair<int,int>> per(g.d.objects.size(), {0, 0}); long tot = 0; int n = 0;
        for (auto& p : g.insts) { per[p->obj].first++; per[p->obj].second += p->vars.size(); tot += p->vars.size(); n++; }
        logf("[vars] %d instancias, media %.1f variables\n", n, n ? (double)tot / n : 0.0);
        for (size_t o = 0; o < per.size(); o++) if (per[o].first) logf("[vars] %-22s x%3d  %5.1f vars\n", g.d.objects[o].name.c_str(), per[o].first, (double)per[o].second / per[o].first);
    }
    if (const char* e = vdu) if (g.frame == std::atoi(e)) {   // TEMPORAL: valores numericos de todo
        for (auto& p : g.insts) if (p->alive) p->vars.forEach([&](int k, const Value& v) {
            if (v.isReal()) logf("[vardump] %s.%s = %.17g\n", g.d.objects[p->obj].name.c_str(), g.d.varNames[k].c_str(), v.r);
            else logf("[vardump] %s.%s = <tipo %d> %s\n", g.d.objects[p->obj].name.c_str(), g.d.varNames[k].c_str(), (int)v.t, v.isStr() ? v.toString().c_str() : ""); });
        for (size_t k = 0; k < g.d.varNames.size(); k++) if (const Value* gv = g.globals.get((int)k)) {   // todas (IntMap: size() no es el rango)
            if (gv->isReal()) logf("[vardump] global.%s = %.17g\n", g.d.varNames[k].c_str(), gv->r);
            else logf("[vardump] global.%s = <tipo %d> %s\n", g.d.varNames[k].c_str(), (int)gv->t, gv->isStr() ? gv->toString().c_str() : "");
        }
        for (auto& p : g.insts) if (p->alive) logf("[vardump] %s xy %.17g %.17g id %d img %.17g spd %.17g depth %.17g spr %d alarmas %d %d %d %d %d %d\n", g.d.objects[p->obj].name.c_str(), p->x, p->y,
            (int)p->id, p->image_index, p->image_speed, p->depth, p->sprite, p->alarm[0], p->alarm[1], p->alarm[2], p->alarm[3], p->alarm[4], p->alarm[5]);
    }
    gLastStep = gLastStep * 0.9 + stepMs * 0.1; gLastDraw = gLastDraw * 0.9 + drawMs * 0.1;
    int inst = (int)g.insts.size();
    if (gTourOn && gTourIdx >= 0) gTourSt.add(stepMs, drawMs, frameMs, inst, g.frame - gTourAt < kEntryFrames);
    {   // diagnostico (save/frameslentos): cada frame del recorrido de mas de 17,5 ms con el anterior (logica, dibujo, total)
        static int on = -1, n = 0, lastRoom = -1; static double pS = 0, pD = 0, pF = 0, pDP[12];
        if (on < 0) on = testExists(g.saveDir, "frameslentos") ? 1 : 0;
        if (g.room != lastRoom) { lastRoom = g.room; n = 0; }
        if (on && gTourOn && gTourIdx >= 0 && g.frame - gTourAt >= kEntryFrames && frameMs > 17.5 && n < 80) {
            n++; logf("[lento] %s f%d | logica %.1f dibujo %.1f total %.1f | anterior %.1f %.1f %.1f\n", g.d.rooms[g.room].name.c_str(),
                      g.frame - gTourAt, stepMs, drawMs, frameMs, pS, pD, pF);
            if (gDrawProf) {   // fases del dibujo del anterior (save/profdibujo), ms: pre, begin, eventos, defecto, tiles, part, end, superficie, gui, envio, orden, otros
                std::string o; char b[16]; for (double v : pDP) { std::snprintf(b, sizeof b, " %.1f", v / 1000); o += b; }
                logf("[lento]   fases del anterior:%s\n", o.c_str());
            }
        }
        pS = stepMs; pD = drawMs; pF = frameMs; for (int k = 0; k < 12; k++) pDP[k] = gDPframe[k];
    }
    if (gBROn && gBR.idx >= 0 && gBR.at > 0) gBR.st.add(stepMs, drawMs, frameMs, inst, g.frame - gBR.at < kEntryFrames);
    if (gStressOn && gStressAt >= 0) gStressSt.add(stepMs, drawMs, frameMs, inst, g.frame - gStressAt < kEntryFrames);
}

// ================================================================ menus del port
// Se abre con SELECT (libre en los controles del juego). Mientras esta abierto el juego queda en pausa (no avanza la
// logica; los eventos Draw siguen dibujando la escena). Las opciones de encendido/apagado se guardan como archivos en
// save/ (los mismos de las herramientas de prueba: godmode, unlockchars...), asi que siguen activas al volver a entrar.
extern void (*gOverlayHook)(Game&);
extern int gHudPercent;   // vm.cpp: tamano del HUD (MODS)
int logrosTotal(); int logrosHechos(); bool logroInfo(int k, std::string& name);   // logros.cpp
const char* logroFicha(int k, std::string& name, std::string& desc, bool& have); bool logroIconDraw(Game& g, const std::string& id, bool have, float x, float y, float s, float a);
void juegoZona(float& ox, float& oy, float& e); void juegoTexto(Game& g, float x, float y, const std::string& s, uint32_t col, int ha, float esc, float a);   // logros.cpp
extern void (*gLogroToast)(const std::string&);
bool logrosOverlay(Game& g);
extern void (*gPreDrawHook)(Game&);
void overlayBegin(Game& g);
void overlaySize(int& w, int& h);
void overlayRect(float x1, float y1, float x2, float y2, uint32_t bgr, float alpha);
void overlayText(Game& g, double x, double y, const std::string& s, double scale, uint32_t bgr, double alpha);

ModsCfg gMods;
int rearTouchZone(int x, int y) {
    if (gMods.touch == 0 || x < 0 || x >= 1920 || y < 0 || y >= 1088) return 0;
    if (gMods.touch == 2) return x < 960 ? 1 : 2;
    // Como Shotgun King Vita: dos zonas anchas solo en la parte de arriba del panel, con margen exterior y un gran
    // hueco central, para que las palmas que sujetan la consola no pulsen L1/R1 sin querer.
    if (x >= 120 && x < 820 && y >= 40 && y < 420) return 1;
    if (x >= 1100 && x < 1800 && y >= 40 && y < 420) return 2;
    return 0;
}

namespace {
bool gShowPerf = false;
int gMenu = 0;   // 0 ninguno, 2 MODS, 3 botones
bool gMenuOpen = false, gBlockInput = false; uint32_t gPrevBtn = 0; int gSelMods = 0, gRepeat = 0;
bool gSelectHeld = false, gSelectUsed = false, gSelectLR = false;
std::string gMsg; int gMsgFrames = 0;

// MODS: solo ajustes del port para este juego (sin trucos ni saltos de sala; los logros estan en las opciones del juego).
enum { M_FONT, M_TSIZE, M_PANTALLA, M_PART, M_CLOSE, M_COUNT };
int modStep(int sel, int d) { return (sel + d + M_COUNT) % M_COUNT; }
bool gLogroList = false; int gLogroSel = 0;   // pantalla de logros: fila elegida (la ultima es "back")
const int kTsizeSteps[] = {100, 90, 80, 70};

const int kHudSteps[] = {100, 85, 70, 60, 50};

void modsLoad() {
    gHudPercent = gMods.hud;   // sin mods.ini: el valor por defecto
    FILE* f = std::fopen((gSaveDir + "/mods.ini").c_str(), "r");
    if (!f) return;
    char k[64]; int v;
    while (std::fscanf(f, " %63[^=]=%d", k, &v) == 2) {
        std::string s = k;
        if (s == "lang") gMods.lang = std::max(0, std::min(1, v));
        else if (s == "font") gMods.font = std::max(0, std::min(99, v));   // si ese indice ya no existe se usa la original (fn_draw.cpp)
        else if (s == "tsize") gMods.tsize = std::max(70, std::min(100, v));
        else if (s == "vertical") gMods.vertical = std::max(0, std::min(2, v));
        else if (s == "particulas") gMods.particulas = v != 0;
        else if (s == "icons") gMods.icons = std::max(0, std::min(1, v));
        else if (s == "touch") gMods.touch = std::max(0, std::min(2, v));
        else if (s == "criaturas") gMods.crea = std::max(0, std::min(2, v));
        else if (s == "oro") gMods.oro = std::max(0, std::min(1, v));
        else if (s == "hud") gMods.hud = std::max(50, std::min(100, v));
        else if (s == "barreras") gMods.fog = std::max(0, std::min(4, v));
        else if (s == "orbes") gMods.orbes = std::max(0, std::min(1, v));
        else if (s == "hojas") gMods.hojas = std::max(0, std::min(2, v));
        else if (s == "mando1" || s == "mando2") {   // 1 y el boton de cada accion (1025431); solo si estan los seis
            int m[6], vistos = 0, r = v; for (int k = 5; k >= 0; k--) { m[k] = r % 10; r /= 10; if (m[k] < 6) vistos |= 1 << m[k]; }
            if (r == 1 && vistos == 63) std::copy(m, m + 6, gMods.mando[s == "mando2"]);
        }
    }
    std::fclose(f);
    gHudPercent = gMods.hud;
}
void modsSave() {
    if (FILE* f = std::fopen((gSaveDir + "/mods.ini").c_str(), "w")) {
        std::fprintf(f, "criaturas=%d\noro=%d\nlang=%d\nfont=%d\ntsize=%d\nicons=%d\ntouch=%d\nhud=%d\nbarreras=%d\norbes=%d\nhojas=%d\n", gMods.crea, gMods.oro, gMods.lang, gMods.font, gMods.tsize, gMods.icons, gMods.touch, gMods.hud, gMods.fog, gMods.orbes, gMods.hojas);
        std::fprintf(f, "vertical=%d\nparticulas=%d\n", gMods.vertical, gMods.particulas);
        for (int t = 0; t < 2; t++) { int v = 1; for (int b : gMods.mando[t]) v = v * 10 + b; std::fprintf(f, "mando%d=%d\n", t + 1, v); }
        std::fclose(f);
    }
    logf("[mods] lang=%d font=%d tsize=%d icons=%d touch=%d hud=%d\n", gMods.lang, gMods.font, gMods.tsize, gMods.icons, gMods.touch, gMods.hud);
}

Instance* player(Game& g) { return gObjPlayer >= 0 ? g.firstOf(gObjPlayer) : nullptr; }
void say(const std::string& m) { gMsg = m; gMsgFrames = 150; logf("[aviso] %s\n", m.c_str()); }

// Iconos de botones de la Vita: el juego guarda el nombre de cada boton del mando en variables joy_*_name de
// general_control (joy_name_script: "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Start", "Select") y de ahi lo copian los
// tutoriales, la intro, los creditos y el menu de controles. Se cambian por codigos 0x11..0x1A que drawText dibuja como
// iconos (ver fn_draw.cpp). Mapeo del runner en la Vita: A = X (cruz), B = circulo, X = cuadrado, Y = triangulo,
// LB/RB = panel trasero izq/der, LT/RT = gatillos L/R.
const char* kJoyNames[10] = {"A", "B", "X", "Y", "LT", "RT", "LB", "RB", "Start", "Select"};
std::vector<int> gJoyVars; int gObjGeneral = -1;
void joyIconsInit(Game& g) {
    gObjGeneral = objByName(g, "general_control");
    for (size_t v = 0; v < g.d.varNames.size(); v++) {
        const std::string& n = g.d.varNames[v];
        if (n.size() > 9 && n.compare(0, 4, "joy_") == 0 && n.compare(n.size() - 5, 5, "_name") == 0) gJoyVars.push_back((int)v);
    }
}
void joyIconsApply(Game& g) {
    if (gObjGeneral < 0) return;
    for (Instance* in : g.instancesOf(gObjGeneral)) {
        if (!in->alive) continue;
        for (int v : gJoyVars) {
            Value* p = in->vars.get(v);
            if (!p || !p->isStr()) continue;
            const std::string& s = p->sref();
            if (gMods.icons) {
                for (int k = 0; k < 10; k++) if (s == kJoyNames[k]) { *p = Value::str(std::string(1, (char)(0x11 + k))); break; }
            } else if (s.size() == 1 && s[0] >= 0x11 && s[0] <= 0x1A) {
                *p = Value::str(kJoyNames[s[0] - 0x11]);
            }
        }
    }
}

void modActivate(int k, int dir) {
    const int d = dir == 0 ? 1 : dir;
    switch (k) {
        case M_FONT: { const int n = letraTotal(); gMods.font = ((gMods.font >= n ? 0 : gMods.font) + d + n) % n; break; }
        case M_TSIZE: { int i = 0; while (i < 3 && kTsizeSteps[i] != gMods.tsize) i++; i = (i + d + 4) % 4; gMods.tsize = kTsizeSteps[i]; break; }
        case M_PANTALLA: gMods.vertical = (gMods.vertical + d + 3) % 3; break;
        case M_PART: gMods.particulas ^= 1; break;
        case M_CLOSE: if (dir == 0) { gMenuOpen = false; gBlockInput = true; } return;
    }
    modsSave();
}

// Ficha de controles: controles.png (960x544, sin las seis acciones) y controles_txt.png (400x240: una fila de 40 por accion, alineada
// a la izquierda y, en la mitad derecha, a la derecha). Van en el VPK; en PC, VS_FICHA=carpeta. Se cargan al abrir esa pantalla.
int gFichaTex[2] = {0, 0}, gFichaTipo = 0, gFichaFrame = -100; bool gFichaVer = false;   // tipo elegido: 0 mando, 1 mando alternativo
void fichaDibujar(Game& g) {
    if (gFichaFrame != g.frame) { gFichaVer = false; return; }
    overlayBegin(g);
    int W, H; overlaySize(W, H);
    const float e = W / 960.0f; const uint32_t c[4] = {0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF};
    if (gFichaVer) {
        gFichaVer = false;
        auto trozo = [&](int tex, float x, float y, float w, float h, float u, float v) {
            const float xy[8] = {x * e, y * e, (x + w) * e, y * e, (x + w) * e, (y + h) * e, x * e, (y + h) * e}, uv[8] = {u, v, u + w, v, u + w, v + h, u, v + h};
            gfx::quad(tex, xy, uv, c, 1);
        };
        trozo(gFichaTex[0], 0, 0, 960, 544, 0, 0);
        static const struct { float x, y; bool der; } kSitio[6] = {{779, 249, false}, {779, 212, false}, {779, 286, false}, {779, 175, false}, {200, 133, true}, {748, 133, false}};   // por boton; mismos sitios que ficha_controles.py
        for (int a = 0; a < 6; a++) { const auto& s = kSitio[gMods.mando[gFichaTipo][a]]; trozo(gFichaTex[1], s.der ? s.x - 196 : s.x - 4, s.y - 4, 200, 40, s.der ? 200 : 0, a * 40.0f); }
        static const char* const kTipo[2] = {"<  Mando  >", "<  Mando (alt.)  >"};   // la ficha tapa el selector del juego
        static const int kX[2] = {402, 371};   // centrados
        overlayText(g, kX[gFichaTipo] * e, 112 * e, kTipo[gFichaTipo], 0.5 * e, 0xFFFFFF, 1);
    } else overlayText(g, 24 * e, 8 * e, "\x14 Cambiar botones", 0.4 * e, 0xFFFFFF, 1);
}
// Pantalla para cambiar los botones (triangulo en la ficha de controles): cambia el tipo de mando que se esta viendo.
int gMandoSel = 0; bool gMandoEspera = false;
const char* const kAccion[6] = {"Saltar", "Golpear", "Arco", "Esquivar", "Usar objeto", "Cambiar objeto"};
void mandoDibujar(Game& g, float x0, float y0, float x1, float y1) {
    overlayText(g, x0 + 20, y0 + 12, gFichaTipo ? "BOTONES: Mando (alt.)" : "BOTONES: Mando", 0.6, 0x00CCFF, 1);
    for (int k = 0; k < 8; k++) {
        const float y = y0 + 62 + k * 34;
        if (k == gMandoSel) overlayRect(x0 + 10, y - 4, x1 - 10, y + 28, 0x604020, 0.95f);
        const uint32_t col = k == gMandoSel ? 0x00E0FF : 0xFFFFFF;
        overlayText(g, x0 + 24, y, k < 6 ? kAccion[k] : k == 6 ? "Restablecer" : "Listo", 0.45, col, 1);
        if (k < 6) overlayText(g, x0 + 340, y, k == gMandoSel && gMandoEspera ? std::string("Pulsa un botón...") : std::string(1, (char)(0x11 + gMods.mando[gFichaTipo][k])), 0.45, col, 1);
    }
    overlayText(g, x0 + 20, y1 - 32, gMandoEspera ? "\x11 \x12 \x13 \x14 \x15 \x16: si ya tenía otra acción, se intercambian" : "\x11 cambiar - \x12 volver", 0.35, 0xB0B0B0, 1);
}
void mandoPulsado(uint32_t act, uint32_t pr) {
    static const uint32_t kBit[6] = {16, 32, 512, 1024, 128, 256};
    int* m = gMods.mando[gFichaTipo];
    if (gMandoEspera) {
        for (int b = 0; b < 6; b++) if (pr & kBit[b]) { std::swap(*std::find(m, m + 6, b), m[gMandoSel]); gMandoEspera = false; modsSave(); break; }
        return;
    }
    if (act & 1) gMandoSel = (gMandoSel + 7) % 8;
    if (act & 2) gMandoSel = (gMandoSel + 1) % 8;
    if ((pr & 16) && gMandoSel < 6) { gMandoEspera = true; return; }
    if ((pr & 16) && gMandoSel == 6) { const ModsCfg def; std::copy(def.mando[gFichaTipo], def.mando[gFichaTipo] + 6, m); modsSave(); }
    if ((pr & 32) || ((pr & 16) && gMandoSel == 7)) { gMenuOpen = false; gBlockInput = true; }
}
// Sea Salt: numero del oro bajo el orbe y panel de criaturas (vida media y mas baja) arriba a la derecha. Solo lee datos: no toca el juego.
static int varIdx(Game& g, const char* nombre) {
    static std::unordered_map<std::string, int> m;
    auto it = m.find(nombre); if (it != m.end()) return it->second;
    int r = -1; for (size_t k = 0; k < g.d.varNames.size(); k++) if (g.d.varNames[k] == nombre) { r = (int)k; break; }
    return m[nombre] = r;
}
static double instNum(Game& g, Instance* i, int var, double def) { if (var < 0) return def; const Value* v = i->vars.get(var); return v && v->isReal() ? v->r : def; }
static void hudCriaturas(Game& g) {
    if (const char* fo = std::getenv("VS_ORO")) { const int v1 = varIdx(g, "level_gold"), v2 = varIdx(g, "level_gold_count"); for (int v : {v1, v2}) if (v >= 0) g.globals[v] = Value((double)std::atoi(fo)); }   // prueba (PC): oro fijo
    static int oMin = -2, oGold = -1; if (oMin == -2) { oMin = -1; for (size_t k = 0; k < g.d.objects.size(); k++) { if (g.d.objects[k].name == "obj_minion") oMin = (int)k; if (g.d.objects[k].name == "obj_gold_controller") oGold = (int)k; } }
    if (oMin < 0 || (!gMods.crea && !gMods.oro)) return;
    int W, H; overlaySize(W, H);
    if (gMods.oro && oGold >= 0 && !g.instancesOf(oGold).empty()) {
        const int vg = varIdx(g, "level_gold"); const Value* gv = vg >= 0 ? g.globals.get(vg) : nullptr;
        if (gv && gv->isReal()) {
            overlayBegin(g);
            std::string t = std::to_string((long)(gv->r + 0.5));
            const double sc = 0.36, w = t.size() * 11.0 * (sc / 0.36) + 10;
            const float x = 63.f - (float)w * 0.5f, y = 118.f;
            static double ultimo = -1; static int brillo = 0; if (gv->r != ultimo) { if (ultimo >= 0) brillo = 45; ultimo = gv->r; } else if (brillo > 0) brillo--;
            Instance* ctl = g.instancesOf(oGold)[0]; const double perc = std::max(0.0, std::min(1.0, instNum(g, ctl, varIdx(g, "gold_orb_draw_perc"), 0.0)));
            overlayRect(x, y, x + (float)w, y + 17.f, 0, 0.55f);
            overlayText(g, x + 5, y + 1, t, sc, brillo ? 0x80F0FF : 0x37C8FF, 1);   // dorado (BGR); mas claro justo al cambiar
            overlayRect(24.f, y + 19.f, 102.f, y + 25.f, 0, 0.55f);                          // barra: lo lleno que va el orbe
            overlayRect(25.f, y + 20.f, 25.f + 76.f * (float)perc, y + 24.f, brillo ? 0x80F0FF : 0x2AA0E0, 1.f);
            if (brillo) overlayRect(25.f, y + 20.f, 25.f + 76.f * (float)perc, y + 21.5f, 0xE0FFFF, 0.8f);
        }
    }
    if (!gMods.crea) return;
    const auto& L = g.instancesOf(oMin);
    static int vHp = -2, vMax = -2; if (vHp == -2) { vHp = varIdx(g, "hp"); vMax = varIdx(g, "max_hp"); }
    static std::unordered_map<int, double> visto;   // vida mas alta vista de cada criatura (si el juego no da max_hp)
    if (visto.size() > 4000) visto.clear();
    int n = 0; double suma = 0, minimo = 2.0; std::map<std::string, std::pair<int, double>> tipos;
    for (Instance* i : L) {
        if (!i->alive || i->x < 0 || i->y < 0) continue;
        double hp = instNum(g, i, vHp, -1); if (hp < 0) continue;
        double mx = instNum(g, i, vMax, -1); double& v = visto[i->id]; if (hp > v) v = hp; if (mx <= 0) mx = v; if (mx <= 0) mx = 1;
        double r = std::max(0.0, std::min(1.0, hp / mx)); n++; suma += r; minimo = std::min(minimo, r);
        if (gMods.crea == 2) { std::string nm = g.d.objects[i->obj].name; if (nm.rfind("obj_minion_", 0) == 0) nm = nm.substr(11); auto& e = tipos[nm]; e.first++; e.second += r; }
    }
    if (n == 0) return;
    overlayBegin(g);
    const int pc = (int)(suma / n * 100 + 0.5);
    const uint32_t col = pc >= 60 ? 0x60D060 : pc >= 30 ? 0x30C8F0 : 0x5050F0;   // verde / amarillo / rojo (BGR)
    const double sc = 0.28; const int filas = gMods.crea == 2 ? (int)std::min<size_t>(tipos.size(), 5) : 0;
    const float w = gMods.crea == 2 ? 138.f : 80.f, x1 = W - 6.f, x0 = x1 - w, y0 = 6.f, y1 = y0 + 17.f + filas * 13.f;
    overlayRect(x0, y0, x1, y1, 0, 0.45f);
    overlayText(g, x0 + 4, y0 + 2, std::to_string(n) + " " + std::to_string(pc) + "%", 0.24, 0xFFFFFF, 0.95);
    overlayRect(x0 + 3, y0 + 14.f, x0 + w - 3, y0 + 16.f, 0x303030, 0.7f);                                         // fondo de la barra
    overlayRect(x0 + 3, y0 + 14.f, x0 + 3 + (w - 6) * (float)(suma / n), y0 + 16.f, col, 0.95f);                   // vida media
    overlayRect(x0 + 3 + (w - 6) * (float)minimo - 1, y0 + 12.f, x0 + 3 + (w - 6) * (float)minimo + 1, y0 + 18.f, 0x4040FF, 1.f);   // marca roja: la mas baja
    if (filas) {
        std::vector<std::pair<std::string, std::pair<int, double>>> v(tipos.begin(), tipos.end());
        std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second.first > b.second.first; });
        for (int k = 0; k < filas; k++) {
            const float y = y0 + 18.f + k * 13.f; std::string nm = v[k].first.substr(0, 8);
            overlayText(g, x0 + 4, y, nm + " " + std::to_string(v[k].second.first), 0.2, 0xE0E0E0, 0.9);
            const float bx = x0 + w - 36; overlayRect(bx, y + 3, bx + 32, y + 8, 0x303030, 0.8f);
            overlayRect(bx, y + 3, bx + 32 * (float)(v[k].second.second / v[k].second.first), y + 8, 0xC0C0C0, 0.95f);
        }
    }
}
// Los menus del port se dibujan como los del juego: en su misma zona (vista de 240x294), con su fuente, marco granate,
// descripcion arriba y la opcion elegida en naranja.
struct Fila { std::string texto; std::string valor; const char* logro = nullptr; bool hecho = false; };
void juegoPanel(Game& g, const std::string& desc, const std::string& titulo, const std::vector<Fila>& filas, int sel) {
    float ox, oy, e; juegoZona(ox, oy, e);
    auto R = [&](float x1, float y1, float x2, float y2, uint32_t c, float a) { overlayRect(ox + x1 * e, oy + y1 * e, ox + x2 * e, oy + y2 * e, c, a); };
    auto T = [&](float x, float y, const std::string& t, uint32_t c, int ha) { juegoTexto(g, ox + x * e, oy + y * e, t, c, ha, e, 1); };
    const uint32_t fondo = 0x200000, negro = 0x100000, granate = 0x000080, naranja = 0x40A0FF, blanco = 0xFFFFFF, gris = 0x707070;
    R(0, 0, 240, 294, fondo, 1);
    {   // descripcion de la opcion elegida, donde el juego pone la suya
        std::vector<std::string> ls(1); size_t p = 0;
        while (p < desc.size()) { size_t q = desc.find(' ', p); if (q == std::string::npos) q = desc.size(); std::string w = desc.substr(p, q - p); p = q + 1;
            if (!ls.back().empty() && ls.back().size() + 1 + w.size() > 28) ls.push_back(w); else ls.back() += (ls.back().empty() ? "" : " ") + w; }
        float y = 26.f - 5.f * ((float)ls.size() - 1);
        for (auto& l : ls) { T(120, y, l, granate, 1); y += 10; }
    }
    R(2, 50, 238, 292, granate, 1); R(4, 52, 236, 290, negro, 1);
    T(120, 58, titulo, naranja, 1);
    const int n = (int)filas.size(), ver = 10;
    const int top = std::max(0, std::min(sel - ver / 2, n - ver));
    for (int k = 0; k < ver && top + k < n; k++) {
        const Fila& f = filas[top + k]; const float y = 76.f + k * 21.f; const bool es = top + k == sel;
        const float tx = f.logro ? 32.f : 14.f;
        if (es) R(tx - 4, y - 3, 232, y + 11, naranja, 1);
        if (f.logro) logroIconDraw(g, f.logro, f.hecho, ox + 10 * e, oy + (y - 4) * e, 16 * e, 1);
        std::string t = f.texto; if (f.logro && t.size() > 24) t = t.substr(0, 23) + ".";
        T(tx, y, t, es || !f.logro || f.hecho ? blanco : gris, 0);
        if (!f.valor.empty()) T(228, y, f.valor, es ? blanco : naranja, 2);
    }
    if (top > 0) T(228, 58, "^", naranja, 2);
    if (top + ver < n) T(228, 282, "v", naranja, 2);
}
void logrosPanel(Game& g) {
    std::vector<Fila> filas; std::string desc = gMods.lang == 1 ? "volver al menu" : "return to the menu";
    for (int k = 0; k < logrosTotal(); k++) {
        std::string nm, ds; bool have = false; const char* id = logroFicha(k, nm, ds, have); if (!id) break;
        Fila f; f.texto = nm; f.logro = id; f.hecho = have; if (k == gLogroSel) desc = ds; filas.push_back(f);
    }
    filas.push_back({gMods.lang == 1 ? "volver" : "back"});
    juegoPanel(g, desc, std::string(gMods.lang == 1 ? "logros " : "achievements ") + std::to_string(logrosHechos()) + "/" + std::to_string(logrosTotal()), filas, gLogroSel);
}
void modsPanel(Game& g) {
    const bool es = gMods.lang == 1;
    std::vector<Fila> filas; int sel = 0; std::string desc;
    for (int k = 0; k < M_COUNT; k++) {
        
        Fila f; std::string d;
        if (k == M_FONT) { f.texto = es ? "fuente" : "font"; const int n = letraTotal(), i = gMods.font >= 0 && gMods.font < n ? gMods.font : 0;
            f.valor = letraNombre(i) + " " + std::to_string(i + 1) + "/" + std::to_string(n); d = es ? "letra de los textos: la original es la 1" : "text font: the original is number 1"; }
        else if (k == M_TSIZE) { f.texto = es ? "tamano del texto" : "text size"; f.valor = std::to_string(gMods.tsize) + "%"; d = es ? "tamano de la letra" : "size of the text"; }
        else if (k == M_PANTALLA) {
            f.texto = es ? "pantalla" : "screen"; f.valor = gMods.vertical ? "vertical" : "horizontal";
            if (gMods.vertical == 0) d = es ? "consola en horizontal" : "hold the console sideways";
            else if (gMods.vertical == 1) d = es ? "vertical: cruceta abajo" : "vertical: d-pad at the bottom";
            else d = es ? "vertical: cruceta arriba" : "vertical: d-pad at the top";
        } else if (k == M_PART) {
            f.texto = es ? "particulas" : "particles"; f.valor = gMods.particulas ? (es ? "pocas" : "few") : (es ? "todas" : "all");
            d = gMods.particulas ? (es ? "menos adornos: va mas fluido" : "fewer effects, runs smoother") : (es ? "como el juego original" : "as in the original game");
        } else { f.texto = es ? "cerrar" : "back"; d = es ? "volver al juego" : "return to the game"; }
        if (k == gSelMods) { sel = (int)filas.size(); desc = d; }
        filas.push_back(f);
    }
    juegoPanel(g, desc, "mods", filas, sel);
}
void drawOverlay(Game& g) {
    fichaDibujar(g);
    hudCriaturas(g);
    static const char* textTest = std::getenv("VS_TEXTTEST");   // prueba de texto (acentos, iconos) en PC
    logrosOverlay(g);   // aviso de logro (9.10)
    if (!gMenuOpen && !gShowPerf && gMsgFrames <= 0 && !textTest) return;
    overlayBegin(g);
    int W, H; overlaySize(W, H);
    if (textTest) { overlayRect(0, 60, (float)W, 200, 0, 0.7f); overlayText(g, 20, 80, textTest, 1.0, 0xFFFFFF, 1); overlayText(g, 20, 150, textTest, 0.5, 0x00E0FF, 1); }
    if (gShowPerf) {
        char b[96]; std::snprintf(b, sizeof b, "%d fps | logica %.1f ms | dibujo %.1f ms", (int)(g.fps + 0.5), gLastStep, gLastDraw);
        overlayRect(W - 364.f, H - 28.f, W - 4.f, H - 4.f, 0, 0.6f);   // abajo a la derecha: arriba esta la vida
        overlayText(g, W - 358.0, H - 26.0, b, 0.4, 0xFFFFFF, 1);
    }
    if (gMenuOpen && gMenu == 2) { if (gLogroList) logrosPanel(g); else modsPanel(g); }
    if (gMsgFrames > 0) {
        float y = H - 46.f;
        overlayRect(0, y - 4, (float)W, y + 28, 0, 0.6f);
        overlayText(g, 16, y, gMsg, 0.42, 0xFFFFFF, 1);
    }
}
} // namespace

void cheatsInit(Game& g) {
    gShowPerf = testExists(gSaveDir, "showperf");
    modsLoad();
    gOverlayHook = drawOverlay;
    gLogroToast = say;   // aviso de logro desbloqueado
    joyIconsInit(g);
    gPreDrawHook = joyIconsApply;
}

// Boton "logros" del menu de opciones del juego: un obj_button mas, entre el idioma y "back". script 545 = el juego no
// ejecuta nada al confirmar; la lista la abre cheatsInput cuando ese boton esta activo.
static int gLogroBoton = -1; static bool gLogroDirecto = false;
double juegoAncho(Game& g, const std::string& s);   // fn_draw.cpp
void logroBotonCrear(Game& g, bool /*pausa*/) {
    static int oMenu = -2, oBoton, vExit, vUp, vDown, vCap, vScript, vTip;
    if (oMenu == -2) {
        auto a = g.d.objByName.find("obj_menu_controller"), b = g.d.objByName.find("obj_button");
        oMenu = a != g.d.objByName.end() && b != g.d.objByName.end() ? a->second : -1;
        if (oMenu >= 0) oBoton = b->second;
        vExit = varByName(g, "p_exit"); vUp = varByName(g, "up"); vDown = varByName(g, "down");
        vCap = varByName(g, "caption"); vScript = varByName(g, "script"); vTip = varByName(g, "tooltip");
    }
    if (oMenu < 0 || vExit < 0 || vUp < 0 || vDown < 0 || vCap < 0 || vScript < 0) return;
    for (Instance* m : g.instancesOf(oMenu)) {
        const Value* ve = m->vars.get(vExit); if (!ve) continue;
        Instance* ex = g.findInstance(ve->ival()); if (!ex) continue;
        const Value* vu = ex->vars.get(vUp); Instance* prev = vu ? g.findInstance(vu->ival()) : nullptr; if (!prev) continue;
        Instance* nb = g.createInstance(ex->x, ex->y - 15, oBoton, true); if (!nb) return;
        std::string cap = gMods.lang == 1 ? "logros" : "achievements";
        const Value* ce = ex->vars.get(vCap); nb->x = (float)std::round(ex->x + (juegoAncho(g, ce && ce->isStr() ? ce->toString() : "back") - juegoAncho(g, cap)) / 2);   // centrado como "back", con la fuente que haya
        nb->vars[vCap] = Value::str(cap); nb->vars[vScript] = Value(545.0); if (vTip >= 0) nb->vars[vTip] = Value(0.0);
        nb->vars[vUp] = Value((double)prev->id); nb->vars[vDown] = Value((double)ex->id);
        prev->vars[vDown] = Value((double)nb->id); ex->vars[vUp] = Value((double)nb->id);
        gLogroBoton = nb->id;
        return;
    }
}
// Menu de video: la Vita tiene una sola pantalla, asi que se quitan "mode" y "resolution" y lo demas sube dos filas.
void videoFijar(Game& g) {
    auto a = g.d.objByName.find("obj_menu_controller"); if (a == g.d.objByName.end()) return;
    const int vStart = varByName(g, "p_start"), vOpt = varByName(g, "p_options"), vCur = varByName(g, "p_cursor"),
              vExit = varByName(g, "p_exit"), vUp = varByName(g, "up"), vDown = varByName(g, "down"), vAct = varByName(g, "active"),
              vBtn = varByName(g, "current_button"), vA1 = varByName(g, "arrow1"), vA2 = varByName(g, "arrow2"),
              vPY = varByName(g, "place_y");
    if (vStart < 0 || vOpt < 0 || vCur < 0 || vExit < 0 || vUp < 0 || vDown < 0) return;
    auto inst = [&](Instance* i, int var) -> Instance* {
        const Value* v = i && var >= 0 ? i->vars.get(var) : nullptr; return v && v->num() >= 100000 ? g.findInstance(v->ival()) : nullptr; };
    for (Instance* m : g.instancesOf(a->second)) {
        Instance* modo = inst(m, vStart); Instance* res = inst(m, vOpt); Instance* cur = inst(m, vCur); Instance* ex = inst(m, vExit);
        if (!modo || !res || !cur || !ex) continue;
        auto subir = [&](Instance* i) {
            i->y -= 40; const Value* py = vPY >= 0 ? i->vars.get(vPY) : nullptr; if (py) i->vars[vPY] = Value(py->num() - 40); };
        for (Instance* b = cur;;) {
            subir(b);
            if (Instance* f = inst(b, vA1)) subir(f);
            if (Instance* f = inst(b, vA2)) subir(f);
            if (b == ex) break;
            b = inst(b, vDown); if (!b) break;
        }
        for (Instance* b : {modo, res}) {
            if (Instance* f = inst(b, vA1)) g.destroyInstance(f, false);
            if (Instance* f = inst(b, vA2)) g.destroyInstance(f, false);
            g.destroyInstance(b, false);
        }
        cur->vars[vUp] = Value((double)ex->id); ex->vars[vDown] = Value((double)cur->id);
        if (vAct >= 0) cur->vars[vAct] = Value(1.0);
        if (vBtn >= 0) m->vars[vBtn] = Value((double)cur->id);
        return;
    }
}
static bool logroBotonActivo(Game& g) {
    static int vAct = -2; if (vAct == -2) vAct = varByName(g, "active");
    if (gLogroBoton < 0 || vAct < 0) return false;
    Instance* b = g.findInstance(gLogroBoton); if (!b) return false;
    const Value* v = b->vars.get(vAct); return v && v->truthy();
}
// MODS > particles "few": tope de instancias vivas de los objetos que son solo adorno (sin dano, vida, oro ni puntos);
// al pasarlo se quitan las mas antiguas. El laser suelta obj_portal_part por todo el rayo y la sangre y las estelas se apilan.
void particulasPaso(Game& g) {
    static const struct { const char* obj; int tope; } kTopes[] = {
        {"obj_portal_part", 24}, {"obj_bloodparticle", 6}, {"obj_pixel_particle", 32}, {"obj_afterimage_normal", 8}, {"obj_afterimage_red", 8},
        {"obj_afterimage_add", 8}, {"obj_afterimage_icy", 8}, {"obj_bullet_afterimage", 8}, {"obj_bullet_afterimage_add", 8},
        {"obj_generic_particle", 16}, {"obj_generic_particle_curved", 16}, {"obj_ember", 12}, {"obj_spark", 10}, {"obj_machine_debris", 12},
        {"obj_deathdebris", 16}, {"obj_weaponparticle_decorative", 8}, {"obj_elongating_particle", 12}, {"obj_shockwave_particle", 16},
        {"obj_particle_circle", 12}};
    constexpr int n = (int)(sizeof kTopes / sizeof *kTopes);
    static int ids[n]; static bool mirado = false;
    if (!mirado) { mirado = true; for (int k = 0; k < n; k++) ids[k] = objByName(g, kTopes[k].obj); }
    std::vector<Instance*> vivas;
    for (int k = 0; k < n; k++) {
        if (ids[k] < 0) continue;
        vivas.clear();
        for (Instance* i : g.instancesOf(ids[k])) if (i->alive && i->obj == ids[k]) vivas.push_back(i);
        const int sobran = (int)vivas.size() - kTopes[k].tope;
        if (sobran <= 0) continue;
        std::sort(vivas.begin(), vivas.end(), [](const Instance* a, const Instance* b) { return a->id < b->id; });
        for (int j = 0; j < sobran; j++) g.destroyInstance(vivas[j], true);   // con su Destroy: las estelas se borran de la lista del gestor
    }
}
void cheatsStep(Game& g) {
    if (gMods.particulas) particulasPaso(g);
    joyIconsApply(g);
    {   // Correccion del port (9.2, 23-11): al bajar del tren el jugador se quedaba en depth 9 (detras de los edificios).
        // tram_travel_script pone depth 0 y pide el cambio de sala, pero en ese mismo frame el End Step del jugador ve
        // tram.go > 0 y lo vuelve a poner a 9. Solo el tren usa depth 9: si no hay un tren en marcha, se devuelve a 0.
        static int objTram = -2, varGo = -1;
        if (objTram == -2) { objTram = objByName(g, "tram"); varGo = varByName(g, "go"); }
        if (Instance* p = player(g)) if (p->depth == 9) {
            bool riding = false;
            if (objTram >= 0 && varGo >= 0) for (Instance* t : g.instancesOf(objTram)) { const Value* v = t->vars.get(varGo); if (v && v->num() > 0) riding = true; }
            if (!riding) p->depth = 0;
        }
    }
    if (gMsgFrames > 0) gMsgFrames--;
}

// Modo vertical: la ventana del juego pasa a 544x960 (girada en gfx) y el juego se escala a ese ancho. En la Vita
// horizontal el juego ocupa 450x544; en vertical, 544x657.
void giroPaso(Game& g) {
    gWinW = gMods.vertical ? 544 : 960; gWinH = gMods.vertical ? 960 : 544;
    gfx::setGiro(gMods.vertical);
    static const int vh = varByName(g, "h_resolution"), vv = varByName(g, "v_resolution");
    auto poner = [&](int var, int v) { if (var >= 0 && g.globals.count(var)) g.globals[var] = Value((double)v); };
    poner(vh, gWinW); poner(vv, gWinH);
}

bool cheatsInput(Game& g, uint32_t b) {
    if (gMomoDraw) b |= (g.in.gpBtn[2] ? 512 : 0) | (g.in.gpBtn[3] ? 1024 : 0);   // cuadrado y triangulo
    uint32_t pr = b & ~gPrevBtn; gPrevBtn = b;
    auto clearPad = [&]() { for (bool& x : g.in.gpBtn) x = false; for (float& a : g.in.gpAxis) a = 0; };
    if (!gMenuOpen && (pr & 16) && logroBotonActivo(g)) {   // confirmar sobre el boton "logros" del juego
        gMenu = 2; gMenuOpen = true; gLogroList = true; gLogroDirecto = true; gLogroSel = 0; gRepeat = 0; clearPad(); return true;
    }
    {   // pruebas (PC): VS_FUENTEROTA="F0 PASO": desde el frame F0 cambia de fuente cada PASO frames (todas en una ejecucion)
        static int r0 = -1, rp = 0; static bool leido = false; if (!leido) { leido = true; if (const char* e = std::getenv("VS_FUENTEROTA")) std::sscanf(e, "%d %d", &r0, &rp); }
        if (rp > 0 && g.frame >= r0) gMods.font = ((g.frame - r0) / rp) % letraTotal();
    }
    {   // pruebas (PC): VS_MODSABRIR="FRAME" abre MODS en ese frame; VS_MODSFUENTE=N la deja en esa fuente (como pulsar Der N veces)
        static const char* ab = std::getenv("VS_MODSABRIR"); static const char* fu = std::getenv("VS_MODSFUENTE");
        if (ab && !gMenuOpen && g.frame == std::atoi(ab)) { gMenu = 2; gMenuOpen = true; gSelMods = M_FONT; if (fu) { gMods.font = std::atoi(fu); } if (std::getenv("VS_MODSLOGROS")) { gLogroList = true; gLogroSel = std::atoi(std::getenv("VS_MODSLOGROS")) - 1; } }
    }
    if (!gMenuOpen) {
        if (gBlockInput) { if (b == 0) gBlockInput = false; else { clearPad(); return false; } }
        // SELECT: al soltarlo abre MODS (con L o R pulsados no)
        if (pr & 64) { gSelectHeld = true; gSelectUsed = false; gSelectLR = false; }
        if (gSelectHeld) {
            if (b & (128 | 256)) gSelectLR = true;   // tocar L o R con SELECT nunca abre MODS al soltar
            if (!(b & 64)) {
                gSelectHeld = false;
                if (!gSelectUsed && !gSelectLR) { gMenu = 2; gMenuOpen = true; gRepeat = 0; clearPad(); return true; }
            }
            clearPad();   // mientras se mantiene SELECT el juego no recibe el mando (SELECT no tiene uso en el juego)
            return false;
        }
        return false;
    }
    clearPad();
    if (gMsgFrames > 0) gMsgFrames--;
    uint32_t dirs = b & 15, act = pr;   // repeticion al mantener una direccion
    if (dirs) { if (++gRepeat > 24 && gRepeat % 4 == 0) act |= dirs; } else gRepeat = 0;
    if (gMenu == 3) { mandoPulsado(act, pr); return true; }
    if (gMenu == 2 && gLogroList) {   // logros: arriba/abajo (izq/der de 9 en 9); X en "back" u O vuelven
        const int n = logrosTotal() + 1;
        if (act & 1) gLogroSel = (gLogroSel + n - 1) % n;
        if (act & 2) gLogroSel = (gLogroSel + 1) % n;
        if (act & 4) gLogroSel = std::max(0, gLogroSel - 9);
        if (act & 8) gLogroSel = std::min(n - 1, gLogroSel + 9);
        if ((pr & (32 | 64)) || ((pr & 16) && gLogroSel == n - 1)) {
            gLogroList = false; if (gLogroDirecto) { gLogroDirecto = false; gMenuOpen = false; gBlockInput = true; }
        }
        return true;
    }
    if (gMenu == 2) {
        if (act & 1) gSelMods = modStep(gSelMods, -1);
        if (act & 2) gSelMods = modStep(gSelMods, 1);
        if (pr & 4) modActivate(gSelMods, -1);
        if (pr & 8) modActivate(gSelMods, +1);
        if (gMenuOpen && (pr & 16)) modActivate(gSelMods, 0);
        if (gMenuOpen && (pr & (32 | 64))) { gMenuOpen = false; gBlockInput = true; }
        return true;
    }
    return true;
}

void mandoAbrir() { gFichaTipo = momoTipo() == 3; gMenu = 3; gMenuOpen = true; gRepeat = 0; gMandoSel = 0; gMandoEspera = false; }
bool fichaControles(int tipo) {
    static bool mirado = false;
    if (!mirado) {
        mirado = true;
#ifdef __vita__
        const std::string ruta = "app0:";
#else
        const char* dir = std::getenv("VS_FICHA"); const std::string ruta = dir ? std::string(dir) + "/" : "";
#endif
        if (!ruta.empty()) for (int k = 0; k < 2; k++) { int w = 0, h = 0; gFichaTex[k] = gfx::loadDynamic(ruta + (k ? "controles_txt.png" : "controles.png"), w, h); if (gFichaTex[k] == -1) gFichaTex[k] = 0; }
        logf("[mandos] ficha de controles: %s%c", gFichaTex[0] && gFichaTex[1] ? "la de la Vita" : "la del juego", 10);
    }
    gFichaTipo = tipo == 2;
    if (gMomoG && momoMandosOn()) gFichaFrame = gMomoG->frame;
    return gFichaVer = gFichaTex[0] && gFichaTex[1];
}
// Sin ficha propia, el juego dibuja A saltar, X golpear, Y usar, LB cambiar y "RB arco, B esquivar" (tipo 1) o "RB esquivar, B arco"
// (tipo 2): mientras la dibuja, cada icono es el boton de esa accion. tipo 0 = dejarlos como estaban.
void fichaIconos(int tipo) {
    if (!gMomoG || !momoMandosOn() || gBotones.size() < 10) return;
    const int* m = gMods.mando[tipo == 2];
    auto f = gBotones;
    if (tipo) {
        const struct { int foto, accion; } kF[6] = {{1, A_SALTAR}, {2, A_GOLPEAR}, {3, A_USAR}, {5, A_CAMBIAR}, {7, tipo == 1 ? A_ARCO : A_ESQUIVAR}, {4, tipo == 1 ? A_ESQUIVAR : A_ARCO}};
        for (auto& k : kF) f[k.foto] = gBotones[kBotonSony[m[k.accion]]];
    }
    for (size_t i = 0; i < gMomoG->d.sprites.size(); i++) if ((gMomoG->d.sprites[i].name == "s360_1Keys" || gMomoG->d.sprites[i].name == "s360_2Keys") && gMomoG->sprites[i].frames.size() == f.size()) gMomoG->sprites[i].frames = f;
}

} // namespace vs
