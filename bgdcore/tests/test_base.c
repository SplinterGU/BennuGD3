#include <bgdcore/text.h>
/*
 * libbgdcore - tests de base/: fmath, geometria, xctype, list, file, endian.
 * Uso: test_base <directorio temporal de trabajo>
 */
#define _XOPEN_SOURCE 700
#define _XOPEN_SOURCE_EXTENDED 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <bgdcore/bgdcore.h>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, e) (fabs((a) - (b)) <= (e))


static char dir[1024];
static char *P(const char *name) { static char buf[8][2048]; static int k; k = (k + 1) & 7; snprintf(buf[k], sizeof buf[k], "%s/%s", dir, name); return buf[k]; }

/* ------------------------------------------------------------------ fmath */
static void test_fmath(void) {
    CHECK(bgc_cos_deg(0) == 1.0 && bgc_sin_deg(90000) == 1.0 && bgc_cos_deg(180000) == -1.0, "valores notables");
    CHECK(NEAR(bgc_sin_deg(-90000), -1.0, 1e-12) && NEAR(bgc_cos_deg(-45000), sqrt(0.5), 1e-9), "negativos");
    double worst = 0;
    for (int64_t a = -720000; a <= 720000; a += 7) {
        double c = fabs(bgc_cos_deg(a) - cos(a * BGC_PI / 180000.0)), s = fabs(bgc_sin_deg(a) - sin(a * BGC_PI / 180000.0));
        if (c > worst) worst = c;
        if (s > worst) worst = s;
    }
    CHECK(worst < 1e-9, "error maximo contra libm = %g", worst);
    CHECK(NEAR(bgc_sin_deg(1000000), sin(1000000 * BGC_PI / 180000.0), 1e-9), "angulos grandes");
    printf("ok   fmath (error maximo %.2g)\n", worst);
}

/* --------------------------------------------------------------- geometria */
static int has_pt(double x, double y, double ax, double ay, double bx, double by, int n) {
    return (NEAR(x, ax, 1e-9) && NEAR(y, ay, 1e-9)) || (n > 1 && NEAR(x, bx, 1e-9) && NEAR(y, by, 1e-9));
}
static void test_geometry(void) {
    double a, b, c, d;
    CHECK(bgc_intersect_circle_circle(0, 0, 5, 8, 0, 5, &a, &b, &c, &d) == 2, "circulos secantes: 2");
    CHECK(NEAR(a, 4, 1e-9) && NEAR(c, 4, 1e-9) && NEAR(fabs(b), 3, 1e-9) && NEAR(fabs(d), 3, 1e-9) && NEAR(b, -d, 1e-9), "puntos (4,+-3)");
    CHECK(bgc_intersect_circle_circle(0, 0, 1, 2, 0, 1, &a, &b, &c, &d) == 1 && NEAR(a, 1, 1e-9) && NEAR(b, 0, 1e-9), "tangentes: 1");
    CHECK(bgc_intersect_circle_circle(0, 0, 1, 5, 0, 1, &a, &b, &c, &d) == 0, "disjuntos: 0");
    CHECK(bgc_intersect_circle_circle(0, 0, 3, 0, 0, 1, &a, &b, &c, &d) == 0, "uno dentro de otro: 0");
    CHECK(bgc_intersect_circle_circle(1, 1, 3, 1, 1, 3, &a, &b, &c, &d) == 0, "concentricos: 0");

    CHECK(bgc_intersect_segment_segment(0, 0, 2, 2, 0, 2, 2, 0, &a, &b) == 1 && NEAR(a, 1, 1e-9) && NEAR(b, 1, 1e-9), "segmentos en X");
    CHECK(bgc_intersect_segment_segment(0, 0, 1, 0, 0, 1, 1, 1, &a, &b) == 0, "paralelos: 0");
    CHECK(bgc_intersect_segment_segment(0, 0, 1, 1, 3, 0, 3, 5, &a, &b) == 0, "rectas que se cortan fuera de los segmentos: 0");
    CHECK(bgc_intersect_segment_segment(0, 0, 4, 0, 2, -1, 2, 1, &a, &b) == 1 && NEAR(a, 2, 1e-9) && NEAR(b, 0, 1e-9), "en cruz");

    int n = bgc_intersect_segment_circle(-5, 0, 5, 0, 0, 0, 3, &a, &b, &c, &d);
    CHECK(n == 2 && has_pt(a, b, -3, 0, 3, 0, 2) && has_pt(c, d, -3, 0, 3, 0, 2) && !NEAR(a, c, 1e-9), "segmento atraviesa circulo: 2 puntos");
    n = bgc_intersect_segment_circle(0, 0, 10, 0, 0, 0, 3, &a, &b, &c, &d);
    CHECK(n == 1 && NEAR(a, 3, 1e-9) && NEAR(b, 0, 1e-9), "segmento que sale del circulo: 1 punto");
    CHECK(bgc_intersect_segment_circle(5, 5, 9, 5, 0, 0, 3, &a, &b, &c, &d) == 0, "segmento fuera: 0");

    double x4, y4, x5, y5, dist = bgc_parallel_through_point(0, 0, 4, 0, 1, 3, &x4, &y4, &x5, &y5);
    CHECK(NEAR(dist, 3, 1e-9) && NEAR(x4, 0, 1e-9) && NEAR(y4, 3, 1e-9) && NEAR(x5, 4, 1e-9) && NEAR(y5, 3, 1e-9), "paralela por un punto");
    dist = bgc_parallel_through_point(1, 1, 1, 1, 5, 5, &x4, &y4, &x5, &y5);
    CHECK(dist == 0.0 && x4 == 1 && y4 == 1 && x5 == 1 && y5 == 1, "recta degenerada");
    double px, py; dist = bgc_orthogonal_projection(0, 0, 4, 0, 1, 3, &px, &py);
    CHECK(NEAR(dist, 3, 1e-9) && NEAR(px, 1, 1e-9) && NEAR(py, 0, 1e-9), "proyeccion ortogonal");
    dist = bgc_orthogonal_projection(2, 2, 2, 2, 5, 6, &px, &py);
    CHECK(NEAR(dist, 5, 1e-9) && px == 2 && py == 2, "proyeccion sobre punto");
    printf("ok   geometria\n");
}

