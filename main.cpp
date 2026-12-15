#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <list>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include "proceso.hpp"

using namespace std;

// --- CONFIGURACIÓN GENERAL ---
const unsigned int ANCHO_VENTANA = 1280;
const unsigned int ALTO_VENTANA  = 760;
const int TAM_SO        = 128;
const int TAM_MIN_BUDDY = 16;

// --- PALETA DE COLORES PASTEL ---
const sf::Color COL_FONDO        (252, 246, 248);
const sf::Color COL_PANEL        (255, 255, 255);
const sf::Color COL_BORDE        (120, 105, 115);
const sf::Color COL_TEXTO        (65, 55, 65);
const sf::Color COL_SO           (210, 195, 235);
const sf::Color COL_LIBRE        (238, 244, 240);
const sf::Color COL_ACTIVO_ROSA  (245, 195, 205);
const sf::Color COL_ACTIVO_AZUL  (195, 225, 245);
const sf::Color COL_ACTIVO_VERDE (195, 235, 210);

const vector<sf::Color> BLOQUES_MARCO = {
    sf::Color(235, 175, 195), // Rosa
    sf::Color(155, 205, 185), // Verde menta
    sf::Color(165, 200, 230), // Azul
    sf::Color(145, 120, 115), // Café suave
    sf::Color(210, 185, 225), // Lila
    sf::Color(240, 225, 175)  // Amarillo pastel
};

const vector<sf::Color> PALETA_PROCESOS = {
    sf::Color(255, 195, 205),
    sf::Color(195, 225, 255),
    sf::Color(200, 240, 215),
    sf::Color(255, 232, 185),
    sf::Color(225, 200, 255),
    sf::Color(255, 212, 188),
    sf::Color(190, 240, 240)
};

// --- ESTADOS DE PANTALLA Y SIMULACIÓN ---
enum Pantalla { PANTALLA_BIENVENIDA, PANTALLA_MENU, PANTALLA_SIMULACION, PANTALLA_GRACIAS };
enum ModoMemoria { PRIMER_AJUSTE = 1, BUDDY_SYSTEM = 2 };

Pantalla pantallaActual = PANTALLA_BIENVENIDA;
ModoMemoria modoMemoria = PRIMER_AJUSTE;
int memoriaTotalKB = 1024;
int quantumSistema = 3;
int tamMaxProceso  = 256;

// Campos de texto del menú
string inputQuantum = "3";
string inputTamMax  = "256";
int campoActivo = 0; // 0 = ninguno, 1 = quantum, 2 = tamMax

// Estructuras de simulación
list<Proceso> memoria;
list<Proceso> colaRR;
Proceso* enCPU = nullptr;

int quantumActual = 0;
int totalCreados = 0;
int totalTerminados = 0;
bool simulacionCorriendo = false;
int scrollColaRR = 0;
vector<float> historialUsoMemoria;

// --- MARCO EXACTO EN LOS 4 BORDES ---
void dibujarMarcoBloques(sf::RenderWindow& win) {
    const float tam = 40.f;
    const int cols = 32;
    const int filas = 19;

    for (int c = 0; c < cols; ++c) {
        for (int f = 0; f < filas; ++f) {
            if (f == 0 || f == filas - 1 || c == 0 || c == cols - 1) {
                sf::RectangleShape bloque({tam, tam});
                bloque.setPosition({c * tam, f * tam});
                bloque.setFillColor(BLOQUES_MARCO[(c * 3 + f * 5) % BLOQUES_MARCO.size()]);
                bloque.setOutlineThickness(1.5f);
                bloque.setOutlineColor(sf::Color(90, 80, 85));
                win.draw(bloque);
            }
        }
    }
}

