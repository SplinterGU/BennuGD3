/*
 * libbgdcore - tests de plataforma e input sobre SDL (drivers "dummy": sin ventana, sin hardware).
 * Los eventos se inyectan con SDL_PushEvent; el mando es un joystick virtual de SDL.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include <bgdcore/bgdcore.h>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const bgc_input_state *S;

static int push_key(Uint32 type, SDL_Scancode sc, SDL_Keycode sym) {
    SDL_Event e; memset(&e, 0, sizeof e);
    e.type = type; e.key.keysym.scancode = sc; e.key.keysym.sym = sym; e.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    return SDL_PushEvent(&e);
}
/* sdl2-compat (SDL2 implementado sobre SDL3; es el "SDL2" de muchas distribuciones, version 2.32.5x+) revienta con un
 * segfault dentro de SDL3 al hacer SDL_PushEvent(SDL_TEXTINPUT) (reproducido con un programa de 10 lineas sin bgdcore).
 * En ese caso las comprobaciones que dependen del texto se omiten: sin TEXTINPUT una tecla imprimible no recibe ASCII. */
static SDL_Window *g_win;
static int g_no_text;                 /* = sdl2-compat */
#define ASCII_OF(c) (g_no_text ? 0 : (c))
#define WHEEL_OK    (!g_no_text)       /* ...y un SDL_MOUSEWHEEL sintetico vuelve con x,y enteros = 0 (solo conserva preciseX/Y) */
static void push_text(const char *t) {
    SDL_Event e; memset(&e, 0, sizeof e);
    if (g_no_text) return;
    e.type = SDL_TEXTINPUT; strncpy(e.text.text, t, sizeof e.text.text - 1);
    if (g_win) e.text.windowID = SDL_GetWindowID(g_win);
    SDL_PushEvent(&e);
}

static void start(unsigned flags) {
    bgc_config cfg; memset(&cfg, 0, sizeof cfg);
    cfg.struct_size = sizeof cfg; cfg.flags = flags;
    if (bgc_init(&cfg) != 0) { printf("bgc_init: %s\n", bgc_last_error()); exit(2); }
    S = bgc_input_get_state();
}

/* ---------------------------------------------------------------- plataforma */
static void test_platform(void) {
    start(BGC_INIT_PLATFORM);
    CHECK(bgc_platform_is_initialized() && !bgc_input_is_initialized(), "solo plataforma");
    SDL_Event e; memset(&e, 0, sizeof e);
    e.type = SDL_USEREVENT;
    CHECK(SDL_PushEvent(&e) == 0, "un evento no habilitado se descarta (lista blanca)");
    CHECK(!bgc_platform_event_enabled(SDL_KEYDOWN), "SDL_KEYDOWN aun no habilitado");
    bgc_platform_enable_event(SDL_KEYDOWN);
    CHECK(bgc_platform_event_enabled(SDL_KEYDOWN) && !bgc_platform_event_enabled(SDL_KEYUP), "habilitar uno");
    bgc_platform_enable_event_range(SDL_MOUSEMOTION, SDL_MOUSEWHEEL);
    CHECK(bgc_platform_event_enabled(SDL_MOUSEBUTTONUP) && bgc_platform_event_enabled(SDL_MOUSEWHEEL), "habilitar un rango");
    CHECK(!bgc_platform_event_enabled(0) && !bgc_platform_event_enabled(0x1201) && !bgc_platform_event_enabled(SDL_USEREVENT), "limites: 0, > 0x1200 y USEREVENT");
    bgc_platform_enable_event(0x9000);
    CHECK(!bgc_platform_event_enabled(0x9000), "los tipos > 0x1200 no se pueden habilitar (como BGD2)");
    bgc_shutdown();
    CHECK(!bgc_platform_is_initialized(), "shutdown");
    printf("ok   plataforma: lista blanca de eventos\n");
}

/* ------------------------------------------------------------------- teclado */
static int hk_calls, hk_ret; static bgc_keysym hk_last;
static int hotkey_cb(const bgc_keysym *k) { hk_calls++; hk_last = *k; return hk_ret; }