/* ------------------------------------------------------------------ xctype */
static void test_ctype(void) {
    bgc_ctype_init();
    CHECK(BGC_ISALPHA('a') && BGC_ISALPHA('Z') && BGC_ISALPHA(0xE9) && !BGC_ISALPHA('1') && !BGC_ISALPHA('_'), "alpha");
    CHECK(BGC_ISNUM('7') && !BGC_ISNUM('a') && BGC_ISXNUM('F') && BGC_ISXNUM('b') && !BGC_ISXNUM('g'), "num/xnum");
    CHECK(BGC_ISSPACE(' ') && BGC_ISSPACE('\t') && BGC_ISSPACE('\n') && !BGC_ISSPACE('x'), "space");
    CHECK(BGC_ISWORDCHAR('_') && BGC_ISWORDCHAR('9') && BGC_ISWORDFIRST('_') && BGC_ISWORDFIRST('a') && !BGC_ISWORDFIRST('9'), "word");
    CHECK(BGC_ISALNUM('a') && BGC_ISALNUM('5') && !BGC_ISALNUM('-'), "alnum");
    CHECK(BGC_TOUPPER('a') == 'A' && BGC_TOLOWER('Q') == 'q' && BGC_TOUPPER(0xE9) == 0xC9 && BGC_TOLOWER(0xC9) == 0xE9 && BGC_TOUPPER('1') == '1', "mayus/minus (incluye latin-1)");
    unsigned char out[16];
    CHECK(bgc_utf8_to_iso8859_1((unsigned char *)"caf\xC3\xA9", 5, out, 4) == 4 && !memcmp(out, "caf\xE9", 5), "utf8 -> latin1");
    CHECK(bgc_utf8_to_iso8859_1((unsigned char *)"\xE2\x82\xAC" "a", 4, out, 4) == 2 && !memcmp(out, "?a", 3), "utf8 above 255 -> ?");
    {
        char *a = bgc_text_utf8_to_latin1("a\xC3\xB1o \xE2\x82\xAC \xF0\x9F\x98\x80 \xE9t\xE9 \xC3");
        char *b = bgc_text_latin1_to_utf8("a\xF1o \xFF");
        CHECK(a && !strcmp(a, "a\xF1o ? ? \xE9t\xE9 \xC3"), "text utf8 -> latin1, invalid bytes kept");
        CHECK(b && !strcmp(b, "a\xC3\xB1o \xC3\xBF"), "text latin1 -> utf8");
        free(a); free(b);
    }
    CHECK(bgc_cp850_to_latin1(0x82) == 0xE9 && bgc_cp850_to_latin1('A') == 'A', "cp850 -> latin1");
    CHECK(bgc_iso8859_1_to_cp850[0xE9] == 0x82, "latin1 -> cp850");
    printf("ok   xctype\n");
}

