#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <queue>
#include <string>
#include <vector>

enum class Bando { equipo, rival };
enum class Estilo { contacto, distancia };
enum class Dificultad { inicial, normal, dificil };
enum class Resultado { jugando, victoria, derrota, empate };

struct Carta {
    std::string nombre;
    int coste, vida, ataque;
    double velocidad, alcance;
    Estilo estilo;
    std::uint32_t color;
    std::string imagen;
};
using Catalogo = std::array<Carta, 6>;
using Mazo = std::array<int, 4>;
Catalogo leerCatalogo(const std::filesystem::path& archivo);

// La coordenada horizontal va del núcleo propio (0) al núcleo rival (100).
class Posicion {
    int carril_;
    double x_;
public:
    Posicion(int carril, double x) : carril_(carril), x_(x) {}
    int carril() const { return carril_; }
    double x() const { return x_; }
    friend Posicion operator+(Posicion p, double avance) {
        return {p.carril_, p.x_ + avance};
    }
};

class Tropa {
    int vida_;
    double recarga_ = 0;
public:
    const int carta;
    const Bando bando;
    Posicion posicion;
    Tropa(int id, Bando lado, Posicion lugar, int vida);
    virtual ~Tropa() = default;
    virtual void atacar(Tropa& objetivo, int fuerza) const = 0;
    int vida() const { return vida_; }
    void recibir(int dano);
    void esperar(double segundos);
    bool iniciarAtaque();
};

struct Jugador {
    Mazo mazo;
    double energia = 6;
    std::array<int, 2> torres{140, 140};
    int nucleo = 220;
};

// Command: humano y bot envían la misma orden al modelo.
class Partida;
struct Desplegar {
    Bando bando;
    int casilla;
    Posicion destino;
    bool ejecutar(Partida& partida) const;
};

template<class T>
class Cola {
    std::queue<T> pendientes_;
public:
    void agregar(T elemento) { pendientes_.push(elemento); }
    std::optional<T> siguiente() {
        if (pendientes_.empty()) return std::nullopt;
        T primero = pendientes_.front();
        pendientes_.pop();
        return primero;
    }
};

enum class Evento { despliegue, torreCaida, fin };
class Observador {
public:
    virtual ~Observador() = default;
    virtual void alOcurrir(Evento evento) = 0;
};

class Estrategia {
public:
    virtual ~Estrategia() = default;
    virtual std::optional<Desplegar> decidir(const Partida& partida, int turno) const = 0;
};

class Partida {
    const Catalogo& cartas_;
    std::array<Jugador, 2> jugadores_;
    std::vector<std::unique_ptr<Tropa>> tropas_;
    std::unique_ptr<Estrategia> estrategia_;
    Cola<Desplegar> ordenes_;
    std::vector<Observador*> observadores_;
    std::array<std::array<double, 2>, 2> recargasTorres_{};
    double tiempo_ = 120, esperaBot_ = 2, intervaloBot_;
    int turnoBot_ = 0;
    bool prorroga_ = false;
    Resultado resultado_ = Resultado::jugando;
    void avisar(Evento evento) const;
    void mover(Tropa& tropa, double dt);
    void defenderTorres(Bando lado, double dt);
    void terminar(Resultado resultado);
public:
    Partida(const Catalogo& cartas, Mazo mazo, Dificultad nivel, Observador* observador = nullptr);
    // Cada observador inscrito debe vivir al menos tanto como la partida.
    void observar(Observador& observador);
    const Jugador& jugador(Bando lado) const;
    const Catalogo& cartas() const { return cartas_; }
    const auto& tropas() const { return tropas_; }
    double tiempo() const { return tiempo_; }
    bool prorroga() const { return prorroga_; }
    Resultado resultado() const { return resultado_; }
    bool puedeDesplegar(const Desplegar& orden) const;
    bool desplegar(const Desplegar& orden);
    void encolar(Desplegar orden) { ordenes_.agregar(orden); }
    void avanzar(double dt);
};