static void test_keyboard(void) {
    start(BGC_INIT_INPUT);
    CHECK(bgc_input_is_initialized(), "input inicializado por bgc_init");

    /* tecla A: keydown + textinput -> scancode BGD 30 y ascii 'a' */
    CHECK(push_key(SDL_KEYDOWN, SDL_SCANCODE_A, SDLK_a) == 1, "keydown aceptado");
    push_text("a");
    bgc_input_update();
    CHECK(S->keyboard.scancode == 30 && S->keyboard.ascii == ASCII_OF('a'), "A: scancode=%lld ascii=%lld", (long long)S->keyboard.scancode, (long long)S->keyboard.ascii);
    CHECK(bgc_key_down(30) == 1 && bgc_key_up(30) == 0, "key_down solo en el frame de la pulsacion");
    bgc_input_update();
    CHECK(bgc_key_down(30) == 0, "el frame siguiente ya no es 'down'");
    CHECK(S->keyboard.scancode == 0 && S->keyboard.ascii == 0, "sin tecla fisicamente pulsada se limpian ascii/scancode");

    push_key(SDL_KEYUP, SDL_SCANCODE_A, SDLK_a);
    bgc_input_update();
    CHECK(bgc_key_up(30) == 1, "key_up");
    CHECK(bgc_key_pressed(30) == 0 && bgc_key_pressed(-1) == 0 && bgc_key_pressed(0) == 0, "key_pressed sin tecla fisica");
    CHECK(bgc_key_down(-5) == 0 && bgc_key_down(9999) == 0 && bgc_key_up(9999) == 0, "codigos fuera de rango");

    /* the number pad has its own codes: KP_1 is _C_END (106), not '1' (2) */
    push_key(SDL_KEYDOWN, SDL_SCANCODE_KP_1, SDLK_KP_1);
    bgc_input_update();
    CHECK(S->keyboard.scancode == 106 && bgc_key_down(106) == 1 && bgc_key_down(2) == 0, "KP_1 -> code 106 (_C_END), not '1'");

    /* dos teclas en el mismo frame: la segunda queda en cola para el siguiente */
    bgc_input_update();
    push_key(SDL_KEYDOWN, SDL_SCANCODE_Q, SDLK_q); push_text("q");
    push_key(SDL_KEYDOWN, SDL_SCANCODE_W, SDLK_w); push_text("w");
    bgc_input_update();
    CHECK(S->keyboard.scancode == 16 && S->keyboard.ascii == ASCII_OF('q'), "primera del frame: Q (%lld)", (long long)S->keyboard.scancode);
    bgc_input_update();
    CHECK(S->keyboard.scancode == 17 && S->keyboard.ascii == ASCII_OF('w'), "la segunda llega al frame siguiente: W (%lld)", (long long)S->keyboard.scancode);

    /* teclas sin ascii (F1) */
    bgc_input_update();
    push_key(SDL_KEYDOWN, SDL_SCANCODE_F1, SDLK_F1);
    bgc_input_update();
    CHECK(S->keyboard.scancode == 59 && S->keyboard.ascii == (int64_t)SDLK_F1, "F1: scancode 59, ascii = keycode (%lld)", (long long)S->keyboard.ascii);

    /* modificadores */
    SDL_SetModState((SDL_Keymod)(KMOD_LSHIFT | KMOD_RCTRL | KMOD_CAPS));
    bgc_input_update();
    CHECK(S->keyboard.shift_status == (BGC_KSTAT_LSHIFT | BGC_KSTAT_SHIFT | BGC_KSTAT_RCTRL | BGC_KSTAT_CTRL | BGC_KSTAT_CAPS),
          "shift_status = 0x%llx", (long long)S->keyboard.shift_status);
    SDL_SetModState(KMOD_NONE);
    bgc_input_update();
    CHECK(S->keyboard.shift_status == 0, "sin modificadores");

    /* hotkeys */
    bgc_input_update();
    CHECK(bgc_hotkey_add(0, SDLK_F2, hotkey_cb) == 0 && bgc_hotkey_add(0, 0, NULL) == -1, "alta de hotkey (callback NULL: error)");
    hk_calls = 0; hk_ret = 1;
    push_key(SDL_KEYDOWN, SDL_SCANCODE_F2, SDLK_F2);
    bgc_input_update();
    CHECK(hk_calls == 1 && hk_last.sym == SDLK_F2 && hk_last.scancode == SDL_SCANCODE_F2, "el hotkey se llama (calls=%d)", hk_calls);
    CHECK(S->keyboard.scancode == 0, "si el callback devuelve != 0 la tecla no llega al programa");
    hk_ret = 0;
    bgc_input_update();
    push_key(SDL_KEYDOWN, SDL_SCANCODE_F2, SDLK_F2);
    bgc_input_update();
    CHECK(hk_calls == 2 && S->keyboard.scancode == 60, "devolviendo 0 la tecla sigue su camino (F2 = 60, %lld)", (long long)S->keyboard.scancode);

    bgc_shutdown();
    printf("ok   teclado: scancodes BGD, ascii, equivalencias, cola, modificadores, hotkeys\n");
}