/* -------------------------------------------------------------------- list */
static int freed;
static void count_free(void *p) { (void)p; freed++; }
static void test_list(void) {
    bgc_list *l = bgc_list_create(-1);
    int v[5] = {1, 2, 3, 4, 5};
    CHECK(l && bgc_list_size(l) == 0 && l->max_pool_size == 1024, "crear");
    for (int i = 0; i < 5; i++) bgc_list_insertItem(l, &v[i]);
    CHECK(bgc_list_size(l) == 5, "5 elementos");
    void *ctx = NULL, *p; int n = 0, sum = 0;
    while ((p = bgc_list_walk(l, &ctx))) { n++; sum += *(int *)p; }
    CHECK(n == 5 && sum == 15, "recorrido completo (%d, %d)", n, sum);
    bgc_list_removeItem(l, &v[2], count_free);
    CHECK(bgc_list_size(l) == 4 && freed == 1, "quitar uno llama a free_fn");
    ctx = NULL; n = 0; while ((p = bgc_list_walk(l, &ctx))) { CHECK(p != &v[2], "ya no esta"); n++; }
    CHECK(n == 4, "quedan 4");
    bgc_list_empty(l, count_free);
    CHECK(bgc_list_size(l) == 0 && freed == 5, "empty: free_fn a cada uno (%d)", freed);
    bgc_list_insertItem(l, &v[0]);
    CHECK(bgc_list_size(l) == 1, "reutiliza el pool");
    bgc_list_free(l, NULL);
    bgc_list_free(NULL, NULL);
    printf("ok   list\n");
}

/* -------------------------------------------------------------------- file */
static void test_file_basic(void) {
    unsigned char raw[64]; FILE *f;
    /* raw ('0' en el modo): bytes little-endian exactos */
    bgc_file *fp = bgc_file_open(P("raw.bin"), "wb0");
    CHECK(fp != NULL && bgc_file_opened_count() == 1, "abrir para escribir");
    int16_t s16 = -2; uint16_t u16 = 0x1234; int32_t s32 = -3; uint32_t u32 = 0x01020304; int64_t s64 = -4; uint64_t u64 = 0x0102030405060708ULL;
    int8_t s8 = -5; uint8_t u8 = 200;
    bgc_file_writeSint8(fp, &s8); bgc_file_writeUint8(fp, &u8);
    bgc_file_writeSint16(fp, &s16); bgc_file_writeUint16(fp, &u16);
    bgc_file_writeSint32(fp, &s32); bgc_file_writeUint32(fp, &u32);
    bgc_file_writeSint64(fp, &s64); bgc_file_writeUint64(fp, &u64);
    bgc_file_close(fp);
    CHECK(bgc_file_opened_count() == 0, "contador vuelve a 0");
    f = fopen(P("raw.bin"), "rb"); size_t n = fread(raw, 1, sizeof raw, f); fclose(f);
    static const unsigned char exp[] = { 0xFB, 200, 0xFE, 0xFF, 0x34, 0x12, 0xFD, 0xFF, 0xFF, 0xFF, 4, 3, 2, 1,
        0xFC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 8, 7, 6, 5, 4, 3, 2, 1 };
    CHECK(n == sizeof exp && !memcmp(raw, exp, sizeof exp), "bytes en disco = little-endian (%zu)", n);

    fp = bgc_file_open(P("raw.bin"), "rb0");
    int8_t r8; uint8_t ru8; int16_t r16; uint16_t ru16; int32_t r32; uint32_t ru32; int64_t r64; uint64_t ru64;
    CHECK(bgc_file_readSint8(fp, &r8) == 1 && bgc_file_readUint8(fp, &ru8) == 1 && bgc_file_readSint16(fp, &r16) == 2 &&
          bgc_file_readUint16(fp, &ru16) == 2 && bgc_file_readSint32(fp, &r32) == 4 && bgc_file_readUint32(fp, &ru32) == 4 &&
          bgc_file_readSint64(fp, &r64) == 8 && bgc_file_readUint64(fp, &ru64) == 8, "lecturas devuelven los bytes");
    CHECK(r8 == s8 && ru8 == u8 && r16 == s16 && ru16 == u16 && r32 == s32 && ru32 == u32 && r64 == s64 && ru64 == u64, "ida y vuelta");
    CHECK(bgc_file_size(fp) == 30 && bgc_file_pos(fp) == 30 && bgc_file_eof(fp) == 0, "size/pos (eof aun no)");
    char c; CHECK(bgc_file_read(fp, &c, 1) == 0 && bgc_file_eof(fp), "eof tras leer de mas");
    CHECK(bgc_file_seek(fp, 2, SEEK_SET) == 0 && bgc_file_pos(fp) == 2, "seek SET");
    CHECK(bgc_file_readUint16(fp, &ru16) == 2 && ru16 == 0xFFFE, "tras seek");
    bgc_file_seek(fp, -4, SEEK_END);  CHECK(bgc_file_pos(fp) == 26, "seek END");
    bgc_file_seek(fp, -2, SEEK_CUR);  CHECK(bgc_file_pos(fp) == 24, "seek CUR");
    bgc_file_rewind(fp);              CHECK(bgc_file_pos(fp) == 0, "rewind");
    bgc_file_close(fp);

    /* arrays */
    int32_t arr[4] = { 1, -2, 0x7FFFFFFF, 0x10203040 }, back[4] = {0};
    int16_t a16[3] = { 7, -8, 0x1234 }, b16[3] = {0};
    int64_t a64[2] = { -1, 0x1122334455667788LL }, b64[2] = {0};
    fp = bgc_file_open(P("arr.bin"), "wb0");
    CHECK(bgc_file_writeSint32A(fp, arr, 4) == 4 && bgc_file_writeSint16A(fp, a16, 3) == 3 && bgc_file_writeSint64A(fp, a64, 2) == 2, "arrays: elementos");
    bgc_file_close(fp);
    fp = bgc_file_open(P("arr.bin"), "rb0");
    CHECK(bgc_file_readSint32A(fp, back, 4) == 4 && bgc_file_readSint16A(fp, b16, 3) == 3 && bgc_file_readSint64A(fp, b64, 2) == 2, "leer arrays");
    CHECK(!memcmp(arr, back, sizeof arr) && !memcmp(a16, b16, sizeof a16) && !memcmp(a64, b64, sizeof a64), "arrays ida y vuelta");
    bgc_file_close(fp);
    printf("ok   file: binario, endian, seek, arrays\n");
}

