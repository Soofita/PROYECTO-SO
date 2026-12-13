#include <iostream>
#include <iomanip>
#include <deque>
#include <list>
#include <cstdlib>
#include <ctime>
#include <conio.h>
#include <windows.h>
#include <iterator>
#include <cstdio>
#include "proceso.hpp"

using namespace std;

// Constantes de memoria (en KB)
const int MEM_1MB = 1024;
const int MEM_4MB = 4096;
const int MEM_8MB = 8192;
const int MIN_SPLIT_BUDDY = 32;

// Algoritmos asignados al equipo
enum Algoritmo {
    PRIMER_AJUSTE = 1,
    BUDDY_SYSTEM = 2
};

// Parámetros principales del sistema
int quantumSistema = 0;
int tamanoMaxProceso = 0;
int quantumMaxProceso = 0;
int tamanoMemoriaTotal = MEM_4MB;
Algoritmo algoritmoActual;
bool detenerSimulacion = false;

// Variables para controlar proceso en espera cuando la memoria está llena
bool hayProcesoEnEspera = false;
Proceso procesoEnEspera(0);

// ==================== ESTADO DE VENTANA Y GRÁFICOS ====================
enum ModoPantalla {
    MODO_MENU = 0,
    MODO_SIM = 1
};

HWND hVentana = NULL;
ModoPantalla modoPantalla = MODO_MENU;
bool necesitaRedibujar = true;

// Opciones del menú
int opcionAlg = 0; // 0 = Primer Ajuste, 1 = Buddy System
int memsDisponibles[3] = { 1024, 4096, 8192 };
int idxMem = 1; // 0: 1024 KB, 1: 4096 KB, 2: 8192 KB

// 0: ninguno activo, 1: Q sistema, 2: Tam max proceso, 3: Q proceso
int campoActivo = 0;
char bufQSis[16] = "";
char bufTamMax[16] = "";
char bufQProceso[16] = "";
bool listoParaIniciar = false;

// Áreas clicables del menú
RECT rcAlg1, rcAlg2;
RECT rcMem[3];
RECT rcBoxQSis, rcBoxTamMax, rcBoxQProceso;
RECT rcBtnIniciar;

// Variables del gráfico de Proceso en ejecución (se dejan igual)
bool hayProcesoEjecutando = false;
bool procesoDescargadoGrafico = false;
int execId = 0;
int execTam = 0;
int execQuantumAntes = 0;
int execQuantumDespues = 0;

COLORREF ColorProceso(int id) {
    if (id <= 0) return RGB(235, 232, 228);
    COLORREF colores[] = {
        RGB(247, 194, 204), // Rosa pastel
        RGB(186, 218, 242), // Azul pastel
        RGB(188, 226, 198), // Verde menta
        RGB(214, 196, 232), // Lila
        RGB(248, 234, 178), // Crema
        RGB(212, 204, 196)  // Gris suave
    };
    return colores[(id - 1) % 6];
}

char* BufferCampoActivo() {
    if (campoActivo == 1) return bufQSis;
    if (campoActivo == 2) return bufTamMax;
    if (campoActivo == 3) return bufQProceso;
    return NULL;
}

void DibujarMarcoPastel(HDC hdc, int w, int h) {
    COLORREF tonos[] = {
        RGB(247, 194, 204),
        RGB(186, 218, 242),
        RGB(188, 226, 198),
        RGB(214, 196, 232),
        RGB(248, 234, 178),
        RGB(212, 204, 196)
    };
    int tam = 26;
    int k = 0;

    HPEN lapiz = CreatePen(PS_SOLID, 1, RGB(115, 110, 108));
    SelectObject(hdc, lapiz);

    for (int x = 6; x < w - 6; x += tam) {
        int x2 = (x + tam > w - 6) ? (w - 6) : (x + tam);

        HBRUSH b1 = CreateSolidBrush(tonos[k % 6]);
        SelectObject(hdc, b1);
        Rectangle(hdc, x, 6, x2, 22);
        DeleteObject(b1);

        HBRUSH b2 = CreateSolidBrush(tonos[(k + 2) % 6]);
        SelectObject(hdc, b2);
        Rectangle(hdc, x, h - 22, x2, h - 6);
        DeleteObject(b2);
        k++;
    }

    for (int y = 22; y < h - 22; y += tam) {
        int y2 = (y + tam > h - 22) ? (h - 22) : (y + tam);

        HBRUSH b3 = CreateSolidBrush(tonos[(k + 1) % 6]);
        SelectObject(hdc, b3);
        Rectangle(hdc, 6, y, 22, y2);
        DeleteObject(b3);

        HBRUSH b4 = CreateSolidBrush(tonos[(k + 3) % 6]);
        SelectObject(hdc, b4);
        Rectangle(hdc, w - 22, y, w - 6, y2);
        DeleteObject(b4);
        k++;
    }

    DeleteObject(lapiz);
}