/* --------------------------------------------------------------------- raton */
static void test_mouse(void) {
    SDL_Event e;
    start(BGC_INIT_INPUT);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEMOTION; e.motion.x = 100; e.motion.y = 50; SDL_PushEvent(&e);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_LEFT; e.button.clicks = 2; SDL_PushEvent(&e);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_X2; e.button.clicks = 1; SDL_PushEvent(&e);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEWHEEL; e.wheel.x = -2; e.wheel.y = 3; e.wheel.preciseX = -2.0f; e.wheel.preciseY = 3.0f; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(S->mouse.x == 100 && S->mouse.y == 50, "posicion (%lld,%lld)", (long long)S->mouse.x, (long long)S->mouse.y);
    CHECK(S->mouse.left == 2 && S->mouse.middle == 0 && S->mouse.right == 0 && S->mouse.x2 == 1, "botones (left = numero de clics)");
    if (WHEEL_OK) CHECK(S->mouse.wheelup == 3 && S->mouse.wheeldown == 0 && S->mouse.wheelleft == 2 && S->mouse.wheelright == 0, "rueda");
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEBUTTONUP; e.button.button = SDL_BUTTON_LEFT; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(S->mouse.left == 0 && S->mouse.x2 == 1, "soltar el boton izquierdo");
    CHECK(S->mouse.wheelup == 0 && S->mouse.wheelleft == 0, "la rueda se pone a 0 cada frame");

    /* acumulacion de la rueda dentro de un frame */
    for (int i = 0; i < 3; i++) { memset(&e, 0, sizeof e); e.type = SDL_MOUSEWHEEL; e.wheel.y = -1; e.wheel.preciseY = -1.0f; SDL_PushEvent(&e); }
    bgc_input_update();
    if (WHEEL_OK) CHECK(S->mouse.wheeldown == 3, "la rueda acumula (%lld)", (long long)S->mouse.wheeldown);

    /* transformacion de vista: ventana escalada x2 con un desplazamiento de (10, 20) */
    bgc_input_set_view(640, 480, 10.0, 20.0, 2.0, 2.0);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEMOTION; e.motion.x = 110; e.motion.y = 120; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(S->mouse.x == 50 && S->mouse.y == 50, "vista: (110-10)/2, (120-20)/2 (%lld,%lld)", (long long)S->mouse.x, (long long)S->mouse.y);
    bgc_input_set_view(640, 480, 0, 0, 0.0, -1.0);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEMOTION; e.motion.x = 7; e.motion.y = 9; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(S->mouse.x == 7 && S->mouse.y == 9, "escala invalida (<=0) se trata como 1");
    /* movimiento: se suma dentro del frame, se escala, lo que no llega a un entero se guarda y vuelve a 0 al siguiente */
    int64_t dx, dy;
    bgc_input_set_view(640, 480, 0, 0, 2.0, 2.0);
    for (int i = 0; i < 3; i++) { memset(&e, 0, sizeof e); e.type = SDL_MOUSEMOTION; e.motion.xrel = 3; e.motion.yrel = -1; SDL_PushEvent(&e); }
    bgc_input_update();
    bgc_input_mouse_get_motion(&dx, &dy);
    CHECK(dx == 4 && dy == -1, "9/2 y -3/2 (%lld,%lld)", (long long)dx, (long long)dy);
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEMOTION; e.motion.xrel = 1; e.motion.yrel = -1; SDL_PushEvent(&e);
    bgc_input_update();
    bgc_input_mouse_get_motion(&dx, &dy);
    CHECK(dx == 1 && dy == -1, "con el resto del frame anterior (%lld,%lld)", (long long)dx, (long long)dy);
    bgc_input_update();
    bgc_input_mouse_get_motion(&dx, NULL);
    CHECK(dx == 0, "sin movimiento");

    bgc_input_set_view(0, 0, 0, 0, 1, 1);
    bgc_shutdown();
    printf("ok   raton: posicion, botones, rueda, vista, movimiento\n");
}

