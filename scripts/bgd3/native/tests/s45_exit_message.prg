// EXIT(message) from a process called by MAIN: the message is written and nothing else runs
import "libmod_misc";

process main()
begin
    other();
    say("main: before");
    stopper();
    say("main: after (must not show)");
    frame;
    say("main: next frame (must not show)");
onexit:
    say("main: onexit (must not show)");
end

process other()
begin
    loop say("other frame"); frame; end
onexit:
    say("other: onexit (must not show)");
end

process stopper()
begin
    say("stopper");
    exit("bye");
    say("stopper: after (must not show)");
onexit:
    say("stopper: onexit (must not show)");
end
