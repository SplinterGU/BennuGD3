// CORE: defend the core in the center. Each hit makes it more unstable (it grows and shakes) until it blows up.
//   Gamepad: left stick moves, right stick shoots.   PC: WASD moves, arrows shoot (or mouse: the ship aims at the crosshair; MOUSE AIM OFF ignores it).
//   Menus: d-pad or stick and X / ENTER; O / ESC goes back.   In game, START / ESC returns to the menu.
//   Red: normal.  Yellow: fast, zigzag.  Violet: takes several hits.  Orange: chases you.
//   Power-ups (they float away from the center and last little): green energy, yellow triple shot, magenta power shot,
//   light blue electromagnetic pulse (blows when picked up).

import "libmod_gfx";
import "libmod_input";
import "libmod_misc";
import "libmod_sound";

const
    ANCHO = 1280;
    ALTO  = 720;
    ZONA_MUERTA = 9000;
    VIDAS = 10;
    MAX_CHISPAS = 500;
    MAX_RECORDS = 8;
    RUTA_CONSOLA = "/data/BGDV00030/records.dat";
    ESPERA_DEMO = 60 * 8;       // with no input, the menu gives way to the guide and the high scores
end

// enemy types
const
    T_NORMAL = 0;
    T_RAPIDO = 1;
    T_PESADO = 2;
    T_CAZADOR = 3;
    P_ENERGIA = 0;
    P_TRIPLE = 1;
    P_POTENTE = 2;
    P_BOMBA = 3;
end

global
    int g_nave, g_bala, g_bala_potente, g_onda, g_mira;
    int raton = 1;                          // MOUSE AIM option: aim with the mouse, trapped in the window
    int velocidad = 100;                    // MOUSE SPEED option: how fast the crosshair moves (%)
    int con_raton;                          // PC only: elsewhere the mouse options are not listed
    int opciones[1];                        // what is saved: mouse and speed
    double cur_x = ANCHO / 2, cur_y = ALTO / 2;     // the crosshair: moved by the mouse according to its speed
    int raton_visto;                        // takes no control until it moves: on consoles or gamepad only it stays out of the way
    string ruta_opciones;
    int g_nucleo[2], g_potenciador[3];
    int g_enemigo[3], g_golpe[3];   // each type and its flash when hit
    int puntos, record, vida, oleada;
    int g_chispa[3], g_fondo;
    int snd_premio, snd_pulso, snd_final;
    int arma, arma_tiempo;                  // special weapon (P_TRIPLE / P_POTENTE) and what is left of it
    string texto_arma = "NORMAL";
    int sh_titulo;
    int f_hud, f_media, f_grande, f_apagada, g_titulo;
    int textos[60], n_textos;                 // texts of the current screen, to delete them when changing
    int tabla[MAX_RECORDS * 4 - 1];           // high scores: points and three letters per place
    string ruta_records;
    int p_arriba, p_abajo, p_izq, p_der, p_ok, p_atras, p_salir;   // menu presses (1 only when pressed)
    int antes_tecla[6];                     // 6 is the click in the menu
    int snd_triple, snd_potente;
    int snd_disparo, snd_toque, snd_explosion, snd_nucleo, snd_oleada;
    int chispas;
    double sac_fuerza, sac_x, sac_y, sac_dx, sac_dy;   // screen shake
    double golpe;                                       // 1 when the core is hit: tints the background
    double onda_r = -1, onda_cx, onda_cy;               // pulse that deforms the grid (in background units)
    double nuc_x, nuc_y, nuc_tam, nuc_inest;            // the core, for its plasma
end

local
    int aguante, valor, brillo, clase, radio;
    int marca;                              // last pulse or bullet that touched it
end

process nave()
private
    int ax, ay, bx, by, espera, apunta, dispara;
begin
    graph = g_nave;
    blendmode = BLEND_ADD;
    x = ANCHO / 2; y = ALTO / 2 + 110; z = -10;
    if (raton) mira(); end
    loop
        // movement
        ax = joy_getaxis(0, JOY_AXIS_LEFTX);
        ay = joy_getaxis(0, JOY_AXIS_LEFTY);
        // an inactive gamepad gives -32768 on every axis
        if (ax == -32768 and ay == -32768) ax = 0; ay = 0; end
        if (abs(ax) < ZONA_MUERTA) ax = 0; end
        if (abs(ay) < ZONA_MUERTA) ay = 0; end
        if (key(_A)) ax = -32767; end
        if (key(_D)) ax = 32767; end
        if (key(_W)) ay = -32767; end
        if (key(_S)) ay = 32767; end
        x += 7.0 * ax / 32767.0;
        y += 7.0 * ay / 32767.0;
        if (x < 20) x = 20; end
        if (x > ANCHO - 20) x = ANCHO - 20; end
        if (y < 20) y = 20; end
        if (y > ALTO - 20) y = ALTO - 20; end

        // aim and shoot: right stick, arrows or mouse
        bx = joy_getaxis(0, JOY_AXIS_RIGHTX);
        by = joy_getaxis(0, JOY_AXIS_RIGHTY);
        if (bx == -32768 and by == -32768) bx = 0; by = 0; end
        if (abs(bx) < ZONA_MUERTA and abs(by) < ZONA_MUERTA) bx = 0; by = 0; end
        if (key(_LEFT))  bx = -32767; end
        if (key(_RIGHT)) bx = 32767; end
        if (key(_UP))    by = -32767; end
        if (key(_DOWN))  by = 32767; end
        dispara = 0;
        if (bx or by)
            apunta = fget_angle(0, 0, bx, by);
            dispara = 1;
        elif (raton and raton_visto)        // the ship follows the crosshair; the left button shoots
            apunta = fget_angle(x, y, cur_x, cur_y);
            dispara = mouse.left;
        elif (ax or ay)
            apunta = fget_angle(0, 0, ax, ay);
        end
        angle = apunta;
        x += sac_dx; y += sac_dy;
        if (espera > 0) espera--; end
        if (dispara and !espera)
            switch (arma)
                case P_TRIPLE:
                    bala(x, y, apunta - 13000, 0);
                    bala(x, y, apunta, 0);
                    bala(x, y, apunta + 13000, 0);
                    sound_play(snd_triple);
                    espera = 6;
                end
                case P_POTENTE:
                    bala(x, y, apunta, 1);
                    sound_play(snd_potente);
                    espera = 11;
                end
                default:
                    bala(x, y, apunta - 4000, 0);
                    bala(x, y, apunta + 4000, 0);
                    sound_play(snd_disparo);
                    espera = 7;
                end
            end
        end

        // the special weapon runs out
        if (arma_tiempo > 0)
            arma_tiempo--;
            if (arma == P_TRIPLE) texto_arma = "TRIPLE " + (arma_tiempo / 60 + 1); else texto_arma = "POWER " + (arma_tiempo / 60 + 1); end
        else
            arma = 0;
            texto_arma = "NORMAL";
        end

        frame;
    end