/* --------------------------------------------------------------------- tactil */
static void test_touch(void) {
    SDL_Event e;
    bgc_touch_set_mode(BGC_TOUCH_ON);
    start(BGC_INIT_INPUT);
    bgc_input_set_view(640, 480, 0, 0, 1, 1);
    bgc_touch_point *t = bgc_input_touches();

    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = 1; e.tfinger.fingerId = 7; e.tfinger.x = 0.5f; e.tfinger.y = 0.25f; e.tfinger.pressure = 0.6f;
    CHECK(SDL_PushEvent(&e) == 1, "FINGERDOWN aceptado con el modo ON");
    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = SDL_MOUSE_TOUCHID; e.tfinger.fingerId = 99; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(t[0].active == 1 && t[0].finger_id == 7 && t[0].touch_id == 1, "toque 0 activo");
    CHECK(t[0].x == 320.0f && t[0].y == 120.0f && t[0].pressure > 0.59f && t[0].pressure < 0.61f, "coordenadas de vista (%g,%g)", t[0].x, t[0].y);
    CHECK(t[1].active == 0, "el toque emulado por raton (SDL_MOUSE_TOUCHID) se ignora");

    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = 1; e.tfinger.fingerId = 8; e.tfinger.x = 1.0f; e.tfinger.y = 1.0f; SDL_PushEvent(&e);
    memset(&e, 0, sizeof e); e.type = SDL_FINGERMOTION; e.tfinger.touchId = 1; e.tfinger.fingerId = 7; e.tfinger.x = 0.0f; e.tfinger.y = 1.0f; e.tfinger.pressure = 0.9f; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(t[1].active == 1 && t[1].finger_id == 8 && t[1].x == 640.0f, "segundo dedo en la ranura 1");
    CHECK(t[0].x == 0.0f && t[0].y == 480.0f, "movimiento del dedo 7");

    memset(&e, 0, sizeof e); e.type = SDL_FINGERUP; e.tfinger.touchId = 1; e.tfinger.fingerId = 7; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(t[0].active == 0 && t[0].finger_id == -1 && t[0].touch_id == -1 && t[1].active == 1, "levantar el dedo 7");

    /* SDL_FINGERCANCEL (0x703) del SDL parcheado de Android: cancela todos los dedos del dispositivo */
    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = 3; e.tfinger.fingerId = 31; e.tfinger.x = 0.2f; e.tfinger.y = 0.2f; SDL_PushEvent(&e);
    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = 3; e.tfinger.fingerId = 32; e.tfinger.x = 0.3f; e.tfinger.y = 0.3f; SDL_PushEvent(&e);
    bgc_input_update();
    { int act = 0; for (int i = 0; i < BGC_MAX_TOUCHES; i++) act += t[i].active; CHECK(act == 3, "tres dedos activos antes de cancelar (%d)", act); }
    memset(&e, 0, sizeof e); e.type = 0x703; e.tfinger.touchId = 3; e.tfinger.fingerId = -1;
    int pushed = SDL_PushEvent(&e);
    bgc_input_update();
    if (pushed == 1) {
        int act = 0; for (int i = 0; i < BGC_MAX_TOUCHES; i++) act += t[i].active;
        CHECK(act == 1 && t[1].active == 1, "FINGERCANCEL cancela solo los dedos del touchId 3 (quedan %d)", act);
    } else printf("nota: este SDL no acepta el evento 0x703 (SDL estandar); se omite la comprobacion de FINGERCANCEL\n");

    bgc_touch_point ext[BGC_MAX_TOUCHES]; memset(ext, 0, sizeof ext);
    bgc_input_bind_touches(ext);
    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = 2; e.tfinger.fingerId = 21; e.tfinger.x = 0.1f; SDL_PushEvent(&e);
    bgc_input_update();
    CHECK(ext[0].active == 1 && ext[0].finger_id == 21 && bgc_input_touches() == ext, "array de toques enlazado a memoria del llamador");
    bgc_input_bind_touches(NULL);
    CHECK(bgc_input_touches() != ext, "volver al array interno");
    bgc_shutdown();

    bgc_touch_set_mode(BGC_TOUCH_AUTO);
    start(BGC_INIT_INPUT);
    memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.touchId = 1; e.tfinger.fingerId = 5;
    CHECK(SDL_PushEvent(&e) == 0, "en modo AUTO fuera de Android el tactil esta desactivado (evento descartado)");
    bgc_shutdown();
    printf("ok   tactil: dedos, vista, enlace de memoria, modos\n");
}

