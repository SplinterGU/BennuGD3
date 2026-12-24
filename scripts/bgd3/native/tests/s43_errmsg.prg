// ERROR_CODE() and ERROR_MESSAGE() are the same in the interpreter and in native C, without a trailing newline, for every runtime error
// a program can raise; and IGNORE goes on at the same statement
import "libmod_misc";
import "libmod_example";

local
    int lv = 3;
end

process main()
private int zero; int v = 100; byte b = 5; int gone = 12345; int i;
begin
    say("before any error: " + error_code() + " [" + error_message() + "]");
    on error goto show;
    v = 10 / zero;
    v = 10 % zero;
    v /= zero;
    v %= zero;
    b /= zero;
    v = gone.lv;
    gone.lv = 1;
    gone.lv += 1;
    example_fail(5);
    v = example_fail(7);
    say("unchanged " + v + " " + b);

    // the error is in the condition of a loop
    i = 2;
    while (10 / i > 0)
        i--;
        if (i < -2) break; end
    end
    say("after while " + i);
    return;

show:
    say(error_code() + " [" + error_message() + "]");
    ignore;
end
