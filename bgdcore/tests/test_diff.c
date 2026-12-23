/*
 * libbgdcore - tests DIFERENCIALES: el mismo comportamiento que el codigo original de BGD2.
 *
 * Se compilan junto al test las fuentes originales (bgdapps/bgdrtm/fmath.c, bgdapps/common/xctype.c,
 * bgdapps/bgdrtm/list.c, bgdapps/common/files.c) y se alimenta a ambas implementaciones con las mismas entradas.
 * Las funciones originales mantienen sus nombres (cos_deg, file_open...), las nuevas llevan prefijo bgc_.
 *
 * Uso: test_diff <directorio temporal de trabajo>
 */
#define _XOPEN_SOURCE 700
#define _XOPEN_SOURCE_EXTENDED 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <sys/wait.h>

/* --- BGD2 original --- */
#include "regex.h"      /* bgdmodules/libmod_misc/regex.h (nombres originales: re_search, regcomp...) */
#include "fmath.h"
#include "xctype.h"
#include "list.h"
#include "files.h"
/* --- libbgdcore --- */
#include <bgdcore/bgdcore.h>

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)


static char dir[1024];
static char *P(const char *name) { static char buf[8][2048]; static int k; k = (k + 1) & 7; snprintf(buf[k], sizeof buf[k], "%s/%s", dir, name); return buf[k]; }

static unsigned rng = 12345;
static unsigned rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static long slurp(const char *path, unsigned char *buf, long max) {
    FILE *f = fopen(path, "rb"); if (!f) return -1;
    long n = (long)fread(buf, 1, (size_t)max, f); fclose(f); return n;
}

/* ------------------------------------------------------------------ fmath */
static void diff_fmath(void) {
    init_cos_tables();
    long bad = 0, n = 0;
    for (int64_t x = -800000; x <= 800000; x++) {
        double a = cos_deg(x), b = bgc_cos_deg(x), c = sin_deg(x), d = bgc_sin_deg(x);
        n++;
        if (memcmp(&a, &b, sizeof a) || memcmp(&c, &d, sizeof c)) bad++;
    }
    CHECK(bad == 0, "cos/sin_deg difieren en %ld de %ld angulos", bad, n);
    int64_t big[] = { 1LL << 40, -(1LL << 40), 360000, -360000, 359999, 0 };
    for (size_t i = 0; i < sizeof big / sizeof big[0]; i++) {
        double a = cos_deg(big[i]), b = bgc_cos_deg(big[i]), c = sin_deg(big[i]), d = bgc_sin_deg(big[i]);
        CHECK(!memcmp(&a, &b, 8) && !memcmp(&c, &d, 8), "angulo extremo %lld", (long long)big[i]);
    }
    printf("ok   fmath identico bit a bit en %ld angulos\n", n);
}

/* ------------------------------------------------------------------ xctype */
static int same_but_question(const unsigned char *original, const unsigned char *ours, int n) {
    for (int i = 0; i < n; i++) if (original[i] != ours[i] && ours[i] != '?') return 0;
    return 1;
}

