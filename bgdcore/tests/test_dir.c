/*
 * libbgdcore - tests de directorios (bgc_dir_*). Solo usa la API de bgdcore, asi que compila igual en POSIX y Windows.
 * Se ejecuta en cada modo: glob (por defecto), opendir (-DUSE_OPENDIR) y Windows (bajo wine).
 * Uso: test_dir <directorio de trabajo (se crea)>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <bgdcore/dir.h>
#include <bgdcore/file.h>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char W[1024];
static char *P(const char *rel) { static char b[8][2048]; static int k; k = (k + 1) & 7; snprintf(b[k], sizeof b[k], "%s/%s", W, rel); return b[k]; }

static void touch(const char *rel, const char *data) {
    bgc_file *f = bgc_file_open(P(rel), "wb0");
    if (!f) { printf("no se puede crear %s\n", P(rel)); exit(2); }
    if (data) bgc_file_write(f, data, (int)strlen(data));
    bgc_file_close(f);
}

/* Lista los nombres de un patron en una cadena "|a|b|" (ignora . y ..); devuelve el numero de entradas */
static int list(const char *pattern, char *out, size_t sz, bgc_dir_info *keep, const char *keep_name) {
    bgc_dir *d = bgc_dir_open(pattern); int n = 0; bgc_dir_info *e;
    snprintf(out, sz, "|");
    if (!d) return -1;
    while ((e = bgc_dir_read(d))) {
        if (!strcmp(e->filename, ".") || !strcmp(e->filename, "..")) continue;
        strncat(out, e->filename, sz - strlen(out) - 2); strncat(out, "|", sz - strlen(out) - 1); n++;
        if (keep && keep_name && !strcmp(e->filename, keep_name)) *keep = *e;
    }
    bgc_dir_close(d);
    return n;
}

