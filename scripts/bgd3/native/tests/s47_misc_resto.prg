// misc functions no other test calls: same output in bgdi and native.
#pragma NO_DECODE_UTF8_STRINGS

import "libmod_misc";

process main()
private
    byte key[23]; byte iv[7]; byte msg[15]; byte enc[15]; byte dec[15];
    int c; int i; int ok; int l; int pointer p; int pointer q; string pointer sp; string s; int t0; int u0;
    double d; int fh;
begin
    say("distance " + distance(0.0, 0.0, 3.0, 4.0) + " " + fget_dist(1.0, 1.0, 4.0, 5.0));
    say("near_angle " + near_angle(0, 90000, 1000) + " " + near_angle(0, 500, 1000) + " " + near_angle(0, 270000, 1000));
    say("wrap " + wrap(11, 0, 10) + " " + wrap(-1, 0, 10) + " " + wrap(5, 0, 10));
    say("case " + toupper(97) + " " + tolower(65) + " " + toupper(49) + " latin1 " + toupper(241) + " " + tolower(209));

    s = "año ÑANDÚ, río";
    say("utf8 len " + utf8_len(s) + " asc " + utf8_asc("ñ") + " chr " + utf8_chr(241));
    say("utf8 case " + utf8_ucase(s) + " | " + utf8_lcase(s));
    say("utf8 find " + utf8_find(s, "o") + " " + utf8_find(s, "o", 3) + " " + utf8_rfind(s, "o") + " " + utf8_rfind(s, "o", 5));
    say("utf8 sub " + utf8_substr(s, 1, 3) + "|" + utf8_substr(s, 4));
    say("utf8 pad [" + utf8_lpad("ñ", 4) + "][" + utf8_rpad("ñ", 4) + "] rev " + utf8_strrev(s));
    say("utf8 tok " + utf8_strtok(s, " ,") + "|" + utf8_strtok("", " ,"));
    say("latin1 " + utf8_to_latin1(s) + " back " + latin1_to_utf8(utf8_to_latin1(s)));

    p = mem_alloc(16); say("mem " + (p != NULL)); p = mem_realloc(p, 64); say("realloc " + (p != NULL) + " free " + mem_free(p));
    q = mem_calloc(4, 8); say("calloc " + q[0] + " " + q[3]); mem_free(q);
    say("totals " + (mem_total() > 0) + " " + (memory_total() > 0) + " " + (mem_available() >= 0) + " " + (memory_free() >= 0));
    sp = string_newa(2); sp[0] = "a"; say("resizea " + string_resizea(&sp, 4)); sp[3] = "d"; say("array " + sp[0] + sp[3]); string_dela(&sp);

    l = list_create(); list_insertitem(l, 11); list_insertitem(l, 22);
    say("removeitem " + list_removeitem(l, 0) + " size " + list_size(l)); list_free(l);

    // encrypt and decrypt 2 blocks of 8 bytes, with a handle and in one call
    for (i = 0; i < 24; i++) key[i] = i * 7 + 1; end
    for (i = 0; i < 16; i++) msg[i] = 65 + i; end
    for (i = CRYPT_DES; i <= CRYPT_3DES; i++)
        c = crypt_new(i, &key);
        say("crypt " + i + " " + (c != NULL));
        say("enc " + crypt_encrypt(c, &msg, &enc, 2) + " " + enc[0] + " " + enc[7] + " " + enc[15]);
        say("dec " + crypt_decrypt(c, &enc, &dec, 2) + " " + dec[0] + " " + dec[15]);
        say("del " + crypt_del(c));
        say("enc2 " + crypt_encrypt(i, &key, &msg, &enc, 2) + " " + enc[0] + " " + enc[15]);
        say("dec2 " + crypt_decrypt(i, &key, &enc, &dec, 2) + " " + dec[0] + " " + dec[15]);
    end

    t0 = get_timer(); u0 = uptime(); say("timers " + (t0 >= 0) + " " + (u0 >= 0));
    fh = fopen("to_remove.tmp", O_WRITE); fclose(fh);
    say("rm " + rm("to_remove.tmp") + " again " + rm("to_remove.tmp"));
    say("fin");
end
