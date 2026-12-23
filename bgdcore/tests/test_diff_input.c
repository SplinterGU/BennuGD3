/*
 * libbgdcore - test DIFERENCIAL del input contra el codigo original de BGD2 (modules/libbginput/i_key.c e i_joy.c).
 *
 * Se compilan las fuentes originales junto a este test. Su unico acoplamiento con el interprete son tres variables
 * globales (keyboard.*, a traves de libbginput_globals_fixup) y enableSDLEvent*(), que aqui se enlazan a variables locales
 * y a la lista blanca del core. Ambas implementaciones reciben EXACTAMENTE los mismos eventos: la cola de SDL la consume
 * la primera, asi que cada paso se ejecuta dos veces (se vuelven a empujar los mismos eventos para la segunda).
 *
 * Los eventos SDL_TEXTINPUT no se pueden empujar con sdl2-compat (ver test_input.c), asi que el ASCII de las teclas
 * imprimibles queda fuera; los scancodes, teclas pulsadas/soltadas, modificadores, hotkeys y la cola de teclas se comparan.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include <bgdcore/bgdcore.h>

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 20) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

/* ---------------- lo que el codigo original necesita del "interprete" ---------------- */
typedef struct { char *var; void *data_offset; int64_t size; int64_t elements; } fake_fixup;
fake_fixup libbginput_globals_fixup[64];
static int64_t g_shift, g_ascii, g_scan;

void enableSDLEvent(Uint32 type)                  { bgc_platform_enable_event(type); }
void enableSDLEventRange(Uint32 first, Uint32 last) { bgc_platform_enable_event_range(first, last); }

/* ---------------- funciones del original (prototipos a mano: sus cabeceras chocan con las nuestras) ---------------- */
extern void key_init(void);                 extern void key_exit(void);
extern void process_key_events(void);
extern int  get_key_down(int), get_key_up(int), get_key(int);
extern void hotkey_add(int64_t mod, int64_t scancode, int (*cb)(SDL_Keysym));

extern void joy_init(void);                 extern void joy_exit(void);
extern void process_joy_events(void);
extern int64_t joy_num(void), joy_buttons_specific(int64_t), joy_axes_specific(int64_t), joy_hats_specific(int64_t), joy_balls_specific(int64_t);
extern int64_t joy_get_button_specific(int64_t, int64_t), joy_get_position_specific(int64_t, int64_t), joy_get_hat_specific(int64_t, int64_t);
extern int64_t joy_is_attached_specific(int64_t), joy_powerlevel_specific(int64_t), joy_query_specific(int64_t, int64_t, int64_t);
extern char *joy_name_specific(int64_t);

static unsigned rng = 20240607;
static unsigned rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

/* keys whose code differs from BGD2 on purpose: the number pad has its own codes, and so has PrintScreen */
static int changed_on_purpose(int sc) {
    return sc == SDL_SCANCODE_PRINTSCREEN || sc == SDL_SCANCODE_KP_DIVIDE || (sc >= SDL_SCANCODE_KP_ENTER && sc <= SDL_SCANCODE_KP_PERIOD);
}

/* ---------------- eventos de un paso ---------------- */
typedef struct { int type; int scancode; int sym; } kev;
static void push_events(const kev *ev, int n) {
    for (int i = 0; i < n; i++) {
        SDL_Event e; memset(&e, 0, sizeof e);
        e.type = ev[i].type; e.key.keysym.scancode = ev[i].scancode; e.key.keysym.sym = ev[i].sym;
        e.key.state = ev[i].type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
        SDL_PushEvent(&e);
    }
}

/* ---------------- hotkeys: ambas implementaciones registran el mismo y se registran sus llamadas ---------------- */
static int calls_o, calls_n, last_sym_o, last_sym_n, last_sc_o, last_sc_n, hk_ret;
static int hk_orig(SDL_Keysym k) { calls_o++; last_sym_o = k.sym; last_sc_o = k.scancode; return hk_ret; }
static int hk_new(const bgc_keysym *k) { calls_n++; last_sym_n = k->sym; last_sc_n = k->scancode; return hk_ret; }

