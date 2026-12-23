// Connecting without freezing the game.
// NET_MODE_CLIENT_ASYNC returns at once; net_status() says when the connection is ready, and net_wait() with a timeout
// of 0 looks for the answer, so the screen keeps moving all the time.
// Run server_tcp first. Another address: client_async 192.168.1.10    Quit: ESC, the start button or closing the window.
import "libmod_gfx";
import "libmod_input";
import "libmod_misc";
import "libmod_net";

global
    string state, answer;
end

// Keeps turning while the connection is made: the game is not stopped
process spinner(x, y)
private
    int g;
begin
    g = map_new(64, 64, B_CLEAR);
    drawing_map(0, g);
    drawing_rgba(230, 200, 60, 255);
    draw_rectangle_filled(28, 0, 8, 28);
    drawing_map(0, 0);
    graph = g;
    loop
        angle -= 6000;
        frame;
    end
end

process main()
private
    int pointer server, watch;
    string host = "127.0.0.1";
    byte msg[4], reply[63];
    int status, i, n;
begin
    set_mode(640, 360);
    set_fps(60, 0);
    window_set_title("BGD3 - asynchronous connection");
    if (argc > 1) host = argv[1]; end

    write(0, 320, 30, ALIGN_CENTER, "Server: " + host + ", port 12345");
    write_var(0, 320, 260, ALIGN_CENTER, state);
    write_var(0, 320, 290, ALIGN_CENTER, answer);
    write(0, 320, 340, ALIGN_CENTER, "ESC to quit");
    spinner(320, 150);

    state = "Connecting...";
    server = (int pointer) net_open(NET_MODE_CLIENT_ASYNC, NET_PROTO_TCP, host, 12345);
    watch = (int pointer) list_create();

    if (server != NULL)
        while ((status = net_status(server)) == NET_CONNECTING && !key(_ESC) && !wm_info.exit_status)
            frame;
        end
    else
        status = NET_ERROR;
    end

    if (status == NET_CONNECTED)
        msg[0] = asc("p"); msg[1] = asc("i"); msg[2] = asc("n"); msg[3] = asc("g"); msg[4] = 0;
        net_send(server, &msg, 5);
        list_insertitem(watch, server);
        state = "Connected, waiting for the answer...";
    else
        state = "Could not connect: is server_tcp running?";
    end

    while (!key(_ESC) && !joy_getbutton(0, JOY_BUTTON_START) && !wm_info.exit_status)
        if (status == NET_CONNECTED && net_wait(watch, 0, NULL) > 0)     // 0: never waits
            n = net_recv(server, &reply, 63);
            if (n > 0)
                from i = 0 to n - 1;
                    if (reply[i]) answer += chr(reply[i]); end
                end
                state = "Answer received:";
            else
                state = "The server closed the connection";
                status = NET_ERROR;
            end
        end
        frame;
    end

    if (server != NULL) net_close(server); end
    list_free(watch);
    let_me_alone();
end
