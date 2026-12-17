[readme_del_simulador_de_memoria_y_planificaci_n_cpu.md](https://github.com/user-attachments/files/36478265/readme_del_simulador_de_memoria_y_planificaci_n_cpu.md)
# Simulador de Memoria y Planificación CPU (Round Robin)

Simulador visual interactivo desarrollado en **C++** y **SFML** para la materia de **Sistemas Operativos**. Permite observar en tiempo real cómo el sistema operativo asigna y libera bloques de memoria utilizando **Primer Ajuste** o **Buddy System**, mientras planifica la ejecución de procesos en el CPU con **Round Robin**.

---

## Características Principales

* **Algoritmos de Asignación de Memoria:**
  * **Primer Ajuste (First Fit):** Asigna el proceso al primer hueco libre donde quepa y divide el espacio sobrante. Al liberar procesos, condensa automáticamente los huecos libres contiguos.
  * **Buddy System:** Asigna bloques en potencias de 2 con un **split mínimo de 32 KB**. Al liberar procesos, verifica la alineación (`offset % (tam * 2) == 0`) y fusiona bloques hermanos (*buddies*) en cadena.
* **Planificación de CPU (Round Robin):**
  * Gestión de cola de listos (`colaRR`) en formato FIFO con desplazamiento (*scroll*) interactivo.
  * Expulsión automática por *quantum* del sistema y reingreso al final de la cola mientras el proceso no haya terminado.
* **Interfaz Gráfica y Visualización en Vivo:**
  * Configuración previa desde el menú (algoritmo, tamaño de memoria: `1 MB`, `4 MB` u `8 MB`, *quantum* del sistema, tamaño máximo de proceso y cuanto máximo por proceso).
  * **Formato estándar** `[Id, tamaño, cuanto]` tanto en la cola como en el CPU y en el mapa de memoria (los huecos libres se muestran con `Id = 0`).
  * **Mapa de memoria interactivo:** Tooltip dinámico al pasar el cursor sobre cualquier bloque, representación visual de mitades en Buddy System (con mitad derecha achurada) y código de colores por tamaño de bloque.
  * **Aviso visual de fusión:** Banner temporal que notifica cuando dos bloques libres se unen (ya sea por compactación en Primer Ajuste o fusión en Buddy System).
  * **Indicadores en tiempo real:** Gráfica de anillo con porcentaje de ocupación de RAM, KB ocupados/libres, procesos atendidos, en cola y cantidad de huecos.
  * **Pantalla de resumen final:** Muestra el algoritmo utilizado, total de procesos terminados vs. creados y el promedio de ocupación de memoria.

---

## Estructura del Proyecto

```text
├── main.cpp         # Lógica principal, algoritmos de memoria, Round Robin e interfaz SFML
├── proceso_2.hpp    # Clase Proceso (atributos, constructores, getters/setters y operador <<)
└── README.md        # Documentación del proyecto
```

---

## Requisitos Previos

* Compilador de C++ con soporte para **C++17** (`g++` o `clang++`).
* Librería **SFML 3.x** instalada en el sistema.
  * En macOS con Homebrew:
    ```bash
    brew install sfml
    ```

---

## Compilación y Ejecución

### macOS (Homebrew)
```bash
g++ -std=c++17 main.cpp -o simulador -I/opt/homebrew/include -L/opt/homebrew/lib -lsfml-graphics -lsfml-window -lsfml-system
./simulador
```

> **Nota sobre la fuente:** El programa carga `/System/Library/Fonts/Supplemental/Arial.ttf`. Si lo compilas en Windows o Linux, ajusta esa ruta en `main()` a una fuente `.ttf` disponible en tu sistema.

---

## Controles

| Pantalla | Control / Tecla | Acción |
| :--- | :--- | :--- |
| **Bienvenida** | `ENTER` | Ir al menú de configuración |
| **Menú** | Clic en botones / cajas | Seleccionar algoritmo, memoria y escribir parámetros |
| **Menú** | `ENTER` / Botón *Iniciar* | Validar parámetros e iniciar la simulación |
| **Simulación** | `-` / `+` | Disminuir o aumentar la velocidad de los ticks |
| **Simulación** | *Iniciar* / *Pausar* | Reanudar o pausar la ejecución |
| **Simulación** | `▲` / `▼` o rueda del mouse | Desplazarse por la cola de Round Robin |
| **Simulación** | `M` / Botón *Menú* | Reiniciar y volver al menú de configuración |
| **Simulación** | `ESC` / Botón *Terminar* | Ir a la pantalla de resumen estadístico |
| **Resumen** | `M` / `ENTER` | Volver al menú o salir del programa |

---

## Ejemplo de Funcionamiento

1. En el menú, selecciona **Buddy System** (o **Primer Ajuste**), elige **4 MB (4096 KB)** e ingresa valores mayores a 0 en los tres campos (por ejemplo: Quantum = `5`, Tamaño máx. = `256`, Cuanto máx. = `8`).
2. Al iniciar, se observa cómo llegan procesos aleatorios, reservan su bloque en RAM y se forman en la **Cola RR**.
3. El proceso al frente sube al **CPU**; en cada tick se descuenta `1` a su cuanto restante y se refleja en vivo en su bloque de memoria.
4. Si su cuanto llega a `0`, se libera su espacio y, si su vecino es elegible para compactación/fusión, aparece el aviso superior en el mapa de memoria. Si agota el quantum sin terminar, regresa al final de la **Cola RR** conservando su espacio en memoria.
