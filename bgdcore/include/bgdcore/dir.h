/*
 * libbgdcore - directorios: listado con patrones, cambio/creacion/borrado. Port de bgdapps/bgdrtm/dirs.c de BGD2.
 *
 * bgc_dir_open() acepta un patron: una ruta, o una ruta cuyo ultimo componente lleva comodines (asterisco o '?').
 * En el listado:
 *   - La barra invertida se trata como '/'.  "*.*" equivale a "*".
 *   - Modo por defecto (glob): el patron no distingue mayusculas de minusculas (se expande a [aA]...).
 *   - Modo opendir (Android, Switch, PS3; -DUSE_OPENDIR): solo se admiten '*' y '?' en el ultimo componente.
 *   - Windows: FindFirstFile.
 * path es siempre el directorio (absoluto, con barra final); la ruta completa del fichero es path + filename (en BGD2 el modo opendir incluia el nombre).
 * Los codigos de retorno son los de BGD2 (inconsistentes entre funciones; ver cada una).
 */
#ifndef BGDCORE_DIR_H
#define BGDCORE_DIR_H

#include <stdint.h>
#include <time.h>
#include <bgdcore/export.h>
#include <bgdcore/file.h>

BGC_BEGIN_DECLS

#define BGC_DIR_ATTR_NORMAL     0x00000000
#define BGC_DIR_ATTR_DIRECTORY  0x00000001
#define BGC_DIR_ATTR_HIDDEN     0x00000002      /* en Unix: el nombre empieza por '.' */
#define BGC_DIR_ATTR_READONLY   0x00000004

typedef struct bgc_dir_info {
    char path[BGC_MAX_PATH];        /* directorio que contiene la entrada, absoluto y con la barra final (en BGDScript: fileinfo.path) */
    char filename[BGC_MAX_PATH];
    long attributes;
    int64_t size;
    struct tm crtime;               /* creacion; tm_mday == 0 si el sistema no la da */
    struct tm mtime;                /* ultima modificacion */
    struct tm atime;                /* ultimo acceso */
    struct tm ctime;                /* ultimo cambio de estado (no en Windows) */
} bgc_dir_info;

typedef struct bgc_dir bgc_dir;

/* Ruta completa de la entrada (path + filename) en `out`. Devuelve 0, o -1 si no cabe (out queda truncado y terminado en NUL). */
BGC_API int bgc_dir_info_fullpath(const bgc_dir_info *info, char *out, size_t size);

/* Cambia '\' por '/' (o al reves en Windows). Devuelve una copia (malloc) o NULL. */
BGC_API char *bgc_dir_path_convert(const char *path);
/* Directorio actual (malloc, nunca NULL salvo falta de memoria; cadena vacia si getcwd falla). */
BGC_API char *bgc_dir_current(void);

/* 0 on success, -1 on failure (like chdir/mkdir/rmdir), including out of memory. */
BGC_API int   bgc_dir_change(const char *dir);
BGC_API int   bgc_dir_create(const char *dir);
BGC_API int   bgc_dir_delete(const char *dir);
/* OJO, al reves que las anteriores: 1 si se borro, 0 si fallo. */
BGC_API int   bgc_dir_deletefile(const char *filename);

/* Abre un listado. NULL si el patron no encuentra nada o no se puede leer. */
BGC_API bgc_dir      *bgc_dir_open(const char *pattern);
BGC_API void          bgc_dir_close(bgc_dir *dir);                  /* acepta NULL */
/* Siguiente entrada, o NULL al terminar. El puntero es valido hasta la siguiente llamada o el cierre. Sin orden definido. */
BGC_API bgc_dir_info *bgc_dir_read(bgc_dir *dir);
BGC_API const char   *bgc_dir_path(const bgc_dir *dir);              /* el patron con que se abrio (NULL si dir es NULL) */

BGC_END_DECLS

#endif
