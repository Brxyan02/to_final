#include "vista/Vista.hpp"
#include <SDL_image.h>
#include <algorithm>
#include <chrono>
#include <iostream>

int main() {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "No se pudo abrir la pantalla: " << SDL_GetError() << '\n';
        return 1;
    }
    int salida = 0;
    try {
        if (TTF_Init() != 0) throw std::runtime_error(TTF_GetError());
        if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) throw std::runtime_error(IMG_GetError());
        const std::filesystem::path raiz = RAIZ_PROYECTO;
        auto cartas = leerCatalogo(raiz / "recursos/personajes.txt");
        Vista vista(cartas, raiz);
        char* directorio = SDL_GetPrefPath("TecnologiaDeObjetos", "DueloDePuentes");
        if (!directorio) throw std::runtime_error(SDL_GetError());
        std::filesystem::path perfil = std::filesystem::path(directorio) / "perfil.txt";
        SDL_free(directorio);
        Controlador juego(cartas, vista, perfil);
        using Reloj = std::chrono::steady_clock;
        auto anterior = Reloj::now();
        double acumulado = 0;
        constexpr double paso = 1.0 / 30;
        while (juego.activo) {
            vista.mostrar(juego);
            SDL_Event evento;
            while (SDL_PollEvent(&evento)) {
                auto entrada = vista.interpretar(evento, juego.pantalla);
                if (!entrada) continue;
                auto pantallaAnterior = juego.pantalla;
                juego.recibir(*entrada);
                // Los botones cambian de lugar al navegar entre pantallas.
                if (juego.pantalla != pantallaAnterior) vista.mostrar(juego);
            }
            auto ahora = Reloj::now();
            acumulado += std::min(0.2, std::chrono::duration<double>(ahora - anterior).count());
            anterior = ahora;
            while (acumulado >= paso) {
                juego.actualizar(paso);
                acumulado -= paso;
            }
            SDL_Delay(8);
        }
    } catch (const std::exception& e) {
        std::cerr << "Duelo de Puentes: " << e.what() << '\n';
        salida = 1;
    }
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    return salida;
}
