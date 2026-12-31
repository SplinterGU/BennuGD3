// gfx functions no other test calls: same output in bgdi and native. Needs a display (xvfb).
import "libmod_gfx";
import "libmod_misc";

global
    float pts[7] = 5.0, 5.0, 40.0, 8.0, 50.0, 50.0, 10.0, 55.0;

function int sum(int g)
private int px; int py; int s;
begin
    for (py = 0; py < 64; py++) for (px = 0; px < 64; px++) s = s * 31 + map_get_pixel(0, g, px, py) + 1; end end
    return s;
end

process main()
private
    string root; int g; int g2; int h; int f; int i; int t; int u; int v = 7; int bg;
begin
    root = getenv("BGD_ROOT");
    set_mode(320, 240);
    g = map_new(64, 64, 32); map_clear(0, g, 0); drawing_map(0, g); drawing_color(rgb(200, 100, 50));
    h = draw_lines(2, &pts);                     say("lines " + (h != 0) + " " + sum(g));
    draw_points(4, &pts);                        say("points " + sum(g));
    draw_rectangles(2, &pts);                    say("rects " + sum(g));
    draw_rectangles_filled(2, &pts);             say("rectsf " + sum(g));
    draw_lines(2, &pts, rgb(1, 200, 3));         say("lines c " + sum(g));
    draw_points(4, &pts, rgb(3, 2, 200));        say("points c " + sum(g));
    draw_rectangles(2, &pts, rgb(9, 99, 9));     say("rects c " + sum(g));
    draw_rectangles_filled(1, &pts, rgb(8, 8, 8)); say("rectsf c " + sum(g));
    // only what is drawn on the screen is an object that can be deleted; on a map the functions return 1
    drawing_map(0, 0);
    h = draw_lines(2, &pts);
    say("object " + (h != 0 && h != 1) + " draw_delete " + draw_delete(h) + " all " + draw_delete(0));

    // graphic information, of a new map and of a loaded one before it has ever been drawn
    g2 = map_load(root + "/games/core/res/bala.png");
    say("load " + (g2 > 0));
    say("depth " + graphic_info(0, g2, G_DEPTH) + " " + map_info(0, g2, G_DEPTH) + " " + map_info(0, g, G_DEPTH));
    say("size " + graphic_info(0, g2, G_WIDTH) + "x" + graphic_info(0, g2, G_HEIGHT));
    say("center " + map_info(0, g2, G_CENTER_X) + " " + map_info(0, g2, G_CENTER_Y));
    say("set " + map_info_set(0, g2, G_CENTER_X, 3) + " " + map_info_set(0, g2, G_CENTER_Y, 4) + " -> " + map_info(0, g2, G_CENTER_X) + " " + map_info(0, g2, G_CENTER_Y));
    say("screen " + graphic_info(0, 0, G_WIDTH) + "x" + graphic_info(0, 0, G_HEIGHT) + " " + graphic_info(0, 0, G_DEPTH));
    say("map_del " + map_del(0, g2) + " again " + map_del(0, g2));
    g2 = map_load(root + "/games/core/res/bala.png");
    say("map_unload " + map_unload(0, g2));
    bg = 0; map_load(root + "/games/core/res/bala.png", &bg);
    for (i = 0; i < 60 && bg == 0; i++) frame; end
    say("background load " + (bg > 0));
    f = fpg_new(); say("fpg_unload " + fpg_unload(f));

    say("text_height " + text_height(0, "Hg"));
    t = write(0, 10, 10, 0, "hi");          u = write(0, 10, 20, 5, 0, "there");
    say("write " + (t != 0) + " " + (u != 0));
    say("write_move " + write_move(t, 30, 30) + " " + write_move(u, 40, 40, 2));
    i = write_var(0, 1, 1, 0, v);           say("write_var " + (i != 0));
    i = write_var(0, 1, 9, 2, 0, v);        say("write_var z " + (i != 0));
    say("write_value " + (write_value(0, 1, 17, 0, TEXT_INT, &v) != 0) + " " + (write_value(0, 1, 25, 2, 0, TEXT_INT, &v) != 0));
    frame;

    say("scroll " + scroll_start(0, 0, g, 0, 0, 0));
    say("scroll_move " + scroll_move(0));   frame; say("scroll_stop " + scroll_stop(0));
    say("scroll7 " + scroll_start(1, 0, g, 0, 0, 0, 0)); scroll_stop(1);
    say("scroll9 " + scroll_start(2, 0, g, 0, 0, 0, 0, 0, 0)); scroll_stop(2);

    say("fade " + fade(100, 100, 100, 255, 100) + " " + fade(50, 50, 50, 255, 100, 0));
    say("fade_on " + fade_on(10) + " " + fade_on(10, 0));
    say("fade_off " + fade_off(10) + " " + fade_off(10, 0));
    frame;

    say("renderer [" + get_renderer() + "] orientation " + display_get_orientation());
    say("window " + window_set_title("t") + " " + window_set_pos(10, 10) + " " + window_move(20, 20) + " " + window_set_icon(0, g) + " " + window_set_dpi_aware());
    say("quality " + texture_set_quality(0) + " " + texture_set_quality(1));
    say("map_shader " + map_shader(0) + " " + map_shader(0, 0) + " [" + shader_get_message() + "]");

    // media player, without a media handle
    say("media " + media_play(0) + " " + media_pause(0) + " " + media_pause(0, 1) + " " + media_resume(0) + " " + media_stop(0));
    say("media get " + media_get_status(0) + " " + media_get_time(0) + " " + media_get_duration(0) + " " + media_get_volume(0) + " " + media_get_mute(0));
    say("media set " + media_set_volume(0, 50) + " " + media_set_mute(0, 1) + " " + media_unload(0));
    say("fin");
end
