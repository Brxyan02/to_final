#include "Vista.hpp"
#include <SDL_image.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr int ancho = 960, alto = 640;
constexpr int inicioX = 60, longitud = 840, inicioY = 174, altoCarril = 124;
constexpr unsigned azul = 0x367493, rojo = 0xad5759, fondo = 0x132830;
int pixelX(double x) { return inicioX + static_cast<int>(x * longitud / 100); }
const char* niveles[] = {"Inicial", "Normal", "Difícil"};
}

Vista::Vista(const Catalogo& cartas, const std::filesystem::path& raiz) : cartas_(cartas) {
    try {
        ventana_ = SDL_CreateWindow("Duelo de Puentes", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                    ancho, alto, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!ventana_) throw std::runtime_error(SDL_GetError());
        lienzo_ = SDL_CreateRenderer(ventana_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!lienzo_) lienzo_ = SDL_CreateRenderer(ventana_, -1, SDL_RENDERER_SOFTWARE);
        if (!lienzo_) throw std::runtime_error(SDL_GetError());
        SDL_RenderSetLogicalSize(lienzo_, ancho, alto);
        fuente_ = TTF_OpenFont((raiz / "recursos/fuentes/LiberationSans.ttf").string().c_str(), 32);
        if (!fuente_) throw std::runtime_error(TTF_GetError());
        for (int id = 0; id < 6; ++id) {
            auto ruta = raiz / "recursos" / cartas[id].imagen;
            if (std::filesystem::exists(ruta)) {
                retratos_[id] = IMG_LoadTexture(lienzo_, ruta.string().c_str());
                if (!retratos_[id]) std::cerr << ruta << ": " << IMG_GetError() << '\n';
            }
        }
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
            SDL_AudioSpec formato{};
            formato.freq = 22050;
            formato.format = AUDIO_S16SYS;
            formato.channels = 1;
            formato.samples = 512;
            audio_ = SDL_OpenAudioDevice(nullptr, 0, &formato, nullptr, 0);
            if (audio_) SDL_PauseAudioDevice(audio_, 0);
        }
    } catch (...) {
        liberar();
        throw;
    }
}
void Vista::liberar() {
    if (audio_) SDL_CloseAudioDevice(audio_);
    for (auto& par : textos_) SDL_DestroyTexture(par.second);
    for (auto* retrato : retratos_) if (retrato) SDL_DestroyTexture(retrato);
    if (fuente_) TTF_CloseFont(fuente_);
    if (lienzo_) SDL_DestroyRenderer(lienzo_);
    if (ventana_) SDL_DestroyWindow(ventana_);
}
Vista::~Vista() { liberar(); }
void Vista::caja(SDL_Rect r, std::uint32_t color) {
    SDL_SetRenderDrawColor(lienzo_, (color >> 16) & 255, (color >> 8) & 255, color & 255, 255);
    SDL_RenderFillRect(lienzo_, &r);
}
void Vista::texto(int x, int y, const std::string& s, int h, int anchoMax) {
    if (s.empty()) return;
    auto& textura = textos_[s];
    if (!textura) {
        auto* imagen = TTF_RenderUTF8_Blended(fuente_, s.c_str(), {246, 249, 237, 255});
        if (!imagen) throw std::runtime_error(TTF_GetError());
        textura = SDL_CreateTextureFromSurface(lienzo_, imagen);
        SDL_FreeSurface(imagen);
        if (!textura) throw std::runtime_error(SDL_GetError());
    }
    int w, originalH;
    SDL_QueryTexture(textura, nullptr, nullptr, &w, &originalH);
    double escala = std::min(double(h) / originalH, double(anchoMax) / w);
    SDL_Rect destino{x, y, int(w * escala), int(originalH * escala)};
    SDL_RenderCopy(lienzo_, textura, nullptr, &destino);
}
void Vista::boton(SDL_Rect r, const std::string& s, Entrada e, bool elegido) {
    caja(r, elegido ? 0x548475 : 0x33535c);
    if (elegido) caja({r.x, r.y, 5, r.h}, 0xffcd78);
    texto(r.x + 12, r.y + (r.h - 24) / 2, s, 24, r.w - 24);
    botones_.push_back({r, e});
}
void Vista::retrato(int id, SDL_Rect r) {
    caja(r, cartas_[id].color);
    if (retratos_[id]) SDL_RenderCopy(lienzo_, retratos_[id], nullptr, &r);
    else texto(r.x + r.w / 3, r.y + r.h / 6, std::to_string(id + 1), r.h * 2 / 3);
}
void Vista::mano(const Mazo& mazo, int seleccion, int y) {
    for (int i = 0; i < 4; ++i) {
        int id = mazo[i], x = 38 + 224 * i;
        boton({x, y, 214, 64}, "", {Accion::elegir, i}, seleccion == i);
        retrato(id, {x + 10, y + 10, 44, 44});
        texto(x + 62, y + 6, cartas_[id].nombre, 24, 146);
        texto(x + 62, y + 33, "Energía: " + std::to_string(cartas_[id].coste), 18);
    }
}
void Vista::arena(const Controlador& c) {
    const auto& p = *c.partida;
    texto(38, 22, p.prorroga() ? "PRÓRROGA" : "DUELO DE PUENTES", 33);
    texto(350, 26, std::to_string(int(std::ceil(p.tiempo()))) + " s", 28);
    boton({630, 20, 130, 40}, "Saludar", {Accion::saludo});
    boton({775, 20, 140, 40}, "Pausa", {Accion::pausa});
    const auto& equipo = p.jugador(Bando::equipo);
    const auto& rival = p.jugador(Bando::rival);
    texto(38, 90, "Tu núcleo: " + std::to_string(equipo.nucleo), 23);
    texto(735, 90, "Núcleo rival: " + std::to_string(rival.nucleo), 23);
    texto(38, 128, "TU LADO", 18);
    texto(445, 128, "PUENTES", 18);
    texto(812, 128, "RIVAL", 18);
    for (int i = 0; i < 2; ++i) {
        int y = inicioY + i * altoCarril;
        caja({inicioX, y, longitud, altoCarril - 5}, 0x314c45);
        caja({pixelX(10), y, pixelX(46) - pixelX(10), altoCarril - 5}, 0x356372);
        caja({pixelX(48), y, 34, altoCarril - 5}, 0x23566b);
        caja({pixelX(47), y + 46, 50, 30}, 0x967753);
        for (Bando lado : {Bando::equipo, Bando::rival}) {
            bool propio = lado == Bando::equipo;
            int vida = p.jugador(lado).torres[i];
            if (vida == 0) continue;
            int x = pixelX(propio ? 12 : 88);
            caja({x - 18, y + 28, 36, 46}, propio ? azul : rojo);
            texto(x - 14, y + 32, std::to_string(vida), 19);
        }
    }
    for (const auto& t : p.tropas()) {
        int x = pixelX(t->posicion.x());
        int y = inicioY + t->posicion.carril() * altoCarril + (t->bando == Bando::equipo ? 60 : 83);
        caja({x - 15, y - 15, 30, 30}, t->bando == Bando::equipo ? 0x8cdcf3 : 0xff9a95);
        retrato(t->carta, {x - 12, y - 12, 24, 24});
        caja({x - 14, y - 20, 28 * t->vida() / cartas_[t->carta].vida, 3}, 0xb0ec8a);
    }
    if (c.duracionGesto > 0) texto(340, 92, c.gesto, 25);
    texto(38, 435, "Energía: " + std::to_string(int(equipo.energia)) + " / 10", 26);
    mano(equipo.mazo, c.seleccion, 480);
    texto(38, 557, "Teclas 1–4: elegir carta     •     Clic: desplegar     •     Esc: pausa", 20);
}
void Vista::coleccion(const Controlador& c) {
    bool mazo = c.pantalla == Pantalla::mazo;
    texto(38, 30, mazo ? "EDITAR MAZO" : "TIENDA", 40);
    texto(490, 40, "Fichas: " + std::to_string(c.perfil.fichas()), 24);
    boton({760, 30, 150, 48}, "Volver", {Accion::volver});
    if (mazo) mano(c.perfil.mazo(), c.seleccion, 110);
    for (int id = 0; id < 6; ++id) {
        int x = 38 + (id % 3) * 296, y = 208 + (id / 3) * 102;
        boton({x, y, 280, 88}, "", {Accion::personaje, id});
        retrato(id, {x + 10, y + 16, 56, 56});
        texto(x + 76, y + 12, cartas_[id].nombre, 27, 198);
        texto(x + 76, y + 48, c.perfil.disponible(id) ? "Disponible" : "Bloqueado • 15 fichas", 19);
    }
    if (!mazo) boton({38, 452, 420, 55},
        c.perfil.tieneSaludo() ? "Saludo especial disponible" : "Comprar saludo especial • 10 fichas",
        {Accion::saludo});
}
void Vista::mostrar(const Controlador& c) {
    // Acotar la caché de textos dinámicos (reloj, salud y fichas).
    if (textos_.size() > 512) {
        for (auto& par : textos_) SDL_DestroyTexture(par.second);
        textos_.clear();
    }
    botones_.clear();
    caja({0, 0, ancho, alto}, fondo);
    switch (c.pantalla) {
    case Pantalla::menu:
        texto(64, 60, "TECNOLOGÍA DE OBJETOS   /   ARENA 01", 21);
        texto(60, 115, "Duelo de Puentes", 72);
        texto(64, 212, "Dos carriles. Cuatro cartas. Derriba el núcleo rival.", 27);
        boton({64, 295, 340, 58}, "Jugar", {Accion::jugar}, true);
        boton({430, 295, 380, 58}, std::string("Dificultad: ") + niveles[int(c.nivel)], {Accion::nivel});
        boton({64, 373, 340, 58}, "Mazo", {Accion::mazo});
        boton({430, 373, 380, 58}, "Tienda", {Accion::tienda});
        boton({64, 451, 340, 58}, "Salir", {Accion::salir});
        break;
    case Pantalla::arena: arena(c); break;
    case Pantalla::mazo:
    case Pantalla::tienda: coleccion(c); break;
    case Pantalla::pausa:
        texto(70, 90, "Partida en pausa", 58);
        boton({70, 240, 380, 64}, "Continuar", {Accion::pausa}, true);
        boton({70, 330, 380, 64}, "Abandonar y volver al menú", {Accion::volver});
        break;
    case Pantalla::resultado: {
        auto r = c.partida->resultado();
        texto(70, 90, r == Resultado::victoria ? "¡Victoria!" :
            r == Resultado::empate ? "Empate" : "Victoria del rival", 58);
        boton({70, 240, 380, 64}, "Revancha", {Accion::jugar}, true);
        boton({70, 330, 380, 64}, "Menú principal", {Accion::volver});
        break;
    }
    }
    texto(38, 602, c.aviso, 21);
    SDL_RenderPresent(lienzo_);
}
std::optional<Entrada> Vista::interpretar(const SDL_Event& e, Pantalla pantalla) const {
    if (e.type == SDL_QUIT) return Entrada{Accion::salir};
    if (e.type == SDL_KEYDOWN && !e.key.repeat) {
        auto tecla = e.key.keysym.sym;
        if (tecla == SDLK_ESCAPE) {
            if (pantalla == Pantalla::arena || pantalla == Pantalla::pausa) return Entrada{Accion::pausa};
            return Entrada{pantalla == Pantalla::menu ? Accion::salir : Accion::volver};
        }
        if ((pantalla == Pantalla::arena || pantalla == Pantalla::mazo) && tecla >= SDLK_1 && tecla <= SDLK_4)
            return Entrada{Accion::elegir, int(tecla - SDLK_1)};
    }
    if (e.type != SDL_MOUSEBUTTONDOWN || e.button.button != SDL_BUTTON_LEFT) return std::nullopt;
    SDL_Point punto{e.button.x, e.button.y};
    for (const auto& b : botones_) if (SDL_PointInRect(&punto, &b.rect)) return b.entrada;
    if (pantalla == Pantalla::arena && punto.y >= inicioY && punto.y < inicioY + 2 * altoCarril)
        return Entrada{Accion::campo, (punto.y - inicioY) / altoCarril, 100.0 * (punto.x - inicioX) / longitud};
    return std::nullopt;
}
void Vista::alOcurrir(Evento evento) {
    if (!audio_ || SDL_GetQueuedAudioSize(audio_) > 8192) return;
    int frecuencia = evento == Evento::despliegue ? 370 : evento == Evento::torreCaida ? 220 : 550;
    std::array<Sint16, 2000> muestras{};
    for (size_t i = 0; i < muestras.size(); ++i) {
        double envolvente = 1.0 - double(i) / muestras.size();
        muestras[i] = Sint16(2200 * envolvente * std::sin(6.283185 * frecuencia * i / 22050));
    }
    SDL_QueueAudio(audio_, muestras.data(), sizeof(muestras));
}