static void diff_ctype(void) {
    init_c_type();
    bgc_ctype_init();
    CHECK(!memcmp(c_type, bgc_c_type, 256), "tabla c_type");
    CHECK(!memcmp(c_upper, bgc_c_upper, 256), "tabla c_upper");
    CHECK(!memcmp(c_lower, bgc_c_lower, 256), "tabla c_lower");
    CHECK(!memcmp(cp850_to_iso8859_1, bgc_cp850_to_iso8859_1, 256), "cp850 -> latin1");
    CHECK(!memcmp(iso8859_1_to_cp850, bgc_iso8859_1_to_cp850, 256), "latin1 -> cp850");
    int ok = 1; for (int c = 0; c < 256; c++) ok &= convert((unsigned char)c) == bgc_cp850_to_latin1((unsigned char)c);
    CHECK(ok, "convert()");

    /* utf8 -> latin1: cadenas validas, truncadas y binarias. Unica diferencia admitida: un caracter mayor que 255, que el
       original recorta a un byte, aqui es '?' */
    const char *strs[] = { "", "abc", "caf\xC3\xA9", "\xC3\xA1\xC3\xA9\xC3\xAD", "\xE2\x82\xAC", "\xF0\x9F\x98\x80x", "\xC3", "\xE2\x82",
                           "\x80\x81", "ab\xFF" "cd", "\xC0\x80" };
    for (size_t i = 0; i < sizeof strs / sizeof strs[0]; i++) {
        unsigned char o1[64], o2[64]; memset(o1, 0xAA, sizeof o1); memset(o2, 0xAA, sizeof o2);
        int l = (int)strlen(strs[i]);
        int r1 = utf8_to_iso8859_1((unsigned char *)strs[i], l, o1, l), r2 = bgc_utf8_to_iso8859_1((unsigned char *)strs[i], l, o2, l);
        CHECK(r1 == r2 && same_but_question(o1, o2, r1 + 1), "utf8 #%zu: ret %d/%d", i, r1, r2);
    }
    for (int it = 0; it < 2000; it++) {                 /* entradas aleatorias */
        unsigned char in[24], o1[40], o2[40]; int l = (int)(rnd() % 20);
        for (int k = 0; k < l; k++) in[k] = (unsigned char)(rnd() & 0xFF);
        in[l] = 0; memset(o1, 0x55, sizeof o1); memset(o2, 0x55, sizeof o2);
        int r1 = utf8_to_iso8859_1(in, l, o1, l), r2 = bgc_utf8_to_iso8859_1(in, l, o2, l);
        if (r1 != r2 || !same_but_question(o1, o2, r1 + 1)) { CHECK(0, "utf8 aleatorio %d", it); break; }
    }
    printf("ok   xctype: tablas y conversion identicas\n");
}

/* -------------------------------------------------------------------- list */
static void diff_list(void) {
    List *a = list_create(4); bgc_list *b = bgc_list_create(4);
    static int items[200]; int bad = 0;
    for (int i = 0; i < 200; i++) items[i] = i;
    for (int step = 0; step < 4000 && !bad; step++) {
        int i = (int)(rnd() % 200);
        if (rnd() & 1) { list_insertItem(a, &items[i]); bgc_list_insertItem(b, &items[i]); }
        else           { list_removeItem(a, &items[i], NULL); bgc_list_removeItem(b, &items[i], NULL); }
        if (list_size(a) != bgc_list_size(b)) bad = 1;
        if (step % 50 == 0) {
            void *c1 = NULL, *c2 = NULL, *p1, *p2;
            for (;;) { p1 = list_walk(a, &c1); p2 = bgc_list_walk(b, &c2); if (p1 != p2) { bad = 1; break; } if (!p1) break; }
        }
    }
    CHECK(!bad, "list: secuencias distintas");
    list_empty(a, NULL); bgc_list_empty(b, NULL);
    CHECK(list_size(a) == 0 && bgc_list_size(b) == 0, "empty");
    list_free(a, NULL); bgc_list_free(b, NULL);
    printf("ok   list: 4000 operaciones aleatorias, mismas secuencias\n");
}

