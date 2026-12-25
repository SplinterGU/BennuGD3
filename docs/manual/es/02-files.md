# 2. Referencia: archivos y directorios

En BGDScript estas funciones vienen de `libmod_misc`. En C están en `<bgdcore/file.h>`, `<bgdcore/dir.h>`, `<bgdcore/paths.h>` y `<bgdcore/crypt.h>`.

| Función | Qué hace |
|---|---|
| [`fopen`, `fclose`](#fopen-fclose) | Abrir y cerrar |
| [`fread`, `fwrite`](#fread-fwrite) | Datos binarios |
| [`fgets`, `fputs`](#fgets-fputs) | Líneas de texto |
| [`fseek`, `ftell`, ...](#posición) | Posición y longitud |
| [`file`](#file) | Un archivo entero como *string* |
| [`save`, `load`](#save-load) | Una variable a un archivo y de vuelta |
| [`fexists`, `fremove`, `fmove`](#fexists-fremove-fmove) | Existencia, borrado, cambio de nombre |
| [`cd`, `mkdir`, `rmdir`, `rm`](#directorios) | Directorios |
| [`glob`](#glob) | Listar archivos con un patrón |
| [`diropen`, `dirread`, `dirclose`](#diropen-dirread-dirclose) | Lo mismo, con un *handle* |
| [`get_base_path`, `get_pref_path`](#get_base_path-get_pref_path) | Carpetas especiales |
| [`crypt_...`](#cifrado) | DES y 3DES |

## Conceptos comunes

Las **rutas** son relativas a la carpeta del programa. Usa `/` como separador.

***Handles*.** En BGDScript un archivo o un directorio es un *handle* `int`, 0 si no se pudo abrir. En C es un `bgc_file *` o un `bgc_dir *`, `NULL` si falla.

**Dónde escribir.** La carpeta del programa puede ser de solo lectura (móviles, consolas, programas instalados). Guarda los datos del usuario bajo [`get_pref_path`](#get_base_path-get_pref_path).

## fopen, fclose

```
BGDScript   int fopen(string path, int mode)
C           bgc_file *bgc_file_open(const char *filename, const char *mode);

BGDScript   int fclose(int handle)
C           void bgc_file_close(bgc_file *fp);
```

| BGDScript | C | Abre |
|---|---|---|
| `O_READ` | `"rb0"` | para leer |
| `O_READWRITE`, `O_RDWR` | `"r+b0"` | para leer y escribir un archivo existente |
| `O_WRITE` | `"wb0"` | para escribir; el archivo se crea o se vacía |
| `O_ZREAD` | `"rb"` | un archivo comprimido, para leer |
| `O_ZWRITE` | `"wb6"` | un archivo comprimido, para escribir |

Un archivo comprimido (gzip) tiene que abrirse con `O_ZREAD` (BGDScript) / `"rb"` (C): con `O_READ` (BGDScript) / `"rb0"` (C) recibes los bytes comprimidos, sin ningún error.

```bgd
int f = fopen("data.txt", O_WRITE);
say(f != 0);                              // 1
fclose(f);
say(fopen("missing.txt", O_READ));        // 0
```

```c
bgc_file *f = bgc_file_open("data.txt", "wb0");
printf("%d\n", f != NULL);                // 1
bgc_file_close(f);
printf("%d\n", bgc_file_open("missing.txt", "rb0") != NULL);    // 0
```

## fread, fwrite

```
BGDScript   int fwrite(int handle, variable)
            int fread(int handle, variable)
            int fwrite(pointer data, int bytes, int handle)
            int fread(pointer data, int bytes, int handle)
C           int bgc_file_write(bgc_file *fp, const void *buffer, int len);
            int bgc_file_read(bgc_file *fp, void *buffer, int len);
```

La primera forma escribe o lee una variable entera (un número, un *array*, una estructura, *strings* incluidas). La segunda mueve bytes en bruto, y **recibe el *handle* al final**. Las dos devuelven el número de bytes.

En C hay además funciones para cada tamaño de entero, como `bgc_file_writeSint32` y `bgc_file_readUint16A`, que mantienen el mismo orden de bytes en todas las plataformas.

```bgd
int score = 1200, back;
int f = fopen("score.dat", O_WRITE);
say(fwrite(f, score));                    // 8
fclose(f);
f = fopen("score.dat", O_READ);
say(fread(f, back));                      // 8
say(back);                                // 1200
fclose(f);
```

```c
int64_t score = 1200, back = 0;
bgc_file *f = bgc_file_open("score.dat", "wb0");
printf("%d\n", bgc_file_writeSint64(f, &score));    // 8
bgc_file_close(f);
f = bgc_file_open("score.dat", "rb0");
printf("%d\n", bgc_file_readSint64(f, &back));      // 8
printf("%d\n", (int)back);                          // 1200
bgc_file_close(f);
```

## fgets, fputs

```
BGDScript   int fputs(int handle, string s)
C           int bgc_file_puts(bgc_file *fp, const char *buffer);

BGDScript   string fgets(int handle)
C           int bgc_file_gets(bgc_file *fp, char *buffer, int len);
```

`fputs` escribe una *string* y, si no termina en salto de línea, añade `\r\n`. `fgets` devuelve la línea siguiente sin el salto, y `""` al final del archivo.

En C, `bgc_file_puts` escribe solo la *string*, y `bgc_file_gets` conserva el salto de línea y devuelve la longitud, 0 al final.

```bgd
int f = fopen("lines.txt", O_WRITE);
fputs(f, "one");
fputs(f, "two\n");
fclose(f);
f = fopen("lines.txt", O_READ);
say(fgets(f));                            // one
say(fgets(f));                            // two
fclose(f);
```

```c
bgc_file *f = bgc_file_open("lines.txt", "wb0");
bgc_file_puts(f, "one\r\n");
bgc_file_puts(f, "two\n");
bgc_file_close(f);

char line[256];
f = bgc_file_open("lines.txt", "rb0");
while (bgc_file_gets(f, line, sizeof(line))) {
    line[strcspn(line, "\r\n")] = 0;
    puts(line);                           // uno dos
}
bgc_file_close(f);
```

## Posición

```
BGDScript   int fseek(int handle, int offset, int from)   C   int bgc_file_seek(bgc_file *fp, long pos, int where);
            int ftell(int handle)                             long bgc_file_pos(bgc_file *fp);
            frewind(int handle)                               void bgc_file_rewind(bgc_file *fp);
            int flength(int handle)                           long bgc_file_size(bgc_file *fp);
            int feof(int handle)                              int bgc_file_eof(bgc_file *fp);
            int fflush(int handle)                            int bgc_file_flush(bgc_file *fp);
```

`from` es `SEEK_SET` (BGDScript) / `SEEK_SET` (C, `<stdio.h>`) (principio), `SEEK_CUR` (BGDScript) / `SEEK_CUR` (C, `<stdio.h>`) (posición actual) o `SEEK_END` (BGDScript) / `SEEK_END` (C, `<stdio.h>`). `fseek` devuelve 0 si funciona. `feof` solo es verdadero después de que una lectura haya llegado al final.

```bgd
int f = fopen("abc.txt", O_WRITE);
fputs(f, "abc\n");
fclose(f);
f = fopen("abc.txt", O_READ);
say(flength(f));                          // 4
say(fseek(f, 2, SEEK_SET));               // 0
say(ftell(f));                            // 2
fclose(f);
```

```c
bgc_file *f = bgc_file_open("abc.txt", "wb0");
bgc_file_puts(f, "abc\n");
bgc_file_close(f);
f = bgc_file_open("abc.txt", "rb0");
printf("%d\n", (int)bgc_file_size(f));              // 4
printf("%d\n", bgc_file_seek(f, 2, SEEK_SET));      // 0
printf("%d\n", (int)bgc_file_pos(f));               // 2
bgc_file_close(f);
```

## file

```
BGDScript   string file(string path)
C           no BGD3 function
```

Devuelve el contenido de un archivo de texto, o `""` si no se puede abrir.

```bgd
int f = fopen("note.txt", O_WRITE);
fputs(f, "hello");
fclose(f);
say(trim(file("note.txt")));              // hello
```

```c
bgc_file *f = bgc_file_open("note.txt", "wb0");
bgc_file_puts(f, "hello");
bgc_file_close(f);

f = bgc_file_open("note.txt", "rb0");
long size = bgc_file_size(f);
char *text = calloc(size + 1, 1);
bgc_file_read(f, text, (int)size);
bgc_file_close(f);
puts(text);                               // hello
free(text);
```

## save, load

```
BGDScript   int save(string path, variable)
            int load(string path, variable)
C           sin funciones de BGD3: abre el archivo y escribe cada campo
```

Escriben una variable entera en un archivo y la leen de vuelta, con sus *strings*. Devuelven el número de bytes, 0 si el archivo no se puede abrir. La variable debe tener la misma declaración al cargarla.

```bgd
int table[2] = 30, 10, 20;
int copy[2];
say(save("table.dat", table));            // 24
say(load("table.dat", copy));             // 24
say(copy[0] + " " + copy[2]);             // 30 20
```

```c
int64_t table[3] = { 30, 10, 20 }, copy[3];
bgc_file *f = bgc_file_open("table.dat", "wb0");
printf("%d\n", bgc_file_writeSint64A(f, table, 3) * 8);    // 24
bgc_file_close(f);
f = bgc_file_open("table.dat", "rb0");
printf("%d\n", bgc_file_readSint64A(f, copy, 3) * 8);      // 24
bgc_file_close(f);
printf("%d %d\n", (int)copy[0], (int)copy[2]);             // 30 20
```

## fexists, fremove, fmove

```
BGDScript   int fexists(string path)              C   int bgc_file_exists(const char *filename);
            int fremove(string path)                  int bgc_file_remove(const char *filename);
            int fmove(string from, string to)         int bgc_file_move(const char *source_file, const char *target_file);
```

`fexists` devuelve 1 si el archivo existe. `fremove` borra un archivo y `fmove` lo renombra o mueve; las dos devuelven 0 si funcionan.

```bgd
if (fexists("old.sav"))
    fmove("old.sav", "new.sav");
end
fremove("temp.dat");
```

```c
if (bgc_file_exists("old.sav"))
    bgc_file_move("old.sav", "new.sav");
bgc_file_remove("temp.dat");
```

## Directorios

```
BGDScript   string cd()                           C   char *bgc_dir_current(void);
            int cd(string path)                       int bgc_dir_change(const char *dir);
            int mkdir(string path)                    int bgc_dir_create(const char *dir);
            int rmdir(string path)                    int bgc_dir_delete(const char *dir);
            int rm(string path)                       int bgc_dir_deletefile(const char *filename);
```

`cd()` devuelve el directorio actual (libéralo con `free` en C); `cd(path)`, o `chdir`, lo cambia. `rmdir` elimina un directorio vacío y `rm` un archivo.

`cd`, `mkdir` y `rmdir` devuelven 0 si funcionan y -1 si no. **`rm` es al revés**: 1 si borró el archivo, 0 si no.

```bgd
say(mkdir("saves"));                      // 0
say(mkdir("saves"));                      // -1
say(cd("saves"));                         // 0
say(cd("nowhere"));                       // -1
```

```c
printf("%d\n", bgc_dir_create("saves"));      // 0
printf("%d\n", bgc_dir_create("saves"));      // -1
printf("%d\n", bgc_dir_change("saves"));      // 0
printf("%d\n", bgc_dir_change("nowhere"));    // -1
```

## glob

```
BGDScript   string glob(string pattern)
C           bgc_dir_open + bgc_dir_read
```

Funciona como un «siguiente elemento»: cada llamada con el mismo patrón devuelve el siguiente nombre que coincide, y `""` cuando no quedan. Los datos de esa entrada quedan en la global `fileinfo`:

| Campo | Contenido |
|---|---|
| `path`, `name` | carpeta (absoluta, terminada en `/`) y nombre |
| `directory`, `hidden`, `readonly` | 1 o 0 |
| `size` | bytes |
| `created`, `modified`, `accessed`, `statechg` | fecha como texto |

Las entradas llegan sin ningún orden concreto, y `*` incluye `.` y `..`.

Una vez que ha devuelto `""`, el mismo patrón sigue devolviendo `""`; para volver a listar una carpeta usa [`diropen`](#diropen-dirread-dirclose).

`modified` es la fecha del último cambio del contenido. `created` es la fecha en que se creó el archivo: la dan Windows, macOS y Linux (donde el núcleo y el sistema de archivos la registran). `statechg` no está disponible en Windows. Una fecha no disponible queda vacía.

```bgd
mkdir("maps");
int f = fopen("maps/one.map", O_WRITE);
fclose(f);
string name = glob("maps/*.map");
while (name != "")
    say(name + " " + fileinfo.size);      // one.map 0
    name = glob("maps/*.map");
end
```

```c
bgc_dir_create("maps");
bgc_file_close(bgc_file_open("maps/one.map", "wb0"));
bgc_dir *d = bgc_dir_open("maps/*.map");
bgc_dir_info *info;
while (d && (info = bgc_dir_read(d)))
    printf("%s %ld\n", info->filename, info->size);    // one.map 0
bgc_dir_close(d);
```

## diropen, dirread, dirclose

```
BGDScript   int diropen(string pattern)           C   bgc_dir *bgc_dir_open(const char *pattern);
            string dirread(int handle)                bgc_dir_info *bgc_dir_read(bgc_dir *dir);
            int dirclose(int handle)                  void bgc_dir_close(bgc_dir *dir);
```

Como `glob`, con un *handle*, de modo que una carpeta puede listarse otra vez. `diropen` devuelve 0 si nada coincide. `dirread` rellena `fileinfo`. En C la entrada vale hasta la siguiente llamada.

```bgd
mkdir("music");
int f = fopen("music/theme.ogg", O_WRITE);
fclose(f);
int d = diropen("music/*.ogg");
string name = dirread(d);
while (name != "")
    say(name);                            // theme.ogg
    name = dirread(d);
end
dirclose(d);
```

```c
bgc_dir_create("music");
bgc_file_close(bgc_file_open("music/theme.ogg", "wb0"));
bgc_dir *d = bgc_dir_open("music/*.ogg");
bgc_dir_info *info;
while (d && (info = bgc_dir_read(d)))
    puts(info->filename);                 // theme.ogg
bgc_dir_close(d);
```

## get_base_path, get_pref_path

```
BGDScript   string get_base_path()
C           char *bgc_path_base(void);

BGDScript   string get_pref_path(string organization, string application)
C           char *bgc_path_pref(const char *organization, const char *application);
```

`get_base_path` es la carpeta del ejecutable. `get_pref_path` es la carpeta de los datos de usuario de tu programa; se crea si hace falta. Las dos terminan en separador. En C libéralas con `free`.

En PS3 `get_pref_path` es una carpeta de los datos guardados de la consola, `/dev_hdd0/home/<usuario>/savedata/<TITLEID>-<APLICACIÓN>/`. Aparece en la lista de datos guardados, con la aplicación como título y la organización como subtítulo. En el nombre de la carpeta la aplicación va en mayúsculas, conserva solo letras, cifras, `_` y `-`, y el nombre completo se corta a los 31 caracteres; la organización no forma parte de él. `<TITLEID>` es el del paquete instalado (`ps3_title_id`), o `BGD3` si el programa no está instalado. Si la carpeta no se puede crear, el resultado es una cadena vacía en BGDScript y `NULL` en C.

```bgd
string folder = get_pref_path("MyStudio", "MyGame");
int f = fopen(folder + "settings.dat", O_WRITE);
```

```c
char *folder = bgc_path_pref("MyStudio", "MyGame");
char path[BGC_MAX_PATH];
snprintf(path, sizeof(path), "%ssettings.dat", folder ? folder : "");
free(folder);
```

## Cifrado

```
BGDScript   pointer crypt_new(int method, byte pointer key)
C           bgc_crypt *bgc_crypt_create(int method, const void *key);

BGDScript   int crypt_encrypt(pointer crypt, pointer in, pointer out, int blocks)
C           int bgc_crypt_encrypt(const bgc_crypt *c, const void *in, void *out, int64_t blocks);

BGDScript   int crypt_decrypt(pointer crypt, pointer in, pointer out, int blocks)
C           int bgc_crypt_decrypt(const bgc_crypt *c, const void *in, void *out, int64_t blocks);

BGDScript   int crypt_encrypt(int method, pointer key, pointer in, pointer out, int blocks)
            int crypt_decrypt(int method, pointer key, pointer in, pointer out, int blocks)
C           int bgc_crypt_data(int method, const void *key, const void *in, void *out, int64_t blocks, int encrypt);

BGDScript   int crypt_del(pointer crypt)
C           void bgc_crypt_destroy(bgc_crypt *c);
```

`method` es `CRYPT_DES` (clave de 8 bytes) o `CRYPT_3DES` (24 bytes); en C, `BGC_CRYPT_DES` y `BGC_CRYPT_3DES`. Los datos se procesan en bloques de 8 bytes. `in` y `out` pueden ser el mismo. Devuelven 0 si funcionan, -1 si no.

DES es antiguo: úsalo para ocultar datos de una mirada casual, no para proteger nada valioso.

```bgd
byte key[7] = 1, 2, 3, 4, 5, 6, 7, 8;
byte data[7] = 65, 66, 67, 68, 69, 70, 71, 72;
say(crypt_encrypt(CRYPT_DES, &key, &data, &data, 1));    // 0
say(crypt_decrypt(CRYPT_DES, &key, &data, &data, 1));    // 0
say(chr(data[0]) + chr(data[7]));                        // AH
```

```c
unsigned char key[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
unsigned char data[8] = "ABCDEFG";
printf("%d\n", bgc_crypt_data(BGC_CRYPT_DES, key, data, data, 1, 1));    // 0
printf("%d\n", bgc_crypt_data(BGC_CRYPT_DES, key, data, data, 1, 0));    // 0
printf("%c%c\n", data[0], data[6]);                                      // AG
```

## Ejemplo

Guarda la mejor puntuación entre ejecuciones.

```bgd
import "libmod_misc";

private
    int best;
end

begin
    load("best.dat", best);
    say("best " + best);
    best = max(best, 1500);
    save("best.dat", best);
    best = 0;
    load("best.dat", best);
    say("saved " + best);
end
```

El mismo programa en C:

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

static int64_t read_best(void) {
    int64_t best = 0;
    bgc_file *f = bgc_file_open("best.dat", "rb0");
    if (f) {
        bgc_file_readSint64(f, &best);
        bgc_file_close(f);
    }
    return best;
}

int main(void) {
    int64_t best = read_best();
    printf("best %d\n", (int)best);
    if (best < 1500) best = 1500;

    bgc_file *f = bgc_file_open("best.dat", "wb0");
    if (f) {
        bgc_file_writeSint64(f, &best);
        bgc_file_close(f);
    }
    printf("saved %d\n", (int)read_best());
    return 0;
}
```
