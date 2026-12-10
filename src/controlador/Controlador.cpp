#include "Controlador.hpp"
#include <algorithm>

Controlador::Controlador(const Catalogo& cartas, Observador& observador, std::filesystem::path archivo)
    : cartas_(cartas), observador_(observador), archivo_(std::move(archivo)) {
    try {
        perfil = Perfil::cargar(archivo_);
    } catch (const std::exception&) {
        aviso = "Perfil ilegible: sesión temporal. Se conserva el archivo anterior.";
        guardarHabilitado_ = false;
    }
}
void Controlador::guardar(const Perfil& actualizado) {
    if (guardarHabilitado_) {
        try {
            actualizado.guardar(archivo_);
        } catch (const std::exception&) {
            aviso = "No se pudo guardar. El progreso sigue disponible en esta sesión.";
        }
    }
    perfil = actualizado;
}
void Controlador::iniciar() {
    partida = std::make_unique<Partida>(cartas_, perfil.mazo(), nivel, &observador_);
    pantalla = Pantalla::arena;
    seleccion = 0;
    aviso = "Elige una carta y haz clic en la zona azul de un carril.";
    duracionGesto = 0;
}
void Controlador::recibir(Entrada e) {
    Perfil cambio = perfil;
    switch (e.accion) {
    case Accion::jugar:
        iniciar();
        break;
    case Accion::nivel:
        nivel = static_cast<Dificultad>((static_cast<int>(nivel) + 1) % 3);
        break;
    case Accion::mazo:
        pantalla = Pantalla::mazo;
        seleccion = 0;
        aviso = "Elige una casilla y luego el personaje que quieres equipar.";
        break;
    case Accion::tienda:
        pantalla = Pantalla::tienda;
        aviso = "Victoria: 15 fichas. Derrota o empate: 5 fichas.";
        break;
    case Accion::volver:
        partida.reset();
        pantalla = Pantalla::menu;
        aviso.clear();
        break;
    case Accion::elegir:
        if (e.opcion >= 0 && e.opcion < 4) seleccion = e.opcion;
        break;
    case Accion::personaje:
        if (pantalla == Pantalla::mazo) {
            if (cambio.equipar(e.opcion, seleccion)) {
                aviso = "Mazo actualizado.";
                guardar(cambio);
            } else aviso = "Primero desbloquea este personaje en la tienda.";
        } else if (pantalla == Pantalla::tienda) {
            if (cambio.comprar(e.opcion)) {
                aviso = "Personaje desbloqueado. Puedes equiparlo en Mazo.";
                guardar(cambio);
            } else aviso = "Ya lo tienes o te faltan fichas.";
        }
        break;
    case Accion::saludo:
        if (pantalla == Pantalla::tienda) {
            if (cambio.comprarSaludo()) {
                aviso = "Nuevo saludo desbloqueado.";
                guardar(cambio);
            } else aviso = "Ya lo tienes o te faltan fichas.";
        } else if (pantalla == Pantalla::arena) {
            gesto = perfil.tieneSaludo() ? "¡Choque de puños!" : "¡Buena partida!";
            duracionGesto = 2;
        }
        break;
    case Accion::campo:
        if (pantalla == Pantalla::arena) {
            Desplegar orden{Bando::equipo, seleccion, {e.opcion, e.x}};
            if (partida->puedeDesplegar(orden)) {
                partida->encolar(orden);
                aviso = "Orden enviada.";
            } else aviso = "Revisa tu energía y despliega dentro de la franja azul.";
        }
        break;
    case Accion::pausa:
        if (pantalla == Pantalla::arena) pantalla = Pantalla::pausa;
        else if (pantalla == Pantalla::pausa) pantalla = Pantalla::arena;
        break;
    case Accion::salir:
        activo = false;
        break;
    }
}
void Controlador::actualizar(double dt) {
    if (pantalla != Pantalla::arena) return;
    partida->avanzar(dt);
    duracionGesto = std::max(0.0, duracionGesto - dt);
    if (partida->resultado() == Resultado::jugando) return;
    pantalla = Pantalla::resultado;
    Perfil cambio = perfil;
    cambio.premiar(partida->resultado());
    aviso = partida->resultado() == Resultado::victoria ? "+15 fichas" : "+5 fichas";
    guardar(cambio);
}
