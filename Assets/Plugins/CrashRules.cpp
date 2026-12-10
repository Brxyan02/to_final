// Modelo de combate. No depende de Unity: recibe valores y nunca conserva
// punteros a memoria de C#. Las funciones CR_* son la interfaz del plugin.
#include <algorithm>
#include <cmath>
#include <limits>

#if defined(_WIN32)
#define CR_API extern "C" __declspec(dllexport)
#else
#define CR_API extern "C" __attribute__((visibility("default")))
#endif

namespace crash {
class Elixir {
    float saldo, desperdiciado; // Mismo orden que NativeRules.BankState.
public:
    bool alcanza(int coste) const { return saldo + 0.0001f >= coste; }
    bool cobrar(int coste) {
        if (!alcanza(coste)) return false;
        saldo = std::max(0.f, saldo - coste);
        return true;
    }
    void regenerar(float tasa, float segundos, float multiplicador) {
        float siguiente = saldo + tasa * multiplicador * segundos;
        if (siguiente > 10.f) {
            desperdiciado += siguiente - 10.f;
            siguiente = 10.f;
        }
        saldo = siguiente;
    }
};
static_assert(sizeof(Elixir) == 2 * sizeof(float), "Layout del banco");

// Primero están las cartas visibles, luego la cola de reserva.
// El modelo mueve IDs, nunca copia sprites ni objetos de Unity.
template<class T>
class Ciclo {
    T* cartas;
    int total, mano;
public:
    Ciclo(T* datos, int cantidad, int visibles) : cartas(datos), total(cantidad), mano(visibles) {}
    bool contiene(int casilla) const {
        return cartas && mano <= total && casilla >= 0 && casilla < mano;
    }
    void avanzar(int casilla) {
        if (mano == total) return;
        T jugada = cartas[casilla];
        cartas[casilla] = cartas[mano];
        std::move(cartas + mano + 1, cartas + total, cartas + mano);
        cartas[total - 1] = jugada;
    }
};

// Command: el jugador y el bot deben superar las mismas validaciones.
struct Desplegar {
    int casilla, coste;
    bool lugarValido;
    bool ejecutar(Elixir& banco, Ciclo<int> mazo) const {
        if (!lugarValido || !mazo.contiene(casilla) || !banco.cobrar(coste)) return false;
        mazo.avanzar(casilla);
        return true;
    }
};

struct Punto {
    float x, y;
    friend Punto operator-(Punto a, Punto b) { return {a.x - b.x, a.y - b.y}; }
    float longitud() const { return std::sqrt(x * x + y * y); }
};
struct Objetivo {
    Punto posicion;
    float radio;
    int equipo, tipo; // 0: ausente o muerto; 1: tropa; 2: edificio.
    float distanciaAlBorde(Punto origen) const {
        return (posicion - origen).longitud() - radio;
    }
};

// Valores serializados de CardRole en Unity. Las estrategias puntúan las
// mismas cartas de forma distinta al defender y al iniciar un ataque.
enum class Rol { Tanque, Enjambre, CuerpoACuerpo, Area, Distancia, Kamikaze };
struct Amenaza {
    int cantidad, tanque, retaguardia;
};
class EstrategiaCarta {
public:
    virtual float puntuar(Rol rol, const Amenaza& amenaza) const = 0;
protected:
    ~EstrategiaCarta() = default;
};
class Defensa final : public EstrategiaCarta {
public:
    float puntuar(Rol rol, const Amenaza& a) const override {
        float valor = 1.f;
        switch (rol) {
        case Rol::Area:
            valor += a.cantidad >= 3 ? 3.f : a.cantidad == 2 ? 1.f : 0.f;
            if (a.tanque) valor -= 0.5f;
            break;
        case Rol::Enjambre:
            if (a.tanque) valor += 2.5f;
            if (a.retaguardia) valor += 1.2f;
            if (a.cantidad >= 3) valor -= 1.8f;
            break;
        case Rol::CuerpoACuerpo:
            valor += a.tanque ? 2.6f : 0.8f;
            if (a.retaguardia) valor += 1.f;
            break;
        case Rol::Distancia:
            valor += a.tanque ? 1.6f : 1.1f;
            if (a.cantidad >= 3) valor -= 0.6f;
            break;
        case Rol::Tanque: valor += 0.2f; break;
        default: break;
        }
        return valor;
    }
};
class Ataque final : public EstrategiaCarta {
public:
    float puntuar(Rol rol, const Amenaza&) const override {
        switch (rol) {
        case Rol::Tanque: return 3.f;
        case Rol::CuerpoACuerpo: return 1.8f;
        case Rol::Kamikaze: return 1.6f;
        case Rol::Enjambre: return 1.2f;
        default: return 1.f;
        }
    }
};
} // namespace crash