void dibujarGatitoBienvenida(sf::RenderWindow& win, float cx, float cy) {
    sf::CircleShape cabeza(68.f);
    cabeza.setOrigin({68.f, 68.f});
    cabeza.setPosition({cx, cy});
    cabeza.setFillColor(sf::Color(250, 245, 242));
    cabeza.setOutlineThickness(2.5f);
    cabeza.setOutlineColor(COL_TEXTO);
    win.draw(cabeza);

    sf::ConvexShape orejaIzq;
    orejaIzq.setPointCount(3);
    orejaIzq.setPoint(0, {cx - 58.f, cy - 32.f});
    orejaIzq.setPoint(1, {cx - 45.f, cy - 88.f});
    orejaIzq.setPoint(2, {cx - 12.f, cy - 58.f});
    orejaIzq.setFillColor(sf::Color(235, 215, 205));
    orejaIzq.setOutlineThickness(2.5f);
    orejaIzq.setOutlineColor(COL_TEXTO);
    win.draw(orejaIzq);

    sf::ConvexShape orejaDer;
    orejaDer.setPointCount(3);
    orejaDer.setPoint(0, {cx + 58.f, cy - 32.f});
    orejaDer.setPoint(1, {cx + 45.f, cy - 88.f});
    orejaDer.setPoint(2, {cx + 12.f, cy - 58.f});
    orejaDer.setFillColor(sf::Color(250, 245, 242));
    orejaDer.setOutlineThickness(2.5f);
    orejaDer.setOutlineColor(COL_TEXTO);
    win.draw(orejaDer);

    sf::CircleShape mono1(14.f), mono2(14.f), centroMono(7.f);
    mono1.setPosition({cx + 22.f, cy - 82.f});
    mono2.setPosition({cx + 44.f, cy - 72.f});
    centroMono.setPosition({cx + 38.f, cy - 72.f});
    mono1.setFillColor(COL_ACTIVO_ROSA);
    mono2.setFillColor(COL_ACTIVO_ROSA);
    centroMono.setFillColor(sf::Color(230, 145, 165));
    mono1.setOutlineThickness(2.f); mono1.setOutlineColor(COL_TEXTO);
    mono2.setOutlineThickness(2.f); mono2.setOutlineColor(COL_TEXTO);
    centroMono.setOutlineThickness(1.5f); centroMono.setOutlineColor(COL_TEXTO);
    win.draw(mono1); win.draw(mono2); win.draw(centroMono);

    sf::CircleShape ojoIzq(9.f), ojoDer(9.f), brillo1(3.f), brillo2(3.f);
    ojoIzq.setPosition({cx - 34.f, cy - 10.f});
    ojoDer.setPosition({cx + 16.f, cy - 10.f});
    ojoIzq.setFillColor(COL_TEXTO);
    ojoDer.setFillColor(COL_TEXTO);
    brillo1.setPosition({cx - 31.f, cy - 7.f});
    brillo2.setPosition({cx + 19.f, cy - 7.f});
    brillo1.setFillColor(sf::Color::White);
    brillo2.setFillColor(sf::Color::White);
    win.draw(ojoIzq); win.draw(ojoDer);
    win.draw(brillo1); win.draw(brillo2);

    sf::CircleShape mejilla1(10.f), mejilla2(10.f);
    mejilla1.setPosition({cx - 48.f, cy + 12.f});
    mejilla2.setPosition({cx + 28.f, cy + 12.f});
    mejilla1.setFillColor(sf::Color(255, 185, 200, 180));
    mejilla2.setFillColor(sf::Color(255, 185, 200, 180));
    win.draw(mejilla1); win.draw(mejilla2);

    sf::CircleShape patita(22.f);
    patita.setPosition({cx - 82.f, cy + 15.f});
    patita.setFillColor(sf::Color(250, 245, 242));
    patita.setOutlineThickness(2.5f);
    patita.setOutlineColor(COL_TEXTO);
    win.draw(patita);

    sf::CircleShape huellita(7.f);
    huellita.setPosition({cx - 67.f, cy + 30.f});
    huellita.setFillColor(COL_ACTIVO_ROSA);
    win.draw(huellita);
}

void dibujarGatitoDurmiendo(sf::RenderWindow& win, float cx, float cy) {
    sf::CircleShape cuerpo(62.f);
    cuerpo.setScale({1.25f, 0.85f});
    cuerpo.setOrigin({62.f, 62.f});
    cuerpo.setPosition({cx, cy + 18.f});
    cuerpo.setFillColor(sf::Color(238, 226, 218));
    cuerpo.setOutlineThickness(2.5f);
    cuerpo.setOutlineColor(COL_TEXTO);
    win.draw(cuerpo);

    sf::CircleShape cabeza(48.f);
    cabeza.setOrigin({48.f, 48.f});
    cabeza.setPosition({cx - 35.f, cy - 5.f});
    cabeza.setFillColor(sf::Color(248, 242, 238));
    cabeza.setOutlineThickness(2.5f);
    cabeza.setOutlineColor(COL_TEXTO);
    win.draw(cabeza);

    sf::ConvexShape o1, o2;
    o1.setPointCount(3);
    o1.setPoint(0, {cx - 72.f, cy - 28.f});
    o1.setPoint(1, {cx - 65.f, cy - 68.f});
    o1.setPoint(2, {cx - 38.f, cy - 46.f});
    o1.setFillColor(sf::Color(238, 226, 218));
    o1.setOutlineThickness(2.5f); o1.setOutlineColor(COL_TEXTO);

    o2.setPointCount(3);
    o2.setPoint(0, {cx - 30.f, cy - 46.f});
    o2.setPoint(1, {cx - 5.f,  cy - 68.f});
    o2.setPoint(2, {cx + 2.f,  cy - 28.f});
    o2.setFillColor(sf::Color(248, 242, 238));
    o2.setOutlineThickness(2.5f); o2.setOutlineColor(COL_TEXTO);
    win.draw(o1); win.draw(o2);

    sf::CircleShape m1(12.f), m2(12.f);
    m1.setPosition({cx - 22.f, cy - 64.f});
    m2.setPosition({cx - 5.f,  cy - 58.f});
    m1.setFillColor(sf::Color(225, 140, 175));
    m2.setFillColor(sf::Color(225, 140, 175));
    m1.setOutlineThickness(2.f); m1.setOutlineColor(COL_TEXTO);
    m2.setOutlineThickness(2.f); m2.setOutlineColor(COL_TEXTO);
    win.draw(m1); win.draw(m2);

    sf::RectangleShape ojo1({16.f, 3.f}), ojo2({16.f, 3.f});
    ojo1.setPosition({cx - 60.f, cy - 2.f});
    ojo2.setPosition({cx - 32.f, cy - 2.f});
    ojo1.setFillColor(COL_TEXTO);
    ojo2.setFillColor(COL_TEXTO);
    win.draw(ojo1); win.draw(ojo2);
}