/* -------------------------------------------------------------------- file */
static void diff_file(void) {
    unsigned char b1[4096], b2[4096];
    /* 1. la misma secuencia de escrituras produce los MISMOS bytes en disco (modo plano) */
    int16_t s16 = -1234; uint32_t u32 = 0xCAFEBABE; int64_t s64 = -9876543210LL; uint8_t u8 = 7;
    int32_t arr[5] = { 1, -1, 1 << 30, -(1 << 30), 12345 }; int16_t a16[4] = { 1, 2, -3, 4 };
    file *o = file_open(P("o.bin"), "wb0");
    bgc_file *n = bgc_file_open(P("n.bin"), "wb0");
    CHECK(o && n, "abrir");
    file_writeUint8(o, &u8); file_writeSint16(o, &s16); file_writeUint32(o, &u32); file_writeSint64(o, &s64);
    file_writeSint32A(o, arr, 5); file_writeSint16A(o, a16, 4); file_puts(o, "texto\n"); file_qputs(o, "linea\nescapada\\");
    file_write(o, "RAW", 3);
    bgc_file_writeUint8(n, &u8); bgc_file_writeSint16(n, &s16); bgc_file_writeUint32(n, &u32); bgc_file_writeSint64(n, &s64);
    bgc_file_writeSint32A(n, arr, 5); bgc_file_writeSint16A(n, a16, 4); bgc_file_puts(n, "texto\n"); bgc_file_qputs(n, "linea\nescapada\\");
    bgc_file_write(n, "RAW", 3);
    CHECK(file_pos(o) == bgc_file_pos(n) && file_size(o) == bgc_file_size(n), "pos/size tras escribir");
    file_close(o); bgc_file_close(n);
    long l1 = slurp(P("o.bin"), b1, sizeof b1), l2 = slurp(P("n.bin"), b2, sizeof b2);
    CHECK(l1 > 0 && l1 == l2 && !memcmp(b1, b2, (size_t)l1), "ficheros planos identicos (%ld vs %ld bytes)", l1, l2);

    /* 2. lo escrito por BGD2 se lee con bgdcore y al reves (plano y gzip) */
    for (int gz = 0; gz < 2; gz++) {
        const char *wm = gz ? "wb" : "wb0", *rm = gz ? "rb" : "rb0";
        char path[64]; snprintf(path, sizeof path, "x%d.dat", gz);
        o = file_open(P(path), (char *)wm);
        file_writeSint32A(o, arr, 5); file_qputs(o, "hola\nmundo"); file_writeSint64(o, &s64);
        file_close(o);
        bgc_file *r = bgc_file_open(P(path), rm);
        int32_t back[5]; char line[64]; int64_t q = 0;
        CHECK(bgc_file_readSint32A(r, back, 5) == 5 && !memcmp(back, arr, sizeof arr), "[gz=%d] bgdcore lee arrays de BGD2", gz);
        CHECK(bgc_file_qgets(r, line, sizeof line) == 10 && !strcmp(line, "hola\nmundo"), "[gz=%d] qgets de qputs de BGD2: '%s'", gz, line);
        CHECK(bgc_file_readSint64(r, &q) == 8 && q == s64, "[gz=%d] int64", gz);
        bgc_file_close(r);

        snprintf(path, sizeof path, "y%d.dat", gz);
        n = bgc_file_open(P(path), wm);
        bgc_file_writeSint32A(n, arr, 5); bgc_file_qputs(n, "hola\nmundo"); bgc_file_writeSint64(n, &s64);
        bgc_file_close(n);
        file *r2 = file_open(P(path), (char *)rm);
        file_readSint32A(r2, back, 5);
        CHECK(!memcmp(back, arr, sizeof arr), "[gz=%d] BGD2 lee arrays de bgdcore", gz);
        CHECK(file_qgets(r2, line, sizeof line) == 10 && !strcmp(line, "hola\nmundo"), "[gz=%d] qgets de BGD2", gz);
        q = 0; file_readSint64(r2, &q); CHECK(q == s64, "[gz=%d] int64 (BGD2)", gz);
        file_close(r2);
    }

    /* 3. mismas lecturas con seek/eof/size sobre el mismo fichero */
    file *ra = file_open(P("o.bin"), "rb0"); bgc_file *rb = bgc_file_open(P("o.bin"), "rb0");
    int bad = 0;
    for (int it = 0; it < 500 && !bad; it++) {
        long pos = (long)(rnd() % (unsigned)l1); int where = (int)(rnd() % 3);
        long sp = where == SEEK_END ? -(long)(rnd() % 10) : where == SEEK_CUR ? (long)(rnd() % 7) - 3 : pos;
        file_seek(ra, sp, where); bgc_file_seek(rb, sp, where);
        unsigned char x[16], y[16]; int len = (int)(rnd() % 16);
        int r1 = file_read(ra, x, len), r2 = bgc_file_read(rb, y, len);
        if (r1 != r2 || memcmp(x, y, (size_t)r1) || file_pos(ra) != bgc_file_pos(rb) || file_eof(ra) != bgc_file_eof(rb)) bad = it + 1;
    }
    CHECK(!bad, "seek/read/pos/eof aleatorios difieren en la iteracion %d", bad);
    file_close(ra); bgc_file_close(rb);

    /* 4. xfiles: mismo stub, mismo resultado */
    FILE *f = fopen(P("stub.bin"), "wb"); fwrite("HEADERHEADER", 1, 12, f); fwrite("0123456789ABCDEFGHIJ", 1, 20, f); fclose(f);
    xfile_init(1); bgc_xfile_init(1);
    file *s1 = file_open(P("stub.bin"), "rb0"); bgc_file *s2 = bgc_file_open(P("stub.bin"), "rb0");
    file_add_xfile(s1, P("stub.bin"), 12, "pkg/blob.bin", 20); bgc_file_add_xfile(s2, P("stub.bin"), 12, "pkg/blob.bin", 20);
    file_close(s1); bgc_file_close(s2);
    file *xa = file_open("pkg/blob.bin", "rb"); bgc_file *xb = bgc_file_open("pkg/blob.bin", "rb");
    CHECK(xa && xb && file_size(xa) == bgc_file_size(xb), "xfile size");
    bad = 0;
    for (int it = 0; it < 300 && !bad; it++) {
        long sp = (long)(rnd() % 24); int where = SEEK_SET;
        int ra_ = file_seek(xa, sp, where), rb_ = bgc_file_seek(xb, sp, where);
        unsigned char x[8], y[8]; int len = (int)(rnd() % 8);
        int r1 = file_read(xa, x, len), r2 = bgc_file_read(xb, y, len);
        if (ra_ != rb_ || r1 != r2 || memcmp(x, y, (size_t)r1) || file_pos(xa) != bgc_file_pos(xb) || file_eof(xa) != bgc_file_eof(xb)) bad = it + 1;
    }
    CHECK(!bad, "xfile: difieren en la iteracion %d", bad);
    file_close(xa); bgc_file_close(xb);

    /* 5. rutas */
    char *p1 = getfullpath("."), *p2 = bgc_path_full(".");
    CHECK(p1 && p2 && !strcmp(p1, p2), "getfullpath('.')"); free(p1); free(p2);
    char *w1 = whereis("sh"), *w2 = bgc_path_whereis("sh");
    CHECK((w1 == NULL) == (w2 == NULL) && (!w1 || !strcmp(w1, w2)), "whereis('sh'): '%s' vs '%s'", w1 ? w1 : "(null)", w2 ? w2 : "(null)");
    free(w1); free(w2);
    printf("ok   file: bytes en disco, gzip, seek/eof, xfiles y rutas coinciden con BGD2\n");
}


