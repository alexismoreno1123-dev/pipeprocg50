#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/gint.h>
#include <math.h>
#include "fuentes.h"
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979323846

double A = -1, B = -1, C = -1, a = -1, b = -1, c = -1;
int datos_ingresados = 0, modo = 0;

void reiniciar_todo(void) {
    A = -1; B = -1; C = -1; a = -1; b = -1; c = -1;
    datos_ingresados = 0;
}

void salir_programa(void) {
    reiniciar_todo(); modo = 0; gint_osmenu();
}

void mostrar_error(const char* l1, const char* l2) {
    while (1) {
        drect_border(30, 65, 366, 176, C_WHITE, 2, C_RED);
        drect(30, 65, 366, 87, C_RED);
        texto_mediano(168, 69, C_WHITE, "ERROR");
        texto_mediano(42, 98, C_BLACK, l1);
        texto_mediano(42, 122, C_BLACK, l2);
        texto_mediano(42, 146, C_BLACK, "Oprimir [DEL] para seguir");
        dupdate();
        key_event_t ev = getkey();
        if (ev.key == KEY_EXIT) { salir_programa(); return; }
        if (ev.key == KEY_EXE || ev.key == KEY_DEL || ev.key == KEY_ACON) return;
    }
}

void mostrar_valor(int x, int y, int col, const char* let, double val) {
    char *buf = malloc(32);
    if (val < 0) { sprintf(buf, "%s=", let); texto_mediano(x, y, col, buf); free(buf); return; }
    long long tc = (long long)(val * 100.0 + 0.5);
    if (tc % 100 == 0) sprintf(buf, "%s= %lld", let, tc / 100);
    else sprintf(buf, "%s= %lld.%02d", let, tc / 100, (int)(tc % 100));
    texto_mediano(x, y, col, buf);
    free(buf);
}

double texto_a_numero(const char* s) {
    double r = 0.0, d = 0.0, div = 10.0;
    int es_d = 0;
    for (int i = 0; *(s + i) != '\0'; i++) {
        char ch = *(s + i);
        if (ch == '.') es_d = 1;
        else if (ch >= '0' && ch <= '9') {
            if (!es_d) r = r * 10.0 + (ch - '0');
            else { d += (ch - '0') / div; div *= 10.0; }
        }
    }
    return r + d;
}

double pedir_numero(const char* nom, int yc) {
    char *txt = malloc(24), *lin = malloc(48);
    *txt = '\0';
    int pos = 0, pto = 0;
    while (1) {
        drect(15, yc, 185, yc + 28, C_WHITE);
        drect_border(15, yc, 185, yc + 28, C_NONE, 1, C_BLACK);
        sprintf(lin, "%s = %s_", nom, txt);
        texto_mediano(22, yc + 7, C_BLACK, lin);
        dupdate();
        key_event_t ev = getkey();
        if (ev.key == KEY_EXIT) { free(txt); free(lin); salir_programa(); return -1; }
        if (ev.key == KEY_DEL && pos == 0) { free(txt); free(lin); return -1; }
        if (ev.key == KEY_EXE && pos > 0) break;
        if (ev.key == KEY_DEL && pos > 0) {
            pos--; if (*(txt + pos) == '.') pto = 0; *(txt + pos) = '\0';
        }
        if (pos < 12) {
            if (ev.key == KEY_0) *(txt + pos++) = '0';
            else if (ev.key == KEY_1) *(txt + pos++) = '1';
            else if (ev.key == KEY_2) *(txt + pos++) = '2';
            else if (ev.key == KEY_3) *(txt + pos++) = '3';
            else if (ev.key == KEY_4) *(txt + pos++) = '4';
            else if (ev.key == KEY_5) *(txt + pos++) = '5';
            else if (ev.key == KEY_6) *(txt + pos++) = '6';
            else if (ev.key == KEY_7) *(txt + pos++) = '7';
            else if (ev.key == KEY_8) *(txt + pos++) = '8';
            else if (ev.key == KEY_9) *(txt + pos++) = '9';
            else if (ev.key == KEY_DOT && !pto) { *(txt + pos++) = '.'; pto = 1; }
            *(txt + pos) = '\0';
        }
    }
    double val = texto_a_numero(txt);
    free(txt); free(lin);
    return (val > 0) ? val : -1;
}