end

// moves the crosshair with the mouse; runs before whoever uses it
process mueve_mira()
private
    int dx, dy;
begin
    priority = 100;
    loop
        mouse_get_motion(&dx, &dy);
        if (raton)
            if (dx or dy or mouse.left) raton_visto = 1; end
            cur_x += dx * velocidad / 100.0;
            cur_y += dy * velocidad / 100.0;
            if (cur_x < 0) cur_x = 0; end
            if (cur_x > ANCHO - 1) cur_x = ANCHO - 1; end
            if (cur_y < 0) cur_y = 0; end
            if (cur_y > ALTO - 1) cur_y = ALTO - 1; end
        end
        frame;
    end
end

// the mouse crosshair (and menu pointer): lives while its creator lives
process mira()
begin
    blendmode = BLEND_ADD;
    z = -50;
    while (exists(father))
        if (raton_visto) graph = g_mira; end
        x = cur_x; y = cur_y;
        angle += 800;
        frame;
    end
end

process bala(double x, double y, int angle, int potente)
private
    int e, n;
begin
    graph = g_bala;
    if (potente) graph = g_bala_potente; end
    z = -5;
    blendmode = BLEND_ADD;
    advance(26);
    while (x > -40 and x < ANCHO + 40 and y > -40 and y < ALTO + 40)
        advance(14);
        x += sac_dx; y += sac_dy;
        n = 0;
        while ((e = get_id(type enemigo)))
            // the power shot goes through: it hits each enemy only once
            if (!n and e.marca != id and fget_dist(x, y, e.x, e.y) < e.radio + 8 + potente * 16)
                e.marca = id;
                if (potente) dano(e, 3); else dano(e, 1); n = 1; end
            end
        end
        if (n) return; end
        frame;
    end
end

function dano(int e, int cuanto)
begin
    if (e.aguante <= 0) return; end      // already falling
    e.aguante -= cuanto;
    e.brillo = 4;
    if (e.aguante <= 0)
        puntos += e.valor;
        if (puntos > record) record = puntos; end
        explota(e.x, e.y, e.clase);
        signal(e, s_kill);
    else
        sound_play(snd_toque);
    end
end

// electromagnetic pulse: a ring that grows from the ship and destroys what it reaches
process onda(double x, double y)
private
    int e, t;
    double alcance;
begin
    graph = g_onda;
    blendmode = BLEND_ADD;
    z = -15;
    sound_play(snd_pulso);
    sacude(14);
    for (t = 1; t <= 28; t++)
        alcance = 520.0 * t / 28;
        size = alcance * 100 / 236;
        alpha = 255 - t * 7;
        x += sac_dx; y += sac_dy;
        onda_cx = (x - ANCHO / 2) * 16.0 / 1344.0; onda_cy = (y - ALTO / 2) * 9.0 / 756.0;
        onda_r = alcance * 16.0 / 1344.0;
        while ((e = get_id(type enemigo)))
            if (e.marca != id and fget_dist(x, y, e.x, e.y) < alcance)
                e.marca = id;
                dano(e, 6);
            end
        end
        frame;
    end
    onda_r = -1;
end

// object you have to go and get (weapons, energy and pulses are only obtained this way): appears far from the center and soon vanishes
process potenciador(int cual)
private
    int t, nave_id;
    double vx, vy;
begin
    repeat
        x = rand(60, ANCHO - 60);
        y = rand(80, ALTO - 60);
    until (fget_dist(x, y, ANCHO / 2, ALTO / 2) > 270);
    graph = g_potenciador[cual];
    z = -8;
    t = rand(0, 359999);
    vx = get_distx(t, 2.4);
    vy = get_disty(t, 2.4);
    for (t = 0; t < 600; t++)
        x += vx; y += vy;
        if ((x < 40 and vx < 0) or (x > ANCHO - 40 and vx > 0)) vx = -vx; end
        if ((y < 60 and vy < 0) or (y > ALTO - 40 and vy > 0)) vy = -vy; end
        // the center rejects them: you have to go out for them
        if (fget_dist(x, y, ANCHO / 2, ALTO / 2) < 230)
            if ((x - ANCHO / 2) * vx < 0) vx = -vx; end
            if ((y - ALTO / 2) * vy < 0) vy = -vy; end
        end
        size = 100 + get_disty(t * 9000, 12);
        alpha = 255;
        if (t > 450 and (t / 6) % 2) alpha = 70; end
        x += sac_dx; y += sac_dy;
        nave_id = get_id(type nave);
        if (nave_id and fget_dist(x, y, nave_id.x, nave_id.y) < 46)
            premio(cual);
            return;
        end
        frame;
    end
end

function premio(int cual)
private
    int nave_id;
begin
    sound_play(snd_premio);
    signal(type aviso, s_kill);
    nave_id = get_id(type nave);
    switch (cual)
        case P_ENERGIA:
            vida += 3;
            if (vida > VIDAS) vida = VIDAS; end
            aviso("CORE ENERGY");
        end
        case P_TRIPLE:
            arma = P_TRIPLE;
            arma_tiempo = 60 * 10;
            aviso("TRIPLE SHOT");
        end
        case P_POTENTE:
            arma = P_POTENTE;
            arma_tiempo = 60 * 9;
            aviso("POWER SHOT");
        end
        case P_BOMBA:
            if (nave_id) onda(nave_id.x, nave_id.y); end
            aviso("ELECTROMAGNETIC PULSE");
        end
    end