static void test_file_gzip(void) {
    unsigned char hdr[2]; FILE *f; char buf[64];
    bgc_file *fp = bgc_file_open(P("z.dat"), "wb");                     /* sin '0': escribe gzip */
    CHECK(fp != NULL, "abrir gz");
    bgc_file_write(fp, "hola hola hola hola", 19);
    bgc_file_close(fp);
    f = fopen(P("z.dat"), "rb"); CHECK(fread(hdr, 1, 2, f) == 2 && hdr[0] == 0x1F && hdr[1] == 0x8B, "el fichero en disco es gzip"); fclose(f);
    fp = bgc_file_open(P("z.dat"), "rb");
    CHECK(bgc_file_read(fp, buf, 19) == 19 && !memcmp(buf, "hola hola hola hola", 19), "lee gzip");
    bgc_file_close(fp);
    fp = bgc_file_open(P("raw.bin"), "rb");                              /* fichero plano abierto "rb": gzip es transparente */
    CHECK(fp && bgc_file_read(fp, buf, 2) == 2 && (unsigned char)buf[0] == 0xFB, "lee plano con modo gz");
    bgc_file_close(fp);
    printf("ok   file: gzip\n");
}

static void test_file_text(void) {
    char line[128];
    bgc_file *fp = bgc_file_open(P("t.txt"), "wb0");
    CHECK(bgc_file_puts(fp, "uno\ndos\n") == 8, "puts");
    CHECK(bgc_file_qputs(fp, "a\nb\\c") > 0, "qputs escapa saltos y barras");
    bgc_file_close(fp);
    FILE *f = fopen(P("t.txt"), "rb"); char raw[64] = {0}; size_t n = fread(raw, 1, sizeof raw - 1, f); fclose(f);
    CHECK(n > 0 && strstr(raw, "a\\nb\\\\c\n") != NULL, "formato de qputs: '%s'", raw);
    fp = bgc_file_open(P("t.txt"), "rb0");
    CHECK(bgc_file_gets(fp, line, sizeof line) == 4 && !strcmp(line, "uno\n"), "gets conserva el salto");
    CHECK(bgc_file_qgets(fp, line, sizeof line) == 3 && !strcmp(line, "dos"), "qgets quita el salto");
    CHECK(bgc_file_qgets(fp, line, sizeof line) == 5 && !strcmp(line, "a\nb\\c"), "qgets deshace los escapes: '%s'", line);
    CHECK(bgc_file_gets(fp, line, sizeof line) == 0 && line[0] == 0, "gets en EOF: 0");
    bgc_file_close(fp);
    /* qgets with many consecutive backslashes */
    fp = bgc_file_open(P("q.txt"), "wb0");
    bgc_file_puts(fp, "\\n\\n\\n\\n\\n\\n\\\\\\\\x\n");
    bgc_file_close(fp);
    fp = bgc_file_open(P("q.txt"), "rb0");
    CHECK(bgc_file_qgets(fp, line, sizeof line) > 0 && !strncmp(line, "\n\n\n\n\n\n", 6), "qgets con escapes encadenados");
    bgc_file_close(fp);
    printf("ok   file: texto, qgets/qputs\n");
}

