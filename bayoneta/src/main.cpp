#include <gint/display.h>
#include <gint/keyboard.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Estructura para dirección de codo (0=X, 1=Y, 2=Z) y sentido (+1 o -1)
typedef struct {
    int axis;
    int sign;
} DirCodo;

// Vector unitario según eje y signo
void obtener_vector(DirCodo d, double v[3]) {
    v[0] = (d.axis == 0) ? (double)d.sign : 0.0;
    v[1] = (d.axis == 1) ? (double)d.sign : 0.0;
    v[2] = (d.axis == 2) ? (double)d.sign : 0.0;
}

// Dibuja el prisma isométrico y los codos dinámicos a la izquierda
void dibujar_prisma(DirCodo abajo, DirCodo arriba, double dx, double dy, double dz) {
    int ox = 75, oy = 155;
    int wx = 75, wy = 32;
    int yx = -42, yy = -22;
    int hz = -75;

    // Vértices de la base
    int p0x = ox,           p0y = oy;
    int p1x = ox + wx,      p1y = oy - wy;
    int p2x = ox + wx + yx, p2y = oy - wy + yy;
    int p3x = ox + yx,      p3y = oy + yy;

    // Vértices superiores
    int t0x = p0x, t0y = p0y + hz;
    int t1x = p1x, t1y = p1y + hz;
    int t2x = p2x, t2y = p2y + hz;
    int t3x = p3x, t3y = p3y + hz;

    // Aristas del prisma
    uint16_t c_caja = C_RGB(16, 16, 16);
    dline(p0x, p0y, p1x, p1y, c_caja);
    dline(p1x, p1y, p2x, p2y, c_caja);
    dline(p2x, p2y, p3x, p3y, C_BLACK);
    dline(p3x, p3y, p0x, p0y, C_BLACK);

    dline(t0x, t0y, t1x, t1y, C_BLACK);
    dline(t1x, t1y, t2x, t2y, C_BLACK);
    dline(t2x, t2y, t3x, t3y, C_BLACK);
    dline(t3x, t3y, t0x, t0y, C_BLACK);

    dline(p0x, p0y, t0x, t0y, c_caja);
    dline(p1x, p1y, t1x, t1y, c_caja);
    dline(p2x, p2y, t2x, t2y, C_BLACK);
    dline(p3x, p3y, t3x, t3y, C_BLACK);

    // Esquinas de inicio y fin según signos de dX, dY, dZ
    int sx = (dx >= 0) ? 0 : 1;
    int sy = (dy >= 0) ? 0 : 1;
    int sz = (dz >= 0) ? 0 : 1;

    int start_x = ox + (sx ? wx : 0) + (sy ? yx : 0);
    int start_y = oy - (sx ? wy : 0) + (sy ? yy : 0) + (sz ? hz : 0);

    int end_x = ox + (!sx ? wx : 0) + (!sy ? yx : 0);
    int end_y = oy - (!sx ? wy : 0) + (!sy ? yy : 0) + (!sz ? hz : 0);

    // Línea roja de recorrido 3D
    for (int i = -1; i <= 1; i++) {
        dline(start_x, start_y + i, end_x, end_y + i, C_RED);
    }

    // Tramo verde CODO ABAJO
    int vx1 = 0, vy1 = 0;
    if (abajo.axis == 0) { vx1 = -16 * abajo.sign; vy1 = 7 * abajo.sign; }
    if (abajo.axis == 1) { vx1 = 14 * abajo.sign;  vy1 = 7 * abajo.sign; }
    if (abajo.axis == 2) { vx1 = 0;                vy1 = 18 * abajo.sign; }
    for (int i = -1; i <= 1; i++) {
        dline(start_x + vx1, start_y + vy1 + i, start_x, start_y + i, C_GREEN);
    }

    // Tramo verde CODO ARRIBA
    int vx2 = 0, vy2 = 0;
    if (arriba.axis == 0) { vx2 = 16 * arriba.sign;  vy2 = -7 * arriba.sign; }
    if (arriba.axis == 1) { vx2 = -14 * arriba.sign; vy2 = -7 * arriba.sign; }
    if (arriba.axis == 2) { vx2 = 0;                 vy2 = -18 * arriba.sign; }
    for (int i = -1; i <= 1; i++) {
        dline(end_x, end_y + i, end_x + vx2, end_y + vy2 + i, C_GREEN);
    }

    // Etiquetas de referencia
    dtext(10, 172, C_BLACK, "Y");
    dtext(58, 185, C_BLACK, "X");
    dtext(158, 110, C_BLACK, "dZ");
    dtext(122, 168, C_BLACK, "dX");
}