end

process reparto()
private
    int t, cual;
begin
    loop
        for (t = rand(300, 480); t > 0; t--) frame; end
        cual = rand(0, 3);
        if (vida <= 5 and rand(0, 99) < 50) cual = P_ENERGIA; end
        potenciador(cual);
    end
end

process enemigo(double x, double y, int tipo, double paso)
private
    int giro, rumbo, t, presa;
    double destino_x, destino_y;
begin
    clase = tipo;
    switch (tipo)
        case T_NORMAL:  aguante = 1; valor = 10; giro = rand(-6000, 6000); end
        case T_RAPIDO:  aguante = 1; valor = 20; giro = 12000; paso *= 1.7; end
        case T_PESADO:  aguante = 6; valor = 60; giro = 1500;  paso *= 0.55; end
        case T_CAZADOR: aguante = 2; valor = 40; giro = 8000;  paso *= 1.15; end
    end
    radio = 18;
    if (tipo == T_RAPIDO) radio = 13; end
    if (tipo == T_PESADO) radio = 40; end
    blendmode = BLEND_ADD;
    t = rand(0, 1000);
    loop
        t++;
        if (brillo > 0) brillo--; graph = g_golpe[tipo]; else graph = g_enemigo[tipo]; end
        destino_x = ANCHO / 2; destino_y = ALTO / 2;
        presa = 0;
        if (tipo == T_CAZADOR) presa = get_id(type nave); end
        if (presa) destino_x = presa.x; destino_y = presa.y; end
        rumbo = fget_angle(x, y, destino_x, destino_y);
        if (tipo == T_RAPIDO) rumbo += get_disty(t * 8000, 55000); end
        x += get_distx(rumbo, paso);
        y += get_disty(rumbo, paso);
        x += sac_dx; y += sac_dy;
        angle += giro;
        // reaches the core, or the hunter reaches you: the core loses a point
        // the unstable core is bigger: easier to reach
        if (fget_dist(x, y, ANCHO / 2, ALTO / 2) < 34 + (VIDAS - vida) * 6 + radio or (presa and fget_dist(x, y, destino_x, destino_y) < 30))
            if (vida > 0) vida--; end
            explota(x, y, tipo);
            golpe_nucleo();
            return;
        end
        frame;
    end
end

// big text in the center for a moment
process aviso(string texto)
private
    int t, id_texto;
begin
    id_texto = write(f_media, ANCHO / 2, 160, 4, texto);
    for (t = 0; t < 100; t++) frame; end
onexit:
    if (id_texto) write_delete(id_texto); end
end

// which edge it spawns on and which type, depending on the wave
function aparece()
private
    int tipo, dado;
    double px, py;
begin
    if (rand(0, 1))
        px = rand(0, ANCHO);
        py = -40;
        if (rand(0, 1)) py = ALTO + 40; end
    else
        py = rand(0, ALTO);
        px = -40;
        if (rand(0, 1)) px = ANCHO + 40; end
    end
    dado = rand(0, 99);
    tipo = T_NORMAL;
    if (oleada >= 2 and dado < 25) tipo = T_RAPIDO; end
    if (oleada >= 3 and dado >= 25 and dado < 38) tipo = T_PESADO; end
    if (oleada >= 4 and dado >= 38 and dado < 52) tipo = T_CAZADOR; end
    enemigo(px, py, tipo, 1.3 + oleada * 0.12 + rand(0, 60) / 100.0);
end

process oleadas()
private
    int quedan, espera, pausa;
begin
    loop
        oleada++;
        aviso("WAVE " + oleada);
        sound_play(snd_oleada);
        for (pausa = 0; pausa < 90; pausa++) frame; end
        quedan = 6 + oleada * 5;
        espera = 0;
        while (quedan > 0)
            if (--espera <= 0)
                espera = 48 - oleada * 4;
                if (espera < 10) espera = 10; end
                aparece();
                quedan--;
            end
            frame;
        end
        while (exists(type enemigo)) frame; end
        if (vida < VIDAS) vida++; end
        puntos += oleada * 50;
        if (puntos > record) record = puntos; end
    end
end

// the less energy left, the bigger, the faster it beats and the more it shakes
process nucleo()
private
    int inestable, t, v;
begin
    blendmode = BLEND_ADD;
    loop
        inestable = VIDAS - vida;
        graph = g_nucleo[0];
        if (inestable >= 4) graph = g_nucleo[1]; end
        if (inestable >= 7) graph = g_nucleo[2]; end
        t += 4000 + inestable * 2600;
        angle += 500 + inestable * 450;
        size = 82 + inestable * 14 + get_disty(t, 4 + inestable * 2) + golpe * 20;
        v = inestable * inestable / 9;
        x = ANCHO / 2 + sac_x + rand(-v, v);
        y = ALTO / 2 + sac_y + rand(-v, v);
        nuc_x = x; nuc_y = y; nuc_tam = size; nuc_inest = 1.0 * inestable / VIDAS;
        // about to blow it throws sparks
        if (inestable >= 6 and rand(0, 100) < inestable * 6 and chispas < MAX_CHISPAS)
            chispa(x, y, g_chispa[1], rand(0, 359999), rand(40, 90) / 10.0);
        end
        frame;
    end
end

process gran_explosion()
private
    int t, i;
begin
    sound_play(snd_final);
    onda_final(100, 0);
    onda_final(80, 10);
    onda_final(60, 22);
    for (t = 0; t < 45; t++)
        for (i = 0; i < 16 and chispas < MAX_CHISPAS; i++)
            chispa(ANCHO / 2, ALTO / 2, g_chispa[rand(0, 3)], rand(0, 359999), rand(40, 260) / 10.0);
        end
        sacude(36 - t / 2);
        golpe = 1.0;
        onda_cx = 0; onda_cy = 0; onda_r = t * 0.22;
        frame;
    end
    onda_r = -1;
end

process onda_final(int fuerza, int retraso)
private
    int t;
