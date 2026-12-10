# Duelo de Puentes

Juego de escritorio en **C++17 y SDL2** para el curso de Tecnología de Objetos. En una arena de dos carriles, tú y un bot gastan energía para desplegar personajes y derribar el núcleo contrario. Se juega con el ratón, sin Unity, navegador ni conexión a Internet.

## Ejecutar en Linux

Desde la carpeta que contiene `CMakeLists.txt`:

```bash
cmake -S . -B build
cmake --build build
./build/duelo
```

Requiere un compilador de C++17, CMake, `pkg-config`, SDL2, SDL2_image y SDL2_ttf. En Debian/Ubuntu los paquetes son `build-essential cmake pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev`. Si mueves el proyecto a otro PC, copia el código y `recursos/` y vuelve a compilar allí; el ejecutable de desarrollo localiza los recursos en la carpeta fuente.

## Jugar una partida

1. En el menú, haz clic en **Dificultad** para alternar entre Inicial, Normal y Difícil. Pulsa **Jugar**.
2. Selecciona una de tus cuatro cartas con el ratón o las teclas **1–4**. Haz clic en la **franja azul** del carril superior o inferior. La energía se regenera hasta 10; si no alcanza, la carta no se juega.
3. Las tropas avanzan y atacan automáticamente. Cada carril tiene una torre que defiende el camino hacia el núcleo. Ganas inmediatamente si derribas el núcleo. A los dos minutos gana quien conserve más torres; si están iguales, hay 30 segundos de prórroga a la primera torre caída. Si nadie anota, hay empate.
4. **Esc** pausa. **Saludar** muestra un mensaje. Al terminar, puedes pedir revancha o volver al menú. Ganas 15 fichas por victoria o 5 por derrota o empate. Abandonar una partida no da premio.
5. En **Tienda** se compran los dos personajes bloqueados y un saludo. En **Mazo**, selecciona una casilla y después el personaje disponible que quieres poner allí.

Las compras y el mazo se guardan en el directorio de datos del usuario: en Linux, `${XDG_DATA_HOME:-~/.local/share}/TecnologiaDeObjetos/DueloDePuentes/perfil.txt`.

## Cuando lleguen los personajes

Edita [`recursos/personajes.txt`](recursos/personajes.txt). Cada línea es una carta. Por ejemplo:

```text
2|Vigía|3|62|12|9|15|distancia|906ADB|vigia.png
```

| Campo | Qué significa |
|---|---|
| `2` | ID permanente: mantenlo aunque cambies el nombre. El perfil lo usa para recordar el mazo y las compras. |
| `Vigía` | Nombre visible en la carta, el mazo y la tienda. Admite espacios. |
| `3`, `62`, `12` | Coste de energía (1–10), puntos de vida y daño por ataque. |
| `9`, `15` | Velocidad en unidades por segundo y alcance en unidades. El campo mide 100 unidades. |
| `distancia` | Estilo: `contacto` o `distancia`. El tirador pierde la mitad de su daño contra tropas a menos de 5 unidades. |
| `906ADB` | Color hexadecimal, sin `#`. |
| `vigia.png` | Nombre de la imagen. Colócala en `recursos/vigia.png`. Se recomienda un PNG cuadrado con fondo transparente. |

Por ejemplo, si el equipo entrega un personaje llamado **Quilla**, cambia `Vigía` por `Quilla`, escribe `quilla.png` en el último campo y copia el PNG a `recursos/`. Conserva los seis IDs (0–5). **Cierra y vuelve a abrir el juego; no hace falta recompilar.** Si no hay PNG, la carta y la tropa se dibujan con su color y número. Anota la autoría del material que incorporen en [CREDITS.md](CREDITS.md).

## Código y exposición

| Carpeta | Contenido |
|---|---|
| `src/modelo/` | Cartas, combate, decisiones del bot, mazo y perfil. No depende de SDL. |
| `src/vista/` | Pantallas, botones, imágenes y sonidos. |
| `src/controlador/` | Traduce las acciones del usuario en cambios de pantalla y órdenes para el modelo. |
| `pruebas/` | Pruebas de reglas y simulaciones que se ejecutan sin ventana. |
| `apuntes_clase/` | Material del curso proporcionado por el equipo. |
| `referencia/unity/` | Proyecto original de Crash Royale en Unity/C#. Se conserva como referencia histórica; no se usa para compilar ni ejecutar Duelo de Puentes. |

Para sustentar: [guía de exposición con diagrama, ejemplos y referencias a los apuntes](EXPOSICION.md).

```bash
ctest --test-dir build --output-on-failure
```

**Procedencia:** esta es una reimplementación académica inspirada en [Crash Royale, de Hasan Mustafa Rizvi](https://github.com/Hasan-Mustafa-Rizvi/crash-royale). El diseño de cartas, torres y dos carriles parte de esa referencia. La implementación en C++, la interfaz SDL y los efectos sintetizados se crearon para esta adaptación con asistencia de IA. Véanse los [créditos](CREDITS.md).
