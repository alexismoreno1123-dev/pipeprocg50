#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/gint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "fuentes.h"
#define PI 3.14159265358979323846
int pantalla = 0, tipo_med = 1, unidad = 1, radio_t = 1, paso_in = 0;
double val_d = -1, val_off = -1, val_run = -1, res_grados = 0, res_av = 0, res_arcext = 0, res_arcint = 0, res_cut = 0, res_trav = 0;
void reiniciar_datos(void) { unidad = 1; val_d = -1; val_off = -1; val_run = -1; paso_in = 0; }
void salir_app(void) { reiniciar_datos(); pantalla = 0; gint_osmenu(); }
void mostrar_error(const char* l1, const char* l2) {
    while (1) {
        drect_border(15, 55, 381, 185, C_WHITE, 2, C_RED); drect(15, 55, 381, 80, C_RED);
        texto_mediano(168, 60, C_WHITE, "ERROR"); texto_escala(25, 92, C_BLACK, 2, l1); texto_escala(25, 118, C_BLACK, 2, l2);
        dupdate(); key_event_t ev = getkey(); if (ev.key == KEY_EXE || ev.key == KEY_DEL || ev.key == KEY_ACON) return;
    }
}
void dibujar_tubo(int x, int y) {
    int x0 = x - 8, y0 = y - 6;
    #define TX(vx) (x0 + (int)((vx) * 2.2))
    #define TY(vy) (y0 + (int)((63.0 - (vy)) * 2.2))
    dline(TX(8),TY(32),TX(11),TY(35),C_BLACK); dline(TX(4),TY(32),TX(8),TY(32),C_BLACK); dline(TX(4),TY(25),TX(4),TY(32),C_BLACK);
    dline(TX(11),TY(35),TX(36),TY(60),C_BLACK); dline(TX(4),TY(25),TX(11),TY(25),C_BLACK); dline(TX(11),TY(25),TX(15.8),TY(29.8),C_BLACK);
    dline(TX(11),TY(35),TX(15.9),TY(30),C_BLACK); dline(TX(15.8),TY(29.8),TX(38.5),TY(53),C_BLACK); dline(TX(38.5),TY(53),TX(43),TY(53),C_BLACK);
    dline(TX(43),TY(53),TX(43),TY(60),C_BLACK); dline(TX(43),TY(60),TX(36),TY(60),C_BLACK); dline(TX(31),TY(55),TX(35.5),TY(50),C_BLACK);
    dline(TX(9),TY(28),TX(37),TY(28),C_RED); dline(TX(37),TY(28),TX(37),TY(56),C_RED); dline(TX(9),TY(28),TX(37),TY(56.3),C_RED);
    #undef TX
    #undef TY
}
void formatear_medida(char *out, double val) {
    if (val < 0) { *out = 0; return; }
    if (unidad == 1) { long long tc = (long long)(val * 100.0 + 0.5); if (tc % 100 == 0) sprintf(out, "%lldmm", tc/100); else sprintf(out, "%lld.%02d", tc/100, (int)(tc%100)); return; }
    int t16 = (int)(val * 16.0 + 0.5), p = t16 / 192, r = t16 % 192, pu = r / 16, n = r % 16, d = 16;
    while (n > 0 && n % 2 == 0) { n /= 2; d /= 2; }
    if (p > 0 && n > 0) sprintf(out, "%d'%d %d/%d\"", p, pu, n, d); else if (p > 0) sprintf(out, "%d'%d\"", p, pu); else if (n > 0) sprintf(out, "%d %d/%d\"", pu, n, d); else sprintf(out, "%d\"", pu);
}
double parsear_entrada(const char *s) {
    double p = 0, pu = 0, n = 0, d = 0, c = 0, dc = 0, dv = 10.0; int ed = 0, ef = 0, ti = 0;
    for (int i = 0; *(s+i) != 0; i++) {
        char ch = *(s+i);
        if (ch >= 48 && ch <= 57) { if (!ed) c = c*10.0 + (ch-48); else { dc += (ch-48)/dv; dv *= 10.0; } }
        else if (ch == 46) ed = 1; else if (ch == 39) { p = c+dc; c=0; dc=0; ed=0; dv=10.0; ti=1; } else if (ch == 47) { n = c+dc; c=0; dc=0; ed=0; dv=10.0; ef=1; ti=1; }
        else if (ch == 32 || ch == 34) { if (ch == 34) ti=1; if (ef) { d = c+dc; if (d>0) pu += n/d; ef=0; } else pu += c+dc; c=0; dc=0; ed=0; dv=10.0; }
    }
    if (ef) { d = c+dc; if (d>0) pu += n/d; } else pu += c+dc;
    if (paso_in == 0) return (p*12.0)+pu; if (ti) unidad = 2; return (unidad == 2) ? ((p*12.0)+pu) : pu;
}
int calcular_offset(void) {
    double rad = PI/180.0, deg = 180.0/PI, r_tubo = (val_d*25.4)/2.0;
    double dt[] = {0.5,0.75,1,1.25,1.5,2,2.5,3,3.5,4,6,8,10,12,14,16,18,20,22,24,26,28,30,32,34,36,38,40,42,44,46,48};
    double rt[] = {10.65,13.35,16.7,21.1,24.15,30.15,36.5,44.45,50.8,57.15,84.15,109.55,136.5,161.9,177.8,203.2,228.5,254,279.5,305,330,355,381,406.5,432,457,482.5,508,533.5,559,584,609.5};
    for (int i = 0; i < 32; i++) if (fabs(val_d - dt[i]) < 0.02) r_tubo = rt[i];
    double R = val_d * ((radio_t == 1) ? 38.1 : 25.4), om = (unidad == 1) ? val_off : (val_off*25.4), rm = (unidad == 1) ? val_run : (val_run*25.4), eo = (unidad == 1) ? 1.0 : (1.0/25.4);
    if (tipo_med == 1) {
        double tr = sqrt(om*om + rm*rm), th = atan2(om, rm)*deg, av = tan((th/2.0)*rad)*R, ct = tr - (av*2.0);
        if (ct < 0) { mostrar_error("Codos traslapan", "Sube Offset/Run"); return 0; }
        res_grados = th; res_av = av*eo; res_cut = ct*eo; res_trav = tr*eo;
        res_arcext = ((R + r_tubo)*sin(1.0*rad)*th)*eo; res_arcint = ((R - r_tubo)*sin(1.0*rad)*th)*eo; return 1;
    }
    return 0;
}