begin
    for (t = 0; t < retraso; t++) frame; end
    graph = g_onda;
    blendmode = BLEND_ADD;
    color_r = 255; color_g = fuerza; color_b = fuerza;
    x = ANCHO / 2; y = ALTO / 2; z = -25;
    for (t = 1; t <= 45; t++)
        size = t * 14;
        alpha = 255 - t * 5;
        frame;
    end
end

// an explosion spark: shoots out, slows down and fades
process chispa(double x, double y, int graph, int angle, double paso)
private
    int t, dura;
begin
    chispas++;
    blendmode = BLEND_ADD;
    z = -20;
    dura = rand(20, 38);
    for (t = 0; t < dura; t++)
        advance(paso);
        x += sac_dx; y += sac_dy;
        paso *= 0.92;
        alpha = 255 - t * 255 / dura;
        size = 130 - t * 100 / dura;
        frame;
    end
onexit:
    chispas--;
end

function explota(double px, double py, int tipo)
private
    int i, n, g;
begin
    n = 14; g = g_chispa[0];
    if (tipo == T_RAPIDO) g = g_chispa[1]; end
    if (tipo == T_CAZADOR) g = g_chispa[1]; end
    if (tipo == T_PESADO) g = g_chispa[2]; n = 45; end
    for (i = 0; i < n and chispas < MAX_CHISPAS; i++)
        chispa(px, py, g, rand(0, 359999), rand(30, 140) / 10.0);
    end
    sound_play(snd_explosion);
    if (tipo == T_PESADO) sacude(12); else sacude(4); end
end

function sacude(int cuanto)
begin
    if (cuanto > sac_fuerza) sac_fuerza = cuanto; end
end

function golpe_nucleo()
begin
    golpe = 1.0;
    sacude(18);
    sound_play(snd_nucleo);
end

// computes before anyone else how much the screen moves this frame
process sacudida()
private
    double nx, ny;
    int f;
begin
    priority = 100;
    loop
        f = sac_fuerza;
        nx = 0; ny = 0;
        if (f > 0) nx = rand(-f, f); ny = rand(-f, f); end
        sac_dx = nx - sac_x; sac_dy = ny - sac_y;
        sac_x = nx; sac_y = ny;
        sac_fuerza *= 0.88;
        if (sac_fuerza < 1) sac_fuerza = 0; end
        golpe *= 0.93;
        frame;
    end
end

// fragment shader over the common vertex one; 0 if the machine cannot (then drawn without it)
function int sombreador(string cuerpo)
private
    int sh;
    string vs, fs, nl;
begin
    nl = chr(10);
    vs = "#version 130" + nl
       + "attribute vec3 bgd_Vertex; attribute vec2 bgd_TexCoord; attribute vec4 bgd_Color;" + nl
       + "uniform mat4 bgd_ModelViewProjectionMatrix; varying vec2 uv; varying vec4 col;" + nl
       + "void main() { uv = bgd_TexCoord; col = bgd_Color; gl_Position = bgd_ModelViewProjectionMatrix * vec4(bgd_Vertex, 1.0); }" + nl;
    fs = "#version 130" + nl + "varying vec2 uv; varying vec4 col; uniform sampler2D texture0; uniform float u_t;" + nl + cuerpo + nl;
    sh = shader_create(vs, fs);
    if (!sh) say("shader: " + shader_get_message()); end
    return sh;
end

// animated background on the GPU: grid and rings coming out of the core; red on each hit, and pulses deform it
process fondo()
private
    int sh, l_t, l_golpe, l_r, l_cx, l_cy;
    int pointer pa;
    double t;
begin
    graph = g_fondo;
    x = ANCHO / 2; y = ALTO / 2; z = 100;
    size_x = 4200; size_y = 4200;      // 32x18 stretched, with margin for the shake (even sizes: exact center)
    sh = sombreador(
        "uniform float u_golpe; uniform float u_r; uniform float u_cx; uniform float u_cy;"
      + "void main() {"
      + "vec2 p = (uv - vec2(0.5)) * vec2(16.0, 9.0);"
      + "float borde = 0.0;"
      + "if (u_r > 0.0) { vec2 v = p - vec2(u_cx, u_cy); float dd = length(v); borde = exp(-abs(dd - u_r) * 2.5); p -= v / max(dd, 0.01) * borde * 0.6; }"
      + "float d = length(p);"
      + "float anillo = pow(0.5 + 0.5 * sin(d * 2.4 - u_t * 3.0), 8.0) * exp(-d * 0.17);"
      + "float giro = 0.5 + 0.5 * sin(atan(p.y, p.x) * 6.0 + u_t * 0.8 - d * 0.6);"
      + "vec2 g = abs(fract(p * 1.2 + vec2(u_t * 0.12, u_t * 0.05)) - vec2(0.5));"
      + "float linea = smoothstep(0.46, 0.5, max(g.x, g.y));"
      + "vec3 tono = mix(vec3(0.0, 0.35, 0.45), vec3(0.3, 0.05, 0.5), giro);"
      + "vec3 frio = vec3(0.015, 0.02, 0.06) + tono * (anillo * 0.75 + linea * 0.3) + tono * giro * 0.07;"
      + "vec3 rojo = vec3(0.22, 0.02, 0.04) + vec3(0.55, 0.08, 0.1) * (anillo + linea * 0.5);"
      + "gl_FragColor = vec4(mix(frio, rojo, clamp(u_golpe, 0.0, 1.0)) + vec3(0.1, 0.6, 0.9) * borde * (0.35 + linea), 1.0); }");
    if (sh)
        pa = shader_create_params(6);
        l_t = shader_get_param_location(sh, "u_t");
        l_golpe = shader_get_param_location(sh, "u_golpe");
        l_r = shader_get_param_location(sh, "u_r");
        l_cx = shader_get_param_location(sh, "u_cx");
        l_cy = shader_get_param_location(sh, "u_cy");
        shader = sh;
        shader_params = pa;
    else
        graph = 0;
    end
    loop
        t += 1.0 / 60.0;
        if (sh)
            shader_set_param(pa, UNIFORM_FLOAT, l_t, t);
            shader_set_param(pa, UNIFORM_FLOAT, l_golpe, golpe);
            shader_set_param(pa, UNIFORM_FLOAT, l_r, onda_r);
            shader_set_param(pa, UNIFORM_FLOAT, l_cx, onda_cx);
            shader_set_param(pa, UNIFORM_FLOAT, l_cy, onda_cy);
        end
        frame;
    end