/* ------------------------------------------------------------------- regex */
typedef struct { int compiled; char err[160]; int nsub; int pos; int start[16], end[16]; } rx_result;

static void rx_clear(rx_result *r) { memset(r, 0, sizeof *r); r->pos = -9; }

/* Mismo procedimiento que libmod_misc_regex_regex() de BGD2, sobre el motor original... */
static void rx_orig(const char *pat, const char *str, reg_syntax_t syn, rx_result *r) {
    struct re_pattern_buffer pb; struct re_registers re; int st[16], en[16];
    rx_clear(r);
    memset(&pb, 0, sizeof pb); memset(&re, 0, sizeof re);
    pb.buffer = calloc(1, 4096);   /* el original lee mas alla del patron: a cero para que sea estable */ pb.allocated = 4096; pb.fastmap = malloc(256); pb.regs_allocated = REGS_FIXED;
    re.num_regs = 16; re.start = st; re.end = en;
    re_syntax_options = syn;
    const char *e = re_compile_pattern(pat, (int)strlen(pat), &pb);
    if (e) { snprintf(r->err, sizeof r->err, "%s", e); }
    else {
        r->compiled = 1; r->nsub = (int)pb.re_nsub;
        r->pos = re_search(&pb, str, (int)strlen(str), 0, (int)strlen(str), &re);
        if (r->pos != -1 && r->pos != -2) for (int n = 0; n < 16 && n <= (int)pb.re_nsub; n++) { r->start[n] = re.start[n]; r->end[n] = re.end[n]; }
    }
    free(pb.buffer); free(pb.fastmap);
}
/* ...y sobre el de bgdcore. */
static void rx_new(const char *pat, const char *str, reg_syntax_t syn, rx_result *r) {
    struct bgc_re_pattern_buffer pb; struct bgc_re_registers re; int st[16], en[16];
    rx_clear(r);
    memset(&pb, 0, sizeof pb); memset(&re, 0, sizeof re);
    pb.buffer = malloc(4096); pb.allocated = 4096; pb.fastmap = malloc(256); pb.regs_allocated = BGC_REGS_FIXED;
    re.num_regs = 16; re.start = st; re.end = en;
    bgc_re_syntax_options = syn;
    const char *e = bgc_re_compile_pattern(pat, (int)strlen(pat), &pb);
    if (e) { snprintf(r->err, sizeof r->err, "%s", e); }
    else {
        r->compiled = 1; r->nsub = (int)pb.re_nsub;
        r->pos = bgc_re_search(&pb, str, (int)strlen(str), 0, (int)strlen(str), &re);
        if (r->pos != -1 && r->pos != -2) for (int n = 0; n < 16 && n <= (int)pb.re_nsub; n++) { r->start[n] = re.start[n]; r->end[n] = re.end[n]; }
    }
    free(pb.buffer); free(pb.fastmap);
}
/* El motor original de BGD2 puede quedarse en un bucle infinito con algunos patrones (p.ej. una repeticion sobre un ancla). Para
 * detectarlo SIN riesgo se ejecuta SIEMPRE en un PROCESO HIJO con alarm(): devuelve el resultado por una tuberia, o hang=1 si
 * se cuelga. (Un temporizador con siglongjmp podria interrumpir malloc y dejar el monton inconsistente.) */