// --- LÓGICA DE MEMORIA Y ROUND ROBIN ---
int siguientePotenciaDe2(int n) {
    int p = TAM_MIN_BUDDY;
    while (p < n) p *= 2;
    return p;
}

Proceso crearBloqueLibre(int tam) {
    Proceso libre(tam);
    libre.setTamanioProceso(tam);
    libre.setTamanioBloque(tam);
    libre.setTiempoRestante(0);
    return libre;
}

void limpiarSimulacion() {
    memoria.clear();
    colaRR.clear();
    if (enCPU) { delete enCPU; enCPU = nullptr; }
    quantumActual = 0;
    totalCreados = 0;
    totalTerminados = 0;
    idUltimoProceso = 0;
    scrollColaRR = 0;
    simulacionCorriendo = false;
    historialUsoMemoria.clear();
}

void inicializarSimulacion() {
    limpiarSimulacion();

    // Bloque del Sistema Operativo (128 KB a la izquierda)
    memoria.push_back(Proceso(TAM_SO));

    int libreInicial = memoriaTotalKB - TAM_SO;
    if (modoMemoria == PRIMER_AJUSTE) {
        memoria.push_back(crearBloqueLibre(libreInicial));
    } else {
        int restante = libreInicial;
        int pot = TAM_SO;
        while (restante > 0) {
            if (restante & pot) {
                memoria.push_back(crearBloqueLibre(pot));
                restante -= pot;
            }
            pot *= 2;
        }
    }
}

void fusionarPrimerAjuste() {
    auto it = memoria.begin();
    if (it != memoria.end()) ++it;
    while (it != memoria.end()) {
        auto sig = next(it);
        if (sig != memoria.end() && it->getId() == 0 && sig->getId() == 0) {
            int nuevoTam = it->getTamanioBloque() + sig->getTamanioBloque();
            *it = crearBloqueLibre(nuevoTam);
            memoria.erase(sig);
        } else {
            ++it;
        }
    }
}

void fusionarBuddies() {
    bool cambio = true;
    while (cambio) {
        cambio = false;
        int offsetUsuario = 0;
        auto it = memoria.begin();
        if (it != memoria.end()) ++it; // Saltar SO

        while (it != memoria.end()) {
            auto sig = next(it);
            int tam = it->getTamanioBloque();

            if (sig != memoria.end() &&
                it->getId() == 0 && sig->getId() == 0 &&
                tam == sig->getTamanioBloque() &&
                (offsetUsuario % (tam * 2) == 0)) {

                *it = crearBloqueLibre(tam * 2);
                memoria.erase(sig);
                cambio = true;
                break;
            }
            offsetUsuario += tam;
            ++it;
        }
    }
}

bool asignarMemoria(Proceso& p) {
    if (modoMemoria == PRIMER_AJUSTE) {
        auto it = memoria.begin();
        if (it != memoria.end()) ++it;
        for (; it != memoria.end(); ++it) {
            if (it->getId() == 0 && it->getTamanioBloque() >= p.getTamanioProceso()) {
                int sobrante = it->getTamanioBloque() - p.getTamanioProceso();
                p.setTamanioBloque(p.getTamanioProceso());
                it->asignarDatos(p);
                if (sobrante > 0) {
                    memoria.insert(next(it), crearBloqueLibre(sobrante));
                }
                return true;
            }
        }
    } else {
        int tamReq = siguientePotenciaDe2(p.getTamanioProceso());
        p.setTamanioBloque(tamReq);

        auto mejor = memoria.end();
        auto it = memoria.begin();
        if (it != memoria.end()) ++it;
        for (; it != memoria.end(); ++it) {
            if (it->getId() == 0 && it->getTamanioBloque() >= tamReq) {
                if (mejor == memoria.end() || it->getTamanioBloque() < mejor->getTamanioBloque()) {
                    mejor = it;
                }
            }
        }
        if (mejor != memoria.end()) {
            while (mejor->getTamanioBloque() > tamReq) {
                int mitad = mejor->getTamanioBloque() / 2;
                *mejor = crearBloqueLibre(mitad);
                memoria.insert(next(mejor), crearBloqueLibre(mitad));
            }
            mejor->asignarDatos(p);
            return true;
        }
    }
    return false;
}

void liberarMemoria(int idProc) {
    for (auto& b : memoria) {
        if (b.getId() == idProc) {
            int tamBloque = b.getTamanioBloque();
            b = crearBloqueLibre(tamBloque);
            break;
        }
    }
    if (modoMemoria == PRIMER_AJUSTE) fusionarPrimerAjuste();
    else fusionarBuddies();
}

void generarProcesoAutomatico() {
    int maxPermitido = max(32, min(tamMaxProceso, memoriaTotalKB - TAM_SO));
    int tam = (rand() % (maxPermitido - 16 + 1)) + 16;
    int rafaga = (rand() % 6) + 2;

    Proceso nuevo;
    nuevo.setTamanioProceso(tam);
    nuevo.setTiempoEjecucion(rafaga);

    if (asignarMemoria(nuevo)) {
        colaRR.push_back(nuevo);
        totalCreados++;
    } else {
        idUltimoProceso--;
    }
}

