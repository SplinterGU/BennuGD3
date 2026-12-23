// Parameters named as public or local variables, with and without default values
import "libmod_misc";

local
    int tag;
end

// main first: these calls are compiled before the definitions
process scalar(int v, float w, byte b)
public
    int v = 100;
    float w;
    byte b = 7;
end
begin
    say("scalar " + v + " " + w + " " + b);
    frame;
    say("scalar later " + v + " " + w + " " + b);
end

process untyped(f, d, s)
public
    float f;
    double d;
    string s;
end
begin
    say("untyped " + f + " " + d + " " + s);
    frame;
    say("untyped later " + s);
end

process defaults(a = 3, f = 2, s = "none", tag = 9, int plain = 4, string text = "t")
public
    int a;
    float f;
    string s;
end
private
    int other = 1;
end
begin
    say("defaults " + a + " " + f + " " + s + " " + tag + " " + plain + " " + text + " " + other);
    frame;
end

declare process proto(x, v = 5)
public
    float v;
end
end

process reader()
begin
    proto p;
    p = proto(1, 2.5);
    say("remote " + p.v);
    p = proto(1);
    say("remote " + p.v);
    proto(2, 1.5);
end

process proto(x, v)
public
    float v;
end
begin
    say("proto " + v + " " + x);
    frame;
    say("proto later " + v);
end

function twice(n)
public
    int n;
end
begin
    return n * 2;
end

process holder()
public
    scalar s;
end
begin
    frame;
end

process pointers(p, q, int * r)
public
    int * p;
    string * q;
    int * r;
end
begin
    say("pointers " + *p + " " + *q + " " + r[1]);
    *p = *p + 1;
end

process copy_string(string s)
public
    string s;
end
begin
    frame; frame;
    say("copy_string " + s);
    clone
        say("clone " + s);
        return;
    end
    frame;
    say("original " + s);
end

begin
    int n = 5;
    int list[3] = 1, 2, 3, 4;
    string t = "text";
    scalar a;
    a = scalar(1, 2.5, 3);
    say("read " + a.v + " " + a.w + " " + a.b);
    untyped(1.5, 2.25, "arg-" + n);
    defaults();
    frame;
    defaults(1, 4.5, "x" + n, 2, 3, "y");
    reader();
    say("twice " + twice(21));
    pointers(&n, &t, &list[0]);
    say("after " + n);
    copy_string("kept-" + n);
    for (int i = 0; i < 6; i++)
        t = "noise-" + i;       // reuses freed string slots
        frame;
    end
end