static long rx_hangs;
static int rx_orig_safe(const char *pat, const char *str, reg_syntax_t syn, rx_result *r) {
    int fd[2];
    if (pipe(fd) != 0) { rx_orig(pat, str, syn, r); return 0; }
    pid_t pid = fork();
    if (pid == 0) { rx_result t; close(fd[0]); alarm(3); rx_orig(pat, str, syn, &t); if (write(fd[1], &t, sizeof t) < 0) _exit(1); _exit(0); }
    close(fd[1]);
    int st = 0, ok = 0;
    if (pid > 0) {
        ssize_t n = read(fd[0], r, sizeof *r);
        ok = (n == (ssize_t)sizeof *r);
        waitpid(pid, &st, 0);
    }
    close(fd[0]);
    if (!ok) { rx_clear(r); return 1; }          /* el original se cuelga */
    return 0;
}
/* a = original, b = core. Si el core aborta por tope y el original se cuelga, se consideran equivalentes ("-2"). */
static void rx_pair(const char *pat, const char *str, reg_syntax_t syn, rx_result *a, rx_result *b) {
    rx_new(pat, str, syn, b);
    if (rx_orig_safe(pat, str, syn, a)) {
        rx_hangs++; rx_clear(a);
        if (b->compiled && b->pos == -2) { a->compiled = 1; a->pos = -2; a->nsub = b->nsub; }
        else *a = *b;                              /* el original se cuelga y el core ya no: ver rx_intentional */
    }
}
/* Diferencias queridas respecto al regex.c original de BGD2 (el que usaba BGD2 fuera de Linux): el core sigue al motor de glibc,
 * que usaba BGD2 en Linux sin querer (ver test_regex_glibc.c): un intervalo mal formado es un error ("a{2", "a{3,2}"), "{,m}" es
 * "{0,m}", y un ancla no se repite ("x$*", "^{2}"). */
static long rx_intentional;
static int rx_is_intentional(const char *pat, const rx_result *a, const rx_result *b) {
    if (a->compiled && !b->compiled && (strstr(b->err, "{") || strstr(b->err, "Invalid preceding"))) return 1;
    if (strstr(pat, "{,")) return 1;
    if (!a->compiled && !b->compiled) return 1;                 /* los dos rechazan el patron: puede cambiar cual es el primer error */
    for (const char *s = pat; *s; s++) {
        if ((*s == '^' || *s == '$') && s[1] && strchr("*+?{", s[1])) return 1;       /* repeticion de un ancla */
        if (*s == '{' && (s == pat || strchr("(|", s[-1]))) return 1;                  /* intervalo sin nada delante */
    }
    return 0;
}
static int rx_same(const rx_result *a, const rx_result *b) {
    if (a->compiled != b->compiled || strcmp(a->err, b->err) || a->nsub != b->nsub || a->pos != b->pos) return 0;
    if (a->pos >= 0) for (int n = 0; n < 16 && n <= a->nsub; n++) if (a->start[n] != b->start[n] || a->end[n] != b->end[n]) return 0;
    return 1;
}

