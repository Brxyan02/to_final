#include "controlador/Controlador.hpp"
#include <chrono>
#include <fstream>
#include <functional>
#include <future>
#include <iostream>
#include <stdexcept>

namespace {
void exigir(bool condicion, const char* mensaje) {
    if (!condicion) throw std::runtime_error(mensaje);
}
struct Contador : Observador {
    int despliegues = 0, finales = 0;
    void alOcurrir(Evento e) override {
        if (e == Evento::despliegue) ++despliegues;
        if (e == Evento::fin) ++finales;
    }
};
void probarReglas(const Catalogo& cartas) {
    Contador eventos;
    Partida p(cartas, {0, 1, 2, 3}, Dificultad::inicial, &eventos);
    for (Bando b : {Bando::equipo, Bando::rival}) {
        double x = b == Bando::equipo ? 40 : 60;
        exigir(!p.desplegar({b, 0, {0, 100 - x}}), "Despliegue en territorio rival");
        exigir(!p.desplegar({b, 4, {0, x}}), "Casilla inexistente");
        exigir(!p.desplegar({b, 0, {2, x}}), "Carril inexistente");
        exigir(p.desplegar({b, 0, {0, x}}), "Despliegue válido");
        exigir(!p.desplegar({b, 0, {0, x}}), "Energía insuficiente");
        exigir(p.jugador(b).energia == 6 - cartas[0].coste, "Cobro duplicado");
    }
    exigir(eventos.despliegues == 2 && p.tropas().size() == 2, "Notificaciones de despliegue");
}
void probarObservadores(const Catalogo& cartas) {
    Contador contador;
    // Covarianza en la salida: quien pide un Observador puede recibir un Contador.
    std::function<std::unique_ptr<Observador>()> crear = [] { return std::make_unique<Contador>(); };
    auto segundo = crear();
    Partida p(cartas, {0, 1, 2, 3}, Dificultad::inicial);
    // Contravarianza en la entrada: quien acepta todo Observador acepta un Contador.
    std::function<void(Contador&)> inscribir = [&p](Observador& o) { p.observar(o); };
    inscribir(contador);
    p.observar(*segundo);
    p.observar(contador);
    p.desplegar({Bando::equipo, 0, {0, 40}});
    exigir(contador.despliegues == 1, "No duplicar suscripciones");
    exigir(dynamic_cast<const Contador&>(*segundo).despliegues == 1, "Notificar a ambos observadores");
}
void probarFinales(Catalogo cartas) {
    for (auto& c : cartas) c.velocidad = 0.01; // No llegarán a las torres durante la prueba.
    Partida empate(cartas, {0, 1, 2, 3}, Dificultad::inicial);
    for (int i = 0; i < 3650; ++i) empate.avanzar(1.0 / 30);
    exigir(empate.prorroga() && empate.resultado() == Resultado::jugando, "Entrar en prórroga");
    for (int i = 0; i < 900; ++i) empate.avanzar(1.0 / 30);
    exigir(empate.resultado() == Resultado::empate, "Empate al agotarse la prórroga");
    cartas[5].ataque = 300;
    cartas[5].velocidad = 100;
    Partida victoria(cartas, {5, 1, 2, 3}, Dificultad::normal);
    victoria.encolar({Bando::equipo, 0, {0, 46}});
    for (int i = 0; i < 150; ++i) victoria.avanzar(1.0 / 30);
    exigir(victoria.resultado() == Resultado::victoria, "Victoria al derribar el núcleo");
}
// Objeto función: simula una partida completa sin crear ventanas ni compartir estado mutable.
struct Simular {
    Resultado operator()(const Catalogo& cartas, Dificultad d) const {
        Partida p(cartas, {0, 1, 2, 3}, d);
        for (int i = 0; i < 4600; ++i) p.avanzar(1.0 / 30);
        return p.resultado();
    }
};
void probarFlujo(const Catalogo& cartas, const std::filesystem::path& ruta) {
    Contador eventos;
    Controlador c(cartas, eventos, ruta);
    c.recibir({Accion::jugar});
    c.recibir({Accion::campo, 0, 30});
    c.actualizar(0.05);
    exigir(c.partida->tropas().size() == 1, "El controlador debe enviar la orden");
    c.recibir({Accion::pausa});
    double tiempo = c.partida->tiempo();
    c.actualizar(1);
    exigir(c.partida->tiempo() == tiempo, "Pausa");
    c.recibir({Accion::pausa});
    for (int i = 0; i < 4600; ++i) c.actualizar(1.0 / 30);
    exigir(c.pantalla == Pantalla::resultado && eventos.finales == 1, "Resultado único");
    exigir(Perfil::cargar(ruta).fichas() == c.perfil.fichas() && c.perfil.fichas() > 0, "Premio persistente");
    c.recibir({Accion::jugar});
    exigir(c.partida->tropas().empty() && c.partida->tiempo() == 120, "Revancha limpia");

    Perfil p;
    exigir(!p.comprar(4) && !p.equipar(4, 0), "Compra sin fondos o personaje bloqueado");
    p.premiar(Resultado::victoria);
    exigir(p.comprar(4) && p.fichas() == 0 && !p.comprar(4), "Compra única");
    exigir(p.equipar(4, 1) && p.equipar(4, 2) && p.mazo()[1] == 2, "Intercambio de cartas");
    p.premiar(Resultado::victoria);
    exigir(p.comprarSaludo() && !p.comprarSaludo(), "Compra de saludo");
    p.guardar(ruta);
    auto leido = Perfil::cargar(ruta);
    exigir(leido.tieneSaludo() && leido.disponible(4) && leido.mazo() == p.mazo(), "Recarga de perfil");
    std::ofstream(ruta) << "incompleto";
    Controlador temporal(cartas, eventos, ruta);
    exigir(!temporal.aviso.empty(), "Informar perfil ilegible");
    temporal.recibir({Accion::mazo});
    temporal.recibir({Accion::personaje, 2});
    std::string contenido;
    std::ifstream(ruta) >> contenido;
    exigir(contenido == "incompleto", "Conservar perfil ilegible");
}
}
int main(int argc, char** argv) {
    if (argc != 2) return 1;
    auto ruta = std::filesystem::temp_directory_path() /
        ("prueba-puentes-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        auto cartas = leerCatalogo(argv[1]);
        // Valores de prueba estables: el equipo puede rediseñar todos los personajes.
        for (auto& c : cartas) {
            c.vida = 100;
            c.coste = 4;
            c.ataque = 16;
            c.alcance = 5;
            c.velocidad = 10;
        }
        probarReglas(cartas);
        probarObservadores(cartas);
        probarFinales(cartas);
        probarFlujo(cartas, ruta);
        auto inicial = std::async(std::launch::async, Simular{}, std::cref(cartas), Dificultad::inicial);
        auto dificil = std::async(std::launch::async, Simular{}, std::cref(cartas), Dificultad::dificil);
        exigir(inicial.get() == Resultado::derrota && dificil.get() == Resultado::derrota,
               "El bot debe cerrar una partida sin defensa");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        std::filesystem::remove(ruta);
        return 1;
    }
    std::filesystem::remove(ruta);
    std::cout << "Reglas, pantallas, simulación y persistencia verificadas.\n";
}