end

// the inside of the core: swirling plasma, from green to red, wilder the more unstable it is
process plasma()
private
    int sh, l_t, l_i;
    int pointer pa;
    double t;
begin
    priority = -1;          // after the core, to follow it with no lag
    sh = sombreador(
        "uniform float u_i;"
      + "void main() {"
      + "vec2 p = uv - vec2(0.5); float r = length(p) * 2.0; float a = atan(p.y, p.x);"
      + "float n = 0.5 + 0.25 * sin(a * 3.0 + r * 9.0 - u_t * 3.0) + 0.25 * sin(a * 5.0 - r * 14.0 + u_t * 5.0);"
      + "float m = smoothstep(1.0, 0.25, r);"
      + "float v = m * n * 1.5;"
      + "vec3 c = u_i < 0.5 ? mix(vec3(0.0, 1.0, 0.55), vec3(1.0, 0.7, 0.0), u_i * 2.0) : mix(vec3(1.0, 0.7, 0.0), vec3(1.0, 0.05, 0.1), u_i * 2.0 - 1.0);"
      + "gl_FragColor = vec4(c * v + vec3(pow(v, 4.0) * 0.5), m); }");
    if (!sh) return; end
    pa = shader_create_params(2);
    l_t = shader_get_param_location(sh, "u_t");
    l_i = shader_get_param_location(sh, "u_i");
    graph = g_fondo;
    blendmode = BLEND_ADD;
    z = 1;
    shader = sh;
    shader_params = pa;
    loop
        t += (1.0 + nuc_inest * 3.0) / 60.0;
        x = nuc_x; y = nuc_y;
        size_x = nuc_tam * 4.4; size_y = nuc_tam * 7.8;     // 32x18 -> disc of about 140 pixels
        shader_set_param(pa, UNIFORM_FLOAT, l_t, t);
        shader_set_param(pa, UNIFORM_FLOAT, l_i, nuc_inest);
        frame;
    end
end

// a sweep of light crosses the title
function int shader_titulo()
begin
    return sombreador(
        "void main() {"
      + "vec4 c = texture2D(texture0, uv);"
      + "float barrido = smoothstep(0.12, 0.0, abs(fract(uv.x * 0.6 - uv.y * 0.15 - u_t * 0.35) - 0.5));"
      + "vec3 tinte = mix(vec3(0.0, 1.0, 0.7), vec3(0.75, 0.2, 1.0), 0.5 + 0.5 * sin(uv.x * 5.0 + u_t * 1.5));"
      + "vec3 rgb = mix(tinte, vec3(1.0), smoothstep(0.35, 0.9, c.r));"
      + "gl_FragColor = vec4(rgb + vec3(barrido * 0.9), c.a) * col; }");
end

// font from a 16 x 4 grid of cells with characters 32..95
function int fuente(string nombre)
private
    int g, cw, ch;
begin
    g = map_load(nombre);
    cw = map_info(0, g, G_WIDTH) / 16;
    ch = map_info(0, g, G_HEIGHT) / 4;
    return fnt_new(0, g, CHARSET_ISO8859, cw, ch, 32, 95, NFB_VARIABLEWIDTH);
end

// the (neon) graphics and sounds are in res/
function cargar_recursos()
begin
    g_nave = map_load("res/nave.png");
    g_bala = map_load("res/bala.png");
    g_bala_potente = map_load("res/bala_potente.png");
    g_onda = map_load("res/onda.png");
    g_mira = map_load("res/mira.png");
    g_enemigo[0] = map_load("res/enemigo0.png");
    g_enemigo[1] = map_load("res/enemigo1.png");
    g_enemigo[2] = map_load("res/enemigo2.png");
    g_enemigo[3] = map_load("res/enemigo3.png");
    g_golpe[0] = map_load("res/golpe0.png");
    g_golpe[1] = map_load("res/golpe1.png");
    g_golpe[2] = map_load("res/golpe2.png");
    g_golpe[3] = map_load("res/golpe3.png");
    g_chispa[0] = map_load("res/chispa0.png");
    g_chispa[1] = map_load("res/chispa1.png");
    g_chispa[2] = map_load("res/chispa2.png");
    g_chispa[3] = map_load("res/chispa3.png");
    g_nucleo[0] = map_load("res/nucleo0.png");
    g_nucleo[1] = map_load("res/nucleo1.png");
    g_nucleo[2] = map_load("res/nucleo2.png");
    g_potenciador[0] = map_load("res/potenciador0.png");
    g_potenciador[1] = map_load("res/potenciador1.png");
    g_potenciador[2] = map_load("res/potenciador2.png");
    g_potenciador[3] = map_load("res/potenciador3.png");
    g_titulo = map_load("res/titulo.png");
    f_hud = fuente("res/fuente_hud.png");
    f_media = fuente("res/fuente_media.png");
    f_grande = fuente("res/fuente_grande.png");
    f_apagada = fuente("res/fuente_apagada.png");
    g_fondo = map_new(32, 18);
    map_clear(0, g_fondo, rgba(255, 255, 255, 255));
    snd_disparo = sound_load("res/disparo.wav");
    snd_triple = sound_load("res/disparo_triple.wav");
    snd_potente = sound_load("res/disparo_potente.wav");
    snd_toque = sound_load("res/toque.wav");
    snd_explosion = sound_load("res/explosion.wav");
    snd_nucleo = sound_load("res/nucleo.wav");
    snd_oleada = sound_load("res/oleada.wav");
    snd_premio = sound_load("res/premio.wav");
    snd_pulso = sound_load("res/pulso.wav");
    snd_final = sound_load("res/final.wav");
end

