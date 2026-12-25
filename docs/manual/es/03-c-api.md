# Biblioteca de C: el resto de la API

Las entradas de la parte 2 dan la firma en C de cada función que tiene equivalente en BGDScript. Esta página reúne lo que
`libbgdcore` ofrece a los programas en C además de eso: las piezas con las que están hechos el intérprete y el código
nativo, y las que solo necesita un programa en C. Las declaraciones son las de los headers, en
`bgdcore/include/bgdcore/`.

**Todos los nombres de esta página son de C.**

[Biblioteca](#biblioteca) · [Instancias](#instancias) · [Hooks de frame y bucle principal](#hooks-de-frame-y-bucle-principal) ·
[Eventos](#eventos) · [Errores](#errores) · [Temporizadores](#temporizadores) · [Cadenas](#cadenas) ·
[Expresiones regulares](#expresiones-regulares) · [Caracteres](#caracteres) · [Archivos](#archivos) ·
[Directorios](#directorios) · [Entrada](#entrada) · [Sonido](#sonido) · [Estado de los gráficos](#estado-de-los-gráficos) ·
[Vídeo y ventana](#vídeo-y-ventana) · [Gráficos y bibliotecas](#gráficos-y-bibliotecas) ·
[Dibujo y mezcla](#dibujo-y-mezcla) · [Texto y fuentes](#texto-y-fuentes) · [Instancias en pantalla](#instancias-en-pantalla) ·
[Lista de dibujo](#lista-de-dibujo) · [Regiones, scroll y caminos](#regiones-scroll-y-caminos) · [Shaders](#shaders) ·
[Reproducción de vídeo](#reproducción-de-vídeo) · [Acceso a SDL](#acceso-a-sdl)

## Biblioteca

`bgcore.h` da la versión de los headers en `BGC_VERSION_MAJOR`, `BGC_VERSION_MINOR`, `BGC_VERSION_PATCH` y
`BGC_VERSION_STRING`. `bgc_is_initialized` dice si ya se ha llamado a `bgc_init`.

```c
int bgc_is_initialized(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_is_initialized` | Devuelve 1 si ya se ha llamado a `bgc_init` |

`endian.h` tiene los valores de orden de bytes `BGC_LIL_ENDIAN` y `BGC_BIG_ENDIAN`, y funciones que invierten en su sitio
los bytes de un valor de 16, 32 o 64 bits:

```c
static inline void bgc_swap16(void *p);
static inline void bgc_swap32(void *p);
static inline void bgc_swap64(void *p);
```

| Nombre | Qué hace |
|---|---|
| `bgc_swap16` | Invierte los bytes del valor de 16 bits al que apunta |
| `bgc_swap32` | Invierte los bytes del valor de 32 bits al que apunta |
| `bgc_swap64` | Invierte los bytes del valor de 64 bits al que apunta |

`BGC_BYTEORDER` es el orden de la plataforma. Los macros `BGC_ARRANGE_WORD`, `BGC_ARRANGE_DWORD` y `BGC_ARRANGE_QWORD`
convierten un valor little-endian leído de un archivo (en una máquina little-endian no hacen nada), y `BGC_ARRANGE_WORDS`,
`BGC_ARRANGE_DWORDS` y `BGC_ARRANGE_QWORDS` convierten un array de ellos.

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/endian.h>

int main( void ) {
    uint32_t v = 0x11223344;
    bgc_swap32( &v );
    printf( "%s %d %08X\n", BGC_VERSION_STRING, BGC_VERSION_MAJOR, v );    /* ... 3 44332211 */
    return 0;
}
```

## Instancias

Una instancia es lo que BGDScript llama proceso. Su primer miembro, `h`, apunta a un `bgc_header` con los campos `id`,
`type`, `frame_percent`, `status`, `saved_status`, `saved_priority`, `father`, `son`, `smallbro`, `bigbro` y `priority`,
todos de 64 bits. `father`, `son`, `smallbro` y `bigbro` son identificadores.

| Constante | Significado |
|---|---|
| `BGC_FIRST_INSTANCE_ID`, `BGC_LAST_INSTANCE_ID` | Rango de los identificadores: 65536 instancias vivas como máximo |
| `BGC_MIN_PRIORITY`, `BGC_MAX_PRIORITY` | Rango de `priority` |
| `BGC_INSTANCE_INHERIT` | `flags` de la descripción: copia (fork) de `father`; `header` trae una copia de la cabecera del padre |
| `BGC_INSTANCE_OWN_HEADER` | La biblioteca libera `header` con `free` al destruir la instancia |
| `BGC_INSTANCE_MANUAL_EXIT` | El llamador gestiona la muerte: `exec` se ejecuta también con la instancia matada o muerta, y no se usa `on_exit` |
| `BGC_SMASK_KILL`, `BGC_SMASK_WAKEUP`, `BGC_SMASK_SLEEP`, `BGC_SMASK_FREEZE` | Bits de `signal_mask`: señales que la instancia ignora |
| `BGC_SMASK_KILL_TREE`, `BGC_SMASK_WAKEUP_TREE`, `BGC_SMASK_SLEEP_TREE`, `BGC_SMASK_FREEZE_TREE` | Lo mismo para las señales enviadas a un árbol |

Las funciones que se asignan a una instancia tienen estos tipos:

```c
typedef int (*bgc_instance_fn)(bgc_instance *obj);

typedef void (*bgc_instance_cb)(bgc_instance *obj);
```

`bgc_instance_get` devuelve la instancia de un identificador, o `NULL`. `bgc_instance_exists` dice si un puntero es una
instancia viva, `bgc_instance_is_alive` si está en ejecución, dormida o congelada, y `bgc_instance_count` cuántas hay.
Las funciones de parentesco devuelven `NULL` si no existe ese pariente; `bgc_instance_son` devuelve el hijo más joven.

```c
bgc_instance *bgc_instance_get(int64_t id);
int bgc_instance_exists(const bgc_instance *obj);
int bgc_instance_is_alive(const bgc_instance *obj);
size_t bgc_instance_count(void);
bgc_instance *bgc_instance_father(const bgc_instance *obj);
bgc_instance *bgc_instance_son(const bgc_instance *obj);
bgc_instance *bgc_instance_bigbro(const bgc_instance *obj);
bgc_instance *bgc_instance_smallbro(const bgc_instance *obj);
```

| Nombre | Qué hace |
|---|---|
| `bgc_instance_get` | La instancia que tiene ese identificador, o `NULL` |
| `bgc_instance_exists` | Devuelve 1 si el puntero es una instancia viva |
| `bgc_instance_is_alive` | Devuelve 1 si la instancia está en ejecución, dormida o congelada |
| `bgc_instance_count` | Cuántas instancias hay |
| `bgc_instance_father` | La instancia que creó a esta, o `NULL` |
| `bgc_instance_son` | El hijo más joven, o `NULL` |
| `bgc_instance_bigbro` | El hermano creado justo antes que esta (mismo padre), o `NULL` |
| `bgc_instance_smallbro` | El hermano creado justo después que esta (mismo padre), o `NULL` |

Todas las instancias, o las de un tipo, se recorren de la más nueva a la más antigua. Para destruir instancias durante el
recorrido, lee antes la siguiente.

```c
bgc_instance *bgc_instance_first(void);
bgc_instance *bgc_instance_next(const bgc_instance *obj);
bgc_instance *bgc_instance_first_by_type(int64_t type);
bgc_instance *bgc_instance_next_by_type(const bgc_instance *obj);
```

| Nombre | Qué hace |
|---|---|
| `bgc_instance_first` | La instancia más nueva: principio del recorrido de todas; `NULL` si no hay |
| `bgc_instance_next` | La siguiente del recorrido (más antigua), o `NULL` al terminar |
| `bgc_instance_first_by_type` | La instancia más nueva de ese tipo, o `NULL` |
| `bgc_instance_next_by_type` | La siguiente del mismo tipo, o `NULL` al terminar |

Un cambio de `h->priority` se aplica al terminar el frame; `bgc_instance_reprioritize` lo aplica en el momento.

```c
void bgc_instance_reprioritize(bgc_instance *obj);
```

| Nombre | Qué hace |
|---|---|
| `bgc_instance_reprioritize` | Aplica ahora un cambio de `h->priority` |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

static int exec( bgc_instance * me ) { ( void ) me; return 100; }

int main( void ) {
    bgc_init( 0 );
    bgc_instance_desc d = { .type = 7, .exec = exec };
    bgc_instance_create( &d );
    bgc_instance_create( &d );
    for ( bgc_instance * i = bgc_instance_first_by_type( 7 ); i; i = bgc_instance_next_by_type( i ) )
        printf( "%lld alive=%d\n", ( long long ) i->h->id, bgc_instance_is_alive( i ) );
    printf( "count %zu\n", bgc_instance_count() );    /* count 2 */
    bgc_shutdown();
    return 0;
}
```

## Hooks de frame y bucle principal

Un hook de frame se ejecuta cada vez que se completa un frame, por prioridad descendente. Los sistemas del motor son
hooks: eventos en 5000, espera del frame en 9500, dibujo en 9000 y ventana en 4700. `bgc_run_frame_hooks` los ejecuta
cuando se le pide. `bgc_quit_requested` vale 1 después de `bgc_quit`, y `bgc_frame_completed` vale 1 mientras se ejecutan
los hooks de un frame completado.

```c
typedef void (*bgc_hook_fn)(void *userdata);
```
```c
int bgc_frame_hook_add(int64_t priority, bgc_hook_fn fn, void *userdata);
void bgc_frame_hook_remove(bgc_hook_fn fn, void *userdata);
void bgc_run_frame_hooks(void);
int bgc_quit_requested(void);
int bgc_frame_completed(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_frame_hook_add` | Registra `fn`, que recibirá `userdata`, con una prioridad. Devuelve 0, o -1 |
| `bgc_frame_hook_remove` | Quita el hook registrado con esa función y ese `userdata` |
| `bgc_run_frame_hooks` | Ejecuta ahora todos los hooks de frame |
| `bgc_quit_requested` | Devuelve 1 después de `bgc_quit` |
| `bgc_frame_completed` | Devuelve 1 mientras se ejecutan los hooks de un frame completado |

`bgc_get_stats` cuenta las pasadas del planificador, las llamadas a `exec` y los frames completados:

```c
typedef struct bgc_stats {
    int64_t passes;
    int64_t execs;
    int64_t frames;
} bgc_stats;
```
```c
void bgc_get_stats(bgc_stats *out);
```

| Nombre | Qué hace |
|---|---|
| `bgc_get_stats` | Copia en `out` los contadores del planificador |

## Eventos

Un **evento** es un aviso del sistema: se pulsó una tecla, se movió el ratón, se pide cerrar la ventana. La capa de
plataforma es la dueña de la cola de eventos del sistema; `bgc_init` la arranca con `BGC_INIT_PLATFORM` o
`BGC_INIT_INPUT`. Todo tipo de evento que no esté habilitado se descarta. El parámetro `type` de estas funciones es **una
de las constantes `BGC_EVENT_...` de la tabla de abajo**. Todo ello se declara en `bgdcore/platform.h`, que
`bgdcore.h` ya incluye.

Cada módulo habilita los suyos (columna "Lo habilita") y consume sus eventos en cada frame: su información se lee con
las variables y funciones del módulo, no de la cola. Los demás están deshabilitados; para usar uno, habilítalo y sácalo
de la cola con `bgc_event_get`, como en el ejemplo.

```c
int bgc_platform_init(void);
void bgc_platform_shutdown(void);
int bgc_platform_is_initialized(void);
void bgc_platform_enable_event(uint32_t type);
void bgc_platform_enable_event_range(uint32_t first, uint32_t last);
int bgc_platform_event_enabled(uint32_t type);
void bgc_platform_pump(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_platform_init` | Arranca los eventos de SDL, instala el filtro y registra el hook que los recoge. Devuelve 0, o -1 |
| `bgc_platform_shutdown` | Quita el filtro y el hook |
| `bgc_platform_is_initialized` | Devuelve 1 si la plataforma está arrancada |
| `bgc_platform_enable_event` | Deja pasar los eventos de ese tipo |
| `bgc_platform_enable_event_range` | Deja pasar los tipos desde `first` hasta `last`, ambos incluidos |
| `bgc_platform_event_enabled` | Devuelve 1 si ese tipo de evento pasa el filtro |
| `bgc_platform_pump` | Recoge los eventos pendientes del sistema y los pone en la cola de SDL |

`bgc_set_auto_hooks( 0 )`, llamada antes de inicializar, hace que la plataforma, la entrada y los temporizadores no
registren hooks de frame, para que el programa llame a cada paso en su propio orden.

```c
void bgc_set_auto_hooks(int on);
```

| Nombre | Qué hace |
|---|---|
| `bgc_set_auto_hooks` | Con 0, los sistemas que se arranquen después no registran sus hooks de frame |

| Tipo | Qué ha pasado | Lo habilita |
|---|---|---|
| `BGC_EVENT_QUIT` | Se pide cerrar el programa (botón de la ventana, señal del sistema) | gráficos |
| `BGC_EVENT_APP_TERMINATING` | El sistema va a terminar la aplicación |  |
| `BGC_EVENT_APP_LOWMEMORY` | El sistema anda escaso de memoria |  |
| `BGC_EVENT_APP_WILLENTERBACKGROUND` | La aplicación va a pasar a segundo plano |  |
| `BGC_EVENT_APP_DIDENTERBACKGROUND` | La aplicación está en segundo plano |  |
| `BGC_EVENT_APP_WILLENTERFOREGROUND` | La aplicación va a volver al primer plano |  |
| `BGC_EVENT_APP_DIDENTERFOREGROUND` | La aplicación ha vuelto al primer plano |  |
| `BGC_EVENT_LOCALECHANGED` | Cambió el idioma o la región del sistema |  |
| `BGC_EVENT_DISPLAY` | Cambió un monitor (conectado, desconectado, girado) |  |
| `BGC_EVENT_WINDOW` | Cambió la ventana: tamaño, foco, minimizada... | gráficos |
| `BGC_EVENT_SYSWM` | Mensaje del sistema de ventanas |  |
| `BGC_EVENT_KEYDOWN` | Se pulsó una tecla | teclado |
| `BGC_EVENT_KEYUP` | Se soltó una tecla | teclado |
| `BGC_EVENT_TEXTEDITING` | Texto a medio componer en un método de entrada |  |
| `BGC_EVENT_TEXTINPUT` | Texto escrito, ya compuesto | teclado |
| `BGC_EVENT_KEYMAPCHANGED` | Cambió la distribución del teclado |  |
| `BGC_EVENT_MOUSEMOTION` | Se movió el ratón | ratón |
| `BGC_EVENT_MOUSEBUTTONDOWN` | Se pulsó un botón del ratón | ratón |
| `BGC_EVENT_MOUSEBUTTONUP` | Se soltó un botón del ratón | ratón |
| `BGC_EVENT_MOUSEWHEEL` | Se giró la rueda | ratón |
| `BGC_EVENT_JOYAXISMOTION` | Se movió un eje de un mando |  |
| `BGC_EVENT_JOYBALLMOTION` | Se movió una bola de un mando |  |
| `BGC_EVENT_JOYHATMOTION` | Se movió una cruceta |  |
| `BGC_EVENT_JOYBUTTONDOWN` | Se pulsó un botón de un mando |  |
| `BGC_EVENT_JOYBUTTONUP` | Se soltó un botón de un mando |  |
| `BGC_EVENT_JOYDEVICEADDED` | Se conectó un mando | mandos |
| `BGC_EVENT_JOYDEVICEREMOVED` | Se desconectó un mando | mandos |
| `BGC_EVENT_JOYBATTERYUPDATED` | Cambió la batería de un mando |  |
| `BGC_EVENT_CONTROLLERAXISMOTION` | Se movió un eje (disposición estándar) |  |
| `BGC_EVENT_CONTROLLERBUTTONDOWN` | Se pulsó un botón (disposición estándar) |  |
| `BGC_EVENT_CONTROLLERBUTTONUP` | Se soltó un botón (disposición estándar) |  |
| `BGC_EVENT_CONTROLLERDEVICEADDED` | Se conectó un mando de disposición estándar |  |
| `BGC_EVENT_CONTROLLERDEVICEREMOVED` | Se desconectó |  |
| `BGC_EVENT_CONTROLLERDEVICEREMAPPED` | Cambió la asignación de sus botones |  |
| `BGC_EVENT_CONTROLLERTOUCHPADDOWN` | Dedo apoyado en el panel táctil del mando |  |
| `BGC_EVENT_CONTROLLERTOUCHPADMOTION` | Dedo que se mueve en el panel táctil del mando |  |
| `BGC_EVENT_CONTROLLERTOUCHPADUP` | Dedo levantado del panel táctil del mando |  |
| `BGC_EVENT_CONTROLLERSENSORUPDATE` | Lectura de un sensor del mando |  |
| `BGC_EVENT_FINGERDOWN` | Un dedo tocó la pantalla | pantalla táctil |
| `BGC_EVENT_FINGERUP` | Un dedo se levantó | pantalla táctil |
| `BGC_EVENT_FINGERMOTION` | Un dedo se movió | pantalla táctil |
| `BGC_EVENT_DOLLARGESTURE` | Se reconoció un gesto dibujado |  |
| `BGC_EVENT_DOLLARRECORD` | Se grabó un gesto |  |
| `BGC_EVENT_MULTIGESTURE` | Gesto de varios dedos (pellizco, giro) |  |
| `BGC_EVENT_CLIPBOARDUPDATE` | Cambió el portapapeles |  |
| `BGC_EVENT_DROPFILE` | Soltaron un archivo sobre la ventana |  |
| `BGC_EVENT_DROPTEXT` | Soltaron un texto sobre la ventana |  |
| `BGC_EVENT_DROPBEGIN` | Empieza un grupo de cosas soltadas |  |
| `BGC_EVENT_DROPCOMPLETE` | Termina el grupo |  |
| `BGC_EVENT_AUDIODEVICEADDED` | Se conectó un dispositivo de audio |  |
| `BGC_EVENT_AUDIODEVICEREMOVED` | Se desconectó |  |
| `BGC_EVENT_SENSORUPDATE` | Lectura de un sensor del dispositivo | sensores |

El último tipo que se puede habilitar es `BGC_EVENT_SENSORUPDATE`: los que vienen después (los del renderer y los de
usuario) no pasan el filtro. `BGC_EVENT_FIRST` y `BGC_EVENT_LAST` son los límites para pedir cualquier tipo.

Un evento es un `bgc_event`, y sus datos se leen en el campo que corresponde a su tipo:

```c
int bgc_event_get(bgc_event *events, int max, uint32_t first, uint32_t last);
int bgc_event_push(bgc_event *event);
void bgc_event_free(bgc_event *event);
```

| Nombre | Qué hace |
|---|---|
| `bgc_event_get` | Saca de la cola hasta `max` eventos con un tipo entre `first` y `last` (`BGC_EVENT_FIRST` y `BGC_EVENT_LAST`: cualquiera). Devuelve cuántos, o negativo si falla |
| `bgc_event_push` | Mete un evento en la cola: 1 si entra, 0 si su tipo no está habilitado, negativo si falla |
| `bgc_event_free` | Libera lo que un evento lleva consigo (el texto de `BGC_EVENT_DROPFILE` y `BGC_EVENT_DROPTEXT`) |

| Campo | Significado |
|---|---|
| `type` | Tipo del evento: `BGC_EVENT_...` |
| `key.keysym.sym`, `key.keysym.scancode`, `key.keysym.mod` | Teclado: tecla (`BGC_KEYCODE_...`), posición (`BGC_SCANCODE_...`) y modificadores (`BGC_MOD_...`) |
| `key.state`, `key.repeat` | `BGC_PRESSED` o `BGC_RELEASED`; distinto de 0 si es repetición |
| `text.text` | Texto escrito, en UTF-8 |
| `motion.x`, `motion.y`, `motion.xrel`, `motion.yrel` | Posición del ratón y cuánto se movió |
| `button.button`, `button.state`, `button.x`, `button.y` | Botón (`BGC_MOUSE_BUTTON_...`), estado y posición |
| `wheel.x`, `wheel.y` | Giro de la rueda |
| `window.event`, `window.data1`, `window.data2` | `BGC_WINDOWEVENT_...` y sus datos |
| `display.event` | `BGC_DISPLAYEVENT_...` |
| `jaxis.which`, `jaxis.axis`, `jaxis.value` | Mando, eje y valor (-32768 a 32767) |
| `jbutton.which`, `jbutton.button`, `jbutton.state` | Mando, botón y estado |
| `jhat.which`, `jhat.hat`, `jhat.value` | Mando, cruceta y posición (`BGC_JOY_HAT_...`) |
| `jdevice.which` | Mando conectado o desconectado |
| `caxis.which`, `caxis.axis`, `caxis.value` | Disposición estándar: el eje es `BGC_JOY_AXIS_...` menos `BGC_JOY_BUTTON_MAX` |
| `cbutton.which`, `cbutton.button`, `cbutton.state` | Disposición estándar: el botón es `BGC_JOY_BUTTON_...` menos `BGC_JOY_MAPPING_BASE` |
| `tfinger.fingerId`, `tfinger.x`, `tfinger.y`, `tfinger.pressure` | Dedo, posición (0 a 1) y presión |
| `drop.file` | Ruta o texto soltado; se libera con `bgc_event_free` |
| `sensor.data` | Lectura del sensor |

Los valores de `window.event`:

| Constante | Significado |
|---|---|
| `BGC_WINDOWEVENT_NONE` | Ninguno |
| `BGC_WINDOWEVENT_SHOWN` | La ventana se ha mostrado |
| `BGC_WINDOWEVENT_HIDDEN` | Se ha ocultado |
| `BGC_WINDOWEVENT_EXPOSED` | Hay que redibujarla |
| `BGC_WINDOWEVENT_MOVED` | Se ha movido (`data1`, `data2`: posición) |
| `BGC_WINDOWEVENT_RESIZED` | El usuario o el sistema cambió su tamaño (`data1`, `data2`: ancho y alto) |
| `BGC_WINDOWEVENT_SIZE_CHANGED` | Cambió de tamaño, por cualquier causa |
| `BGC_WINDOWEVENT_MINIMIZED` | Minimizada |
| `BGC_WINDOWEVENT_MAXIMIZED` | Maximizada |
| `BGC_WINDOWEVENT_RESTORED` | Restaurada |
| `BGC_WINDOWEVENT_ENTER` | El ratón entró en la ventana |
| `BGC_WINDOWEVENT_LEAVE` | El ratón salió |
| `BGC_WINDOWEVENT_FOCUS_GAINED` | Ganó el foco del teclado |
| `BGC_WINDOWEVENT_FOCUS_LOST` | Lo perdió |
| `BGC_WINDOWEVENT_CLOSE` | Se pide cerrarla |
| `BGC_WINDOWEVENT_TAKE_FOCUS` | El sistema le ofrece el foco |
| `BGC_WINDOWEVENT_HIT_TEST` | Prueba de zona de la ventana sin borde |
| `BGC_WINDOWEVENT_ICCPROF_CHANGED` | Cambió el perfil de color del monitor |
| `BGC_WINDOWEVENT_DISPLAY_CHANGED` | Pasó a otro monitor |

Los de `display.event`:

| Constante | Significado |
|---|---|
| `BGC_DISPLAYEVENT_NONE` | Ninguno |
| `BGC_DISPLAYEVENT_ORIENTATION` | Cambió la orientación |
| `BGC_DISPLAYEVENT_CONNECTED` | Se conectó un monitor |
| `BGC_DISPLAYEVENT_DISCONNECTED` | Se desconectó |
| `BGC_DISPLAYEVENT_MOVED` | Cambió su posición |

Botones del ratón y estado de teclas y botones:

| Constante | Significado |
|---|---|
| `BGC_MOUSE_BUTTON_LEFT` | Izquierdo |
| `BGC_MOUSE_BUTTON_MIDDLE` | Central |
| `BGC_MOUSE_BUTTON_RIGHT` | Derecho |
| `BGC_MOUSE_BUTTON_X1` | Primer botón lateral |
| `BGC_MOUSE_BUTTON_X2` | Segundo botón lateral |
| `BGC_PRESSED` | Estado: pulsado |
| `BGC_RELEASED` | Estado: suelto |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

int main( int argc, char ** argv ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_PLATFORM };
    bgc_init( &cfg );
    bgc_platform_enable_event( BGC_EVENT_CLIPBOARDUPDATE );
    bgc_event e = { .type = BGC_EVENT_CLIPBOARDUPDATE };
    bgc_event_push( &e );
    while ( bgc_event_get( &e, 1, BGC_EVENT_CLIPBOARDUPDATE, BGC_EVENT_CLIPBOARDUPDATE ) > 0 ) {
        printf( "%s\n", e.type == BGC_EVENT_CLIPBOARDUPDATE ? "clipboard" : "other" );    /* clipboard */
        bgc_event_free( &e );
    }
    printf( "%d %d\n", bgc_platform_event_enabled( BGC_EVENT_CLIPBOARDUPDATE ),
            bgc_platform_event_enabled( BGC_EVENT_DROPFILE ) );    /* 1 0 */
    bgc_shutdown();
    return 0;
}
```

## Errores

Un error de ejecución que lanza la biblioteca o un módulo no termina el programa: queda pendiente hasta que el programa que
se ejecuta lo trata (`ONERROR` en BGDScript). El que sigue pendiente al terminar el frame es fatal. Los códigos de error son:

| Constante | Significado |
|---|---|
| `BGC_ERR_NONE` | No hay error |
| `BGC_ERR_DIV_ZERO` | División o módulo por cero |
| `BGC_ERR_NO_PROCESS` | Se usó un proceso que no existe |
| `BGC_ERR_UNKNOWN` | Error interno desconocido |
| `BGC_ERR_STACK` | La pila de llamadas se agotó |
| `BGC_ERR_OTHER` | Cualquier otro error de una función |
| `BGC_ERR_NULL_POINTER` | Se accedió a través de un puntero nulo (lo generan los programas BGDScript; la biblioteca no lo lanza por sí sola) |


`bgc_rt_error_raise` registra un error, lo deja pendiente y devuelve 1; quien la llama abandona la operación.
`bgc_rt_error_set` registra el código y el mensaje sin dejarlo pendiente. `bgc_rt_error_code` y `bgc_rt_error_message`
dan el último. `bgc_rt_error_flush` termina el programa si hay uno pendiente, con el mensaje por la salida de errores y
estado de salida 0.

```c
int bgc_rt_error_raise(int64_t code, const char *message);
void bgc_rt_error_set(int64_t code, const char *message);
int64_t bgc_rt_error_code(void);
const char *bgc_rt_error_message(void);
int bgc_rt_error_pending(void);
void bgc_rt_error_clear_pending(void);
void bgc_rt_error_flush(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_rt_error_raise` | Registra el error, lo deja pendiente y devuelve 1 |
| `bgc_rt_error_set` | Registra el código y el mensaje sin dejar el error pendiente |
| `bgc_rt_error_code` | El código del último error (`BGC_ERR_...` de la tabla de arriba) |
| `bgc_rt_error_message` | El mensaje del último error |
| `bgc_rt_error_pending` | Devuelve 1 si hay un error sin tratar |
| `bgc_rt_error_clear_pending` | Marca el error como tratado; la llama quien lo trata |
| `bgc_rt_error_flush` | Si hay un error pendiente, escribe su mensaje y termina el programa |

`bgc_fatal_message` escribe un mensaje fatal en la salida de errores y en la función de informe de la plataforma, si la
hay. No termina el programa.

```c
void bgc_fatal_message(const char *message);
void bgc_fatal_set_report(void (*report)(const char *message));
```

| Nombre | Qué hace |
|---|---|
| `bgc_fatal_message` | Escribe un mensaje fatal; no termina el programa |
| `bgc_fatal_set_report` | Función que recibe además los mensajes fatales (`NULL`, ninguna) |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/rterror.h>

int main( void ) {
    bgc_rt_error_raise( BGC_ERR_OTHER, "no such level" );
    if ( bgc_rt_error_pending() ) {
        printf( "%d %s\n", ( int ) bgc_rt_error_code(), bgc_rt_error_message() );    /* 5 no such level */
        bgc_rt_error_clear_pending();
    }
    return 0;
}
```

## Temporizadores

`bgc_timers` son los contadores que BGDScript ve como `timer[]`. `bgc_timers_advance` los pone al día; lo hace el hook de
frame. `bgc_timers_reset` los pone a cero. Mientras `bgc_timers_hold` no sea cero, están parados. `bgc_timers_bind` hace que
la biblioteca cuente en un array del llamador, de `BGC_MAX_TIMERS` valores; con `NULL` vuelve al suyo.

```c
extern int bgc_timers_hold;
void bgc_timers_bind(int64_t *array);
void bgc_timers_reset(void);
void bgc_timers_advance(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_timers_hold` | Variable: mientras no sea 0, los temporizadores están parados |
| `bgc_timers_bind` | Cuenta en un array del llamador de `BGC_MAX_TIMERS` valores; `NULL` vuelve al de la biblioteca |
| `bgc_timers_reset` | Pone los temporizadores a cero |
| `bgc_timers_advance` | Pone los temporizadores al día; lo hace el hook de frame |

## Cadenas

Las cadenas normales de C sirven en todas las funciones de la biblioteca. `nstring.h` añade cadenas con contador de
referencias, que el código nativo usa para las variables `string` de BGDScript. Una cadena nueva tiene el contador a 0;
`bgc_nstr_use` suma una referencia y `bgc_nstr_discard` quita una, y libera la cadena cuando no queda ninguna. El
identificador de una cadena es su puntero convertido a `int64_t`.

```c
char *bgc_nstr_alloc(size_t len);
char *bgc_nstr_dup(const char *s);
char *bgc_nstr_dupn(const char *s, size_t n);
char *bgc_nstr_cat(const char *a, const char *b);
char *bgc_nstr_adopt(char *malloced);
void bgc_nstr_use(int64_t id);
void bgc_nstr_discard(int64_t id);
```

| Nombre | Qué hace |
|---|---|
| `bgc_nstr_alloc` | Cadena nueva de `len` caracteres, con el 0 final ya puesto y el contenido sin inicializar. Sin memoria, termina el programa |
| `bgc_nstr_dup` | Cadena nueva con la copia de `s` (`NULL` es la cadena vacía) |
| `bgc_nstr_dupn` | Cadena nueva con los `n` primeros caracteres de `s` |
| `bgc_nstr_cat` | Cadena nueva con `a` seguida de `b` (`NULL` es la cadena vacía) |
| `bgc_nstr_adopt` | Cadena nueva con la copia de un texto obtenido con `malloc`, que queda liberado |
| `bgc_nstr_use` | Suma una referencia a la cadena |
| `bgc_nstr_discard` | Quita una referencia; sin ninguna, la cadena se libera |

`bgc_nstr_adopt` copia un texto obtenido con `malloc`, como el resultado de las funciones de `text.h`, y libera el
original. `bgc_nstr_pool` registra un bloque con los literales de un programa: cualquier puntero dentro de él es una cadena
permanente. `bgc_nstr_valid`, `bgc_nstr_refs` y `bgc_nstr_live` las inspeccionan.

```c
void bgc_nstr_pool(const char *start, size_t size);
int bgc_nstr_valid(const void *p);
uint32_t bgc_nstr_refs(const void *p);
int64_t bgc_nstr_live(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_nstr_pool` | Declara un bloque de `size` bytes con literales: lo que apunte dentro nunca se libera |
| `bgc_nstr_valid` | Devuelve 1 si el puntero es una cadena de este sistema |
| `bgc_nstr_refs` | El contador de referencias de la cadena |
| `bgc_nstr_live` | Cuántas cadenas están reservadas |

Cada cadena lleva delante de sus caracteres un `bgc_nstr_hdr`, con el contador y la marca `BGC_NSTR_MAGIC`; el contador
`BGC_NSTR_IMMORTAL` es el de una cadena que nunca se libera.

```c
typedef struct bgc_nstr_hdr { uint32_t rc; uint32_t magic; } bgc_nstr_hdr;
```

`bgc_text_has_utf8` vale 1 si el texto tiene al menos una secuencia UTF-8 de varios bytes.

```c
int bgc_text_has_utf8(const char *s);
```

| Nombre | Qué hace |
|---|---|
| `bgc_text_has_utf8` | Devuelve 1 si el texto tiene alguna secuencia UTF-8 de varios bytes |

```c
#include <stdio.h>
#include <stdint.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/nstring.h>
#include <bgdcore/text.h>

int main( void ) {
    char * s = bgc_nstr_cat( "level ", "one" );
    bgc_nstr_use( ( int64_t )( intptr_t ) s );
    printf( "%s %u %d\n", s, bgc_nstr_refs( s ), bgc_text_has_utf8( s ) );    /* level one 1 0 */
    bgc_nstr_discard( ( int64_t )( intptr_t ) s );
    printf( "%lld\n", ( long long ) bgc_nstr_live() );    /* 0 */
    return 0;
}
```

## Expresiones regulares

`strregex.h` es lo que usa `regex` de BGDScript; guarda hasta `BGC_REGEX_MAX_GROUPS` grupos. Por debajo, `regex.h` es el
motor de GNU con sus dos interfaces.

### Interfaz POSIX

`bgc_regcomp` compila un patrón en un `bgc_regex_t`, `bgc_regexec` lo busca, `bgc_regerror` da el texto de un error y
`bgc_regfree` lo libera. Si `bgc_regcomp` falla no hay nada que liberar. Cada `bgc_regmatch_t` tiene el principio
(`rm_so`) y el final (`rm_eo`) de un grupo, como posiciones `bgc_regoff_t`.

```c
int bgc_regcomp(bgc_regex_t *preg, const char *pattern, int cflags);
int bgc_regexec(const bgc_regex_t *preg, const char *string, size_t nmatch, bgc_regmatch_t pmatch[], int eflags);
size_t bgc_regerror(int errcode, const bgc_regex_t *preg, char *errbuf, size_t errbuf_size);
void bgc_regfree(bgc_regex_t *preg);
```

| Nombre | Qué hace |
|---|---|
| `bgc_regcomp` | Compila un patrón con las opciones de la tabla de abajo. Devuelve `BGC_REG_NOERROR` o un código de error |
| `bgc_regexec` | Busca el patrón compilado en un texto y rellena los grupos. Devuelve `BGC_REG_NOERROR` si lo encuentra, `BGC_REG_NOMATCH` si no |
| `bgc_regerror` | Escribe en `errbuf` el texto de un código de error y devuelve el tamaño que hace falta |
| `bgc_regfree` | Libera un patrón compilado |
```c
typedef struct
{
  bgc_regoff_t rm_so;
  bgc_regoff_t rm_eo;
} bgc_regmatch_t;
```

| Opción | Significado |
|---|---|
| `BGC_REG_EXTENDED` | Sintaxis extendida |
| `BGC_REG_ICASE` | No distinguir mayúsculas |
| `BGC_REG_NEWLINE` | Las anclas funcionan en los saltos de línea |
| `BGC_REG_NOSUB` | Solo decir si coincide |
| `BGC_REG_NOTBOL`, `BGC_REG_NOTEOL` | El principio, o el final, del texto no es principio ni fin de línea |

Los resultados son del tipo `bgc_reg_errcode_t`:

| Constante | Significado |
|---|---|
| `BGC_REG_NOERROR` | Correcto |
| `BGC_REG_NOMATCH` | No hay coincidencia |
| `BGC_REG_BADPAT` | Patrón incorrecto |
| `BGC_REG_ECOLLATE` | Elemento de ordenación incorrecto |
| `BGC_REG_ECTYPE` | Nombre de clase de caracteres incorrecto |
| `BGC_REG_EESCAPE` | Barra invertida al final |
| `BGC_REG_ESUBREG` | Referencia atrás a un grupo que no existe |
| `BGC_REG_EBRACK` | Corchetes sin cerrar |
| `BGC_REG_EPAREN` | Paréntesis sin cerrar |
| `BGC_REG_EBRACE` | Llaves sin cerrar |
| `BGC_REG_BADBR` | Contenido de `{}` incorrecto |
| `BGC_REG_ERANGE` | Rango de caracteres incorrecto |
| `BGC_REG_ESPACE` | Sin memoria |
| `BGC_REG_BADRPT` | Repetición sin nada delante |
| `BGC_REG_EEND` | El patrón terminó antes de tiempo |
| `BGC_REG_ESIZE` | Patrón compilado demasiado grande |
| `BGC_REG_ERPAREN` | Paréntesis de cierre sin abrir |

```c
#include <stdio.h>
#include <bgdcore/regex.h>

int main( void ) {
    bgc_regex_t re;
    bgc_regmatch_t m[2];
    if ( bgc_regcomp( &re, "level ([0-9]+)", BGC_REG_EXTENDED ) ) return 1;
    const char * s = "go to level 12";
    if ( !bgc_regexec( &re, s, 2, m, 0 ) ) printf( "%.*s\n", ( int )( m[1].rm_eo - m[1].rm_so ), s + m[1].rm_so );    /* 12 */
    bgc_regfree( &re );
    return 0;
}
```

### Interfaz GNU

La sintaxis se elige con `bgc_re_set_syntax`, que fija `bgc_re_syntax_options` (de tipo `bgc_reg_syntax_t`).
`bgc_re_compile_pattern` devuelve `NULL` o un mensaje de error. `bgc_re_search` busca una coincidencia a partir de una
posición, `bgc_re_match` solo en esa posición; las formas `_2` trabajan sobre un texto partido en dos. Los grupos vuelven
en un `struct bgc_re_registers` con `num_regs`, `start` y `end`.

```c
bgc_reg_syntax_t bgc_re_set_syntax(bgc_reg_syntax_t syntax);
extern bgc_reg_syntax_t bgc_re_syntax_options;
const char *bgc_re_compile_pattern(const char *pattern, int length, struct bgc_re_pattern_buffer *buffer);
int bgc_re_compile_fastmap(struct bgc_re_pattern_buffer *buffer);
int bgc_re_search(struct bgc_re_pattern_buffer *buffer, const char *string, int length, int start, int range, struct bgc_re_registers *regs);
int bgc_re_search_2(struct bgc_re_pattern_buffer *buffer, const char *string1, int length1, const char *string2, int length2, int start, int range, struct bgc_re_registers *regs, int stop);
int bgc_re_match(struct bgc_re_pattern_buffer *buffer, const char *string, int length, int start, struct bgc_re_registers *regs);
int bgc_re_match_2(struct bgc_re_pattern_buffer *buffer, const char *string1, int length1, const char *string2, int length2, int start, struct bgc_re_registers *regs, int stop);
void bgc_re_set_registers(struct bgc_re_pattern_buffer *buffer, struct bgc_re_registers *regs, unsigned num_regs, bgc_regoff_t *starts, bgc_regoff_t *ends);
```

| Nombre | Qué hace |
|---|---|
| `bgc_re_set_syntax` | Fija la sintaxis de los patrones siguientes y devuelve la anterior |
| `bgc_re_syntax_options` | Variable con la sintaxis en uso |
| `bgc_re_compile_pattern` | Compila `length` caracteres del patrón. Devuelve `NULL`, o el mensaje de error |
| `bgc_re_compile_fastmap` | Prepara la tabla de caracteres iniciales que acelera las búsquedas. Devuelve 0, o -2 |
| `bgc_re_search` | Busca desde `start`, probando `range` posiciones (negativo, hacia atrás). Devuelve la posición, -1 si no está, -2 si falla |
| `bgc_re_search_2` | Como `bgc_re_search`, sobre un texto partido en dos trozos; no busca más allá de `stop` |
| `bgc_re_match` | Prueba a coincidir justo en `start`. Devuelve los caracteres que coinciden, -1 si no coincide, -2 si falla |
| `bgc_re_match_2` | Como `bgc_re_match`, sobre un texto partido en dos trozos |
| `bgc_re_set_registers` | Da al patrón los arrays `starts` y `ends`, de `num_regs` elementos, para los grupos |

`bgc_re_max_steps` limita los pasos de una búsqueda (67108864 por defecto, 0 sin límite); al pasarlo, devuelve -2.

```c
extern long bgc_re_max_steps;
```

| Nombre | Qué hace |
|---|---|
| `bgc_re_max_steps` | Variable con el máximo de pasos de una búsqueda |

`bgc_re_comp` y `bgc_re_exec` son la antigua interfaz BSD, con un solo patrón global.

```c
char *bgc_re_comp(const char *);
int bgc_re_exec(const char *);
```

| Nombre | Qué hace |
|---|---|
| `bgc_re_comp` | Interfaz BSD: compila el patrón global. Devuelve `NULL`, o el mensaje de error |
| `bgc_re_exec` | Interfaz BSD: devuelve 1 si el texto coincide con el patrón global |

`BGC_RE_NREGS` es el tamaño mínimo del array de grupos, `BGC_RE_DUP_MAX` el mayor número de repeticiones de un intervalo y
`BGC_RE_EXACTN_VALUE` un código de operación del patrón compilado. Los valores del campo `regs_allocated` son
`BGC_REGS_UNALLOCATED`, `BGC_REGS_REALLOCATE` y `BGC_REGS_FIXED`.

La sintaxis es un conjunto de bits:

| Bit | Efecto si está puesto |
|---|---|
| `BGC_RE_BACKSLASH_ESCAPE_IN_LISTS` | `\` escapa dentro de `[...]` |
| `BGC_RE_BK_PLUS_QM` | Los operadores son `\+` y `\?` |
| `BGC_RE_CHAR_CLASSES` | `[:alpha:]` y las demás clases |
| `BGC_RE_CONTEXT_INDEP_ANCHORS` | `^` y `$` son siempre anclas |
| `BGC_RE_CONTEXT_INDEP_OPS` | `*`, `+`, `?` son siempre operadores |
| `BGC_RE_CONTEXT_INVALID_OPS` | Son un error al principio de una expresión |
| `BGC_RE_DOT_NEWLINE` | `.` coincide con el salto de línea |
| `BGC_RE_DOT_NOT_NULL` | `.` no coincide con NUL |
| `BGC_RE_HAT_LISTS_NOT_NEWLINE` | `[^...]` no coincide con el salto de línea |
| `BGC_RE_INTERVALS` | Intervalos `{m,n}` |
| `BGC_RE_LIMITED_OPS` | No hay `+`, `?` ni `\|` |
| `BGC_RE_NEWLINE_ALT` | El salto de línea separa alternativas |
| `BGC_RE_NO_BK_BRACES` | `{...}` es un intervalo sin barras invertidas |
| `BGC_RE_NO_BK_PARENS` | `(...)` es un grupo |
| `BGC_RE_NO_BK_REFS` | `\1` no es una referencia atrás |
| `BGC_RE_NO_BK_VBAR` | La barra vertical es el operador de alternativa |
| `BGC_RE_NO_EMPTY_RANGES` | Un rango como `[z-a]` es un error |
| `BGC_RE_UNMATCHED_RIGHT_PAREN_ORD` | Un `)` suelto es texto |
| `BGC_RE_NO_POSIX_BACKTRACKING` | Parar en la primera coincidencia |
| `BGC_RE_NO_GNU_OPS` | Sin operadores de GNU |
| `BGC_RE_DEBUG` | Depuración |
| `BGC_RE_INVALID_INTERVAL_ORD` | Un intervalo mal formado es texto |

Las combinaciones habituales, que se pasan a `bgc_re_set_syntax`:

| Constante | Significado |
|---|---|
| `BGC_RE_SYNTAX_EMACS` | Como el editor Emacs |
| `BGC_RE_SYNTAX_AWK` | Como `awk` |
| `BGC_RE_SYNTAX_POSIX_AWK` | Como `awk` según POSIX |
| `BGC_RE_SYNTAX_GREP` | Como `grep` |
| `BGC_RE_SYNTAX_EGREP` | Como `egrep` |
| `BGC_RE_SYNTAX_POSIX_EGREP` | Como `grep -E` según POSIX |
| `BGC_RE_SYNTAX_ED` | Como el editor `ed` |
| `BGC_RE_SYNTAX_SED` | Como `sed` |
| `BGC_RE_SYNTAX_POSIX_BASIC` | Sintaxis básica de POSIX |
| `BGC_RE_SYNTAX_POSIX_MINIMAL_BASIC` | La básica de POSIX sin extensiones |
| `BGC_RE_SYNTAX_POSIX_EXTENDED` | Sintaxis extendida de POSIX |
| `BGC_RE_SYNTAX_POSIX_MINIMAL_EXTENDED` | La extendida de POSIX sin extensiones |

## Caracteres

`xctype.h` clasifica y convierte caracteres Latin-1 con tablas. `bgc_ctype_init` las rellena (la llama `bgc_init`).

```c
void bgc_ctype_init(void);
extern char bgc_c_type[256];
extern unsigned char bgc_c_upper[256];
extern unsigned char bgc_c_lower[256];
```

| Nombre | Qué hace |
|---|---|
| `bgc_ctype_init` | Rellena las tablas de caracteres; la llama `bgc_init` |
| `bgc_c_type` | Tabla: los bits `BGC_CTYPE_...` de cada uno de los 256 caracteres |
| `bgc_c_upper` | Tabla: la mayúscula de cada carácter |
| `bgc_c_lower` | Tabla: la minúscula de cada carácter |

`BGC_TOUPPER` y `BGC_TOLOWER` convierten un carácter a mayúscula y a minúscula. Los bits de cada carácter:

| Bit de `bgc_c_type` | Macro que lo comprueba | Significado |
|---|---|---|
| `BGC_CTYPE_ALPHA` | `BGC_ISALPHA` | Letra |
| `BGC_CTYPE_NUM` | `BGC_ISNUM` | Dígito |
| `BGC_CTYPE_ALNUM` | `BGC_ISALNUM` | Letra o dígito |
| `BGC_CTYPE_SPACE` | `BGC_ISSPACE` | Espacio en blanco |
| `BGC_CTYPE_XNUM` | `BGC_ISXNUM` | Dígito hexadecimal |
| `BGC_CTYPE_WORDCHAR` | `BGC_ISWORDCHAR` | Puede formar parte de un identificador |
| `BGC_CTYPE_WORDFIRST` | `BGC_ISWORDFIRST` | Puede empezar un identificador |

Las otras dos tablas traducen entre la página de códigos 850 y Latin-1.

```c
extern unsigned char bgc_cp850_to_iso8859_1[256];
extern unsigned char bgc_iso8859_1_to_cp850[256];
unsigned char bgc_cp850_to_latin1(unsigned char c);
int bgc_utf8_to_iso8859_1(unsigned char *in, int inlen, unsigned char *out, int outlen);
```

| Nombre | Qué hace |
|---|---|
| `bgc_cp850_to_iso8859_1` | Tabla de la página de códigos 850 a Latin-1 |
| `bgc_iso8859_1_to_cp850` | Tabla de Latin-1 a la página de códigos 850 |
| `bgc_cp850_to_latin1` | El carácter Latin-1 de un carácter de la página 850 |
| `bgc_utf8_to_iso8859_1` | Convierte `inlen` bytes UTF-8 a Latin-1, con un máximo de `outlen` caracteres. Devuelve cuántos escribió |

`bgc_utf8_to_iso8859_1` escribe como máximo `outlen` caracteres y un NUL final, y devuelve cuántos escribió.

## Archivos

Un archivo se abre con `gzopen` salvo que el modo acabe en `0` (`"rb0"`, `"wb0"`): al leer sirve para archivos planos y
gzip, y al escribir sin el `0` produce gzip. `BGC_PATH_SEP` es el separador de carpetas del sistema como cadena,
`BGC_PATH_CHAR_SEP` como carácter y `BGC_PATH_CHAR_ISEP` el otro, que también se acepta.

`bgc_file_close` acepta `NULL`. `bgc_file_opened_count` es el número de archivos abiertos.

```c
void bgc_file_close(bgc_file *fp);
int bgc_file_opened_count(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_close` | Cierra un archivo; admite `NULL` |
| `bgc_file_opened_count` | Cuántos archivos hay abiertos |

Las lecturas y escrituras con tipo usan orden little-endian en todas las plataformas. Las de un solo valor devuelven los
bytes transferidos:

```c
int bgc_file_readSint8 (bgc_file *fp, int8_t *buffer);
int bgc_file_readUint8 (bgc_file *fp, uint8_t *buffer);
int bgc_file_readSint16(bgc_file *fp, int16_t *buffer);
int bgc_file_readUint16(bgc_file *fp, uint16_t *buffer);
int bgc_file_readSint32(bgc_file *fp, int32_t *buffer);
int bgc_file_readUint32(bgc_file *fp, uint32_t *buffer);
int bgc_file_readUint64(bgc_file *fp, uint64_t *buffer);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_readSint8` | Lee un entero de 8 bits con signo. Devuelve los bytes leídos |
| `bgc_file_readUint8` | Lee un entero de 8 bits sin signo. Devuelve los bytes leídos |
| `bgc_file_readSint16` | Lee un entero de 16 bits con signo. Devuelve los bytes leídos |
| `bgc_file_readUint16` | Lee un entero de 16 bits sin signo. Devuelve los bytes leídos |
| `bgc_file_readSint32` | Lee un entero de 32 bits con signo. Devuelve los bytes leídos |
| `bgc_file_readUint32` | Lee un entero de 32 bits sin signo. Devuelve los bytes leídos |
| `bgc_file_readUint64` | Lee un entero de 64 bits sin signo. Devuelve los bytes leídos |
```c
int bgc_file_writeSint8 (bgc_file *fp, const int8_t *buffer);
int bgc_file_writeUint8 (bgc_file *fp, const uint8_t *buffer);
int bgc_file_writeSint16(bgc_file *fp, const int16_t *buffer);
int bgc_file_writeUint16(bgc_file *fp, const uint16_t *buffer);
int bgc_file_writeUint32(bgc_file *fp, const uint32_t *buffer);
int bgc_file_writeUint64(bgc_file *fp, const uint64_t *buffer);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_writeSint8` | Escribe un entero de 8 bits con signo. Devuelve los bytes escritos |
| `bgc_file_writeUint8` | Escribe un entero de 8 bits sin signo. Devuelve los bytes escritos |
| `bgc_file_writeSint16` | Escribe un entero de 16 bits con signo. Devuelve los bytes escritos |
| `bgc_file_writeUint16` | Escribe un entero de 16 bits sin signo. Devuelve los bytes escritos |
| `bgc_file_writeUint32` | Escribe un entero de 32 bits sin signo. Devuelve los bytes escritos |
| `bgc_file_writeUint64` | Escribe un entero de 64 bits sin signo. Devuelve los bytes escritos |

Las de arrays devuelven los elementos transferidos (las de 8 bits, los bytes):

```c
int bgc_file_readSint8A (bgc_file *fp, int8_t *buffer, int n);
int bgc_file_readUint8A (bgc_file *fp, uint8_t *buffer, int n);
int bgc_file_readSint16A (bgc_file *fp, int16_t *buffer, int n);
int bgc_file_readSint32A (bgc_file *fp, int32_t *buffer, int n);
int bgc_file_readUint32A (bgc_file *fp, uint32_t *buffer, int n);
int bgc_file_readUint64A (bgc_file *fp, uint64_t *buffer, int n);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_readSint8A` | Lee `n` valores (entero de 8 bits con signo cada uno). Devuelve los bytes leídos |
| `bgc_file_readUint8A` | Lee `n` valores (entero de 8 bits sin signo cada uno). Devuelve los bytes leídos |
| `bgc_file_readSint16A` | Lee `n` valores (entero de 16 bits con signo cada uno). Devuelve los elementos leídos |
| `bgc_file_readSint32A` | Lee `n` valores (entero de 32 bits con signo cada uno). Devuelve los elementos leídos |
| `bgc_file_readUint32A` | Lee `n` valores (entero de 32 bits sin signo cada uno). Devuelve los elementos leídos |
| `bgc_file_readUint64A` | Lee `n` valores (entero de 64 bits sin signo cada uno). Devuelve los elementos leídos |
```c
int bgc_file_writeSint8A (bgc_file *fp, const int8_t *buffer, int n);
int bgc_file_writeUint8A (bgc_file *fp, const uint8_t *buffer, int n);
int bgc_file_writeSint16A(bgc_file *fp, const int16_t *buffer, int n);
int bgc_file_writeUint16A(bgc_file *fp, const uint16_t *buffer, int n);
int bgc_file_writeSint32A(bgc_file *fp, const int32_t *buffer, int n);
int bgc_file_writeUint32A(bgc_file *fp, const uint32_t *buffer, int n);
int bgc_file_writeUint64A(bgc_file *fp, const uint64_t *buffer, int n);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_writeSint8A` | Escribe `n` valores (entero de 8 bits con signo cada uno). Devuelve los bytes escritos |
| `bgc_file_writeUint8A` | Escribe `n` valores (entero de 8 bits sin signo cada uno). Devuelve los bytes escritos |
| `bgc_file_writeSint16A` | Escribe `n` valores (entero de 16 bits con signo cada uno). Devuelve los elementos escritos |
| `bgc_file_writeUint16A` | Escribe `n` valores (entero de 16 bits sin signo cada uno). Devuelve los elementos escritos |
| `bgc_file_writeSint32A` | Escribe `n` valores (entero de 32 bits con signo cada uno). Devuelve los elementos escritos |
| `bgc_file_writeUint32A` | Escribe `n` valores (entero de 32 bits sin signo cada uno). Devuelve los elementos escritos |
| `bgc_file_writeUint64A` | Escribe `n` valores (entero de 64 bits sin signo cada uno). Devuelve los elementos escritos |

`bgc_file_qputs` escribe una línea con los saltos de línea y las barras invertidas escapados; `bgc_file_qgets` la lee y
quita el salto de línea final.

```c
int bgc_file_qgets(bgc_file *fp, char *buffer, int len);
int bgc_file_qputs(bgc_file *fp, const char *buffer);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_qgets` | Lee una línea de como máximo `len` caracteres, deshace los escapes y quita el salto de línea |
| `bgc_file_qputs` | Escribe una línea con los saltos de línea y las barras invertidas escapados |

Un archivo abierto para leer que no está en el disco se busca entre los empaquetados y después, por su nombre base, en las
carpetas añadidas con `bgc_file_addp` (126 como máximo). `bgc_xfile_init` reserva sitio para los empaquetados, una vez, y
`bgc_file_add_xfile` registra uno: `size` bytes en la posición `offset` del archivo `stubname`. Devuelve 0, o -1.

```c
void bgc_file_addp(const char *path);
void bgc_xfile_init(int maxfiles);
int bgc_file_add_xfile(bgc_file *fp, const char *stubname, long offset, const char *name, int size);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_addp` | Añade una carpeta donde buscar los archivos que se abren para leer |
| `bgc_xfile_init` | Reserva sitio para `maxfiles` archivos empaquetados; se llama una vez |
| `bgc_file_add_xfile` | Registra un archivo empaquetado dentro de otro. Devuelve 0, o -1 |

`bgc_path_full` da la ruta absoluta, y `bgc_path_whereis` la carpeta de `$PATH` que contiene un archivo; las dos devuelven
memoria que se libera con `free`, o `NULL`. `bgc_file_set_working_directory` fija en PS3 la carpeta de la que parten las
rutas relativas, y no hace nada en las demás.

```c
char *bgc_path_full(const char *rel_path);
char *bgc_path_whereis(const char *filename);
void bgc_file_set_working_directory(const char *dir);
```

| Nombre | Qué hace |
|---|---|
| `bgc_path_full` | La ruta absoluta, en memoria que se libera con `free`, o `NULL` |
| `bgc_path_whereis` | La carpeta de `$PATH` que contiene el archivo, en memoria que se libera con `free`, o `NULL` |
| `bgc_file_set_working_directory` | En PS3, fija la carpeta de la que parten las rutas relativas; en el resto no hace nada |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/file.h>

int main( void ) {
    int32_t values[3] = { 1, 2, 3 }, back[3];
    char line[64];
    bgc_file * f = bgc_file_open( "data.bin", "wb0" );
    bgc_file_writeSint32A( f, values, 3 );
    bgc_file_qputs( f, "two\nlines" );
    bgc_file_close( f );
    f = bgc_file_open( "data.bin", "rb0" );
    int n = bgc_file_readSint32A( f, back, 3 );
    bgc_file_qgets( f, line, sizeof line );
    printf( "%d %d %d %s\n", n, back[2], bgc_file_opened_count(), line );    /* 3 3 1 two, y "lines" en la línea siguiente */
    bgc_file_close( f );
    return 0;
}
```

## Directorios

`bgc_dir_read` rellena un `bgc_dir_info`:

```c
typedef struct bgc_dir_info {
    char path[BGC_MAX_PATH];
    char filename[BGC_MAX_PATH];
    long attributes;
    int64_t size;
    struct tm crtime;
    struct tm mtime;
    struct tm atime;
    struct tm ctime;
} bgc_dir_info;
```

| Campo | Significado |
|---|---|
| `path`, `filename` | Carpeta y nombre |
| `attributes` | Bits `BGC_DIR_ATTR_...` |
| `size` | Tamaño en bytes |
| `crtime` | Fecha de creación |
| `mtime` | Última modificación |
| `atime` | Último acceso |
| `ctime` | Último cambio de los datos del archivo |

`attributes` es un conjunto de `BGC_DIR_ATTR_NORMAL` (ningún bit), `BGC_DIR_ATTR_DIRECTORY`, `BGC_DIR_ATTR_HIDDEN` (en
Unix, un nombre que empieza por punto) y `BGC_DIR_ATTR_READONLY`. `bgc_dir_info_fullpath` une carpeta y nombre en `out` y
devuelve 0, o -1 si no cabe. `bgc_dir_path` es el patrón con el que se abrió la carpeta. `bgc_dir_path_convert` devuelve una
copia, que se libera con `free`, con los separadores del sistema.

```c
int bgc_dir_info_fullpath(const bgc_dir_info *info, char *out, size_t size);
const char *bgc_dir_path(const bgc_dir *dir);
char *bgc_dir_path_convert(const char *path);
```

| Nombre | Qué hace |
|---|---|
| `bgc_dir_info_fullpath` | Une carpeta y nombre de una entrada en `out`. Devuelve 0, o -1 si no cabe |
| `bgc_dir_path` | El patrón con el que se abrió la carpeta |
| `bgc_dir_path_convert` | Copia de la ruta con los separadores del sistema, que se libera con `free` |

## Matemáticas

`fmath.h` da `BGC_PI`, 3,14159..., en radianes. (El `PI` de BGDScript es otra cosa: 180 grados como ángulo, `180000`.)

`bgc_fmath_init` construye ahora, y no en el primer uso, la tabla de senos de los ángulos fijos. Llámala antes si la van a
usar varios hilos.

```c
void bgc_fmath_init(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_fmath_init` | Construye ahora la tabla de senos, en vez de en el primer uso |

`bgc_box` es un rectángulo dado por dos esquinas, con decimales:

```c
typedef struct {
    double x;
    double y;
    double x2;
    double y2;
} bgc_box;
```

`BGC_bit_set`, `BGC_bit_clr` y `BGC_bit_tst` ponen, quitan y comprueban el bit `b` de un array de palabras de 64 bits.

## Entrada

`bgc_init` con `BGC_INIT_INPUT` arranca la entrada y registra sus hooks de frame. Un programa que funcione sin ellos llama a
los pasos él mismo, una vez por frame y después de `bgc_platform_pump`; cada parte funciona sin las demás.

```c
int bgc_input_init(void);
void bgc_input_shutdown(void);
int bgc_input_is_initialized(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_init` | Arranca teclado, ratón, toques, mandos y sensores, y registra sus hooks. Devuelve 0, o -1 |
| `bgc_input_shutdown` | Para la entrada y quita sus hooks |
| `bgc_input_is_initialized` | Devuelve 1 si la entrada está arrancada |
```c
int bgc_input_keyboard_init(void);
void bgc_input_keyboard_process(void);
void bgc_input_keyboard_exit(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_keyboard_init` | Arranca solo el teclado |
| `bgc_input_keyboard_process` | Lee los eventos del teclado; una vez por frame, después de `bgc_platform_pump` |
| `bgc_input_keyboard_exit` | Para el teclado |
```c
void bgc_input_mouse_init(void);
void bgc_input_mouse_process(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_mouse_init` | Arranca solo el ratón |
| `bgc_input_mouse_process` | Lee los eventos del ratón; una vez por frame, después de `bgc_platform_pump` |
```c
int bgc_input_joy_init(void);
void bgc_input_joy_process(void);
void bgc_input_joy_exit(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_joy_init` | Arranca solo los mandos |
| `bgc_input_joy_process` | Lee los eventos de los mandos; una vez por frame, después de `bgc_platform_pump` |
| `bgc_input_joy_exit` | Para los mandos |
```c
void bgc_input_touch_init(void);
void bgc_input_touch_process(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_touch_init` | Arranca solo la pantalla táctil |
| `bgc_input_touch_process` | Lee los eventos de la pantalla táctil; una vez por frame, después de `bgc_platform_pump` |
```c
void bgc_input_sensors_init(void);
void bgc_input_sensors_process(void);
void bgc_input_sensors_exit(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_sensors_init` | Arranca solo los sensores del dispositivo |
| `bgc_input_sensors_process` | Lee los eventos de los sensores del dispositivo; una vez por frame, después de `bgc_platform_pump` |
| `bgc_input_sensors_exit` | Para los sensores del dispositivo |

`bgc_input_set_view` indica cómo pasan las coordenadas de la ventana a las de la vista, para el ratón y los toques:
`x_vista = (x_ventana - off_x) / scale_w`. Los gráficos lo hacen para una ventana escalada.

```c
void bgc_input_set_view(int width, int height, double off_x, double off_y, double scale_w, double scale_h);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_set_view` | Tamaño de la vista, y desplazamiento y escala de la ventana respecto a ella |

`bgc_input_mutable_state` es el estado de `bgc_input_get_state`, modificable. Los toques (`BGC_MAX_TOUCHES`) y los sensores
pueden estar en arrays del llamador.

```c
bgc_input_state *bgc_input_mutable_state(void);
void bgc_input_bind_touches(bgc_touch_point *external);
void bgc_input_bind_sensors(bgc_sensor_data *external);
```

| Nombre | Qué hace |
|---|---|
| `bgc_input_mutable_state` | El estado de la entrada, modificable |
| `bgc_input_bind_touches` | Escribe los toques en un array del llamador de `BGC_MAX_TOUCHES`; `NULL`, el interno |
| `bgc_input_bind_sensors` | Escribe los sensores en un array del llamador; se llama antes de `bgc_input_init` |

Los modos táctiles:

| Constante | Significado |
|---|---|
| `BGC_TOUCH_AUTO` | Activa en Android y Nintendo Switch si hay pantalla táctil |
| `BGC_TOUCH_ON` | Activa |
| `BGC_TOUCH_OFF` | Desactivada |


Un atajo de teclado (hotkey) es una función que se llama al pulsar una tecla con todos los modificadores de `mod`.
`scancode` se compara con el código de la tecla (una constante `BGC_KEYCODE_...` de la tabla de abajo), y 0 es cualquier tecla. Si la función devuelve distinto de
0, el programa no recibe la tecla.

Las constantes `BGC_KEY_...` son los códigos de `bgc_key_pressed`, `bgc_key_down` y `bgc_key_up`; las `BGC_KEYCODE_...`,
los de los atajos y los eventos. No se pueden intercambiar.

```c
typedef struct bgc_keysym {
    int32_t  scancode;
    int32_t  sym;
    uint16_t mod;
} bgc_keysym;

typedef int (*bgc_hotkey_fn)(const bgc_keysym *key);
```
```c
int bgc_hotkey_add(int64_t mod, int64_t scancode, bgc_hotkey_fn callback);
```

| Nombre | Qué hace |
|---|---|
| `bgc_hotkey_add` | Registra un atajo: modificadores `mod`, código de tecla `scancode` y función. Devuelve 0, o -1 |

Los campos de `bgc_keysym`, que recibe la función:

| Campo | Significado |
|---|---|
| `scancode` | Posición física de la tecla (`BGC_SCANCODE_...`, tabla de abajo) |
| `sym` | La tecla según la distribución (`BGC_KEYCODE_...`, tabla de abajo) |
| `mod` | Modificadores pulsados (`BGC_MOD_...`, tabla de abajo) |

Los valores de `mod`:

| Constante | Modificador |
|---|---|
| `BGC_MOD_NONE` | Sin modificadores |
| `BGC_MOD_LSHIFT` | Mayúsculas izquierda |
| `BGC_MOD_RSHIFT` | Mayúsculas derecha |
| `BGC_MOD_LCTRL` | Control izquierdo |
| `BGC_MOD_RCTRL` | Control derecho |
| `BGC_MOD_LALT` | Alt izquierdo |
| `BGC_MOD_RALT` | Alt derecho (AltGr) |
| `BGC_MOD_LGUI` | Tecla de sistema izquierda (Windows, Comando) |
| `BGC_MOD_RGUI` | Tecla de sistema derecha |
| `BGC_MOD_NUM` | Bloq Num activado |
| `BGC_MOD_CAPS` | Bloq Mayús activado |
| `BGC_MOD_MODE` | AltGr (modo) |
| `BGC_MOD_SCROLL` | Bloq Despl activado |
| `BGC_MOD_CTRL` | Cualquier Control |
| `BGC_MOD_SHIFT` | Cualquiera de las dos Mayúsculas |
| `BGC_MOD_ALT` | Cualquier Alt |
| `BGC_MOD_GUI` | Cualquier tecla de sistema |

Los valores de `sym` y del parámetro `scancode` de `bgc_hotkey_add`, con el nombre de cada tecla:

| Constante | Tecla | Constante | Tecla |
|---|---|---|---|
| `BGC_KEYCODE_UNKNOWN` | — | `BGC_KEYCODE_RETURN` | `Return` |
| `BGC_KEYCODE_ESCAPE` | `Escape` | `BGC_KEYCODE_BACKSPACE` | `Backspace` |
| `BGC_KEYCODE_TAB` | `Tab` | `BGC_KEYCODE_SPACE` | `Space` |
| `BGC_KEYCODE_EXCLAIM` | `!` | `BGC_KEYCODE_QUOTEDBL` | `"` |
| `BGC_KEYCODE_HASH` | `#` | `BGC_KEYCODE_PERCENT` | `%` |
| `BGC_KEYCODE_DOLLAR` | `$` | `BGC_KEYCODE_AMPERSAND` | `&` |
| `BGC_KEYCODE_QUOTE` | `'` | `BGC_KEYCODE_LEFTPAREN` | `(` |
| `BGC_KEYCODE_RIGHTPAREN` | `)` | `BGC_KEYCODE_ASTERISK` | `*` |
| `BGC_KEYCODE_PLUS` | `+` | `BGC_KEYCODE_COMMA` | `,` |
| `BGC_KEYCODE_MINUS` | `-` | `BGC_KEYCODE_PERIOD` | `.` |
| `BGC_KEYCODE_SLASH` | `/` | `BGC_KEYCODE_0` | `0` |
| `BGC_KEYCODE_1` | `1` | `BGC_KEYCODE_2` | `2` |
| `BGC_KEYCODE_3` | `3` | `BGC_KEYCODE_4` | `4` |
| `BGC_KEYCODE_5` | `5` | `BGC_KEYCODE_6` | `6` |
| `BGC_KEYCODE_7` | `7` | `BGC_KEYCODE_8` | `8` |
| `BGC_KEYCODE_9` | `9` | `BGC_KEYCODE_COLON` | `:` |
| `BGC_KEYCODE_SEMICOLON` | `;` | `BGC_KEYCODE_LESS` | `<` |
| `BGC_KEYCODE_EQUALS` | `=` | `BGC_KEYCODE_GREATER` | `>` |
| `BGC_KEYCODE_QUESTION` | `?` | `BGC_KEYCODE_AT` | `@` |
| `BGC_KEYCODE_LEFTBRACKET` | `[` | `BGC_KEYCODE_BACKSLASH` | `\` |
| `BGC_KEYCODE_RIGHTBRACKET` | `]` | `BGC_KEYCODE_CARET` | `^` |
| `BGC_KEYCODE_UNDERSCORE` | `_` | `BGC_KEYCODE_BACKQUOTE` | `` ` `` |
| `BGC_KEYCODE_a` | `A` | `BGC_KEYCODE_b` | `B` |
| `BGC_KEYCODE_c` | `C` | `BGC_KEYCODE_d` | `D` |
| `BGC_KEYCODE_e` | `E` | `BGC_KEYCODE_f` | `F` |
| `BGC_KEYCODE_g` | `G` | `BGC_KEYCODE_h` | `H` |
| `BGC_KEYCODE_i` | `I` | `BGC_KEYCODE_j` | `J` |
| `BGC_KEYCODE_k` | `K` | `BGC_KEYCODE_l` | `L` |
| `BGC_KEYCODE_m` | `M` | `BGC_KEYCODE_n` | `N` |
| `BGC_KEYCODE_o` | `O` | `BGC_KEYCODE_p` | `P` |
| `BGC_KEYCODE_q` | `Q` | `BGC_KEYCODE_r` | `R` |
| `BGC_KEYCODE_s` | `S` | `BGC_KEYCODE_t` | `T` |
| `BGC_KEYCODE_u` | `U` | `BGC_KEYCODE_v` | `V` |
| `BGC_KEYCODE_w` | `W` | `BGC_KEYCODE_x` | `X` |
| `BGC_KEYCODE_y` | `Y` | `BGC_KEYCODE_z` | `Z` |
| `BGC_KEYCODE_CAPSLOCK` | `CapsLock` | `BGC_KEYCODE_F1` | `F1` |
| `BGC_KEYCODE_F2` | `F2` | `BGC_KEYCODE_F3` | `F3` |
| `BGC_KEYCODE_F4` | `F4` | `BGC_KEYCODE_F5` | `F5` |
| `BGC_KEYCODE_F6` | `F6` | `BGC_KEYCODE_F7` | `F7` |
| `BGC_KEYCODE_F8` | `F8` | `BGC_KEYCODE_F9` | `F9` |
| `BGC_KEYCODE_F10` | `F10` | `BGC_KEYCODE_F11` | `F11` |
| `BGC_KEYCODE_F12` | `F12` | `BGC_KEYCODE_PRINTSCREEN` | `PrintScreen` |
| `BGC_KEYCODE_SCROLLLOCK` | `ScrollLock` | `BGC_KEYCODE_PAUSE` | `Pause` |
| `BGC_KEYCODE_INSERT` | `Insert` | `BGC_KEYCODE_HOME` | `Home` |
| `BGC_KEYCODE_PAGEUP` | `PageUp` | `BGC_KEYCODE_DELETE` | `Delete` |
| `BGC_KEYCODE_END` | `End` | `BGC_KEYCODE_PAGEDOWN` | `PageDown` |
| `BGC_KEYCODE_RIGHT` | `Right` | `BGC_KEYCODE_LEFT` | `Left` |
| `BGC_KEYCODE_DOWN` | `Down` | `BGC_KEYCODE_UP` | `Up` |
| `BGC_KEYCODE_NUMLOCKCLEAR` | `Numlock` | `BGC_KEYCODE_KP_DIVIDE` | `Keypad /` |
| `BGC_KEYCODE_KP_MULTIPLY` | `Keypad *` | `BGC_KEYCODE_KP_MINUS` | `Keypad -` |
| `BGC_KEYCODE_KP_PLUS` | `Keypad +` | `BGC_KEYCODE_KP_ENTER` | `Keypad Enter` |
| `BGC_KEYCODE_KP_1` | `Keypad 1` | `BGC_KEYCODE_KP_2` | `Keypad 2` |
| `BGC_KEYCODE_KP_3` | `Keypad 3` | `BGC_KEYCODE_KP_4` | `Keypad 4` |
| `BGC_KEYCODE_KP_5` | `Keypad 5` | `BGC_KEYCODE_KP_6` | `Keypad 6` |
| `BGC_KEYCODE_KP_7` | `Keypad 7` | `BGC_KEYCODE_KP_8` | `Keypad 8` |
| `BGC_KEYCODE_KP_9` | `Keypad 9` | `BGC_KEYCODE_KP_0` | `Keypad 0` |
| `BGC_KEYCODE_KP_PERIOD` | `Keypad .` | `BGC_KEYCODE_APPLICATION` | `Application` |
| `BGC_KEYCODE_POWER` | `Power` | `BGC_KEYCODE_KP_EQUALS` | `Keypad =` |
| `BGC_KEYCODE_F13` | `F13` | `BGC_KEYCODE_F14` | `F14` |
| `BGC_KEYCODE_F15` | `F15` | `BGC_KEYCODE_F16` | `F16` |
| `BGC_KEYCODE_F17` | `F17` | `BGC_KEYCODE_F18` | `F18` |
| `BGC_KEYCODE_F19` | `F19` | `BGC_KEYCODE_F20` | `F20` |
| `BGC_KEYCODE_F21` | `F21` | `BGC_KEYCODE_F22` | `F22` |
| `BGC_KEYCODE_F23` | `F23` | `BGC_KEYCODE_F24` | `F24` |
| `BGC_KEYCODE_EXECUTE` | `Execute` | `BGC_KEYCODE_HELP` | `Help` |
| `BGC_KEYCODE_MENU` | `Menu` | `BGC_KEYCODE_SELECT` | `Select` |
| `BGC_KEYCODE_STOP` | `Stop` | `BGC_KEYCODE_AGAIN` | `Again` |
| `BGC_KEYCODE_UNDO` | `Undo` | `BGC_KEYCODE_CUT` | `Cut` |
| `BGC_KEYCODE_COPY` | `Copy` | `BGC_KEYCODE_PASTE` | `Paste` |
| `BGC_KEYCODE_FIND` | `Find` | `BGC_KEYCODE_MUTE` | `Mute` |
| `BGC_KEYCODE_VOLUMEUP` | `VolumeUp` | `BGC_KEYCODE_VOLUMEDOWN` | `VolumeDown` |
| `BGC_KEYCODE_KP_COMMA` | `Keypad ,` | `BGC_KEYCODE_KP_EQUALSAS400` | `Keypad = (AS400)` |
| `BGC_KEYCODE_ALTERASE` | `AltErase` | `BGC_KEYCODE_SYSREQ` | `SysReq` |
| `BGC_KEYCODE_CANCEL` | `Cancel` | `BGC_KEYCODE_CLEAR` | `Clear` |
| `BGC_KEYCODE_PRIOR` | `Prior` | `BGC_KEYCODE_RETURN2` | `Return` |
| `BGC_KEYCODE_SEPARATOR` | `Separator` | `BGC_KEYCODE_OUT` | `Out` |
| `BGC_KEYCODE_OPER` | `Oper` | `BGC_KEYCODE_CLEARAGAIN` | `Clear / Again` |
| `BGC_KEYCODE_CRSEL` | `CrSel` | `BGC_KEYCODE_EXSEL` | `ExSel` |
| `BGC_KEYCODE_KP_00` | `Keypad 00` | `BGC_KEYCODE_KP_000` | `Keypad 000` |
| `BGC_KEYCODE_THOUSANDSSEPARATOR` | `ThousandsSeparator` | `BGC_KEYCODE_DECIMALSEPARATOR` | `DecimalSeparator` |
| `BGC_KEYCODE_CURRENCYUNIT` | `CurrencyUnit` | `BGC_KEYCODE_CURRENCYSUBUNIT` | `CurrencySubUnit` |
| `BGC_KEYCODE_KP_LEFTPAREN` | `Keypad (` | `BGC_KEYCODE_KP_RIGHTPAREN` | `Keypad )` |
| `BGC_KEYCODE_KP_LEFTBRACE` | `Keypad {` | `BGC_KEYCODE_KP_RIGHTBRACE` | `Keypad }` |
| `BGC_KEYCODE_KP_TAB` | `Keypad Tab` | `BGC_KEYCODE_KP_BACKSPACE` | `Keypad Backspace` |
| `BGC_KEYCODE_KP_A` | `Keypad A` | `BGC_KEYCODE_KP_B` | `Keypad B` |
| `BGC_KEYCODE_KP_C` | `Keypad C` | `BGC_KEYCODE_KP_D` | `Keypad D` |
| `BGC_KEYCODE_KP_E` | `Keypad E` | `BGC_KEYCODE_KP_F` | `Keypad F` |
| `BGC_KEYCODE_KP_XOR` | `Keypad XOR` | `BGC_KEYCODE_KP_POWER` | `Keypad ^` |
| `BGC_KEYCODE_KP_PERCENT` | `Keypad %` | `BGC_KEYCODE_KP_LESS` | `Keypad <` |
| `BGC_KEYCODE_KP_GREATER` | `Keypad >` | `BGC_KEYCODE_KP_AMPERSAND` | `Keypad &` |
| `BGC_KEYCODE_KP_DBLAMPERSAND` | `Keypad &&` | `BGC_KEYCODE_KP_VERTICALBAR` | `Keypad \|` |
| `BGC_KEYCODE_KP_DBLVERTICALBAR` | `Keypad \|\|` | `BGC_KEYCODE_KP_COLON` | `Keypad :` |
| `BGC_KEYCODE_KP_HASH` | `Keypad #` | `BGC_KEYCODE_KP_SPACE` | `Keypad Space` |
| `BGC_KEYCODE_KP_AT` | `Keypad @` | `BGC_KEYCODE_KP_EXCLAM` | `Keypad !` |
| `BGC_KEYCODE_KP_MEMSTORE` | `Keypad MemStore` | `BGC_KEYCODE_KP_MEMRECALL` | `Keypad MemRecall` |
| `BGC_KEYCODE_KP_MEMCLEAR` | `Keypad MemClear` | `BGC_KEYCODE_KP_MEMADD` | `Keypad MemAdd` |
| `BGC_KEYCODE_KP_MEMSUBTRACT` | `Keypad MemSubtract` | `BGC_KEYCODE_KP_MEMMULTIPLY` | `Keypad MemMultiply` |
| `BGC_KEYCODE_KP_MEMDIVIDE` | `Keypad MemDivide` | `BGC_KEYCODE_KP_PLUSMINUS` | `Keypad +/-` |
| `BGC_KEYCODE_KP_CLEAR` | `Keypad Clear` | `BGC_KEYCODE_KP_CLEARENTRY` | `Keypad ClearEntry` |
| `BGC_KEYCODE_KP_BINARY` | `Keypad Binary` | `BGC_KEYCODE_KP_OCTAL` | `Keypad Octal` |
| `BGC_KEYCODE_KP_DECIMAL` | `Keypad Decimal` | `BGC_KEYCODE_KP_HEXADECIMAL` | `Keypad Hexadecimal` |
| `BGC_KEYCODE_LCTRL` | `Left Ctrl` | `BGC_KEYCODE_LSHIFT` | `Left Shift` |
| `BGC_KEYCODE_LALT` | `Left Alt` | `BGC_KEYCODE_LGUI` | `Left GUI` |
| `BGC_KEYCODE_RCTRL` | `Right Ctrl` | `BGC_KEYCODE_RSHIFT` | `Right Shift` |
| `BGC_KEYCODE_RALT` | `Right Alt` | `BGC_KEYCODE_RGUI` | `Right GUI` |
| `BGC_KEYCODE_MODE` | `ModeSwitch` | `BGC_KEYCODE_AUDIONEXT` | `AudioNext` |
| `BGC_KEYCODE_AUDIOPREV` | `AudioPrev` | `BGC_KEYCODE_AUDIOSTOP` | `AudioStop` |
| `BGC_KEYCODE_AUDIOPLAY` | `AudioPlay` | `BGC_KEYCODE_AUDIOMUTE` | `AudioMute` |
| `BGC_KEYCODE_MEDIASELECT` | `MediaSelect` | `BGC_KEYCODE_WWW` | `WWW` |
| `BGC_KEYCODE_MAIL` | `Mail` | `BGC_KEYCODE_CALCULATOR` | `Calculator` |
| `BGC_KEYCODE_COMPUTER` | `Computer` | `BGC_KEYCODE_AC_SEARCH` | `AC Search` |
| `BGC_KEYCODE_AC_HOME` | `AC Home` | `BGC_KEYCODE_AC_BACK` | `AC Back` |
| `BGC_KEYCODE_AC_FORWARD` | `AC Forward` | `BGC_KEYCODE_AC_STOP` | `AC Stop` |
| `BGC_KEYCODE_AC_REFRESH` | `AC Refresh` | `BGC_KEYCODE_AC_BOOKMARKS` | `AC Bookmarks` |
| `BGC_KEYCODE_BRIGHTNESSDOWN` | `BrightnessDown` | `BGC_KEYCODE_BRIGHTNESSUP` | `BrightnessUp` |
| `BGC_KEYCODE_DISPLAYSWITCH` | `DisplaySwitch` | `BGC_KEYCODE_KBDILLUMTOGGLE` | `KBDIllumToggle` |
| `BGC_KEYCODE_KBDILLUMDOWN` | `KBDIllumDown` | `BGC_KEYCODE_KBDILLUMUP` | `KBDIllumUp` |
| `BGC_KEYCODE_EJECT` | `Eject` | `BGC_KEYCODE_SLEEP` | `Sleep` |
| `BGC_KEYCODE_APP1` | `App1` | `BGC_KEYCODE_APP2` | `App2` |
| `BGC_KEYCODE_AUDIOREWIND` | `AudioRewind` | `BGC_KEYCODE_AUDIOFASTFORWARD` | `AudioFastForward` |
| `BGC_KEYCODE_SOFTLEFT` | `SoftLeft` | `BGC_KEYCODE_SOFTRIGHT` | `SoftRight` |
| `BGC_KEYCODE_CALL` | `Call` | `BGC_KEYCODE_ENDCALL` | `EndCall` |

Los valores del campo `scancode`, la posición física de la tecla, nombrada como en un teclado estadounidense:

| Constante | Constante | Constante |
|---|---|---|
| `BGC_SCANCODE_UNKNOWN` | `BGC_SCANCODE_A` | `BGC_SCANCODE_B` |
| `BGC_SCANCODE_C` | `BGC_SCANCODE_D` | `BGC_SCANCODE_E` |
| `BGC_SCANCODE_F` | `BGC_SCANCODE_G` | `BGC_SCANCODE_H` |
| `BGC_SCANCODE_I` | `BGC_SCANCODE_J` | `BGC_SCANCODE_K` |
| `BGC_SCANCODE_L` | `BGC_SCANCODE_M` | `BGC_SCANCODE_N` |
| `BGC_SCANCODE_O` | `BGC_SCANCODE_P` | `BGC_SCANCODE_Q` |
| `BGC_SCANCODE_R` | `BGC_SCANCODE_S` | `BGC_SCANCODE_T` |
| `BGC_SCANCODE_U` | `BGC_SCANCODE_V` | `BGC_SCANCODE_W` |
| `BGC_SCANCODE_X` | `BGC_SCANCODE_Y` | `BGC_SCANCODE_Z` |
| `BGC_SCANCODE_1` | `BGC_SCANCODE_2` | `BGC_SCANCODE_3` |
| `BGC_SCANCODE_4` | `BGC_SCANCODE_5` | `BGC_SCANCODE_6` |
| `BGC_SCANCODE_7` | `BGC_SCANCODE_8` | `BGC_SCANCODE_9` |
| `BGC_SCANCODE_0` | `BGC_SCANCODE_RETURN` | `BGC_SCANCODE_ESCAPE` |
| `BGC_SCANCODE_BACKSPACE` | `BGC_SCANCODE_TAB` | `BGC_SCANCODE_SPACE` |
| `BGC_SCANCODE_MINUS` | `BGC_SCANCODE_EQUALS` | `BGC_SCANCODE_LEFTBRACKET` |
| `BGC_SCANCODE_RIGHTBRACKET` | `BGC_SCANCODE_BACKSLASH` | `BGC_SCANCODE_NONUSHASH` |
| `BGC_SCANCODE_SEMICOLON` | `BGC_SCANCODE_APOSTROPHE` | `BGC_SCANCODE_GRAVE` |
| `BGC_SCANCODE_COMMA` | `BGC_SCANCODE_PERIOD` | `BGC_SCANCODE_SLASH` |
| `BGC_SCANCODE_CAPSLOCK` | `BGC_SCANCODE_F1` | `BGC_SCANCODE_F2` |
| `BGC_SCANCODE_F3` | `BGC_SCANCODE_F4` | `BGC_SCANCODE_F5` |
| `BGC_SCANCODE_F6` | `BGC_SCANCODE_F7` | `BGC_SCANCODE_F8` |
| `BGC_SCANCODE_F9` | `BGC_SCANCODE_F10` | `BGC_SCANCODE_F11` |
| `BGC_SCANCODE_F12` | `BGC_SCANCODE_PRINTSCREEN` | `BGC_SCANCODE_SCROLLLOCK` |
| `BGC_SCANCODE_PAUSE` | `BGC_SCANCODE_INSERT` | `BGC_SCANCODE_HOME` |
| `BGC_SCANCODE_PAGEUP` | `BGC_SCANCODE_DELETE` | `BGC_SCANCODE_END` |
| `BGC_SCANCODE_PAGEDOWN` | `BGC_SCANCODE_RIGHT` | `BGC_SCANCODE_LEFT` |
| `BGC_SCANCODE_DOWN` | `BGC_SCANCODE_UP` | `BGC_SCANCODE_NUMLOCKCLEAR` |
| `BGC_SCANCODE_KP_DIVIDE` | `BGC_SCANCODE_KP_MULTIPLY` | `BGC_SCANCODE_KP_MINUS` |
| `BGC_SCANCODE_KP_PLUS` | `BGC_SCANCODE_KP_ENTER` | `BGC_SCANCODE_KP_1` |
| `BGC_SCANCODE_KP_2` | `BGC_SCANCODE_KP_3` | `BGC_SCANCODE_KP_4` |
| `BGC_SCANCODE_KP_5` | `BGC_SCANCODE_KP_6` | `BGC_SCANCODE_KP_7` |
| `BGC_SCANCODE_KP_8` | `BGC_SCANCODE_KP_9` | `BGC_SCANCODE_KP_0` |
| `BGC_SCANCODE_KP_PERIOD` | `BGC_SCANCODE_NONUSBACKSLASH` | `BGC_SCANCODE_APPLICATION` |
| `BGC_SCANCODE_POWER` | `BGC_SCANCODE_KP_EQUALS` | `BGC_SCANCODE_F13` |
| `BGC_SCANCODE_F14` | `BGC_SCANCODE_F15` | `BGC_SCANCODE_F16` |
| `BGC_SCANCODE_F17` | `BGC_SCANCODE_F18` | `BGC_SCANCODE_F19` |
| `BGC_SCANCODE_F20` | `BGC_SCANCODE_F21` | `BGC_SCANCODE_F22` |
| `BGC_SCANCODE_F23` | `BGC_SCANCODE_F24` | `BGC_SCANCODE_EXECUTE` |
| `BGC_SCANCODE_HELP` | `BGC_SCANCODE_MENU` | `BGC_SCANCODE_SELECT` |
| `BGC_SCANCODE_STOP` | `BGC_SCANCODE_AGAIN` | `BGC_SCANCODE_UNDO` |
| `BGC_SCANCODE_CUT` | `BGC_SCANCODE_COPY` | `BGC_SCANCODE_PASTE` |
| `BGC_SCANCODE_FIND` | `BGC_SCANCODE_MUTE` | `BGC_SCANCODE_VOLUMEUP` |
| `BGC_SCANCODE_VOLUMEDOWN` | `BGC_SCANCODE_KP_COMMA` | `BGC_SCANCODE_KP_EQUALSAS400` |
| `BGC_SCANCODE_INTERNATIONAL1` | `BGC_SCANCODE_INTERNATIONAL2` | `BGC_SCANCODE_INTERNATIONAL3` |
| `BGC_SCANCODE_INTERNATIONAL4` | `BGC_SCANCODE_INTERNATIONAL5` | `BGC_SCANCODE_INTERNATIONAL6` |
| `BGC_SCANCODE_INTERNATIONAL7` | `BGC_SCANCODE_INTERNATIONAL8` | `BGC_SCANCODE_INTERNATIONAL9` |
| `BGC_SCANCODE_LANG1` | `BGC_SCANCODE_LANG2` | `BGC_SCANCODE_LANG3` |
| `BGC_SCANCODE_LANG4` | `BGC_SCANCODE_LANG5` | `BGC_SCANCODE_LANG6` |
| `BGC_SCANCODE_LANG7` | `BGC_SCANCODE_LANG8` | `BGC_SCANCODE_LANG9` |
| `BGC_SCANCODE_ALTERASE` | `BGC_SCANCODE_SYSREQ` | `BGC_SCANCODE_CANCEL` |
| `BGC_SCANCODE_CLEAR` | `BGC_SCANCODE_PRIOR` | `BGC_SCANCODE_RETURN2` |
| `BGC_SCANCODE_SEPARATOR` | `BGC_SCANCODE_OUT` | `BGC_SCANCODE_OPER` |
| `BGC_SCANCODE_CLEARAGAIN` | `BGC_SCANCODE_CRSEL` | `BGC_SCANCODE_EXSEL` |
| `BGC_SCANCODE_KP_00` | `BGC_SCANCODE_KP_000` | `BGC_SCANCODE_THOUSANDSSEPARATOR` |
| `BGC_SCANCODE_DECIMALSEPARATOR` | `BGC_SCANCODE_CURRENCYUNIT` | `BGC_SCANCODE_CURRENCYSUBUNIT` |
| `BGC_SCANCODE_KP_LEFTPAREN` | `BGC_SCANCODE_KP_RIGHTPAREN` | `BGC_SCANCODE_KP_LEFTBRACE` |
| `BGC_SCANCODE_KP_RIGHTBRACE` | `BGC_SCANCODE_KP_TAB` | `BGC_SCANCODE_KP_BACKSPACE` |
| `BGC_SCANCODE_KP_A` | `BGC_SCANCODE_KP_B` | `BGC_SCANCODE_KP_C` |
| `BGC_SCANCODE_KP_D` | `BGC_SCANCODE_KP_E` | `BGC_SCANCODE_KP_F` |
| `BGC_SCANCODE_KP_XOR` | `BGC_SCANCODE_KP_POWER` | `BGC_SCANCODE_KP_PERCENT` |
| `BGC_SCANCODE_KP_LESS` | `BGC_SCANCODE_KP_GREATER` | `BGC_SCANCODE_KP_AMPERSAND` |
| `BGC_SCANCODE_KP_DBLAMPERSAND` | `BGC_SCANCODE_KP_VERTICALBAR` | `BGC_SCANCODE_KP_DBLVERTICALBAR` |
| `BGC_SCANCODE_KP_COLON` | `BGC_SCANCODE_KP_HASH` | `BGC_SCANCODE_KP_SPACE` |
| `BGC_SCANCODE_KP_AT` | `BGC_SCANCODE_KP_EXCLAM` | `BGC_SCANCODE_KP_MEMSTORE` |
| `BGC_SCANCODE_KP_MEMRECALL` | `BGC_SCANCODE_KP_MEMCLEAR` | `BGC_SCANCODE_KP_MEMADD` |
| `BGC_SCANCODE_KP_MEMSUBTRACT` | `BGC_SCANCODE_KP_MEMMULTIPLY` | `BGC_SCANCODE_KP_MEMDIVIDE` |
| `BGC_SCANCODE_KP_PLUSMINUS` | `BGC_SCANCODE_KP_CLEAR` | `BGC_SCANCODE_KP_CLEARENTRY` |
| `BGC_SCANCODE_KP_BINARY` | `BGC_SCANCODE_KP_OCTAL` | `BGC_SCANCODE_KP_DECIMAL` |
| `BGC_SCANCODE_KP_HEXADECIMAL` | `BGC_SCANCODE_LCTRL` | `BGC_SCANCODE_LSHIFT` |
| `BGC_SCANCODE_LALT` | `BGC_SCANCODE_LGUI` | `BGC_SCANCODE_RCTRL` |
| `BGC_SCANCODE_RSHIFT` | `BGC_SCANCODE_RALT` | `BGC_SCANCODE_RGUI` |
| `BGC_SCANCODE_MODE` | `BGC_SCANCODE_AUDIONEXT` | `BGC_SCANCODE_AUDIOPREV` |
| `BGC_SCANCODE_AUDIOSTOP` | `BGC_SCANCODE_AUDIOPLAY` | `BGC_SCANCODE_AUDIOMUTE` |
| `BGC_SCANCODE_MEDIASELECT` | `BGC_SCANCODE_WWW` | `BGC_SCANCODE_MAIL` |
| `BGC_SCANCODE_CALCULATOR` | `BGC_SCANCODE_COMPUTER` | `BGC_SCANCODE_AC_SEARCH` |
| `BGC_SCANCODE_AC_HOME` | `BGC_SCANCODE_AC_BACK` | `BGC_SCANCODE_AC_FORWARD` |
| `BGC_SCANCODE_AC_STOP` | `BGC_SCANCODE_AC_REFRESH` | `BGC_SCANCODE_AC_BOOKMARKS` |
| `BGC_SCANCODE_BRIGHTNESSDOWN` | `BGC_SCANCODE_BRIGHTNESSUP` | `BGC_SCANCODE_DISPLAYSWITCH` |
| `BGC_SCANCODE_KBDILLUMTOGGLE` | `BGC_SCANCODE_KBDILLUMDOWN` | `BGC_SCANCODE_KBDILLUMUP` |
| `BGC_SCANCODE_EJECT` | `BGC_SCANCODE_SLEEP` | `BGC_SCANCODE_APP1` |
| `BGC_SCANCODE_APP2` | `BGC_SCANCODE_AUDIOREWIND` | `BGC_SCANCODE_AUDIOFASTFORWARD` |
| `BGC_SCANCODE_SOFTLEFT` | `BGC_SCANCODE_SOFTRIGHT` | `BGC_SCANCODE_CALL` |
| `BGC_SCANCODE_ENDCALL` |  |  |

### Mandos

`BGC_MAX_JOYS` mandos como máximo. Estas funciones preguntan por un mando o, sin `_specific`, por el elegido con
`bgc_joy_select`:

```c
int bgc_joy_type(void);
int bgc_joy_type_specific(int64_t joy);
int bgc_joy_has_led(void);
int bgc_joy_has_led_specific(int64_t joy);
int bgc_joy_has_rumble(void);
int bgc_joy_has_rumble_specific(int64_t joy);
```

| Nombre | Qué hace |
|---|---|
| `bgc_joy_type` | El tipo del mando (`BGC_JOY_TYPE_...` de la tabla de abajo). Mando elegido |
| `bgc_joy_type_specific` | El tipo del mando (`BGC_JOY_TYPE_...` de la tabla de abajo). Mando `joy` |
| `bgc_joy_has_led` | Devuelve 1 si el mando tiene luz de color. Mando elegido |
| `bgc_joy_has_led_specific` | Devuelve 1 si el mando tiene luz de color. Mando `joy` |
| `bgc_joy_has_rumble` | Devuelve 1 si el mando vibra. Mando elegido |
| `bgc_joy_has_rumble_specific` | Devuelve 1 si el mando vibra. Mando `joy` |
```c
int bgc_joy_has_rumble_triggers(void);
int bgc_joy_has_rumble_triggers_specific(int64_t joy);
int64_t bgc_joy_powerlevel(void);
int64_t bgc_joy_powerlevel_specific(int64_t joy);
```

| Nombre | Qué hace |
|---|---|
| `bgc_joy_has_rumble_triggers` | Devuelve 1 si vibran sus gatillos. Mando elegido |
| `bgc_joy_has_rumble_triggers_specific` | Devuelve 1 si vibran sus gatillos. Mando `joy` |
| `bgc_joy_powerlevel` | La batería (`BGC_JOY_POWER_...` de la tabla de abajo); sin mando devuelve 0. Mando elegido |
| `bgc_joy_powerlevel_specific` | La batería (`BGC_JOY_POWER_...` de la tabla de abajo); sin mando devuelve 0. Mando `joy` |

**Botones y ejes** de la disposición estándar:

| Constante | Significado |
|---|---|
| `BGC_JOY_BUTTON_A` | A |
| `BGC_JOY_BUTTON_B` | B |
| `BGC_JOY_BUTTON_X` | X |
| `BGC_JOY_BUTTON_Y` | Y |
| `BGC_JOY_BUTTON_BACK` | Atrás / Select |
| `BGC_JOY_BUTTON_GUIDE` | Guía (botón central) |
| `BGC_JOY_BUTTON_START` | Start |
| `BGC_JOY_BUTTON_LEFTSTICK` | Pulsar la palanca izquierda |
| `BGC_JOY_BUTTON_RIGHTSTICK` | Pulsar la palanca derecha |
| `BGC_JOY_BUTTON_LEFTSHOULDER` | Botón superior izquierdo (LB, L1) |
| `BGC_JOY_BUTTON_RIGHTSHOULDER` | Botón superior derecho (RB, R1) |
| `BGC_JOY_BUTTON_DPAD_UP` | Cruceta arriba |
| `BGC_JOY_BUTTON_DPAD_DOWN` | Cruceta abajo |
| `BGC_JOY_BUTTON_DPAD_LEFT` | Cruceta izquierda |
| `BGC_JOY_BUTTON_DPAD_RIGHT` | Cruceta derecha |
| `BGC_JOY_BUTTON_MISC1` | Botón extra (compartir, micrófono, captura) |
| `BGC_JOY_BUTTON_PADDLE1` | Leva trasera 1 |
| `BGC_JOY_BUTTON_PADDLE2` | Leva trasera 2 |
| `BGC_JOY_BUTTON_PADDLE3` | Leva trasera 3 |
| `BGC_JOY_BUTTON_PADDLE4` | Leva trasera 4 |
| `BGC_JOY_BUTTON_TOUCHPAD` | Pulsar el panel táctil |

| Constante | Significado |
|---|---|
| `BGC_JOY_AXIS_LEFTX` | Palanca izquierda, horizontal |
| `BGC_JOY_AXIS_LEFTY` | Palanca izquierda, vertical |
| `BGC_JOY_AXIS_RIGHTX` | Palanca derecha, horizontal |
| `BGC_JOY_AXIS_RIGHTY` | Palanca derecha, vertical |
| `BGC_JOY_AXIS_TRIGGERLEFT` | Gatillo izquierdo |
| `BGC_JOY_AXIS_TRIGGERRIGHT` | Gatillo derecho |
| `BGC_JOY_MAPPING_BASE` | Primer código de la disposición estándar |
| `BGC_JOY_BUTTON_MAX` | Fin de los botones y primer eje |
| `BGC_JOY_AXIS_MAX` | Fin de los ejes |

**Consultas**, el `element` de `bgc_joy_query_specific( joy, element, arg )`; también puede ser un botón o un eje, y devuelve su valor:

| Constante | Significado |
|---|---|
| `BGC_JOY_QUERY_FIRST_ATTACHED` | Número del primer mando conectado, o -1 (no usa `joy`) |
| `BGC_JOY_QUERY_ATTACHED` | 1 si está conectado |
| `BGC_JOY_QUERY_HAS_LED` | 1 si tiene luz de color |
| `BGC_JOY_QUERY_HAS_RUMBLE` | 1 si vibra |
| `BGC_JOY_QUERY_HAS_RUMBLE_TRIGGERS` | 1 si vibran los gatillos |
| `BGC_JOY_QUERY_NAME` | El nombre (puntero a texto) |
| `BGC_JOY_QUERY_TYPE` | El tipo (`BGC_JOY_TYPE_...`) |
| `BGC_JOY_QUERY_POWERLEVEL` | La batería (`BGC_JOY_POWER_...`) |
| `BGC_JOY_QUERY_HAS` | 1 si tiene el botón o eje `arg` |
| `BGC_JOY_QUERY_HAS_BUTTON` | 1 si tiene el botón `arg` |
| `BGC_JOY_QUERY_HAS_AXIS` | 1 si tiene el eje `arg` |

**Órdenes**, el `element` de `bgc_joy_set_specific( joy, element, a1, a2, a3 )`, con lo que va en `a1`, `a2` y `a3`:

| Constante | Significado |
|---|---|
| `BGC_JOY_SET_RUMBLE` | Vibrar: fuerza de baja frecuencia, de alta (0 a 65535) y milisegundos |
| `BGC_JOY_SET_RUMBLE_TRIGGERS` | Vibrar los gatillos: izquierdo, derecho y milisegundos |
| `BGC_JOY_SET_LED` | Color de la luz: rojo, verde, azul (0 a 255) |
| `BGC_JOY_SET_SEND_EFFECT` | Enviar datos propios del mando: puntero y tamaño |

**Tipos de mando:**

| Constante | Significado |
|---|---|
| `BGC_JOY_TYPE_UNKNOWN` | Desconocido |
| `BGC_JOY_TYPE_GAMECONTROLLER` | Mando de juego |
| `BGC_JOY_TYPE_WHEEL` | Volante |
| `BGC_JOY_TYPE_ARCADE_STICK` | Palanca de recreativa |
| `BGC_JOY_TYPE_FLIGHT_STICK` | Palanca de vuelo |
| `BGC_JOY_TYPE_DANCE_PAD` | Alfombra de baile |
| `BGC_JOY_TYPE_GUITAR` | Guitarra |
| `BGC_JOY_TYPE_DRUM_KIT` | Batería |
| `BGC_JOY_TYPE_ARCADE_PAD` | Mando de recreativa |
| `BGC_JOY_TYPE_THROTTLE` | Acelerador |

**Batería:**

| Constante | Significado |
|---|---|
| `BGC_JOY_POWER_UNKNOWN` | No se sabe |
| `BGC_JOY_POWER_EMPTY` | Vacía (5 % o menos) |
| `BGC_JOY_POWER_LOW` | Baja (20 % o menos) |
| `BGC_JOY_POWER_MEDIUM` | Media (70 % o menos) |
| `BGC_JOY_POWER_FULL` | Llena |
| `BGC_JOY_POWER_WIRED` | Conectado con cable |

## Sonido

`bgc_audio_system_init` arranca el subsistema de audio de SDL y los decodificadores, antes de `bgc_audio_init`;
`bgc_audio_system_finalize` los para. `bgc_audio_release_all` libera los sonidos y músicas que el programa no descargó (la
llama `bgc_shutdown`).

```c
void bgc_audio_system_init(void);
void bgc_audio_system_finalize(void);
void bgc_audio_release_all(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_audio_system_init` | Arranca el audio de SDL y los decodificadores, antes de `bgc_audio_init` |
| `bgc_audio_system_finalize` | Para lo que arrancó `bgc_audio_system_init` |
| `bgc_audio_release_all` | Libera los sonidos y músicas sin descargar; la llama `bgc_shutdown` |

```c
int bgc_audio_resume_sound(int channel);
int64_t bgc_audio_group_newer(int tag);
int bgc_audio_is_fading_music(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_audio_resume_sound` | Continúa un canal en pausa |
| `bgc_audio_group_newer` | El canal del grupo que empezó a sonar el último, o -1 |
| `bgc_audio_is_fading_music` | Dice si la música está en un fundido |

`bgc_audio_resume_sound` continúa un canal en pausa, `bgc_audio_group_newer` es el canal de un grupo que empezó el último
(-1 sin sonido) y `bgc_audio_is_fading_music` dice si la música está en un fundido.

Los decodificadores disponibles, las etiquetas de un archivo de música y los puntos de su bucle, en segundos:

```c
int bgc_audio_get_num_music_decoders(void);
const char *bgc_audio_get_music_decoder(int index);
```

| Nombre | Qué hace |
|---|---|
| `bgc_audio_get_num_music_decoders` | Cuántos formatos de música se pueden leer |
| `bgc_audio_get_music_decoder` | El nombre del formato número `index` |
```c
const char *bgc_audio_get_music_title_tag(int64_t id);
const char *bgc_audio_get_music_artist_tag(int64_t id);
const char *bgc_audio_get_music_album_tag(int64_t id);
const char *bgc_audio_get_music_copyright_tag(int64_t id);
```

| Nombre | Qué hace |
|---|---|
| `bgc_audio_get_music_title_tag` | El título guardado en el archivo de música, o una cadena vacía (siempre vacía con SDL_mixer anterior a 2.6) |
| `bgc_audio_get_music_artist_tag` | El artista guardado en el archivo de música, o una cadena vacía (siempre vacía con SDL_mixer anterior a 2.6) |
| `bgc_audio_get_music_album_tag` | El álbum guardado en el archivo de música, o una cadena vacía (siempre vacía con SDL_mixer anterior a 2.6) |
| `bgc_audio_get_music_copyright_tag` | El copyright guardado en el archivo de música, o una cadena vacía (siempre vacía con SDL_mixer anterior a 2.6) |
```c
double bgc_audio_get_music_loop_start_time(int64_t id);
double bgc_audio_get_music_loop_end_time(int64_t id);
double bgc_audio_get_music_loop_length_time(int64_t id);
```

| Nombre | Qué hace |
|---|---|
| `bgc_audio_get_music_loop_start_time` | Dónde empieza el bucle, en segundos (-1 con SDL_mixer anterior a 2.6; 0 sin audio) |
| `bgc_audio_get_music_loop_end_time` | Dónde termina el bucle, en segundos (-1 con SDL_mixer anterior a 2.6; 0 sin audio) |
| `bgc_audio_get_music_loop_length_time` | Cuánto dura el bucle, en segundos (-1 con SDL_mixer anterior a 2.6; 0 sin audio) |

## Estado de los gráficos

`bgc_init` con `BGC_INIT_GFX` arranca los gráficos; `bgc_gfx_init` y `bgc_gfx_shutdown` lo hacen por sí solas.

```c
int bgc_gfx_init(void);
void bgc_gfx_shutdown(void);
int bgc_gfx_is_initialized(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_init` | Arranca los gráficos |
| `bgc_gfx_shutdown` | Para los gráficos |
| `bgc_gfx_is_initialized` | Devuelve 1 si los gráficos están arrancados |

`bgc_gfx_state` es la estructura que hay detrás de las variables globales de BGDScript: `screen`, `frame_info`,
`fade_info`, `wm_info`, `text` (valores de los textos nuevos), `background` y `scroll_extra` (uno por scroll). Su tipo es
`bgc_gfx_state_s`, `bgc_gfx_state_ptr` apunta al que está en uso, y `bgc_gfx_mouse_globals` es la disposición de `mouse`.
`BGC_STATE_BLOCK` es el atributo que empaqueta sus bloques.

```c
extern bgc_gfx_state_s *bgc_gfx_state_ptr;
void bgc_gfx_state_bind(void *external);
void bgc_gfx_state_reset(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_state_ptr` | Variable: el estado en uso |
| `bgc_gfx_state_bind` | Usa memoria del llamador como estado; `NULL` vuelve a la de la biblioteca |
| `bgc_gfx_state_reset` | Restaura los valores por defecto del estado |

`bgc_gfx_state_bind` hace que la biblioteca use memoria del llamador con esa disposición (`NULL` vuelve a la suya) y
`bgc_gfx_state_reset` restaura los valores por defecto.

Ajustes que se hacen antes o después de arrancar:

```c
typedef const char *(*bgc_gfx_string_fn)(int64_t id);

typedef int (*bgc_gfx_hold_fn)(void);
```
```c
void bgc_gfx_set_app_title(const char *title);
void bgc_gfx_set_verbose(int on);
void bgc_gfx_set_software(int on);
void bgc_gfx_set_string_resolver(bgc_gfx_string_fn fn);
void bgc_gfx_set_hold_callback(bgc_gfx_hold_fn fn);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_set_app_title` | Título por defecto de la ventana (sin título, `BennuGD`) |
| `bgc_gfx_set_verbose` | Escribe o no los mensajes informativos del dibujo |
| `bgc_gfx_set_software` | Dibuja sin GPU (solo backend SDL_Renderer, antes de `bgc_gfx_set_mode`) |
| `bgc_gfx_set_string_resolver` | Función que da el texto de un identificador de cadena, para los textos enlazados a variables |
| `bgc_gfx_set_hold_callback` | Función que, mientras devuelva 1, para animaciones, fundidos y scrolls |

`bgc_gfx_set_software` dibuja sin GPU (solo con el backend SDL_Renderer, antes de `bgc_gfx_set_mode`). El resolvedor de
cadenas da el texto de un identificador de cadena para los textos enlazados a una variable. Mientras la función de retención
devuelve 1, las animaciones, los fundidos y los scrolls están parados.

Funciones que escriben campos del estado:

```c
void bgc_gfx_scroll_set_pos(int64_t n, double x0, double y0);
int bgc_gfx_scroll_get_pos(int64_t n, double *x0, double *y0);
void bgc_gfx_scroll_set_camera(int64_t n, int64_t instance_id);
void bgc_gfx_scroll_set_ratio(int64_t n, double ratio);
void bgc_gfx_scroll_set_speed(int64_t n, double speed);
void bgc_gfx_scroll_set_z(int64_t n, int64_t z);
void bgc_gfx_scroll_set_follow(int64_t n, int64_t other);
void bgc_gfx_scroll_set_camera_regions(int64_t n, int64_t region1, int64_t region2);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_scroll_set_pos` | Posición (`x0`, `y0`) del scroll `n` |
| `bgc_gfx_scroll_get_pos` | Lee la posición del scroll `n`; devuelve -1 si `n` no es válido |
| `bgc_gfx_scroll_set_camera` | Instancia a la que sigue el scroll (0, ninguna) |
| `bgc_gfx_scroll_set_ratio` | Velocidad relativa del fondo (0, igual que el primer plano) |
| `bgc_gfx_scroll_set_speed` | Tope de velocidad de la cámara (0, sin tope) |
| `bgc_gfx_scroll_set_z` | Profundidad del scroll |
| `bgc_gfx_scroll_set_follow` | Otro scroll del que copiar la posición (-1, ninguno) |
| `bgc_gfx_scroll_set_camera_regions` | Las dos zonas de la cámara (-1, ninguna) |

La cámara es el identificador de la instancia a la que sigue el scroll (0, ninguna), `ratio` la velocidad relativa del fondo
(0, igual que el primer plano), `speed` el tope de la cámara (0, sin tope), y `follow` otro scroll del que copiar la posición
(-1, ninguno). Las regiones de la cámara son -1 para ninguna.

```c
void bgc_gfx_text_set_default_color(uint8_t r, uint8_t g, uint8_t b);
void bgc_gfx_text_set_default_alpha(uint8_t alpha);
void bgc_gfx_text_set_default_z(int64_t z);
void bgc_gfx_text_set_default_region(int64_t region);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_text_set_default_color` | Color de los textos nuevos |
| `bgc_gfx_text_set_default_alpha` | Opacidad de los textos nuevos |
| `bgc_gfx_text_set_default_z` | Profundidad de los textos nuevos |
| `bgc_gfx_text_set_default_region` | Región de los textos nuevos (-1, toda la pantalla) |
```c
void bgc_gfx_background_set_graph(int64_t file, int64_t graph);
void bgc_gfx_background_set_color(uint8_t r, uint8_t g, uint8_t b);
void bgc_gfx_background_set_flags(int64_t flags);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_background_set_graph` | Gráfico de fondo (gráfico 0, sin fondo) |
| `bgc_gfx_background_set_color` | Color que tiñe el fondo |
| `bgc_gfx_background_set_flags` | Flags con los que se dibuja el fondo |

El gráfico 0 quita el fondo; la región de texto -1 es toda la pantalla.

### Fundidos

```c
void bgc_gfx_fade_screen_on(int ms, int region);
void bgc_gfx_fade_screen_off(int ms, int region);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_fade_screen_on` | La pantalla aparece en `ms` milisegundos (región 0, toda) |
| `bgc_gfx_fade_screen_off` | La pantalla se va a negro en `ms` milisegundos |

La pantalla aparece, o se va a negro, en `ms` milisegundos; la región 0 es toda la pantalla.
`bgc_gfx_state.fade_info.fading` vale 1 mientras tanto. `bgc_gfx_fade_on` y `bgc_gfx_fade_set` son los indicadores internos
de fundido en curso y de fundido que aún se dibuja, y `bgc_gfx_fade_initalize` registra el fundido en la lista de dibujo (lo
hace `bgc_gfx_init`).

```c
extern int bgc_gfx_fade_on;
extern int bgc_gfx_fade_set;
void bgc_gfx_fade_initalize(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_fade_on` | Variable interna: hay un fundido en curso |
| `bgc_gfx_fade_set` | Variable interna: hay un fundido que aún se dibuja |
| `bgc_gfx_fade_initalize` | Registra el fundido en la lista de dibujo; lo hace `bgc_gfx_init` |

## Vídeo y ventana

`bgc_gfx_video_init` y `bgc_gfx_video_exit` arrancan y paran el subsistema de vídeo de SDL.

```c
void bgc_gfx_video_init(void);
void bgc_gfx_video_exit(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_video_init` | Arranca el vídeo de SDL |
| `bgc_gfx_video_exit` | Para el vídeo de SDL |

El modo de vídeo actual. Estas variables son de lectura; el modo se cambia con `bgc_gfx_set_mode` y las funciones de la
ventana.

```c
extern int64_t bgc_gfx_scr_initialized;
extern char * bgc_gfx_apptitle;
extern int64_t bgc_gfx_fullscreen;
extern int64_t bgc_gfx_grab_input;
extern int64_t bgc_gfx_frameless;
extern int64_t bgc_gfx_waitvsync;
extern int64_t bgc_gfx_scale_resolution;
extern int64_t bgc_gfx_scale_resolution_aspectratio;
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_scr_initialized` | Variable de lectura: la ventana está creada |
| `bgc_gfx_apptitle` | Variable de lectura: el título de la ventana |
| `bgc_gfx_fullscreen` | Variable de lectura: pantalla completa |
| `bgc_gfx_grab_input` | Variable de lectura: el ratón y el teclado están retenidos en la ventana |
| `bgc_gfx_frameless` | Variable de lectura: ventana sin marco |
| `bgc_gfx_waitvsync` | Variable de lectura: espera el refresco de la pantalla |
| `bgc_gfx_scale_resolution` | Variable de lectura: resolución de la ventana, `ancho * 10000 + alto` |
| `bgc_gfx_scale_resolution_aspectratio` | Variable de lectura: cómo se ajusta la imagen (`BGC_SRA_PRESERVE`, `BGC_SRA_OVERSCAN` o `BGC_SRA_FIT`) |
```c
extern int bgc_gfx_renderer_width;
extern int bgc_gfx_renderer_height;
extern double bgc_gfx_renderer_scale_factor_width;
extern double bgc_gfx_renderer_scale_factor_height;
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_renderer_width` | Variable de lectura: ancho de la imagen que se dibuja |
| `bgc_gfx_renderer_height` | Variable de lectura: alto de la imagen que se dibuja |
| `bgc_gfx_renderer_scale_factor_width` | Variable de lectura: ancho en la ventana dividido por el ancho dibujado |
| `bgc_gfx_renderer_scale_factor_height` | Variable de lectura: alto en la ventana dividido por el alto dibujado |
```c
extern double bgc_gfx_renderer_offset_x;
extern double bgc_gfx_renderer_offset_y;
extern double bgc_gfx_renderer_scaled_width;
extern double bgc_gfx_renderer_scaled_height;
extern int64_t bgc_gfx_gMaxTextureSize;
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_renderer_offset_x` | Variable de lectura: posición horizontal de la imagen en la ventana |
| `bgc_gfx_renderer_offset_y` | Variable de lectura: posición vertical de la imagen en la ventana |
| `bgc_gfx_renderer_scaled_width` | Variable de lectura: ancho de la imagen en la ventana |
| `bgc_gfx_renderer_scaled_height` | Variable de lectura: alto de la imagen en la ventana |
| `bgc_gfx_gMaxTextureSize` | Variable de lectura: mayor lado de textura que admite la GPU |

Los valores de orientación del escalado:

| Constante | Significado |
|---|---|
| `BGC_SRO_NORMAL` | Sin girar |
| `BGC_SRO_LEFT` | Girada a la izquierda |
| `BGC_SRO_DOWN` | Cabeza abajo |
| `BGC_SRO_RIGHT` | Girada a la derecha |


Las funciones de la ventana devuelven 0 si no hay ventana.

```c
int bgc_gfx_window_hide(void);
int bgc_gfx_window_maximize(void);
int bgc_gfx_window_raise(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_window_hide` | Oculta la ventana |
| `bgc_gfx_window_maximize` | Maximiza la ventana |
| `bgc_gfx_window_raise` | Pone la ventana delante |
```c
int bgc_gfx_wm_is_focused(void);
int bgc_gfx_wm_is_visible(void);
int bgc_gfx_wm_exit_requested(void);
void bgc_gfx_wm_request_exit(void);
void bgc_gfx_wm_clear_exit(void);
void bgc_gfx_wm_events(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_wm_is_focused` | Devuelve 1 si la ventana tiene el foco |
| `bgc_gfx_wm_is_visible` | Devuelve 0 si la ventana está minimizada |
| `bgc_gfx_wm_exit_requested` | Devuelve 1 después de pedir el cierre de la ventana |
| `bgc_gfx_wm_request_exit` | Pide el cierre desde el programa |
| `bgc_gfx_wm_clear_exit` | Anula la petición de cierre |
| `bgc_gfx_wm_events` | Procesa los eventos de la ventana; la llama el hook de frame |

`bgc_gfx_wm_exit_requested` vale 1 después de cerrar la ventana; `bgc_gfx_wm_request_exit` hace lo mismo desde el programa
y `bgc_gfx_wm_clear_exit` lo anula. `bgc_gfx_wm_is_visible` vale 0 si la ventana está minimizada. `bgc_gfx_wm_events`
procesa los eventos de la ventana (la llama el hook de frame).

### Tiempo de los frames

```c
void bgc_gfx_frame_init(void);
void bgc_gfx_frame_exit(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_frame_init` | Arranca el reloj de SDL que miden los frames |
| `bgc_gfx_frame_exit` | Lo para |
```c
extern uint64_t bgc_gfx_frames_count;
extern int64_t bgc_gfx_last_frame_ticks;
extern double bgc_gfx_frame_ms;
extern int64_t bgc_gfx_max_jump;
extern int64_t bgc_gfx_jump;
extern int64_t bgc_gfx_FPS_count;
extern int64_t bgc_gfx_FPS_init;
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_frames_count` | Variable: frames transcurridos |
| `bgc_gfx_last_frame_ticks` | Variable: momento del último frame, en milisegundos |
| `bgc_gfx_frame_ms` | Variable: duración de un frame a la velocidad fijada, en milisegundos |
| `bgc_gfx_max_jump` | Variable: máximo de frames seguidos sin dibujar |
| `bgc_gfx_jump` | Variable: distinta de 0 cuando el frame actual no se dibuja |
| `bgc_gfx_FPS_count` | Variable: frames contados en el segundo en curso |
| `bgc_gfx_FPS_init` | Variable: comienzo del segundo en curso |

`bgc_gfx_frames_count` cuenta los frames, `bgc_gfx_last_frame_ticks` es el momento del último en milisegundos,
`bgc_gfx_frame_ms` la duración de un frame a la velocidad fijada, `bgc_gfx_max_jump` el mayor número de frames saltados y
`bgc_gfx_jump` el que se salta ahora; `bgc_gfx_FPS_init` y `bgc_gfx_FPS_count` miden el segundo en curso.

## Gráficos y bibliotecas

`bgc_gfx_bitmap_destroy` libera un gráfico. Con SDL_gpu su textura se libera después de mostrar el frame:
`bgc_gfx_bitmap_release_deferred` libera las pendientes.

```c
void bgc_gfx_bitmap_destroy(bgc_graph * map);
void bgc_gfx_bitmap_release_deferred(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_bitmap_destroy` | Libera un gráfico |
| `bgc_gfx_bitmap_release_deferred` | Libera las texturas pendientes de los gráficos ya destruidos |

Un gráfico nuevo vive en memoria, y pasa a ser una textura al dibujarlo. `bgc_gfx_texture_sync` lo sube ahora (desde el
hilo principal) y `bgc_gfx_bitmap_update_surface` pone al día la copia en memoria después de dibujar en la textura.

```c
void bgc_gfx_texture_sync(bgc_graph * gr);
void bgc_gfx_bitmap_update_surface(bgc_graph * gr);
int bgc_gfx_create_image_for_graph(bgc_graph * gr);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_texture_sync` | Sube ahora el gráfico a la GPU; desde el hilo principal |
| `bgc_gfx_bitmap_update_surface` | Actualiza la copia en memoria después de dibujar en la textura |
| `bgc_gfx_create_image_for_graph` | Crea la imagen de GPU de un gráfico |

> **⚠ AVISO: MUY LENTO. NO LAS LLAMES EN CADA FRAME.** Los píxeles de un gráfico viven en la memoria de vídeo.
> `bgc_gfx_bitmap_lock` los copia a RAM, lo que detiene el programa hasta que la tarjeta gráfica termina todo lo que tenía
> pendiente, y `bgc_gfx_bitmap_unlock` vuelve a subir la imagen entera. Úsalas para crear o cambiar una imagen **una vez**
> (al cargar un nivel, al generar una textura). Para dibujar en cada frame usa las funciones de dibujo, de copia de gráficos
> y `bgc_gfx_put_pixel`.

```c
bgc_surface * bgc_gfx_bitmap_lock(bgc_graph * map);
void bgc_gfx_bitmap_unlock(bgc_graph * map);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_bitmap_lock` | **Muy lenta.** Trae los píxeles del gráfico a RAM y devuelve su `bgc_surface`, o `NULL` (gráfico con paleta, o fallo) |
| `bgc_gfx_bitmap_unlock` | **Lenta.** Vuelve a subir la imagen entera a la memoria de vídeo |

Los píxeles son de 32 bits, en el formato del motor: usa `bgc_surface_map_rgba` para calcular su valor. No dibujes en el
gráfico entre `lock` y `unlock`, no uses el puntero después de `unlock`, y llámalas solo desde el hilo principal. En
BGDScript no hay acceso a la memoria de un gráfico.

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/gfx.h>
#include <bgdcore/sdl_interop.h>

int main( void ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_GFX };
    bgc_init( &cfg );
    bgc_gfx_set_mode( 320, 200, 0 );
    bgc_graph * g = bgc_gfx_bitmap_new( 0, 4, 2, NULL );
    bgc_gfx_put_pixel( g, 1, 0, BGC_BGDCOLOR( 0, 255, 0, 255 ) );

    bgc_surface * s = bgc_gfx_bitmap_lock( g );    /* lento: trae los píxeles de la memoria de vídeo */
    if ( s ) {
        uint32_t * row = ( uint32_t * ) s->pixels;
        printf( "%d\n", row[1] == bgc_surface_map_rgba( s, 0, 255, 0, 255 ) );    /* 1 */
        row[2] = bgc_surface_map_rgba( s, 255, 0, 0, 255 );
        bgc_gfx_bitmap_unlock( g );
    }
    printf( "%d\n", bgc_gfx_get_pixel( g, 2, 0 ) == BGC_BGDCOLOR( 255, 0, 0, 255 ) );    /* 1 */

    bgc_gfx_bitmap_destroy( g );
    bgc_shutdown();
    return 0;
}
```


`bgc_gfx_bitmap_add_cpoint` añade un punto de control, de tipo `bgc_cpoint` (un `bgc_point`), y `bgc_gfx_getRGBA_mask` da
las máscaras de un formato de píxel de `bpp` bits.

```c
typedef bgc_point bgc_cpoint;
```
```c
void bgc_gfx_bitmap_add_cpoint(bgc_graph * map, int64_t x, int64_t y);
void bgc_gfx_getRGBA_mask(int bpp, uint32_t * rmask, uint32_t * gmask, uint32_t * bmask, uint32_t * amask);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_bitmap_add_cpoint` | Añade un punto de control al gráfico |
| `bgc_gfx_getRGBA_mask` | Da las máscaras de rojo, verde, azul y alfa de un formato de `bpp` bits |

| Constante | Significado |
|---|---|
| `BGC_BITMAP_SURFACE_ONLY` | El gráfico conserva solo la copia en memoria |
| `BGC_BITMAP_TEXTURE_STATIC`, `BGC_BITMAP_TEXTURE_STREAMING`, `BGC_BITMAP_TEXTURE_TARGET` | Clase de textura, fija, actualizada a menudo o destino de dibujo, respectivamente |
| `BGC_BITMAP_CB_SHAPE_CIRCLE` | Caja de colisión circular |
| `BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH`, `BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE`, `BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE` | Radio de una caja circular tomado del tamaño del gráfico |

Las bibliotecas de gráficos (`BGC_MAXLIBS` como máximo) son estructuras `bgc_grlib`. `bgc_gfx_syslib` es la biblioteca 0,
la de los gráficos sueltos. `bgc_gfx_grlib_init` prepara la tabla y `bgc_gfx_grlib_newid` reserva el número de una
biblioteca.

```c
typedef struct _grlib {
    bgc_graph ** maps;
    int64_t map_reserved;
    char name[ 64 ];
} bgc_grlib;
```
```c
extern bgc_grlib * bgc_gfx_syslib;
void bgc_gfx_grlib_init(void);
int64_t bgc_gfx_grlib_newid(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_syslib` | Variable: la biblioteca 0, la de los gráficos sueltos |
| `bgc_gfx_grlib_init` | Prepara la tabla de bibliotecas |
| `bgc_gfx_grlib_newid` | Reserva y devuelve el número de una biblioteca |

| Campo | Significado |
|---|---|
| `maps` | Array de gráficos, por código |
| `map_reserved` | Tamaño reservado de ese array |
| `name` | Nombre de la biblioteca |

Los archivos empiezan por una de estas marcas:

| Constante | Significado |
|---|---|
| `BGC_MAP_MAGIC` | Gráfico MAP de 8 bits |
| `BGC_M32_MAGIC` | MAP de 32 bits |
| `BGC_M16_MAGIC` | MAP de 16 bits |
| `BGC_M01_MAGIC` | MAP de 1 bit |
| `BGC_PAL_MAGIC` | Paleta PAL |
| `BGC_FNT_MAGIC` | Fuente FNT |
| `BGC_FNX_MAGIC` | Fuente FNX |
| `BGC_FPG_MAGIC` | Biblioteca FPG de 8 bits |
| `BGC_F32_MAGIC` | FPG de 32 bits |
| `BGC_F16_MAGIC` | FPG de 16 bits |
| `BGC_F01_MAGIC` | FPG de 1 bit |


## Dibujo y mezcla

`bgc_gfx_drawing_custom_blendmode` es la mezcla que usa el dibujo cuando el modo de mezcla es el personalizado.

```c
extern bgc_custom_blendmode bgc_gfx_drawing_custom_blendmode;
void bgc_gfx_draw_rectangle_round_filled(bgc_graph * dest, bgc_region * clip, int64_t x, int64_t y, int64_t x2, int64_t y2, int64_t r);
bgc_drawing * bgc_gfx_drawing_rectangle_round_filled(int64_t x, int64_t y, int64_t w, int64_t h, int64_t radius);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_drawing_custom_blendmode` | Variable: la mezcla personalizada que usa el dibujo |
| `bgc_gfx_draw_rectangle_round_filled` | Dibuja en un gráfico un rectángulo relleno con las esquinas redondeadas (radio `r`) |
| `bgc_gfx_drawing_rectangle_round_filled` | Lo mismo como objeto de dibujo en pantalla, que devuelve |

La primera función dibuja un rectángulo relleno con las esquinas redondeadas en un gráfico; la segunda crea lo mismo como
objeto de dibujo en pantalla.

Los factores y las ecuaciones de un modo de mezcla personalizado:

| Factores | |
|---|---|
| `BGC_GL_ZERO`, `BGC_GL_ONE` | 0 y 1 |
| `BGC_GL_SRC_COLOR`, `BGC_GL_ONE_MINUS_SRC_COLOR` | Color de origen y su complemento |
| `BGC_GL_SRC_ALPHA`, `BGC_GL_ONE_MINUS_SRC_ALPHA` | Alfa de origen y su complemento |
| `BGC_GL_DST_ALPHA`, `BGC_GL_ONE_MINUS_DST_ALPHA` | Alfa de destino y su complemento |
| `BGC_GL_DST_COLOR`, `BGC_GL_ONE_MINUS_DST_COLOR` | Color de destino y su complemento |
| `BGC_GL_SRC_ALPHA_SATURATE` | Alfa de origen, limitado por el destino |
| `BGC_GL_CONSTANT_COLOR`, `BGC_GL_ONE_MINUS_CONSTANT_COLOR`, `BGC_GL_CONSTANT_ALPHA`, `BGC_GL_ONE_MINUS_CONSTANT_ALPHA` | Color o alfa constantes y sus complementos |

Las ecuaciones son `BGC_GL_FUNC_ADD`, `BGC_GL_FUNC_SUBTRACT`, `BGC_GL_FUNC_REVERSE_SUBTRACT`, `BGC_GL_MIN` y
`BGC_GL_MAX`.

## Texto y fuentes

Hay `BGC_MAX_FONTS` fuentes y `BGC_MAX_TEXTS` textos como máximo; una fuente tiene `BGC_MAX_GLYPH` caracteres en su tabla
básica. `bgc_gfx_fonts` es la tabla de fuentes cargadas, de tipo `bgc_font`, y `bgc_gfx_font_get` devuelve una (la fuente 0
es la del sistema, que `bgc_gfx_font_systemfont` construye en el primer uso). `bgc_gfx_font_init` prepara la tabla.

```c
extern bgc_font * bgc_gfx_fonts[BGC_MAX_FONTS];
bgc_font * bgc_gfx_font_get(int64_t id);
int bgc_gfx_font_systemfont(void);
void bgc_gfx_font_init(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_fonts` | Variable: la tabla de fuentes cargadas |
| `bgc_gfx_font_get` | La fuente con ese número; la 0 es la del sistema |
| `bgc_gfx_font_systemfont` | Construye la fuente del sistema |
| `bgc_gfx_font_init` | Prepara la tabla de fuentes |

`bgc_gfx_text_put` dibuja un texto una vez en un gráfico, sin crear un objeto de texto; `bgc_gfx_text_margintop` es el
espacio vacío que tiene encima. `bgc_gfx_text_alloc` crea un texto que no está en la lista, cuyo color se fija y se lee con
las otras dos funciones.

```c
int64_t bgc_gfx_text_put(bgc_graph * dest, void * ptext, bgc_region * region, int64_t fontid, int64_t x, int64_t y, const unsigned char * text);
int64_t bgc_gfx_text_margintop(int64_t fontid, const unsigned char * text);
void * bgc_gfx_text_alloc(void);
void bgc_gfx_text_setrgba_ptext(void * t, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
int64_t bgc_gfx_text_getrgba_ptext(void * t, uint8_t * r, uint8_t * g, uint8_t * b, uint8_t * a);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_text_put` | Dibuja un texto una vez en un gráfico, sin crear un objeto de texto |
| `bgc_gfx_text_margintop` | Píxeles vacíos que quedan encima de ese texto con esa fuente |
| `bgc_gfx_text_alloc` | Crea un texto que no está en la lista de textos |
| `bgc_gfx_text_setrgba_ptext` | Fija el color y la opacidad de ese texto |
| `bgc_gfx_text_getrgba_ptext` | Lee el color y la opacidad; devuelve 0, o -1 |

Estos macros son secuencias de color de terminal que, dentro de un texto, cambian su color:

| Constante | Significado |
|---|---|
| `BGC_COLOR_BLACK` | Negro |
| `BGC_COLOR_MAROON` | Granate |
| `BGC_COLOR_GREEN` | Verde |
| `BGC_COLOR_OLIVE` | Oliva |
| `BGC_COLOR_NAVY` | Azul marino |
| `BGC_COLOR_PURPLE` | Morado |
| `BGC_COLOR_TEAL` | Verde azulado |
| `BGC_COLOR_SILVER` | Plata |
| `BGC_COLOR_GRAY` | Gris |
| `BGC_COLOR_RED` | Rojo |
| `BGC_COLOR_LIME` | Verde lima |
| `BGC_COLOR_YELLOW` | Amarillo |
| `BGC_COLOR_BLUE` | Azul |
| `BGC_COLOR_MAGENTA` | Magenta |
| `BGC_COLOR_AQUA` | Cian |
| `BGC_COLOR_WHITE` | Blanco |


## Instancias en pantalla

`bgc_gfx_instance_create` crea una instancia con gráfico. Una instancia creada con `bgc_instance_create` recibe sus
componentes de dibujo y de colisión con estas funciones, sobre memoria del llamador:

```c
void bgc_collider_init(bgc_collider *c);
void bgc_instance_attach_collider(bgc_instance *o, bgc_collider *c);
```

| Nombre | Qué hace |
|---|---|
| `bgc_collider_init` | Deja un componente de colisión con sus valores por defecto: caja, sin medidas propias |
| `bgc_instance_attach_collider` | Se lo da a una instancia; `NULL` lo quita |

El componente de colisión lo necesita la instancia que pregunta con `bgc_gfx_collision` y la que quiera una caja propia;
`NULL` lo quita. `bgc_gfx_collision_reset` reinicia el recorrido de las colisiones de una instancia; el planificador la llama
antes de ejecutar cada instancia visible, y el código que ejecute instancias por su cuenta la llama también.

```c
void bgc_gfx_collision_reset(bgc_instance * my);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_collision_reset` | Reinicia el recorrido de colisiones de una instancia |

`bgc_gfx_instance_region_out` vale 1 si la caja de la instancia queda fuera de una región.

```c
int bgc_gfx_instance_region_out(bgc_instance * o, int64_t region);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_instance_region_out` | Devuelve 1 si la caja de la instancia queda fuera de la región |

El dibujo de una instancia: en su posición, en una posición de un gráfico, y la función que informa de su `z` y de si es
visible. Un hook puede encargarse de dibujar las instancias de un `ctype`.

```c
typedef void (*bgc_instance_ctype_hook)(bgc_instance * i);
```
```c
void bgc_gfx_draw_instance(void * what, bgc_region * clip);
void bgc_gfx_draw_instance_at(bgc_instance * i, bgc_region * r, double x, double y, bgc_graph * dest);
int bgc_gfx_draw_instance_info(void * what, bgc_region * region, int64_t * z, int64_t * drawme);
void bgc_gfx_register_instance_ctype_hook(int64_t ctype, bgc_instance_ctype_hook hook);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_draw_instance` | Dibuja una instancia en su posición, recortada a la región |
| `bgc_gfx_draw_instance_at` | La dibuja en la posición (`x`, `y`) de un gráfico |
| `bgc_gfx_draw_instance_info` | Informa de su `z` y de si hay algo que dibujar |
| `bgc_gfx_register_instance_ctype_hook` | Función que dibuja las instancias de un `ctype` |

El puntero del ratón se describe en `bgc_gfx_cursor`, de tipo `bgc_cursor`:

```c
typedef struct bgc_cursor {
    int64_t file, graph;
    int64_t z;
    int64_t angle, flags, region;
    double  size, size_x, size_y;
    struct { int64_t x, y, w, h; } clip;
    struct { int64_t x, y; } center;
    uint8_t alpha, color_r, color_g, color_b;
    int64_t blendmode;
    bgc_custom_blendmode custom_blendmode;
    bgc_shader            *shader;
    bgc_shader_parameters *shader_params;
    const int64_t *x, *y;
} bgc_cursor;
```

| Campo | Significado |
|---|---|
| `file`, `graph` | Biblioteca y gráfico del puntero (gráfico 0: no se dibuja uno propio) |
| `x`, `y` | Punteros a las coordenadas donde se dibuja |
| `z` | Profundidad |
| `angle`, `flags`, `region` | Giro en milésimas de grado, flags `BGC_B_...` y región |
| `size`, `size_x`, `size_y` | Escala en porcentaje |
| `clip`, `center` | Parte del gráfico que se dibuja y punto que va en las coordenadas |
| `alpha`, `color_r`, `color_g`, `color_b` | Opacidad y tinte |
| `blendmode`, `custom_blendmode` | Modo de mezcla |
| `shader`, `shader_params` | Shader y sus parámetros |
```c
void bgc_gfx_cursor_reset(void);
void bgc_gfx_cursor_register(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_cursor_reset` | Restaura los valores por defecto del puntero del ratón |
| `bgc_gfx_cursor_register` | Añade a la lista de dibujo el objeto que dibuja el puntero |

`bgc_gfx_cursor_reset` restaura los valores por defecto; `bgc_gfx_cursor_register` añade el objeto que lo dibuja
(`bgc_gfx_init` lo hace si los hooks son automáticos).

## Lista de dibujo

Todo lo que se ve en pantalla está en una lista ordenada por `z`. Cada elemento tiene dos funciones: `info` indica la `z` y
si hay algo que dibujar, y `draw` lo dibuja dentro de la región de recorte.

```c
typedef int (bgc_obj_info)(void * what, bgc_region * clip, int64_t * key, int64_t * ready);

typedef void (bgc_obj_draw)(void * what, bgc_region * clip);

typedef struct _object {
    int64_t z;
    bgc_obj_info * info;
    bgc_obj_draw * draw;
    void * what;
    int64_t ready;
    int64_t seq;
    struct _object * prev;
    struct _object * next;
} bgc_render_object;

typedef struct _container {
    int64_t key;
    bgc_render_object * first_in_key;
    struct _container * prev;
    struct _container * next;
} bgc_render_container;
```
```c
int64_t bgc_gfx_new_object(int64_t z, bgc_obj_info * info, bgc_obj_draw * draw, void * what);
void bgc_gfx_destroy_object(int64_t id);
void bgc_gfx_update_objects(void);
void bgc_gfx_draw_objects(void);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_new_object` | Añade un elemento a la lista de dibujo y devuelve su identificador, o 0 |
| `bgc_gfx_destroy_object` | Quita un elemento de la lista |
| `bgc_gfx_update_objects` | Pide a cada elemento su `z` y su estado; lo hace el hook de frame |
| `bgc_gfx_draw_objects` | Dibuja los elementos; lo hace el hook de frame |
```c
bgc_render_container * bgc_gfx_search_container(int64_t key);
bgc_render_container * bgc_gfx_get_container(int64_t key);
void bgc_gfx_destroy_container(bgc_render_container * ctr);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_search_container` | El contenedor de esa `z`, o `NULL` |
| `bgc_gfx_get_container` | El contenedor de esa `z`, creándolo si no existe |
| `bgc_gfx_destroy_container` | Quita y libera un contenedor |

Los campos de `bgc_render_object` y de `bgc_render_container`:

| Campo | Significado |
|---|---|
| `z` | Profundidad |
| `info`, `draw` | Las dos funciones del elemento |
| `what` | Puntero que reciben |
| `ready` | Si hay algo que dibujar |
| `seq` | Orden de alta, para elementos con la misma `z` |
| `prev`, `next` | Vecinos en la lista |

| Campo | Significado |
|---|---|
| `key` | La `z` que agrupa |
| `first_in_key` | Primer elemento con esa `z` |
| `prev`, `next` | Contenedores vecinos |

`bgc_gfx_new_object` devuelve el identificador del elemento, o 0. `bgc_gfx_update_objects` pide a cada elemento su `z` y su
estado, y `bgc_gfx_draw_objects` los dibuja; el hook de frame llama a las dos. Un contenedor agrupa los elementos de una
misma `z`: `search` lo devuelve o da `NULL`, y `get` lo crea.

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/gfx.h>

static int drawn;
static int info( void * what, bgc_region * clip, int64_t * z, int64_t * ready ) {
    ( void ) what; ( void ) clip; *z = -10; *ready = 1; return 1;
}
static void draw( void * what, bgc_region * clip ) { ( void ) what; ( void ) clip; drawn++; }

int main( void ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_GFX };
    bgc_init( &cfg );
    bgc_gfx_set_mode( 320, 200, 0 );
    int64_t id = bgc_gfx_new_object( -10, info, draw, NULL );
    bgc_gfx_update_objects();
    bgc_gfx_draw_objects();
    printf( "drawn %d\n", drawn );    /* drawn 1 */
    bgc_gfx_destroy_object( id );
    bgc_shutdown();
    return 0;
}
```

### Dibujo de bajo nivel

`bgc_gfx_prepare_renderer` prepara la mezcla de una operación de dibujo a partir de sus flags, y `bgc_gfx_get_bbox`
calcula la caja que ocupa un gráfico dibujado con una posición, flags, ángulo, escala y centro.

```c
int bgc_gfx_prepare_renderer(bgc_graph * dest, bgc_region * clip, int64_t flags, bgc_blendmode * blend_mode);
void bgc_gfx_get_bbox(bgc_region * dest, bgc_region * clip, double x, double y, int64_t flags, int64_t angle, double scalex, double scaley, double centerx, double centery, bgc_graph * gr, bgc_rect * map_clip);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_prepare_renderer` | Prepara la mezcla de una operación de dibujo a partir de sus flags y la mezcla pedida |
| `bgc_gfx_get_bbox` | Calcula en `dest` la caja que ocupa un gráfico con esa posición, flags, ángulo, escala y centro |

`BGC_RESOLXY` y `BGC_RESOLXYZ` convierten en píxeles las coordenadas de una instancia con `resolution`.

## Regiones, scroll y caminos

Hay `BGC_MAX_REGIONS` regiones de pantalla, en `bgc_gfx_regions`. `bgc_gfx_region_new` reserva una a partir de posición y
tamaño, `bgc_gfx_region_destroy` la libera, `bgc_gfx_region_union` reduce la primera a la zona que cubren las dos, y
`bgc_gfx_region_is_empty` dice si no queda zona.

```c
extern bgc_region bgc_gfx_regions[ BGC_MAX_REGIONS ];
bgc_region * bgc_gfx_region_new(int64_t x, int64_t y, int64_t width, int64_t height);
void bgc_gfx_region_destroy(bgc_region *);
void bgc_gfx_region_union(bgc_region * a, bgc_region * b);
int bgc_gfx_region_is_empty(bgc_region * a);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_regions` | Variable: las `BGC_MAX_REGIONS` regiones |
| `bgc_gfx_region_new` | Reserva una región con esa posición y tamaño |
| `bgc_gfx_region_destroy` | Libera una región |
| `bgc_gfx_region_union` | Reduce `a` a la zona que cubren `a` y `b` |
| `bgc_gfx_region_is_empty` | Devuelve 1 si la región no tiene zona |

Los `BGC_MAX_SCROLLS` scrolls están en `bgc_gfx_scrolls`. `bgc_gfx_scroll_draw` dibuja uno dentro de una región, y
`bgc_gfx_scroll_region` pasa una región de las coordenadas del scroll a las de la pantalla.

```c
extern bgc_scrolldata bgc_gfx_scrolls[ BGC_MAX_SCROLLS ];
void bgc_gfx_scroll_draw(int64_t n, bgc_region * clipping);
void bgc_gfx_scroll_region(int64_t n, bgc_region * r);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_scrolls` | Variable: los `BGC_MAX_SCROLLS` scrolls |
| `bgc_gfx_scroll_draw` | Dibuja el scroll `n` dentro de una región de recorte |
| `bgc_gfx_scroll_region` | Pasa una región de las coordenadas del scroll `n` a las de la pantalla |

`bgc_node` es una casilla alcanzada por la búsqueda de caminos:

```c
typedef struct _node {
    int64_t g, h;
    int x, y;
    uint32_t parent;
    uint32_t next, prev;
} bgc_node;
```

| Campo | Significado |
|---|---|
| `g`, `h` | Coste desde el origen y coste estimado hasta el destino |
| `x`, `y` | Casilla |
| `parent` | Nodo anterior del camino, más 1 (0: ninguno) |
| `next`, `prev` | Vecinos en la lista de pendientes, más 1 (0: ninguno) |

Un programa no necesita estos campos: crea la rejilla con `bgc_gfx_path_new` y solo la pasa a las demás funciones.

Las celdas pendientes de una búsqueda se guardan por coste total: `bgc_path_level` contiene las celdas del mismo coste (`f`, `first`, `last`) y `bgc_path_open` los niveles de uno de los dos extremos de la búsqueda (`level`, `count`, `size`). Son internas de la rejilla; un programa no las usa.

## Shaders

La clase de un parámetro uniform (una variable que el programa pasa al shader) es una de estas:

| Constante | Significado |
|---|---|
| `BGC_UNIFORM_INT` | Un entero |
| `BGC_UNIFORM_INT_ARRAY` | Array de enteros |
| `BGC_UNIFORM_INT2_ARRAY`, `BGC_UNIFORM_INT3_ARRAY`, `BGC_UNIFORM_INT4_ARRAY` | Array de vectores de 2, 3 o 4 enteros |
| `BGC_UNIFORM_UINT` | Un entero sin signo |
| `BGC_UNIFORM_UINT_ARRAY`, `BGC_UNIFORM_UINT2_ARRAY`, `BGC_UNIFORM_UINT3_ARRAY`, `BGC_UNIFORM_UINT4_ARRAY` | Arrays de enteros sin signo, sueltos o en vectores de 2, 3 o 4 |
| `BGC_UNIFORM_FLOAT` | Un decimal |
| `BGC_UNIFORM_FLOAT_ARRAY`, `BGC_UNIFORM_FLOAT2_ARRAY`, `BGC_UNIFORM_FLOAT3_ARRAY`, `BGC_UNIFORM_FLOAT4_ARRAY` | Arrays de decimales, sueltos o en vectores de 2, 3 o 4 |
| `BGC_UNIFORM_MATRIX` | Matriz |
| `BGC_SHADER_IMAGE` | Una imagen (textura) |

Estas funciones clasifican esos valores:

```c
static inline int bgc_gfx_shader_type_is_scalar(int t);
static inline int bgc_gfx_shader_type_is_integer_scalar(int t);
static inline int bgc_gfx_shader_type_is_vector(int t);
static inline int bgc_gfx_shader_type_is_matrix(int t);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_shader_type_is_scalar` | Devuelve 1 si el tipo es un solo número |
| `bgc_gfx_shader_type_is_integer_scalar` | Devuelve 1 si es un solo número entero |
| `bgc_gfx_shader_type_is_vector` | Devuelve 1 si es un array o vector de enteros o decimales |
| `bgc_gfx_shader_type_is_matrix` | Devuelve 1 si es una matriz |

`bgc_shader_block` tiene las posiciones de los atributos estándar, y cada elemento de un juego de parámetros es un
`bgc_shader_param`:

```c
typedef struct { int position_loc, texcoord_loc, color_loc, modelViewProjection_loc; } bgc_shader_block;

typedef struct {
    int type;
    int location;
    int image_unit;
    int num_matrices;
    int num_rows;
    int num_columns;
    int transpose;
    int n_values;
    BGC_EXTENSION union {
        int32_t value;
        uint32_t uvalue;
        float fvalue;
        void * values;
    };
} bgc_shader_param;
```

| Campo | Significado |
|---|---|
| `position_loc`, `texcoord_loc`, `color_loc` | Posiciones de los atributos de vértice, textura y color |
| `modelViewProjection_loc` | Posición del uniform de la matriz de transformación |

| Campo | Significado |
|---|---|
| `type` | Clase del parámetro (tabla de arriba) |
| `location` | Posición del uniform en el shader |
| `image_unit` | Unidad de textura, para una imagen |
| `num_matrices`, `num_rows`, `num_columns`, `transpose` | Medidas de las matrices y si se trasponen |
| `n_values` | Cuántos valores |
| `value`, `uvalue`, `fvalue`, `values` | El valor: entero, sin signo, decimal o puntero a un array |

`bgc_gfx_shader_activate` convierte un shader en el actual (`bgc_gfx_g_current_shader`; `NULL`, el predeterminado),
`bgc_gfx_shader_apply_parameters` le envía un juego de parámetros y `bgc_gfx_shader_get_param` lee uno.

```c
extern bgc_shader * bgc_gfx_g_current_shader;
void bgc_gfx_shader_activate(bgc_shader * shader);
void bgc_gfx_shader_apply_parameters(bgc_shader_parameters* params);
int bgc_gfx_shader_get_param(bgc_shader_parameters * params, int location, int *type, int *n_values, void **values, int *image_unit, int *num_matrices, int *num_rows, int *num_columns, int *transpose);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_g_current_shader` | Variable: el shader activo (`NULL`, el predeterminado) |
| `bgc_gfx_shader_activate` | Convierte un shader en el activo |
| `bgc_gfx_shader_apply_parameters` | Envía al shader un juego de parámetros |
| `bgc_gfx_shader_get_param` | Lee el parámetro de una posición: tipo, número de valores, valores y medidas |

## Reproducción de vídeo

`media.h` es lo que usan las funciones `media_*` de BGDScript. Además de las de la parte 2:

```c
void bgc_gfx_media_init(void);
void bgc_gfx_media_exit(void);
void bgc_gfx_media_pause(bgc_media *mh);
void bgc_gfx_media_resume(bgc_media *mh);
void bgc_gfx_media_pause_action(bgc_media *mh, int do_pause);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_media_init` | Arranca el audio de SDL para el vídeo |
| `bgc_gfx_media_exit` | Para ese audio |
| `bgc_gfx_media_pause` | Pausa la reproducción |
| `bgc_gfx_media_resume` | La continúa |
| `bgc_gfx_media_pause_action` | Pausa si `do_pause` no es 0; si es 0, continúa |
```c
int64_t bgc_gfx_media_get_time(bgc_media *mh);
int64_t bgc_gfx_media_get_duration(bgc_media *mh);
int bgc_gfx_media_get_mute(bgc_media *mh);
void bgc_gfx_media_set_mute(bgc_media *mh, int status);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_media_get_time` | Tiempo reproducido, en milisegundos; -1 sin vídeo |
| `bgc_gfx_media_get_duration` | Duración en milisegundos; -1 si no se puede saber |
| `bgc_gfx_media_get_mute` | Devuelve 1 silenciado, 0 no, -1 sin vídeo |
| `bgc_gfx_media_set_mute` | Silencia (1) o no (0) |

Los tiempos están en milisegundos. `media_theora.h` es el reproductor que hay debajo, sobre un `bgc_thr_id`:

```c
bgc_thr_id* bgc_gfx_thr_open(const char *fname, const uint32_t timeout);
int bgc_gfx_thr_update(bgc_thr_id *ctx);
void bgc_gfx_thr_close(bgc_thr_id *ctx);
int bgc_gfx_thr_get_video_size(bgc_thr_id *ctx, int *w, int *h);
int bgc_gfx_thr_get_state(bgc_thr_id *ctx);
int bgc_gfx_thr_get_time(bgc_thr_id *ctx);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_thr_open` | Abre un archivo de vídeo y empieza a decodificar; `timeout` en milisegundos. `NULL` si falla |
| `bgc_gfx_thr_update` | Decodifica lo que toca; devuelve 1 cuando hay un fotograma nuevo |
| `bgc_gfx_thr_close` | Para la decodificación y libera todo |
| `bgc_gfx_thr_get_video_size` | Ancho y alto del vídeo; devuelve 0, o -1 |
| `bgc_gfx_thr_get_state` | El estado (`BGC_MEDIA_STATUS_...` de la tabla de abajo) |
| `bgc_gfx_thr_get_time` | Tiempo reproducido, en milisegundos |
```c
void bgc_gfx_thr_pause(bgc_thr_id *ctx, int action);
int bgc_gfx_thr_get_mute(bgc_thr_id *ctx);
void bgc_gfx_thr_set_mute(bgc_thr_id *ctx, int status);
int bgc_gfx_thr_get_volume(bgc_thr_id *ctx);
int bgc_gfx_thr_set_volume(bgc_thr_id *ctx, int volume);
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_thr_pause` | Pausa (1) o continúa (0) |
| `bgc_gfx_thr_get_mute` | Devuelve 1 silenciado, 0 no, -1 con `NULL` |
| `bgc_gfx_thr_set_mute` | Silencia (distinto de 0) o no (0) |
| `bgc_gfx_thr_get_volume` | El volumen, de 0 a 128; -1 con `NULL` |
| `bgc_gfx_thr_set_volume` | Fija el volumen (0 a 128) y devuelve el anterior, o -1 |

`bgc_gfx_thr_update` decodifica lo que toca y devuelve 1 cuando hay un fotograma nuevo. El volumen va de 0 a 128. Los estados:

| Constante | Significado |
|---|---|
| `BGC_MEDIA_STATUS_ERROR` | Error, o no hay vídeo |
| `BGC_MEDIA_STATUS_STOPPED` | Parado |
| `BGC_MEDIA_STATUS_PLAYING` | Reproduciendo |
| `BGC_MEDIA_STATUS_PAUSED` | En pausa |
| `BGC_MEDIA_STATUS_ENDED` | Terminado |


## Acceso a SDL

`sdl_interop.h` da acceso a la ventana, al objeto que dibuja en ella y a las imágenes en memoria. No lo incluye
`bgdcore.h`: añade `#include <bgdcore/sdl_interop.h>`.

| Nombre | Significado |
|---|---|
| `bgc_surface` | Imagen en memoria. Campos: `w`, `h` (tamaño), `pitch` (bytes por fila), `pixels` (los píxeles) |
| `bgc_window` | La ventana |
| `bgc_renderer` | El objeto que dibuja en la ventana |
| `bgc_renderer_info` | Datos del objeto que dibuja |
| `bgc_pixel_format` | Formato de los píxeles |
| `bgc_rwops` | Archivo tal como lo leen las bibliotecas de imagen y sonido |
| `bgc_filter` | Filtro al escalar (solo backend SDL_gpu) |
| `BGC_FILTER_NEAREST` | Sin suavizado |
| `BGC_FILTER_LINEAR` | Suavizado |
| `BGC_FILTER_LINEAR_MIPMAP` | Suavizado con mipmaps |
| `bgc_texture` | Un gráfico como textura, en memoria de vídeo (campo `tex` de `bgc_graph`) |
| `BGC_PIXELFORMAT_RGBA8888`, `BGC_PIXELFORMAT_ARGB8888` | Formatos de píxel del motor (campo `format` de `bgc_pixel_format`): con SDL_gpu y con SDL_Renderer |
| `BGC_RENDERER_SOFTWARE`, `BGC_RENDERER_ACCELERATED`, `BGC_RENDERER_PRESENTVSYNC`, `BGC_RENDERER_TARGETTEXTURE` | Bits del campo `flags` de `bgc_renderer_info`: por software, acelerado, sincronizado con el monitor, puede dibujar en texturas |

```c
extern bgc_window * bgc_gfx_gWindow;
extern bgc_renderer * bgc_gfx_gRenderer;
extern bgc_renderer_info bgc_gfx_gRendererInfo;
extern bgc_pixel_format * bgc_gfx_gPixelFormat;
bgc_pixel_format * bgc_gfx_get_system_pixel_format(void);
extern bgc_filter bgc_gfx_filter_mode;
```

| Nombre | Qué hace |
|---|---|
| `bgc_gfx_gWindow` | Variable: la ventana (`bgc_window`) |
| `bgc_gfx_gRenderer` | Variable: el objeto que dibuja en la ventana (`bgc_renderer`) |
| `bgc_gfx_gRendererInfo` | Variable: los datos de ese objeto (`bgc_renderer_info`) |
| `bgc_gfx_gPixelFormat` | Variable: el formato de píxel de los gráficos (`bgc_pixel_format`) |
| `bgc_gfx_get_system_pixel_format` | Devuelve ese formato, creándolo si hace falta |
| `bgc_gfx_filter_mode` | Variable: filtro al escalar, sin suavizado (por defecto) o lineal |

`bgc_file_rwops` envuelve un archivo abierto en un `bgc_rwops`; al cerrarlo se cierra el archivo. `bgc_gfx_bitmap_new` crea
un gráfico a partir de una copia de una superficie, o uno vacío del tamaño indicado. `bgc_gfx_thr_set_shadow_surface` hace
que el reproductor de vídeo escriba además cada fotograma en una superficie.

```c
bgc_rwops *bgc_file_rwops(bgc_file *fp);
bgc_graph * bgc_gfx_bitmap_new(int64_t code, int64_t width, int64_t height, bgc_surface * surface);
void bgc_gfx_thr_set_shadow_surface(bgc_thr_id *ctx, bgc_surface *shadow);
```

| Nombre | Qué hace |
|---|---|
| `bgc_file_rwops` | Envuelve un archivo abierto en un `bgc_rwops`; al cerrarlo se cierra el archivo |
| `bgc_gfx_bitmap_new` | Gráfico nuevo de ese tamaño, o con la copia de una superficie (`bgc_surface`, imagen en memoria) |
| `bgc_gfx_thr_set_shadow_surface` | El reproductor escribe además cada fotograma en esa superficie |

```c
bgc_surface * bgc_surface_new(int64_t width, int64_t height);
void bgc_surface_free(bgc_surface * surface);
uint32_t bgc_surface_map_rgba(const bgc_surface * surface, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
int bgc_rwops_close(bgc_rwops *rw);
```

| Nombre | Qué hace |
|---|---|
| `bgc_surface_new` | Superficie vacía de ese tamaño, con el formato de píxel del motor. `NULL` si falla |
| `bgc_surface_free` | Libera una superficie |
| `bgc_surface_map_rgba` | Valor de píxel de ese color en esa superficie, para escribirlo en `pixels` |
| `bgc_rwops_close` | Cierra un `bgc_rwops`, y con él el archivo. 0 si va bien, negativo si falla |

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/sdl_interop.h>

int main( int argc, char ** argv ) {
    bgc_config cfg = { .struct_size = sizeof cfg, .flags = BGC_INIT_PLATFORM };
    bgc_init( &cfg );
    bgc_surface * s = bgc_surface_new( 4, 2 );
    uint32_t * first = ( uint32_t * ) s->pixels;
    first[0] = bgc_surface_map_rgba( s, 255, 0, 0, 255 );    /* el primer píxel, en rojo */
    bgc_graph * g = bgc_gfx_bitmap_new( 0, 0, 0, s );
    bgc_surface_free( s );
    printf( "%d %d\n", (int) g->width, (int) g->height );    /* 4 2 */
    bgc_shutdown();
    return 0;
}
```
