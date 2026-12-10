# Cómo explicar Duelo de Puentes

**Idea para abrir:** «Tomamos Crash Royale como referencia para la mecánica de cartas y dos carriles. Lo que presentamos es Duelo de Puentes, una reimplementación académica en C++ con SDL2 y asistencia de IA. Vamos a seguir una jugada para mostrar dónde interviene cada objeto». Completen esa introducción con las aportaciones reales de cada integrante.

## Una jugada en cuatro pasos

1. **Vista.** Pulsa **2** y haz clic en la franja azul. `Vista::interpretar` convierte la tecla y las coordenadas del ratón en intenciones (`elegir`, `campo`). La vista no puede otorgar energía ni decidir cuánto daño hace una carta.
2. **Controlador.** `Controlador::recibir` toma el índice de la carta elegida y la posición. Construye una orden `Desplegar` y la envía a la cola de la partida.
3. **Modelo.** `Partida::avanzar` procesa la cola en orden. `Partida::desplegar` vuelve a comprobar el coste, el carril y el lado **al ejecutar** la orden: si llegan dos clics seguidos, nunca se puede gastar la misma energía dos veces. El bot pasa por el mismo método.
4. **Respuesta.** Si se acepta la orden, nace una `Tropa`, baja la energía y se notifica el evento. La vista reproduce un sonido y en el siguiente cuadro dibuja la tropa y el saldo. Prueba a desplegar en el lado contrario: el saldo se conserva y no aparece otra tropa.

## Diagrama de clases simplificado

```mermaid
classDiagram
    Controlador --> Partida : inicia y envía órdenes
    Controlador --> Perfil : compra y equipa
    Vista --> Controlador : entrega Entrada
    Vista ..|> Observador
    Partida --> Observador : notifica eventos
    Partida *-- Jugador
    Partida *-- Tropa
    Partida *-- Estrategia
    Partida *-- Cola
    Desplegar --> Partida : ejecutar
    Guardia --|> Tropa
    Tirador --|> Tropa
    AlternarCarriles --|> Estrategia
    DefenderCarril --|> Estrategia
```

Una `Carta` es la **definición** de un personaje. Una `Tropa` es una **instancia en la arena**, con vida y posición propias. Si juegas dos veces la misma carta, herir a una de las tropas no hiere a la otra. `Perfil` vive entre partidas; las tropas desaparecen al pedir revancha.

## Dónde aparece cada tema

| Apuntes | Ejemplo que puedes abrir y explicar |
|---|---|
| `001`, `002`: clases, objetos y encapsulamiento | [`Perfil.hpp`](src/modelo/Perfil.hpp): las fichas son privadas. `comprar` comprueba saldo y propiedad antes de cobrar. `precioCarta` es una constante de clase. |
| `003`: punteros, referencias y ciclo de vida | [`Partida.hpp`](src/modelo/Partida.hpp): `unique_ptr<Tropa>` indica propiedad. `const Catalogo&` consulta datos sin copiarlos. Los punteros a observadores solo apuntan a objetos externos; la partida no los destruye. El destructor de `Tropa` es virtual. |
| `004`: relaciones, herencia y polimorfismo | [`Partida.cpp`](src/modelo/Partida.cpp): la partida **contiene** jugadores y tropas; `Guardia` y `Tirador` **son** tropas. Al llamar `atacar` mediante `Tropa&`, C++ elige la implementación del objeto real. |
| `006`: errores | [`Catalogo.cpp`](src/modelo/Catalogo.cpp) rechaza datos inválidos con la línea del error. [`Controlador.cpp`](src/controlador/Controlador.cpp) abre una sesión temporal si el perfil es ilegible y conserva el archivo dañado. Una jugada sin energía es normal: devuelve `false`, no lanza una excepción. |
| `007`: funciones y operadores | [`Posicion`](src/modelo/Partida.hpp) define `operator+` como función `friend`: suma desplazamiento, conservando el carril. Los métodos breves definidos dentro de la clase son `inline` y sus consultas son `const`. En `defenderTorres`, una lambda selecciona una tropa enemiga que esté al alcance. |
| `008`: covarianza y contravarianza | [`probarObservadores`](pruebas/modelo.cpp) muestra compatibilidad de funciones: quien espera que le entreguen un `Observador` puede recibir un `Contador` (salida); una función que acepta cualquier `Observador&` puede usarse donde solo se le pasará un `Contador&` (entrada). Esto no convierte un `vector<Derivada>` en un `vector<Base>` ni permite cambiar parámetros al sobrescribir un método. |
| `009`, `009-2`: genéricos y *templates* | `Cola<T>` procesa elementos en orden de llegada. El modelo usa `Cola<Desplegar>`; el compilador resuelve el tipo antes de ejecutar el juego. Esa es la alternativa de C++ a los genéricos del ejemplo Java. |
| `010`: SOLID | **S:** modelo, vista y controlador tienen responsabilidades distintas. **O:** se puede agregar una estrategia sin editar el combate. **L:** las dos estrategias respetan el mismo contrato, incluida la posibilidad de no jugar. **I:** `Observador` solo exige `alOcurrir`. **D:** `Partida` notifica a esa interfaz sin conocer a SDL. |
| `011`: MVC | [`Controlador.cpp`](src/controlador/Controlador.cpp), [`Vista.cpp`](src/vista/Vista.cpp) y [`Partida.cpp`](src/modelo/Partida.cpp). Para demostrar la separación, corre las pruebas sin abrir una ventana. |
| `012`: patrones | **Command:** `Desplegar` encapsula quién juega, qué casilla y dónde. **Strategy:** el bot inicial alterna carriles; el normal busca amenazas; el difícil usa esa defensa con menor tiempo de reacción. **Observer:** la partida emite despliegue, caída de torre y final. La vista los escucha para el audio; las pruebas pueden usar un contador en su lugar. |
| Temario general: creación de objetos y concurrencia | `crearTropa` centraliza la construcción según el estilo de la carta (fábrica simple). En las pruebas, el objeto función `Simular` ejecuta dos partidas independientes con `std::async`; solo comparten el catálogo de lectura. El combate de una partida usa un único hilo y pasos fijos. |

## Tres comprobaciones para la exposición

- **Encapsulamiento:** intenta comprar una carta sin fichas. No se desbloquea y el saldo no cambia.
- **Separación de datos y código:** cambia el nombre o el PNG de un personaje en `recursos/personajes.txt`, reinicia y muéstralo en la carta y en el tablero. No cambió ninguna clase.
- **Verificación:** ejecuta `ctest --test-dir build --output-on-failure`. [`pruebas/modelo.cpp`](pruebas/modelo.cpp) comprueba, entre otras cosas, ambos bandos, notificaciones, victoria, derrota, empate, prórroga, pausa, revancha, compra, guardado y recuperación ante un perfil inválido.