// when the core explodes everything that was in play disappears
function limpiar_juego()
begin
    signal(type nave, s_kill);
    signal(type oleadas, s_kill);
    signal(type reparto, s_kill);
    signal(type potenciador, s_kill);
    signal(type aviso, s_kill);
    signal(type enemigo, s_kill);
    signal(type bala, s_kill);
    signal(type onda, s_kill);
    signal(type nucleo, s_kill);
    signal(type plasma, s_kill);
end

// closes what is left of the previous game (not with let_me_alone: it would also kill main, which is the caller)
function limpiar()
begin
    signal(type nave, s_kill);
    signal(type oleadas, s_kill);
    signal(type aviso, s_kill);
    signal(type enemigo, s_kill);
    signal(type bala, s_kill);
    signal(type nucleo, s_kill);
    signal(type plasma, s_kill);
    signal(type chispa, s_kill);
    signal(type onda, s_kill);
    signal(type onda_final, s_kill);
    signal(type gran_explosion, s_kill);
    signal(type potenciador, s_kill);
    signal(type reparto, s_kill);
end

function partida()
begin
    limpiar();
    puntos = 0;
    oleada = 0;
    golpe = 0;
    onda_r = -1;
    sac_fuerza = 0;
    arma = 0;
    arma_tiempo = 0;
    texto_arma = "NORMAL";
    vida = VIDAS;
    nucleo();
    plasma();
    nave();
    oleadas();
    reparto();
end

function texto(int id_texto)
begin
    textos[n_textos] = id_texto;
    n_textos++;
end

function borrar_textos()
begin
    while (n_textos > 0)
        n_textos--;
        write_delete(textos[n_textos]);
    end
end

// 1 only on the frame where something becomes pressed
function int flanco(int n, int ahora)
private
    int r;
begin
    r = ahora and !antes_tecla[n];
    antes_tecla[n] = ahora;
    return r;
end

function leer_menu()
private
    int ax, ay;
begin
    ax = joy_getaxis(0, JOY_AXIS_LEFTX);
    ay = joy_getaxis(0, JOY_AXIS_LEFTY);
    if (ax == -32768 and ay == -32768) ax = 0; ay = 0; end
    p_arriba = flanco(0, key(_UP) or key(_W) or ay < -20000 or joy_getbutton(0, JOY_BUTTON_DPAD_UP));
    p_abajo  = flanco(1, key(_DOWN) or key(_S) or ay > 20000 or joy_getbutton(0, JOY_BUTTON_DPAD_DOWN));
    p_izq    = flanco(2, key(_LEFT) or key(_A) or ax < -20000 or joy_getbutton(0, JOY_BUTTON_DPAD_LEFT));
    p_der    = flanco(3, key(_RIGHT) or key(_D) or ax > 20000 or joy_getbutton(0, JOY_BUTTON_DPAD_RIGHT));
    p_ok     = flanco(4, key(_ENTER) or key(_SPACE) or joy_getbutton(0, JOY_BUTTON_A));
    p_atras  = joy_getbutton(0, JOY_BUTTON_B);
    p_salir  = flanco(5, key(_ESC) or p_atras or joy_getbutton(0, JOY_BUTTON_START));
end

// ---- records ------------------------------------------------------------------------------------------------
function cargar_records()
private
    int i;
begin
    for (i = 0; i < MAX_RECORDS; i++)
        tabla[i * 4] = (MAX_RECORDS - i) * 250;
        tabla[i * 4 + 1] = 66; tabla[i * 4 + 2] = 71; tabla[i * 4 + 3] = 68;     // BGD
    end
    ruta_records = get_pref_path("bgd3", "nucleo");
    ruta_records = ruta_records + "records.dat";
    if (!fexists(ruta_records) and fexists(RUTA_CONSOLA)) ruta_records = RUTA_CONSOLA; end
    if (fexists(ruta_records)) load(ruta_records, tabla); end
end

function int puesto(int p)
private
    int i;
begin
    for (i = 0; i < MAX_RECORDS; i++)
        if (p > tabla[i * 4]) return i; end
    end
    return -1;
end

function guardar_record(int n, int p, int l1, int l2, int l3)
private
    int i, k;
begin
    for (i = MAX_RECORDS - 1; i > n; i--)
        for (k = 0; k < 4; k++) tabla[i * 4 + k] = tabla[(i - 1) * 4 + k]; end
    end
    tabla[n * 4] = p;
    tabla[n * 4 + 1] = l1; tabla[n * 4 + 2] = l2; tabla[n * 4 + 3] = l3;
    save(ruta_records, tabla);
    if (!fexists(ruta_records))      // console with no user folder to write to
        mkdir("/data/BGDV00030");
        ruta_records = RUTA_CONSOLA;
        save(ruta_records, tabla);
    end
end

// ---- screens ------------------------------------------------------------------------------------------------
process adorno(int g, double cx, double cy, double paso, int giro)
private
    int t;
begin
    graph = g; x = cx; y = cy; z = 5;
    blendmode = BLEND_ADD;
    t = rand(0, 359999);
    loop
        t += 900;
        x = cx + get_distx(t, paso);
        y = cy + get_disty(t, paso);
        angle += giro;
        frame;
    end
end

process portada(int g, double x, double y)
private
    int t, sh, l_t;
    int pointer pa;
    double reloj;
begin
    graph = g; z = -30;
    blendmode = BLEND_ADD;
    sh = sh_titulo;
    if (sh)
        pa = shader_create_params(1);
        l_t = shader_get_param_location(sh, "u_t");
        shader = sh;
        shader_params = pa;
    end
    loop
        reloj += 1.0 / 60.0;
        if (sh) shader_set_param(pa, UNIFORM_FLOAT, l_t, reloj); end
        t += 2500;
        size = 100 + get_disty(t, 3);
        alpha = 235 + get_disty(t * 3, 20);
        frame;
    end
end

function limpiar_pantalla()
begin
    borrar_textos();
    limpiar();
    signal(type adorno, s_kill);
    signal(type portada, s_kill);
    golpe = 0;
    sac_fuerza = 0;
end