// Captura numérica rápida en milímetros o pulgadas
int capturar_numero(const char *titulo, int valor_actual, int max_val) {
    char buf[32];
    int val = 0;
    int editado = 0;

    while (1) {
        drect(110, 75, 290, 145, C_WHITE);
        drect_border(110, 75, 290, 145, C_BLACK, 2, C_BLACK);
        dtext(120, 82, C_BLACK, titulo);

        if (!editado) sprintf(buf, "[ %d ]", valor_actual);
        else sprintf(buf, "[ %d_ ]", val);
        dtext(120, 105, C_BLACK, buf);
        dtext(120, 126, C_BLACK, "EXE:OK  EXIT:Cancel");
        dupdate();

        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXE) return editado ? val : valor_actual;
        if (k == KEY_EXIT) return valor_actual;
        if (k == KEY_DEL) {
            val /= 10;
            editado = 1;
        }

        int digit = -1;
        if (k == KEY_0) digit = 0;
        else if (k == KEY_1) digit = 1;
        else if (k == KEY_2) digit = 2;
        else if (k == KEY_3) digit = 3;
        else if (k == KEY_4) digit = 4;
        else if (k == KEY_5) digit = 5;
        else if (k == KEY_6) digit = 6;
        else if (k == KEY_7) digit = 7;
        else if (k == KEY_8) digit = 8;
        else if (k == KEY_9) digit = 9;

        if (digit >= 0) {
            if (!editado) { val = digit; editado = 1; }
            else if (val * 10 + digit <= max_val) val = val * 10 + digit;
        }
    }
}
int main(void) {
    // Valores iniciales de ejemplo (del manual: a=2500, b=1200, h=1500 mm)
    DirCodo codo_abajo = {0, 1};  // +X
    DirCodo codo_arriba = {0, 1}; // +X
    int dx_mm = 2500;
    int dy_mm = 1200;
    int dz_mm = 1500;
    int diam_in = 4;              // Diámetro siempre en pulgadas (4")

    // Cursor: 0=ABAJO, 1=ARRIBA, 2=dX, 3=dY, 4=dZ, 5=DIAM
    int cursor = 0;

    // Color de sombra para el campo seleccionado (gris claro suave)
    uint16_t color_sombra = C_RGB(25, 25, 25);

    while (1) {
        dclear(C_WHITE);

        // Barra superior
        drect(0, 0, 395, 20, C_BLACK);
        dtext(75, 4, C_WHITE, "BAYONETA DOBLE GIRO 3D (mm)");

        // Cálculos vectoriales en milímetros
        double dx = (double)dx_mm;
        double dy = (double)dy_mm;
        double dz = (double)dz_mm;
        double R = sqrt(dx * dx + dy * dy + dz * dz);

        double u1[3], u2[3];
        u1[0] = (codo_abajo.axis == 0) ? codo_abajo.sign : 0.0;
        u1[1] = (codo_abajo.axis == 1) ? codo_abajo.sign : 0.0;
        u1[2] = (codo_abajo.axis == 2) ? codo_abajo.sign : 0.0;

        u2[0] = (codo_arriba.axis == 0) ? codo_arriba.sign : 0.0;
        u2[1] = (codo_arriba.axis == 1) ? codo_arriba.sign : 0.0;
        u2[2] = (codo_arriba.axis == 2) ? codo_arriba.sign : 0.0;

        double ang1 = 0.0, ang2 = 0.0, giro = 0.0, corte = 0.0;
        if (R > 0.0001) {
            double dot1 = (u1[0] * dx + u1[1] * dy + u1[2] * dz) / R;
            double dot2 = (dx * u2[0] + dy * u2[1] + dz * u2[2]) / R;
            if (dot1 > 1.0) dot1 = 1.0; if (dot1 < -1.0) dot1 = -1.0;
            if (dot2 > 1.0) dot2 = 1.0; if (dot2 < -1.0) dot2 = -1.0;

            ang1 = acos(dot1) * (180.0 / M_PI);
            ang2 = acos(dot2) * (180.0 / M_PI);

            // Ángulo de giro según eje de entrada
            if (codo_abajo.axis == 0) giro = atan2(fabs(dz), fabs(dy)) * (180.0 / M_PI);
            else if (codo_abajo.axis == 1) giro = atan2(fabs(dz), fabs(dx)) * (180.0 / M_PI);
            else giro = atan2(fabs(dy), fabs(dx)) * (180.0 / M_PI);

            // Avance de codos radio largo en mm (1.5 * DIAM_pulg * 25.4 * tan(ang/2))
            double radio_mm = 1.5 * (double)diam_in * 25.4;
            double av1 = radio_mm * tan((ang1 * M_PI / 180.0) / 2.0);
            double av2 = radio_mm * tan((ang2 * M_PI / 180.0) / 2.0);
            corte = R - av1 - av2;
            if (corte < 0) corte = 0;
        }

        // Dibujar prisma a la izquierda
        dibujar_prisma(codo_abajo, codo_arriba, dx, dy, dz);

        // Panel derecho: Campos de entrada con SOMBRA en el seleccionado
        int rx = 195;
        char txt[40];
        const char *ejes_str[3] = {"X", "Y", "Z"};

        // 0: ABAJO
        if (cursor == 0) drect(rx + 68, 25, 390, 41, color_sombra);
        drect_border(rx + 68, 25, 390, 41, C_BLACK, 1, C_BLACK);
        dtext(rx, 28, C_BLACK, "ABAJO:");
        sprintf(txt, "  %c%s", (codo_abajo.sign > 0 ? '+' : '-'), ejes_str[codo_abajo.axis]);
        dtext(rx + 85, 28, C_BLACK, txt);

        // 1: ARRIBA
        if (cursor == 1) drect(rx + 68, 44, 390, 60, color_sombra);
        drect_border(rx + 68, 44, 390, 60, C_BLACK, 1, C_BLACK);
        dtext(rx, 47, C_BLACK, "ARRIBA:");
        sprintf(txt, "  %c%s", (codo_arriba.sign > 0 ? '+' : '-'), ejes_str[codo_arriba.axis]);
        dtext(rx + 85, 47, C_BLACK, txt);

        // 2: dX (mm)
        if (cursor == 2) drect(rx + 42, 63, 390, 79, color_sombra);
        drect_border(rx + 42, 63, 390, 79, C_BLACK, 1, C_BLACK);
        dtext(rx + 18, 66, C_BLACK, "dX:");
        sprintf(txt, "%d mm", dx_mm);
        dtext(rx + 52, 66, C_BLACK, txt);

        // 3: dY (mm)
        if (cursor == 3) drect(rx + 42, 82, 390, 98, color_sombra);
        drect_border(rx + 42, 82, 390, 98, C_BLACK, 1, C_BLACK);
        dtext(rx + 18, 85, C_BLACK, "dY:");
        sprintf(txt, "%d mm", dy_mm);
        dtext(rx + 52, 85, C_BLACK, txt);

        // 4: dZ (mm)
        if (cursor == 4) drect(rx + 42, 101, 390, 117, color_sombra);
        drect_border(rx + 42, 101, 390, 117, C_BLACK, 1, C_BLACK);
        dtext(rx + 18, 104, C_BLACK, "dZ:");
        sprintf(txt, "%d mm", dz_mm);
        dtext(rx + 52, 104, C_BLACK, txt);

        // 5: DIAM (siempre en pulgadas)
        if (cursor == 5) drect(rx + 42, 120, 390, 136, color_sombra);
        drect_border(rx + 42, 120, 390, 136, C_BLACK, 1, C_BLACK);
        dtext(rx, 123, C_BLACK, "DIAM:");
        sprintf(txt, "%d\"", diam_in);
        dtext(rx + 52, 123, C_BLACK, txt);

        // Línea divisoria y Resultados (texto en negro)
        dline(rx, 141, 390, 141, C_BLACK);

        sprintf(txt, "CODO 1:  %.1f deg", ang1);
        dtext(rx, 145, C_BLACK, txt);

        sprintf(txt, "CODO 2:  %.1f deg", ang2);
        dtext(rx, 159, C_BLACK, txt);

        sprintf(txt, "GIRO:    %.1f deg", giro);
        dtext(rx, 173, C_BLACK, txt);

        sprintf(txt, "CORTE:   %.1f mm", corte);
        dtext(rx, 187, C_BLACK, txt);

        // Barra inferior de teclas de función F1 - F6
        drect(0, 204, 395, 223, C_BLACK);
        dtext(8,   208, C_WHITE, "[ X ]");
        dtext(72,  208, C_WHITE, "[ Y ]");
        dtext(136, 208, C_WHITE, "[ Z ]");
        dtext(198, 208, C_WHITE, "[+/-]");
        dtext(262, 208, C_WHITE, "[EDIT]");
        dtext(332, 208, C_WHITE, "[SALIR]");

        dupdate();

        // Lectura de teclado
        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXIT || k == KEY_F6) break;

        // Navegación subir / bajar entre los 6 campos
        if (k == KEY_UP) {
            cursor = (cursor + 5) % 6;
        } else if (k == KEY_DOWN) {
            cursor = (cursor + 1) % 6;
        }

        // Teclas F1, F2, F3: Seleccionar eje X, Y, Z en ABAJO o ARRIBA
        if (k == KEY_F1 || k == KEY_F2 || k == KEY_F3) {
            int nuevo_eje = (k == KEY_F1) ? 0 : (k == KEY_F2 ? 1 : 2);
            if (cursor == 0) codo_abajo.axis = nuevo_eje;
            else if (cursor == 1) codo_arriba.axis = nuevo_eje;
        }

        // Tecla F4 (+/-): Invierte sentido del codo o signo de la medida
        if (k == KEY_F4) {
            if (cursor == 0) codo_abajo.sign *= -1;
            else if (cursor == 1) codo_arriba.sign *= -1;
            else if (cursor == 2) dx_mm *= -1;
            else if (cursor == 3) dy_mm *= -1;
            else if (cursor == 4) dz_mm *= -1;
        }

        // Tecla EXE o F5: Ingresar datos en el campo sombreado
        if (k == KEY_EXE || k == KEY_F5) {
            if (cursor == 2) {
                int signo = (dx_mm < 0) ? -1 : 1;
                dx_mm = signo * capturar_numero("Medida dX (mm):", abs(dx_mm), 99999);
            } else if (cursor == 3) {
                int signo = (dy_mm < 0) ? -1 : 1;
                dy_mm = signo * capturar_numero("Medida dY (mm):", abs(dy_mm), 99999);
            } else if (cursor == 4) {
                int signo = (dz_mm < 0) ? -1 : 1;
                dz_mm = signo * capturar_numero("Medida dZ (mm):", abs(dz_mm), 99999);
            } else if (cursor == 5) {
                int d_nuevo = capturar_numero("Diametro (pulg):", diam_in, 60);
                if (d_nuevo > 0) diam_in = d_nuevo;
            }
        }
    }

    return 0;
}