void PintarMenu(HDC hdc, int w, int h) {
    HBRUSH fondo = CreateSolidBrush(RGB(252, 250, 247));
    RECT rFondo = { 0, 0, w, h };
    FillRect(hdc, &rFondo, fondo);
    DeleteObject(fondo);

    DibujarMarcoPastel(hdc, w, h);

    HPEN borde = CreatePen(PS_SOLID, 2, RGB(90, 85, 85));
    SelectObject(hdc, borde);

    HBRUSH panelPrin = CreateSolidBrush(RGB(247, 244, 249));
    SelectObject(hdc, panelPrin);
    Rectangle(hdc, 28, 28, w - 28, h - 28);
    DeleteObject(panelPrin);

    HFONT fTitulo = CreateFontA(32, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT fSub = CreateFontA(19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT fTxt = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           DEFAULT_QUALITY, DEFAULT_PITCH | FF_MODERN, "Consolas");
    HFONT fAyuda = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, fTitulo);
    SetTextColor(hdc, RGB(70, 60, 80));
    TextOutA(hdc, 415, 38, "MENU", 4);

    char buf[128];

    // 1. Algoritmo
    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(50, 50, 55));
    TextOutA(hdc, 65, 92, "Algoritmo de Memoria (clic):", 28);

    rcAlg1 = { 85, 118, 285, 146 };
    rcAlg2 = { 305, 118, 505, 146 };

    HBRUSH bA1 = CreateSolidBrush((opcionAlg == 0) ? RGB(247, 194, 204) : RGB(255, 255, 255));
    FillRect(hdc, &rcAlg1, bA1);
    DeleteObject(bA1);
    Rectangle(hdc, rcAlg1.left, rcAlg1.top, rcAlg1.right, rcAlg1.bottom);

    HBRUSH bA2 = CreateSolidBrush((opcionAlg == 1) ? RGB(247, 194, 204) : RGB(255, 255, 255));
    FillRect(hdc, &rcAlg2, bA2);
    DeleteObject(bA2);
    Rectangle(hdc, rcAlg2.left, rcAlg2.top, rcAlg2.right, rcAlg2.bottom);

    SelectObject(hdc, fTxt);
    SetTextColor(hdc, RGB(35, 35, 40));
    TextOutA(hdc, rcAlg1.left + 12, rcAlg1.top + 5, "Primer Ajuste", 13);
    TextOutA(hdc, rcAlg2.left + 12, rcAlg2.top + 5, "Buddy System", 12);

    // 2. Planificación
    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(65, 80, 95));
    TextOutA(hdc, 545, 92, "Planificacion: Round Robin", 26);

    // 3. Tamaño de memoria (únicamente 3 recuadros: 1024, 4096, 8192 KB)
    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(50, 50, 55));
    TextOutA(hdc, 65, 166, "Tamano de Memoria (clic):", 25);

    SelectObject(hdc, fTxt);
    for (int i = 0; i < 3; i++) {
        rcMem[i] = { 85 + i * 165, 194, 235 + i * 165, 226 };
        HBRUSH bc = CreateSolidBrush((idxMem == i) ? RGB(186, 218, 242) : RGB(255, 255, 255));
        FillRect(hdc, &rcMem[i], bc);
        DeleteObject(bc);
        Rectangle(hdc, rcMem[i].left, rcMem[i].top, rcMem[i].right, rcMem[i].bottom);

        SetTextColor(hdc, RGB(30, 30, 35));
        sprintf(buf, "%d KB", memsDisponibles[i]);
        TextOutA(hdc, rcMem[i].left + 16, rcMem[i].top + 6, buf, (int)strlen(buf));
    }

    // 4. Quantum del sistema (vacío al inicio)
    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(50, 50, 55));
    TextOutA(hdc, 65, 254, "Quantum del Sistema:", 20);

    rcBoxQSis = { 415, 250, 555, 282 };
    HBRUSH b1 = CreateSolidBrush((campoActivo == 1) ? RGB(248, 234, 178) : RGB(255, 255, 255));
    FillRect(hdc, &rcBoxQSis, b1);
    DeleteObject(b1);
    Rectangle(hdc, rcBoxQSis.left, rcBoxQSis.top, rcBoxQSis.right, rcBoxQSis.bottom);

    SetTextColor(hdc, RGB(30, 30, 35));
    if (campoActivo == 1) sprintf(buf, "%s_", bufQSis);
    else sprintf(buf, "%s", bufQSis);
    TextOutA(hdc, rcBoxQSis.left + 12, rcBoxQSis.top + 6, buf, (int)strlen(buf));

    // 5. Tamaño máximo del proceso (vacío al inicio)
    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(50, 50, 55));
    TextOutA(hdc, 65, 302, "Tamano maximo del proceso (KB):", 31);

    rcBoxTamMax = { 415, 298, 555, 330 };
    HBRUSH b2 = CreateSolidBrush((campoActivo == 2) ? RGB(248, 234, 178) : RGB(255, 255, 255));
    FillRect(hdc, &rcBoxTamMax, b2);
    DeleteObject(b2);
    Rectangle(hdc, rcBoxTamMax.left, rcBoxTamMax.top, rcBoxTamMax.right, rcBoxTamMax.bottom);

    if (campoActivo == 2) sprintf(buf, "%s_", bufTamMax);
    else sprintf(buf, "%s", bufTamMax);
    TextOutA(hdc, rcBoxTamMax.left + 12, rcBoxTamMax.top + 6, buf, (int)strlen(buf));

    // 6. Quantum del proceso (vacío al inicio)
    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(50, 50, 55));
    TextOutA(hdc, 65, 350, "Quantum del proceso:", 20);

    rcBoxQProceso = { 415, 346, 555, 378 };
    HBRUSH b3 = CreateSolidBrush((campoActivo == 3) ? RGB(248, 234, 178) : RGB(255, 255, 255));
    FillRect(hdc, &rcBoxQProceso, b3);
    DeleteObject(b3);
    Rectangle(hdc, rcBoxQProceso.left, rcBoxQProceso.top, rcBoxQProceso.right, rcBoxQProceso.bottom);

    if (campoActivo == 3) sprintf(buf, "%s_", bufQProceso);
    else sprintf(buf, "%s", bufQProceso);
    TextOutA(hdc, rcBoxQProceso.left + 12, rcBoxQProceso.top + 6, buf, (int)strlen(buf));

    // Botón Iniciar Simulacion
    rcBtnIniciar = { 65, 418, 325, 458 };
    HBRUSH bBtn = CreateSolidBrush(RGB(188, 226, 198));
    FillRect(hdc, &rcBtnIniciar, bBtn);
    DeleteObject(bBtn);
    Rectangle(hdc, rcBtnIniciar.left, rcBtnIniciar.top, rcBtnIniciar.right, rcBtnIniciar.bottom);

    SelectObject(hdc, fSub);
    SetTextColor(hdc, RGB(35, 55, 40));
    TextOutA(hdc, 90, 428, "Iniciar Simulacion", 18);

    SelectObject(hdc, fAyuda);
    SetTextColor(hdc, RGB(75, 75, 80));
    TextOutA(hdc, 65, 482, "Elige el tamano de memoria, haz clic en cada recuadro vacio para escribir tu numero y pulsa Iniciar Simulacion.", 108);

    DeleteObject(fTitulo);
    DeleteObject(fSub);
    DeleteObject(fTxt);
    DeleteObject(fAyuda);
    DeleteObject(borde);
}

