import "libmod_misc";

// a conversion applies after '.', '[]', '++' and '--', as in C
type t_one
    float a;
    float v[1];
end

private
    t_one one;
    t_one s[1];
    t_one pointer p;
    int pointer vp;
    float fa[1];

begin
    p = &one;
    vp = (int pointer) &one;
    one.a = 3.5;
    one.v[0] = 6.5;
    s[0].a = 4.5;
    s[0].v[0] = 7.5;
    fa[0] = 2.5;
    say((int) one.a);
    say((int) one.v[0]);
    say((int) s[0].a);
    say((int) s[0].v[0]);
    say((int) p.a);
    say((string) one.a);
    say(((t_one pointer) vp).a);
    say((int) (one.a));
    say((int) fa[0] + 0.5);
    say((int) -one.a);
    say((int) fa[0]++);
    say(fa[0]);
end
