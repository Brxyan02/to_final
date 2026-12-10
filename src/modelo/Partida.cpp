#include "Partida.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
int indice(Bando lado) { return lado == Bando::equipo ? 0 : 1; }
Bando contrario(Bando lado) { return lado == Bando::equipo ? Bando::rival : Bando::equipo; }

class Guardia final : public Tropa {
public:
    using Tropa::Tropa;
    void atacar(Tropa& objetivo, int fuerza) const override { objetivo.recibir(fuerza); }
};

class Tirador final : public Tropa {
public:
    using Tropa::Tropa;
    void atacar(Tropa& objetivo, int fuerza) const override {
        // Si el oponente llega al cuerpo a cuerpo, pierde la ventaja del disparo.
        bool acorralado = std::abs(posicion.x() - objetivo.posicion.x()) < 5;
        objetivo.recibir(acorralado ? std::max(1, fuerza / 2) : fuerza);
    }
};

std::unique_ptr<Tropa> crearTropa(const Carta& carta, int id, Bando lado, Posicion pos) {
    if (carta.estilo == Estilo::distancia)
        return std::make_unique<Tirador>(id, lado, pos, carta.vida);
    return std::make_unique<Guardia>(id, lado, pos, carta.vida);
}

class AlternarCarriles final : public Estrategia {
public:
    std::optional<Desplegar> decidir(const Partida& p, int turno) const override {
        Desplegar orden{Bando::rival, turno % 4, {turno % 2, 75}};
        if (p.puedeDesplegar(orden)) return orden;
        return std::nullopt;
    }
};

class DefenderCarril final : public Estrategia {
public:
    std::optional<Desplegar> decidir(const Partida& p, int turno) const override {
        int carril = turno % 2;
        double peligro = 40;
        for (const auto& tropa : p.tropas()) {
            if (tropa->bando == Bando::equipo && tropa->posicion.x() > peligro) {
                peligro = tropa->posicion.x();
                carril = tropa->posicion.carril();
            }
        }
        for (int i = 0; i < 4; ++i) {
            Desplegar orden{Bando::rival, (turno + i) % 4, {carril, 68}};
            if (p.puedeDesplegar(orden)) return orden;
        }
        return std::nullopt;
    }
};
}

Tropa::Tropa(int id, Bando lado, Posicion lugar, int vida)
    : vida_(vida), carta(id), bando(lado), posicion(lugar) {}
void Tropa::recibir(int dano) { vida_ = std::max(0, vida_ - dano); }
void Tropa::esperar(double segundos) { recarga_ = std::max(0.0, recarga_ - segundos); }
bool Tropa::iniciarAtaque() {
    if (recarga_ > 0) return false;
    recarga_ = 1;
    return true;
}

bool Desplegar::ejecutar(Partida& partida) const { return partida.desplegar(*this); }

