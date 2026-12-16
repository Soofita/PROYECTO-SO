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
#include <cctype>
#include "proceso.hpp"

using namespace std;

// --- CONFIGURACION GENERAL ---
const unsigned int ANCHO_VENTANA = 1280;
const unsigned int ALTO_VENTANA = 760;
const int TAM_MIN_SPLIT = 32; // Requerimiento: Tamano minimo de split 32 KB

// --- PALETA DE COLORES PASTEL ARMONICA ---
const sf::Color COL_FONDO(253, 248, 250);
const sf::Color COL_PANEL(255, 253, 254);
const sf::Color COL_BORDE(135, 112, 128);
const sf::Color COL_TEXTO(72, 58, 70);
const sf::Color COL_TEXTO_SUAVE(130, 112, 126);
const sf::Color COL_LIBRE(242, 247, 244);
const sf::Color COL_ACTIVO_ROSA(248, 198, 212);
const sf::Color COL_ACTIVO_AZUL(198, 228, 248);
const sf::Color COL_ACTIVO_VERDE(198, 238, 215);
const sf::Color COL_ACTIVO_LILA(222, 206, 245);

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

// --- ESTADOS Y ALGORITMOS (SOLO PRIMER AJUSTE Y BUDDY SYSTEM) ---
enum Pantalla { PANTALLA_BIENVENIDA, PANTALLA_MENU, PANTALLA_SIMULACION, PANTALLA_GRACIAS };
enum ModoMemoria { PRIMER_AJUSTE = 1, BUDDY_SYSTEM = 2 };

Pantalla pantallaActual = PANTALLA_BIENVENIDA;
ModoMemoria modoMemoria = BUDDY_SYSTEM;
int memoriaTotalKB = 1024; // 1MB = 1024, 4MB = 4096, 8MB = 8192
int quantumSistema = 3;
int tamMaxProceso = 256;
int maxCuantoProc = 10;

// Inputs de texto del menu (inician vacios para escribir facil)
string inputQuantum = "";
string inputTamMax = "";
string inputMaxCuanto = "";
int campoActivo = 0; // 1 = quantum, 2 = tamMax, 3 = maxCuanto

// Estructuras de simulacion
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

// --- FORMATEO OBLIGATORIO DEL PDF: [Id, tamano, cuanto] ---
string formatoProceso(int id, int tam, int cuanto) {
    return "[" + to_string(id) + ", " + to_string(tam) + ", " + to_string(cuanto) + "]";
}

string formatoNodoMemoria(const Proceso& b) {
    if (b.getId() == 0) {
        return "[0, " + to_string(b.getTamanioBloque()) + ", 0]";
    }
    return "[" + to_string(b.getId()) + ", " + to_string(b.getTamanioProceso()) + ", " + to_string(b.getTiempoRestante()) + "]";
}

bool dentroRect(float px, float py, float x, float y, float w, float h) {
    return (px >= x && px <= x + w && py >= y && py <= y + h);
}