int main(void) {
    char *txt = malloc(32), *lin = malloc(64), *fbuf = malloc(32);
    *txt = 0; int pos = 0;
    while (1) {
        dclear(C_WHITE);
        if (pantalla == 0) {
            texto_mediano(110, 5, C_RED, "PIPE OFFSET");
            dibujar_tubo(65, 50); texto_escala(75, 118, C_BLACK, 2, "C.C.");
            drect_border(70, 152, 140, 182, C_WHITE, 2, C_BLACK); texto_escala(93, 159, C_BLACK, 2, "F1");
            dibujar_tubo(235, 50); texto_escala(245, 118, C_BLACK, 2, "B.B.");
            drect_border(240, 152, 310, 182, C_WHITE, 2, C_BLACK); texto_escala(263, 159, C_BLACK, 2, "F2");
            dupdate(); key_event_t ev = getkey();
            if (ev.key == KEY_EXIT) { salir_app(); continue; }
            if (ev.key == KEY_F1 || ev.key == KEY_F2) { tipo_med = 0; radio_t = 0; pantalla = 1; }
        }
        else if (pantalla == 1) {
            texto_mediano(100, 5, C_RED, "CONFIGURACION"); dibujar_tubo(25, 55);
            texto_escala(175, 38, (tipo_med == 1) ? C_RED : C_BLACK, 2, "F1= C.C.");
            texto_escala(175, 68, (tipo_med == 2) ? C_RED : C_BLACK, 2, "F2= B.B.");
            texto_escala(175, 98, (radio_t == 1) ? C_RED : C_BLACK, 2, "F3= RL");
            texto_escala(175, 128, (radio_t == 2) ? C_RED : C_BLACK, 2, "F4= R.C");
            for (int i = 0; i < 4; i++) {
                drect_border(20 + i*92, 196, 102 + i*92, 224, C_WHITE, 2, C_BLACK);
                sprintf(lin, "F%d", i+1); texto_escala(47 + i*92, 202, C_BLACK, 2, lin);
            }
            dupdate(); key_event_t ev = getkey();
            if (ev.key == KEY_EXIT) pantalla = 0;
            else if (ev.key == KEY_F1) tipo_med = 1;
            else if (ev.key == KEY_F2) tipo_med = 2;
            else if (ev.key == KEY_F3) radio_t = 1;
            else if (ev.key == KEY_F4) radio_t = 2;
            else if (ev.key == KEY_EXE && tipo_med > 0 && radio_t > 0) { unidad = 1; reiniciar_datos(); *txt = 0; pos = 0; pantalla = 2; }
        }
        else if (pantalla == 2) {
            texto_mediano(110, 5, C_RED, "PIPE OFFSET");
            sprintf(lin, "%s %s", (tipo_med == 1) ? "CC" : "BB", (radio_t == 1) ? "RL" : "RC");
            texto_escala(15, 32, C_BLACK, 2, lin); dibujar_tubo(15, 62);
            if (val_d < 0) *fbuf = 0; else { int ub = unidad; unidad = 2; formatear_medida(fbuf, val_d); unidad = ub; }
            sprintf(lin, "o=%s", fbuf); texto_escala(145, 36, C_BLACK, 2, lin);
            formatear_medida(fbuf, val_off); sprintf(lin, "off=%s", fbuf); texto_escala(145, 64, C_BLACK, 2, lin);
            formatear_medida(fbuf, val_run); sprintf(lin, "Run=%s", fbuf); texto_escala(145, 92, C_BLACK, 2, lin);
            const char *etq = (paso_in == 0) ? "o" : ((paso_in == 1) ? "off" : "Run");
            drect_border(10, 146, 386, 180, C_WHITE, 2, C_BLACK); sprintf(lin, "%s=%s_", etq, txt); texto_escala(18, 155, C_BLACK, 2, lin);
            drect_border(4,196,76,224,C_WHITE,2,C_BLACK); texto_escala(12,202,C_BLACK,2,"Feet");
            drect_border(80,196,152,224,C_WHITE,2,C_BLACK); texto_escala(88,202,C_BLACK,2,"inch");
            drect_border(156,196,200,224,C_WHITE,2,C_BLACK); texto_escala(172,202,C_BLACK,2,"/");
            drect_border(204,196,276,224,C_WHITE,2,C_BLACK); texto_escala(212,202,C_BLACK,2,"Back");
            drect_border(320,196,392,224,C_WHITE,2,C_BLACK); texto_escala(328,202,C_BLACK,2,"Exit");
            dupdate(); key_event_t ev = getkey();
           if (ev.key == KEY_EXIT || ev.key == KEY_F6) {
    pantalla = 1;
    continue;
}
if (ev.key == KEY_F4) {
    if (paso_in > 0) {
        paso_in--;
        if (paso_in == 0) val_d = -1;
        else val_off = -1;
        *txt = 0;
        pos = 0;
    } else {
        pantalla = 1;
    }
    continue;
}
            if (ev.key == KEY_DEL && pos > 0) { pos--; *(txt + pos) = 0; }
            if (pos < 16) {
                if (ev.key == KEY_0) *(txt + pos++) = 48; else if (ev.key == KEY_1) *(txt + pos++) = 49;
                else if (ev.key == KEY_2) *(txt + pos++) = 50; else if (ev.key == KEY_3) *(txt + pos++) = 51;
                else if (ev.key == KEY_4) *(txt + pos++) = 52; else if (ev.key == KEY_5) *(txt + pos++) = 53;
                else if (ev.key == KEY_6) *(txt + pos++) = 54; else if (ev.key == KEY_7) *(txt + pos++) = 55;
                else if (ev.key == KEY_8) *(txt + pos++) = 56; else if (ev.key == KEY_9) *(txt + pos++) = 57;
                else if (ev.key == KEY_DOT) *(txt + pos++) = 46;
                else if (ev.key == KEY_F1) { *(txt + pos++) = 39; *(txt + pos++) = 32; }
                else if (ev.key == KEY_F2) *(txt + pos++) = 34; else if (ev.key == KEY_F3) *(txt + pos++) = 47;
                *(txt + pos) = 0;
            }
            if (ev.key == KEY_EXE && pos > 0) {
                double v = parsear_entrada(txt);
                if (v > 0) {
                    if (paso_in == 0) { val_d = v; paso_in = 1; } else if (paso_in == 1) { val_off = v; paso_in = 2; }
                    else { val_run = v; if (calcular_offset()) pantalla = 3; else reiniciar_datos(); }
                    *txt = 0; pos = 0;
                }
            }
        }
        else if (pantalla == 3) {
            const char *tit = (tipo_med == 1) ? "SOLUCION C.C." : "SOLUCION B.B.";
            texto_mediano(100, 5, C_RED, tit); dibujar_tubo(10, 55);
            long long gc = (long long)(res_grados * 100.0 + 0.5);
            sprintf(lin, "Gr=%lld.%02d", gc / 100, (int)(gc % 100)); texto_escala(115, 32, C_BLACK, 2, lin);
            formatear_medida(fbuf, res_av); sprintf(lin, "AV=%s", fbuf); texto_escala(115, 58, C_BLACK, 2, lin);
            formatear_medida(fbuf, res_arcext); sprintf(lin, "A.ex=%s", fbuf); texto_escala(115, 84, C_BLACK, 2, lin);
            formatear_medida(fbuf, res_arcint); sprintf(lin, "A.in=%s", fbuf); texto_escala(115, 110, C_BLACK, 2, lin);
            formatear_medida(fbuf, res_cut); sprintf(lin, "Cut=%s", fbuf); texto_escala(115, 136, C_BLACK, 2, lin);
            formatear_medida(fbuf, res_trav); sprintf(lin, "Trv=%s", fbuf); texto_escala(115, 162, C_BLACK, 2, lin);
            drect_border(4, 196, 96, 224, C_WHITE, 2, C_BLACK); texto_escala(12, 202, C_BLACK, 2, "NUEVO");
            drect_border(300, 196, 392, 224, C_WHITE, 2, C_BLACK); texto_escala(308, 202, C_BLACK, 2, "SALIR");
            dupdate(); key_event_t ev = getkey();
            if (ev.key == KEY_F1 || ev.key == KEY_ACON || ev.key == KEY_EXE) { reiniciar_datos(); *txt = 0; pos = 0; pantalla = 2; }
            else if (ev.key == KEY_F6 || ev.key == KEY_EXIT) pantalla = 0;
        }
    }
    return 0;
}
