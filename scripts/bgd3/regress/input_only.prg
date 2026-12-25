// What this checks: a .dcb built by BGD2 that imports mod_input but not mod_gfx starts and gets past `frame`.
// BGD3 loads libmod_gfx as a dependency of mod_input, so its hooks run on a program that declares none of the
// collision locals: they must not write over the process data. Degenerate on purpose: without set_mode (mod_gfx)
// there is no window, keyboard or graphics.
import "mod_input";
import "mod_misc";
process main()
begin
 say("before: " + id + " " + reserved.status);
 frame;
 say("after:  " + id + " " + reserved.status);
end