static void test_file_fs(void) {
    CHECK(bgc_file_exists(P("raw.bin")) && !bgc_file_exists(P("no_existe.bin")), "exists");
    CHECK(bgc_file_move(P("raw.bin"), P("moved.bin")) == 0 && !bgc_file_exists(P("raw.bin")) && bgc_file_exists(P("moved.bin")), "move");
    CHECK(bgc_file_remove(P("moved.bin")) == 0 && !bgc_file_exists(P("moved.bin")), "remove");
    CHECK(bgc_file_open(P("no_existe.bin"), "rb") == NULL, "abrir inexistente: NULL");
    CHECK(bgc_file_opened_count() == 0, "sin ficheros abiertos tras los fallos");

    /* buscar por nombre base en los directorios anadidos con addp */
    char sub[2048]; snprintf(sub, sizeof sub, "%s/sub", dir); mkdir(sub, 0755);
    bgc_file *fp = bgc_file_open(P("sub/buscame.bin"), "wb0"); bgc_file_write(fp, "xyz", 3); bgc_file_close(fp);
    CHECK(bgc_file_open("buscame.bin", "rb0") == NULL, "no esta en el cwd");
    bgc_file_addp(sub);
    fp = bgc_file_open("buscame.bin", "rb0");
    CHECK(fp != NULL, "encontrado por nombre base en un directorio de addp");
    bgc_file_close(fp);
    bgc_file_addp(NULL); bgc_file_addp("");

    /* robustness: long inputs */
    char longname[5000]; memset(longname, 'a', sizeof longname - 1); longname[sizeof longname - 1] = 0;
    CHECK(bgc_file_open(longname, "rb") == NULL, "nombre de 5000 caracteres: NULL, sin desbordar");
    CHECK(bgc_file_open(P("x"), "rbbbbbbbbbbbbbbbbbbbb") == NULL, "modo absurdamente largo: NULL, sin desbordar");
    CHECK(bgc_file_open(NULL, "rb") == NULL && bgc_file_open("x", NULL) == NULL, "argumentos NULL");
    char longpath[5000]; memset(longpath, 'b', sizeof longpath - 1); longpath[sizeof longpath - 1] = 0;
    bgc_file_addp(longpath);                                               /* debe ignorarse, no desbordar */
    bgc_file_close(NULL);
    CHECK(bgc_file_opened_count() == 0, "contador intacto");
    printf("ok   file: fs, addp, robustez\n");
}

static void test_xfile(void) {
    /* stub con basura delante y dos blobs anexos, como un .pkg */
    FILE *f = fopen(P("stub.bin"), "wb");
    fwrite("JUNKJUNKJUNK", 1, 12, f);              /* offset 12 */
    fwrite("0123456789", 1, 10, f);                /* blob A: 12..21 */
    fwrite("abcdefghijklmnopqrst", 1, 20, f);      /* blob B: 22..41 */
    fclose(f);
    bgc_xfile_init(2);
    bgc_file *stub = bgc_file_open(P("stub.bin"), "rb0");
    CHECK(bgc_file_add_xfile(stub, P("stub.bin"), 12, "data\\a.bin", 10) == 0, "registrar A (la barra invertida se normaliza)");
    CHECK(bgc_file_add_xfile(stub, P("stub.bin"), 22, "data/b.bin", 20) == 0, "registrar B");
    CHECK(bgc_file_add_xfile(stub, P("stub.bin"), 0, "data/c.bin", 1) == -1, "xfile full: -1");
    CHECK(bgc_file_add_xfile(NULL, "x", 0, "y", 1) == -1, "fp NULL: -1");
    bgc_file_close(stub);
    bgc_xfile_init(3);
    stub = bgc_file_open(P("stub.bin"), "rb");      /* modo gz: asi abre bgdi el DCB */
    CHECK(bgc_file_add_xfile(stub, P("stub.bin"), 12, "data\\a.bin", 10) == 0 && bgc_file_add_xfile(stub, P("stub.bin"), 22, "data/b.bin", 20) == 0,
          "registrar desde un stub abierto en modo gz");
    bgc_file_close(stub);

    bgc_file *fp = bgc_file_open("data/a.bin", "rb");
    CHECK(fp != NULL, "abre un xfile que no existe en disco");
    char buf[32] = {0};
    CHECK(bgc_file_size(fp) == 10 && bgc_file_read(fp, buf, 10) == 10 && !memcmp(buf, "0123456789", 10), "lee el blob A completo");
    CHECK(bgc_file_pos(fp) == 10, "posicion relativa al blob");
    bgc_file_rewind(fp);
    CHECK(bgc_file_seek(fp, 4, SEEK_SET) == 4 && bgc_file_read(fp, buf, 3) == 3 && !memcmp(buf, "456", 3), "seek dentro del blob");
    CHECK(bgc_file_write(fp, "x", 1) == 0, "no se puede escribir en un xfile");
    bgc_file_close(fp);
    fp = bgc_file_open("data/b.bin", "rb");
    memset(buf, 0, sizeof buf);
    CHECK(fp && bgc_file_read(fp, buf, 30) == 20 && !memcmp(buf, "abcdefghijklmnopqrst", 20) && bgc_file_eof(fp), "B: no lee mas alla del blob");
    bgc_file_close(fp);
    CHECK(bgc_file_open("data/a.bin", "r") == NULL, "los xfiles solo se sirven en modo lectura binaria ('rb')");
    CHECK(bgc_file_opened_count() == 0, "open file counter is back to zero");
    printf("ok   file: xfiles (paquetes)\n");
}

