/*
 * libbgdcore - complete example in C: a shoot'em up with no DCB and no interpreter.
 *
 * Uses: scaled window and fps, graphics from an FPG, FNT font and texts bound to variables, scroll, fades, instances
 * with BEGIN/FRAME/END and on_exit, collisions, signals, keyboard, mouse, joystick, sound and music.
 *
 *   matamarcianos [--assets <examples/ directory>] [--demo [frames]]
 *     --demo: plays by itself and ends; prints a summary (for tests).
 *
 * The "HUECO n" comments mark what is missing or awkward from C.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/process.h>

enum { T_CONTROL = 1, T_PLAYER, T_ENEMY, T_BULLET, T_BOOM };
enum { SCREEN_W = 320, SCREEN_H = 200 };
enum { GR_BACK = 1, GR_PLAYER = 100, GR_ENEMY = 101, GR_BULLET = 200 };

static struct {
    int64_t fpg, font;
    int64_t snd_shot, snd_boom, snd_hurt, music;
    int64_t score, lives;               /* the texts read them directly */
    int     over, demo, demo_frames;
    int     shots, kills, waves, exits; /* summary */
} G;

/* ---- sprites ------------------------------------------------------------------------------------------------------- */

typedef struct {
    double x0, phase;                   /* data owned by each process */
    int    i, cooldown, safe;
} sprite;

static void sprite_destroy(bgc_instance *me) { free(me->user); }

/* In BGD: process with graph=, x=, y=, z=. The engine sets and frees the render and the collider. */
static bgc_instance *spawn(int64_t type, bgc_instance_fn exec, bgc_instance_fn on_exit, int64_t graph, double x, double y, int64_t z) {
    sprite *s = calloc(1, sizeof *s);
    bgc_instance_desc d;
    bgc_instance *o;
    if (!s) return NULL;
    memset(&d, 0, sizeof d);
    d.type = type; d.exec = exec; d.on_exit = on_exit; d.on_destroy = sprite_destroy; d.user = s;
    o = bgc_gfx_instance_create(&d, G.fpg, graph, x, y);
    if (!o) { free(s); return NULL; }
    bgc_gfx_instance_render(o)->z = z;
    s->x0 = x;
    return o;
}

/* ---- explosion --------------------------------------------------------------------------------------------------- */

static int boom_exec(bgc_instance *me) {
    sprite *s = me->user;
    bgc_render *r = bgc_gfx_instance_render(me);
    BEGIN(me);
    for (s->i = 0; s->i < 12; s->i++) {
        r->size = 100 + s->i * 30;
        r->alpha = (uint8_t)(255 - s->i * 20);
        r->angle += 20000;
        FRAME(100);
    }
    END;
}

/* ---- shot --------------------------------------------------------------------------------------------------------- */

static int bullet_exec(bgc_instance *me) {
    bgc_render *r = bgc_gfx_instance_render(me);
    int64_t hit;
    BEGIN(me);
    while (r->y > -8) {
        r->y -= 5;
        hit = bgc_gfx_collision(me, T_ENEMY);
        if (hit) {
            bgc_signal(hit, BGC_SIGNAL_KILL, me);      /* the enemy will go through its on_exit */
            break;
        }
        FRAME(100);
    }
    END;
}

/* ---- enemy -------------------------------------------------------------------------------------------------------- */

static int enemy_exec(bgc_instance *me) {
    sprite *s = me->user;
    bgc_render *r = bgc_gfx_instance_render(me);
    BEGIN(me);
    while (r->y < SCREEN_H + 16) {
        s->phase += 3000;
        /* HUECO 3: x, y, size are double, but angle, alpha... follow the DCB format (64 bit integers). */
        r->x = s->x0 + bgc_cos_deg((int64_t)s->phase) * 20;
        r->y += 0.25 + G.waves * 0.1;
        r->angle = (int64_t)(bgc_sin_deg((int64_t)s->phase * 2) * 15000);
        FRAME(100);
    }
    G.lives--;                                          /* it got away */
    END;
}

/* on_exit: both when it is killed and when it escapes. It is not drawn while in on_exit (like ONEXIT in BGD2). */
static int enemy_exit(bgc_instance *me) {
    bgc_render *r = bgc_gfx_instance_render(me);
    G.exits++;
    if (r->y < SCREEN_H + 16) {                       /* it was killed: score and explosion */
        G.score += 10;
        G.kills++;
        spawn(T_BOOM, boom_exec, NULL, GR_BULLET, r->x, r->y, -20);
        bgc_audio_play_sound(G.snd_boom, 0, -1);
    }
    return BGC_END;
}

