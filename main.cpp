#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <list>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include "proceso.hpp"

using namespace std;

// --- CONFIGURACIÓN GENERAL ---
const unsigned int ANCHO_VENTANA = 1280;
const unsigned int ALTO_VENTANA  = 760;
const int TAM_MIN_SPLIT = 32; // Requerimiento: Tamaño mínimo de split 32 KB

// --- PALETA DE COLORES PASTEL ARMÓNICA ---
const sf::Color COL_FONDO        (253, 248, 250);
const sf::Color COL_PANEL        (255, 253, 254);
const sf::Color COL_BORDE        (135, 112, 128);
const sf::Color COL_TEXTO        (72, 58, 70);
const sf::Color COL_TEXTO_SUAVE  (130, 112, 126);
const sf::Color COL_LIBRE        (242, 247, 244);
const sf::Color COL_ACTIVO_ROSA  (248, 198, 212);
const sf::Color COL_ACTIVO_AZUL  (198, 228, 248);
const sf::Color COL_ACTIVO_VERDE (198, 238, 215);
const sf::Color COL_ACTIVO_LILA  (222, 206, 245);

const vector<sf::Color> BLOQUES_MARCO = {
    sf::Color(246, 196, 210), // Rosa sakura
    sf::Color(194, 232, 214), // Menta suave
    sf::Color(196, 224, 246), // Azul cielo
    sf::Color(224, 206, 244), // Lavanda
    sf::Color(250, 232, 192), // Crema vainilla
    sf::Color(246, 210, 192)  // Durazno
};

const vector<sf::Color> PALETA_PROCESOS = {
    sf::Color(255, 204, 216),
    sf::Color(202, 230, 255),
    sf::Color(204, 242, 220),
    sf::Color(255, 236, 194),
    sf::Color(228, 208, 255),
    sf::Color(255, 218, 198),
    sf::Color(198, 242, 242)
};

// --- ESTADOS Y ALGORITMOS (SIN VALORES PREDETERMINADOS) ---
enum Pantalla { PANTALLA_BIENVENIDA, PANTALLA_MENU, PANTALLA_SIMULACION, PANTALLA_GRACIAS };
enum ModoMemoria { NINGUN_MODO = 0, PRIMER_AJUSTE = 1, BUDDY_SYSTEM = 2 };

Pantalla pantallaActual = PANTALLA_BIENVENIDA;
ModoMemoria modoMemoria = NINGUN_MODO;
int memoriaTotalKB  = 0; // 0 = sin seleccionar (1024, 4096, 8192)
int quantumSistema  = 0;
int tamMaxProceso   = 0;
int maxCuantoProc   = 0;

// Inputs de texto del menú (inician vacíos)
string inputQuantum   = "";
string inputTamMax    = "";
string inputMaxCuanto = "";
int campoActivo = 0; // 1 = quantum, 2 = tamMax, 3 = maxCuanto
string mensajeErrorMenu = "";

// Aviso visual cuando se fusionan bloques libres en memoria
string mensajeFusion = "";
int ticksMensajeFusion = 0;

// Estructuras de simulación
list<Proceso> memoria;
list<Proceso> colaRR;
Proceso* enCPU = nullptr;

int quantumActual = 0;
int totalCreados = 0;
int totalTerminados = 0;
int sumaTiempoAtencion = 0;
bool simulacionCorriendo = false;
int scrollColaRR = 0;
int intervaloTickMs = 800;
vector<float> historialUsoMemoria;

// --- FORMATEO OBLIGATORIO DEL PDF: [Id, tamaño, cuanto] ---
string formatoProceso(int id, int tam, int cuanto) {
    return "[" + to_string(id) + ", " + to_string(tam) + ", " + to_string(cuanto) + "]";
}

string formatoNodoMemoria(const Proceso& b) {
    if (b.getId() == 0) {
        return "[0, " + to_string(b.getTamanioBloque()) + ", 0]";
    }
    return "[" + to_string(b.getId()) + ", " + to_string(b.getTamanioProceso()) + ", " + to_string(b.getTiempoRestante()) + "]";
}

// --- DIBUJO DE MARCOS DE CUADRITOS, GATITOS Y CENICIENTA ---
void dibujarMarcoExterior(sf::RenderWindow& win) {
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
                bloque.setOutlineColor(sf::Color(115, 98, 110));
                win.draw(bloque);
            }
        }
    }
}

void dibujarMarcoCuadrantes(sf::RenderWindow& win) {
    const float tam = 20.f;
    const int cols = 64;
    const int filas = 38;

    for (int c = 0; c < cols; ++c) {
        for (int f = 3; f < filas; ++f) {
            bool bordeExt = (f == 3 || f == filas - 1 || c == 0 || c == cols - 1);
            bool cruzVert = (c == 31 || c == 32);
            bool cruzHorz = (f == 19 || f == 20);

            if (bordeExt || cruzVert || cruzHorz) {
                sf::RectangleShape bloque({tam, tam});
                bloque.setPosition({c * tam, f * tam});
                bloque.setFillColor(BLOQUES_MARCO[(c * 2 + f * 3) % BLOQUES_MARCO.size()]);
                bloque.setOutlineThickness(1.f);
                bloque.setOutlineColor(sf::Color(135, 115, 128));
                win.draw(bloque);
            }
        }
    }
}

void dibujarGatito(sf::RenderWindow& win, float cx, float cy, float escala = 1.f, bool durmiendo = false) {
    sf::CircleShape cuerpo(42.f * escala);
    cuerpo.setScale({1.2f, 0.85f});
    cuerpo.setOrigin({42.f * escala, 42.f * escala});
    cuerpo.setPosition({cx, cy + 36.f * escala});
    cuerpo.setFillColor(sf::Color(246, 236, 232));
    cuerpo.setOutlineThickness(2.f);
    cuerpo.setOutlineColor(COL_TEXTO);
    win.draw(cuerpo);

    sf::CircleShape cabeza(52.f * escala);
    cabeza.setOrigin({52.f * escala, 52.f * escala});
    cabeza.setPosition({cx, cy});
    cabeza.setFillColor(sf::Color(252, 247, 245));
    cabeza.setOutlineThickness(2.f);
    cabeza.setOutlineColor(COL_TEXTO);
    win.draw(cabeza);

    sf::ConvexShape o1, o2;
    o1.setPointCount(3);
    o1.setPoint(0, {cx - 46.f * escala, cy - 22.f * escala});
    o1.setPoint(1, {cx - 36.f * escala, cy - 68.f * escala});
    o1.setPoint(2, {cx - 10.f * escala, cy - 44.f * escala});
    o1.setFillColor(sf::Color(240, 218, 215));
    o1.setOutlineThickness(2.f); o1.setOutlineColor(COL_TEXTO);

    o2.setPointCount(3);
    o2.setPoint(0, {cx + 46.f * escala, cy - 22.f * escala});
    o2.setPoint(1, {cx + 36.f * escala, cy - 68.f * escala});
    o2.setPoint(2, {cx + 10.f * escala, cy - 44.f * escala});
    o2.setFillColor(sf::Color(252, 247, 245));
    o2.setOutlineThickness(2.f); o2.setOutlineColor(COL_TEXTO);
    win.draw(o1); win.draw(o2);

    sf::CircleShape m1(11.f * escala), m2(11.f * escala), mc(5.f * escala);
    m1.setPosition({cx + 16.f * escala, cy - 62.f * escala});
    m2.setPosition({cx + 33.f * escala, cy - 54.f * escala});
    mc.setPosition({cx + 29.f * escala, cy - 54.f * escala});
    m1.setFillColor(COL_ACTIVO_ROSA);
    m2.setFillColor(COL_ACTIVO_ROSA);
    mc.setFillColor(sf::Color(232, 145, 170));
    m1.setOutlineThickness(1.5f); m1.setOutlineColor(COL_TEXTO);
    m2.setOutlineThickness(1.5f); m2.setOutlineColor(COL_TEXTO);
    win.draw(m1); win.draw(m2); win.draw(mc);

    if (!durmiendo) {
        sf::CircleShape ojo1(7.f * escala), ojo2(7.f * escala), b1(2.5f * escala), b2(2.5f * escala);
        ojo1.setPosition({cx - 26.f * escala, cy - 8.f * escala});
        ojo2.setPosition({cx + 12.f * escala, cy - 8.f * escala});
        ojo1.setFillColor(COL_TEXTO);
        ojo2.setFillColor(COL_TEXTO);
        b1.setPosition({cx - 24.f * escala, cy - 6.f * escala});
        b2.setPosition({cx + 14.f * escala, cy - 6.f * escala});
        b1.setFillColor(sf::Color::White);
        b2.setFillColor(sf::Color::White);
        win.draw(ojo1); win.draw(ojo2); win.draw(b1); win.draw(b2);
    } else {
        sf::RectangleShape ojo1({14.f * escala, 2.5f * escala}), ojo2({14.f * escala, 2.5f * escala});
        ojo1.setPosition({cx - 27.f * escala, cy - 2.f * escala});
        ojo2.setPosition({cx + 12.f * escala, cy - 2.f * escala});
        ojo1.setFillColor(COL_TEXTO);
        ojo2.setFillColor(COL_TEXTO);
        win.draw(ojo1); win.draw(ojo2);
    }

    sf::CircleShape c1(8.f * escala), c2(8.f * escala);
    c1.setPosition({cx - 38.f * escala, cy + 8.f * escala});
    c2.setPosition({cx + 22.f * escala, cy + 8.f * escala});
    c1.setFillColor(sf::Color(255, 182, 198, 190));
    c2.setFillColor(sf::Color(255, 182, 198, 190));
    win.draw(c1); win.draw(c2);
}

