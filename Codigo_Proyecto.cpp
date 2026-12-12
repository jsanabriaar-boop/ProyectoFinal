#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// Comprueba si un archivo existe y puede abrirse para lectura
bool archivoExiste(const std::string& ruta) {
    std::ifstream f(ruta.c_str());
    return f.good();
}

// Parametros de cada nivel de dificultad y palabras de respaldo si falta el archivo
struct ConfigDificultad {
    std::string nombre;
    std::string archivo_palabras;
    int max_intentos;
    double multiplicador;
    std::vector<std::string> palabras_respaldo;
};

// Estructura para representar una partida guardada en el historial
struct RegistroPuntuacion {
    std::string jugador;
    std::string fecha;
    std::string dificultad;
    int puntaje;
    std::string palabra;
    std::string resultado;
};

const std::string ARCHIVO_PUNTUACIONES = "puntuaciones.txt";

// Catalogo de dificultades disponibles
const std::vector<ConfigDificultad> DIFICULTADES = {
    {
        "Facil",
        "palabras_facil.txt",
        7,
        1.0,
        {"sol", "casa", "gato", "mesa", "libro", "arbol", "agua"}
    },
    {
        "Medio",
        "palabras_medio.txt",
        6,
        1.5,
        {"computadora", "biblioteca", "montana", "aventura", "algoritmo"}
    },
    {
        "Dificil",
        "palabras_dificil.txt",
        5,
        2.5,
        {"criptografia", "idiosincrasia", "paralelepipedo", "otorrinolaringologo"}
    }
};

// Estados visuales del muneco del ahorcado (del inicio hasta el estado final)
const std::vector<std::string> AHORCADO_ASCII = {
    R"(
      +---+
      |   |
          |
          |
          |
          |
    =========
    )",
    R"(
      +---+
      |   |
      O   |
          |
          |
          |
    =========
    )",
    R"(
      +---+
      |   |
      O   |
      |   |
          |
          |
    =========
    )",
    R"(
      +---+
      |   |
      O   |
     /|   |
          |
          |
    =========
    )",
    R"(
      +---+
      |   |
      O   |
     /|\  |
          |
          |
    =========
    )",
    R"(
      +---+
      |   |
      O   |
     /|\  |
     /    |
          |
    =========
    )",
    R"(
      +---+
      |   |
      O   |
     /|\  |
     / \  |
          |
    =========
    )",
    R"(
      +---+
      |   |
     [X]  |
     /|\  |
     / \  |
          |
    =========
    )"
};

// Elimina espacios y saltos de linea al inicio y al final de una cadena
std::string trim(const std::string& str) {
    size_t inicio = str.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) return "";
    size_t fin = str.find_last_not_of(" \t\r\n");
    return str.substr(inicio, fin - inicio + 1);
}

// Verifica que la cadena no este vacia y contenga solo letras ASCII
bool esSoloLetrasAscii(const std::string& s) {
    if (s.empty()) return false;
    for (unsigned char c : s) {
        if (!std::isalpha(c)) return false;
    }
    return true;
}

// Convierte un caracter a minuscula para comparar letras sin importar mayusculas
char normalizarCaracter(unsigned char c) {
    return static_cast<char>(std::tolower(c));
}

// Obtiene la fecha y hora local formateada como "YYYY-MM-DD HH:MM"
std::string fechaActual() {
    std::time_t ahora = std::time(nullptr);
    std::tm* tiempo_local = std::localtime(&ahora);
    char buffer[20];
    if (tiempo_local != nullptr && std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", tiempo_local)) {
        return std::string(buffer);
    }
    return "0000-00-00 00:00";
}

// Crea el archivo de palabras si no existe, lee palabras validas y selecciona una al azar
std::string cargarPalabraAleatoria(const ConfigDificultad& config, std::mt19937& rng) {
    if (!archivoExiste(config.archivo_palabras)) {
        std::ofstream out(config.archivo_palabras.c_str());
        for (const auto& palabra : config.palabras_respaldo) {
            out << palabra << "\n";
        }
    }

    std::vector<std::string> palabras;
    std::ifstream in(config.archivo_palabras.c_str());
    std::string linea;
    while (std::getline(in, linea)) {
        std::string limpia = trim(linea);
        if (esSoloLetrasAscii(limpia)) {
            palabras.push_back(limpia);
        }
    }

    // Usa las palabras por defecto si el archivo esta vacio o sin entradas validas
    if (palabras.empty()) {
        palabras = config.palabras_respaldo;
    }

    std::uniform_int_distribution<size_t> dist(0, palabras.size() - 1);
    return palabras[dist(rng)];
}

// Mapea proporcionalmente el numero de fallos al indice del dibujo ASCII
int obtenerIndiceDibujo(int fallos, int max_intentos) {
    int max_idx = static_cast<int>(AHORCADO_ASCII.size()) - 1;
    if (max_intentos <= 1) {
        return (fallos > 0) ? max_idx : 0;
    }
    double progreso = static_cast<double>(fallos) / static_cast<double>(max_intentos);
    int idx = static_cast<int>(std::llround(progreso * static_cast<double>(max_idx)));
    return std::max(0, std::min(idx, max_idx));
}