/* ---- player -------------------------------------------------------------------------------------------------------- */

static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

static int player_exec(bgc_instance *me) {
    sprite *s = me->user;
    bgc_render *r = bgc_gfx_instance_render(me);
    const bgc_input_state *in = bgc_input_get_state();
    int fire = bgc_key_pressed(BGC_KEY_SPACE) || in->mouse.left;
    int64_t id;

    /* movement: keyboard, mouse (when it moves) or joystick */
    if (bgc_key_pressed(BGC_KEY_LEFT))  r->x -= 3;
    if (bgc_key_pressed(BGC_KEY_RIGHT)) r->x += 3;
    if (in->mouse.x != 99999 && in->mouse.x != (int64_t)s->phase) { s->phase = (double)in->mouse.x; r->x = (double)in->mouse.x; }
    if (bgc_joy_num() > 0) {
        r->x += (double)bgc_joy_get_position_specific(0, 0) / 8000.0;
        if (bgc_joy_get_button_specific(0, 0)) fire = 1;
    }

    if (G.demo) {                                       /* autopilot: follow the lowest enemy and shoot */
        double best = -1000, tx = r->x;
        while ((id = bgc_get_id(me, T_ENEMY))) {
            bgc_render *e = bgc_gfx_instance_render(bgc_instance_get(id));
            if (e->y > best) { best = e->y; tx = e->x; }
        }
        r->x += clampd(tx - r->x, -3, 3);
        fire = best > 0;
    }
    r->x = clampd(r->x, 16, SCREEN_W - 16);

    if (s->cooldown > 0) s->cooldown--;
    if (fire && !s->cooldown) {
        spawn(T_BULLET, bullet_exec, NULL, GR_BULLET, r->x, r->y - 16, -5);
        bgc_audio_play_sound(G.snd_shot, 0, -1);
        s->cooldown = 10;
        G.shots++;
    }

    if (s->safe > 0) s->safe--;
    r->alpha = (s->safe & 4) ? 80 : 255;
    id = bgc_gfx_collision(me, T_ENEMY);
    if (id && !s->safe) {
        bgc_signal(id, BGC_SIGNAL_KILL, me);
        bgc_audio_play_sound(G.snd_hurt, 0, -1);
        G.lives--;
        s->safe = 90;
    }
    return 100;                                         /* stateless: runs whole every frame */
}

/* ---- game control ------------------------------------------------------------------------------------------------- */

typedef struct { int wave, i, j; int64_t msg; char text[32]; } control;

static void control_destroy(bgc_instance *me) { free(me->user); }

static int control_exec(bgc_instance *me) {
    control *c = me->user;

    /* before BEGIN: runs every frame */
    bgc_gfx_state.scroll_extra[0].y0 -= 1;              /* HUECO 4: scroll is handled through global state, without functions */
    if (bgc_key_pressed(BGC_KEY_ESC) || bgc_gfx_state.wm_info.exit_status) bgc_quit(0);
    if (G.demo && G.demo_frames > 0 && --G.demo_frames == 0) bgc_quit(0);
    if (G.lives <= 0) G.over = 1;

    BEGIN(me);

    bgc_gfx_fade_screen_off(0, 0);                      /* straight to black... */
    bgc_gfx_fade_screen_on(400, 0);                     /* ...and fade in */

    for (c->wave = 1; c->wave <= 3 && !G.over; c->wave++) {
        G.waves = c->wave;
        snprintf(c->text, sizeof c->text, "WAVE %d", c->wave);
        c->msg = bgc_gfx_text_new(G.font, SCREEN_W / 2, SCREEN_H / 2, BGC_ALIGN_CENTER, c->text);
        for (c->i = 0; c->i < 40; c->i++) FRAME(100);
        bgc_gfx_text_destroy(c->msg);

        for (c->j = 0; c->j < 2 && !G.over; c->j++) {
            for (c->i = 0; c->i < 6; c->i++) {
                spawn(T_ENEMY, enemy_exec, enemy_exit, GR_ENEMY, 50 + c->i * 44, -20, 0);
                FRAME(100);
                FRAME(100);
                FRAME(100);
            }
            for (c->i = 0; c->i < 50; c->i++) FRAME(100);
        }
        while (!G.over && bgc_exists(T_ENEMY)) FRAME(100);
    }

    bgc_signal(T_ENEMY, BGC_SIGNAL_KILL, me);
    c->msg = bgc_gfx_text_new(G.font, SCREEN_W / 2, SCREEN_H / 2, BGC_ALIGN_CENTER, G.over ? "GAME OVER" : "YOU WIN");
    for (c->i = 0; c->i < 90; c->i++) FRAME(100);
    bgc_gfx_fade_screen_off(400, 0);
    FRAME(100);
    while (bgc_gfx_state.fade_info.fading) FRAME(100);
    bgc_quit(0);
    END;
}

