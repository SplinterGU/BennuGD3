// A page from the web, without freezing the screen: everything the server sends (headers and HTML) and an online clock.
// The clock takes the time from the "Date" header of the answer (UTC). Plain HTTP only: there is no HTTPS.
// The fonts draw UTF-8 (the Latin-1 characters; the others as '?').
// Up and down: scroll.  R: ask again.  Quit: ESC, the start button or closing the window.
import "libmod_gfx";
import "libmod_input";
import "libmod_misc";
import "libmod_net";

#define HOST "example.com"
#define ROWS 22           // lines on screen
#define COLUMNS 76        // characters per line

global
    string state, clock_text;
    string page[399];                        // the answer, cut into lines of the width of the screen
    int lines;
    int base_seconds = -1, base_timer;      // time given by the server, and when it arrived
end

// Adds one line of the answer, in pieces of COLUMNS characters. utf8_substr never cuts a character in two.
function add_line(string text)
private
    int cut;
begin
    repeat
        cut = utf8_len(text);
        if (cut > COLUMNS)
            cut = utf8_rfind(utf8_substr(text, 0, COLUMNS), " ", 0);    // at a space, if there is one
            if (cut < COLUMNS / 2) cut = COLUMNS; end
        end
        if (lines < 400) page[lines++] = utf8_substr(text, 0, cut); end
        text = utf8_substr(text, cut, utf8_len(text) - cut);
    until (text == "");
end

// Downloads the page, a little on each frame
process download()
private
    int pointer server, watch;
    byte buf[511];
    string request, reply, date, crlf;
    int i, n, status, frames;
begin
    state = "Connecting to " + HOST + "...";
    server = (int pointer) net_open(NET_MODE_CLIENT_ASYNC, NET_PROTO_TCP, HOST, 80);
    if (server == NULL) state = "No network"; return; end

    while ((status = net_status(server)) == NET_CONNECTING && frames++ < 600) frame; end
    if (status != NET_CONNECTED) state = "Could not connect to " + HOST; net_close(server); return; end

    crlf = chr(13) + chr(10);
    request = "GET / HTTP/1.0" + crlf + "Host: " + HOST + crlf + crlf;
    from i = 0 to len(request) - 1; buf[i] = asc(substr(request, i, 1)); end
    net_send(server, &buf, len(request));

    state = "Waiting for the page...";
    watch = (int pointer) list_create();
    list_insertitem(watch, server);
    frames = 0;
    while (frames++ < 600)
        if (net_wait(watch, 0, NULL) > 0)
            n = net_recv(server, &buf, 512);
            if (n <= 0) break; end                  // the server closes when it has sent everything
            from i = 0 to n - 1; reply += chr(buf[i]); end
        end
        frame;
    end
    list_free(watch);
    net_close(server);

    i = find(lcase(reply), "date: ");               // "Date: Wed, 23 Dec 2026 03:12:00 GMT"
    date = (i < 0 ? "" : substr(reply, i + 6, 25));
    if (len(date) == 25)
        base_seconds = atoi(substr(date, 17, 2)) * 3600 + atoi(substr(date, 20, 2)) * 60 + atoi(substr(date, 23, 2));
        base_timer = get_timer();
    end

    while (reply != "")
        i = find(reply, chr(10));
        if (i < 0) i = len(reply); end
        add_line(trim(substr(reply, 0, i)));
        reply = substr(reply, i + 1);
    end
    state = (lines ? HOST + " says:" : "No answer");
end

function hand(double a, int length, int wide)
private
    int i;
begin
    from i = -wide to wide;
        draw_line(150 + i, 150, 150 + i + get_distx(a, length), 150 + get_disty(a, length));
        draw_line(150, 150 + i, 150 + get_distx(a, length), 150 + i + get_disty(a, length));
    end
end

process clock_face(x, y)
private
    int g, i, t, h, m, s;
begin
    g = map_new(301, 301, B_CLEAR);
    graph = g;
    loop
        size = 75;
        map_clear(0, g);
        drawing_map(0, g);
        drawing_rgba(35, 45, 70, 255);
        draw_circle_filled(150, 150, 148);
        drawing_rgba(230, 230, 240, 255);
        draw_circle(150, 150, 148);
        from i = 0 to 59;
            t = (i % 5) ? 140 : 128;                // longer marks for the hours
            draw_line(150 + get_distx(i * 6000, t), 150 + get_disty(i * 6000, t), 150 + get_distx(i * 6000, 146), 150 + get_disty(i * 6000, 146));
        end
        if (base_seconds >= 0)
            t = (base_seconds + (get_timer() - base_timer) / 1000) % 86400;
            h = t / 3600; m = t / 60 % 60; s = t % 60;
            drawing_rgba(255, 255, 255, 255);
            hand(90000 - (h % 12) * 30000 - m * 500, 70, 2);
            hand(90000 - m * 6000 - s * 100, 110, 1);
            drawing_rgba(230, 90, 70, 255);
            hand(90000 - s * 6000, 128, 0);
            clock_text = (h < 10 ? "0" : "") + h + ":" + (m < 10 ? "0" : "") + m + ":" + (s < 10 ? "0" : "") + s + " UTC";
        end
        drawing_rgba(230, 200, 60, 255);
        draw_circle_filled(150, 150, 6);
        drawing_map(0, 0);
        frame;
    end
end

process main()
private
    string shown[ROWS - 1];
    int i, first, was_r;
begin
    set_mode(960, 540);
    set_fps(60, 0);
    window_set_title("BGD3 - a page from the web");

    clock_face(130, 160);
    write_var(0, 130, 300, ALIGN_CENTER, clock_text);
    write_var(0, 290, 20, ALIGN_TOP_LEFT, state);
    from i = 0 to ROWS - 1; write_var(0, 290, 60 + i * 20, ALIGN_TOP_LEFT, shown[i]); end
    write(0, 480, 520, ALIGN_CENTER, "UP / DOWN: scroll    R: ask again    ESC: quit");
    download();

    while (!key(_ESC) && !joy_getbutton(0, JOY_BUTTON_START) && !wm_info.exit_status)
        if (key(_R) && !was_r && !exists(type download)) lines = 0; first = 0; download(); end
        was_r = key(_R);
        if ((key(_DOWN) || joy_getbutton(0, JOY_BUTTON_DPAD_DOWN)) && first < lines - ROWS) first++; end
        if ((key(_UP) || joy_getbutton(0, JOY_BUTTON_DPAD_UP)) && first > 0) first--; end
        from i = 0 to ROWS - 1; shown[i] = (first + i < lines ? page[first + i] : ""); end
        frame;
    end
    write_delete(0);        // the texts read private strings of this process: remove them before it ends
    let_me_alone();
end
