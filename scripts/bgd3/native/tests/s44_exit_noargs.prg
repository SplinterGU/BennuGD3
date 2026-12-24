// EXIT() from a function and from a process: neither it nor its caller runs anything else
import "libmod_misc";

process main()
begin
    other();
    say("main: start");
    frame;
    say("main: before");
    say(leave());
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

function int leave()
begin
    say("leave");
    exit();
    say("leave: after (must not show)");
    return 1;
end