void ejecutarTickSimulacion() {
    if (rand() % 100 < 50) {
        generarProcesoAutomatico();
    }

    if (enCPU == nullptr && !colaRR.empty()) {
        enCPU = new Proceso();
        enCPU->asignarDatos(colaRR.front());
        colaRR.pop_front();
        quantumActual = 0;
        if (scrollColaRR > 0 && scrollColaRR >= static_cast<int>(colaRR.size())) {
            scrollColaRR = max(0, static_cast<int>(colaRR.size()) - 1);
        }
    }

    if (enCPU != nullptr) {
        enCPU->setTiempoRestante(enCPU->getTiempoRestante() - 1);
        quantumActual++;

        for (auto& b : memoria) {
            if (b.getId() == enCPU->getId()) {
                b.setTiempoRestante(enCPU->getTiempoRestante());
                break;
            }
        }

        if (enCPU->getTiempoRestante() <= 0) {
            liberarMemoria(enCPU->getId());
            delete enCPU;
            enCPU = nullptr;
            quantumActual = 0;
            totalTerminados++;
        } else if (quantumActual >= quantumSistema) {
            colaRR.push_back(*enCPU);
            delete enCPU;
            enCPU = nullptr;
            quantumActual = 0;
        }
    }

    int usada = 0;
    int idx = 0;
    for (const auto& b : memoria) {
        if (idx == 0 || b.getId() != 0) usada += b.getTamanioBloque();
        idx++;
    }
    historialUsoMemoria.push_back((usada * 100.0f) / memoriaTotalKB);
    if (historialUsoMemoria.size() > 24) {
        historialUsoMemoria.erase(historialUsoMemoria.begin());
    }
}

// --- UTILIDADES DE TEXTO Y CAJAS ---
sf::Text crearTexto(const sf::Font& font, const string& str, unsigned size, sf::Color col, float x, float y, bool centrar = false) {
    sf::Text t(font, sf::String::fromUtf8(str.begin(), str.end()), size);
    t.setFillColor(col);
    if (centrar) {
        sf::FloatRect bounds = t.getLocalBounds();
        t.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
    }
    t.setPosition({x, y});
    return t;
}

void dibujarRectangulo(sf::RenderWindow& win, float x, float y, float w, float h, sf::Color relleno, sf::Color borde = COL_BORDE, float grosor = 2.f) {
    sf::RectangleShape r({w, h});
    r.setPosition({x, y});
    r.setFillColor(relleno);
    r.setOutlineThickness(grosor);
    r.setOutlineColor(borde);
    win.draw(r);
}

// --- RENDER DE CADA PANTALLA ---
void renderBienvenida(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoBloques(win);

    win.draw(crearTexto(font, "¡BIENVENIDOS!", 56, sf::Color(215, 165, 95), ANCHO_VENTANA / 2.f, 160.f, true));
    dibujarGatitoBienvenida(win, ANCHO_VENTANA / 2.f, 385.f);
    win.draw(crearTexto(font, "Presiona [ENTER] para continuar", 26, COL_TEXTO, ANCHO_VENTANA / 2.f, 580.f, true));
}

void renderMenu(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoBloques(win);

    win.draw(crearTexto(font, "MENÚ", 44, COL_TEXTO, 640.f, 95.f, true));
    dibujarRectangulo(win, 550.f, 128.f, 180.f, 4.f, COL_TEXTO, COL_TEXTO, 0.f);

    win.draw(crearTexto(font, "Seleccione Algoritmo de Memoria:", 22, COL_TEXTO, 640.f, 175.f, true));
    dibujarRectangulo(win, 370.f, 205.f, 250.f, 46.f, modoMemoria == PRIMER_AJUSTE ? COL_ACTIVO_ROSA : COL_PANEL);
    win.draw(crearTexto(font, "1) Primer Ajuste", 19, COL_TEXTO, 495.f, 228.f, true));

    dibujarRectangulo(win, 660.f, 205.f, 250.f, 46.f, modoMemoria == BUDDY_SYSTEM ? COL_ACTIVO_ROSA : COL_PANEL);
    win.draw(crearTexto(font, "2) Buddy System", 19, COL_TEXTO, 785.f, 228.f, true));

    win.draw(crearTexto(font, "Planificación: Round Robin", 21, sf::Color(70, 130, 165), 640.f, 280.f, true));

    win.draw(crearTexto(font, "Tamaño de Memoria (clic):", 22, COL_TEXTO, 640.f, 325.f, true));
    dibujarRectangulo(win, 355.f, 355.f, 175.f, 46.f, memoriaTotalKB == 1024 ? COL_ACTIVO_AZUL : COL_PANEL);
    win.draw(crearTexto(font, "1MB (1024 KB)", 18, COL_TEXTO, 442.f, 378.f, true));

    dibujarRectangulo(win, 552.f, 355.f, 175.f, 46.f, memoriaTotalKB == 4096 ? COL_ACTIVO_AZUL : COL_PANEL);
    win.draw(crearTexto(font, "4MB (4096 KB)", 18, COL_TEXTO, 640.f, 378.f, true));

    dibujarRectangulo(win, 750.f, 355.f, 175.f, 46.f, memoriaTotalKB == 8192 ? COL_ACTIVO_AZUL : COL_PANEL);
    win.draw(crearTexto(font, "8MB (8192 KB)", 18, COL_TEXTO, 837.f, 378.f, true));

    win.draw(crearTexto(font, "Quantum del Sistema:", 21, COL_TEXTO, 370.f, 442.f));
    dibujarRectangulo(win, 715.f, 435.f, 195.f, 42.f, campoActivo == 1 ? sf::Color(255, 250, 225) : COL_PANEL, campoActivo == 1 ? sf::Color(210, 120, 145) : COL_BORDE, 2.5f);
    win.draw(crearTexto(font, inputQuantum + (campoActivo == 1 ? "|" : ""), 20, COL_TEXTO, 730.f, 443.f));

    win.draw(crearTexto(font, "Tamaño máximo del Proceso (KB):", 21, COL_TEXTO, 370.f, 505.f));
    dibujarRectangulo(win, 715.f, 498.f, 195.f, 42.f, campoActivo == 2 ? sf::Color(255, 250, 225) : COL_PANEL, campoActivo == 2 ? sf::Color(210, 120, 145) : COL_BORDE, 2.5f);
    win.draw(crearTexto(font, inputTamMax + (campoActivo == 2 ? "|" : ""), 20, COL_TEXTO, 730.f, 506.f));

    dibujarRectangulo(win, 430.f, 580.f, 250.f, 50.f, COL_ACTIVO_VERDE);
    win.draw(crearTexto(font, "Iniciar Simulación", 21, COL_TEXTO, 555.f, 605.f, true));
    win.draw(crearTexto(font, "[ENTER] Confirmar", 20, COL_TEXTO, 705.f, 592.f));
}