// --- DIBUJO DE MARCOS DE CUADRITOS Y GATITOS ---
void dibujarMarcoExterior(sf::RenderWindow& win) {
    const float tam = 40.f;
    const int cols = 32;
    const int filas = 19;

    for (int c = 0; c < cols; ++c) {
        for (int f = 0; f < filas; ++f) {
            if (f == 0 || f == filas - 1 || c == 0 || c == cols - 1) {
                sf::RectangleShape bloque({ tam, tam });
                bloque.setPosition({ c * tam, f * tam });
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
                sf::RectangleShape bloque({ tam, tam });
                bloque.setPosition({ c * tam, f * tam });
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
    cuerpo.setScale({ 1.2f, 0.85f });
    cuerpo.setOrigin({ 42.f * escala, 42.f * escala });
    cuerpo.setPosition({ cx, cy + 36.f * escala });
    cuerpo.setFillColor(sf::Color(246, 236, 232));
    cuerpo.setOutlineThickness(2.f);
    cuerpo.setOutlineColor(COL_TEXTO);
    win.draw(cuerpo);

    sf::CircleShape cabeza(52.f * escala);
    cabeza.setOrigin({ 52.f * escala, 52.f * escala });
    cabeza.setPosition({ cx, cy });
    cabeza.setFillColor(sf::Color(252, 247, 245));
    cabeza.setOutlineThickness(2.f);
    cabeza.setOutlineColor(COL_TEXTO);
    win.draw(cabeza);

    sf::ConvexShape o1, o2;
    o1.setPointCount(3);
    o1.setPoint(0, { cx - 46.f * escala, cy - 22.f * escala });
    o1.setPoint(1, { cx - 36.f * escala, cy - 68.f * escala });
    o1.setPoint(2, { cx - 10.f * escala, cy - 44.f * escala });
    o1.setFillColor(sf::Color(240, 218, 215));
    o1.setOutlineThickness(2.f); o1.setOutlineColor(COL_TEXTO);

    o2.setPointCount(3);
    o2.setPoint(0, { cx + 46.f * escala, cy - 22.f * escala });
    o2.setPoint(1, { cx + 36.f * escala, cy - 68.f * escala });
    o2.setPoint(2, { cx + 10.f * escala, cy - 44.f * escala });
    o2.setFillColor(sf::Color(252, 247, 245));
    o2.setOutlineThickness(2.f); o2.setOutlineColor(COL_TEXTO);
    win.draw(o1); win.draw(o2);

    sf::CircleShape m1(11.f * escala), m2(11.f * escala), mc(5.f * escala);
    m1.setPosition({ cx + 16.f * escala, cy - 62.f * escala });
    m2.setPosition({ cx + 33.f * escala, cy - 54.f * escala });
    mc.setPosition({ cx + 29.f * escala, cy - 54.f * escala });
    m1.setFillColor(COL_ACTIVO_ROSA);
    m2.setFillColor(COL_ACTIVO_ROSA);
    mc.setFillColor(sf::Color(232, 145, 170));
    m1.setOutlineThickness(1.5f); m1.setOutlineColor(COL_TEXTO);
    m2.setOutlineThickness(1.5f); m2.setOutlineColor(COL_TEXTO);
    win.draw(m1); win.draw(m2); win.draw(mc);

    if (!durmiendo) {
        sf::CircleShape ojo1(7.f * escala), ojo2(7.f * escala), b1(2.5f * escala), b2(2.5f * escala);
        ojo1.setPosition({ cx - 26.f * escala, cy - 8.f * escala });
        ojo2.setPosition({ cx + 12.f * escala, cy - 8.f * escala });
        ojo1.setFillColor(COL_TEXTO);
        ojo2.setFillColor(COL_TEXTO);
        b1.setPosition({ cx - 24.f * escala, cy - 6.f * escala });
        b2.setPosition({ cx + 14.f * escala, cy - 6.f * escala });
        b1.setFillColor(sf::Color::White);
        b2.setFillColor(sf::Color::White);
        win.draw(ojo1); win.draw(ojo2); win.draw(b1); win.draw(b2);
    }
    else {
        sf::RectangleShape ojo1({ 14.f * escala, 2.5f * escala }), ojo2({ 14.f * escala, 2.5f * escala });
        ojo1.setPosition({ cx - 27.f * escala, cy - 2.f * escala });
        ojo2.setPosition({ cx + 12.f * escala, cy - 2.f * escala });
        ojo1.setFillColor(COL_TEXTO);
        ojo2.setFillColor(COL_TEXTO);
        win.draw(ojo1); win.draw(ojo2);
    }

    sf::CircleShape c1(8.f * escala), c2(8.f * escala);
    c1.setPosition({ cx - 38.f * escala, cy + 8.f * escala });
    c2.setPosition({ cx + 22.f * escala, cy + 8.f * escala });
    c1.setFillColor(sf::Color(255, 182, 198, 190));
    c2.setFillColor(sf::Color(255, 182, 198, 190));
    win.draw(c1); win.draw(c2);
}

// --- LOGICA DE MEMORIA (PRIMER AJUSTE Y BUDDY SYSTEM) ---
int siguientePotenciaDe2(int n) {
    int p = TAM_MIN_SPLIT; // Minimo 32 KB segun requerimiento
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
    sumaTiempoAtencion = 0;
    idUltimoProceso = 0;
    scrollColaRR = 0;
    simulacionCorriendo = false;
    historialUsoMemoria.clear();
}

void inicializarSimulacion() {
    limpiarSimulacion();
    memoria.push_back(crearBloqueLibre(memoriaTotalKB));
}

void condensarHuecosPrimerAjuste() {
    auto it = memoria.begin();
    while (it != memoria.end()) {
        auto sig = next(it);
        if (sig != memoria.end() && it->getId() == 0 && sig->getId() == 0) {
            int nuevoTam = it->getTamanioBloque() + sig->getTamanioBloque();
            *it = crearBloqueLibre(nuevoTam);
            memoria.erase(sig);
        }
        else {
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
    }
    else if (modoMemoria == BUDDY_SYSTEM) {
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
    }
    else {
        idUltimoProceso--;
    }
}

void ejecutarTickSimulacion() {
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
        }
        else if (quantumActual >= quantumSistema) {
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

void iniciarDesdeMenu() {
    quantumSistema = max(1, inputQuantum.empty() ? 3 : stoi(inputQuantum));
    tamMaxProceso = max(TAM_MIN_SPLIT, inputTamMax.empty() ? 256 : stoi(inputTamMax));
    maxCuantoProc = max(1, inputMaxCuanto.empty() ? 10 : stoi(inputMaxCuanto));
    campoActivo = 0;
    inicializarSimulacion();
    simulacionCorriendo = true;
    pantallaActual = PANTALLA_SIMULACION;
}

// --- UTILIDADES DE TEXTO Y CAJAS ---
sf::Text crearTexto(const sf::Font& font, const string& str, unsigned size, sf::Color col, float x, float y, bool centrar = false) {
    sf::Text t(font, sf::String(str), size);
    t.setFillColor(col);
    if (centrar) {
        sf::FloatRect bounds = t.getLocalBounds();
        t.setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });
    }
    t.setPosition({ x, y });
    return t;
}

void dibujarRectangulo(sf::RenderWindow& win, float x, float y, float w, float h, sf::Color relleno, sf::Color borde = COL_BORDE, float grosor = 2.f) {
    sf::RectangleShape r({ w, h });
    r.setPosition({ x, y });
    r.setFillColor(relleno);
    r.setOutlineThickness(grosor);
    r.setOutlineColor(borde);
    win.draw(r);
}

string nombreAlgoritmo() {
    return (modoMemoria == PRIMER_AJUSTE) ? "Primer Ajuste" : "Buddy System";
}

// --- RENDER DE CADA PANTALLA ---
void renderBienvenida(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoExterior(win);

    dibujarRectangulo(win, 290.f, 110.f, 700.f, 540.f, COL_PANEL, COL_BORDE, 2.5f);
    win.draw(crearTexto(font, "BIENVENIDOS!", 52, sf::Color(215, 145, 165), 640.f, 175.f, true));
    win.draw(crearTexto(font, "Simulador de Memoria y Planificacion Round Robin", 20, COL_TEXTO_SUAVE, 640.f, 225.f, true));

    dibujarGatito(win, 640.f, 365.f, 1.25f, false);

    dibujarRectangulo(win, 430.f, 520.f, 420.f, 52.f, COL_ACTIVO_ROSA, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Presiona [ENTER] para continuar", 22, COL_TEXTO, 640.f, 546.f, true));
}

void renderMenu(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoExterior(win);

    dibujarRectangulo(win, 230.f, 65.f, 820.f, 630.f, COL_PANEL, COL_BORDE, 2.5f);

    win.draw(crearTexto(font, "CONFIGURACION DEL SIMULADOR", 34, COL_TEXTO, 640.f, 108.f, true));
    dibujarRectangulo(win, 420.f, 134.f, 440.f, 3.f, COL_ACTIVO_ROSA, COL_ACTIVO_ROSA, 0.f);

    win.draw(crearTexto(font, "Algoritmo de Colocacion de Memoria:", 20, COL_TEXTO, 640.f, 168.f, true));

    dibujarRectangulo(win, 360.f, 195.f, 250.f, 44.f, modoMemoria == PRIMER_AJUSTE ? COL_ACTIVO_ROSA : COL_LIBRE);
    win.draw(crearTexto(font, "1) Primer Ajuste", 19, COL_TEXTO, 485.f, 217.f, true));

    dibujarRectangulo(win, 670.f, 195.f, 250.f, 44.f, modoMemoria == BUDDY_SYSTEM ? COL_ACTIVO_ROSA : COL_LIBRE);
    win.draw(crearTexto(font, "2) Buddy System", 19, COL_TEXTO, 795.f, 217.f, true));

    win.draw(crearTexto(font, "Planificacion: Round Robin   |   Split minimo: 32 KB", 18, sf::Color(85, 135, 170), 640.f, 265.f, true));

    win.draw(crearTexto(font, "Tamano Fijo de Memoria:", 20, COL_TEXTO, 640.f, 305.f, true));

    dibujarRectangulo(win, 315.f, 332.f, 195.f, 42.f, memoriaTotalKB == 1024 ? COL_ACTIVO_AZUL : COL_LIBRE);
    win.draw(crearTexto(font, "1 MB (1024 KB)", 17, COL_TEXTO, 412.f, 353.f, true));

    dibujarRectangulo(win, 542.f, 332.f, 195.f, 42.f, memoriaTotalKB == 4096 ? COL_ACTIVO_AZUL : COL_LIBRE);
    win.draw(crearTexto(font, "4 MB (4096 KB)", 17, COL_TEXTO, 640.f, 353.f, true));

    dibujarRectangulo(win, 770.f, 332.f, 195.f, 42.f, memoriaTotalKB == 8192 ? COL_ACTIVO_AZUL : COL_LIBRE);
    win.draw(crearTexto(font, "8 MB (8192 KB)", 17, COL_TEXTO, 867.f, 353.f, true));

    win.draw(crearTexto(font, "Cuanto (Quantum) del Sistema:", 19, COL_TEXTO, 315.f, 408.f));
    dibujarRectangulo(win, 765.f, 401.f, 200.f, 38.f, campoActivo == 1 ? sf::Color(255, 250, 225) : COL_LIBRE, campoActivo == 1 ? sf::Color(210, 115, 145) : COL_BORDE, 2.f);
    win.draw(crearTexto(font, inputQuantum + (campoActivo == 1 ? "|" : ""), 19, COL_TEXTO, 780.f, 408.f));

    win.draw(crearTexto(font, "Tamano maximo de memoria de proceso (KB):", 19, COL_TEXTO, 315.f, 461.f));
    dibujarRectangulo(win, 765.f, 454.f, 200.f, 38.f, campoActivo == 2 ? sf::Color(255, 250, 225) : COL_LIBRE, campoActivo == 2 ? sf::Color(210, 115, 145) : COL_BORDE, 2.f);
    win.draw(crearTexto(font, inputTamMax + (campoActivo == 2 ? "|" : ""), 19, COL_TEXTO, 780.f, 461.f));

    win.draw(crearTexto(font, "Tamano maximo del cuanto por proceso:", 19, COL_TEXTO, 315.f, 514.f));
    dibujarRectangulo(win, 765.f, 507.f, 200.f, 38.f, campoActivo == 3 ? sf::Color(255, 250, 225) : COL_LIBRE, campoActivo == 3 ? sf::Color(210, 115, 145) : COL_BORDE, 2.f);
    win.draw(crearTexto(font, inputMaxCuanto + (campoActivo == 3 ? "|" : ""), 19, COL_TEXTO, 780.f, 514.f));

    dibujarRectangulo(win, 455.f, 585.f, 370.f, 52.f, COL_ACTIVO_VERDE, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Iniciar Simulacion [ENTER]", 21, COL_TEXTO, 640.f, 611.f, true));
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

    // Botones Iniciar, Pausar, Menu y Terminar
    dibujarRectangulo(win, 710.f, 12.f, 115.f, 36.f, simulacionCorriendo ? COL_ACTIVO_VERDE : COL_PANEL);
    win.draw(crearTexto(font, "Iniciar", 17, COL_TEXTO, 767.f, 30.f, true));

    dibujarRectangulo(win, 838.f, 12.f, 115.f, 36.f, !simulacionCorriendo ? COL_ACTIVO_ROSA : COL_PANEL);
    win.draw(crearTexto(font, "Pausar", 17, COL_TEXTO, 895.f, 30.f, true));

    dibujarRectangulo(win, 966.f, 12.f, 130.f, 36.f, COL_ACTIVO_AZUL);
    win.draw(crearTexto(font, "Menu [M]", 17, COL_TEXTO, 1031.f, 30.f, true));

    dibujarRectangulo(win, 1109.f, 12.f, 146.f, 36.f, sf::Color(242, 222, 245));
    win.draw(crearTexto(font, "Terminar [ESC]", 16, COL_TEXTO, 1182.f, 30.f, true));

    dibujarMarcoCuadrantes(win);

    // CUADRANTE 1 (Arriba Izquierda): Proceso en Ejecucion
    dibujarRectangulo(win, 20.f, 80.f, 600.f, 300.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "Proceso en Ejecucion (CPU)", 20, COL_TEXTO, 40.f, 92.f));

    if (enCPU != nullptr) {
        sf::Color cProc = PALETA_PROCESOS[enCPU->getId() % PALETA_PROCESOS.size()];
        dibujarRectangulo(win, 45.f, 135.f, 415.f, 155.f, cProc, COL_BORDE, 2.f);

        string etiquetaCPU = formatoProceso(enCPU->getId(), enCPU->getTamanioProceso(), enCPU->getTiempoRestante());
        win.draw(crearTexto(font, etiquetaCPU, 34, COL_TEXTO, 252.f, 178.f, true));
        win.draw(crearTexto(font, "[Id, tamano, cuanto restante]", 15, COL_TEXTO_SUAVE, 252.f, 215.f, true));
        win.draw(crearTexto(font, "Quantum en uso: " + to_string(quantumActual) + " / " + to_string(quantumSistema) +
            "  |  Bloque asignado: " + to_string(enCPU->getTamanioBloque()) + " KB", 15, COL_TEXTO, 252.f, 248.f, true));

        dibujarGatito(win, 535.f, 195.f, 0.72f, false);

        float pctQ = min(1.0f, static_cast<float>(quantumActual) / quantumSistema);
        dibujarRectangulo(win, 45.f, 312.f, 550.f, 26.f, COL_LIBRE, COL_BORDE, 1.5f);
        dibujarRectangulo(win, 45.f, 312.f, 550.f * pctQ, 26.f, COL_ACTIVO_AZUL, COL_BORDE, 1.f);
    }
    else {
        dibujarRectangulo(win, 45.f, 135.f, 415.f, 155.f, COL_LIBRE, COL_BORDE, 1.5f);
        win.draw(crearTexto(font, "CPU en espera...", 24, COL_TEXTO_SUAVE, 252.f, 212.f, true));
        dibujarGatito(win, 535.f, 195.f, 0.72f, true);
    }

    // CUADRANTE 2 (Abajo Izquierda): Estadisticas y Grafica
    dibujarRectangulo(win, 20.f, 420.f, 600.f, 320.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "Indicadores de Ejecucion", 20, COL_TEXTO, 40.f, 432.f));

    int ocupadoKB = 0, huecosLibres = 0;
    for (const auto& b : memoria) {
        if (b.getId() == 0) huecosLibres++;
        else ocupadoKB += b.getTamanioBloque();
    }
    int pctMem = (ocupadoKB * 100) / memoriaTotalKB;
    float tiempoMedio = (totalTerminados > 0) ? (static_cast<float>(sumaTiempoAtencion) / totalTerminados) : 0.f;
    stringstream ssMed;
    ssMed << fixed << setprecision(1) << tiempoMedio << "s";

    win.draw(crearTexto(font, "Ocupacion: " + to_string(ocupadoKB) + "/" + to_string(memoriaTotalKB) + " KB (" + to_string(pctMem) + "%)  |  Huecos: " + to_string(huecosLibres), 15, COL_TEXTO, 40.f, 464.f));
    win.draw(crearTexto(font, "Atendidos: " + to_string(totalTerminados) + "  |  En cola: " + to_string(colaRR.size()) + "  |  T. Medio: " + ssMed.str(), 15, COL_TEXTO, 40.f, 488.f));

    float gx = 45.f, gy = 520.f, gw = 550.f, gh = 195.f;
    dibujarRectangulo(win, gx, gy, gw, gh, sf::Color(251, 248, 250), COL_BORDE, 1.5f);
    if (!historialUsoMemoria.empty()) {
        float anchoBarra = gw / 24.0f;
        for (size_t i = 0; i < historialUsoMemoria.size(); ++i) {
            float hVal = (historialUsoMemoria[i] / 100.0f) * (gh - 10.f);
            sf::RectangleShape barra({ anchoBarra - 4.f, hVal });
            barra.setPosition({ gx + i * anchoBarra + 2.f, gy + gh - hVal });
            barra.setFillColor(PALETA_PROCESOS[i % PALETA_PROCESOS.size()]);
            barra.setOutlineThickness(1.f);
            barra.setOutlineColor(COL_BORDE);
            win.draw(barra);
        }
    }

    // CUADRANTE 3 (Arriba Derecha): Cola RR [Id, tamano, cuanto]
    dibujarRectangulo(win, 660.f, 80.f, 600.f, 300.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "Cola RR (" + to_string(colaRR.size()) + " en espera)  [Id, tamano, cuanto]", 18, COL_TEXTO, 680.f, 92.f));

    dibujarRectangulo(win, 1175.f, 88.f, 30.f, 26.f, COL_LIBRE);
    win.draw(crearTexto(font, "^", 16, COL_TEXTO, 1190.f, 101.f, true));
    dibujarRectangulo(win, 1210.f, 88.f, 30.f, 26.f, COL_LIBRE);
    win.draw(crearTexto(font, "v", 16, COL_TEXTO, 1225.f, 101.f, true));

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

            string ordenTxt = (posLista == 0) ? "1. (Sigue)  " : to_string(posLista + 1) + ".  ";
            string info = ordenTxt + formatoProceso(p.getId(), p.getTamanioProceso(), p.getTiempoRestante());
            win.draw(crearTexto(font, info, 19, COL_TEXTO, 700.f, by + 12.f));
            dibujados++;
        }
        posLista++;
    }

    // CUADRANTE 4 (Abajo Derecha): Mapa de Memoria [Id, tamano, cuanto]
    dibujarRectangulo(win, 660.f, 420.f, 600.f, 320.f, COL_PANEL, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "Mapa de Memoria: " + to_string(memoriaTotalKB) + " KB  [Id, tamano, cuanto]", 18, COL_TEXTO, 680.f, 432.f));

    float mx = 680.f, my = 468.f, mw = 560.f, mh = 95.f;
    float xAct = mx;

    for (const auto& b : memoria) {
        int tam = b.getTamanioBloque();
        float anchoProp = (static_cast<float>(tam) / memoriaTotalKB) * mw;
        if (anchoProp < 12.f) anchoProp = 12.f;
        if (xAct + anchoProp > mx + mw) anchoProp = (mx + mw) - xAct;
        if (anchoProp <= 1.f) break;

        sf::Color cBloque = (b.getId() == 0) ? COL_LIBRE : PALETA_PROCESOS[b.getId() % PALETA_PROCESOS.size()];
        dibujarRectangulo(win, xAct, my, anchoProp, mh, cBloque, COL_BORDE, 1.5f);

        string etqBarra = formatoNodoMemoria(b);
        if (anchoProp >= 85.f) {
            win.draw(crearTexto(font, etqBarra, 13, COL_TEXTO, xAct + anchoProp / 2.f, my + mh / 2.f, true));
        }
        else if (anchoProp >= 36.f) {
            string corto = (b.getId() == 0) ? "[0," + to_string(tam) + "]" : "[" + to_string(b.getId()) + "," + to_string(b.getTamanioProceso()) + "]";
            win.draw(crearTexto(font, corto, 11, COL_TEXTO, xAct + anchoProp / 2.f, my + mh / 2.f, true));
        }

        xAct += anchoProp;
    }

    win.draw(crearTexto(font, "Secuencia en memoria (Izquierda -> Derecha):", 15, COL_TEXTO_SUAVE, 680.f, 575.f));

    int colDet = 0, filaDet = 0;
    for (const auto& b : memoria) {
        if (filaDet >= 5) break;
        float dx = 680.f + colDet * 282.f;
        float dy = 602.f + filaDet * 25.f;

        sf::Color cMini = (b.getId() == 0) ? COL_LIBRE : PALETA_PROCESOS[b.getId() % PALETA_PROCESOS.size()];
        dibujarRectangulo(win, dx, dy + 2.f, 15.f, 15.f, cMini, COL_BORDE, 1.f);

        string textoNodo = formatoNodoMemoria(b);
        if (modoMemoria == BUDDY_SYSTEM && b.getId() != 0) {
            textoNodo += " (Bloque " + to_string(b.getTamanioBloque()) + "K)";
        }
        win.draw(crearTexto(font, textoNodo, 14, COL_TEXTO, dx + 22.f, dy));

        colDet++;
        if (colDet >= 2) {
            colDet = 0;
            filaDet++;
        }
    }
}