// Dibuja en consola el estado actual de la partida: intentos, muneco, palabra y fallos
void mostrarTablero(
    const std::string& palabra_secreta,
    const std::set<char>& letras_adivinadas,
    const std::vector<char>& fallos_historial,
    int max_intentos,
    const std::string& dificultad_nombre
) {
    int fallos = static_cast<int>(fallos_historial.size());
    int restantes = std::max(0, max_intentos - fallos);
    int idx_dibujo = obtenerIndiceDibujo(fallos, max_intentos);

    std::cout << "\n=============================================\n";
    std::cout << " Dificultad: " << dificultad_nombre
              << " | Intentos restantes: " << restantes << "/" << max_intentos << "\n";
    std::cout << "=============================================\n";
    std::cout << AHORCADO_ASCII[idx_dibujo] << "\n";

    // Revela solo las letras ya acertadas y muestra '_' en las pendientes
    std::cout << " Palabra: ";
    for (char c : palabra_secreta) {
        char norm = normalizarCaracter(static_cast<unsigned char>(c));
        if (letras_adivinadas.count(norm)) {
            std::cout << c << ' ';
        } else {
            std::cout << "_ ";
        }
    }
    std::cout << "\n";

    std::cout << " Fallos:  ";
    if (fallos_historial.empty()) {
        std::cout << "Ninguno";
    } else {
        for (size_t i = 0; i < fallos_historial.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << fallos_historial[i];
        }
    }
    std::cout << "\n---------------------------------------------\n";
}

// Calcula el puntaje final segun longitud de palabra, intentos restantes y multiplicador
int calcularPuntaje(const std::string& palabra_secreta, int fallos, int max_intentos, double multiplicador) {
    int restantes = std::max(0, max_intentos - fallos);
    double base = static_cast<double>(palabra_secreta.size()) * 100.0 + static_cast<double>(restantes) * 150.0;
    return static_cast<int>(std::llround(base * multiplicador));
}

// Agrega una linea con el resultado de la partida al archivo de puntuaciones
void guardarPuntuacion(
    const std::string& jugador,
    const std::string& dificultad,
    int puntaje,
    const std::string& palabra,
    bool gano
) {
    std::string nombre_limpio = trim(jugador);
    if (nombre_limpio.empty()) nombre_limpio = "Anonimo";
    // Reemplaza '|' para no romper el formato delimitado por tuberias del archivo
    std::replace(nombre_limpio.begin(), nombre_limpio.end(), '|', '/');

    std::ofstream out(ARCHIVO_PUNTUACIONES.c_str(), std::ios::app);
    if (out.is_open()) {
        out << nombre_limpio << "|"
            << fechaActual() << "|"
            << dificultad << "|"
            << puntaje << "|"
            << palabra << "|"
            << (gano ? "Victoria" : "Derrota") << "\n";
    }
}

// Lee el historial de puntuaciones, lo ordena de mayor a menor y muestra el top 15
void consultarPuntuaciones() {
    std::cout << "\n--- TABLA DE PUNTUACIONES ---\n";
    if (!archivoExiste(ARCHIVO_PUNTUACIONES)) {
        std::cout << "Aun no hay puntuaciones registradas.\n";
        return;
    }

    std::ifstream in(ARCHIVO_PUNTUACIONES.c_str());
    std::vector<RegistroPuntuacion> registros;
    std::string linea;

    while (std::getline(in, linea)) {
        if (trim(linea).empty()) continue;
        std::stringstream ss(linea);
        std::string puntaje_str;
        RegistroPuntuacion reg;

        if (!std::getline(ss, reg.jugador, '|')) continue;
        if (!std::getline(ss, reg.fecha, '|')) continue;
        if (!std::getline(ss, reg.dificultad, '|')) continue;
        if (!std::getline(ss, puntaje_str, '|')) continue;
        if (!std::getline(ss, reg.palabra, '|')) continue;
        if (!std::getline(ss, reg.resultado, '|')) continue;

        try {
            reg.puntaje = std::stoi(trim(puntaje_str));
            registros.push_back(reg);
        } catch (...) {
            // Ignora lineas corruptas o con puntaje no numerico
            continue;
        }
    }

    if (registros.empty()) {
        std::cout << "Aun no hay puntuaciones registradas.\n";
        return;
    }

    std::sort(registros.begin(), registros.end(), [](const RegistroPuntuacion& a, const RegistroPuntuacion& b) {
        return a.puntaje > b.puntaje;
    });

    size_t limite = std::min<size_t>(registros.size(), 15);
    for (size_t i = 0; i < limite; ++i) {
        const auto& r = registros[i];
        std::cout << std::setw(2) << (i + 1) << ". "
                  << std::left << std::setw(15) << r.jugador.substr(0, 15) << " | "
                  << std::right << std::setw(5) << r.puntaje << " pts | "
                  << std::left << std::setw(7) << r.dificultad << " | "
                  << std::setw(8) << r.resultado << " | "
                  << r.fecha << "\n";
    }
}