void resolver_rectangulo(void) {
    double rad = PI / 180.0, deg = 180.0 / PI;
    if (b > 0 && a < 0) a = 90.0 - b;
    if (A > 0 && B > 0) { C = sqrt(A*A + B*B); a = atan(A/B)*deg; b = 90.0 - a; }
    else if (A > 0 && C > 0 && C > A) { B = sqrt(C*C - A*A); a = asin(A/C)*deg; b = 90.0 - a; }
    else if (B > 0 && C > 0 && C > B) { A = sqrt(C*C - B*B); b = asin(B/C)*deg; a = 90.0 - b; }
    else if (A > 0 && a > 0) { b = 90.0 - a; B = A / tan(a*rad); C = A / sin(a*rad); }
    else if (B > 0 && a > 0) { b = 90.0 - a; A = B * tan(a*rad); C = B / cos(a*rad); }
    else if (C > 0 && a > 0) { b = 90.0 - a; A = C * sin(a*rad); B = C * cos(a*rad); }
}

int resolver_triangulo3(void) {
    double rad = PI / 180.0, deg = 180.0 / PI;
    if (a > 0 && b > 0 && c < 0) c = 180.0 - a - b;
    else if (a > 0 && c > 0 && b < 0) b = 180.0 - a - c;
    else if (b > 0 && c > 0 && a < 0) a = 180.0 - b - c;

    if (A > 0 && B > 0 && C > 0) {
        if (A + B <= C || A + C <= B || B + C <= A) { mostrar_error("Lados no forman", "un triangulo valido"); return 0; }
        a = acos((B*B + C*C - A*A) / (2.0*B*C)) * deg;
        b = acos((A*A + C*C - B*B) / (2.0*A*C)) * deg;
        c = 180.0 - a - b; return 1;
    }
    if (a > 0 && b > 0 && c > 0) {
        if (A > 0) { B = A*sin(b*rad)/sin(a*rad); C = A*sin(c*rad)/sin(a*rad); }
        else if (B > 0) { A = B*sin(a*rad)/sin(b*rad); C = B*sin(c*rad)/sin(b*rad); }
        else if (C > 0) { A = C*sin(a*rad)/sin(c*rad); B = C*sin(b*rad)/sin(c*rad); }
        return 1;
    }
    if (B > 0 && C > 0 && a > 0) {
        A = sqrt(B*B + C*C - 2.0*B*C*cos(a*rad));
        b = acos((A*A + C*C - B*B) / (2.0*A*C)) * deg; c = 180.0 - a - b; return 1;
    }
    if (A > 0 && C > 0 && b > 0) {
        B = sqrt(A*A + C*C - 2.0*A*C*cos(b*rad));
        a = acos((B*B + C*C - A*A) / (2.0*B*C)) * deg; c = 180.0 - a - b; return 1;
    }
    if (A > 0 && B > 0 && c > 0) {
        C = sqrt(A*A + B*B - 2.0*A*B*cos(c*rad));
        a = acos((B*B + C*C - A*A) / (2.0*B*C)) * deg; b = 180.0 - a - c; return 1;
    }
    double *l1=0, *l2=0, *l3=0, *g1=0, *g2=0, *g3=0;
    if (A>0 && a>0 && B>0) { l1=&A; g1=&a; l2=&B; g2=&b; l3=&C; g3=&c; }
    else if (A>0 && a>0 && C>0) { l1=&A; g1=&a; l2=&C; g2=&c; l3=&B; g3=&b; }
    else if (B>0 && b>0 && A>0) { l1=&B; g1=&b; l2=&A; g2=&a; l3=&C; g3=&c; }
    else if (B>0 && b>0 && C>0) { l1=&B; g1=&b; l2=&C; g2=&c; l3=&A; g3=&a; }
    else if (C>0 && c>0 && A>0) { l1=&C; g1=&c; l2=&A; g2=&a; l3=&B; g3=&b; }
    else if (C>0 && c>0 && B>0) { l1=&C; g1=&c; l2=&B; g2=&b; l3=&A; g3=&a; }
    if (l1) {
        double sb = (*l2) * sin((*g1)*rad) / (*l1);
        if (sb > 1.0) { mostrar_error("No existe triangulo", "con esos datos"); return 0; }
        *g2 = asin(sb)*deg; *g3 = 180.0 - (*g1) - (*g2);
        if (*g3 <= 0) { mostrar_error("Angulos invalidos", "superan 180 grados"); return 0; }
        *l3 = (*l1) * sin((*g3)*rad) / sin((*g1)*rad);
        return 1;
    }
    return 0;
}