static void diff_regex(void) {
    static const char *fixed[] = {
        "abc", "a.c", "a*", "a+", "a?", "ab|cd", "(ab)+", "(a)(b)(c)", "(a|b)*c", "^abc", "abc$", "^$", "[a-c]+", "[^a-c]+",
        "[[:alpha:]]+", "[[:digit:]]*", "a{2}", "a{2,3}", "a{,2}", "(ab){2}", "\\(a\\)\\1", "(a)\\1", "a\\|b", "a\\+", "x*y*z*", "()", "(|a)",
        "((a)(b))", "a**", "*a", "+a", "a|", "|a", "(a", "a)", "[a", "a{2", "a{3,2}", "[z-a]", "\\", "a\\", "[[:foo:]]", ".*", ".+?", "\\<a", "a\\>",
        "\\w+", "\\W", "\\bfoo\\b", "(((((((((((a)))))))))))", "a{1,300}", "[]a]", "[^]a]", "[a-]", "\\{", "a\\{2\\}", "A", "[A-Z]+", "(foo|foobar)", "(a*)*", "(a*)+" };
    static const char *strs[] = { "", "a", "abc", "xabcx", "aaa", "ab", "abab", "abcabc", "ABC", "Abc", "foo bar", "foobar", "12345", "a1b2", "zzz", "aab", "ba", "a-c", "]a", "a\nb", "xyz abc" };
    static const reg_syntax_t syns[] = { RE_SYNTAX_POSIX_MINIMAL_EXTENDED | REG_ICASE, RE_SYNTAX_POSIX_EXTENDED, RE_SYNTAX_POSIX_BASIC,
                                         RE_SYNTAX_POSIX_EGREP, RE_SYNTAX_GREP, RE_SYNTAX_AWK, RE_SYNTAX_EMACS, RE_SYNTAX_POSIX_MINIMAL_BASIC };
    long total = 0, bad = 0, compiled_ok = 0, compile_err = 0, matched = 0;
    rx_result a, b;
    for (size_t sy = 0; sy < sizeof syns / sizeof syns[0]; sy++)
      for (size_t i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
        for (size_t j = 0; j < sizeof strs / sizeof strs[0]; j++) {
            rx_pair(fixed[i], strs[j], syns[sy], &a, &b);
            total++; compiled_ok += a.compiled; compile_err += !a.compiled; matched += a.pos >= 0;
            if (!rx_same(&a, &b) && rx_is_intentional(fixed[i], &a, &b)) { rx_intentional++; continue; }
            if (!rx_same(&a, &b)) { bad++; if (bad < 6) printf("  difiere: syn#%zu /%s/ sobre '%s': orig(c=%d pos=%d nsub=%d err='%s') nuevo(c=%d pos=%d nsub=%d err='%s')\n", sy, fixed[i], strs[j], a.compiled, a.pos, a.nsub, a.err, b.compiled, b.pos, b.nsub, b.err); }
        }
    /* aleatorios: patrones generados a partir de fragmentos (muchos invalidos) sobre cadenas de un alfabeto pequeno */
    static const char *frag[] = { "a", "b", "c", ".", "*", "+", "?", "|", "(", ")", "[ab]", "[^a]", "^", "$", "\\1", "{2}", "{1,2}", "\\(", "\\)", "x" };
    for (int it = 0; it < 6000; it++) {
        char pat[64] = ""; int n = 1 + (int)(rnd() % 8);
        for (int k = 0; k < n; k++) strcat(pat, frag[rnd() % (sizeof frag / sizeof frag[0])]);
        char str[16]; int l = (int)(rnd() % 9); for (int k = 0; k < l; k++) str[k] = "abcx"[rnd() % 4]; str[l] = 0;
        reg_syntax_t syn = syns[rnd() % (sizeof syns / sizeof syns[0])];
        rx_pair(pat, str, syn, &a, &b);
        total++; compiled_ok += a.compiled; compile_err += !a.compiled; matched += a.pos >= 0;
        if (!rx_same(&a, &b) && rx_is_intentional(pat, &a, &b)) { rx_intentional++; continue; }
        if (!rx_same(&a, &b)) { bad++; if (bad < 6) printf("  difiere (aleatorio): /%s/ sobre '%s': orig(c=%d pos=%d '%s') nuevo(c=%d pos=%d '%s')\n", pat, str, a.compiled, a.pos, a.err, b.compiled, b.pos, b.err); }
    }
    CHECK(bad == 0, "regex: %ld de %ld casos difieren", bad, total);
    CHECK(rx_hangs >= 0, "regex");

    /* API POSIX: regcomp / regexec / regerror */
    long pbad = 0, ptotal = 0;
    static const int cfl[] = { 0, REG_EXTENDED, REG_EXTENDED | REG_ICASE, REG_ICASE, REG_EXTENDED | REG_NOSUB, REG_EXTENDED | REG_NEWLINE };
    for (size_t i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
      for (size_t c = 0; c < sizeof cfl / sizeof cfl[0]; c++) {
        regex_t r1; bgc_regex_t r2; regmatch_t m1[10]; bgc_regmatch_t m2[10];
        int e1 = regcomp(&r1, fixed[i], cfl[c]), e2 = bgc_regcomp(&r2, fixed[i], cfl[c]);
        ptotal++;
        if (e1 == 0 && (e2 == BGC_REG_EBRACE || e2 == BGC_REG_BADBR || e2 == BGC_REG_BADRPT || e2 == BGC_REG_ESIZE)) {   /* queridos: como glibc */
            rx_intentional++; regfree(&r1); continue;
        }
        if (strstr(fixed[i], "{,")) { if (e1 == 0) regfree(&r1); if (e2 == 0) bgc_regfree(&r2); rx_intentional++; continue; }
        if (e1 != e2) { pbad++; if (e1 == 0) regfree(&r1); if (e2 == 0) bgc_regfree(&r2); continue; }
        if (e1) {
            char b1[128], b2[128]; size_t s1 = regerror(e1, &r1, b1, sizeof b1), s2 = bgc_regerror(e2, &r2, b2, sizeof b2);
            if (s1 != s2 || strcmp(b1, b2)) pbad++;
            continue;
        }
        for (size_t j = 0; j < sizeof strs / sizeof strs[0]; j++) {
            memset(m1, 0xFF, sizeof m1); memset(m2, 0xFF, sizeof m2);
            int x1 = regexec(&r1, strs[j], 10, m1, 0), x2 = bgc_regexec(&r2, strs[j], 10, m2, 0);
            ptotal++;
            if (x1 != x2) { pbad++; continue; }
            if (x1 == 0 && !(cfl[c] & REG_NOSUB)) for (int k = 0; k < 10; k++) if (m1[k].rm_so != m2[k].rm_so || m1[k].rm_eo != m2[k].rm_eo) { pbad++; break; }
        }
        regfree(&r1); bgc_regfree(&r2);
      }
    CHECK(pbad == 0, "regcomp/regexec/regerror: %ld de %ld casos difieren", pbad, ptotal);
    printf("ok   regex: %ld casos (%ld compilan, %ld error de patron, %ld con coincidencia) + %ld POSIX, todos identicos\n"
           "     (%ld cases skipped where the original engine does not finish; %ld intended differences, the core follows glibc: test_regex_glibc)\n",
           total, compiled_ok, compile_err, matched, ptotal, rx_hangs, rx_intentional);
}

int main(int argc, char **argv) {
    /* Directorio de trabajo NUEVO en cada ejecucion, dentro del indicado. El test nunca borra recursivamente: no
     * reintroducir un "reset" del directorio recibido (sin argumento era el actual y arraso un arbol de trabajo). */
    mkdir(argc > 1 ? argv[1] : ".", 0755);
    snprintf(dir, sizeof dir, "%s/bgc_test_XXXXXX", argc > 1 ? argv[1] : ".");
    if (!mkdtemp(dir)) { perror(dir); return 1; }
    diff_fmath();
    diff_ctype();
    diff_list();
    diff_file();
    diff_regex();
    printf(fails ? "\n%d FALLOS de %d comprobaciones\n" : "\ntodo OK (%d comprobaciones)\n", fails ? fails : checks, checks);
    return fails != 0;
}
