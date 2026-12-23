// Rain: a shader applied to map_put, over an image that rotates and changes size.
// Left panel: the drops are placed with bgd_TexCoord, so they turn with the image.
// Right panel: they are placed with gl_FragCoord, so they stay on the destination.
// Needs shaders, as 18-shaders.  Quit: ESC, the start button or closing the window.
import "libmod_gfx";
import "libmod_input";
import "libmod_misc";

global
    int texture, left, right;

process panel(x, y, graph)
begin
    loop frame; end
end

function int make_texture()
private int g, i, j;
begin
    g = map_new(128, 128, B_CLEAR);
    drawing_map(0, g);
    from i = 0 to 7;
        from j = 0 to 7;
            if ((i + j) % 2) drawing_rgba(60, 110, 70, 255); else drawing_rgba(120, 90, 60, 255); end
            draw_rectangle_filled(i * 16, j * 16, 16, 16);      // x, y, width, height
        end
    end
    drawing_rgba(230, 200, 60, 255);
    draw_circle_filled(64, 40, 18);
    drawing_rgba(200, 60, 50, 255);
    draw_rectangle_filled(44, 70, 40, 42);
    drawing_map(0, 0);
    return g;
end

process main()
private
    int pointer sh, pa;
    int loc_time, loc_mode, turn, zoom, n;
    float t;
    string vs, fs;
begin
    set_mode(720, 420);
    set_fps(60, 0);
    window_set_title("BGD3 - rain shader");

    vs = "#version 130
    in vec2 bgd_Vertex; in vec2 bgd_TexCoord; in vec4 bgd_Color; out vec2 uv; out vec4 col; uniform mat4 bgd_ModelViewProjectionMatrix;
    void main() { uv = bgd_TexCoord; col = bgd_Color; gl_Position = bgd_ModelViewProjectionMatrix * vec4(bgd_Vertex, 0.0, 1.0); }";

    fs = "#version 130
    in vec2 uv; in vec4 col; out vec4 frag;
    uniform sampler2D tex; uniform float time; uniform float mode;
    float hash(float n) { return fract(sin(n) * 43758.5453); }
    void main() {
        vec4 base = texture(tex, uv) * col;
        // mode 0: rain placed on the texture; mode 1: on the destination pixels
        vec2 p = mode < 0.5 ? uv * 128.0 : gl_FragCoord.xy * 0.5;
        float column = floor(p.x / 3.0);
        float y = fract((p.y - time * (60.0 + 50.0 * hash(column))) / 40.0 + hash(column + 7.0));
        float drop = step(0.75, y) * step(mod(p.x, 3.0), 1.0) * smoothstep(0.75, 1.0, y);
        frag = vec4(mix(base.rgb * 0.75, vec3(0.75, 0.85, 1.0), drop), base.a);
    }";

    sh = shader_create(vs, fs);
    if (sh == NULL) say(shader_get_message()); return; end
    pa = shader_create_params(2);
    loc_time = shader_get_param_location(sh, "time");
    loc_mode = shader_get_param_location(sh, "mode");

    texture = make_texture();
    left = map_new(320, 320, B_CLEAR);
    right = map_new(320, 320, B_CLEAR);
    panel(180, 230, left);
    panel(540, 230, right);
    write(0, 180, 20, ALIGN_CENTER, "bgd_TexCoord: the rain turns with the image");
    write(0, 540, 20, ALIGN_CENTER, "gl_FragCoord: the rain stays on the destination");
    write(0, 360, 405, ALIGN_CENTER, "ESC to quit");

    while (!key(_ESC) && !joy_getbutton(0, JOY_BUTTON_START) && !wm_info.exit_status)
        turn += 300;
        n++;
        t += 1.0 / 60.0;
        zoom = 170 + (n % 360 < 180 ? n % 180 : 180 - n % 180) / 3;
        shader_set_param(pa, UNIFORM_FLOAT, loc_time, t);

        shader_set_param(pa, UNIFORM_FLOAT, loc_mode, 0.0);
        map_shader(sh, pa);
        map_clear(0, left);
        map_put(0, left, 0, texture, 160, 160, turn, zoom, zoom, 0, 255, 255, 255, 255);

        shader_set_param(pa, UNIFORM_FLOAT, loc_mode, 1.0);
        map_shader(sh, pa);
        map_clear(0, right);
        map_put(0, right, 0, texture, 160, 160, turn, zoom, zoom, 0, 255, 255, 255, 255);
        map_shader(NULL);

        frame;
    end
    let_me_alone();
end
