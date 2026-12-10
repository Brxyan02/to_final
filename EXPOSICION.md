# Tecnología de Objetos: seguir una carta desde el ratón hasta la arena

**Qué presentamos.** Partimos de Crash Royale, de Hasan Mustafa Rizvi. La arena, las seis cartas, las animaciones, las pantallas y el audio son del proyecto de referencia. La adaptación, preparada con asistencia de IA, consiste en extraer reglas a **C++17** e integrarlas con Unity. No es un juego enteramente escrito en C++: Unity y sus componentes C# siguen gestionando la escena, la física, la navegación, las animaciones, el guardado y parte de la IA.

## Demostración de dos minutos

1. Abre una batalla. Arrastra una carta al lado enemigo antes de que caiga una torre: el indicador original marca la zona como inválida. Suéltala: **no se gasta elixir ni cambia la mano**.
2. Juega la misma carta en tu mitad con elixir suficiente. Observa tres cosas: baja la barra, la carta «Next» ocupa la casilla y aparecen las tropas con su animación. En el caso de **Archers**, el coste es **3** y aparecen **dos** arqueros.
3. Abre [`CrashRules.cpp`](Assets/Plugins/CrashRules.cpp) y busca **`Desplegar::ejecutar`**. Esa es la decisión que acabas de demostrar. Si falla una validación, devuelve `false`; si se acepta, descuenta el coste y avanza el mazo **antes** de que la interfaz reciba el aviso. El bot usa exactamente el mismo camino.

```text
Ratón → CardHandUI ─┐
                    ├→ BattleManager.TryDeploy → DeckCycle.TryDeploy
Bot → AIController ─┘                               ↓
                                      NativeRules.CR_Deploy (puente C#)
                                                    ↓
                                      Desplegar::ejecutar (C++)
                                        ├─ Elixir: validar y cobrar
                                        └─ Ciclo<int>: avanzar la mano
                                                    ↓
                           Changed → barra y cartas; Deployer.Spawn → tropas
```

## Relación con los apuntes

| Tema | Ejemplo que se puede enseñar en el proyecto |
|---|---|
| Clases y encapsulamiento (`002`) | `Elixir` en C++ tiene saldo y desperdicio privados. La orden le pide `cobrar(coste)`. No calcula el saldo por su cuenta. |
| Punteros, referencias y vida útil (`003`) | `Desplegar` recibe `Elixir&`: modifica el banco de ese bando, no una copia. `Ciclo<T>` recibe la memoria de las cartas **prestada** por Unity durante la llamada. No la libera ni conserva el puntero entre cuadros. |
| Herencia y polimorfismo (`004`) | `Defensa` y `Ataque` implementan la interfaz abstracta `EstrategiaCarta`. Ambas responden a `puntuar`; un tanque tiene prioridad distinta al iniciar un ataque y al defenderse de un enjambre. |
| Manejo de errores (`006`) | El constructor de [`DeckCycle`](Assets/Scripts/Battle/DeckCycle.cs) rechaza un mazo vacío con `ArgumentException`. En cambio, intentar desplegar sin elixir es un resultado normal y devuelve `false`. No se propagan excepciones de C++ a Unity. |
| Funciones y operadores (`007`) | `Punto` define `operator-` como `friend`; `longitud()` es `const`. Se usan al buscar un enemigo: la distancia al borde descuenta el radio, para que una tropa pueda golpear una torre grande sin entrar en ella. Las funciones definidas dentro de la clase son implícitamente `inline`. |
| Covarianza y contravarianza (`008`) | Para explicarlas con tipos reales del juego: `BattleManager.Towers` devuelve `IReadOnlyList<Tower>`, que se puede leer como `IReadOnlyList<Combatant>` porque toda torre es un combatiente (**covarianza**). Un método que acepte `Combatant` se puede suscribir a `TowerDestroyed`, que solo le enviará torres (**contravarianza**). Son ejemplos del lado C#; no implican que `Ciclo<Derivada>` herede de `Ciclo<Base>` en C++. |
| Genéricos y *templates* (`009`, `009-2`) | `Ciclo<T>` desplaza elementos con tipo conocido al compilar. El juego usa `Ciclo<int>`: se mueven índices pequeños y cada carta conserva su `CardData` con sus imágenes originales. |
| SOLID (`010`) | La orden valida y compromete la jugada; no dibuja ni reproduce audio. El puntuador de IA depende del contrato `EstrategiaCarta`, no de una pantalla. El modelo C++ compila sin incluir Unity. |
| Modelo, vista y controlador (`011`) | En la **ruta de despliegue**, el modelo son las reglas C++; la vista es el HUD de Unity; `CardHandUI` recibe el gesto y `BattleManager` coordina la acción. No hace falta atribuir una arquitectura MVC estricta al resto del proyecto original. |
| Patrones (`012`) | **Command:** `Desplegar` reúne la petición y la ejecuta. **Strategy:** la puntuación ofensiva y defensiva es intercambiable. **Observer:** `ElixirBank.Changed` notifica a `ElixirBarUI`; `DeckCycle.Changed` ya notificaba a la mano en el original. |

**Qué sigue decidiendo Unity:** si hay una torre ocupando el lugar, cuándo llega el cuadro de impacto y qué prefab instanciar. **Qué decide C++:** la zona válida según río y bolsillo desbloqueado, cobro/regeneración del elixir, rotación de cartas, enemigo más cercano en alcance, vida después de un golpe, daño que la IA espera recibir y puntuación ofensiva/defensiva. Los parámetros siguen viniendo de las cartas y escenas originales.

**Pregunta sobre memoria:** ¿por qué no se usa `unique_ptr` para las cartas? Porque el plugin no las crea ni es su dueño. El mazo nativo recibe una vista temporal sobre índices, las estrategias tienen vida estática y la orden vive hasta que termina la llamada. Un puntero inteligente con propiedad sobre esa memoria intentaría liberarla indebidamente.

## Recompilar el plugin

Solo es necesario después de editar `Assets/Plugins/CrashRules.cpp`. Con el editor cerrado, desde la raíz y con un compilador de C++ instalado:

```bash
cmake -S . -B build/nativo -DCMAKE_BUILD_TYPE=Release
cmake --build build/nativo --config Release
cmake --install build/nativo --config Release --prefix .
```

En un entorno x64 de Linux genera `Assets/Plugins/x86_64/libCrashRules.so`; en Windows x64 genera `Assets/Plugins/x86_64/CrashRules.dll`. Para actualizar **ambas** bibliotecas hay que compilar para ambas plataformas. Al reabrir Unity, pulsa Play. Para actualizar un ejecutable ya exportado, vuelve a generarlo en **Crash Royale → Build → Windows**. Android y WebGL tienen configurada la fuente `.cpp` para enlace mediante IL2CPP; la validación de esta adaptación se hizo en escritorio.

## Comprobarlo sin jugar a mano

En Windows, desde `Builds/Windows`:

```powershell
.\CrashRoyale.exe -batchmode -nographics -crFlow -crOut resultados
```

En la PC Linux preparada, desde la raíz:

```bash
./jugar.sh -batchmode -nographics -crFlow -crOut 'C:\pruebas-crash'
```

`progress.txt` en el directorio de resultados registra el coste, número de tropas, rotación de la carta, rechazo en territorio rival, actualizaciones de la interfaz y navegación entre pantallas. Usa un perfil temporal. También puedes ejecutar los tests **Edit Mode** y **Play Mode** desde el Test Runner de Unity.