// Gráfico de Proceso en ejecución (se deja tal cual)
void PintarProcesoEjecucion(HDC hdc) {
    RECT cuadro = { 20, 20, 440, 310 };
    HBRUSH bFondo = CreateSolidBrush(RGB(250, 250, 250));
    FillRect(hdc, &cuadro, bFondo);
    DeleteObject(bFondo);

    HPEN borde = CreatePen(PS_SOLID, 2, RGB(40, 40, 40));
    SelectObject(hdc, borde);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, 20, 20, 440, 310);

    HFONT fTit = CreateFontA(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT fDat = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           DEFAULT_QUALITY, DEFAULT_PITCH | FF_MODERN, "Consolas");
    HFONT fEst = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(20, 20, 20));
    SelectObject(hdc, fTit);
    TextOutA(hdc, 115, 32, "Proceso en ejecucion", 20);

    HPEN marcoInt = CreatePen(PS_SOLID, 3, RGB(55, 95, 75));
    SelectObject(hdc, marcoInt);
    Rectangle(hdc, 55, 72, 405, 285);
    DeleteObject(marcoInt);

    COLORREF col = hayProcesoEjecutando ? ColorProceso(execId) : RGB(235, 235, 235);
    HBRUSH bCaja = CreateSolidBrush(col);
    RECT caja = { 75, 92, 385, 152 };
    FillRect(hdc, &caja, bCaja);
    DeleteObject(bCaja);

    SelectObject(hdc, borde);
    Rectangle(hdc, 75, 92, 385, 152);

    char txt[128];
    SelectObject(hdc, fDat);
    if (!hayProcesoEjecutando) {
        SetTextColor(hdc, RGB(110, 110, 110));
        TextOutA(hdc, 115, 110, "Sin proceso activo", 18);
    } else {
        SetTextColor(hdc, RGB(15, 15, 15));
        sprintf(txt, "ID: [%d, %d, %d]", execId, execTam, execQuantumAntes);
        TextOutA(hdc, 95, 110, txt, (int)strlen(txt));

        SelectObject(hdc, fEst);
        if (!procesoDescargadoGrafico) {
            SetTextColor(hdc, RGB(20, 90, 40));
            sprintf(txt, "Procesando [%d,%d,%d]", execId, execTam, execQuantumAntes);
            TextOutA(hdc, 80, 175, txt, (int)strlen(txt));

            SetTextColor(hdc, RGB(50, 50, 50));
            sprintf(txt, "Cuanto restante al salir: %d", execQuantumDespues);
            TextOutA(hdc, 80, 208, txt, (int)strlen(txt));
        } else {
            SetTextColor(hdc, RGB(180, 30, 30));
            sprintf(txt, "Descargando proceso [%d,%d,0]", execId, execTam);
            TextOutA(hdc, 80, 175, txt, (int)strlen(txt));
        }
    }

    DeleteObject(fTit);
    DeleteObject(fDat);
    DeleteObject(fEst);
    DeleteObject(borde);
}