Partida::Partida(const Catalogo& cartas, Mazo mazo, Dificultad nivel, Observador* observador)
    : cartas_(cartas), jugadores_{Jugador{mazo}, Jugador{{0, 1, 2, 3}}},
      intervaloBot_(nivel == Dificultad::dificil ? 1.8 : 3.5) {
    if (observador) observar(*observador);
    if (nivel == Dificultad::inicial) estrategia_ = std::make_unique<AlternarCarriles>();
    else estrategia_ = std::make_unique<DefenderCarril>();
}
const Jugador& Partida::jugador(Bando lado) const { return jugadores_[indice(lado)]; }
void Partida::observar(Observador& observador) {
    if (std::find(observadores_.begin(), observadores_.end(), &observador) == observadores_.end())
        observadores_.push_back(&observador);
}
void Partida::avisar(Evento evento) const {
    for (auto* observador : observadores_) observador->alOcurrir(evento);
}
bool Partida::puedeDesplegar(const Desplegar& o) const {
    if (resultado_ != Resultado::jugando || o.casilla < 0 || o.casilla >= 4 ||
        o.destino.carril() < 0 || o.destino.carril() > 1) return false;
    double x = o.destino.x();
    bool zona = o.bando == Bando::equipo ? x >= 10 && x <= 46 : x >= 54 && x <= 90;
    const auto& j = jugador(o.bando);
    return zona && j.energia >= cartas_.at(j.mazo[o.casilla]).coste;
}
bool Partida::desplegar(const Desplegar& o) {
    if (!puedeDesplegar(o)) return false;
    auto& j = jugadores_[indice(o.bando)];
    int id = j.mazo[o.casilla];
    tropas_.push_back(crearTropa(cartas_[id], id, o.bando, o.destino));
    j.energia -= cartas_[id].coste;
    avisar(Evento::despliegue);
    return true;
}
void Partida::terminar(Resultado resultado) {
    resultado_ = resultado;
    avisar(Evento::fin);
}
void Partida::mover(Tropa& tropa, double dt) {
    tropa.esperar(dt);
    const Carta& carta = cartas_[tropa.carta];
    int carril = tropa.posicion.carril();
    Tropa* objetivo = nullptr;
    double mejor = std::numeric_limits<double>::infinity();
    for (const auto& otra : tropas_) {
        if (otra->bando == tropa.bando || otra->vida() == 0 || otra->posicion.carril() != carril)
            continue;
        double distancia = std::abs(otra->posicion.x() - tropa.posicion.x());
        if (distancia <= carta.alcance && distancia < mejor) {
            objetivo = otra.get();
            mejor = distancia;
        }
    }
    if (objetivo) {
        if (tropa.iniciarAtaque()) tropa.atacar(*objetivo, carta.ataque);
        return;
    }
    auto& enemigo = jugadores_[indice(contrario(tropa.bando))];
    bool hayTorre = enemigo.torres[carril] > 0;
    double meta = hayTorre ? 88 : 100;
    if (tropa.bando == Bando::rival) meta = 100 - meta;
    double distancia = std::abs(meta - tropa.posicion.x());
    if (distancia > carta.alcance) {
        double paso = std::min(distancia, carta.velocidad * dt);
        tropa.posicion = tropa.posicion + (meta > tropa.posicion.x() ? paso : -paso);
    } else if (tropa.iniciarAtaque()) {
        int& vida = hayTorre ? enemigo.torres[carril] : enemigo.nucleo;
        vida = std::max(0, vida - carta.ataque);
        if (vida == 0) {
            avisar(Evento::torreCaida);
            if (!hayTorre || prorroga_)
                terminar(tropa.bando == Bando::equipo ? Resultado::victoria : Resultado::derrota);
        }
    }
}
void Partida::defenderTorres(Bando lado, double dt) {
    for (int carril = 0; carril < 2; ++carril) {
        if (jugador(lado).torres[carril] == 0) continue;
        double& recarga = recargasTorres_[indice(lado)][carril];
        recarga = std::max(0.0, recarga - dt);
        if (recarga > 0) continue;
        double x = lado == Bando::equipo ? 12 : 88;
        auto objetivo = std::find_if(tropas_.begin(), tropas_.end(), [&](const auto& t) {
            return t->vida() > 0 && t->bando != lado && t->posicion.carril() == carril &&
                   std::abs(t->posicion.x() - x) <= 18;
        });
        if (objetivo != tropas_.end()) {
            (*objetivo)->recibir(6);
            recarga = 1;
        }
    }
}
void Partida::avanzar(double dt) {
    if (resultado_ != Resultado::jugando || dt <= 0) return;
    for (auto& j : jugadores_)
        j.energia = std::min(10.0, j.energia + dt * (tiempo_ <= 60 || prorroga_ ? 1.8 : 0.9));
    esperaBot_ -= dt;
    if (esperaBot_ <= 0) {
        auto orden = estrategia_->decidir(*this, turnoBot_++);
        if (orden) encolar(*orden);
        esperaBot_ = intervaloBot_;
    }
    while (auto orden = ordenes_.siguiente()) orden->ejecutar(*this);
    defenderTorres(Bando::equipo, dt);
    defenderTorres(Bando::rival, dt);
    for (auto& tropa : tropas_) {
        if (tropa->vida() > 0) mover(*tropa, dt);
        if (resultado_ != Resultado::jugando) return;
    }
    tropas_.erase(std::remove_if(tropas_.begin(), tropas_.end(),
        [](const auto& tropa) { return tropa->vida() == 0; }), tropas_.end());
    tiempo_ = std::max(0.0, tiempo_ - dt);
    if (tiempo_ > 0) return;
    auto torresEnPie = [](const Jugador& j) {
        return std::count_if(j.torres.begin(), j.torres.end(), [](int vida) { return vida > 0; });
    };
    int ventaja = torresEnPie(jugadores_[0]) - torresEnPie(jugadores_[1]);
    if (ventaja != 0) terminar(ventaja > 0 ? Resultado::victoria : Resultado::derrota);
    else if (prorroga_) terminar(Resultado::empate);
    else {
        prorroga_ = true;
        tiempo_ = 30;
    }
}