static void test_paths(void) {
    char cwd[2048]; CHECK(getcwd(cwd, sizeof cwd) != NULL, "getcwd");
    char *full = bgc_path_full(".");
    CHECK(full && !strcmp(full, cwd), "path_full('.') = cwd");
    free(full);
    CHECK(bgc_path_full("/no/existe/seguro/nada") == NULL, "path_full de ruta inexistente: NULL");

    /* whereis: returns the directory and does NOT modify $PATH */
    char d1[2048], d2[2048], pathval[5000];
    snprintf(d1, sizeof d1, "%s/pa", dir); snprintf(d2, sizeof d2, "%s/pb", dir);
    mkdir(d1, 0755); mkdir(d2, 0755);
    bgc_file *fp = bgc_file_open(P("pb/herramienta_bgc"), "wb0"); bgc_file_write(fp, "#", 1); bgc_file_close(fp);
    chmod(P("pb/herramienta_bgc"), 0755);
    snprintf(pathval, sizeof pathval, "/no/existe::%s:%s", d1, d2);
    setenv("PATH", pathval, 1);
    char *w = bgc_path_whereis("herramienta_bgc");
    CHECK(w && !strcmp(w, d2), "whereis devuelve el directorio: '%s'", w ? w : "(null)");
    CHECK(!strcmp(getenv("PATH"), pathval), "$PATH intacto tras whereis");
    free(w);
    CHECK(bgc_path_whereis("no_existe_en_ningun_sitio") == NULL && !strcmp(getenv("PATH"), pathval), "no encontrado: NULL y $PATH intacto");
    unsetenv("PATH");
    CHECK(bgc_path_whereis("x") == NULL, "sin $PATH: NULL");
    printf("ok   rutas: path_full, whereis\n");
}


/* ------------------------------------------------------------------- regex */
/*
 * Compile and leave regs_allocated = FIXED. Note: bgc_re_compile_pattern() resets it to UNALLOCATED, and the
 * matcher then allocates regs->start/end on every match.
 */