// Muestra el menu de dificultad y devuelve el indice en DIFICULTADES (o -1 para volver)
int seleccionarDificultad() {
    while (true) {
        std::cout << "\nSelecciona la dificultad:\n";
        std::cout << "  1. Facil   (7 intentos, x1.0)\n";
        std::cout << "  2. Medio   (6 intentos, x1.5)\n";
        std::cout << "  3. Dificil (5 intentos, x2.5)\n";
        std::cout << "  0. Volver\n";
        std::cout << "Opcion: ";

        std::string entrada;
        std::getline(std::cin, entrada);
        entrada = trim(entrada);

        if (entrada == "0") return -1;
        if (entrada == "1") return 0;
        if (entrada == "2") return 1;
        if (entrada == "3") return 2;

        std::cout << "Entrada no valida. Elige 1, 2, 3 o 0.\n";
    }
}

// Ejecuta el bucle principal de una partida completa del ahorcado
void jugarPartida(const ConfigDificultad& config, std::mt19937& rng) {
    std::string palabra_secreta = cargarPalabraAleatoria(config, rng);

    // Conjunto de letras unicas que componen la palabra secreta
    std::set<char> letras_objetivo;
    for (char c : palabra_secreta) {
        letras_objetivo.insert(normalizarCaracter(static_cast<unsigned char>(c)));
    }

    std::set<char> letras_adivinadas;
    std::vector<char> fallos_historial;
    int max_intentos = config.max_intentos;

    while (true) {
        mostrarTablero(palabra_secreta, letras_adivinadas, fallos_historial, max_intentos, config.nombre);

        // Comprueba si ya se adivinaron todas las letras objetivo
        bool gano = true;
        for (char objetivo : letras_objetivo) {
            if (!letras_adivinadas.count(objetivo)) {
                gano = false;
                break;
            }
        }

        if (gano) {
            int fallos = static_cast<int>(fallos_historial.size());
            int puntaje = calcularPuntaje(palabra_secreta, fallos, max_intentos, config.multiplicador);
            std::cout << "\nFelicidades! Adivinaste '" << palabra_secreta << "'.\n";
            std::cout << "Puntuacion obtenida: " << puntaje << " puntos.\n";
            std::cout << "Ingresa tu nombre para guardar el record: ";

            std::string nombre;
            std::getline(std::cin, nombre);
            guardarPuntuacion(nombre, config.nombre, puntaje, palabra_secreta, true);
            break;
        }

        // Comprueba si se agotaron los intentos permitidos
        if (static_cast<int>(fallos_historial.size()) >= max_intentos) {
            std::cout << "\nTe quedaste sin intentos! La palabra era: '" << palabra_secreta << "'.\n";
            guardarPuntuacion("Jugador", config.nombre, 0, palabra_secreta, false);
            break;
        }

        std::cout << "Ingresa una letra: ";
        std::string entrada;
        std::getline(std::cin, entrada);
        entrada = trim(entrada);

        // Valida que la entrada sea exactamente una letra alfabetica
        if (entrada.size() != 1 || !std::isalpha(static_cast<unsigned char>(entrada[0]))) {
            std::cout << "Por favor, ingresa una unica letra valida.\n";
            continue;
        }

        char letra_norm = normalizarCaracter(static_cast<unsigned char>(entrada[0]));
        bool ya_usada = letras_adivinadas.count(letra_norm) ||
                        (std::find(fallos_historial.begin(), fallos_historial.end(), letra_norm) != fallos_historial.end());

        if (ya_usada) {
            std::cout << "Ya intentaste con la letra '" << letra_norm << "'.\n";
            continue;
        }

        // Registra la letra como acierto o como fallo
        if (letras_objetivo.count(letra_norm)) {
            letras_adivinadas.insert(letra_norm);
        } else {
            fallos_historial.push_back(letra_norm);
        }
    }
}

// Punto de entrada: inicializa el generador aleatorio y controla el menu principal
int main() {
    std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));

    while (true) {
        std::cout << "\n=== JUEGO DEL AHORCADO (C++) ===\n";
        std::cout << "1. Nueva partida\n";
        std::cout << "2. Ver puntuaciones\n";
        std::cout << "3. Salir\n";
        std::cout << "Selecciona una opcion: ";

        std::string opcion;
        std::getline(std::cin, opcion);
        opcion = trim(opcion);

        if (opcion == "1") {
            int idx_dif = seleccionarDificultad();
            if (idx_dif >= 0) {
                jugarPartida(DIFICULTADES[static_cast<size_t>(idx_dif)], rng);
            }
        } else if (opcion == "2") {
            consultarPuntuaciones();
        } else if (opcion == "3") {
            std::cout << "Hasta pronto!\n";
            break;
        } else {
            std::cout << "Opcion no valida.\n";
        }
    }

    return 0;
}
