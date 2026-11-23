#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/gint.h>
#include <stdio.h>
#include "fuentes.h"
#include "imagenes.h"
extern bopti_image_t injerto90;
extern bopti_image_t injerto_inclinado;

extern "C" double sin(double);
extern "C" double cos(double);
extern "C" double tan(double);
extern "C" double sqrt(double);

namespace {
const double PI = 3.14159265358979323846;

enum class Screen {
    Menu,
    Input,
    Result
};

enum class UnitMode {
    Millimeters,
    Imperial
};

enum class ConnectionMode {
    Perpendicular,
    Inclined
};

struct Data {
    double headerOutside = -1.0;
    double branchRadius = -1.0;
    int axes = 0;
    double inclinationDegrees = 0.0;
};

Screen screen = Screen::Menu;
UnitMode unitMode = UnitMode::Millimeters;
ConnectionMode connectionMode = ConnectionMode::Perpendicular;
Data data;
char textBuffer[32] = {};
const char *inputErrorLine1 = "";
const char *inputErrorLine2 = "";
int textPosition = 0;
int inputField = 0;
int tableStart = 0;
const int TABLE_ROWS = 6;
char savedInputs[4][32] = {};
bool inputSaved[4] = {};
UnitMode savedUnits[4] = {
    UnitMode::Millimeters,
    UnitMode::Millimeters,
    UnitMode::Millimeters,
    UnitMode::Millimeters
};

void resetData() {
    data = Data();
    textPosition = 0;
    textBuffer[0] = '\0';
    inputErrorLine1 = "";
    inputErrorLine2 = "";
    inputField = 0;
    tableStart = 0;
    for (int field = 0; field < 4; ++field) {
        savedInputs[field][0] = '\0';
        inputSaved[field] = false;
        savedUnits[field] = UnitMode::Millimeters;
    }
}

void loadSavedInput(int field) {
    textPosition = 0;
    textBuffer[0] = '\0';
    if (field < 0 || field >= 4 || !inputSaved[field])
        return;

    while (textPosition < 31 && savedInputs[field][textPosition] != '\0') {
        textBuffer[textPosition] = savedInputs[field][textPosition];
        ++textPosition;
    }
    textBuffer[textPosition] = '\0';
    unitMode = savedUnits[field];
}

void formatMillimeters(char *output, double value) {
    if (value < 0.0) {
        output[0] = '\0';
        return;
    }
    long long hundredths = static_cast<long long>(value * 100.0 + 0.5);
    if (hundredths % 100 == 0) {
        sprintf(output, "%lld mm", hundredths / 100);
    } else {
        sprintf(output, "%lld.%02d mm", hundredths / 100,
            static_cast<int>(hundredths % 100));
    }
}

void formatImperial(char *output, double inches) {
    if (inches < 0.0) {
        output[0] = '\0';
        return;
    }

    int totalSixteenth = static_cast<int>(inches * 16.0 + 0.5);
    int feet = totalSixteenth / 192;
    int remainder = totalSixteenth % 192;
    int wholeInches = remainder / 16;
    int numerator = remainder % 16;
    int denominator = 16;

    while (numerator > 0 && numerator % 2 == 0) {
        numerator /= 2;
        denominator /= 2;
    }

    if (feet > 0 && numerator > 0)
        sprintf(output, "%d' %d %d/%d\"", feet, wholeInches, numerator, denominator);
    else if (feet > 0)
        sprintf(output, "%d' %d\"", feet, wholeInches);
    else if (numerator > 0)
        sprintf(output, "%d %d/%d\"", wholeInches, numerator, denominator);
    else
        sprintf(output, "%d\"", wholeInches);
}

void formatValue(char *output, double millimeters) {
    if (unitMode == UnitMode::Millimeters)
        formatMillimeters(output, millimeters);
    else
        formatImperial(output, millimeters / 25.4);
}

bool calculateCut(double angle, double &result) {
    if (data.headerOutside <= 0.0 || data.branchRadius < 0.0)
        return false;

    double radius = data.headerOutside / 2.0;
    double branchProjection = sin(angle * PI / 180.0) * data.branchRadius;
    double radicand = radius * radius - branchProjection * branchProjection;
    if (radicand < 0.0)
        return false;

    result = radius - sqrt(radicand);
    return true;
}

bool calculateInclinedCut(double angle, double &result) {
    if (data.headerOutside <= 0.0 || data.branchRadius < 0.0 ||
        data.inclinationDegrees <= 0.0 || data.inclinationDegrees >= 180.0)
        return false;

    double radius = data.headerOutside / 2.0;
    double theta = angle * PI / 180.0;
    double inclination = data.inclinationDegrees * PI / 180.0;
    double sineInclination = sin(inclination);
    double tangentInclination = tan(inclination);
    double radicand = radius * radius -
        (data.branchRadius * sin(theta)) * (data.branchRadius * sin(theta));
    if (radicand < 0.0 || sineInclination == 0.0 ||
        tangentInclination == 0.0)
        return false;

    result = (radius - sqrt(radicand)) / sineInclination +
        (data.branchRadius - cos(theta) * data.branchRadius) /
            tangentInclination;
    return true;
}

double parseImperial(const char *text) {
    double feet = 0.0;
    double inches = 0.0;
    double numerator = 0.0;
    double denominator = 0.0;
    double decimal = 0.0;
    double divisor = 10.0;
    int afterDecimal = 0;
    int afterSlash = 0;
    int currentWhole = 0;

    for (int i = 0; text[i] != '\0'; ++i) {
        char ch = text[i];
        if (ch >= '0' && ch <= '9') {
            int digit = ch - '0';
            if (afterSlash)
                denominator = denominator * 10.0 + digit;
            else if (afterDecimal) {
                decimal += digit / divisor;
                divisor *= 10.0;
            } else
                currentWhole = currentWhole * 10 + digit;
        } else if (ch == '.') {
            afterDecimal = 1;
        } else if (ch == '\'') {
            feet = currentWhole + decimal;
            currentWhole = 0;
            decimal = 0.0;
            afterDecimal = 0;
        } else if (ch == '/') {
            numerator = currentWhole + decimal;
            currentWhole = 0;
            decimal = 0.0;
            afterSlash = 1;
        } else if (ch == '"' || ch == ' ') {
            if (afterSlash) {
                if (denominator > 0.0)
                    inches += numerator / denominator;
            } else {
                inches += currentWhole + decimal;
            }
            currentWhole = 0;
            decimal = 0.0;
            afterDecimal = 0;
            afterSlash = 0;
            numerator = 0.0;
            denominator = 0.0;
        }
    }

    if (afterSlash && denominator > 0.0)
        inches += numerator / denominator;
    else
        inches += currentWhole + decimal;

    return (feet * 12.0 + inches) * 25.4;
}

double parseInput() {
    if (unitMode == UnitMode::Millimeters) {
        double integerPart = 0.0;
        double decimalPart = 0.0;
        double divisor = 10.0;
        bool afterDecimal = false;
        for (int i = 0; textBuffer[i] != '\0'; ++i) {
            char ch = textBuffer[i];
            if (ch >= '0' && ch <= '9') {
                int digit = ch - '0';
                if (afterDecimal) {
                    decimalPart += digit / divisor;
                    divisor *= 10.0;
                } else {
                    integerPart = integerPart * 10.0 + digit;
                }
            } else if (ch == '.') {
                afterDecimal = true;
            }
        }
        return integerPart + decimalPart;
    }
    return parseImperial(textBuffer);
}

double parseDecimalValue() {
    double value = 0.0;
    double decimalPart = 0.0;
    double divisor = 10.0;
    bool afterDecimal = false;

    for (int i = 0; textBuffer[i] != '\0'; ++i) {
        char ch = textBuffer[i];
        if (ch >= '0' && ch <= '9') {
            int digit = ch - '0';
            if (afterDecimal) {
                decimalPart += digit / divisor;
                divisor *= 10.0;
            } else {
                value = value * 10.0 + digit;
            }
        } else if (ch == '.') {
            afterDecimal = true;
        }
    }
    return value + decimalPart;
}

void addDigitsKey(key_event_t event) {
    if (textPosition >= 24)
        return;

    char value = '\0';
    if (event.key == KEY_0) value = '0';
    else if (event.key == KEY_1) value = '1';
    else if (event.key == KEY_2) value = '2';
    else if (event.key == KEY_3) value = '3';
    else if (event.key == KEY_4) value = '4';
    else if (event.key == KEY_5) value = '5';
    else if (event.key == KEY_6) value = '6';
    else if (event.key == KEY_7) value = '7';
    else if (event.key == KEY_8) value = '8';
    else if (event.key == KEY_9) value = '9';
    else if (event.key == KEY_DOT) value = '.';
    else if (event.key == KEY_F1) value = '\'';
    else if (event.key == KEY_F2) value = '"';
    else if (event.key == KEY_F3) value = '/';

    if (value != '\0') {
        inputErrorLine1 = "";
        inputErrorLine2 = "";
        textBuffer[textPosition++] = value;
        textBuffer[textPosition] = '\0';
    }
}

void drawMenu() {
    dclear(C_WHITE);
    drect(0, 0, 395, 28, C_BLUE);
    texto_mediano(120, 6, C_WHITE, "PIPE CONNECTIONS");
    drect_border(8, 32, 194, 216, C_WHITE, 2, C_BLUE);
    drect_border(201, 32, 387, 216, C_WHITE, 2, C_BLUE);
   dibujar_imagen(16, 36, img_injerto90_w, img_injerto90_h, img_injerto90_data);
   dibujar_imagen(206, 36, img_inclinado_w, img_inclinado_h, img_inclinado_data);
    texto_mediano(67, 196, C_RED, "F1 = 90");
    texto_mediano(208, 196, C_RED, "F2 = INCLINADO");
    dupdate();

    key_event_t event = getkey();
    if (event.key == KEY_F1) {
        connectionMode = ConnectionMode::Perpendicular;
        resetData();
        screen = Screen::Input;
    } else if (event.key == KEY_F2) {
        connectionMode = ConnectionMode::Inclined;
        resetData();
        screen = Screen::Input;
    } else if (event.key == KEY_EXIT) {
        gint_osmenu();
    }
}

void drawInput() {
    dclear(C_WHITE);
    drect(0, 0, 395, 28, C_BLUE);
    texto_mediano(92, 6, C_WHITE, "DATOS DE ENTRADA");

    char line[64];
    char formatted[32];
    formatValue(formatted, data.headerOutside);
    sprintf(line, "D.EXT CABEZAL: %s", formatted);
    drect(8, 32, 388, 58, C_WHITE);
    texto_mediano(15, 38, C_BLACK, line);

    formatValue(formatted, data.branchRadius);
    sprintf(line, "R.INT INGERTO: %s", formatted);
    drect(8, 62, 388, 88, C_WHITE);
    texto_mediano(15, 68, C_BLACK, line);

    sprintf(line, "EJES: %d", data.axes);
    drect(8, 92, 388, 118, C_WHITE);
    texto_mediano(15, 98, C_BLACK, line);

    if (connectionMode == ConnectionMode::Inclined) {
        int angleTenths = static_cast<int>(
            data.inclinationDegrees * 10.0 + 0.5);
        sprintf(line, "INCLINACION: %d.%d grados",
            angleTenths / 10, angleTenths % 10);
        drect(8, 122, 388, 148, C_WHITE);
        texto_mediano(15, 128, C_BLACK, line);
    }

    const char *labels[] = {"D.EXT", "R.INT", "EJES", "INCL"};
    sprintf(line, "%s = %s_", labels[inputField], textBuffer);
    drect_border(10, 155, 386, 185, C_WHITE, 3, C_RED);
    texto_mediano(18, 163, C_BLACK, line);
    drect_border(2, 194, 64, 224, C_WHITE, 2, C_BLUE);
    drect_border(68, 194, 130, 224, C_WHITE, 2, C_BLUE);
    drect_border(134, 194, 196, 224, C_WHITE, 2, C_BLUE);
    drect_border(200, 194, 262, 224, C_WHITE, 2, C_BLUE);
    drect_border(266, 194, 328, 224, C_WHITE, 2, C_BLUE);
    texto_mediano(9, 202, C_BLACK, "FEET");
    texto_mediano(75, 202, C_BLACK, "INCH");
    texto_mediano(159, 202, C_BLACK, "/");
    texto_mediano(213, 202, C_BLACK, "BACK");
    texto_mediano(273, 202, C_BLACK, "NEXT");

    if (inputErrorLine1[0] != '\0') {
        drect_border(30, 72, 366, 158, C_WHITE, 3, C_RED);
        drect(30, 72, 366, 98, C_RED);
        texto_mediano(156, 77, C_WHITE, "ERROR");
        texto_mediano(48, 108, C_BLACK, inputErrorLine1);
        texto_mediano(48, 126, C_BLACK, inputErrorLine2);
        texto_mediano(110, 145, C_BLUE, "DEL/EXEL: CERRAR");
    }

    dupdate();

    key_event_t event = getkey();
    if (inputErrorLine1[0] != '\0') {
        if (event.key == KEY_EXE || event.key == KEY_DEL) {
            inputErrorLine1 = "";
            inputErrorLine2 = "";
        }
        return;
    }

    if (event.key == KEY_EXIT) {
        screen = Screen::Menu;
        resetData();
    } else if (event.key == KEY_F4) {
        if (inputField > 0) {
            --inputField;
            loadSavedInput(inputField);
        } else {
            screen = Screen::Menu;
            resetData();
        }
    } else if (event.key == KEY_DEL && textPosition > 0) {
        inputErrorLine1 = "";
        inputErrorLine2 = "";
        textBuffer[--textPosition] = '\0';
    } else if ((event.key == KEY_EXE || event.key == KEY_F5) &&
        textPosition > 0) {
        bool imperialEntry = false;
        for (int i = 0; textBuffer[i] != '\0'; ++i) {
            if (textBuffer[i] == '\'' || textBuffer[i] == '"' ||
                textBuffer[i] == '/') {
                imperialEntry = true;
                break;
            }
        }
        if (imperialEntry)
            unitMode = UnitMode::Imperial;
        else if (inputField == 0 || inputField == 1)
            unitMode = UnitMode::Millimeters;

        int committedField = inputField;
        const char *validationErrorLine1 = "";
        const char *validationErrorLine2 = "";
        if (inputField == 0) {
            double diameter = parseInput();
            if (diameter <= 0.0) {
                validationErrorLine1 = "DIAMETRO DEBE SER";
                validationErrorLine2 = "MAYOR QUE CERO";
            } else {
                data.headerOutside = diameter;
                inputField = 1;
            }
        } else if (inputField == 1) {
            double radius = parseInput();
            if (radius > data.headerOutside / 2.0) {
                validationErrorLine1 = "RADIO DEL ING. NO";
                validationErrorLine2 = "PUEDE SUPERAR R. EXT.";
            } else if (radius <= 0.0) {
                validationErrorLine1 = "RADIO DEBE SER";
                validationErrorLine2 = "MAYOR QUE CERO";
            } else {
                data.branchRadius = radius;
                inputField = 2;
            }
        } else if (inputField == 2) {
            data.axes = static_cast<int>(parseDecimalValue());
            if (data.axes < 1)
                data.axes = 1;
            inputField = 3;
        } else if (inputField == 3) {
            double inclination = parseDecimalValue();
            if (inclination < 20.0 || inclination > 89.0) {
                validationErrorLine1 = "INCLINACION FUERA";
                validationErrorLine2 = "RANGO: 20 A 89 GRADOS";
            } else {
                data.inclinationDegrees = inclination;
                inputField = 4;
            }
        }

        if (validationErrorLine1[0] != '\0') {
            inputErrorLine1 = validationErrorLine1;
            inputErrorLine2 = validationErrorLine2;
        } else {
            for (int i = 0; i < 31 && textBuffer[i] != '\0'; ++i)
                savedInputs[committedField][i] = textBuffer[i];
            savedInputs[committedField][textPosition] = '\0';
            inputSaved[committedField] = true;
            savedUnits[committedField] = unitMode;

            textPosition = 0;
            textBuffer[0] = '\0';
            inputErrorLine1 = "";
            inputErrorLine2 = "";
            int fieldCount = connectionMode == ConnectionMode::Inclined ? 4 : 3;
            if (inputField >= fieldCount) {
                screen = Screen::Result;
            } else {
                loadSavedInput(inputField);
            }
        }
    } else if (event.key == KEY_F5 && inputSaved[inputField]) {
        int lastField = connectionMode == ConnectionMode::Inclined ? 3 : 2;
        if (inputField < lastField) {
            ++inputField;
            loadSavedInput(inputField);
        } else {
            screen = Screen::Result;
        }
    } else {
        addDigitsKey(event);
    }
}

void drawResult() {
    dclear(C_WHITE);
    drect(0, 0, 395, 24, C_BLUE);
    texto_mediano(28, 5, C_WHITE, "DATOS");
    texto_mediano(223, 5, C_WHITE, "PLANTILLA");
    dline(156, 25, 156, 194, C_BLUE);

    char line[64];
    char formatted[32];
    texto_mediano(16, 32, C_BLUE, "D.EXT");
    formatValue(formatted, data.headerOutside);
    texto_mediano(16, 48, C_BLACK, formatted);

    texto_mediano(16, 78, C_BLUE, "R.INT");
    formatValue(formatted, data.branchRadius);
    texto_mediano(16, 94, C_BLACK, formatted);

    texto_mediano(16, 126, C_BLUE, "EJES");
    sprintf(line, "%d", data.axes);
    texto_mediano(16, 142, C_BLACK, line);
    if (connectionMode == ConnectionMode::Inclined) {
        int angleTenths = static_cast<int>(
            data.inclinationDegrees * 10.0 + 0.5);
        sprintf(line, "%d.%d", angleTenths / 10, angleTenths % 10);
        texto_mediano(16, 174, C_BLACK, line);
        texto_mediano(16, 158, C_BLUE, "INCL.");
    }

    texto_mediano(166, 30, C_BLUE, "GRADOS");
    texto_mediano(258, 30, C_BLUE, "CORTE");
    for (int row = 0; row < TABLE_ROWS; ++row) {
        int index = tableStart + row;
        if (index > data.axes)
            break;

        int y = 52 + row * 22;
        bool selected = row == 0;
        if (selected)
            drect(160, y - 2, 392, y + 16, C_BLUE);
        int textColor = selected ? C_WHITE : C_BLACK;

        double angle = 360.0 * index / data.axes;
        int angleTenths = static_cast<int>(angle * 10.0 + 0.5);
        if (angleTenths % 10 == 0)
            sprintf(line, "%d", angleTenths / 10);
        else
            sprintf(line, "%d.%d", angleTenths / 10, angleTenths % 10);
        texto_mediano(178, y, textColor, line);

        double cut = 0.0;
        bool calculated = connectionMode == ConnectionMode::Inclined
            ? calculateInclinedCut(angle, cut)
            : calculateCut(angle, cut);
        if (calculated) {
            formatValue(formatted, cut);
            texto_mediano(258, y, textColor, formatted);
        } else {
            texto_mediano(258, y, selected ? C_WHITE : C_RED, "ERROR");
        }
    }

    texto_mediano(8, 205, C_BLACK, " F1: EDITAR");
    dupdate();

    key_event_t event = getkey();
    if (event.key == KEY_EXE) {
        resetData();
        screen = Screen::Input;
    } else if (event.key == KEY_DOWN && tableStart + TABLE_ROWS <= data.axes) {
        ++tableStart;
    } else if (event.key == KEY_UP && tableStart > 0) {
        --tableStart;
    } else if (event.key == KEY_F1) {
        inputField = connectionMode == ConnectionMode::Inclined ? 3 : 2;
        loadSavedInput(inputField);
        screen = Screen::Input;
    } else if (event.key == KEY_EXIT) {
        resetData();
        screen = Screen::Menu;
    }
}
}

int main() {
    resetData();
    while (true) {
        switch (screen) {
        case Screen::Menu:
            drawMenu();
            break;
        case Screen::Input:
            drawInput();
            break;
        case Screen::Result:
            drawResult();
            break;
        }
    }
    return 0;
}