static void diff_keyboard(void) {
    const bgc_input_state *S = bgc_input_get_state();
    libbginput_globals_fixup[0].data_offset = &g_shift;      /* SHIFTSTATUS */
    libbginput_globals_fixup[1].data_offset = &g_ascii;      /* ASCII */
    libbginput_globals_fixup[2].data_offset = &g_scan;       /* SCANCODE */
    key_init();                                               /* el del original (el del core ya esta iniciado por bgc_init) */

    hotkey_add(0, SDLK_F5, hk_orig);
    bgc_hotkey_add(0, SDLK_F5, hk_new);

    static const Uint16 mods[] = { KMOD_NONE, KMOD_LSHIFT, KMOD_RSHIFT, KMOD_LCTRL, KMOD_RALT, KMOD_CAPS, KMOD_NUM,
                                   KMOD_LSHIFT | KMOD_LCTRL, KMOD_RSHIFT | KMOD_RALT | KMOD_NUM, KMOD_CTRL | KMOD_ALT | KMOD_SHIFT };
    long steps = 0, mismatches = 0, nz_scan = 0, nz_down = 0, nz_up = 0, nz_shift = 0;
    for (int step = 0; step < 4000 && mismatches < 5; step++) {
        kev ev[8]; int n = (int)(rnd() % 6);
        for (int i = 0; i < n; i++) {
            ev[i].type = (rnd() & 3) == 0 ? SDL_KEYUP : SDL_KEYDOWN;
            ev[i].scancode = (int)(rnd() % ((rnd() & 7) == 0 ? SDL_NUM_SCANCODES : 120));   /* algunas fuera de la tabla */
            if (changed_on_purpose(ev[i].scancode)) ev[i].scancode = SDL_SCANCODE_A;
            ev[i].sym = (rnd() & 7) == 0 ? SDLK_F5 : (int)(0x20 + rnd() % 0x60);
            if (ev[i].sym == SDLK_F5) ev[i].scancode = SDL_SCANCODE_F5;
        }
        Uint16 m = mods[rnd() % (sizeof mods / sizeof mods[0])];
        hk_ret = (int)(rnd() & 1);

        SDL_SetModState((SDL_Keymod)m);
        push_events(ev, n);
        process_key_events();                                 /* original */
        int64_t o_shift = g_shift, o_ascii = g_ascii, o_scan = g_scan;
        int co = calls_o;

        SDL_SetModState((SDL_Keymod)m);
        push_events(ev, n);
        bgc_input_update();                                   /* core */
        steps++;

        int same = (o_shift == S->keyboard.shift_status) && (o_ascii == S->keyboard.ascii) && (o_scan == S->keyboard.scancode) &&
                   (calls_o == calls_n);
        (void)co;
        nz_scan += o_scan != 0; nz_shift += o_shift != 0;
        for (int c = 0; c <= 128; c++) { nz_down += get_key_down(c) != 0; nz_up += get_key_up(c) != 0; }
        for (int c = 0; same && c <= 128; c++) same = (get_key_down(c) == bgc_key_down(c)) && (get_key_up(c) == bgc_key_up(c)) && (get_key(c) == bgc_key_pressed(c));
        if (same && calls_o > 0) same = (last_sym_o == last_sym_n) && (last_sc_o == last_sc_n);
        if (!same) {
            mismatches++;
            printf("  difiere en el paso %d: shift %lld/%lld ascii %lld/%lld scan %lld/%lld hotkeys %d/%d\n", step,
                   (long long)o_shift, (long long)S->keyboard.shift_status, (long long)o_ascii, (long long)S->keyboard.ascii,
                   (long long)o_scan, (long long)S->keyboard.scancode, calls_o, calls_n);
        }
    }
    CHECK(mismatches == 0, "teclado: %ld pasos, %ld con diferencias", steps, mismatches);
    CHECK(calls_o > 100, "los hotkeys se ejercitaron (%d llamadas)", calls_o);
    CHECK(nz_scan > 500 && nz_down > 1000 && nz_up > 200 && nz_shift > 1000, "cobertura: scancode!=0 en %ld pasos, key_down %ld, key_up %ld, shift!=0 en %ld", nz_scan, nz_down, nz_up, nz_shift);
    printf("ok   teclado: %ld pasos aleatorios (scancode!=0 en %ld, %ld key_down, %ld key_up, shift!=0 en %ld, %d hotkeys): estado y consultas identicos al original\n", steps, nz_scan, nz_down, nz_up, nz_shift, calls_o);
    key_exit();
}

