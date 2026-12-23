/*
 * El motor de regex de bgdcore (regex.c propio, el mismo en todas las plataformas) frente al de glibc (re_search).
 * BGD2 en Linux usaba SIN QUERER el de glibc (el re_search de libc se imponia al de libmod_misc); en Windows, Android, macOS y
 * consolas, el propio. bgdcore usa siempre el propio, asi que este test comprueba que se comporta como el de Linux de BGD2.
 * Solo Linux (glibc). Mismas sintaxis, mismo procedimiento que libmod_misc_regex_regex() y mismos patrones que test_diff.c.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include <bgdcore/regex.h>

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned rng = 12345u;
static unsigned rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

typedef struct { int compiled; int nsub; int pos; int start[16], end[16]; } rx_result;

static void rx_glibc(const char *pat, const char *str, reg_syntax_t syn, rx_result *r) {
    struct re_pattern_buffer pb; struct re_registers re; int st[16], en[16];
    memset(r, 0, sizeof *r); r->pos = -9;
    memset(&pb, 0, sizeof pb); memset(&re, 0, sizeof re);
    pb.buffer = malloc(4096); pb.allocated = 4096; pb.fastmap = malloc(256); pb.regs_allocated = REGS_FIXED;
    re.num_regs = 16; re.start = st; re.end = en;
    re_syntax_options = syn;
    if (!re_compile_pattern(pat, (int)strlen(pat), &pb)) {
        r->compiled = 1; r->nsub = (int)pb.re_nsub;
        r->pos = re_search(&pb, str, (int)strlen(str), 0, (int)strlen(str), &re);
        if (r->pos >= 0) for (int n = 0; n < 16 && n <= (int)pb.re_nsub; n++) { r->start[n] = re.start[n]; r->end[n] = re.end[n]; }
    }
    /* re_compile_pattern() deja que re_search() reserve start/end: hay que liberarlos, y lo compilado con regfree() */
    if (re.start != st) free(re.start);
    if (re.end != en) free(re.end);
    regfree((regex_t *)&pb);
}
static void rx_bgc(const char *pat, const char *str, reg_syntax_t syn, rx_result *r) {
    struct bgc_re_pattern_buffer pb; struct bgc_re_registers re; int st[16], en[16];
    memset(r, 0, sizeof *r); r->pos = -9;
    memset(&pb, 0, sizeof pb); memset(&re, 0, sizeof re);
    pb.buffer = malloc(4096); pb.allocated = 4096; pb.fastmap = malloc(256); pb.regs_allocated = BGC_REGS_FIXED;
    re.num_regs = 16; re.start = st; re.end = en;
    bgc_re_syntax_options = syn;
    if (!bgc_re_compile_pattern(pat, (int)strlen(pat), &pb)) {
        r->compiled = 1; r->nsub = (int)pb.re_nsub;
        r->pos = bgc_re_search(&pb, str, (int)strlen(str), 0, (int)strlen(str), &re);
        if (r->pos >= 0) for (int n = 0; n < 16 && n <= (int)pb.re_nsub; n++) { r->start[n] = re.start[n]; r->end[n] = re.end[n]; }
    }
    if (re.start != st) free(re.start);
    if (re.end != en) free(re.end);
    free(pb.buffer); free(pb.fastmap);
}
static int same(const rx_result *a, const rx_result *b) {
    if (a->compiled != b->compiled) return 0;
    if (!a->compiled) return 1;                      /* los dos rechazan el patron (el texto del error no importa) */
    if (a->nsub != b->nsub || a->pos != b->pos) return 0;
    if (a->pos >= 0) for (int n = 0; n < 16 && n <= a->nsub; n++) if (a->start[n] != b->start[n] || a->end[n] != b->end[n]) return 0;
    return 1;
}

/*
 * KNOWN differences with glibc (regex.c is the old GNU engine; glibc is a different one, with its own POSIX
 * semantics). They are counted apart and the test fails on any other. 1. stacked repetitions: "a*{1,2}",
 * "x+{2}", "c{1,2}{1,2}": the interval over a loop matches nothing; 2. empty alternative at the start of the
 * pattern: "|a" (glibc picks the longest, "a"; our engine, the empty one); 3. starred groups inside a
 * repetition: "(a*)*", "(a*)+": same bounds, different group register.
 */
static int known_gap(const char *pat) {
    if (pat[0] == '|' || strstr(pat, "^|") || strstr(pat, "(|")) return 1;
    if (strstr(pat, "*)*") || strstr(pat, "*)+")) return 1;
    for (const char *s = pat; *s; s++) if (s[0] && s[1] && strchr("*+?}", s[0]) && s[1] == '{') return 1;
    return 0;
}