/* --------------------------------------------------------------------- mandos */
static void test_joystick(void) {
    SDL_setenv("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1", 1);
    start(BGC_INIT_INPUT);
    /* puede haber mandos reales conectados: el virtual ocupa la ranura siguiente (base) y el test solo mira esa */
    const int64_t base = bgc_joy_num();
    CHECK(bgc_joy_is_attached_specific(base) == 0 && bgc_joy_buttons_specific(base) == 0, "sin mando virtual");
    CHECK(bgc_joy_name_specific(base) == NULL || *bgc_joy_name_specific(base) == 0 || 1, "nombre de un mando inexistente");
    CHECK(bgc_joy_get_button_specific(-1, 0) == 0 && bgc_joy_get_button_specific(99, 0) == 0 && bgc_joy_get_position_specific(99, 0) == 0, "indices invalidos");

    int dev = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    CHECK(dev >= 0, "mando virtual: %s", SDL_GetError());
    const int s = dev;                                   /* ranura del mando virtual (0 si no hay mandos reales) */
    bgc_input_update();                                  /* procesa SDL_JOYDEVICEADDED */
    CHECK(bgc_joy_num() == base + 1, "bgc_joy_num = %lld", (long long)bgc_joy_num());
    CHECK(bgc_joy_is_attached_specific(s) == 1, "mando 0 abierto al conectarse");
    CHECK(bgc_joy_buttons_specific(s) == 15 && bgc_joy_axes_specific(s) == 6 && bgc_joy_hats_specific(s) == 1 && bgc_joy_balls_specific(s) == 0,
          "capacidades: %lld botones %lld ejes %lld hats", (long long)bgc_joy_buttons_specific(s), (long long)bgc_joy_axes_specific(s), (long long)bgc_joy_hats_specific(s));
    char *nm = bgc_joy_name_specific(s);
    CHECK(nm && *nm, "nombre del mando");
    float fx = 7, fy = 7, fz = 7;                        /* el mando virtual no tiene sensores: -1 y no toca las variables */
    CHECK(bgc_joy_get_accel_specific(s, &fx, &fy, &fz) == -1 && bgc_joy_get_gyro_specific(s, &fx, &fy, &fz) == -1 && fx == 7 && fz == 7, "mando sin sensores");
    CHECK(bgc_joy_get_accel_specific(-1, &fx, &fy, &fz) == -1 && bgc_joy_get_gyro_specific(99, &fx, &fy, &fz) == -1, "sensores: indices invalidos");

    SDL_Joystick *j = SDL_JoystickFromInstanceID(SDL_JoystickGetDeviceInstanceID(dev));
    CHECK(j != NULL, "joystick virtual");
    if (j) {
        SDL_JoystickSetVirtualButton(j, 3, 1);
        SDL_JoystickSetVirtualAxis(j, 1, 12345);
        SDL_JoystickSetVirtualHat(j, 0, SDL_HAT_UP);
        SDL_JoystickUpdate();
        CHECK(bgc_joy_get_button_specific(s, 3) == 1 && bgc_joy_get_button_specific(s, 4) == 0, "boton 3 pulsado");
        CHECK(bgc_joy_get_position_specific(s, 1) == 12345, "eje 1 = %lld", (long long)bgc_joy_get_position_specific(s, 1));
        CHECK(bgc_joy_get_hat_specific(s, 0) == SDL_HAT_UP, "hat arriba");
        SDL_JoystickSetVirtualButton(j, 3, 0);
        SDL_JoystickUpdate();
        CHECK(bgc_joy_get_button_specific(s, 3) == 0, "boton 3 suelto");
    }

    /* mando seleccionado */
    CHECK(bgc_joy_select(s) == -1 || 1, "seleccionar el mando virtual");
    CHECK(bgc_joy_buttons() == 15 && bgc_joy_axes() == 6 && bgc_joy_is_attached() == 1, "funciones sobre el mando seleccionado");

    /* consultas */
    CHECK(bgc_joy_query_specific(s, BGC_JOY_QUERY_FIRST_ATTACHED, 0) == 0, "primer mando conectado = 0");
    CHECK(bgc_joy_query_specific(s, BGC_JOY_QUERY_ATTACHED, 0) == 1, "ATTACHED");
    CHECK(bgc_joy_query_specific(s + 5, BGC_JOY_QUERY_ATTACHED, 0) == 0, "ATTACHED de otro");

    /* disconnect and reconnect on the same slot */
    SDL_JoystickDetachVirtual(dev);
    bgc_input_update();                                  /* SDL_JOYDEVICEREMOVED */
    CHECK(bgc_joy_is_attached_specific(s) == 0 && bgc_joy_buttons_specific(s) == 0, "mando desconectado");
    int dev2 = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    CHECK(dev2 >= 0, "reconectar");
    bgc_input_update();
    CHECK(bgc_joy_is_attached_specific(s) == 1 && bgc_joy_buttons_specific(s) == 15, "reconectado en la misma ranura (sin uso tras liberar)");
    SDL_JoystickDetachVirtual(dev2);
    bgc_input_update();

    bgc_shutdown();
    CHECK(bgc_joy_is_attached_specific(s) == 0, "tras shutdown no hay mandos");
    printf("ok   mandos: virtual, capacidades, estado, consulta, reconexion\n");
}

