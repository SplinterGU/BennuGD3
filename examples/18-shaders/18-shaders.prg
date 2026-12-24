import "libmod_gfx";
import "libmod_input";
import "libmod_misc";

// Shaders: a fire computed entirely on the GPU.
// map_shader(sh) makes whatever is drawn inside a map go through the shader: the fire updates without the program touching a pixel.
// The local variable shader does the same with a process when it is shown on screen (here, the palette).
// Needs shaders: PC with OpenGL and PS4 with Vulkan.  Quit: ESC or OPTIONS.

global
    int sh_update;
    int sh_show;
    int fire_a6;
    int fire_b6;
end

function CreaShaders()
private
    string vs, up, sh, nl;
begin
    nl = chr(10);
    vs = "";
    vs = vs + "#version 130" + nl;
    vs = vs + "attribute vec3 bgd_Vertex; attribute vec2 bgd_TexCoord; attribute vec4 bgd_Color;" + nl;
    vs = vs + "uniform mat4 bgd_ModelViewProjectionMatrix; varying vec2 uv;" + nl;
    vs = vs + "void main() { uv = bgd_TexCoord; gl_Position = bgd_ModelViewProjectionMatrix * vec4(bgd_Vertex, 1.0); }" + nl;
    up = "";
    up = up + "#version 130" + nl;
    up = up + "varying vec2 uv; uniform sampler2D texture0;" + nl;
    up = up + "void main() {" + nl;
    up = up + "vec2 size = vec2(100.0, 60.0); vec2 cell = floor(uv * size);" + nl;
    up = up + "vec4 me = texture2D(texture0, uv);" + nl;
    up = up + "float s = floor(me.g * 255.0 + 0.5) * 256.0 + floor(me.b * 255.0 + 0.5);" + nl;
    up = up + "s = mod(mod((s + cell.x * 31.0 + cell.y * 17.0) * 75.0 + 74.0, 65537.0), 65536.0);" + nl;
    up = up + "float r = mod(floor(s / 64.0), 4.0);" + nl;
    up = up + "float v = 35.0;" + nl;
    up = up + "if (cell.y < 59.0) {" + nl;
    up = up + "float sx = clamp(cell.x + r - 1.0, 0.0, 99.0);" + nl;
    up = up + "v = floor(texture2D(texture0, (vec2(sx, cell.y + 1.0) + 0.5) / size).r * 255.0 + 0.5);" + nl;
    up = up + "v = max(v - r, 0.0); }" + nl;
    up = up + "gl_FragColor = vec4(v / 255.0, floor(s / 256.0) / 255.0, mod(s, 256.0) / 255.0, 1.0); }" + nl;
    sh = "";
    sh = sh + "#version 130" + nl;
    sh = sh + "varying vec2 uv; uniform sampler2D texture0;" + nl;
    // the palette as a chain of mix(), not as an indexed array: the array takes 36 registers, too many for PS3
    sh = sh + "void main() {" + nl;
    sh = sh + "int v = int(clamp(floor(texture2D(texture0, uv).r * 255.0 + 0.5), 0.0, 35.0));" + nl;
    sh = sh + "float f = float(v); vec3 c = vec3(255.0,255.0,255.0);" + nl;
    sh = sh + "c = mix(c, vec3(198.0,174.0,123.0), step(f, 34.5));" + nl;
    sh = sh + "c = mix(c, vec3(173.0,154.0,115.0), step(f, 33.5));" + nl;
    sh = sh + "c = mix(c, vec3(173.0,154.0,107.0), step(f, 32.5));" + nl;
    sh = sh + "c = mix(c, vec3(173.0,146.0,107.0), step(f, 31.5));" + nl;
    sh = sh + "c = mix(c, vec3(181.0,146.0,107.0), step(f, 30.5));" + nl;
    sh = sh + "c = mix(c, vec3(181.0,138.0,99.0), step(f, 29.5));" + nl;
    sh = sh + "c = mix(c, vec3(181.0,138.0,99.0), step(f, 28.5));" + nl;
    sh = sh + "c = mix(c, vec3(181.0,130.0,90.0), step(f, 27.5));" + nl;
    sh = sh + "c = mix(c, vec3(181.0,130.0,90.0), step(f, 26.5));" + nl;
    sh = sh + "c = mix(c, vec3(189.0,125.0,90.0), step(f, 25.5));" + nl;
    sh = sh + "c = mix(c, vec3(189.0,117.0,82.0), step(f, 24.5));" + nl;
    sh = sh + "c = mix(c, vec3(189.0,109.0,82.0), step(f, 23.5));" + nl;
    sh = sh + "c = mix(c, vec3(198.0,109.0,82.0), step(f, 22.5));" + nl;
    sh = sh + "c = mix(c, vec3(198.0,101.0,57.0), step(f, 21.5));" + nl;
    sh = sh + "c = mix(c, vec3(198.0,93.0,57.0), step(f, 20.5));" + nl;
    sh = sh + "c = mix(c, vec3(198.0,85.0,57.0), step(f, 19.5));" + nl;
    sh = sh + "c = mix(c, vec3(206.0,81.0,57.0), step(f, 18.5));" + nl;
    sh = sh + "c = mix(c, vec3(206.0,73.0,33.0), step(f, 17.5));" + nl;
    sh = sh + "c = mix(c, vec3(206.0,73.0,33.0), step(f, 16.5));" + nl;
    sh = sh + "c = mix(c, vec3(214.0,77.0,33.0), step(f, 15.5));" + nl;
    sh = sh + "c = mix(c, vec3(214.0,77.0,33.0), step(f, 14.5));" + nl;
    sh = sh + "c = mix(c, vec3(214.0,73.0,33.0), step(f, 13.5));" + nl;
    sh = sh + "c = mix(c, vec3(189.0,65.0,41.0), step(f, 12.5));" + nl;
    sh = sh + "c = mix(c, vec3(181.0,65.0,41.0), step(f, 11.5));" + nl;
    sh = sh + "c = mix(c, vec3(165.0,65.0,33.0), step(f, 10.5));" + nl;
    sh = sh + "c = mix(c, vec3(148.0,52.0,33.0), step(f, 9.5));" + nl;
    sh = sh + "c = mix(c, vec3(132.0,44.0,24.0), step(f, 8.5));" + nl;
    sh = sh + "c = mix(c, vec3(107.0,32.0,16.0), step(f, 7.5));" + nl;
    sh = sh + "c = mix(c, vec3(90.0,36.0,16.0), step(f, 6.5));" + nl;
    sh = sh + "c = mix(c, vec3(74.0,28.0,16.0), step(f, 5.5));" + nl;
    sh = sh + "c = mix(c, vec3(57.0,20.0,16.0), step(f, 4.5));" + nl;
    sh = sh + "c = mix(c, vec3(41.0,12.0,16.0), step(f, 3.5));" + nl;
    sh = sh + "c = mix(c, vec3(24.0,4.0,16.0), step(f, 2.5));" + nl;
    sh = sh + "c = mix(c, vec3(8.0,8.0,16.0), step(f, 1.5));" + nl;
    sh = sh + "c = mix(c, vec3(0.0,0.0,0.0), step(f, 0.5));" + nl;
    sh = sh + "gl_FragColor = vec4(c / 255.0, 1.0); }" + nl;
    sh_update = shader_create(vs, up);
    if (!sh_update) say("shader update: " + shader_get_message()); end
    sh_show = shader_create(vs, sh);
    if (!sh_show) say("shader show: " + shader_get_message()); end
end

function Update6()
private
    int t;
begin
    map_shader(sh_update);
    map_put(0, fire_b6, 0, fire_a6, 50, 30);
    map_shader(0);
    t = fire_a6; fire_a6 = fire_b6; fire_b6 = t;
end

function Init6()
begin
    fire_a6 = map_new(100, 60);
    fire_b6 = map_new(100, 60);
    map_clear(0, fire_a6, rgba(0, 0, 0, 255));
    map_clear(0, fire_b6, rgba(0, 0, 0, 255));
end

process Main()
begin
    set_mode(400, 240);
    set_fps(0, 0);
    CreaShaders();
    if (!sh_update or !sh_show)
        write(0, 200, 120, 4, "This machine does not support shaders");
        while (!key(_ESC) and !joy_getbutton(0, JOY_BUTTON_START) and !wm_info.exit_status) frame; end
        exit();
    end
    Init6();
    shader = sh_show;
    x = 200; y = 120; size = 400;
    write_var(0, 0, 0, 0, frame_info.fps);
    repeat
        Update6();
        graph = fire_a6;
        frame;
    until (key(_ESC) or joy_getbutton(0, JOY_BUTTON_START) or wm_info.exit_status);
    exit();
end
