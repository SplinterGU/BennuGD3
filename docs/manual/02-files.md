# 2. Reference: files and directories

In BGDScript these functions come from `libmod_misc`. In C they are in `<bgdcore/file.h>`, `<bgdcore/dir.h>`, `<bgdcore/paths.h>` and `<bgdcore/crypt.h>`.

| Function | What it does |
|---|---|
| [`fopen`, `fclose`](#fopen-fclose) | Open and close |
| [`fread`, `fwrite`](#fread-fwrite) | Binary data |
| [`fgets`, `fputs`](#fgets-fputs) | Lines of text |
| [`fseek`, `ftell`, ...](#position) | Position and length |
| [`file`](#file) | A whole file as a string |
| [`save`, `load`](#save-load) | A variable to a file and back |
| [`fexists`, `fremove`, `fmove`](#fexists-fremove-fmove) | Existence, removal, renaming |
| [`cd`, `mkdir`, `rmdir`, `rm`](#directories) | Directories |
| [`glob`](#glob) | List files with a pattern |
| [`diropen`, `dirread`, `dirclose`](#diropen-dirread-dirclose) | The same, with a handle |
| [`get_base_path`, `get_pref_path`](#get_base_path-get_pref_path) | Special folders |
| [`crypt_...`](#encryption) | DES and 3DES |

## Common concepts

**Paths** are relative to the folder of the program. Use `/` as separator.

**Handles.** In BGDScript a file or a directory is an `int` handle, 0 if it could not be opened. In C it is a `bgc_file *` or a `bgc_dir *`, `NULL` on failure.

**Where to write.** The folder of the program may be read-only (mobiles, consoles, installed programs). Save user data under [`get_pref_path`](#get_base_path-get_pref_path).

## fopen, fclose

```
BGDScript   int fopen(string path, int mode)
C           bgc_file *bgc_file_open(const char *filename, const char *mode);

BGDScript   int fclose(int handle)
C           void bgc_file_close(bgc_file *fp);
```

| BGDScript | C | Opens |
|---|---|---|
| `O_READ` | `"rb0"` | to read |
| `O_READWRITE`, `O_RDWR` | `"r+b0"` | to read and write an existing file |
| `O_WRITE` | `"wb0"` | to write; the file is created or emptied |
| `O_ZREAD` | `"rb"` | a compressed file, to read |
| `O_ZWRITE` | `"wb6"` | a compressed file, to write |

A compressed file (gzip) has to be opened with `O_ZREAD` (BGDScript) / `"rb"` (C): with `O_READ` (BGDScript) / `"rb0"` (C) you get the compressed bytes, without any error.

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

The first form writes or reads a whole variable (a number, an array, a structure, strings included). The second one moves raw bytes, and **takes the handle last**. Both return the number of bytes.

In C there are also functions for each integer size, such as `bgc_file_writeSint32` and `bgc_file_readUint16A`, which keep the same byte order on every platform.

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

`fputs` writes a string and, if it does not end with a line break, adds `\r\n`. `fgets` returns the next line without the line break, and `""` at the end of the file.

In C, `bgc_file_puts` writes only the string, and `bgc_file_gets` keeps the line break and returns the length, 0 at the end.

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
    puts(line);                           // one two
}
bgc_file_close(f);
```

## Position

```
BGDScript   int fseek(int handle, int offset, int from)   C   int bgc_file_seek(bgc_file *fp, long pos, int where);
            int ftell(int handle)                             long bgc_file_pos(bgc_file *fp);
            frewind(int handle)                               void bgc_file_rewind(bgc_file *fp);
            int flength(int handle)                           long bgc_file_size(bgc_file *fp);
            int feof(int handle)                              int bgc_file_eof(bgc_file *fp);
            int fflush(int handle)                            int bgc_file_flush(bgc_file *fp);
```

`from` is `SEEK_SET` (BGDScript) / `SEEK_SET` (C, `<stdio.h>`) (start), `SEEK_CUR` (BGDScript) / `SEEK_CUR` (C, `<stdio.h>`) (current position) or `SEEK_END` (BGDScript) / `SEEK_END` (C, `<stdio.h>`). `fseek` returns 0 if it succeeds. `feof` is true only after a read has reached the end.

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

Returns the content of a text file, or `""` if it cannot be opened.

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
C           no BGD3 functions: open the file and write each field
```

Write a whole variable to a file and read it back, with its strings. They return the number of bytes, 0 if the file cannot be opened. The variable must have the same declaration when it is loaded.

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

`fexists` returns 1 if the file exists. `fremove` deletes a file and `fmove` renames or moves it; both return 0 if they succeed.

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

## Directories

```
BGDScript   string cd()                           C   char *bgc_dir_current(void);
            int cd(string path)                       int bgc_dir_change(const char *dir);
            int mkdir(string path)                    int bgc_dir_create(const char *dir);
            int rmdir(string path)                    int bgc_dir_delete(const char *dir);
            int rm(string path)                       int bgc_dir_deletefile(const char *filename);
```

`cd()` returns the current directory (release it with `free` in C); `cd(path)`, also `chdir`, changes it. `rmdir` removes an empty directory and `rm` a file.

`cd`, `mkdir` and `rmdir` return 0 if they succeed and -1 if not. **`rm` is the opposite**: 1 if it deleted the file, 0 if not.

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

Works as a "next item": each call with the same pattern returns the next name that matches, and `""` when there are no more. The data of that entry is left in the global `fileinfo`:

| Field | Content |
|---|---|
| `path`, `name` | folder (absolute, ending in `/`) and name |
| `directory`, `hidden`, `readonly` | 1 or 0 |
| `size` | bytes |
| `created`, `modified`, `accessed`, `statechg` | date as text |

The entries come in no particular order, and `*` includes `.` and `..`.

Once it has returned `""`, the same pattern keeps returning `""`; to list a folder again, use [`diropen`](#diropen-dirread-dirclose).

`modified` is the date of the last change of the contents. `created` is the date the file was created: Windows, macOS and Linux (where the kernel and the file system record it) give it. `statechg` is not available on Windows. A date that is not available is empty.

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

Like `glob`, with a handle, so a folder can be listed again. `diropen` returns 0 if nothing matches. `dirread` fills `fileinfo`. In C the entry is valid until the next call.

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

`get_base_path` is the folder of the executable. `get_pref_path` is the folder for the user data of your program; it is created if needed. Both end with a separator. In C release them with `free`.

On PS3 `get_pref_path` is a folder of the console's saved data, `/dev_hdd0/home/<user>/savedata/<TITLEID>-<APPLICATION>/`. It appears in the saved data list, with the application as title and the organization as subtitle. In the name of the folder the application is written in capitals, keeps only letters, digits, `_` and `-`, and the whole name is cut at 31 characters; the organization is not part of it. `<TITLEID>` is that of the installed package (`ps3_title_id`), or `BGD3` for a program that is not installed. If the folder cannot be created, the result is an empty string in BGDScript and `NULL` in C.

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

## Encryption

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

`method` is `CRYPT_DES` (key of 8 bytes) or `CRYPT_3DES` (24 bytes); in C, `BGC_CRYPT_DES` and `BGC_CRYPT_3DES`. Data is processed in blocks of 8 bytes. `in` and `out` can be the same. Return 0 if it succeeds, -1 if not.

DES is old: use it to hide data from a casual look, not to protect anything valuable.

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

## Example

Keeps a high score between runs.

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

The same program in C:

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