int main(void) {
    reiniciar_todo(); modo = 0;
    while (1) {
        dclear(C_WHITE);
        if (modo == 0) {
            texto_mediano(72, 12, C_RGB(16, 16, 16), "SOLUCION TRIANGULO");
            texto_mediano(70, 10, C_RED, "SOLUCION TRIANGULO");
            dline(55, 145, 165, 145, C_BLACK); dline(165, 65, 165, 145, C_BLACK); dline(55, 145, 165, 65, C_BLACK);
            drect_border(75, 160, 145, 188, C_WHITE, 2, C_BLACK); texto_escala(98, 167, C_BLACK, 2, "F1");
            dline(285, 60, 230, 145, C_BLACK); dline(285, 60, 340, 145, C_BLACK); dline(230, 145, 340, 145, C_BLACK);
            drect_border(250, 160, 320, 188, C_WHITE, 2, C_BLACK); texto_escala(273, 167, C_BLACK, 2, "F2");
            dupdate(); key_event_t t = getkey();
            if (t.key == KEY_EXIT) { salir_programa(); continue; }
            if (t.key == KEY_F1) { reiniciar_todo(); modo = 1; }
            else if (t.key == KEY_F2) { reiniciar_todo(); modo = 2; }
            continue;
        }
        if (modo == 1) {
            texto_mediano(72, 7, C_RGB(16, 16, 16), "TRIANGULO RECTANGULO");
            texto_mediano(70, 5, C_RED, "TRIANGULO RECTANGULO");
            mostrar_valor(20, 30, C_BLACK, "A", A); mostrar_valor(20, 50, C_BLACK, "B", B);
            mostrar_valor(20, 70, C_BLACK, "C", C); mostrar_valor(20, 90, C_BLACK, "a", a);
            mostrar_valor(20, 110, C_BLACK, "b", b);
            texto_escala(310, 100, C_BLACK, 2, "A"); texto_escala(249, 160, C_BLACK, 2, "B"); texto_escala(239, 85, C_BLACK, 2, "C");
            dline(200, 150, 300, 150, C_BLACK); dline(300, 50, 300, 150, C_BLACK); dline(300, 50, 200, 150, C_BLACK);
            if (datos_ingresados < 2) {
                drect_border(4,198,64,222,C_WHITE,2,C_BLACK); drect_border(70,198,130,222,C_WHITE,2,C_BLACK);
                drect_border(136,198,196,222,C_WHITE,2,C_BLACK); drect_border(202,198,262,222,C_WHITE,2,C_BLACK);
                drect_border(268,198,328,222,C_WHITE,2,C_BLACK);
                texto_escala(28,204,C_BLACK,2,"A"); texto_escala(92,204,C_BLACK,2,"B");
                texto_escala(160,204,C_BLACK,2,"C"); texto_escala(224,204,C_BLACK,2,"a"); texto_escala(288,204,C_BLACK,2,"b");
            } else {
                drect_border(4,196,73,224,C_RGB(21,30,24),2,C_BLACK); texto_mediano(10,206,C_BLACK,"DELET");
                drect_border(327,196,396,224,C_RGB(21,30,24),2,C_BLACK); texto_mediano(332,206,C_BLACK,"SALIR");
            }
            dupdate(); key_event_t t = getkey();
            if (t.key == KEY_EXIT) { reiniciar_todo(); modo = 0; continue; }
            if (datos_ingresados < 2) {
                if (t.key == KEY_F1 && A < 0) { double v = pedir_numero("A", 145); if (v > 0) { if (C > 0 && v >= C) mostrar_error("A debe ser menor", "que hipotenusa C"); else { A = v; datos_ingresados++; } } }
                else if (t.key == KEY_F2 && B < 0) { double v = pedir_numero("B", 145); if (v > 0) { if (C > 0 && v >= C) mostrar_error("B debe ser menor", "que hipotenusa C"); else { B = v; datos_ingresados++; } } }
                else if (t.key == KEY_F3 && C < 0) { double v = pedir_numero("C", 145); if (v > 0) { if ((A > 0 && v <= A) || (B > 0 && v <= B)) mostrar_error("C debe ser mayor", "que los catetos"); else { C = v; datos_ingresados++; } } }
                else if (t.key == KEY_F4 && a < 0) { if (b > 0) mostrar_error("Ya ingresaste b", "Ingresa un lado"); else { double v = pedir_numero("a", 145); if (v > 0) { if (v >= 90) mostrar_error("Angulo a debe ser", "menor a 90 grados"); else { a = v; datos_ingresados++; } } } }
                else if (t.key == KEY_F5 && b < 0) { if (a > 0) mostrar_error("Ya ingresaste a", "Ingresa un lado"); else { double v = pedir_numero("b", 145); if (v > 0) { if (v >= 90) mostrar_error("Angulo b debe ser", "menor a 90 grados"); else { b = v; datos_ingresados++; } } } }
                if (datos_ingresados == 2) resolver_rectangulo();
            } else {
                if (t.key == KEY_F1 || t.key == KEY_ACON) reiniciar_todo();
                else if (t.key == KEY_F6) { reiniciar_todo(); modo = 0; continue; }
            }
        } else if (modo == 2) {
            texto_mediano(62, 7, C_RGB(16, 16, 16), "TRIANGULO OBLICUANGULO");
            texto_mediano(60, 5, C_RED, "TRIANGULO OBLICUANGULO");
            mostrar_valor(20, 28, C_BLACK, "A", A); mostrar_valor(20, 48, C_BLACK, "B", B);
            mostrar_valor(20, 68, C_BLACK, "C", C); mostrar_valor(20, 88, C_BLACK, "a", a);
            mostrar_valor(20, 108, C_BLACK, "b", b); mostrar_valor(20, 128, C_BLACK, "c", c);
            dline(280, 45, 225, 145, C_BLACK); dline(280, 45, 335, 145, C_BLACK); dline(225, 145, 335, 145, C_BLACK);
            texto_escala(232, 85, C_BLACK, 2, "B"); texto_escala(318, 85, C_BLACK, 2, "A"); texto_escala(274, 152, C_BLACK, 2, "C");
            if (datos_ingresados < 3) {
                drect_border(4,198,66,222,C_WHITE,2,C_BLACK); drect_border(70,198,132,222,C_WHITE,2,C_BLACK);
                drect_border(136,198,198,222,C_WHITE,2,C_BLACK); drect_border(202,198,264,222,C_WHITE,2,C_BLACK);
                drect_border(268,198,330,222,C_WHITE,2,C_BLACK); drect_border(334,198,392,222,C_WHITE,2,C_BLACK);
                texto_escala(28,204,C_BLACK,2,"A"); texto_escala(94,204,C_BLACK,2,"B"); texto_escala(160,204,C_BLACK,2,"C");
                texto_escala(226,204,C_BLACK,2,"a"); texto_escala(292,204,C_BLACK,2,"b"); texto_escala(356,204,C_BLACK,2,"c");
            } else {
                drect_border(4,196,73,224,C_RGB(21,30,24),2,C_BLACK); texto_mediano(10,206,C_BLACK,"DELET");
                drect_border(327,196,396,224,C_RGB(21,30,24),2,C_BLACK); texto_mediano(332,206,C_BLACK,"SALIR");
            }
            dupdate(); key_event_t t = getkey();
            if (t.key == KEY_EXIT) { reiniciar_todo(); modo = 0; continue; }
            if (datos_ingresados < 3) {
                int ang = (a > 0) + (b > 0) + (c > 0);
                double sum = ((a > 0) ? a : 0) + ((b > 0) ? b : 0) + ((c > 0) ? c : 0);
                if (t.key == KEY_F1 && A < 0) { double v = pedir_numero("A", 160); if (v > 0) { A = v; datos_ingresados++; } }
                else if (t.key == KEY_F2 && B < 0) { double v = pedir_numero("B", 160); if (v > 0) { B = v; datos_ingresados++; } }
                else if (t.key == KEY_F3 && C < 0) { double v = pedir_numero("C", 160); if (v > 0) { C = v; datos_ingresados++; } }
                else if (t.key == KEY_F4 && a < 0) { if (ang >= 2) mostrar_error("Maximo 2 angulos", "Ingresa un lado"); else { double v = pedir_numero("a", 160); if (v > 0) { if (sum + v >= 180) mostrar_error("Suma de angulos", "debe ser < 180"); else { a = v; datos_ingresados++; } } } }
                else if (t.key == KEY_F5 && b < 0) { if (ang >= 2) mostrar_error("Maximo 2 angulos", "Ingresa un lado"); else { double v = pedir_numero("b", 160); if (v > 0) { if (sum + v >= 180) mostrar_error("Suma de angulos", "debe ser < 180"); else { b = v; datos_ingresados++; } } } }
                else if (t.key == KEY_F6 && c < 0) { if (ang >= 2) mostrar_error("Maximo 2 angulos", "Ingresa un lado"); else { double v = pedir_numero("c", 160); if (v > 0) { if (sum + v >= 180) mostrar_error("Suma de angulos", "debe ser < 180"); else { c = v; datos_ingresados++; } } } }
                if (datos_ingresados == 3 && !resolver_triangulo3()) reiniciar_todo();
            } else {
                if (t.key == KEY_F1 || t.key == KEY_ACON) reiniciar_todo();
                else if (t.key == KEY_F6) { reiniciar_todo(); modo = 0; continue; }
            }
        }
    }
    return 0;
}