void renderSimulacion(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);

    // Barra superior con Iniciar, Pausar, Menú y Terminar
    string tituloModo = (modoMemoria == PRIMER_AJUSTE ? "Primer Ajuste" : "Buddy System");
    win.draw(crearTexto(font, "Simulador: " + tituloModo + " | Round Robin (Q=" + to_string(quantumSistema) + ")", 21, COL_TEXTO, 25.f, 16.f));

    dibujarRectangulo(win, 710.f, 12.f, 115.f, 36.f, simulacionCorriendo ? COL_ACTIVO_VERDE : COL_PANEL);
    win.draw(crearTexto(font, "Iniciar", 17, COL_TEXTO, 767.f, 30.f, true));

    dibujarRectangulo(win, 838.f, 12.f, 115.f, 36.f, !simulacionCorriendo ? COL_ACTIVO_ROSA : COL_PANEL);
    win.draw(crearTexto(font, "Pausar", 17, COL_TEXTO, 895.f, 30.f, true));

    dibujarRectangulo(win, 966.f, 12.f, 130.f, 36.f, COL_ACTIVO_AZUL);
    win.draw(crearTexto(font, "Menú [M]", 17, COL_TEXTO, 1031.f, 30.f, true));

    dibujarRectangulo(win, 1109.f, 12.f, 146.f, 36.f, sf::Color(235, 225, 240));
    win.draw(crearTexto(font, "Terminar [ESC]", 16, COL_TEXTO, 1182.f, 30.f, true));

    // Cuadrante 1 (Arriba Izquierda): Proceso en Ejecución
    dibujarRectangulo(win, 25.f, 62.f, 600.f, 290.f, COL_PANEL);
    win.draw(crearTexto(font, "Proceso en Ejecución (CPU)", 21, COL_TEXTO, 45.f, 76.f));

    if (enCPU != nullptr) {
        sf::Color cProc = PALETA_PROCESOS[enCPU->getId() % PALETA_PROCESOS.size()];
        dibujarRectangulo(win, 65.f, 125.f, 520.f, 130.f, cProc);
        win.draw(crearTexto(font, "Proceso P" + to_string(enCPU->getId()), 30, COL_TEXTO, 325.f, 152.f, true));
        win.draw(crearTexto(font, "Tamaño: " + to_string(enCPU->getTamanioProceso()) + " KB  |  Bloque: " + to_string(enCPU->getTamanioBloque()) + " KB", 19, COL_TEXTO, 325.f, 192.f, true));
        win.draw(crearTexto(font, "Tiempo Restante: " + to_string(enCPU->getTiempoRestante()) + "s  |  Quantum: " + to_string(quantumActual) + " / " + to_string(quantumSistema), 19, COL_TEXTO, 325.f, 224.f, true));

        float pctQ = min(1.0f, static_cast<float>(quantumActual) / quantumSistema);
        dibujarRectangulo(win, 65.f, 275.f, 520.f, 24.f, COL_LIBRE);
        dibujarRectangulo(win, 65.f, 275.f, 520.f * pctQ, 24.f, COL_ACTIVO_AZUL, COL_BORDE, 1.f);
    } else {
        dibujarRectangulo(win, 65.f, 125.f, 520.f, 130.f, COL_LIBRE);
        win.draw(crearTexto(font, "CPU en espera...", 24, COL_TEXTO, 325.f, 190.f, true));
    }

    // Cuadrante 2 (Abajo Izquierda): Gráficas y Estadísticas
    dibujarRectangulo(win, 25.f, 370.f, 600.f, 365.f, COL_PANEL);
    win.draw(crearTexto(font, "Estadísticas y Uso de Memoria (%)", 21, COL_TEXTO, 45.f, 384.f));

    int ocupadoKB = 0, bloquesLibres = 0;
    int idx = 0;
    for (const auto& b : memoria) {
        if (idx == 0) ocupadoKB += b.getTamanioBloque();
        else if (b.getId() == 0) bloquesLibres++;
        else ocupadoKB += b.getTamanioBloque();
        idx++;
    }
    int pctMem = (ocupadoKB * 100) / memoriaTotalKB;

    win.draw(crearTexto(font, "Memoria Usada: " + to_string(ocupadoKB) + " / " + to_string(memoriaTotalKB) + " KB (" + to_string(pctMem) + "%)", 17, COL_TEXTO, 45.f, 422.f));
    win.draw(crearTexto(font, "Procesos Creados: " + to_string(totalCreados) + "   |   Terminados: " + to_string(totalTerminados) + "   |   Huecos Libres: " + to_string(bloquesLibres), 17, COL_TEXTO, 45.f, 448.f));

    float gx = 55.f, gy = 485.f, gw = 540.f, gh = 210.f;
    dibujarRectangulo(win, gx, gy, gw, gh, sf::Color(250, 248, 250), COL_BORDE, 1.5f);
    if (!historialUsoMemoria.empty()) {
        float anchoBarra = gw / 24.0f;
        for (size_t i = 0; i < historialUsoMemoria.size(); ++i) {
            float hVal = (historialUsoMemoria[i] / 100.0f) * (gh - 10.f);
            sf::RectangleShape barra({anchoBarra - 4.f, hVal});
            barra.setPosition({gx + i * anchoBarra + 2.f, gy + gh - hVal});
            barra.setFillColor(PALETA_PROCESOS[i % PALETA_PROCESOS.size()]);
            barra.setOutlineThickness(1.f);
            barra.setOutlineColor(COL_BORDE);
            win.draw(barra);
        }
    }

    // Cuadrante 3 (Arriba Derecha): Cola Round Robin
    dibujarRectangulo(win, 645.f, 62.f, 610.f, 290.f, COL_PANEL);
    win.draw(crearTexto(font, "Cola RR (" + to_string(colaRR.size()) + " en cola) - Usa scroll o flechas ↑↓", 19, COL_TEXTO, 665.f, 76.f));

    dibujarRectangulo(win, 1175.f, 72.f, 30.f, 26.f, COL_LIBRE);
    win.draw(crearTexto(font, "▲", 14, COL_TEXTO, 1190.f, 85.f, true));
    dibujarRectangulo(win, 1210.f, 72.f, 30.f, 26.f, COL_LIBRE);
    win.draw(crearTexto(font, "▼", 14, COL_TEXTO, 1225.f, 85.f, true));

    int maxVisibles = 4;
    int maxScroll = max(0, static_cast<int>(colaRR.size()) - maxVisibles);
    if (scrollColaRR > maxScroll) scrollColaRR = maxScroll;
    if (scrollColaRR < 0) scrollColaRR = 0;

    int posLista = 0;
    int dibujados = 0;
    for (const auto& p : colaRR) {
        if (posLista >= scrollColaRR && dibujados < maxVisibles) {
            float by = 114.f + dibujados * 55.f;
            sf::Color c = PALETA_PROCESOS[p.getId() % PALETA_PROCESOS.size()];
            dibujarRectangulo(win, 665.f, by, 570.f, 46.f, c);

            string ordenTxt = (posLista == 0) ? "1° (Sigue) -> " : to_string(posLista + 1) + "° -> ";
            string info = ordenTxt + "Proceso P" + to_string(p.getId()) +
                          "   |   Tamaño: " + to_string(p.getTamanioProceso()) + " KB" +
                          "   |   Restante: " + to_string(p.getTiempoRestante()) + "s";
            win.draw(crearTexto(font, info, 16, COL_TEXTO, 680.f, by + 13.f));
            dibujados++;
        }
        posLista++;
    }

    // Cuadrante 4 (Abajo Derecha): Mapa de Memoria HORIZONTAL (de izquierda a derecha)
    dibujarRectangulo(win, 645.f, 370.f, 610.f, 365.f, COL_PANEL);
    win.draw(crearTexto(font, "Memoria Total: " + to_string(memoriaTotalKB) + " KB (Izquierda → Derecha)", 20, COL_TEXTO, 665.f, 384.f));

    float mx = 665.f, my = 422.f, mw = 570.f, mh = 115.f;
    float xAct = mx;
    int idxBloque = 0;

    // 1. Barra horizontal dividida de izquierda a derecha
    for (const auto& b : memoria) {
        int tam = b.getTamanioBloque();
        float anchoProp = (static_cast<float>(tam) / memoriaTotalKB) * mw;
        if (anchoProp < 14.f) anchoProp = 14.f;
        if (xAct + anchoProp > mx + mw) anchoProp = (mx + mw) - xAct;
        if (anchoProp <= 1.f) break;

        sf::Color cBloque;
        string tituloCorto, tamCorto;

        if (idxBloque == 0) {
            cBloque = COL_SO;
            tituloCorto = "SO";
            tamCorto = to_string(tam) + "K";
        } else if (b.getId() == 0) {
            cBloque = COL_LIBRE;
            tituloCorto = "Libre";
            tamCorto = to_string(tam) + "K";
        } else {
            cBloque = PALETA_PROCESOS[b.getId() % PALETA_PROCESOS.size()];
            tituloCorto = "P" + to_string(b.getId());
            tamCorto = to_string(tam) + "K";
        }

        dibujarRectangulo(win, xAct, my, anchoProp, mh, cBloque, COL_BORDE, 1.5f);

        // Mostrar texto centrado si el bloque tiene suficiente ancho
        if (anchoProp >= 36.f) {
            win.draw(crearTexto(font, tituloCorto, 14, COL_TEXTO, xAct + anchoProp / 2.f, my + mh * 0.36f, true));
            win.draw(crearTexto(font, tamCorto, 12, COL_TEXTO, xAct + anchoProp / 2.f, my + mh * 0.68f, true));
        } else if (anchoProp >= 20.f) {
            win.draw(crearTexto(font, tituloCorto, 11, COL_TEXTO, xAct + anchoProp / 2.f, my + mh * 0.5f, true));
        }

        xAct += anchoProp;
        idxBloque++;
    }

    // 2. Detalle de bloques debajo de la barra (ordenados de izquierda a derecha)
    win.draw(crearTexto(font, "Particiones (de izquierda a derecha):", 15, COL_TEXTO, 665.f, 550.f));

    int colDet = 0, filaDet = 0;
    idxBloque = 0;
    for (const auto& b : memoria) {
        if (filaDet >= 6) break; // Máximo 12 etiquetas visibles en 2 columnas
        float dx = 665.f + colDet * 288.f;
        float dy = 576.f + filaDet * 24.f;

        sf::Color cMini;
        string desc;
        if (idxBloque == 0) {
            cMini = COL_SO;
            desc = "SO: " + to_string(b.getTamanioBloque()) + " KB";
        } else if (b.getId() == 0) {
            cMini = COL_LIBRE;
            desc = "Libre: " + to_string(b.getTamanioBloque()) + " KB";
        } else {
            cMini = PALETA_PROCESOS[b.getId() % PALETA_PROCESOS.size()];
            if (modoMemoria == BUDDY_SYSTEM) {
                desc = "P" + to_string(b.getId()) + " (" + to_string(b.getTamanioProceso()) + "/" + to_string(b.getTamanioBloque()) + " KB) - " + to_string(b.getTiempoRestante()) + "s";
            } else {
                desc = "P" + to_string(b.getId()) + " (" + to_string(b.getTamanioProceso()) + " KB) - " + to_string(b.getTiempoRestante()) + "s";
            }
        }

        dibujarRectangulo(win, dx, dy + 2.f, 14.f, 14.f, cMini, COL_BORDE, 1.f);
        win.draw(crearTexto(font, desc, 13, COL_TEXTO, dx + 20.f, dy));

        colDet++;
        if (colDet >= 2) {
            colDet = 0;
            filaDet++;
        }
        idxBloque++;
    }
}

