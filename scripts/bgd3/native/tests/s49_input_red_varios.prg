// input without a joystick, net status, the example module, trace and purchases without a store.
import "libmod_gfx";
import "libmod_input";
import "libmod_misc";
import "libmod_net";
import "libmod_debug";
import "libmod_example";
import "libmod_iap";

process main()
private
    float ax; float ay; float az; int dx; int dy;
begin
    set_mode(320, 240);
    frame;
    say("keys " + key(_a) + " " + keydown(_a) + " " + key_down(_a) + " " + key_up(_a));
    say("relative " + mouse_set_relative(1) + " " + mouse_set_relative(0));
    say("motion " + mouse_get_motion(&dx, &dy) + " " + dx + " " + dy);
    say("joys " + joy_numjoysticks() + " select " + select_joy(0));
    say("joy " + joy_getaxis(0) + " " + joy_getaxis(0, 0) + " " + joy_getbutton(0) + " " + joy_getbutton(0, 0));
    say("joy old " + get_joy_button(0) + " " + get_joy_button(0, 0) + " " + get_joy_position(0) + " " + get_joy_position(0, 0));
    say("ball " + joy_getball(0, &dx, &dy) + " " + joy_getball(0, 0, &dx, &dy));
    say("sensors " + joy_getaccel(&ax, &ay, &az) + " " + joy_getaccel(0, &ax, &ay, &az) + " " + joy_getgyro(&ax, &ay, &az) + " " + joy_getgyro(0, &ax, &ay, &az));
    say("net_status " + net_status(NULL));
    say("example " + example_add(2, 3) + " " + example_bump(5) + " " + example_bump(5));
    say("trace " + trace(0));
    say("iap [" + iap_get_price("x") + "][" + iap_get_last_purchase_sku() + "][" + iap_get_last_purchase_token() + "]");
    say("fin");
end
