#include "Perfil.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

bool Perfil::disponible(int id) const {
    return id >= 0 && id < 6 && (disponibles_ & (1u << id));
}
bool Perfil::equipar(int id, int casilla) {
    if (!disponible(id) || casilla < 0 || casilla >= 4) return false;
    auto anterior = std::find(mazo_.begin(), mazo_.end(), id);
    if (anterior != mazo_.end()) std::swap(*anterior, mazo_[casilla]);
    else mazo_[casilla] = id;
    return true;
}
bool Perfil::comprar(int id) {
    if (id < 0 || id >= 6 || disponible(id) || fichas_ < precioCarta) return false;
    disponibles_ |= 1u << id;
    fichas_ -= precioCarta;
    return true;
}
bool Perfil::comprarSaludo() {
    if (saludoExtra_ || fichas_ < precioSaludo) return false;
    fichas_ -= precioSaludo;
    saludoExtra_ = true;
    return true;
}
void Perfil::premiar(Resultado r) {
    if (r != Resultado::jugando)
        fichas_ = std::min(1000000, fichas_ + (r == Resultado::victoria ? 15 : 5));
}
Perfil Perfil::cargar(const std::filesystem::path& archivo) {
    Perfil p;
    if (!std::filesystem::exists(archivo)) return p;
    std::ifstream entrada(archivo);
    std::string version;
    entrada >> version >> p.fichas_ >> p.disponibles_ >> p.saludoExtra_;
    unsigned usados = 0;
    for (int& id : p.mazo_) {
        if (!(entrada >> id) || !p.disponible(id) || (usados & (1u << id)))
            throw std::runtime_error("Mazo guardado inválido.");
        usados |= 1u << id;
    }
    if (version != "PUENTES1" || p.fichas_ < 0 || p.fichas_ > 1000000 ||
        p.disponibles_ > 63 || (p.disponibles_ & 15) != 15 || !(entrada >> std::ws).eof())
        throw std::runtime_error("Formato de perfil inválido.");
    return p;
}
void Perfil::guardar(const std::filesystem::path& archivo) const {
    auto temporal = archivo;
    temporal += ".tmp";
    {
        std::ofstream salida(temporal);
        salida.exceptions(std::ios::badbit | std::ios::failbit);
        salida << "PUENTES1 " << fichas_ << ' ' << disponibles_ << ' ' << saludoExtra_;
        for (int id : mazo_) salida << ' ' << id;
        salida << '\n';
        salida.close();
    }
    std::filesystem::rename(temporal, archivo);
}
