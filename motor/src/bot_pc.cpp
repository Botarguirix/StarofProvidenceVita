// Prueba: juega solo. En PC, VS_BOT=<pasos por sala>; en la Vita, el archivo save/bot.txt con "VS_BOT 600" y, si se quiere, mas lineas iguales. Vida al maximo siempre, dispara al enemigo mas cercano, se mueve al azar y salta a otra sala
// cuando no quedan enemigos o se acaba el tiempo; con VS_BOTSALAS=n pasa de piso (Alt+F del propio juego) cada n salas. VS_BOTPISO=n: salta n pisos al
// empezar. VS_BOTTUTO=1: deja el tutorial. VS_BOTMORTAL=1: empieza con 1 de vida y puede morir. No es una partida de verdad: sirve para recorrer contenido y ver que avisos o fallos salen.
#include "runtime.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_set>
namespace vs {
void geomTouchObj(int obj); extern uint64_t gGeomEpoch;
static int objN(Game& g, const char* n) { for (size_t k = 0; k < g.d.objects.size(); k++) if (g.d.objects[k].name == n) return (int)k; return -1; }
static int varN(Game& g, const char* n) { for (size_t k = 0; k < g.d.varNames.size(); k++) if (g.d.varNames[k] == n) return (int)k; return -1; }
static std::string gBotDir;
static int env(const char* n, int d) {
    if (const char* e = std::getenv(n)) return std::atoi(e);
#ifndef VS_PUBLICO   // el VPK para jugar no se maneja solo
    if (std::FILE* f = std::fopen((gBotDir + "/bot.txt").c_str(), "r")) { char w[64]; int v; while (std::fscanf(f, "%63s %d", w, &v) == 2) if (!std::strcmp(w, n)) { d = v; break; } std::fclose(f); }
#endif
    return d;
}
void botPaso(Game& g) {
    if (gBotDir.empty()) gBotDir = g.saveDir;
    static const int lim = env("VS_BOT", 0), porPiso = env("VS_BOTSALAS", 12), tuto = env("VS_BOTTUTO", 0); if (lim <= 0) return;
    static const int oP = objN(g, "obj_player"), oE = objN(g, "obj_enemy"), oR = objN(g, "obj_room"), oB = objN(g, "obj_boss"), vHp = varN(g, "hp"), vMax = varN(g, "max_hp"), vRuns = varN(g, "runs"), vDeb = varN(g, "debugMessages"), vPiso = varN(g, "current_floormap"), vCango = varN(g, "cango"), vMode = varN(g, "control_mode");
    static uint32_t az = 12345; auto rnd = [&](int n) { az = az * 1664525u + 1013904223u; return (int)((az >> 16) % (uint32_t)n); };
    static std::unordered_set<int> vistas; static int t = 0, hechas = 0, sinEn = 0, f = 0, saltos = env("VS_BOTPISO", 0), espera = 0; static double dir = 0; static bool creados = false; static std::string sala; f++;
    static const int hasta = env("VS_BOTHASTA", 0); if (hasta && g.frame >= hasta) {   // suelta los mandos; VS_BOTPULSA="F:B F:B": boton B 3 frames desde F
        for (int k = 0; k < 16; k++) g.in.gpBtn[k] = false; for (int k = 0; k < 4; k++) g.in.gpAxis[k] = 0;
        if (const char* e = std::getenv("VS_BOTPULSA")) for (int fr, b, n; std::sscanf(e, " %d:%d%n", &fr, &b, &n) == 2; e += n) if (g.frame >= fr && g.frame < fr + 3 && b >= 0 && b < 16) g.in.gpBtn[b] = true;
        return; }
    auto& in = g.in; in.gpConnected = true; for (int k = 0; k < 16; k++) in.gpBtn[k] = false; for (int k = 0; k < 4; k++) in.gpAxis[k] = 0; in.phys[18] = in.phys['F'] = in.phys['R'] = false;
    if (g.room < 0) return; const std::string& rn = g.d.rooms[g.room].name; g.globals[vMode] = Value(1.0);
    if (rn != "rm_game") { if (!tuto && g.globals[vRuns].num() < 0) g.globals[vRuns] = Value(0.0); in.gpBtn[0] = f % 40 >= 36; espera = 0; return; }
    Instance* p = g.firstOf(oP); if (!p) { in.gpBtn[0] = f % 40 >= 36; return; }
    if (f % 50 == 0) { static const int oS = objN(g, "obj_screen"), oU = objN(g, "obj_upgrader"), vS = varN(g, "fade_shift"), vD = varN(g, "fade_direction"), vP = varN(g, "the_process"), vM = varN(g, "current_floormap"), vM7 = varN(g, "floormap_7");
      if (std::getenv("VS_BOTFUNDIDO")) if (Instance* sc = g.firstOf(oS)) { Instance* u = g.firstOf(oU); const Value* a1 = sc->vars.get(vS); const Value* a2 = sc->vars.get(vD); const Value* a3 = u ? u->vars.get(vP) : nullptr;
        logf("[fundido] f%d shift %g dir %g proceso %g final %d%c", f, a1 ? a1->num() : -99, a2 ? a2->num() : -99, a3 ? a3->num() : -1, (int)(g.globals[vM].num() == g.globals[vM7].num()), 10); } }
    static const bool mortal = env("VS_BOTMORTAL", 0) != 0; if (f % 600 == 0) logf("[bot] f%d vida %g%c", f, p->vars[vHp].num(), 10);
    static bool una = false; if (mortal && !una && espera > 190) { una = true; p->vars[vHp] = Value(1.0); }   // muere al primer golpe
    if (Value* m = p->vars.get(vMax); m && !mortal) p->vars[vHp] = *m;
    if (++espera < 200) return; g.globals[vDeb] = Value(0.0);
    { static const int oS = objN(g, "obj_screen"), vD = varN(g, "fade_direction"); Instance* sc = g.firstOf(oS); const Value* d = sc ? sc->vars.get(vD) : nullptr;
      if (d && d->num() != 0) { in.gpBtn[0] = f % 40 >= 36; t = sinEn = 0; return; } }   // fundido en marcha (final del juego): no saltar ni moverse
    if (static const int sal = env("VS_BOTSALIDA", 0); sal && saltos > 0) {   // salir por la puerta de piso de verdad (la que guarda la partida)
        static const int oN = objN(g, "obj_nextlevel"); saltos--; espera = 0; Instance* s = g.createInstance(p->x, p->y, oN, true); s->alarm[0] = 2; logf("[bot] f%d salida de piso%c", f, 10); return; }
    if (saltos > 0 || hechas >= porPiso) {
        g.globals[vDeb] = Value(1.0); in.phys[18] = true; if (saltos > 0) saltos--; in.phys['F'] = true; hechas = 0; vistas.clear(); espera = 0; t = 0; return;
    }
    static const int crea = env("VS_BOTCREA", 0); if (crea && espera == 210) { g.createInstance(p->x, p->y - 60, crea, true); logf("[bot] creado %s f%d%c", g.d.objects[crea].name.c_str(), f, 10); }   // prueba de carga: un enemigo concreto por sala
    static const int rayo = env("VS_BOTRAYO", 0) ? objN(g, std::getenv("VS_BOTRAYONOMBRE") ? std::getenv("VS_BOTRAYONOMBRE") : "obj_laser") : 0; static bool dicho = false; if (rayo && !dicho) { dicho = true; logf("[bot] rayo de prueba: objeto %d %s%c", rayo, g.d.objects[rayo].name.c_str(), 10); } if (rayo && espera > 210) { Instance* w = g.createInstance(p->x, p->y, rayo, true); double r = rnd(360); w->setDirection((float)r); w->setSpeed(8); }   // prueba de carga: un rayo por paso (88 = obj_laser)
    static const int av = env("VS_BOTAVISOS", 0); if (av && espera > 210 && espera % 30 == 0) for (int k = 0; k < av; k++) { Instance* w = g.createInstance(p->x, p->y, 787, true); double r = rnd(360) * M_PI / 180; w->setHspeed((float)(16 * std::cos(r))); w->setVspeed((float)(-16 * std::sin(r))); }   // prueba de carga: lineas de aviso de disparo
    if (static const int nb = env("VS_BOTBLOQUES", 0); nb && !creados && espera > 230 && g.instancesOf(oE).size() >= 2) {   // prueba: sala con nb bloques moviles, mitad y mitad en cada sentido
        creados = true; Instance* rm = nullptr; for (Instance* i : g.instancesOf(oR)) if (std::hypot(i->x + 120 - p->x, i->y + 120 - p->y) < 125) rm = i;
        static const int oI = objN(g, "obj_moveblock_left"), oD = objN(g, "obj_moveblock_right");
        for (int k = 0; rm && k < nb; k++) g.createInstance(rm->x + 40 + (k % 5) * 32, rm->y + 40 + (k / 5) * 32, k % 2 ? oI : oD, true);
        logf("[bot] f%d creados %d bloques%c", f, rm ? nb : 0, 10); }
    Instance* e = nullptr; double bd = 1e18; int nE = 0;
    for (Instance* i : g.instancesOf(oE)) if (i->alive && i->active) { nE++; double d = std::hypot(i->x - p->x, i->y - p->y); if (d < bd) { bd = d; e = i; } }
    { static const int fin[] = {objN(g, "obj_fadeout"), objN(g, "obj_ending"), objN(g, "obj_ending2"), objN(g, "obj_the_end")};   // durante un final no se salta nada: solo confirmar
      for (int o : fin) if (o >= 0 && g.firstOf(o)) { static int n = 0; if (n++ % 600 == 0) logf("[bot] f%d final en pantalla: %s%c", f, g.d.objects[o].name.c_str(), 10); in.gpBtn[0] = f % 40 >= 36; in.phys[18] = in.phys['F'] = false; t = sinEn = 0; return; } }
    if (e && bd > 0) { in.gpAxis[2] = (float)((e->x - p->x) / bd); in.gpAxis[3] = (float)((e->y - p->y) / bd); in.gpBtn[5] = true; if (f % 300 < 3) in.gpBtn[7] = true; }
    if (f % 45 == 0) dir = rnd(360) * M_PI / 180; in.gpAxis[0] = (float)std::cos(dir); in.gpAxis[1] = (float)std::sin(dir);
    if (f % 90 < 3) in.gpBtn[4] = true; if (f % 60 >= 57) in.gpBtn[0] = true;
    sinEn = nE ? 0 : sinEn + 1; t++;
    static const int oQ = std::getenv("VS_BOTQUEDA") ? objN(g, std::getenv("VS_BOTQUEDA")) : -1;   // prueba: quedarse en la primera sala que tenga 4 o mas de ese objeto
    static const size_t nQ = std::getenv("VS_BOTQUEDAN") ? std::atoi(std::getenv("VS_BOTQUEDAN")) : 4;
    if (oQ >= 0 && g.instancesOf(oQ).size() >= nQ) { static bool visto = false; if (!visto) { visto = true; logf("[bot] f%d se queda: %d de %s%c", f, (int)g.instancesOf(oQ).size(), std::getenv("VS_BOTQUEDA"), 10); } return; }
    if (t < lim && !(sinEn > 150 && t > 200)) return;
    Value* cg = p->vars.get(vCango); if (cg && !cg->truthy() && t < lim * 2) return;
    Instance* q = nullptr; for (Instance* i : g.instancesOf(oR)) if (i->alive && !vistas.count(i->id)) { q = i; if (rnd(3) == 0) break; }
    const int pisoV = g.globals[vPiso].ival();
    logf("[bot] f%d piso %d sala %s: %d pasos, quedan %d enemigos (%d jefes), %d instancias%c", f, pisoV, sala.c_str(), t, nE, (int)g.instancesOf(oB).size(), (int)g.insts.size(), 10);
    t = sinEn = 0; hechas++; if (!q) { hechas = porPiso; return; }
    vistas.insert(q->id); sala = g.d.objects[q->obj].name; p->x = p->xprev = q->x + 120; p->y = p->yprev = q->y + 120; gGeomEpoch++; geomTouchObj(p->obj);
}
} // namespace vs