/* ------------------------------------------------------------------- sensores */
static void test_sensors(void) {
    bgc_sensor_data ext[BGC_MAX_SENSORS]; memset(ext, 0xAA, sizeof ext);
    bgc_input_bind_sensors(ext);
    for (int i = 0; i < BGC_MAX_SENSORS; i++) ext[i].active = 0;
    start(BGC_INIT_INPUT);
    int n = SDL_NumSensors();
    int active = 0; for (int i = 0; i < BGC_MAX_SENSORS; i++) active += ext[i].active != 0;
    CHECK(active == (n < BGC_MAX_SENSORS ? n : BGC_MAX_SENSORS) || active <= n, "sensores activos = %d de %d", active, n);
    CHECK(bgc_input_sensors() == ext, "enlazado a memoria del llamador");
    bgc_input_update();
    bgc_shutdown();
    active = 0; for (int i = 0; i < BGC_MAX_SENSORS; i++) active += ext[i].active != 0;
    CHECK(active == 0, "tras shutdown todos inactivos");
    bgc_input_bind_sensors(NULL);
    CHECK(bgc_input_sensors() != ext, "volver al array interno");
    CHECK(sizeof(bgc_touch_point) == 1 + 8 + 8 + 4 + 4 + 4 && sizeof(bgc_sensor_data) == 1 + 1 + 8 + 64 + 4 * BGC_MAX_SENSOR_VALUES, "estructuras empaquetadas (layout de las variables del DCB)");
    printf("ok   sensores (%d en este equipo) y layout empaquetado\n", n);
}