CR_API void CR_Tick(crash::Elixir& banco, float tasa, float dt, float multiplicador) {
    banco.regenerar(tasa, dt, multiplicador);
}
CR_API int CR_CanAfford(const crash::Elixir& banco, int coste) { return banco.alcanza(coste); }
CR_API int CR_Spend(crash::Elixir& banco, int coste) { return banco.cobrar(coste); }
CR_API int CR_Play(int* cartas, int cantidad, int mano, int casilla) {
    crash::Ciclo<int> mazo(cartas, cantidad, mano);
    if (!mazo.contiene(casilla)) return 0;
    mazo.avanzar(casilla);
    return 1;
}
CR_API int CR_Deploy(crash::Elixir& banco, int* cartas, int cantidad, int mano,
                     int casilla, int coste, int lugarValido) {
    crash::Desplegar orden{casilla, coste, lugarValido != 0};
    return orden.ejecutar(banco, {cartas, cantidad, mano});
}
CR_API int CR_DeploymentZone(float dx, float dy, float ancho, float alto, float margen,
                             float rio, float profundidad, int azul, int bolsilloAbierto) {
    if (std::abs(dx) > ancho - margen || std::abs(dy) > alto - margen) return 0;
    if (std::abs(dy) < rio + 0.12f) return 0;
    bool propio = azul ? dy < 0 : dy > 0;
    return propio || (bolsilloAbierto && std::abs(dy) <= rio + profundidad);
}
CR_API int CR_Nearest(const crash::Objetivo* objetos, int cantidad, float x, float y,
                      int equipo, int tipos, float alcance) {
    float mejorDistancia = std::numeric_limits<float>::max();
    int mejor = -1;
    for (int i = 0; i < cantidad; ++i) {
        const auto& c = objetos[i];
        if (c.equipo == equipo || !(tipos & c.tipo)) continue;
        float distancia = c.distanciaAlBorde({x, y});
        if (distancia <= alcance && distancia < mejorDistancia) {
            mejor = i;
            mejorDistancia = distancia;
        }
    }
    return mejor;
}
CR_API int CR_HealthAfterHit(int vida, int dano) {
    return dano > 0 ? std::max(0, vida - dano) : vida;
}
CR_API float CR_CardScore(int defender, int rol, int cantidad, int tanque, int retaguardia) {
    static const crash::Defensa defensa;
    static const crash::Ataque ataque;
    const crash::EstrategiaCarta* estrategia = &ataque;
    if (defender) estrategia = &defensa;
    return estrategia->puntuar(static_cast<crash::Rol>(rol), {cantidad, tanque, retaguardia});
}
CR_API float CR_ExpectedDamage(float vida, float defensa, float distancia, float velocidad,
                               float dps, float rafaga) {
    float vidaEnSegundos = vida / std::max(1.f, defensa);
    float llegada = distancia / std::max(0.1f, velocidad);
    float atacando = std::max(0.f, vidaEnSegundos - llegada);
    float dano = dps * atacando * 0.6f;
    if (rafaga > 0.f && llegada < vidaEnSegundos) dano += rafaga;
    return dano;
}