static void diff_joystick(void) {
    int dev = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    CHECK(dev >= 0, "mando virtual: %s", SDL_GetError());
    if (dev < 0) return;
    const int s = dev;                                         /* ranura del mando virtual: 0 sin mandos reales, otra si hay uno fisico conectado */
    SDL_Joystick *j = SDL_JoystickOpen(dev);
    joy_init();                                                /* el original abre el mando */
    bgc_input_update();                                        /* el core ya lo abrio con JOYDEVICEADDED o lo hace ahora */

    long cmp = 0, bad = 0, nz_btn = 0, nz_axis = 0;
    for (int step = 0; step < 300; step++) {
        for (int b = 0; b < 15; b++) SDL_JoystickSetVirtualButton(j, b, (Uint8)(rnd() & 1));
        for (int a = 0; a < 6; a++) SDL_JoystickSetVirtualAxis(j, a, (Sint16)((int)(rnd() % 65536) - 32768));
        SDL_JoystickSetVirtualHat(j, 0, (Uint8)(1 << (rnd() % 4)));
        SDL_JoystickUpdate();
        for (int64_t b = -2; b < 0x100 + 30; b++) { cmp++; if (joy_get_button_specific(s, b) != bgc_joy_get_button_specific(s, b)) { bad++; if (bad < 6) printf("  boton %lld: orig %lld core %lld\n", (long long)b, (long long)joy_get_button_specific(s, b), (long long)bgc_joy_get_button_specific(s, b)); } }
        for (int64_t a = -2; a < 0x100 + 21 + 10; a++) { cmp++; if (joy_get_position_specific(s, a) != bgc_joy_get_position_specific(s, a)) { bad++; if (bad < 6) printf("  eje %lld: orig %lld core %lld\n", (long long)a, (long long)joy_get_position_specific(s, a), (long long)bgc_joy_get_position_specific(s, a)); } }
        cmp++; if (joy_get_hat_specific(s, 0) != bgc_joy_get_hat_specific(s, 0)) bad++;
        for (int64_t b = 0; b < 0x100 + 21; b++) nz_btn += bgc_joy_get_button_specific(s, b) != 0;
        for (int64_t a = 0; a < 0x100 + 27; a++) nz_axis += bgc_joy_get_position_specific(s, a) != 0;
    }
    CHECK(bad == 0, "mando: %ld comparaciones, %ld distintas", cmp, bad);
    CHECK(nz_btn > 1000 && nz_axis > 1000, "cobertura del mando: %ld botones y %ld ejes distintos de 0", nz_btn, nz_axis);

    CHECK(joy_num() == bgc_joy_num(), "joy_num %lld/%lld", (long long)joy_num(), (long long)bgc_joy_num());
    CHECK(joy_buttons_specific(s) == bgc_joy_buttons_specific(s) && joy_axes_specific(s) == bgc_joy_axes_specific(s) &&
          joy_hats_specific(s) == bgc_joy_hats_specific(s) && joy_balls_specific(s) == bgc_joy_balls_specific(s), "capacidades");
    CHECK(joy_is_attached_specific(s) == bgc_joy_is_attached_specific(s) && joy_is_attached_specific(7) == bgc_joy_is_attached_specific(7), "attached");
    CHECK(joy_powerlevel_specific(s) == bgc_joy_powerlevel_specific(s), "powerlevel");
    { char *a = joy_name_specific(s), *b = bgc_joy_name_specific(s); CHECK((a && b && !strcmp(a, b)) || (!a && !b), "nombre"); }
    long q = 0, qbad = 0;
    for (int64_t e = 1; e <= 11; e++) for (int64_t arg = 0; arg < 30; arg++) { q++; if (joy_query_specific(s, e, arg) != bgc_joy_query_specific(s, e, arg)) qbad++; }
    CHECK(qbad == 0, "joy_query_specific: %ld de %ld distintas", qbad, q);
    printf("ok   mando virtual: %ld lecturas (%ld botones y %ld ejes activos) y %ld consultas, identicas al original\n", cmp, nz_btn, nz_axis, q);

    joy_exit();
    SDL_JoystickClose(j);
    SDL_JoystickDetachVirtual(dev);
}

int main(void) {
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 0);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 0);
    SDL_setenv("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1", 1);
    bgc_config cfg; memset(&cfg, 0, sizeof cfg); cfg.struct_size = sizeof cfg; cfg.flags = BGC_INIT_INPUT;
    if (bgc_init(&cfg) != 0) { printf("bgc_init: %s\n", bgc_last_error()); return 2; }
    diff_keyboard();
    diff_joystick();
    bgc_shutdown();
    printf(fails ? "\n%d FALLOS de %d comprobaciones\n" : "\ntodo OK (%d comprobaciones)\n", fails ? fails : checks, checks);
    return fails != 0;
}
