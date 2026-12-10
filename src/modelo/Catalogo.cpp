#include "Partida.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

Catalogo leerCatalogo(const std::filesystem::path& archivo) {
    std::ifstream entrada(archivo);
    if (!entrada) throw std::runtime_error("No se pudo abrir " + archivo.string());
    Catalogo catalogo{};
    std::array<bool, 6> vistos{};
    std::string linea;
    int numero = 0;
    while (std::getline(entrada, linea)) {
        ++numero;
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        if (linea.empty() || linea.front() == '#') continue;
        std::replace(linea.begin(), linea.end(), '|', '\t');
        std::istringstream fila(linea);
        int id = -1;
        Carta c{};
        std::string estilo, color;
        fila >> id;
        char tab = 0;
        fila.get(tab);
        std::getline(fila, c.nombre, '\t');
        fila >> c.coste >> c.vida >> c.ataque >> c.velocidad >> c.alcance >> estilo >> color >> c.imagen;
        if (!fila || tab != '\t' || id < 0 || id >= 6 || vistos[id] || c.nombre.empty() ||
            c.coste < 1 || c.coste > 10 || c.vida < 1 || c.vida > 10000 || c.ataque < 1 || c.ataque > 10000 ||
            !(c.velocidad > 0 && c.velocidad <= 100 && c.alcance > 0 && c.alcance < 50) ||
            (estilo != "contacto" && estilo != "distancia") || color.size() != 6 ||
            color.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos ||
            std::filesystem::path(c.imagen).filename() != c.imagen || !(fila >> std::ws).eof())
            throw std::runtime_error("Personaje inválido en la línea " + std::to_string(numero));
        c.color = std::stoul(color, nullptr, 16);
        c.estilo = estilo == "contacto" ? Estilo::contacto : Estilo::distancia;
        catalogo[id] = c;
        vistos[id] = true;
    }
    if (std::count(vistos.begin(), vistos.end(), true) != 6)
        throw std::runtime_error("Se esperan seis personajes con IDs del 0 al 5.");
    return catalogo;
}