int main(int argc, char **argv) {
    char out[4096]; bgc_dir_info info; memset(&info, 0, sizeof info);
    snprintf(W, sizeof W, "%s", argc > 1 ? argv[1] : "dirtest");
    for (char *c = W; *c; c++) if (*c == '\\') *c = '/';

    /* ---- crear / borrar ---- */
    bgc_dir_delete(P("sub")); bgc_dir_deletefile(P("sub/x.txt"));            /* limpieza de ejecuciones previas */
    bgc_dir_create(W);
    CHECK(bgc_dir_create(P("sub")) == 0, "crear sub");
    CHECK(bgc_dir_create(P("sub")) == -1, "crear uno que ya existe: -1");
    touch("a.txt", "hello"); touch("b.TXT", "x"); touch("c.dat", NULL); touch(".hidden", "h"); touch("sub/x.txt", "xx");

    /* ---- listados ---- */
    int n = list(P("*"), out, sizeof out, &info, "a.txt");
    CHECK(n >= 5 && strstr(out, "|a.txt|") && strstr(out, "|b.TXT|") && strstr(out, "|c.dat|") && strstr(out, "|sub|") && strstr(out, "|.hidden|"),
          "listado de '*' (n=%d): %s", n, out);
    CHECK(info.size == 5 && info.attributes == BGC_DIR_ATTR_NORMAL, "tamano 5 y atributos normales de a.txt (size=%ld attr=%ld)", (long) info.size, info.attributes);
    size_t fl = strlen(info.path);
    /* path = directory with a trailing slash, also in opendir mode; the full path is fullpath + filename */
    CHECK(fl > 0 && (info.path[fl - 1] == '/' || info.path[fl - 1] == '\\') && strstr(info.path, "dirtest") != NULL, "path = directorio con barra final: '%s'", info.path);

    {
        char full[BGC_MAX_PATH * 2], tiny[4];
        CHECK(bgc_dir_info_fullpath(&info, full, sizeof full) == 0 && strlen(full) == strlen(info.path) + strlen(info.filename) &&
              !strcmp(full + strlen(info.path), "a.txt"), "bgc_dir_info_fullpath = path + filename: '%s'", full);
        CHECK(bgc_dir_info_fullpath(&info, tiny, sizeof tiny) == -1 && strlen(tiny) < sizeof tiny, "bgc_dir_info_fullpath: no cabe");
    }

    n = list(P("*.txt"), out, sizeof out, NULL, NULL);
    CHECK(n == 2 && strstr(out, "|a.txt|") && strstr(out, "|b.TXT|") && !strstr(out, "c.dat"), "'*.txt' no distingue mayusculas (n=%d): %s", n, out);
    n = list(P("c.dat"), out, sizeof out, NULL, NULL);
    CHECK(n == 1 && !strcmp(out, "|c.dat|"), "nombre exacto: %s", out);
    n = list(P("*.*"), out, sizeof out, NULL, NULL);
    CHECK(n >= 5 && strstr(out, "|c.dat|") && strstr(out, "|sub|"), "'*.*' equivale a '*' (n=%d): %s", n, out);

    { char pat[2048], *c; snprintf(pat, sizeof pat, "%s\\sub\\*", W); for (c = pat; *c; c++) if (*c == '/' && c > pat + strlen(W)) *c = '\\';
      n = list(pat, out, sizeof out, NULL, NULL);
      CHECK(n == 1 && !strcmp(out, "|x.txt|"), "barras invertidas en el patron: %s", out); }

    memset(&info, 0, sizeof info);
    list(P("*"), out, sizeof out, &info, "sub");
    CHECK(info.attributes & BGC_DIR_ATTR_DIRECTORY, "sub es directorio (attr=%ld)", info.attributes);
    memset(&info, 0, sizeof info);
    list(P("*"), out, sizeof out, &info, ".hidden");
#ifndef _WIN32      /* en Windows "oculto" es un atributo del sistema de ficheros, no el punto del nombre */
    CHECK(info.attributes & BGC_DIR_ATTR_HIDDEN, ".hidden es oculto (attr=%ld)", info.attributes);
#endif
    CHECK(info.mtime.tm_year >= 100, "fecha de modificacion plausible (tm_year=%d)", info.mtime.tm_year);

    /* ---- muchos ficheros ---- */
    { char name[64];
      for (int i = 0; i < 300; i++) { snprintf(name, sizeof name, "sub/m%03d.bin", i); touch(name, NULL); }
      bgc_dir *d = bgc_dir_open(P("sub/m*.bin")); int cnt = 0; while (d && bgc_dir_read(d)) cnt++; bgc_dir_close(d);
      CHECK(cnt == 300, "300 ficheros (%d)", cnt);
      for (int i = 0; i < 300; i++) { snprintf(name, sizeof name, "sub/m%03d.bin", i); bgc_dir_deletefile(P(name)); }
    }

    /* ---- robustez ---- */
    CHECK(bgc_dir_open(P("no_existe/seguro/*")) == NULL, "directorio inexistente: NULL");
    CHECK(bgc_dir_open(NULL) == NULL, "NULL");
    bgc_dir_close(NULL); CHECK(bgc_dir_read(NULL) == NULL, "read(NULL)");
    { bgc_dir *d = bgc_dir_open("abcdefghijklmnopqrstuvwxyz");        /* letters-only pattern, glob mode */
      if (d) bgc_dir_close(d);
      CHECK(1, "ruta de solo letras sin desbordar"); }
    { bgc_dir *d = bgc_dir_open(P("*")); int cnt = 0; while (bgc_dir_read(d)) cnt++;
      CHECK(bgc_dir_read(d) == NULL && cnt > 0, "tras el final read devuelve NULL"); bgc_dir_close(d); }

    /* ---- cwd ---- */
    char *cwd0 = bgc_dir_current(); CHECK(cwd0 && *cwd0, "dir_current");
    CHECK(bgc_dir_change(P("sub")) == 0, "chdir sub");
    char *cwd1 = bgc_dir_current(); CHECK(cwd1 && strstr(cwd1, "sub") != NULL, "estamos en sub: %s", cwd1 ? cwd1 : "(null)");
    n = list("*", out, sizeof out, NULL, NULL);
    CHECK(n == 1 && !strcmp(out, "|x.txt|"), "listado relativo al cwd: %s", out);
    CHECK(bgc_dir_change(cwd0) == 0, "volver");
    CHECK(bgc_dir_change("/no/existe/de/ninguna/manera") == -1, "chdir inexistente: -1");
    free(cwd0); free(cwd1);

    { char *c = bgc_dir_path_convert("a\\b/c\\d");
      CHECK(c && strchr(c, BGC_PATH_CHAR_ISEP) == NULL, "path_convert: %s", c ? c : "(null)"); free(c); }

    /* ---- borrar ---- */
    CHECK(bgc_dir_deletefile(P("sub/x.txt")) == 1 && bgc_dir_deletefile(P("sub/x.txt")) == 0, "deletefile: 1 y luego 0");
    CHECK(bgc_dir_delete(P("sub")) == 0 && bgc_dir_delete(P("sub")) == -1, "delete: 0 y luego -1");
    bgc_dir_deletefile(P("a.txt")); bgc_dir_deletefile(P("b.TXT")); bgc_dir_deletefile(P("c.dat")); bgc_dir_deletefile(P(".hidden"));

#ifdef _WIN32
    const char *mode = "windows";
#elif defined USE_OPENDIR
    const char *mode = "opendir";
#else
    const char *mode = "glob";
#endif
    if (fails) printf("\n%d FALLOS (modo %s)\n", fails, mode); else printf("ok   dir (modo %s)\n", mode);
    return fails != 0;
}