// Dibuja a Cenicienta en estilo pastel con su vestido azul y zapatilla de cristal
void dibujarCenicienta(sf::RenderWindow& win, float cx, float cy, float escala = 1.f) {
    sf::Color colRubio   (252, 224, 132);
    sf::Color colPiel    (255, 228, 212);
    sf::Color colVestido (175, 218, 248);
    sf::Color colVestido2(212, 238, 255);
    sf::Color colGuante  (252, 252, 255);
    sf::Color colCristal (195, 242, 255);

    // Chongo rubio arriba
    sf::CircleShape chongo(14.f * escala);
    chongo.setOrigin({14.f * escala, 14.f * escala});
    chongo.setPosition({cx, cy - 64.f * escala});
    chongo.setFillColor(colRubio);
    chongo.setOutlineThickness(1.8f);
    chongo.setOutlineColor(COL_TEXTO);
    win.draw(chongo);

    // Diadema azul pastel
    sf::RectangleShape diadema({26.f * escala, 5.f * escala});
    diadema.setOrigin({13.f * escala, 2.5f * escala});
    diadema.setPosition({cx, cy - 51.f * escala});
    diadema.setFillColor(colVestido);
    diadema.setOutlineThickness(1.5f);
    diadema.setOutlineColor(COL_TEXTO);
    win.draw(diadema);

    // Cabello base
    sf::CircleShape pelo(24.f * escala);
    pelo.setOrigin({24.f * escala, 24.f * escala});
    pelo.setPosition({cx, cy - 32.f * escala});
    pelo.setFillColor(colRubio);
    pelo.setOutlineThickness(1.8f);
    pelo.setOutlineColor(COL_TEXTO);
    win.draw(pelo);

    // Falda amplia del vestido azul
    sf::ConvexShape falda;
    falda.setPointCount(5);
    falda.setPoint(0, {cx - 14.f * escala, cy + 12.f * escala});
    falda.setPoint(1, {cx + 14.f * escala, cy + 12.f * escala});
    falda.setPoint(2, {cx + 46.f * escala, cy + 76.f * escala});
    falda.setPoint(3, {cx,                 cy + 82.f * escala});
    falda.setPoint(4, {cx - 46.f * escala, cy + 76.f * escala});
    falda.setFillColor(colVestido);
    falda.setOutlineThickness(2.f);
    falda.setOutlineColor(COL_TEXTO);
    win.draw(falda);

    // Olán / drapeado claro en la cadera
    sf::CircleShape olanIzq(15.f * escala), olanDer(15.f * escala);
    olanIzq.setOrigin({15.f * escala, 15.f * escala});
    olanDer.setOrigin({15.f * escala, 15.f * escala});
    olanIzq.setPosition({cx - 15.f * escala, cy + 24.f * escala});
    olanDer.setPosition({cx + 15.f * escala, cy + 24.f * escala});
    olanIzq.setFillColor(colVestido2);
    olanDer.setFillColor(colVestido2);
    olanIzq.setOutlineThickness(1.5f); olanIzq.setOutlineColor(COL_TEXTO);
    olanDer.setOutlineThickness(1.5f); olanDer.setOutlineColor(COL_TEXTO);
    win.draw(olanIzq);
    win.draw(olanDer);

    // Corsé
    sf::ConvexShape corse;
    corse.setPointCount(4);
    corse.setPoint(0, {cx - 13.f * escala, cy - 8.f * escala});
    corse.setPoint(1, {cx + 13.f * escala, cy - 8.f * escala});
    corse.setPoint(2, {cx + 10.f * escala, cy + 15.f * escala});
    corse.setPoint(3, {cx - 10.f * escala, cy + 15.f * escala});
    corse.setFillColor(sf::Color(145, 198, 240));
    corse.setOutlineThickness(1.8f);
    corse.setOutlineColor(COL_TEXTO);
    win.draw(corse);

    // Mangas bombachas
    sf::CircleShape mangaIzq(7.f * escala), mangaDer(7.f * escala);
    mangaIzq.setPosition({cx - 23.f * escala, cy - 10.f * escala});
    mangaDer.setPosition({cx + 9.f * escala,  cy - 10.f * escala});
    mangaIzq.setFillColor(colVestido2);
    mangaDer.setFillColor(colVestido2);
    mangaIzq.setOutlineThickness(1.5f); mangaIzq.setOutlineColor(COL_TEXTO);
    mangaDer.setOutlineThickness(1.5f); mangaDer.setOutlineColor(COL_TEXTO);
    win.draw(mangaIzq);
    win.draw(mangaDer);

    // Brazos con guantes largos blancos
    sf::RectangleShape brazoIzq({5.f * escala, 22.f * escala});
    brazoIzq.setPosition({cx - 18.f * escala, cy + 2.f * escala});
    brazoIzq.setRotation(sf::degrees(18.f));
    brazoIzq.setFillColor(colGuante);
    brazoIzq.setOutlineThickness(1.3f); brazoIzq.setOutlineColor(COL_TEXTO);

    sf::RectangleShape brazoDer({5.f * escala, 22.f * escala});
    brazoDer.setPosition({cx + 13.f * escala, cy + 3.f * escala});
    brazoDer.setRotation(sf::degrees(-18.f));
    brazoDer.setFillColor(colGuante);
    brazoDer.setOutlineThickness(1.3f); brazoDer.setOutlineColor(COL_TEXTO);
    win.draw(brazoIzq);
    win.draw(brazoDer);

    // Cara
    sf::CircleShape cara(21.f * escala);
    cara.setOrigin({21.f * escala, 21.f * escala});
    cara.setPosition({cx, cy - 30.f * escala});
    cara.setFillColor(colPiel);
    cara.setOutlineThickness(1.8f);
    cara.setOutlineColor(COL_TEXTO);
    win.draw(cara);

    // Fleco rubio
    sf::ConvexShape fleco;
    fleco.setPointCount(4);
    fleco.setPoint(0, {cx - 20.f * escala, cy - 34.f * escala});
    fleco.setPoint(1, {cx - 6.f * escala,  cy - 51.f * escala});
    fleco.setPoint(2, {cx + 20.f * escala, cy - 36.f * escala});
    fleco.setPoint(3, {cx,                 cy - 41.f * escala});
    fleco.setFillColor(colRubio);
    fleco.setOutlineThickness(1.5f);
    fleco.setOutlineColor(COL_TEXTO);
    win.draw(fleco);

    // Gargantilla negra clásica de Cenicienta
    sf::RectangleShape choker({14.f * escala, 3.f * escala});
    choker.setOrigin({7.f * escala, 1.5f * escala});
    choker.setPosition({cx, cy - 9.f * escala});
    choker.setFillColor(COL_TEXTO);
    win.draw(choker);

    // Ojos azules y brillos
    sf::CircleShape ojo1(3.2f * escala), ojo2(3.2f * escala), b1(1.2f * escala), b2(1.2f * escala);
    ojo1.setPosition({cx - 10.f * escala, cy - 33.f * escala});
    ojo2.setPosition({cx + 4.f * escala,  cy - 33.f * escala});
    ojo1.setFillColor(sf::Color(65, 125, 185));
    ojo2.setFillColor(sf::Color(65, 125, 185));
    b1.setPosition({cx - 9.f * escala, cy - 32.f * escala});
    b2.setPosition({cx + 5.f * escala, cy - 32.f * escala});
    b1.setFillColor(sf::Color::White);
    b2.setFillColor(sf::Color::White);
    win.draw(ojo1); win.draw(ojo2); win.draw(b1); win.draw(b2);

    // Chapitas y sonrisita
    sf::CircleShape ch1(3.5f * escala), ch2(3.5f * escala);
    ch1.setPosition({cx - 15.f * escala, cy - 26.f * escala});
    ch2.setPosition({cx + 8.f * escala,  cy - 26.f * escala});
    ch1.setFillColor(sf::Color(255, 175, 192, 180));
    ch2.setFillColor(sf::Color(255, 175, 192, 180));
    win.draw(ch1); win.draw(ch2);

    sf::CircleShape boca(3.f * escala);
    boca.setPosition({cx - 3.f * escala, cy - 23.f * escala});
    boca.setFillColor(sf::Color(232, 125, 145));
    win.draw(boca);

    // Zapatilla de cristal asomando abajo
    sf::ConvexShape zapatilla;
    zapatilla.setPointCount(4);
    zapatilla.setPoint(0, {cx + 12.f * escala, cy + 79.f * escala});
    zapatilla.setPoint(1, {cx + 26.f * escala, cy + 83.f * escala});
    zapatilla.setPoint(2, {cx + 23.f * escala, cy + 88.f * escala});
    zapatilla.setPoint(3, {cx + 10.f * escala, cy + 87.f * escala});
    zapatilla.setFillColor(colCristal);
    zapatilla.setOutlineThickness(1.5f);
    zapatilla.setOutlineColor(sf::Color(90, 155, 205));
    win.draw(zapatilla);

    // Destellitos mágicos alrededor
    sf::CircleShape estrella1(2.5f * escala), estrella2(2.f * escala);
    estrella1.setPosition({cx - 46.f * escala, cy + 20.f * escala});
    estrella2.setPosition({cx + 42.f * escala, cy + 32.f * escala});
    estrella1.setFillColor(sf::Color(255, 215, 115));
    estrella2.setFillColor(sf::Color(165, 225, 255));
    win.draw(estrella1);
    win.draw(estrella2);
}

