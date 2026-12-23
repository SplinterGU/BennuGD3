// UTF-8 text: counting, cutting and drawing by characters, and file names with accents.
// The pragma keeps the literals as they are written in this file (UTF-8); without it the compiler converts them to Latin-1.
// The default font has the Latin-1 characters: the others are drawn as '?'.    Quit: ESC or closing the window.
#pragma NO_DECODE_UTF8_STRINGS

import "libmod_gfx";
import "libmod_input";
import "libmod_misc";

process main()
private
    string text = "El pingüino añadió: ¿más café?";
    string name = "canción.txt";
    string typed, line, back;
    int f, i, frames;
begin
    set_mode(720, 420);
    set_fps(60, 0);
    window_set_title("BGD3 - UTF-8");

    write(0, 20, 20, ALIGN_TOP_LEFT, "text:          " + text);
    write(0, 20, 50, ALIGN_TOP_LEFT, "len:           " + len(text) + "  (bytes)");
    write(0, 20, 70, ALIGN_TOP_LEFT, "utf8_len:      " + utf8_len(text) + "  (characters)");
    write(0, 20, 100, ALIGN_TOP_LEFT, "utf8_substr:   " + utf8_substr(text, 3, 8));
    write(0, 20, 120, ALIGN_TOP_LEFT, "utf8_find:     'café' is at " + utf8_find(text, "café"));
    write(0, 20, 140, ALIGN_TOP_LEFT, "utf8_ucase:    " + utf8_ucase(text));
    write(0, 20, 160, ALIGN_TOP_LEFT, "utf8_strrev:   " + utf8_strrev(text));

    // A file name with accents, written and read back
    f = fopen(name, O_WRITE);
    if (f)
        fputs(f, text);
        fclose(f);
        f = fopen(name, O_READ);
        back = fgets(f);
        fclose(f);
    end
    write(0, 20, 200, ALIGN_TOP_LEFT, "file:          " + name + (fexists(name) ? "  written" : "  could not be written"));
    write(0, 20, 220, ALIGN_TOP_LEFT, "read back:     " + back);

    write(0, 20, 270, ALIGN_TOP_LEFT, "One character at a time:");
    write_var(0, 20, 300, ALIGN_TOP_LEFT, typed);
    write(0, 360, 400, ALIGN_CENTER, "ESC to quit");

    while (!key(_ESC) && !joy_getbutton(0, JOY_BUTTON_START) && !wm_info.exit_status)
        // utf8_substr never cuts a character in two, as substr would
        i = (frames / 6) % (utf8_len(text) + 10);
        typed = utf8_substr(text, 0, i < utf8_len(text) ? i : utf8_len(text));
        frames++;
        frame;
    end
end
