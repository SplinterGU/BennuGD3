// sound functions no other test calls (dummy audio driver): same output in bgdi and native.
import "libmod_sound";
import "libmod_misc";

process main()
private
    string root; int snd; int mus; int ch;
begin
    root = getenv("BGD_ROOT");
    say("init " + soundsys_init());
    snd = sound_load(root + "/examples/12-sound/res/fx/doors-sfx-2.ogg");
    mus = music_load(root + "/examples/12-sound/res/songs/415511__vannipat__melody-loop-mix-128-bpm.ogg");
    say("load " + (snd != 0) + " " + (mus != 0));
    say("reserve " + reserve_channels(2) + " " + reserve_channels(0));
    say("master " + set_master_volume(100) + " " + set_master_volume(128));
    ch = sound_fade_in(snd, 0, 3, 50);       say("fade_in " + ch);
    say("fade_in expire " + sound_fade_in(snd, 0, 4, 50, 500));
    say("channel vol " + channel_set_volume(3, 64) + " " + channel_set_volume(3));
    say("expire " + channel_set_expire(3, 1000) + " " + channel_set_expire(3));
    say("panning " + set_panning(3, 100, 200) + " distance " + set_distance(3, 80));
    say("sound vol " + sound_set_volume(snd, 90) + " " + sound_set_volume(snd));
    music_play(mus, 0);
    say("music pos " + music_set_time_position(1.5));
    music_stop();
    sound_unload(snd); music_unload(mus);
    say("quit " + soundsys_quit());
    say("fin");
end