function portada_menu()
begin
    limpiar_pantalla();
    portada(g_titulo, ANCHO / 2, 170);
    adorno(g_enemigo[0], 210, 420, 50, 1500);
    adorno(g_enemigo[1], 1060, 330, 70, 4000);
    adorno(g_enemigo[2], 1040, 560, 40, 500);
    adorno(g_enemigo[3], 250, 600, 60, 2500);
    texto(write(f_hud, ANCHO / 2, ALTO - 40, 4, "D-PAD OR STICK: SELECT      X / ENTER: CONFIRM"));
end

// height of each menu option; without mouse, QUIT takes the slot of the two missing ones
function int alto_opcion(int i)
begin
    if (!con_raton and i == 4) i = 2; end
    return 345 + i * 66;
end

// returns the chosen option: 0 play, 1 high scores, 4 quit (2 and 3, the mouse ones, change without leaving the menu)
function int menu()
private
    int elegida, i, t, montar;
    int puntero, sobre, movido, antes_x, antes_y, cambia;
    int id_op[4];
    string nombres[4] = "PLAY", "HIGH SCORES", "MOUSE AIM: OFF", "MOUSE SPEED", "QUIT";
begin
    portada_menu();
    if (raton) puntero = mira(); end
    antes_tecla[6] = 1;                     // the button must be released before it counts
    antes_x = cur_x; antes_y = cur_y;
    loop
        if (raton) nombres[2] = "MOUSE AIM: ON"; else nombres[2] = "MOUSE AIM: OFF"; end
        nombres[3] = "MOUSE SPEED: " + velocidad;
        for (i = 0; i < 5; i++)
            id_op[i] = 0;
            if (con_raton or (i != 2 and i != 3)) id_op[i] = write(f_apagada, ANCHO / 2, alto_opcion(i), 4, nombres[i]); end
        end
        write_delete(id_op[elegida]);
        id_op[elegida] = write(f_grande, ANCHO / 2, alto_opcion(elegida), 4, "> " + nombres[elegida] + " <");
        repeat
            frame;
            t++;
            leer_menu();
            movido = 0;
            if (raton)                      // the mouse points and chooses
                sobre = -1;
                if (abs(cur_x - ANCHO / 2) < 300 and cur_y >= 312 and cur_y < 642) sobre = (cur_y - 312) / 66; end
                if (cur_x != antes_x or cur_y != antes_y)
                    t = 0;
                    if (sobre >= 0 and sobre != elegida) movido = 1; end
                end
                antes_x = cur_x; antes_y = cur_y;
                if (flanco(6, mouse.left) and sobre >= 0) elegida = sobre; p_ok = 1; end
            end
            if (wm_info.exit_status) p_ok = 1; elegida = 4; end
        until (p_arriba or p_abajo or p_ok or p_salir or movido or t >= ESPERA_DEMO or (elegida == 3 and (p_izq or p_der)));
        for (i = 0; i < 5; i++) if (id_op[i]) write_delete(id_op[i]); end end
        if (t >= ESPERA_DEMO)
            if (!guia(ESPERA_DEMO)) ver_records(-1, ESPERA_DEMO); end
            portada_menu();
            t = 0;
            continue;
        end
        t = 0;
        // MOUSE SPEED: left and right; X, ENTER or click raise it and wrap around
        cambia = 0;
        if (elegida == 3 and p_izq and velocidad > 50) cambia = -25; end
        if (elegida == 3 and p_der and velocidad < 200) cambia = 25; end
        if (elegida == 3 and p_ok)
            cambia = 25;
            if (velocidad >= 200) cambia = 50 - velocidad; end
        end
        if (elegida == 2 and p_ok)
            raton = !raton;
            mouse_set_relative(raton);
            if (raton) puntero = mira(); else signal(puntero, s_kill); end
        end
        if (cambia or (elegida == 2 and p_ok))
            velocidad += cambia;
            opciones[0] = raton; opciones[1] = velocidad;
            save(ruta_opciones, opciones);
            sound_play(snd_toque);
            continue;
        end
        if (p_ok and elegida != 3) sound_play(snd_premio); return elegida; end
        if (p_salir and key(_ESC)) return 4; end
        if (movido) elegida = sobre; sound_play(snd_toque); end
        if (p_arriba)
            elegida = (elegida + 4) % 5;
            if (!con_raton and elegida == 3) elegida = 1; end
            sound_play(snd_toque);
        end
        if (p_abajo)
            elegida = (elegida + 1) % 5;
            if (!con_raton and elegida == 2) elegida = 4; end
            sound_play(snd_toque);
        end
    end
end

function ver_records(int resaltado, int dura)
private
    int i, k, f, t;
    string nombre;
begin
    limpiar_pantalla();
    texto(write(f_grande, ANCHO / 2, 80, 4, "HIGH SCORES"));
    for (i = 0; i < MAX_RECORDS; i++)
        f = f_media;
        if (i == resaltado) f = f_grande; end
        nombre = chr(tabla[i * 4 + 1]) + chr(tabla[i * 4 + 2]) + chr(tabla[i * 4 + 3]);
        texto(write(f, 430, 180 + i * 56, 4, "" + (i + 1)));
        texto(write(f, 580, 180 + i * 56, 4, nombre));
        texto(write(f, 860, 180 + i * 56, 5, "" + tabla[i * 4]));
    end
    texto(write(f_hud, ANCHO / 2, ALTO - 40, 4, "X / ENTER: BACK TO MENU"));
    repeat
        frame;
        t++;
        leer_menu();
    until (p_ok or p_salir or wm_info.exit_status or (dura and (t >= dura or algo_apretado())));
end

function int algo_apretado()
begin
    return p_arriba or p_abajo or p_izq or p_der or p_ok or p_salir;
end

function linea_guia(int g, int px, int py, string nombre, string detalle)
begin
    adorno(g, px, py, 0, 1200);
    texto(write(f_media, px + 70, py - 14, 3, nombre));
    texto(write(f_hud, px + 70, py + 20, 3, detalle));
end

// help screen: who is who and what each power-up gives. Returns 1 if someone touched something.
function int guia(int dura)
private
    int t;
