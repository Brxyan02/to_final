#pragma once
#include "Partida.hpp"

class Perfil {
    int fichas_ = 0;
    unsigned disponibles_ = 15; // Los primeros cuatro bits corresponden a las cartas iniciales.
    bool saludoExtra_ = false;
    Mazo mazo_{0, 1, 2, 3};
public:
    static constexpr int precioCarta = 15, precioSaludo = 10;
    int fichas() const { return fichas_; }
    bool tieneSaludo() const { return saludoExtra_; }
    bool disponible(int id) const;
    const Mazo& mazo() const { return mazo_; }
    bool equipar(int id, int casilla);
    bool comprar(int id);
    bool comprarSaludo();
    void premiar(Resultado resultado);
    static Perfil cargar(const std::filesystem::path& archivo);
    void guardar(const std::filesystem::path& archivo) const;
};