static const char *cmp(const char *pat, struct bgc_re_pattern_buffer *pb) {
    const char *e = bgc_re_compile_pattern(pat, (int)strlen(pat), pb);
    pb->regs_allocated = BGC_REGS_FIXED;
    return e;
}
static void test_regex(void) {
    struct bgc_re_pattern_buffer pb; struct bgc_re_registers re; int st[16], en[16];
    memset(&pb, 0, sizeof pb); memset(&re, 0, sizeof re);
    pb.buffer = (unsigned char *)malloc(4096); pb.allocated = 4096; pb.fastmap = (char *)malloc(256); pb.regs_allocated = BGC_REGS_FIXED;
    re.num_regs = 16; re.start = st; re.end = en;
    bgc_re_syntax_options = BGC_RE_SYNTAX_POSIX_EXTENDED;

    pb.regs_allocated = BGC_REGS_FIXED;
    CHECK(bgc_re_compile_pattern("(a+)(b*)", 8, &pb) == NULL && pb.regs_allocated == BGC_REGS_UNALLOCATED, "compile_pattern reinicia regs_allocated a UNALLOCATED");
    CHECK(cmp("(a+)(b*)", &pb) == NULL && pb.re_nsub == 2, "compila (a+)(b*)");
    int pos = bgc_re_search(&pb, "xaabbb", 6, 0, 6, &re);
    CHECK(pos == 1 && re.start[0] == 1 && re.end[0] == 6 && re.start[1] == 1 && re.end[1] == 3 && re.start[2] == 3 && re.end[2] == 6,
          "coincidencia y grupos: pos=%d [%d,%d] [%d,%d] [%d,%d]", pos, re.start[0], re.end[0], re.start[1], re.end[1], re.start[2], re.end[2]);
    CHECK(bgc_re_search(&pb, "xyz", 3, 0, 3, &re) == -1, "sin coincidencia: -1");
    const char *e = cmp("(a", &pb);
    CHECK(e != NULL, "patron invalido: error '%s'", e ? e : "(null)");

    /* Rareza de BGD2 (libmod_misc REGEX): usa `POSIX_MINIMAL_EXTENDED | REG_ICASE` como sintaxis, y REG_ICASE (valor 2)
       coincide con RE_BK_PLUS_QM: '+' y '?' son literales y los operadores son \+ y \?. No hay ICASE real. */
    bgc_re_syntax_options = BGC_RE_SYNTAX_POSIX_MINIMAL_EXTENDED | BGC_REG_ICASE;
    CHECK(cmp("a+", &pb) == NULL, "a+ compila");
    CHECK(bgc_re_search(&pb, "xa+y", 4, 0, 4, &re) == 1, "con la sintaxis de BGD2, 'a+' es el texto literal a+");
    CHECK(bgc_re_search(&pb, "aaa", 3, 0, 3, &re) == -1, "...y no es el operador");
    CHECK(cmp("a\\+", &pb) == NULL && bgc_re_search(&pb, "xaaay", 5, 0, 5, &re) == 1, "el operador es \\+");
    CHECK(cmp("ABC", &pb) == NULL && bgc_re_search(&pb, "xabcx", 5, 0, 5, &re) == -1, "no hay ICASE real en REGEX() de BGD2");
    free(pb.buffer); free(pb.fastmap);

    bgc_regex_t r; bgc_regmatch_t m[3];
    CHECK(bgc_regcomp(&r, "^h(.)llo$", BGC_REG_EXTENDED | BGC_REG_ICASE) == 0, "regcomp");
    CHECK(bgc_regexec(&r, "HELLO", 3, m, 0) == 0 && m[1].rm_so == 1 && m[1].rm_eo == 2, "regexec con ICASE");
    CHECK(bgc_regexec(&r, "world", 3, m, 0) == BGC_REG_NOMATCH, "no coincide");
    bgc_regfree(&r);
    { int rc = bgc_regcomp(&r, "a(", BGC_REG_EXTENDED); char msg[96];
      CHECK(rc != 0, "regcomp de patron invalido devuelve error");
      if (rc) { bgc_regerror(rc, &r, msg, sizeof msg); CHECK(msg[0] != 0, "regerror da un mensaje: '%s'", msg); } else bgc_regfree(&r); }
    { /* pathological pattern: must return -2 instead of hanging */
      struct bgc_re_pattern_buffer q; struct bgc_re_registers rr; int s1[16], e1[16];
      memset(&q, 0, sizeof q); memset(&rr, 0, sizeof rr);
      q.buffer = (unsigned char *)malloc(4096); q.allocated = 4096; q.fastmap = (char *)malloc(256); q.regs_allocated = BGC_REGS_FIXED;
      rr.num_regs = 16; rr.start = s1; rr.end = e1;
      bgc_re_syntax_options = 47900;
      CHECK(cmp("$[^a]|{2}?*?", &q) == NULL, "el patron patologico compila");
      CHECK(bgc_re_search(&q, "bcxba", 5, 0, 5, &rr) == -2, "...y la busqueda devuelve -2 en lugar de colgarse");
      free(q.buffer); free(q.fastmap); }
    { /* bgc_regex_*: mismo resultado que BGD2 (ver scripts/bgd3/regress/regex.prg) */
      bgc_regex_groups g; bgc_regex_piece pc[7]; char *t; const char *items[3] = { "a", "", "c" };
      CHECK(bgc_regex_search("b\\+", "aabbbcd", &g) == 2 && g.count == 1 && g.start[0] == 2 && g.end[0] == 5, "search: pos y grupo 0");
      CHECK(bgc_regex_search("zzz", "aabbbcd", &g) == -1 && g.count == 0, "search sin coincidencia");
      CHECK(bgc_regex_search("a+", "xa+y", NULL) == 1, "search: '+' es literal con la sintaxis de BGD2");
      t = bgc_regex_replace("b+", "abbbcbd", "-", NULL);
      CHECK(t && !strcmp(t, "a-c-d"), "replace: '%s'", t ? t : "(null)"); free(t);
      t = bgc_regex_replace("a|b", "cab", "<\\0>", &g);
      CHECK(t && !strcmp(t, "c<a><b>") && g.count == 1, "replace: \\0 es la coincidencia: '%s'", t ? t : "(null)"); free(t);
      t = bgc_regex_replace("(", "abc", "x", NULL);
      CHECK(t && !strcmp(t, "abc"), "replace con patron invalido: sin cambios"); free(t);
      CHECK(bgc_regex_split(",", "a,b,,c", pc, 7) == 4 && pc[2].len == 0 && pc[3].start == 5 && pc[3].len == 1, "split");
      CHECK(bgc_regex_split(",", "a,b,c,d", pc, 2) == 2 && pc[1].start == 2 && pc[1].len == 1, "split: tope de trozos");
      CHECK(bgc_regex_split("x*", "abc", pc, 7) == 5 && pc[4].len == 0, "split con coincidencias vacias: ultimo trozo vacio");
      t = bgc_regex_join("-", items, 3);
      CHECK(t && !strcmp(t, "a--c"), "join"); free(t); }
    printf("ok   regex\n");
}