// --- LÓGICA DE MEMORIA (PRIMER AJUSTE Y BUDDY SYSTEM) ---
int siguientePotenciaDe2(int n) {
    int p = TAM_MIN_SPLIT; // Mínimo 32 KB según requerimiento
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

void limpiarMenu() {
    modoMemoria = NINGUN_MODO;
    memoriaTotalKB = 0;
    inputQuantum = "";
    inputTamMax = "";
    inputMaxCuanto = "";
    campoActivo = 0;
    mensajeErrorMenu = "";
}

void limpiarSimulacion() {
    memoria.clear();
    colaRR.clear();
    if (enCPU) { delete enCPU; enCPU = nullptr; }
    quantumActual = 0;
    totalCreados = 0;
    totalTerminados = 0;
    sumaTiempoAtencion = 0;
    idUltimoProceso = 0;
    scrollColaRR = 0;
    simulacionCorriendo = false;
    historialUsoMemoria.clear();
    mensajeFusion = "";
    ticksMensajeFusion = 0;
}

bool menuEstaCompleto() {
    if (modoMemoria == NINGUN_MODO || memoriaTotalKB == 0) return false;
    if (inputQuantum.empty() || inputTamMax.empty() || inputMaxCuanto.empty()) return false;
    if (stoi(inputQuantum) <= 0 || stoi(inputTamMax) <= 0 || stoi(inputMaxCuanto) <= 0) return false;
    return true;
}

bool intentarIniciarDesdeMenu() {
    if (!menuEstaCompleto()) {
        mensajeErrorMenu = "Selecciona algoritmo, memoria y llena los 3 campos (> 0)";
        return false;
    }
    mensajeErrorMenu = "";
    quantumSistema = stoi(inputQuantum);
    tamMaxProceso  = max(TAM_MIN_SPLIT, stoi(inputTamMax));
    maxCuantoProc  = stoi(inputMaxCuanto);

    limpiarSimulacion();
    memoria.push_back(crearBloqueLibre(memoriaTotalKB));
    simulacionCorriendo = true;
    pantallaActual = PANTALLA_SIMULACION;
    return true;
}

void condensarHuecosPrimerAjuste() {
    auto it = memoria.begin();
    while (it != memoria.end()) {
        auto sig = next(it);
        if (sig != memoria.end() && it->getId() == 0 && sig->getId() == 0) {
            int tam1 = it->getTamanioBloque();
            int tam2 = sig->getTamanioBloque();
            int nuevoTam = tam1 + tam2;
            *it = crearBloqueLibre(nuevoTam);
            memoria.erase(sig);

            mensajeFusion = "Fusionados: " + to_string(tam1) + "K + " + to_string(tam2) + "K -> " + to_string(nuevoTam) + "K";
            ticksMensajeFusion = 4;
        } else {
            ++it;
        }
    }
}

void fusionarBuddies() {
    bool cambio = true;
    while (cambio) {
        cambio = false;
        int offset = 0;
        auto it = memoria.begin();

        while (it != memoria.end()) {
            auto sig = next(it);
            int tam = it->getTamanioBloque();

            if (sig != memoria.end() &&
                it->getId() == 0 && sig->getId() == 0 &&
                tam == sig->getTamanioBloque() &&
                (offset % (tam * 2) == 0)) {

                *it = crearBloqueLibre(tam * 2);
                memoria.erase(sig);

                mensajeFusion = "Buddy fusion: " + to_string(tam) + "K + " + to_string(tam) + "K -> " + to_string(tam * 2) + "K";
                ticksMensajeFusion = 4;

                cambio = true;
                break;
            }
            offset += tam;
            ++it;
        }
    }
}

bool asignarMemoria(Proceso& p) {
    if (modoMemoria == PRIMER_AJUSTE) {
        for (auto it = memoria.begin(); it != memoria.end(); ++it) {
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
    } else if (modoMemoria == BUDDY_SYSTEM) {
        int tamReq = siguientePotenciaDe2(p.getTamanioProceso());
        p.setTamanioBloque(tamReq);

        auto mejor = memoria.end();
        for (auto it = memoria.begin(); it != memoria.end(); ++it) {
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
    if (modoMemoria == BUDDY_SYSTEM) fusionarBuddies();
    else condensarHuecosPrimerAjuste();
}

void generarProcesoAutomatico() {
    int maxPermitido = max(TAM_MIN_SPLIT, min(tamMaxProceso, memoriaTotalKB));
    int tam = (rand() % (maxPermitido - 16 + 1)) + 16;
    int cuantoProc = (rand() % max(1, maxCuantoProc)) + 1;

    Proceso nuevo;
    nuevo.setTamanioProceso(tam);
    nuevo.setTiempoEjecucion(cuantoProc);

    if (asignarMemoria(nuevo)) {
        colaRR.push_back(nuevo);
        totalCreados++;
    } else {
        idUltimoProceso--;
    }
}

void ejecutarTickSimulacion() {
    if (ticksMensajeFusion > 0) {
        ticksMensajeFusion--;
        if (ticksMensajeFusion == 0) mensajeFusion = "";
    }

    if (colaRR.empty() || rand() % 100 < 55) {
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
        sumaTiempoAtencion++;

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
    for (const auto& b : memoria) {
        if (b.getId() != 0) usada += b.getTamanioBloque();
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

string nombreAlgoritmo() {
    return (modoMemoria == PRIMER_AJUSTE) ? "Primer Ajuste" : "Buddy System";
}

// Dibuja un anillo que representa la ocupacion de memoria.
void dibujarAnilloMemoria(
    sf::RenderWindow& win,
    float cx,
    float cy,
    float radio,
    float grosor,
    float porcentaje
) {
    porcentaje = std::clamp(porcentaje, 0.f, 100.f);

    const int segmentos = 120;
    const float PI = 3.14159265f;

    float radioInterno = radio - grosor;

    sf::Color colorOcupado(222, 206, 245);
    sf::Color colorLibre(224, 244, 232);

    sf::VertexArray vertices(sf::PrimitiveType::Triangles);

    auto agregarVertice = [&](float x, float y, sf::Color color) {
        sf::Vertex vertice;
        vertice.position = sf::Vector2f(x, y);
        vertice.color = color;
        vertices.append(vertice);
    };

    for (int i = 0; i < segmentos; i++) {

        float angulo1 = (-90.f + i * 360.f / segmentos) * PI / 180.f;
        float angulo2 = (-90.f + (i + 1) * 360.f / segmentos) * PI / 180.f;

        float x1 = cx + cos(angulo1) * radio;
        float y1 = cy + sin(angulo1) * radio;

        float x2 = cx + cos(angulo2) * radio;
        float y2 = cy + sin(angulo2) * radio;

        float x3 = cx + cos(angulo1) * radioInterno;
        float y3 = cy + sin(angulo1) * radioInterno;

        float x4 = cx + cos(angulo2) * radioInterno;
        float y4 = cy + sin(angulo2) * radioInterno;

        float avance = (i * 100.f) / segmentos;

        sf::Color color = avance < porcentaje
            ? colorOcupado
            : colorLibre;

        agregarVertice(x1, y1, color);
        agregarVertice(x2, y2, color);
        agregarVertice(x3, y3, color);

        agregarVertice(x3, y3, color);
        agregarVertice(x2, y2, color);
        agregarVertice(x4, y4, color);
    }

    win.draw(vertices);
}

sf::Color colorPorTamano(int tam) {
    switch (tam) {
        case 32:   return sf::Color(222, 206, 245);
        case 64:   return sf::Color(248, 198, 212);
        case 128:  return sf::Color(198, 238, 215);
        case 256:  return sf::Color(198, 228, 248);
        case 512:  return sf::Color(250, 232, 192);
        case 1024: return sf::Color(246, 210, 192);
        default:   return sf::Color(225, 225, 235);
    }
}

sf::Color aclararColor(sf::Color color) {
    const float intensidad = 0.12f;

    return sf::Color(
        static_cast<uint8_t>(255 - (255 - color.r) * intensidad),
        static_cast<uint8_t>(255 - (255 - color.g) * intensidad),
        static_cast<uint8_t>(255 - (255 - color.b) * intensidad)
    );
}

void dibujarAchurado(
    sf::RenderWindow& win,
    float x, float y,
    float ancho, float alto,
    sf::Color color
) {
    if (ancho <= 0 || alto <= 0) return;

    const float separacion = 10.f;

    sf::VertexArray lineas(sf::PrimitiveType::Lines);

    for (float inicio = -alto; inicio < ancho;
         inicio += separacion) {

        float x1 = max(0.f, inicio);
        float x2 = min(ancho, inicio + alto);

        if (x2 <= x1) continue;

        float y1 = alto - (x1 - inicio);
        float y2 = alto - (x2 - inicio);

        sf::Vertex vertice1;
        vertice1.position = sf::Vector2f(x + x1, y + y1);
        vertice1.color = color;

        sf::Vertex vertice2;
        vertice2.position = sf::Vector2f(x + x2, y + y2);
        vertice2.color = color;

        lineas.append(vertice1);
        lineas.append(vertice2);
    }

    win.draw(lineas);
}

void dibujarInfoBloque(
    sf::RenderWindow& win,
    const sf::Font& font,
    const Proceso& proceso,
    float x, float y,
    float ancho, float alto
) {
    string texto;
    unsigned tamFuente = 12;

    if (ancho < 35.f) {
        return;
    }

    if (ancho < 85.f) {
        if (proceso.getId() == 0) {
            texto = "Libre";
        } else {
            texto = "P" + to_string(proceso.getId());
        }

        tamFuente = 11;
    } else {
        texto = formatoNodoMemoria(proceso);
        tamFuente = (ancho >= 140.f) ? 14 : 11;
    }

    sf::Text etiqueta = crearTexto(
        font,
        texto,
        tamFuente,
        COL_TEXTO,
        0.f,
        0.f,
        false
    );

    sf::FloatRect bounds = etiqueta.getLocalBounds();

    etiqueta.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
    });

    if (bounds.size.x > ancho - 6.f) {
        texto = proceso.getId() == 0
            ? "Libre"
            : "P" + to_string(proceso.getId());

        etiqueta = crearTexto(
            font, texto, 10,
            COL_TEXTO, 0.f, 0.f, false
        );

        bounds = etiqueta.getLocalBounds();

        etiqueta.setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });

        if (bounds.size.x > ancho - 6.f) {
            return;
        }
    }

    etiqueta.setPosition({
        x + ancho / 2.f,
        y + alto / 2.f
    });

    win.draw(etiqueta);
}

void dibujarBloqueMemoria(
    sf::RenderWindow& win,
    const sf::Font& font,
    const Proceso& proceso,
    float x, float y,
    float ancho, float alto,
    bool achurado
) {
    int tam = proceso.getTamanioBloque();

    sf::Color colorOriginal = colorPorTamano(tam);

    sf::Color fondo = achurado
        ? aclararColor(colorOriginal)
        : colorOriginal;

    sf::Vector2i mousePixel = sf::Mouse::getPosition(win);
    sf::Vector2f mouse = win.mapPixelToCoords(mousePixel);

    bool seleccionado =
        mouse.x >= x &&
        mouse.x <= x + ancho &&
        mouse.y >= y &&
        mouse.y <= y + alto;

    sf::Color colorBorde = seleccionado
        ? sf::Color(105, 65, 125)
        : COL_BORDE;

    float grosor = seleccionado ? 3.f : 1.f;

    dibujarRectangulo(
        win,
        x, y,
        ancho, alto,
        fondo,
        colorBorde,
        grosor
    );

    if (achurado) {
        dibujarAchurado(
            win,
            x, y,
            ancho, alto,
            colorOriginal
        );
    }

    dibujarInfoBloque(
        win,
        font,
        proceso,
        x, y,
        ancho, alto
    );
}

void dibujarTooltipMemoria(
    sf::RenderWindow& win,
    const sf::Font& font
) {
    sf::Vector2i mousePixel = sf::Mouse::getPosition(win);
    sf::Vector2f mouse = win.mapPixelToCoords(mousePixel);

    const float mx = 680.f;
    const float my = 510.f;
    const float mw = 560.f;
    const float mh = 115.f;

    if (mouse.x < mx || mouse.x >= mx + mw ||
        mouse.y < my || mouse.y >= my + mh) {
        return;
    }

    float posicionKB =
        ((mouse.x - mx) / mw) * memoriaTotalKB;

    int offsetKB = 0;

    for (const auto& bloque : memoria) {

        int tam = bloque.getTamanioBloque();

        if (tam <= 0) continue;

        int inicio = offsetKB;
        int fin = offsetKB + tam;

        if (posicionKB >= inicio && posicionKB < fin) {

            float anchoTooltip = 270.f;
            float altoTooltip = 145.f;

            float tx = mouse.x + 15.f;
            float ty = mouse.y - 155.f;

            if (tx + anchoTooltip > ANCHO_VENTANA - 15.f) {
                tx = mouse.x - anchoTooltip - 15.f;
            }

            if (ty < 65.f) {
                ty = mouse.y + 20.f;
            }

            dibujarRectangulo(
                win,
                tx, ty,
                anchoTooltip,
                altoTooltip,
                sf::Color(255, 253, 254),
                sf::Color(105, 65, 125),
                2.f
            );

            win.draw(crearTexto(
                font,
                "INFORMACION DEL BLOQUE",
                15,
                COL_TEXTO,
                tx + 12.f,
                ty + 10.f
            ));

            if (bloque.getId() == 0) {

                win.draw(crearTexto(
                    font,
                    "Estado: Libre",
                    15,
                    COL_TEXTO,
                    tx + 12.f,
                    ty + 45.f
                ));

                win.draw(crearTexto(
                    font,
                    formatoNodoMemoria(bloque),
                    17,
                    COL_TEXTO,
                    tx + 12.f,
                    ty + 75.f
                ));

            } else {

                win.draw(crearTexto(
                    font,
                    "ID: " + to_string(bloque.getId()),
                    15,
                    COL_TEXTO,
                    tx + 12.f,
                    ty + 38.f
                ));

                win.draw(crearTexto(
                    font,
                    "Tamaño original: " +
                    to_string(bloque.getTamanioProceso()) + " KB",
                    15,
                    COL_TEXTO,
                    tx + 12.f,
                    ty + 61.f
                ));

                win.draw(crearTexto(
                    font,
                    "Bloque asignado: " +
                    to_string(bloque.getTamanioBloque()) + " KB",
                    15,
                    COL_TEXTO,
                    tx + 12.f,
                    ty + 84.f
                ));

                win.draw(crearTexto(
                    font,
                    "Quantum restante: " +
                    to_string(bloque.getTiempoRestante()),
                    15,
                    COL_TEXTO,
                    tx + 12.f,
                    ty + 107.f
                ));
            }

            return;
        }

        offsetKB += tam;
    }
}

// --- RENDER DE CADA PANTALLA ---
void renderBienvenida(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoExterior(win);

    dibujarRectangulo(win, 290.f, 110.f, 700.f, 540.f, COL_PANEL, COL_BORDE, 2.5f);
    win.draw(crearTexto(font, "¡BIENVENIDOS!", 52, sf::Color(215, 145, 165), 640.f, 175.f, true));
    win.draw(crearTexto(font, "Simulador de Memoria y Planificación Round Robin", 20, COL_TEXTO_SUAVE, 640.f, 225.f, true));

    dibujarGatito(win, 640.f, 365.f, 1.25f, false);

    dibujarRectangulo(win, 430.f, 520.f, 420.f, 52.f, COL_ACTIVO_ROSA, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Presiona [ENTER] para continuar", 22, COL_TEXTO, 640.f, 546.f, true));
}

void renderMenu(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoExterior(win);

    dibujarRectangulo(win, 230.f, 65.f, 820.f, 630.f, COL_PANEL, COL_BORDE, 2.5f);

    win.draw(crearTexto(font, "CONFIGURACIÓN DEL SIMULADOR", 34, COL_TEXTO, 640.f, 108.f, true));
    dibujarRectangulo(win, 420.f, 134.f, 440.f, 3.f, COL_ACTIVO_ROSA, COL_ACTIVO_ROSA, 0.f);

    win.draw(crearTexto(font, "Algoritmo de Colocación de Memoria:", 20, COL_TEXTO, 640.f, 168.f, true));

    dibujarRectangulo(win, 360.f, 195.f, 250.f, 44.f, modoMemoria == PRIMER_AJUSTE ? COL_ACTIVO_ROSA : COL_LIBRE);
    win.draw(crearTexto(font, "1) Primer Ajuste", 19, COL_TEXTO, 485.f, 217.f, true));

    dibujarRectangulo(win, 670.f, 195.f, 250.f, 44.f, modoMemoria == BUDDY_SYSTEM ? COL_ACTIVO_ROSA : COL_LIBRE);
    win.draw(crearTexto(font, "2) Buddy System", 19, COL_TEXTO, 795.f, 217.f, true));

    win.draw(crearTexto(font, "Planificación: Round Robin   |   Split mínimo: 32 KB", 18, sf::Color(85, 135, 170), 640.f, 265.f, true));

    win.draw(crearTexto(font, "Tamaño Fijo de Memoria:", 20, COL_TEXTO, 640.f, 305.f, true));

    dibujarRectangulo(win, 315.f, 332.f, 195.f, 42.f, memoriaTotalKB == 1024 ? COL_ACTIVO_AZUL : COL_LIBRE);
    win.draw(crearTexto(font, "1 MB (1024 KB)", 17, COL_TEXTO, 412.f, 353.f, true));

    dibujarRectangulo(win, 542.f, 332.f, 195.f, 42.f, memoriaTotalKB == 4096 ? COL_ACTIVO_AZUL : COL_LIBRE);
    win.draw(crearTexto(font, "4 MB (4096 KB)", 17, COL_TEXTO, 640.f, 353.f, true));

    dibujarRectangulo(win, 770.f, 332.f, 195.f, 42.f, memoriaTotalKB == 8192 ? COL_ACTIVO_AZUL : COL_LIBRE);
    win.draw(crearTexto(font, "8 MB (8192 KB)", 17, COL_TEXTO, 867.f, 353.f, true));

    win.draw(crearTexto(font, "Cuanto (Quantum) del Sistema:", 19, COL_TEXTO, 315.f, 408.f));
    dibujarRectangulo(win, 765.f, 401.f, 200.f, 38.f, campoActivo == 1 ? sf::Color(255, 250, 225) : COL_LIBRE, campoActivo == 1 ? sf::Color(210, 115, 145) : COL_BORDE, 2.f);
    win.draw(crearTexto(font, inputQuantum + (campoActivo == 1 ? "|" : ""), 19, COL_TEXTO, 780.f, 408.f));

    win.draw(crearTexto(font, "Tamaño máximo de memoria de proceso (KB):", 19, COL_TEXTO, 315.f, 461.f));
    dibujarRectangulo(win, 765.f, 454.f, 200.f, 38.f, campoActivo == 2 ? sf::Color(255, 250, 225) : COL_LIBRE, campoActivo == 2 ? sf::Color(210, 115, 145) : COL_BORDE, 2.f);
    win.draw(crearTexto(font, inputTamMax + (campoActivo == 2 ? "|" : ""), 19, COL_TEXTO, 780.f, 461.f));

    win.draw(crearTexto(font, "Tamaño máximo del cuanto por proceso:", 19, COL_TEXTO, 315.f, 514.f));
    dibujarRectangulo(win, 765.f, 507.f, 200.f, 38.f, campoActivo == 3 ? sf::Color(255, 250, 225) : COL_LIBRE, campoActivo == 3 ? sf::Color(210, 115, 145) : COL_BORDE, 2.f);
    win.draw(crearTexto(font, inputMaxCuanto + (campoActivo == 3 ? "|" : ""), 19, COL_TEXTO, 780.f, 514.f));

    // Cenicienta decorativa en el lado izquierdo del menú
    dibujarCenicienta(win, 135.f, 545.f, 1.15f);
    win.draw(crearTexto(font, "Cenicienta", 14, sf::Color(115, 165, 210), 135.f, 658.f, true));

    if (!mensajeErrorMenu.empty()) {
        win.draw(crearTexto(font, mensajeErrorMenu, 15, sf::Color(195, 65, 85), 640.f, 562.f, true));
    }

    bool listo = menuEstaCompleto();
    sf::Color colBoton = listo ? COL_ACTIVO_VERDE : sf::Color(235, 230, 234);
    sf::Color colTextoBoton = listo ? COL_TEXTO : COL_TEXTO_SUAVE;
    dibujarRectangulo(win, 455.f, 585.f, 370.f, 52.f, colBoton, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Iniciar Simulación [ENTER]", 21, colTextoBoton, 640.f, 611.f, true));
}

void renderSimulacion(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);

    // Barra superior de controles (y = 0..60)
    dibujarRectangulo(win, 0.f, 0.f, ANCHO_VENTANA, 60.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, nombreAlgoritmo() + " | RR (Q=" + to_string(quantumSistema) + ")", 20, COL_TEXTO, 20.f, 17.f));

    // Control de velocidad (- Vel +)
    float velFactor = 800.f / intervaloTickMs;
    stringstream ssVel;
    ssVel << fixed << setprecision(1) << velFactor << "x";

    dibujarRectangulo(win, 445.f, 12.f, 36.f, 36.f, COL_LIBRE);
    win.draw(crearTexto(font, "-", 22, COL_TEXTO, 463.f, 30.f, true));

    dibujarRectangulo(win, 486.f, 12.f, 110.f, 36.f, COL_ACTIVO_LILA);
    win.draw(crearTexto(font, "Vel: " + ssVel.str(), 15, COL_TEXTO, 541.f, 30.f, true));

    dibujarRectangulo(win, 601.f, 12.f, 36.f, 36.f, COL_LIBRE);
    win.draw(crearTexto(font, "+", 20, COL_TEXTO, 619.f, 30.f, true));

    // Botones Iniciar, Pausar, Menú y Terminar
    dibujarRectangulo(win, 710.f, 12.f, 115.f, 36.f, simulacionCorriendo ? COL_ACTIVO_VERDE : COL_PANEL);
    win.draw(crearTexto(font, "Iniciar", 17, COL_TEXTO, 767.f, 30.f, true));

    dibujarRectangulo(win, 838.f, 12.f, 115.f, 36.f, !simulacionCorriendo ? COL_ACTIVO_ROSA : COL_PANEL);
    win.draw(crearTexto(font, "Pausar", 17, COL_TEXTO, 895.f, 30.f, true));

    dibujarRectangulo(win, 966.f, 12.f, 130.f, 36.f, COL_ACTIVO_AZUL);
    win.draw(crearTexto(font, "Menú [M]", 17, COL_TEXTO, 1031.f, 30.f, true));

    dibujarRectangulo(win, 1109.f, 12.f, 146.f, 36.f, sf::Color(242, 222, 245));
    win.draw(crearTexto(font, "Terminar [ESC]", 16, COL_TEXTO, 1182.f, 30.f, true));

    dibujarMarcoCuadrantes(win);

    // CUADRANTE 1 (Arriba Izquierda): Proceso en Ejecución
    dibujarRectangulo(win, 20.f, 80.f, 600.f, 300.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "Proceso en Ejecución (CPU)", 20, COL_TEXTO, 40.f, 92.f));

    if (enCPU != nullptr) {
        sf::Color cProc = PALETA_PROCESOS[enCPU->getId() % PALETA_PROCESOS.size()];
        dibujarRectangulo(win, 45.f, 135.f, 415.f, 155.f, cProc, COL_BORDE, 2.f);

        string etiquetaCPU = formatoProceso(enCPU->getId(), enCPU->getTamanioProceso(), enCPU->getTiempoRestante());
        win.draw(crearTexto(font, etiquetaCPU, 34, COL_TEXTO, 252.f, 178.f, true));
        win.draw(crearTexto(font, "[Id, tamaño, cuanto restante]", 15, COL_TEXTO_SUAVE, 252.f, 215.f, true));
        win.draw(crearTexto(font, "Quantum en uso: " + to_string(quantumActual) + " / " + to_string(quantumSistema) +
                            "  |  Bloque asignado: " + to_string(enCPU->getTamanioBloque()) + " KB", 15, COL_TEXTO, 252.f, 248.f, true));

        dibujarGatito(win, 535.f, 195.f, 0.72f, false);

        float pctQ = min(1.0f, static_cast<float>(quantumActual) / quantumSistema);
        dibujarRectangulo(win, 45.f, 312.f, 550.f, 26.f, COL_LIBRE, COL_BORDE, 1.5f);
        dibujarRectangulo(win, 45.f, 312.f, 550.f * pctQ, 26.f, COL_ACTIVO_AZUL, COL_BORDE, 1.f);
    } else {
        dibujarRectangulo(win, 45.f, 135.f, 415.f, 155.f, COL_LIBRE, COL_BORDE, 1.5f);
        win.draw(crearTexto(font, "CPU en espera...", 24, COL_TEXTO_SUAVE, 252.f, 212.f, true));
        dibujarGatito(win, 535.f, 195.f, 0.72f, true);
    }

    // CUADRANTE 2 (Abajo Izquierda): Estadísticas y Gráfica de Anillo
    dibujarRectangulo(
        win,
        20.f, 420.f,
        600.f, 320.f,
        COL_PANEL,
        COL_BORDE,
        1.5f
    );

    win.draw(crearTexto(
        font,
        "Indicadores de Ejecución",
        20,
        COL_TEXTO,
        40.f,
        432.f
    ));

    int ocupadoKB = 0;
    int huecosLibres = 0;

    for (const auto& bloque : memoria) {
        if (bloque.getId() == 0) {
            huecosLibres++;
        } else {
            ocupadoKB += bloque.getTamanioBloque();
        }
    }

    int libreKB = memoriaTotalKB - ocupadoKB;

    float porcentaje =
        memoriaTotalKB > 0
            ? (static_cast<float>(ocupadoKB) / memoriaTotalKB) * 100.f
            : 0.f;

    stringstream ssPorcentaje;
    ssPorcentaje << fixed << setprecision(1) << porcentaje;

    win.draw(crearTexto(
        font,
        "Atendidos: " + to_string(totalTerminados) +
        "   |   En cola: " + to_string(colaRR.size()) +
        "   |   Huecos: " + to_string(huecosLibres),
        16,
        COL_TEXTO,
        40.f,
        468.f
    ));

    win.draw(crearTexto(
        font,
        "Uso actual de memoria",
        17,
        COL_TEXTO_SUAVE,
        320.f,
        505.f,
        true
    ));

    dibujarAnilloMemoria(
        win,
        320.f, 625.f,
        78.f,
        25.f,
        porcentaje
    );

    win.draw(crearTexto(
        font,
        ssPorcentaje.str() + "%",
        29,
        COL_TEXTO,
        320.f,
        616.f,
        true
    ));

    win.draw(crearTexto(
        font,
        "Ocupada",
        14,
        COL_TEXTO_SUAVE,
        320.f,
        650.f,
        true
    ));

    win.draw(crearTexto(
        font,
        to_string(ocupadoKB) + " KB",
        21,
        COL_TEXTO,
        120.f,
        585.f,
        true
    ));

    win.draw(crearTexto(
        font,
        "Ocupados",
        15,
        COL_TEXTO_SUAVE,
        120.f,
        615.f,
        true
    ));

    dibujarRectangulo(
        win,
        109.f, 650.f,
        22.f, 22.f,
        sf::Color(222, 206, 245),
        COL_BORDE,
        1.f
    );

    win.draw(crearTexto(
        font,
        to_string(libreKB) + " KB",
        21,
        COL_TEXTO,
        520.f,
        585.f,
        true
    ));

    win.draw(crearTexto(
        font,
        "Libres",
        15,
        COL_TEXTO_SUAVE,
        520.f,
        615.f,
        true
    ));

    dibujarRectangulo(
        win,
        509.f, 650.f,
        22.f, 22.f,
        sf::Color(224, 244, 232),
        COL_BORDE,
        1.f
    );

    win.draw(crearTexto(
        font,
        "Capacidad total: " + to_string(memoriaTotalKB) + " KB",
        15,
        COL_TEXTO_SUAVE,
        320.f,
        716.f,
        true
    ));

    // CUADRANTE 3 (Arriba Derecha): Cola RR [Id, tamaño, cuanto]
    dibujarRectangulo(win, 660.f, 80.f, 600.f, 300.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "Cola RR (" + to_string(colaRR.size()) + " en espera)  [Id, tamaño, cuanto]", 18, COL_TEXTO, 680.f, 92.f));

    dibujarRectangulo(win, 1175.f, 88.f, 30.f, 26.f, COL_LIBRE);
    win.draw(crearTexto(font, "▲", 14, COL_TEXTO, 1190.f, 101.f, true));
    dibujarRectangulo(win, 1210.f, 88.f, 30.f, 26.f, COL_LIBRE);
    win.draw(crearTexto(font, "▼", 14, COL_TEXTO, 1225.f, 101.f, true));

    int maxVisibles = 4;
    int maxScroll = max(0, static_cast<int>(colaRR.size()) - maxVisibles);
    if (scrollColaRR > maxScroll) scrollColaRR = maxScroll;
    if (scrollColaRR < 0) scrollColaRR = 0;

    int posLista = 0;
    int dibujados = 0;
    for (const auto& p : colaRR) {
        if (posLista >= scrollColaRR && dibujados < maxVisibles) {
            float by = 130.f + dibujados * 58.f;
            sf::Color c = PALETA_PROCESOS[p.getId() % PALETA_PROCESOS.size()];
            dibujarRectangulo(win, 680.f, by, 560.f, 48.f, c, COL_BORDE, 1.5f);

            string ordenTxt = (posLista == 0) ? "1° (Sigue)  " : to_string(posLista + 1) + "°  ";
            string info = ordenTxt + formatoProceso(p.getId(), p.getTamanioProceso(), p.getTiempoRestante());
            win.draw(crearTexto(font, info, 19, COL_TEXTO, 700.f, by + 12.f));
            dibujados++;
        }
        posLista++;
    }

    // CUADRANTE 4 (Abajo Derecha): Mapa de Memoria [Id, tamaño, cuanto]
    if (modoMemoria == PRIMER_AJUSTE) {

        dibujarRectangulo(
            win,
            660.f, 420.f,
            600.f, 320.f,
            COL_PANEL,
            COL_BORDE,
            1.5f
        );

        win.draw(crearTexto(
            font,
            "Mapa de Memoria: " + to_string(memoriaTotalKB) + " KB",
            18,
            COL_TEXTO,
            680.f,
            432.f
        ));

        if (!mensajeFusion.empty()) {
            dibujarRectangulo(win, 920.f, 427.f, 320.f, 28.f, sf::Color(255, 244, 198), sf::Color(195, 145, 55), 1.8f);
            win.draw(crearTexto(font, mensajeFusion, 14, sf::Color(120, 82, 20), 1080.f, 441.f, true));
        }

        float mx = 680.f;
        float my = 468.f;
        float mw = 560.f;
        float mh = 95.f;

        float xAct = mx;

        for (const auto& bloque : memoria) {

            int tam = bloque.getTamanioBloque();

            float anchoProp =
                (static_cast<float>(tam) / memoriaTotalKB) * mw;

            if (anchoProp <= 0.f) {
                continue;
            }

            sf::Color colorBloque;

            if (bloque.getId() == 0) {
                colorBloque = COL_LIBRE;
            } else {
                colorBloque = PALETA_PROCESOS[
                    bloque.getId() % PALETA_PROCESOS.size()
                ];
            }

            dibujarRectangulo(
                win,
                xAct,
                my,
                anchoProp,
                mh,
                colorBloque,
                COL_BORDE,
                1.5f
            );

            string etiqueta = formatoNodoMemoria(bloque);

            if (anchoProp >= 85.f) {

                win.draw(crearTexto(
                    font,
                    etiqueta,
                    13,
                    COL_TEXTO,
                    xAct + anchoProp / 2.f,
                    my + mh / 2.f,
                    true
                ));

            } else if (anchoProp >= 36.f) {

                string corto;

                if (bloque.getId() == 0) {
                    corto = "Libre";
                } else {
                    corto = "P" + to_string(bloque.getId());
                }

                win.draw(crearTexto(
                    font,
                    corto,
                    11,
                    COL_TEXTO,
                    xAct + anchoProp / 2.f,
                    my + mh / 2.f,
                    true
                ));
            }

            xAct += anchoProp;
        }

        win.draw(crearTexto(
            font,
            "Información del bloque seleccionado:",
            17,
            COL_TEXTO,
            680.f,
            580.f
        ));

        dibujarRectangulo(
            win,
            680.f, 615.f,
            560.f, 95.f,
            COL_LIBRE,
            COL_BORDE,
            1.5f
        );

        sf::Vector2i mousePixelPA = sf::Mouse::getPosition(win);
        sf::Vector2f mousePA = win.mapPixelToCoords(mousePixelPA);

        const float barraX = 680.f;
        const float barraY = 468.f;
        const float barraAncho = 560.f;
        const float barraAlto = 95.f;

        bool mouseSobreMemoria =
            mousePA.x >= barraX &&
            mousePA.x < barraX + barraAncho &&
            mousePA.y >= barraY &&
            mousePA.y < barraY + barraAlto;

        bool bloqueEncontrado = false;

        if (mouseSobreMemoria) {

            float posicionKB =
                ((mousePA.x - barraX) / barraAncho) * memoriaTotalKB;

            int offsetKB = 0;

            for (const auto& bloque : memoria) {

                int tam = bloque.getTamanioBloque();

                if (tam <= 0) continue;

                int inicio = offsetKB;
                int fin = offsetKB + tam;

                if (posicionKB >= inicio && posicionKB < fin) {

                    bloqueEncontrado = true;

                    sf::Color colorSeleccionado;

                    if (bloque.getId() == 0) {
                        colorSeleccionado = COL_LIBRE;
                    } else {
                        colorSeleccionado = PALETA_PROCESOS[
                            bloque.getId() % PALETA_PROCESOS.size()
                        ];
                    }

                    dibujarRectangulo(
                        win,
                        705.f, 640.f,
                        45.f, 45.f,
                        colorSeleccionado,
                        COL_BORDE,
                        2.f
                    );

                    string informacion;

                    if (bloque.getId() == 0) {
                        informacion =
                            "Libre " + formatoNodoMemoria(bloque);
                    } else {
                        informacion = formatoNodoMemoria(bloque);
                    }

                    win.draw(crearTexto(
                        font,
                        informacion,
                        24,
                        COL_TEXTO,
                        775.f,
                        632.f
                    ));

                    win.draw(crearTexto(
                        font,
                        "[ID, tamaño, quantum restante]",
                        15,
                        COL_TEXTO_SUAVE,
                        775.f,
                        670.f
                    ));

                    break;
                }

                offsetKB += tam;
            }
        }

        if (!bloqueEncontrado) {

            win.draw(crearTexto(
                font,
                "Pasa el cursor sobre un bloque de memoria",
                18,
                COL_TEXTO_SUAVE,
                960.f,
                650.f,
                true
            ));
        }

    } else if (modoMemoria == BUDDY_SYSTEM) {

        dibujarRectangulo(
            win,
            660.f, 420.f,
            600.f, 320.f,
            COL_PANEL,
            COL_BORDE,
            1.5f
        );

        win.draw(crearTexto(
            font,
            "Mapa de Memoria: " + to_string(memoriaTotalKB) + " KB",
            19,
            COL_TEXTO,
            680.f,
            432.f
        ));

        if (!mensajeFusion.empty()) {
            dibujarRectangulo(win, 920.f, 427.f, 320.f, 28.f, sf::Color(255, 244, 198), sf::Color(195, 145, 55), 1.8f);
            win.draw(crearTexto(font, mensajeFusion, 14, sf::Color(120, 82, 20), 1080.f, 441.f, true));
        }

        const float mx = 680.f;
        const float my = 510.f;
        const float mw = 560.f;
        const float mh = 115.f;

        const float mitadVisual = mw / 2.f;
        const int mitadKB = memoriaTotalKB / 2;

        win.draw(crearTexto(
            font,
            "Mitad izquierda",
            15,
            COL_TEXTO,
            mx + mitadVisual / 2.f,
            477.f,
            true
        ));

        win.draw(crearTexto(
            font,
            "Mitad derecha (achurada)",
            15,
            COL_TEXTO,
            mx + mitadVisual + mitadVisual / 2.f,
            477.f,
            true
        ));

        int offsetKB = 0;

        for (const auto& bloque : memoria) {

            int tam = bloque.getTamanioBloque();

            if (tam <= 0) continue;

            float x = mx +
                (static_cast<float>(offsetKB) / memoriaTotalKB) * mw;

            int inicio = offsetKB;
            int fin = offsetKB + tam;

            if (inicio < mitadKB) {

                int finIzquierdo = min(fin, mitadKB);

                float anchoIzquierdo =
                    (static_cast<float>(finIzquierdo - inicio)
                    / memoriaTotalKB) * mw;

                dibujarBloqueMemoria(
                    win,
                    font,
                    bloque,
                    x,
                    my,
                    anchoIzquierdo,
                    mh,
                    false
                );
            }

            if (fin > mitadKB) {

                int inicioDerecho = max(inicio, mitadKB);

                float xDerecho = mx +
                    (static_cast<float>(inicioDerecho)
                    / memoriaTotalKB) * mw;

                float anchoDerecho =
                    (static_cast<float>(fin - inicioDerecho)
                    / memoriaTotalKB) * mw;

                dibujarBloqueMemoria(
                    win,
                    font,
                    bloque,
                    xDerecho,
                    my,
                    anchoDerecho,
                    mh,
                    true
                );
            }

            offsetKB += tam;
        }

        sf::RectangleShape divisionCentral({2.f, mh + 12.f});

        divisionCentral.setPosition({
            mx + mitadVisual - 1.f,
            my - 6.f
        });

        divisionCentral.setFillColor(
            sf::Color(135, 112, 128)
        );

        win.draw(divisionCentral);

        win.draw(crearTexto(
            font,
            to_string(mitadKB) + " KB",
            13,
            COL_TEXTO_SUAVE,
            mx + mitadVisual,
            my + mh + 14.f,
            true
        ));

        win.draw(crearTexto(
            font,
            "Colores según tamaño del bloque:",
            15,
            COL_TEXTO,
            680.f,
            668.f
        ));

        const int tamanos[] = {
            32, 64, 128, 256, 512, 1024
        };

        for (int i = 0; i < 6; i++) {

            float lx = 685.f + i * 91.f;
            float ly = 700.f;

            dibujarRectangulo(
                win,
                lx,
                ly,
                17.f,
                17.f,
                colorPorTamano(tamanos[i]),
                COL_BORDE,
                1.f
            );

            win.draw(crearTexto(
                font,
                to_string(tamanos[i]) + "K",
                12,
                COL_TEXTO,
                lx + 21.f,
                ly
            ));
        }

        dibujarTooltipMemoria(win, font);
    }
}

void renderGracias(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoExterior(win);

    dibujarRectangulo(win, 220.f, 80.f, 840.f, 600.f, COL_PANEL, COL_BORDE, 2.5f);

    win.draw(crearTexto(font, "¡Gracias por usar el simulador!", 40, sf::Color(215, 145, 165), 640.f, 135.f, true));

    dibujarRectangulo(win, 275.f, 185.f, 730.f, 195.f, COL_LIBRE, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "RESUMEN ESTADÍSTICO DE LA EJECUCIÓN", 20, COL_TEXTO, 640.f, 212.f, true));

    float promOcupacion = 0.f;
    for (float v : historialUsoMemoria) promOcupacion += v;
    if (!historialUsoMemoria.empty()) promOcupacion /= historialUsoMemoria.size();

    stringstream ssOcup;
    ssOcup << fixed << setprecision(1) << promOcupacion << "%";

    win.draw(crearTexto(font, "• Algoritmo utilizado: " + nombreAlgoritmo() + " + Round Robin", 18, COL_TEXTO, 310.f, 248.f));
    win.draw(crearTexto(font, "• Total de procesos atendidos (terminados): " + to_string(totalTerminados) + " de " + to_string(totalCreados) + " creados", 18, COL_TEXTO, 310.f, 280.f));
    win.draw(crearTexto(font, "• Porcentaje promedio de ocupación de memoria: " + ssOcup.str(), 18, COL_TEXTO, 310.f, 312.f));

    dibujarGatito(win, 640.f, 465.f, 0.95f, true);
    win.draw(crearTexto(font, "zZZ", 26, COL_TEXTO_SUAVE, 710.f, 415.f));

    // Dos botones en la pantalla final: Volver al Menú [M] y Salir [ENTER]
    dibujarRectangulo(win, 315.f, 595.f, 290.f, 48.f, COL_ACTIVO_AZUL, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Volver al Menú [M]", 20, COL_TEXTO, 460.f, 619.f, true));

    dibujarRectangulo(win, 675.f, 595.f, 290.f, 48.f, COL_ACTIVO_ROSA, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Salir [ENTER]", 20, COL_TEXTO, 820.f, 619.f, true));
}

// --- PROGRAMA PRINCIPAL ---
int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    sf::RenderWindow window(sf::VideoMode({ANCHO_VENTANA, ALTO_VENTANA}), "Simulador de Memoria y Planificacion CPU - Proyecto S.O.", sf::Style::Titlebar | sf::Style::Close);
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
                    limpiarMenu();
                    pantallaActual = PANTALLA_MENU;
                } else if (pantallaActual == PANTALLA_MENU) {
                    if (keyPressed->code == sf::Keyboard::Key::Enter) {
                        intentarIniciarDesdeMenu();
                    } else if (keyPressed->code == sf::Keyboard::Key::Backspace) {
                        if (campoActivo == 1 && !inputQuantum.empty())   inputQuantum.pop_back();
                        if (campoActivo == 2 && !inputTamMax.empty())    inputTamMax.pop_back();
                        if (campoActivo == 3 && !inputMaxCuanto.empty()) inputMaxCuanto.pop_back();
                        mensajeErrorMenu = "";
                    }
                } else if (pantallaActual == PANTALLA_SIMULACION) {
                    if (keyPressed->code == sf::Keyboard::Key::Escape) {
                        simulacionCorriendo = false;
                        pantallaActual = PANTALLA_GRACIAS;
                    } else if (keyPressed->code == sf::Keyboard::Key::M) {
                        limpiarSimulacion();
                        limpiarMenu();
                        pantallaActual = PANTALLA_MENU;
                    } else if (keyPressed->code == sf::Keyboard::Key::Down) {
                        scrollColaRR++;
                    } else if (keyPressed->code == sf::Keyboard::Key::Up) {
                        scrollColaRR = max(0, scrollColaRR - 1);
                    }
                } else if (pantallaActual == PANTALLA_GRACIAS) {
                    if (keyPressed->code == sf::Keyboard::Key::Enter) {
                        window.close();
                    } else if (keyPressed->code == sf::Keyboard::Key::M) {
                        limpiarSimulacion();
                        limpiarMenu();
                        pantallaActual = PANTALLA_MENU;
                    }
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
                        if (campoActivo == 1 && inputQuantum.size() < 2)   inputQuantum += digito;
                        if (campoActivo == 2 && inputTamMax.size() < 4)    inputTamMax += digito;
                        if (campoActivo == 3 && inputMaxCuanto.size() < 3) inputMaxCuanto += digito;
                        mensajeErrorMenu = "";
                    }
                }
            }

            // Clics del mouse
            if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseBtn->button == sf::Mouse::Button::Left) {
                    sf::Vector2f pos = window.mapPixelToCoords(mouseBtn->position, vistaLogica);
                    float mx = pos.x;
                    float my = pos.y;

                    if (pantallaActual == PANTALLA_MENU) {
                        // Algoritmos (Primer Ajuste y Buddy System)
                        if (mx >= 360 && mx <= 610 && my >= 195 && my <= 239) { modoMemoria = PRIMER_AJUSTE; mensajeErrorMenu = ""; }
                        if (mx >= 670 && mx <= 920 && my >= 195 && my <= 239) { modoMemoria = BUDDY_SYSTEM;  mensajeErrorMenu = ""; }

                        // Tamaños de memoria
                        if (mx >= 315 && mx <= 510 && my >= 332 && my <= 374) { memoriaTotalKB = 1024; mensajeErrorMenu = ""; }
                        if (mx >= 542 && mx <= 737 && my >= 332 && my <= 374) { memoriaTotalKB = 4096; mensajeErrorMenu = ""; }
                        if (mx >= 770 && mx <= 965 && my >= 332 && my <= 374) { memoriaTotalKB = 8192; mensajeErrorMenu = ""; }

                        // Cajas de texto
                        if (mx >= 765 && mx <= 965 && my >= 401 && my <= 439) campoActivo = 1;
                        else if (mx >= 765 && mx <= 965 && my >= 454 && my <= 492) campoActivo = 2;
                        else if (mx >= 765 && mx <= 965 && my >= 507 && my <= 545) campoActivo = 3;
                        else campoActivo = 0;

                        // Iniciar Simulación
                        if (mx >= 455 && mx <= 825 && my >= 585 && my <= 637) {
                            intentarIniciarDesdeMenu();
                        }
                    } else if (pantallaActual == PANTALLA_SIMULACION) {
                        // Velocidad (- / +)
                        if (mx >= 445 && mx <= 481 && my >= 12 && my <= 48) {
                            intervaloTickMs = min(2000, intervaloTickMs + 200);
                        }
                        if (mx >= 601 && mx <= 637 && my >= 12 && my <= 48) {
                            intervaloTickMs = max(200, intervaloTickMs - 200);
                        }
                        // Iniciar
                        if (mx >= 710 && mx <= 825 && my >= 12 && my <= 48) simulacionCorriendo = true;
                        // Pausar
                        if (mx >= 838 && mx <= 953 && my >= 12 && my <= 48) simulacionCorriendo = false;
                        // Regresar al Menú
                        if (mx >= 966 && mx <= 1096 && my >= 12 && my <= 48) {
                            limpiarSimulacion();
                            limpiarMenu();
                            pantallaActual = PANTALLA_MENU;
                        }
                        // Terminar -> Pantalla Estadísticas y Gracias
                        if (mx >= 1109 && mx <= 1255 && my >= 12 && my <= 48) {
                            simulacionCorriendo = false;
                            pantallaActual = PANTALLA_GRACIAS;
                        }
                        // Scroll Cola RR
                        if (mx >= 1175 && mx <= 1205 && my >= 88 && my <= 114) scrollColaRR = max(0, scrollColaRR - 1);
                        if (mx >= 1210 && mx <= 1240 && my >= 88 && my <= 114) scrollColaRR++;
                    } else if (pantallaActual == PANTALLA_GRACIAS) {
                        // Volver al Menú
                        if (mx >= 315 && mx <= 605 && my >= 595 && my <= 643) {
                            limpiarSimulacion();
                            limpiarMenu();
                            pantallaActual = PANTALLA_MENU;
                        }
                        // Salir
                        if (mx >= 675 && mx <= 965 && my >= 595 && my <= 643) {
                            window.close();
                        }
                    }
                }
            }
        }

        if (pantallaActual == PANTALLA_SIMULACION && simulacionCorriendo) {
            if (relojSimulacion.getElapsedTime().asMilliseconds() >= intervaloTickMs) {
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