bool PuntoEnRect(int x, int y, const RECT& r) {
    return (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom);
}

LRESULT CALLBACK ProcVentana(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_LBUTTONDOWN: {
            if (modoPantalla == MODO_MENU) {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);

                if (PuntoEnRect(x, y, rcAlg1)) {
                    opcionAlg = 0;
                    campoActivo = 0;
                } else if (PuntoEnRect(x, y, rcAlg2)) {
                    opcionAlg = 1;
                    campoActivo = 0;
                } else if (PuntoEnRect(x, y, rcMem[0])) {
                    idxMem = 0;
                    campoActivo = 0;
                } else if (PuntoEnRect(x, y, rcMem[1])) {
                    idxMem = 1;
                    campoActivo = 0;
                } else if (PuntoEnRect(x, y, rcMem[2])) {
                    idxMem = 2;
                    campoActivo = 0;
                } else if (PuntoEnRect(x, y, rcBoxQSis)) {
                    campoActivo = 1;
                } else if (PuntoEnRect(x, y, rcBoxTamMax)) {
                    campoActivo = 2;
                } else if (PuntoEnRect(x, y, rcBoxQProceso)) {
                    campoActivo = 3;
                } else if (PuntoEnRect(x, y, rcBtnIniciar)) {
                    listoParaIniciar = true;
                } else {
                    campoActivo = 0;
                }
                necesitaRedibujar = true;
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (modoPantalla == MODO_MENU) {
                char* act = BufferCampoActivo();
                if (wParam == VK_BACK && act != NULL) {
                    int len = (int)strlen(act);
                    if (len > 0) act[len - 1] = '\0';
                    necesitaRedibujar = true;
                } else if (wParam == VK_RETURN) {
                    listoParaIniciar = true;
                    necesitaRedibujar = true;
                }
            }
            return 0;
        }
        case WM_CHAR: {
            if (modoPantalla == MODO_MENU) {
                char* act = BufferCampoActivo();
                if (act != NULL && wParam >= '0' && wParam <= '9') {
                    int len = (int)strlen(act);
                    if (len < 7) {
                        act[len] = (char)wParam;
                        act[len + 1] = '\0';
                        necesitaRedibujar = true;
                    }
                }
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT r;
            GetClientRect(hwnd, &r);
            int w = r.right - r.left;
            int h = r.bottom - r.top;

            // Doble búfer para que no parpadee
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBM = CreateCompatibleBitmap(hdc, w, h);
            HGDIOBJ oldBM = SelectObject(memDC, memBM);

            if (modoPantalla == MODO_MENU) {
                PintarMenu(memDC, w, h);
            } else {
                HBRUSH b = CreateSolidBrush(RGB(255, 255, 255));
                FillRect(memDC, &r, b);
                DeleteObject(b);

                PintarProcesoEjecucion(memDC);
            }

            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);

            SelectObject(memDC, oldBM);
            DeleteObject(memBM);
            DeleteDC(memDC);

            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            detenerSimulacion = true;
            listoParaIniciar = true;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void CrearVentana() {
    HINSTANCE hInst = GetModuleHandleA(NULL);
    WNDCLASSA wc = {};
    wc.lpfnWndProc = ProcVentana;
    wc.hInstance = hInst;
    wc.lpszClassName = "ClaseSimuladorSO";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    hVentana = CreateWindowExA(
        0, "ClaseSimuladorSO", "Simulador de Memoria y CPU",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 920, 680,
        NULL, NULL, hInst, NULL
    );

    ShowWindow(hVentana, SW_SHOW);
    UpdateWindow(hVentana);
}

void BombaMensajes(bool forzarRedibujo = false) {
    if (!hVentana) return;
    if (forzarRedibujo || necesitaRedibujar) {
        InvalidateRect(hVentana, NULL, FALSE);
        necesitaRedibujar = false;
    }
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

void EjecutarMenu() {
    modoPantalla = MODO_MENU;
    listoParaIniciar = false;
    necesitaRedibujar = true;
    BombaMensajes(true);

    while (!listoParaIniciar && !detenerSimulacion) {
        BombaMensajes(false);
        Sleep(25);
    }

    if (detenerSimulacion) return;

    tamanoMemoriaTotal = memsDisponibles[idxMem];

    int qSisIngresado = atoi(bufQSis);
    int tamMaxIngresado = atoi(bufTamMax);
    int qProcIngresado = atoi(bufQProceso);

    quantumSistema = (qSisIngresado > 0) ? qSisIngresado : 1;
    tamanoMaxProceso = (tamMaxIngresado > 0 && tamMaxIngresado <= tamanoMemoriaTotal)
                       ? tamMaxIngresado : tamanoMemoriaTotal;
    quantumMaxProceso = (qProcIngresado > 0) ? qProcIngresado : 1;
    algoritmoActual = (opcionAlg == 1) ? BUDDY_SYSTEM : PRIMER_AJUSTE;

    modoPantalla = MODO_SIM;
    necesitaRedibujar = true;
    BombaMensajes(true);
}

// ==================== PROTOTIPOS ORIGINALES ====================
void MostrarMemoria(const list<Proceso>& memoria);
void MostrarColaRR(const deque<Proceso>& colaRR, const string& etiqueta = "Cola RR");
bool AsignarPrimerAjuste(list<Proceso>& memoria, Proceso& p);
bool AsignarBuddySystem(list<Proceso>& memoria, Proceso& p);
int CalcularBloqueBuddy(int tamanoProceso);
void EjecutarRoundRobin(deque<Proceso>& colaRR, list<Proceso>& memoria);
void LiberarMemoria(list<Proceso>& memoria, int idProceso);
void PausaControlada(int milisegundos);

void ImprimirItem(int id, int tamanio, int q) {
    cout << "[" << id << "," << tamanio << "," << q << "]";
}

int main() {
    SetConsoleTitleA("Simulador");
    srand(time(NULL));

    list<Proceso> memoria;
    deque<Proceso> colaRR;

    cout << "+--------------------------------------------------------+" << endl;
    cout << "|     SIMULADOR DE MEMORIA Y PLANIFICACION ROUND ROBIN   |" << endl;
    cout << "|         Primer Ajuste / Buddy System + Round Robin     |" << endl;
    cout << "+--------------------------------------------------------+" << endl << endl;

    CrearVentana();
    EjecutarMenu();

    if (detenerSimulacion) {
        return 0;
    }

    cout << "Memoria: " << tamanoMemoriaTotal << " KB | Quantum sistema: "
         << quantumSistema << " | Tam max: " << tamanoMaxProceso << " KB | Q proceso: "
         << quantumMaxProceso << " | Algoritmo: "
         << ((algoritmoActual == BUDDY_SYSTEM) ? "Buddy System" : "Primer Ajuste") << endl;

    memoria.push_back(Proceso(tamanoMemoriaTotal));

    cout << "\n[ESPACIO: Pausar/Reanudar | ESC: Detener simulacion]" << endl;
    cout << "\nCompactando huecos" << endl;
    MostrarMemoria(memoria);
    cout << endl << endl;

    int ciclo = 1;
    while (!detenerSimulacion) {
        cout << "--- Ciclo " << ciclo << " ---" << endl;

        if (!hayProcesoEnEspera) {
            Proceso nuevo;
            nuevo.setTamanioProceso(rand() % tamanoMaxProceso + 1);
            nuevo.setTiempoEjecucion(rand() % quantumMaxProceso + 1);
            procesoEnEspera.asignarDatos(nuevo);
        }

        bool asignado = false;
        if (algoritmoActual == PRIMER_AJUSTE) {
            asignado = AsignarPrimerAjuste(memoria, procesoEnEspera);
        } else {
            asignado = AsignarBuddySystem(memoria, procesoEnEspera);
        }

        if (asignado) {
            cout << "Cargando Proceso ";
            ImprimirItem(procesoEnEspera.getId(), procesoEnEspera.getTamanioProceso(), procesoEnEspera.getTiempoRestante());
            cout << endl;
            colaRR.push_back(procesoEnEspera);
            hayProcesoEnEspera = false;
            MostrarMemoria(memoria);
            cout << endl;
        } else {
            hayProcesoEnEspera = true;
            cout << "Esperando espacio en memoria para Proceso ";
            ImprimirItem(procesoEnEspera.getId(), procesoEnEspera.getTamanioProceso(), procesoEnEspera.getTiempoRestante());
            cout << endl;
        }

        EjecutarRoundRobin(colaRR, memoria);
        BombaMensajes(true);

        cout << endl;
        ciclo++;
        PausaControlada(800);
    }

    cout << "Simulacion detenida por el usuario en el ciclo " << (ciclo - 1) << "." << endl;
    return 0;
}

// ==================== ALGORITMOS DE ASIGNACIÓN ====================

bool AsignarPrimerAjuste(list<Proceso>& memoria, Proceso& p) {
    for (auto it = memoria.begin(); it != memoria.end(); ++it) {
        if (it->getId() == 0 && it->getTamanioProceso() >= p.getTamanioProceso()) {
            int sobrante = it->getTamanioProceso() - p.getTamanioProceso();
            if (sobrante > 0) {
                memoria.insert(next(it), Proceso(sobrante));
            }
            it->asignarDatos(p);
            return true;
        }
    }
    return false;
}

int CalcularBloqueBuddy(int tamanoProceso) {
    int bloque = MIN_SPLIT_BUDDY;
    while (bloque < tamanoProceso) {
        bloque *= 2;
    }
    return bloque;
}

bool AsignarBuddySystem(list<Proceso>& memoria, Proceso& p) {
    int bloqueNecesario = CalcularBloqueBuddy(p.getTamanioProceso());

    auto mejorIt = memoria.end();
    int menorTamDisponible = tamanoMemoriaTotal + 1;

    for (auto it = memoria.begin(); it != memoria.end(); ++it) {
        if (it->getId() == 0 && it->getTamanioBloque() >= bloqueNecesario) {
            if (it->getTamanioBloque() < menorTamDisponible) {
                menorTamDisponible = it->getTamanioBloque();
                mejorIt = it;
                if (menorTamDisponible == bloqueNecesario) {
                    break;
                }
            }
        }
    }

    if (mejorIt == memoria.end()) {
        return false;
    }

    while (mejorIt->getTamanioBloque() > bloqueNecesario && (mejorIt->getTamanioBloque() / 2) >= MIN_SPLIT_BUDDY) {
        int mitad = mejorIt->getTamanioBloque() / 2;
        mejorIt->setTamanioProceso(mitad);
        mejorIt->setTamanioBloque(mitad);
        memoria.insert(next(mejorIt), Proceso(mitad));
    }

    p.setTamanioBloque(bloqueNecesario);
    mejorIt->asignarDatos(p);
    return true;
}

// ==================== ROUND ROBIN Y LIBERACIÓN CONDENSACIÓN ====================

void EjecutarRoundRobin(deque<Proceso>& colaRR, list<Proceso>& memoria) {
    if (colaRR.empty()) {
        hayProcesoEjecutando = false;
        return;
    }

    if (algoritmoActual == BUDDY_SYSTEM) {
        MostrarColaRR(colaRR, "Cola RR (Antes)");
        cout << endl;
    }

    Proceso actual = colaRR.front();
    colaRR.pop_front();

    hayProcesoEjecutando = true;
    execId = actual.getId();
    execTam = actual.getTamanioProceso();
    execQuantumAntes = actual.getTiempoRestante();

    cout << "Procesando ";
    ImprimirItem(actual.getId(), actual.getTamanioProceso(), actual.getTiempoRestante());
    cout << endl;

    if (algoritmoActual == PRIMER_AJUSTE) {
        MostrarColaRR(colaRR, "Cola RR");
        cout << endl;
    }

    if (actual.getTiempoRestante() > quantumSistema) {
        actual.setTiempoRestante(actual.getTiempoRestante() - quantumSistema);
        procesoDescargadoGrafico = false;
        execQuantumDespues = actual.getTiempoRestante();

        colaRR.push_back(actual);

        if (algoritmoActual == BUDDY_SYSTEM) {
            MostrarColaRR(colaRR, "Cola RR (Despues)");
            cout << endl;
        }

        for (auto& bloque : memoria) {
            if (bloque.getId() == actual.getId()) {
                bloque.setTiempoRestante(actual.getTiempoRestante());
                break;
            }
        }
        MostrarMemoria(memoria);
        cout << endl;
    } else {
        actual.setTiempoRestante(0);
        procesoDescargadoGrafico = true;
        execQuantumDespues = 0;

        if (algoritmoActual == BUDDY_SYSTEM) {
            MostrarColaRR(colaRR, "Cola RR (Despues)");
            cout << endl;
        }

        cout << "Descargando proceso ";
        ImprimirItem(actual.getId(), actual.getTamanioProceso(), 0);
        cout << endl;
        LiberarMemoria(memoria, actual.getId());
    }
}

void LiberarMemoria(list<Proceso>& memoria, int idProceso) {
    for (auto it = memoria.begin(); it != memoria.end(); ++it) {
        if (it->getId() == idProceso) {
            int tamLiberado = (algoritmoActual == BUDDY_SYSTEM) ? it->getTamanioBloque() : it->getTamanioProceso();
            it->asignarDatos(Proceso(tamLiberado));

            MostrarMemoria(memoria);
            cout << endl;

            if (algoritmoActual == PRIMER_AJUSTE) {
                bool huboCondensacion = false;

                auto itSig = next(it);
                if (itSig != memoria.end() && itSig->getId() == 0) {
                    it->setTamanioProceso(it->getTamanioProceso() + itSig->getTamanioProceso());
                    it->setTamanioBloque(it->getTamanioProceso());
                    memoria.erase(itSig);
                    huboCondensacion = true;
                }

                if (it != memoria.begin()) {
                    auto itAnt = prev(it);
                    if (itAnt->getId() == 0) {
                        itAnt->setTamanioProceso(itAnt->getTamanioProceso() + it->getTamanioProceso());
                        itAnt->setTamanioBloque(itAnt->getTamanioProceso());
                        memoria.erase(it);
                        huboCondensacion = true;
                    }
                }

                if (huboCondensacion) {
                    cout << "Condensando huecos" << endl;
                    MostrarMemoria(memoria);
                    cout << endl;
                }
            } else {
                bool huboFusion = false;
                bool fusionando = true;

                while (fusionando) {
                    fusionando = false;
                    int offset = 0;
                    for (auto b = memoria.begin(); b != memoria.end(); ++b) {
                        int tamActual = b->getTamanioBloque();
                        auto bSig = next(b);

                        if (bSig != memoria.end() &&
                            b->getId() == 0 && bSig->getId() == 0 &&
                            tamActual == bSig->getTamanioBloque() &&
                            (offset % (2 * tamActual) == 0)) {

                            int nuevoTam = tamActual * 2;
                            b->setTamanioProceso(nuevoTam);
                            b->setTamanioBloque(nuevoTam);
                            memoria.erase(bSig);

                            huboFusion = true;
                            fusionando = true;
                            break;
                        }
                        offset += tamActual;
                    }
                }

                if (huboFusion) {
                    cout << "Fusionando buddies" << endl;
                    MostrarMemoria(memoria);
                    cout << endl;
                }
            }
            return;
        }
    }
}

// ==================== VISUALIZACIÓN ====================

void MostrarMemoria(const list<Proceso>& memoria) {
    int offset = 0;
    int mitadMemoria = tamanoMemoriaTotal / 2;

    for (const auto& bloque : memoria) {
        if (algoritmoActual == BUDDY_SYSTEM) {
            int tamBloque = bloque.getTamanioBloque();
            ImprimirItem(bloque.getId(), tamBloque, (bloque.getId() == 0 ? 0 : bloque.getTiempoRestante()));
            offset += tamBloque;

            if (offset == mitadMemoria) {
                cout << "*";
            }
        } else {
            if (bloque.getId() == 0) {
                ImprimirItem(0, bloque.getTamanioProceso(), 0);
            } else {
                ImprimirItem(bloque.getId(), bloque.getTamanioProceso(), bloque.getTiempoRestante());
            }
        }
    }
}

void MostrarColaRR(const deque<Proceso>& colaRR, const string& etiqueta) {
    cout << etiqueta << ":";
    if (colaRR.empty()) {
        cout << " (Vacia)";
        return;
    }
    for (const auto& p : colaRR) {
        cout << " ";
        ImprimirItem(p.getId(), p.getTamanioProceso(), p.getTiempoRestante());
    }
}

void PausaControlada(int milisegundos) {
    bool pausado = false;
    int transcurrido = 0;
    const int paso = 50;

    while (transcurrido < milisegundos || pausado) {
        BombaMensajes(false);
        if (_kbhit()) {
            char tecla = _getch();
            if (tecla == 27) {
                detenerSimulacion = true;
                return;
            } else if (tecla == 32) {
                pausado = !pausado;
                if (pausado) {
                    cout << "[PAUSA - Presione espacio para continuar o esc para salir]" << endl;
                } else {
                    cout << "[REANUDADO]" << endl;
                }
            }
        }
        Sleep(paso);
        if (!pausado) {
            transcurrido += paso;
        }
    }
}