/* ------------------------------------------------------------------- text */
static void test_text(void) {
    char *t;
    bgc_ctype_init();
    t = bgc_text_substr("Hola Mundo", 5, -1);      CHECK(t && !strcmp(t, "Mundo"), "substr: '%s'", t ? t : "(null)"); free(t);
    t = bgc_text_substr("Hola Mundo", -5, 3);       CHECK(t && !strcmp(t, "Mun"), "substr negativo: '%s'", t ? t : "(null)"); free(t);
    t = bgc_text_substr("abc", 10, 2);             CHECK(t && !*t, "substr fuera de rango es vacio"); free(t);
    CHECK(bgc_text_find("abcabcabc", "bc", 2) == 4 && bgc_text_find("abc", "x", 0) == -1 && bgc_text_find("abc", "c", -1) == 2, "find");
    CHECK(bgc_text_rfind("abcabcabc", "bc", 0) == 7 && bgc_text_rfind("abcabcabc", "abc", 4) == 3, "rfind: %d", (int)bgc_text_rfind("abcabcabc", "abc", 4));
    CHECK(bgc_text_rfind("a", "a", -14) == 0 && bgc_text_rfind("abcabc", "abc", -100) == 3, "rfind: start past the end");
    CHECK(bgc_text_rfind("abc", "", 0) == -1 && bgc_text_rfind("", "", 0) == -1 && bgc_text_rfind("", "a", -3) == -1, "rfind: empty");
    CHECK(bgc_text_rfind("ab", "abc", 0) == -1 && bgc_text_rfind("ab", "abc", -9) == -1, "rfind: longer text");
    t = bgc_text_upper("hola ñ");   CHECK(t && !strncmp(t, "HOLA ", 5), "upper"); free(t);
    t = bgc_text_lower("HoLa");     CHECK(t && !strcmp(t, "hola"), "lower"); free(t);
    t = bgc_text_strip(" \t x y \n"); CHECK(t && !strcmp(t, "x y"), "strip: '%s'", t ? t : "(null)"); free(t);
    t = bgc_text_format(1234567.891, 2, '.', ',');  CHECK(t && !strcmp(t, "1,234,567.89"), "format: '%s'", t ? t : "(null)"); free(t);
    t = bgc_text_format(-1234.5, 1, ',', '.');      CHECK(t && !strcmp(t, "-1.234,5"), "format europeo: '%s'", t ? t : "(null)"); free(t);
    t = bgc_text_format(1e300, 0, '.', ',');        CHECK(t && strlen(t) > 300, "format de un numero enorme no desborda"); free(t);
    CHECK(bgc_text_casecmp("abc", "ABC") == 0 && bgc_text_casecmp("abc", "abd") < 0 && bgc_text_casecmp("b", "A") > 0, "casecmp");
    t = bgc_text_pad("ab", 5, 0);   CHECK(t && !strcmp(t, "   ab"), "pad izquierda: '%s'", t ? t : "(null)"); free(t);
    t = bgc_text_pad("ab", 5, 1);   CHECK(t && !strcmp(t, "ab   "), "pad derecha: '%s'", t ? t : "(null)"); free(t);
    { const char *a = bgc_text_tok("uno,dos;tres", ",;"), *b = bgc_text_tok(NULL, ",;"), *c = bgc_text_tok(NULL, ",;");
      CHECK(a && !strcmp(a, "uno") && b && !strcmp(b, "dos") && c && !strcmp(c, "tres") && !bgc_text_tok(NULL, ",;"), "tok"); }
    printf("ok   text\n");
}

/* ------------------------------------------------------------------ endian */
static void test_endian(void) {
    unsigned char b2[2] = {1, 2}, b4[4] = {1, 2, 3, 4}, b8[8] = {1, 2, 3, 4, 5, 6, 7, 8}, arr[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    bgc_swap16(b2); bgc_swap32(b4); bgc_swap64(b8);
    CHECK(b2[0] == 2 && b2[1] == 1, "swap16");
    CHECK(b4[0] == 4 && b4[3] == 1 && b4[1] == 3, "swap32");
    CHECK(b8[0] == 8 && b8[7] == 1 && b8[3] == 5, "swap64");
    bgc_swap16(arr + 1);                                       /* acceso no alineado */
    CHECK(arr[1] == 3 && arr[2] == 2, "swap16 no alineado");
    unsigned x = 1; CHECK((*(unsigned char *)&x == 1) == (BGC_BYTEORDER == BGC_LIL_ENDIAN), "BGC_BYTEORDER coincide con el host");
    printf("ok   endian\n");
}

int main(int argc, char **argv) {
    /* Directorio de trabajo NUEVO en cada ejecucion, dentro del indicado. El test nunca borra recursivamente: no
     * reintroducir un "reset" del directorio recibido (sin argumento era el actual y arraso un arbol de trabajo). */
    mkdir(argc > 1 ? argv[1] : ".", 0755);
    snprintf(dir, sizeof dir, "%s/bgc_test_XXXXXX", argc > 1 ? argv[1] : ".");
    if (!mkdtemp(dir)) { perror(dir); return 1; }
    test_fmath();
    test_geometry();
    test_ctype();
    test_list();
    test_file_basic();
    test_file_gzip();
    test_file_text();
    test_file_fs();
    test_xfile();
    test_paths();
    test_regex();
    test_text();
    test_endian();
    printf(fails ? "\n%d FALLOS\n" : "\ntodo OK\n", fails);
    return fails != 0;
}