int main(void) {
    static const char *fixed[] = {
        "abc", "a.c", "a*", "a+", "a?", "ab|cd", "(ab)+", "(a)(b)(c)", "(a|b)*c", "^abc", "abc$", "^$", "[a-c]+", "[^a-c]+",
        "[[:alpha:]]+", "[[:digit:]]*", "a{2}", "a{2,3}", "a{,2}", "(ab){2}", "\\(a\\)\\1", "(a)\\1", "a\\|b", "a\\+", "x*y*z*", "()", "(|a)",
        "((a)(b))", "a**", "*a", "+a", "a|", "|a", "(a", "a)", "[a", "a{2", "a{3,2}", "[z-a]", "\\", "a\\", "[[:foo:]]", ".*", ".+?", "\\<a", "a\\>",
        "\\w+", "\\W", "\\bfoo\\b", "(((((((((((a)))))))))))", "a{1,300}", "[]a]", "[^]a]", "[a-]", "\\{", "a\\{2\\}", "A", "[A-Z]+", "(foo|foobar)", "(a*)*", "(a*)+" };
    static const char *strs[] = { "", "a", "abc", "xabcx", "aaa", "ab", "abab", "abcabc", "ABC", "Abc", "foo bar", "foobar", "12345", "a1b2", "zzz", "aab", "ba", "a-c", "]a", "a\nb", "xyz abc" };
    /* las dos que usa BGDScript: REGEX() (con REG_ICASE mezclado en la sintaxis) y REGEX_REPLACE() */
    static const reg_syntax_t syns[] = { RE_SYNTAX_POSIX_MINIMAL_EXTENDED | REG_ICASE, RE_SYNTAX_POSIX_MINIMAL_EXTENDED,
                                         RE_SYNTAX_POSIX_EXTENDED, RE_SYNTAX_POSIX_BASIC, RE_SYNTAX_POSIX_EGREP, RE_SYNTAX_GREP, RE_SYNTAX_AWK, RE_SYNTAX_EMACS };
    long total = 0, bad = 0, shown = 0, known = 0;
    static char seen[400][80]; static unsigned long seen_syn[400]; int nseen = 0;     /* con REGEX_VERBOSE: cada patron una vez por sintaxis */
    rx_result a, b;
    const char *verbose = getenv("REGEX_VERBOSE");

    const size_t nsyn = getenv("REGEX_ALL") ? sizeof syns / sizeof syns[0] : 2;     /* BGDScript solo usa las dos primeras */
    for (size_t sy = 0; sy < nsyn; sy++)
        for (size_t i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
            for (size_t j = 0; j < sizeof strs / sizeof strs[0]; j++) {
                rx_glibc(fixed[i], strs[j], syns[sy], &a); rx_bgc(fixed[i], strs[j], syns[sy], &b);
                total++;
                if (!same(&a, &b) && known_gap(fixed[i])) { known++; continue; }
                if (!same(&a, &b)) { bad++; int dup = 0; for (int q = 0; q < nseen; q++) if (seen_syn[q] == (unsigned long)syns[sy] && !strcmp(seen[q], fixed[i])) dup = 1;
                    if (!dup && nseen < 400) { snprintf(seen[nseen], 80, "%s", fixed[i]); seen_syn[nseen++] = (unsigned long)syns[sy]; }
                    if (verbose && !dup && shown++ < 400) printf("  difiere syn#%zu /%s/ sobre '%s': glibc(c=%d pos=%d [%d,%d] nsub=%d) bgc(c=%d pos=%d [%d,%d] nsub=%d)\n", sy, fixed[i], strs[j], a.compiled, a.pos, a.start[0], a.end[0], a.nsub, b.compiled, b.pos, b.start[0], b.end[0], b.nsub); }
            }
    static const char *frag[] = { "a", "b", "c", ".", "*", "+", "?", "|", "(", ")", "[ab]", "[^a]", "^", "$", "\\1", "{2}", "{1,2}", "\\(", "\\)", "x" };
    for (int it = 0; it < 6000; it++) {
        char pat[64] = ""; int n = 1 + (int)(rnd() % 8);
        for (int k = 0; k < n; k++) strcat(pat, frag[rnd() % (sizeof frag / sizeof frag[0])]);
        char str[16]; int l = (int)(rnd() % 9); for (int k = 0; k < l; k++) str[k] = "abcx"[rnd() % 4]; str[l] = 0;
        reg_syntax_t syn = syns[rnd() % nsyn];
        rx_glibc(pat, str, syn, &a); rx_bgc(pat, str, syn, &b);
        total++;
        if (!same(&a, &b) && known_gap(pat)) { known++; continue; }
        if (!same(&a, &b)) { bad++; if (verbose && shown++ < 60) printf("  difiere (aleatorio): /%s/ sobre '%s' syn=%#lx glibc(pos=%d [%d,%d]) bgc(pos=%d [%d,%d])\n", pat, str, (unsigned long)syn, a.pos, a.start[0], a.end[0], b.pos, b.start[0], b.end[0]); }
    }
    CHECK(bad == 0, "regex: %ld de %ld casos difieren de glibc", bad, total);
    if (!fails) printf("ok   regex: %ld casos, el motor propio coincide con glibc (salvo %ld diferencias conocidas)\n", total, known);
    printf("%d comprobaciones, %d fallos\n", checks, fails);
    return fails != 0;
}
