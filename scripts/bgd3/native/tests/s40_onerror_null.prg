// Every kind of access through a null pointer with ONERROR / ON ERROR: read, write, compound assignment, ++/--, p[n], p.field, strings,
// fixed strings, struct and array copies. The handler prints the code and the message and goes on with IGNORE.
import "libmod_misc";

type node
    int v;
    int w;
    char name[10];
    int list[3];
    byte b;
    double d;
end

global
    int pointer nowhere;
    string pointer nostring;
    double pointer nodouble;
    byte pointer nobyte;
    node pointer nonode;
    node copy;
    int list[3];
end

process main()
private int v = 7; int i; string s = "abc";
begin
    on error goto show;
    say("read");            v = *nowhere;
    say("write");           *nowhere = 3;
    say("index read");      v = nowhere[5];
    say("index write");     nowhere[5] = 1;
    say("field read");      v = nonode.w;
    say("field write");     nonode.w = 2;
    say("add");             *nowhere += 2;
    say("sub");             *nowhere -= 2;
    say("mul");             *nowhere *= 2;
    say("div");             v = 2; *nowhere /= v;
    say("mod");             *nowhere %= v;
    say("or");              *nowhere |= 1;
    say("xor");             *nowhere ^= 1;
    say("and");             *nowhere &= 1;
    say("shl");             *nowhere <<= 1;
    say("shr");             *nowhere >>= 1;
    say("post inc");        v = (*nowhere)++;
    say("post dec");        v = (*nowhere)--;
    say("pre inc");         v = ++(*nowhere);
    say("pre dec");         v = --(*nowhere);
    say("field inc");       nonode.v++;
    say("byte");            *nobyte = 1;
    say("double write");    *nodouble = 1.5;
    say("double add");      *nodouble += 1.5;
    say("double inc");      (*nodouble)++;
    say("double read");     v = nonode.d;
    say("string read");     s = *nostring;
    say("string write");    *nostring = "x";
    say("string append");   *nostring += "x";
    say("fixed read");      s = nonode.name;
    say("fixed write");     nonode.name = "x";
    say("fixed append");    nonode.name += "x";
    say("fixed char");      v = nonode.name[1];
    say("struct from");     copy = *nonode;
    say("struct to");       *nonode = copy;
    say("array from");      list = nonode.list;
    say("array to");        nonode.list = list;
    say("unchanged " + v + " " + s);

    // several times in the same process, with FRAME in between
    for (i = 0; i < 20; i++)
        v = *nowhere;
        frame;
    end
    say("after loop " + v);

    // condition of a loop, evaluated again after some turns: IGNORE goes into the body, as with any other error
    i = 0;
    nowhere = &v;
    while (*nowhere == 7)
        i++;
        if (i == 3) nowhere = null; end
        if (i == 5) break; end
    end
    say("after while " + i);
    nowhere = null;

    terminated();
    frame;
    labeled();
    frame;
    say("end");
    return;

show:
    say("  " + error_code() + " " + (error_code() == ERR_NULL_POINTER) + " [" + error_message() + "]");
    ignore;
end

process terminated()
begin
    on error terminate;
    say("terminated: start");
    say("value " + *nowhere);
    say("not reached");
onexit:
    say("terminated: onexit");
end

process labeled()
private int v;
begin
    say("labeled: start");
    v = child();
    say("labeled: child returned");
    v = *nowhere;
    say("not reached");
onerror:
    say("labeled: [" + error_message() + "]");
end

function int child()
private int v = 1;
begin
    on error ignore;
    v = *nowhere;
    return v;
end
