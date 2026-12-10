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

bool archivoExiste(const std::string& ruta) {
    std::ifstream f(ruta.c_str());
    return f.good();
}

struct ConfigDificultad {
    std::string nombre;
    std::string archivo_palabras;
    int max_intentos;
    double multiplicador;
    std::vector<std::string> palabras_respaldo;
};

struct RegistroPuntuacion {
    std::string jugador;
    std::string fecha;
    std::string dificultad;
    int puntaje;
    std::string palabra;
    std::string resultado;
};

const std::string ARCHIVO_PUNTUACIONES = "puntuaciones.txt";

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

std::string trim(const std::string& str) {
    size_t inicio = str.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) return "";
    size_t fin = str.find_last_not_of(" \t\r\n");
    return str.substr(inicio, fin - inicio + 1);
}

bool esSoloLetrasAscii(const std::string& s) {
    if (s.empty()) return false;
    for (unsigned char c : s) {
        if (!std::isalpha(c)) return false;
    }
    return true;
}

char normalizarCaracter(unsigned char c) {
    return static_cast<char>(std::tolower(c));
}

std::string fechaActual() {
    std::time_t ahora = std::time(nullptr);
    std::tm* tiempo_local = std::localtime(&ahora);
    char buffer[20];
    if (tiempo_local != nullptr && std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", tiempo_local)) {
        return std::string(buffer);
    }
    return "0000-00-00 00:00";
}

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

    if (palabras.empty()) {
        palabras = config.palabras_respaldo;
    }

    std::uniform_int_distribution<size_t> dist(0, palabras.size() - 1);
    return palabras[dist(rng)];
}

int obtenerIndiceDibujo(int fallos, int max_intentos) {
    int max_idx = static_cast<int>(AHORCADO_ASCII.size()) - 1;
    if (max_intentos <= 1) {
        return (fallos > 0) ? max_idx : 0;
    }
    double progreso = static_cast<double>(fallos) / static_cast<double>(max_intentos);
    int idx = static_cast<int>(std::llround(progreso * static_cast<double>(max_idx)));
    return std::max(0, std::min(idx, max_idx));
}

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

int calcularPuntaje(const std::string& palabra_secreta, int fallos, int max_intentos, double multiplicador) {
    int restantes = std::max(0, max_intentos - fallos);
    double base = static_cast<double>(palabra_secreta.size()) * 100.0 + static_cast<double>(restantes) * 150.0;
    return static_cast<int>(std::llround(base * multiplicador));
}
