// SORT/KSORT: floating point keys less than 1 apart and integer keys that do not fit a 32-bit difference
import "libmod_misc";

type rec
    string name;
    double score;
end

private
    double d[2] = 0.9, 0.5, 0.2;
    float f[2] = 0.9, 0.5, 0.2;
    int big[2] = 5000000000, 1, -5000000000;
    int32 i32[2] = 2000000000, -2000000000, 0;
    dword dw[2] = 4000000000, 1, 2000000000;
    rec r[2];
end

begin
    sort(d);   say("double " + d[0] + " " + d[1] + " " + d[2]);
    sort(f);   say("float " + f[0] + " " + f[1] + " " + f[2]);
    sort(big); say("int " + big[0] + " " + big[1] + " " + big[2]);
    sort(i32); say("int32 " + i32[0] + " " + i32[1] + " " + i32[2]);
    sort(dw);  say("dword " + dw[0] + " " + dw[1] + " " + dw[2]);
    r[0].name = "a"; r[0].score = 0.3; r[1].name = "b"; r[1].score = 0.1; r[2].name = "c"; r[2].score = 0.2;
    ksort(r, r[0].score);
    say("ksort " + r[0].name + r[1].name + r[2].name);
end