begin
    limpiar_pantalla();
    texto(write(f_grande, ANCHO / 2, 70, 4, "HOW TO PLAY"));
    texto(write(f_hud, ANCHO / 2, 125, 4, "DEFEND THE CORE: EVERY HIT MAKES IT MORE UNSTABLE"));
    linea_guia(g_enemigo[0], 130, 220, "DRONE",     "10 POINTS");
    linea_guia(g_enemigo[1], 130, 325, "DASHER",    "20 POINTS - ZIGZAGS");
    linea_guia(g_enemigo[2], 130, 440, "BRUTE",     "60 POINTS - TAKES 6 HITS");
    linea_guia(g_enemigo[3], 130, 560, "HUNTER",    "40 POINTS - CHASES YOU");
    linea_guia(g_potenciador[0], 750, 220, "ENERGY",  "+3 TO THE CORE");
    linea_guia(g_potenciador[1], 750, 325, "TRIPLE",  "THREE SHOTS AT ONCE");
    linea_guia(g_potenciador[2], 750, 440, "POWER",   "GOES THROUGH ENEMIES");
    linea_guia(g_potenciador[3], 750, 560, "PULSE",   "BLOWS WHEN PICKED UP");
    texto(write(f_hud, ANCHO / 2, ALTO - 40, 4, "PRESS ANY BUTTON FOR THE MENU"));
    repeat
        frame;
        t++;
        leer_menu();
        if (algo_apretado()) return 1; end
    until (t >= dura or wm_info.exit_status);
    return 0;
end

// entry of the three initials; returns the place
function int pedir_nombre(int n, int p)
private
    int i, pos, t;
    int letra[2];
    int id_l[2];
begin
    limpiar_pantalla();
    letra[0] = 65; letra[1] = 65; letra[2] = 65;
    texto(write(f_grande, ANCHO / 2, 130, 4, "NEW HIGH SCORE"));
    texto(write(f_media, ANCHO / 2, 220, 4, "" + p + " POINTS"));
    texto(write(f_hud, ANCHO / 2, ALTO - 80, 4, "UP / DOWN: LETTER    LEFT / RIGHT: SLOT    X / ENTER: OK"));
    loop
        for (i = 0; i < 3; i++)
            if (i == pos)
                id_l[i] = write(f_grande, ANCHO / 2 - 90 + i * 90, 380, 4, chr(letra[i]));
            else
                id_l[i] = write(f_apagada, ANCHO / 2 - 90 + i * 90, 380, 4, chr(letra[i]));
            end
        end
        texto(write(f_media, ANCHO / 2 - 90 + pos * 90, 440, 4, "_"));
        repeat
            frame;
            leer_menu();
        until (p_arriba or p_abajo or p_izq or p_der or p_ok or wm_info.exit_status);
        for (i = 0; i < 3; i++) write_delete(id_l[i]); end
        n_textos--; write_delete(textos[n_textos]);
        if (p_ok or wm_info.exit_status) break; end
        if (p_arriba) letra[pos]++; if (letra[pos] > 90) letra[pos] = 65; end end
        if (p_abajo) letra[pos]--; if (letra[pos] < 65) letra[pos] = 90; end end
        if (p_izq) pos = (pos + 2) % 3; end
        if (p_der) pos = (pos + 1) % 3; end
        sound_play(snd_toque);
    end
    sound_play(snd_premio);
    guardar_record(n, p, letra[0], letra[1], letra[2]);
    return n;
end

function marcador()
begin
    texto(write(f_hud, 20, 28, 3, "SCORE"));      texto(write_var(f_media, 150, 28, 3, puntos));
    texto(write(f_hud, 20, 64, 3, "BEST"));      texto(write_var(f_hud, 150, 64, 3, record));
    texto(write(f_hud, ANCHO / 2 - 20, 28, 5, "WAVE"));  texto(write_var(f_media, ANCHO / 2 + 10, 28, 3, oleada));
    texto(write(f_hud, ANCHO - 110, 28, 5, "ENERGY"));    texto(write_var(f_media, ANCHO - 30, 28, 5, vida));
    texto(write(f_hud, 20, ALTO - 30, 3, "WEAPON"));         texto(write_var(f_hud, 160, ALTO - 30, 3, texto_arma));
end

// a whole game: until the core explodes (returns 1) or is abandoned (0)
function int jugar()
private
    int espera;
begin
    limpiar_pantalla();
    record = tabla[0];
    partida();
    marcador();
    repeat
        frame;
        leer_menu();
        if (key(_ESC) or joy_getbutton(0, JOY_BUTTON_START) or wm_info.exit_status) return 0; end
    until (vida == 0);
    limpiar_juego();
    gran_explosion();
    for (espera = 0; espera < 120; espera++) frame; end
    texto(write(f_grande, ANCHO / 2, 200, 4, "THE CORE HAS EXPLODED"));
    texto(write(f_hud, ANCHO / 2, 540, 4, "X / ENTER: CONTINUE"));
    repeat
        frame;
        leer_menu();
    until (p_ok or p_salir or wm_info.exit_status);
    return 1;
end

process main()
private
    int elegida, n;
begin
    ruta_opciones = get_pref_path("bgd3", "nucleo") + "options.dat";
    opciones[0] = raton; opciones[1] = velocidad;
    if (fexists(ruta_opciones)) load(ruta_opciones, opciones); end
    raton = opciones[0]; velocidad = opciones[1];
    if (velocidad < 50 or velocidad > 200) velocidad = 100; end
    con_raton = (os_id == OS_WIN32 or os_id == OS_LINUX or os_id == OS_MACOS);
    if (!con_raton) raton = 0; end
    set_mode(ANCHO, ALTO);
    window_set_title("CORE");
    mouse_set_relative(raton);          // pointer hidden and trapped in the window
    set_fps(60, 0);
    cargar_recursos();
    sh_titulo = shader_titulo();
    cargar_records();
    sacudida();
    fondo();
    mueve_mira();
    loop
        elegida = menu();
        if (elegida == 4 or wm_info.exit_status) break; end
        if (elegida == 1)
            ver_records(-1, 0);
        elif (jugar())
            n = puesto(puntos);
            if (n >= 0)
                ver_records(pedir_nombre(n, puntos), 0);
            end
        end
    end
    let_me_alone();
    exit();
end