void renderGracias(sf::RenderWindow& win, const sf::Font& font) {
    win.clear(COL_FONDO);
    dibujarMarcoExterior(win);

    dibujarRectangulo(win, 220.f, 80.f, 840.f, 600.f, COL_PANEL, COL_BORDE, 2.5f);

    win.draw(crearTexto(font, "Gracias por usar el simulador!", 40, sf::Color(215, 145, 165), 640.f, 135.f, true));

    dibujarRectangulo(win, 275.f, 185.f, 730.f, 195.f, COL_LIBRE, COL_BORDE, 1.5f);
    win.draw(crearTexto(font, "RESUMEN ESTADISTICO DE LA EJECUCION", 20, COL_TEXTO, 640.f, 212.f, true));

    float tiempoMedio = (totalTerminados > 0) ? (static_cast<float>(sumaTiempoAtencion) / totalTerminados) : 0.f;
    float promOcupacion = 0.f;
    for (float v : historialUsoMemoria) promOcupacion += v;
    if (!historialUsoMemoria.empty()) promOcupacion /= historialUsoMemoria.size();

    stringstream ssMed, ssOcup;
    ssMed << fixed << setprecision(2) << tiempoMedio << " segundos";
    ssOcup << fixed << setprecision(1) << promOcupacion << "%";

    win.draw(crearTexto(font, "- Algoritmo utilizado: " + nombreAlgoritmo() + " + Round Robin", 18, COL_TEXTO, 310.f, 248.f));
    win.draw(crearTexto(font, "- Total de procesos atendidos (terminados): " + to_string(totalTerminados) + " de " + to_string(totalCreados) + " creados", 18, COL_TEXTO, 310.f, 280.f));
    win.draw(crearTexto(font, "- Tiempo medio de atencion por proceso: " + ssMed.str(), 18, COL_TEXTO, 310.f, 312.f));
    win.draw(crearTexto(font, "- Porcentaje promedio de ocupacion de memoria: " + ssOcup.str(), 18, COL_TEXTO, 310.f, 344.f));

    dibujarGatito(win, 640.f, 465.f, 0.95f, true);
    win.draw(crearTexto(font, "zZZ", 26, COL_TEXTO_SUAVE, 710.f, 415.f));

    // Dos botones en la pantalla final: Volver al Menu [M] y Salir [ENTER]
    dibujarRectangulo(win, 315.f, 595.f, 290.f, 48.f, COL_ACTIVO_AZUL, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Volver al Menu [M]", 20, COL_TEXTO, 460.f, 619.f, true));

    dibujarRectangulo(win, 675.f, 595.f, 290.f, 48.f, COL_ACTIVO_ROSA, COL_BORDE, 2.f);
    win.draw(crearTexto(font, "Salir [ENTER]", 20, COL_TEXTO, 820.f, 619.f, true));
}

// --- PROGRAMA PRINCIPAL ---
int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    sf::RenderWindow window(sf::VideoMode({ ANCHO_VENTANA, ALTO_VENTANA }), "Simulador de Memoria y Planificacion CPU - Proyecto S.O.", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);

    sf::View vistaLogica(sf::FloatRect({ 0.f, 0.f }, { static_cast<float>(ANCHO_VENTANA), static_cast<float>(ALTO_VENTANA) }));
    window.setView(vistaLogica);

    sf::Font font;
    const vector<string> rutasFuentesWindows = {
        "C:\\Windows\\Fonts\\arial.ttf",
        "C:\\Windows\\Fonts\\calibri.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf"
    };

    bool fuenteCargada = false;
    for (const string& ruta : rutasFuentesWindows) {
        if (font.openFromFile(ruta)) {
            fuenteCargada = true;
            break;
        }
    }

    if (!fuenteCargada) {
        cerr << "No se pudo cargar ninguna fuente en C:\\Windows\\Fonts" << endl;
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

            // Clics del raton
            if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseBtn->button == sf::Mouse::Button::Left) {
                    sf::Vector2f pos = window.mapPixelToCoords(mouseBtn->position, vistaLogica);
                    float mx = pos.x;
                    float my = pos.y;

                    if (pantallaActual == PANTALLA_BIENVENIDA) {
                        if (dentroRect(mx, my, 430.f, 520.f, 420.f, 52.f)) {
                            pantallaActual = PANTALLA_MENU;
                        }
                    }
                    else if (pantallaActual == PANTALLA_MENU) {
                        campoActivo = 0;
                        if (dentroRect(mx, my, 360.f, 195.f, 250.f, 44.f)) {
                            modoMemoria = PRIMER_AJUSTE;
                        }
                        else if (dentroRect(mx, my, 670.f, 195.f, 250.f, 44.f)) {
                            modoMemoria = BUDDY_SYSTEM;
                        }
                        else if (dentroRect(mx, my, 315.f, 332.f, 195.f, 42.f)) {
                            memoriaTotalKB = 1024;
                        }
                        else if (dentroRect(mx, my, 542.f, 332.f, 195.f, 42.f)) {
                            memoriaTotalKB = 4096;
                        }
                        else if (dentroRect(mx, my, 770.f, 332.f, 195.f, 42.f)) {
                            memoriaTotalKB = 8192;
                        }
                        else if (dentroRect(mx, my, 765.f, 401.f, 200.f, 38.f)) {
                            campoActivo = 1;
                        }
                        else if (dentroRect(mx, my, 765.f, 454.f, 200.f, 38.f)) {
                            campoActivo = 2;
                        }
                        else if (dentroRect(mx, my, 765.f, 507.f, 200.f, 38.f)) {
                            campoActivo = 3;
                        }
                        else if (dentroRect(mx, my, 455.f, 585.f, 370.f, 52.f)) {
                            iniciarDesdeMenu();
                        }
                    }
                    else if (pantallaActual == PANTALLA_SIMULACION) {
                        if (dentroRect(mx, my, 445.f, 12.f, 36.f, 36.f)) {
                            intervaloTickMs = min(2000, intervaloTickMs + 200);
                        }
                        else if (dentroRect(mx, my, 601.f, 12.f, 36.f, 36.f)) {
                            intervaloTickMs = max(200, intervaloTickMs - 200);
                        }
                        else if (dentroRect(mx, my, 710.f, 12.f, 115.f, 36.f)) {
                            simulacionCorriendo = true;
                        }
                        else if (dentroRect(mx, my, 838.f, 12.f, 115.f, 36.f)) {
                            simulacionCorriendo = false;
                        }
                        else if (dentroRect(mx, my, 966.f, 12.f, 130.f, 36.f)) {
                            limpiarSimulacion();
                            pantallaActual = PANTALLA_MENU;
                        }
                        else if (dentroRect(mx, my, 1109.f, 12.f, 146.f, 36.f)) {
                            simulacionCorriendo = false;
                            pantallaActual = PANTALLA_GRACIAS;
                        }
                        else if (dentroRect(mx, my, 1175.f, 88.f, 30.f, 26.f)) {
                            scrollColaRR--;
                        }
                        else if (dentroRect(mx, my, 1210.f, 88.f, 30.f, 26.f)) {
                            scrollColaRR++;
                        }
                    }
                    else if (pantallaActual == PANTALLA_GRACIAS) {
                        if (dentroRect(mx, my, 315.f, 595.f, 290.f, 48.f)) {
                            limpiarSimulacion();
                            pantallaActual = PANTALLA_MENU;
                        }
                        else if (dentroRect(mx, my, 675.f, 595.f, 290.f, 48.f)) {
                            limpiarSimulacion();
                            window.close();
                        }
                    }
                }
            }

            // Escritura de caracteres en cajas del menu
            if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                if (pantallaActual == PANTALLA_MENU && campoActivo != 0) {
                    char32_t c = textEntered->unicode;
                    if (c >= U'0' && c <= U'9') {
                        char digito = static_cast<char>(c);
                        if (campoActivo == 1 && inputQuantum.size() < 4)   inputQuantum.push_back(digito);
                        if (campoActivo == 2 && inputTamMax.size() < 5)    inputTamMax.push_back(digito);
                        if (campoActivo == 3 && inputMaxCuanto.size() < 4) inputMaxCuanto.push_back(digito);
                    }
                }
            }

            // Teclado
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (pantallaActual == PANTALLA_BIENVENIDA && keyPressed->code == sf::Keyboard::Key::Enter) {
                    pantallaActual = PANTALLA_MENU;
                }
                else if (pantallaActual == PANTALLA_MENU) {
                    if (keyPressed->code == sf::Keyboard::Key::Enter) {
                        iniciarDesdeMenu();
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::Backspace) {
                        if (campoActivo == 1 && !inputQuantum.empty())   inputQuantum.pop_back();
                        if (campoActivo == 2 && !inputTamMax.empty())    inputTamMax.pop_back();
                        if (campoActivo == 3 && !inputMaxCuanto.empty()) inputMaxCuanto.pop_back();
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::Num1 || keyPressed->code == sf::Keyboard::Key::Numpad1) {
                        if (campoActivo == 0) modoMemoria = PRIMER_AJUSTE;
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::Num2 || keyPressed->code == sf::Keyboard::Key::Numpad2) {
                        if (campoActivo == 0) modoMemoria = BUDDY_SYSTEM;
                    }
                }
                else if (pantallaActual == PANTALLA_SIMULACION) {
                    if (keyPressed->code == sf::Keyboard::Key::Escape) {
                        simulacionCorriendo = false;
                        pantallaActual = PANTALLA_GRACIAS;
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::M) {
                        limpiarSimulacion();
                        pantallaActual = PANTALLA_MENU;
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::Down) {
                        scrollColaRR++;
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::Up) {
                        scrollColaRR--;
                    }
                }
                else if (pantallaActual == PANTALLA_GRACIAS) {
                    if (keyPressed->code == sf::Keyboard::Key::M) {
                        limpiarSimulacion();
                        pantallaActual = PANTALLA_MENU;
                    }
                    else if (keyPressed->code == sf::Keyboard::Key::Enter) {
                        limpiarSimulacion();
                        window.close();
                    }
                }
            }
        }

        if (simulacionCorriendo && pantallaActual == PANTALLA_SIMULACION) {
            if (relojSimulacion.getElapsedTime().asMilliseconds() >= intervaloTickMs) {
                ejecutarTickSimulacion();
                relojSimulacion.restart();
            }
        }

        if (pantallaActual == PANTALLA_BIENVENIDA) {
            renderBienvenida(window, font);
        }
        else if (pantallaActual == PANTALLA_MENU) {
            renderMenu(window, font);
        }
        else if (pantallaActual == PANTALLA_SIMULACION) {
            renderSimulacion(window, font);
        }
        else if (pantallaActual == PANTALLA_GRACIAS) {
            renderGracias(window, font);
        }

        window.display();
    }

    limpiarSimulacion();
    return 0;
}