void renderGracias(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoBloques(win);

    dibujarRectangulo(win, 90.f, 85.f, ANCHO_VENTANA - 180.f, ALTO_VENTANA - 170.f, sf::Color::Transparent, COL_TEXTO, 2.5f);

    win.draw(crearTexto(font, "Gracias", 62, COL_TEXTO, ANCHO_VENTANA / 2.f, 165.f, true));
    dibujarGatitoDurmiendo(win, ANCHO_VENTANA / 2.f, 385.f);
    win.draw(crearTexto(font, "zZZ", 32, sf::Color(130, 115, 140), ANCHO_VENTANA / 2.f + 95.f, 295.f));
    win.draw(crearTexto(font, "[ENTER] para salir", 26, COL_TEXTO, ANCHO_VENTANA / 2.f, 585.f, true));
}

// --- PROGRAMA PRINCIPAL ---
int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    sf::RenderWindow window(sf::VideoMode({ANCHO_VENTANA, ALTO_VENTANA}), "Simulador de Memoria y Planificacion CPU", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);

    sf::View vistaLogica(sf::FloatRect({0.f, 0.f}, {static_cast<float>(ANCHO_VENTANA), static_cast<float>(ALTO_VENTANA)}));
    window.setView(vistaLogica);

    sf::Font font;
    if (!font.openFromFile("/System/Library/Fonts/Supplemental/Arial.ttf")) {
        cerr << "No se pudo cargar la fuente Arial.ttf" << endl;
        return 1;
    }

    sf::Clock relojSimulacion;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                window.setView(vistaLogica);
            }

            // Teclado
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (pantallaActual == PANTALLA_BIENVENIDA && keyPressed->code == sf::Keyboard::Key::Enter) {
                    pantallaActual = PANTALLA_MENU;
                } else if (pantallaActual == PANTALLA_MENU) {
                    if (keyPressed->code == sf::Keyboard::Key::Enter) {
                        quantumSistema = max(1, inputQuantum.empty() ? 3 : stoi(inputQuantum));
                        tamMaxProceso  = max(16, inputTamMax.empty() ? 256 : stoi(inputTamMax));
                        inicializarSimulacion();
                        simulacionCorriendo = true;
                        pantallaActual = PANTALLA_SIMULACION;
                    } else if (keyPressed->code == sf::Keyboard::Key::Backspace) {
                        if (campoActivo == 1 && !inputQuantum.empty()) inputQuantum.pop_back();
                        if (campoActivo == 2 && !inputTamMax.empty())  inputTamMax.pop_back();
                    }
                } else if (pantallaActual == PANTALLA_SIMULACION) {
                    if (keyPressed->code == sf::Keyboard::Key::Escape) {
                        simulacionCorriendo = false;
                        pantallaActual = PANTALLA_GRACIAS;
                    } else if (keyPressed->code == sf::Keyboard::Key::M) {
                        limpiarSimulacion();
                        pantallaActual = PANTALLA_MENU;
                    } else if (keyPressed->code == sf::Keyboard::Key::Down) {
                        scrollColaRR++;
                    } else if (keyPressed->code == sf::Keyboard::Key::Up) {
                        scrollColaRR = max(0, scrollColaRR - 1);
                    }
                } else if (pantallaActual == PANTALLA_GRACIAS && keyPressed->code == sf::Keyboard::Key::Enter) {
                    window.close();
                }
            }

            // Scroll en Cola RR
            if (pantallaActual == PANTALLA_SIMULACION) {
                if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    if (wheel->delta < 0) scrollColaRR++;
                    else if (wheel->delta > 0) scrollColaRR = max(0, scrollColaRR - 1);
                }
            }

            // Entrada numérica en Menú
            if (pantallaActual == PANTALLA_MENU) {
                if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                    if (textEntered->unicode >= '0' && textEntered->unicode <= '9') {
                        char digito = static_cast<char>(textEntered->unicode);
                        if (campoActivo == 1 && inputQuantum.size() < 2) inputQuantum += digito;
                        if (campoActivo == 2 && inputTamMax.size() < 4)  inputTamMax += digito;
                    }
                }
            }

            // Clics del mouse convertidos a coordenadas lógicas 1280x760
            if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseBtn->button == sf::Mouse::Button::Left) {
                    sf::Vector2f pos = window.mapPixelToCoords(mouseBtn->position, vistaLogica);
                    float mx = pos.x;
                    float my = pos.y;

                    if (pantallaActual == PANTALLA_MENU) {
                        if (mx >= 370 && mx <= 620 && my >= 205 && my <= 251) modoMemoria = PRIMER_AJUSTE;
                        if (mx >= 660 && mx <= 910 && my >= 205 && my <= 251) modoMemoria = BUDDY_SYSTEM;

                        if (mx >= 355 && mx <= 530 && my >= 355 && my <= 401) memoriaTotalKB = 1024;
                        if (mx >= 552 && mx <= 727 && my >= 355 && my <= 401) memoriaTotalKB = 4096;
                        if (mx >= 750 && mx <= 925 && my >= 355 && my <= 401) memoriaTotalKB = 8192;

                        if (mx >= 715 && mx <= 910 && my >= 435 && my <= 477) campoActivo = 1;
                        else if (mx >= 715 && mx <= 910 && my >= 498 && my <= 540) campoActivo = 2;
                        else campoActivo = 0;

                        if (mx >= 430 && mx <= 680 && my >= 580 && my <= 630) {
                            quantumSistema = max(1, inputQuantum.empty() ? 3 : stoi(inputQuantum));
                            tamMaxProceso  = max(16, inputTamMax.empty() ? 256 : stoi(inputTamMax));
                            inicializarSimulacion();
                            simulacionCorriendo = true;
                            pantallaActual = PANTALLA_SIMULACION;
                        }
                    } else if (pantallaActual == PANTALLA_SIMULACION) {
                        // Iniciar
                        if (mx >= 710 && mx <= 825 && my >= 12 && my <= 48) simulacionCorriendo = true;
                        // Pausar
                        if (mx >= 838 && mx <= 953 && my >= 12 && my <= 48) simulacionCorriendo = false;
                        // Regresar al Menú
                        if (mx >= 966 && mx <= 1096 && my >= 12 && my <= 48) {
                            limpiarSimulacion();
                            pantallaActual = PANTALLA_MENU;
                        }
                        // Terminar -> Pantalla Gracias
                        if (mx >= 1109 && mx <= 1255 && my >= 12 && my <= 48) {
                            simulacionCorriendo = false;
                            pantallaActual = PANTALLA_GRACIAS;
                        }
                        // Scroll Cola RR
                        if (mx >= 1175 && mx <= 1205 && my >= 72 && my <= 98) scrollColaRR = max(0, scrollColaRR - 1);
                        if (mx >= 1210 && mx <= 1240 && my >= 72 && my <= 98) scrollColaRR++;
                    }
                }
            }
        }

        if (pantallaActual == PANTALLA_SIMULACION && simulacionCorriendo) {
            if (relojSimulacion.getElapsedTime().asMilliseconds() >= 900) {
                ejecutarTickSimulacion();
                relojSimulacion.restart();
            }
        }

        if (pantallaActual == PANTALLA_BIENVENIDA) renderBienvenida(window, font);
        else if (pantallaActual == PANTALLA_MENU)  renderMenu(window, font);
        else if (pantallaActual == PANTALLA_SIMULACION) renderSimulacion(window, font);
        else if (pantallaActual == PANTALLA_GRACIAS) renderGracias(window, font);

        window.display();
    }

    return 0;
}