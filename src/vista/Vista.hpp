#pragma once
#include "controlador/Controlador.hpp"
#include <SDL.h>
#include <SDL_ttf.h>
#include <map>
#include <vector>

// La vista dibuja y convierte un clic en una intención; no decide si se puede jugar.
class Vista final : public Observador {
    SDL_Window* ventana_ = nullptr;
    SDL_Renderer* lienzo_ = nullptr;
    TTF_Font* fuente_ = nullptr;
    SDL_AudioDeviceID audio_ = 0;
    const Catalogo& cartas_;
    std::array<SDL_Texture*, 6> retratos_{};
    std::map<std::string, SDL_Texture*> textos_;
    struct Boton { SDL_Rect rect; Entrada entrada; };
    std::vector<Boton> botones_;
    void caja(SDL_Rect r, std::uint32_t color);
    void texto(int x, int y, const std::string& s, int alto = 22, int anchoMax = 900);
    void boton(SDL_Rect r, const std::string& s, Entrada e, bool elegido = false);
    void retrato(int id, SDL_Rect r);
    void mano(const Mazo& mazo, int seleccion, int y);
    void arena(const Controlador& c);
    void coleccion(const Controlador& c);
    void liberar();
public:
    Vista(const Catalogo& cartas, const std::filesystem::path& raiz);
    ~Vista() override;
    Vista(const Vista&) = delete;
    Vista& operator=(const Vista&) = delete;
    void mostrar(const Controlador& c);
    std::optional<Entrada> interpretar(const SDL_Event& evento, Pantalla pantalla) const;
    void alOcurrir(Evento evento) override;
};
