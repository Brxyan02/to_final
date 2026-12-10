#pragma once
#include "modelo/Perfil.hpp"

enum class Pantalla { menu, mazo, tienda, arena, pausa, resultado };
enum class Accion { jugar, nivel, mazo, tienda, volver, elegir, personaje, saludo, campo, pausa, salir };
struct Entrada {
    Accion accion;
    int opcion = 0;
    double x = 0;
};

class Controlador {
    const Catalogo& cartas_;
    Observador& observador_;
    std::filesystem::path archivo_;
    bool guardarHabilitado_ = true;
    void guardar(const Perfil& actualizado);
    void iniciar();
public:
    Controlador(const Catalogo& cartas, Observador& observador, std::filesystem::path archivo);
    Perfil perfil;
    Pantalla pantalla = Pantalla::menu;
    Dificultad nivel = Dificultad::normal;
    std::unique_ptr<Partida> partida;
    int seleccion = 0;
    bool activo = true;
    std::string aviso, gesto;
    double duracionGesto = 0;
    void recibir(Entrada entrada);
    void actualizar(double dt);
};