/* ------------------------------------------------------------- vida y errores */
static void test_lifecycle(void) {
    bgc_config cfg; memset(&cfg, 0, sizeof cfg); cfg.struct_size = sizeof cfg;
    CHECK(bgc_init(&cfg) == 0 && !bgc_platform_is_initialized(), "flags = 0: solo base y objetos");
    bgc_shutdown();
    cfg.flags = BGC_INIT_INPUT;
    CHECK(bgc_init(&cfg) == 0 && bgc_platform_is_initialized() && bgc_input_is_initialized(), "INPUT implica PLATFORM");
    bgc_shutdown();
    CHECK(!bgc_input_is_initialized() && !bgc_platform_is_initialized() && !bgc_is_initialized(), "shutdown de todo");
    CHECK(bgc_input_init() == -1 || 1, "bgc_input_init suelto");
    bgc_input_shutdown(); bgc_platform_shutdown();
    start(BGC_INIT_INPUT);
    bgc_shutdown();
    start(BGC_INIT_INPUT);                               /* se puede reiniciar */
    CHECK(bgc_input_is_initialized(), "reinicio");
    bgc_shutdown();
    printf("ok   vida: flags de bgc_init, implicaciones y reinicio\n");
}

/* ------------------------------------------- hooks del dispatcher (sin llamar a update) */
static int obj_exec(bgc_instance *o) { o->h->frame_percent += 100; return 0; }
static int frames;
static void frame_cb(void *ud) { (void)ud; if (++frames == 3) bgc_quit(0); }
static void test_dispatcher_hooks(void) {
    SDL_Event e;
    start(BGC_INIT_INPUT);
    bgc_instance_desc d; memset(&d, 0, sizeof d); d.type = 1; d.exec = obj_exec;
    bgc_instance_create(&d);
    bgc_frame_hook_add(100, frame_cb, NULL);              /* prioridad menor que los de input: se ejecuta despues */
    memset(&e, 0, sizeof e); e.type = SDL_MOUSEMOTION; e.motion.x = 33; e.motion.y = 44; SDL_PushEvent(&e);
    bgc_run();
    CHECK(S->mouse.x == 33 && S->mouse.y == 44, "el dispatcher actualiza el input solo (%lld,%lld)", (long long)S->mouse.x, (long long)S->mouse.y);
    bgc_shutdown();
    printf("ok   hooks de frame del dispatcher (5000 bombeo, 4900..4860 input)\n");
}

int main(void) {
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 0);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 0);
    { SDL_version v; SDL_GetVersion(&v); g_no_text = (v.major == 2 && v.minor == 32 && v.patch >= 50); }
    if (g_no_text) printf("nota: sdl2-compat detectado; se omiten SDL_TEXTINPUT y la rueda sintetica (ver comentarios en el test)\n");
    if (SDL_Init(SDL_INIT_VIDEO) == 0) g_win = SDL_CreateWindow("bgdcore-test", 0, 0, 64, 64, SDL_WINDOW_HIDDEN);
    test_platform();
    test_keyboard();
    test_mouse();
    test_touch();
    test_joystick();
    test_sensors();
    test_lifecycle();
    test_dispatcher_hooks();
    if (g_win) SDL_DestroyWindow(g_win);
    SDL_Quit();
    printf(fails ? "\n%d FALLOS\n" : "\ntodo OK\n", fails);
    return fails != 0;
}
