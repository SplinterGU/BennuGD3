// A process stops at once, as in the interpreter, when it is killed by itself or by something it calls, and after EXIT:
// nothing after that runs, and EXIT does not run any ONEXIT.
import "libmod_misc";
global int n; end

process main()
private int i;
begin
    keeper();
    frame;
    selfkill(); frame;
    bytype(); frame;
    killedbychild(); frame;
    killedbyfunction(); frame;
    killedwaiting(); frame; frame; frame;
    say("main: before exit");
    i = leave();
    say("main: after exit (must not show)");
onexit:
    say("main: onexit (must not show)");
end

process keeper()
begin
    loop say("keeper frame " + n); n++; frame; end
onexit:
    say("keeper: onexit (must not show)");
end

process selfkill()
begin
    say("selfkill: start");
    signal(id, s_kill);
    say("selfkill: after (must not show)");
onexit:
    say("selfkill: onexit");
end

process bytype()
begin
    say("bytype: start");
    signal(type bytype, s_kill);
    say("bytype: after (must not show)");
onexit:
    say("bytype: onexit");
end

process killedbychild()
private string s = "text"; int v;
begin
    say("killedbychild: start");
    v = 1 + killer();
    say("killedbychild: after (must not show) " + s + v);
onexit:
    say("killedbychild: onexit");
end

process killer()
begin
    signal(father, s_kill);
    say("killer: after");
    frame;
    say("killer: second frame");
onexit:
    say("killer: onexit");
end

process killedbyfunction()
private int v;
begin
    say("killedbyfunction: start");
    v = fkill();
    say("killedbyfunction: after (must not show) " + v);
onexit:
    say("killedbyfunction: onexit");
end

function int fkill()
begin
    signal(father, s_kill);
    say("fkill: after");
    return 1;
onexit:
    say("fkill: onexit");
end

process killedwaiting()
private int v;
begin
    say("killedwaiting: start");
    v = fwait();
    say("killedwaiting: after (must not show) " + v);
onexit:
    say("killedwaiting: onexit");
end

function int fwait()
begin
    signal(father, s_kill);
    say("fwait: killed father");
    frame;
    say("fwait: resumed");
    return 1;
end

function int leave()
begin
    say("leave: exit");
    exit("bye", 0);
    say("leave: after exit (must not show)");
    return 1;
onexit:
    say("leave: onexit (must not show)");
end