/* ---- startup ------------------------------------------------------------------------------------------------------- */

static const char *asset(const char *dir, const char *name) {
    static char path[1024];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    return path;
}

int main(int argc, char **argv) {
    const char *dir = "examples";
    bgc_config cfg;
    bgc_instance_desc d;
    bgc_instance *player;
    control *ctl;
    int i;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--assets") && i + 1 < argc) dir = argv[++i];
        else if (!strcmp(argv[i], "--demo")) { G.demo = 1; if (i + 1 < argc && argv[i + 1][0] != '-') G.demo_frames = atoi(argv[++i]); }
    }

    if (getenv("BGC_SOFTWARE")) bgc_gfx_set_software(1);
    memset(&cfg, 0, sizeof cfg);
    cfg.struct_size = sizeof cfg;
    cfg.flags = BGC_INIT_GFX | BGC_INIT_INPUT | BGC_INIT_AUDIO;
    if (bgc_init(&cfg) != 0) { fprintf(stderr, "bgc_init: %s\n", bgc_last_error()); return 1; }

    bgc_gfx_set_app_title("Matamarcianos - libbgdcore");
    bgc_gfx_state.screen.scale_resolution = 6400400;    /* 640x400 window; HUECO 4: through global state */
    if (bgc_gfx_set_mode(SCREEN_W, SCREEN_H, 0) < 0) { fprintf(stderr, "no video\n"); bgc_shutdown(); return 1; }
    bgc_gfx_set_fps(60, 0);

    if (!bgc_audio_is_initialized()) fprintf(stderr, "no sound: %s\n", bgc_last_error());

    G.fpg      = bgc_gfx_load_fpg(asset(dir, "14-scroll/test.fpg"));
    G.font     = bgc_gfx_font_load_file(asset(dir, "06-font/res/fnt0.fnt"));
    G.snd_shot = bgc_audio_load_sound(asset(dir, "12-sound/res/fx/footstep-sfx-6.ogg"));
    G.snd_boom = bgc_audio_load_sound(asset(dir, "12-sound/res/fx/doors-sfx-2.ogg"));
    G.snd_hurt = bgc_audio_load_sound(asset(dir, "12-sound/res/fx/human-sfx-1.ogg"));
    G.music    = bgc_audio_load_music(asset(dir, "12-sound/res/songs/SergeiMaloy_-_Inspiration_Background_Ambient.ogg"));
    if (G.fpg < 0 || !bgc_gfx_bitmap_get(G.fpg, GR_PLAYER)) {
        fprintf(stderr, "assets not found in '%s' (use --assets <examples/ directory>)\n", dir);
        bgc_shutdown();
        return 1;
    }
    if (G.font < 0) G.font = 0;                         /* the system one */
    if (G.music) bgc_audio_play_music(G.music, -1);

    G.lives = 3;
    bgc_gfx_scroll_start(0, G.fpg, GR_BACK, 0, 0, 0, 0, 0, 0);
    bgc_gfx_text_new(G.font, 4, 4, BGC_ALIGN_TOP_LEFT, "SCORE");
    bgc_gfx_text_new_var(G.font, 80, 4, BGC_ALIGN_TOP_LEFT, &G.score, BGC_TEXT_INT);
    bgc_gfx_text_new(G.font, SCREEN_W - 80, 4, BGC_ALIGN_TOP_LEFT, "LIVES");
    bgc_gfx_text_new_var(G.font, SCREEN_W - 16, 4, BGC_ALIGN_TOP_LEFT, &G.lives, BGC_TEXT_INT);

    ctl = calloc(1, sizeof *ctl);
    memset(&d, 0, sizeof d);
    d.type = T_CONTROL; d.exec = control_exec; d.on_destroy = control_destroy; d.user = ctl;
    bgc_instance_create(&d);

    player = spawn(T_PLAYER, player_exec, NULL, GR_PLAYER, SCREEN_W / 2, SCREEN_H - 20, -10);
    if (!player) { bgc_shutdown(); return 1; }

    bgc_run();

    printf("matamarcianos: wave=%d shots=%d kills=%d escaped=%d score=%lld lives=%lld\n",
           G.waves, G.shots, G.kills, G.exits, (long long)G.score, (long long)G.lives);

    bgc_shutdown();
    return 0;
}
