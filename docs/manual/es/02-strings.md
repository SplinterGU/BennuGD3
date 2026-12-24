# 2. Referencia: *strings*

Funciones de texto. En BGDScript vienen de `libmod_misc`. En C están en `<bgdcore/text.h>`, `<bgdcore/strregex.h>` y `<bgdcore/xctype.h>`; donde BGD3 no tiene función, usa la biblioteca de C.

| Función | Qué hace |
|---|---|
| [Texto UTF-8](#texto-utf-8) | Acentos, otros caracteres y nombres de archivo |
| [`len`](#len) | Longitud |
| [`substr`](#substr) | Parte de una *string* |
| [`find`, `rfind`](#find-rfind) | Posición de un texto |
| [`ucase`, `lcase`](#ucase-lcase) | Mayúsculas y minúsculas |
| [`strcasecmp`](#strcasecmp) | Comparar sin distinguirlas |
| [`trim`](#trim) | Quitar los espacios de alrededor |
| [`lpad`, `rpad`](#lpad-rpad) | Rellenar hasta un ancho |
| [`strrev`](#strrev) | Invertir |
| [`itoa`, `ftoa`, `atoi`, `atof`](#itoa-ftoa-atoi-atof) | Números y texto |
| [`format`](#format) | Número con separador de millares |
| [`asc`, `chr`](#asc-chr) | Caracteres y sus códigos |
| [`utf8_to_latin1`, `latin1_to_utf8`](#utf8_to_latin1-latin1_to_utf8) | Convertir desde y hacia UTF-8 |
| [`utf8_len`, `utf8_substr`, `utf8_find`, `utf8_rfind`, `utf8_asc`, `utf8_chr`, `utf8_ucase`, `utf8_lcase`, `utf8_lpad`, `utf8_rpad`, `utf8_strrev`, `utf8_strtok`](#utf8_len-utf8_substr-utf8_find-utf8_rfind-utf8_asc-utf8_chr-utf8_ucase-utf8_lcase-utf8_lpad-utf8_rpad-utf8_strrev-utf8_strtok) | Texto por caracteres, en UTF-8 |
| [`isalpha`, ..., `toupper`](#funciones-de-caracteres) | Clasificar y convertir caracteres |
| [`strtok`](#strtok) | Cortar en palabras |
| [`split`, `join`](#split-join) | De *string* a *array* y al revés |
| [`regex`](#regex) | Buscar con una expresión regular |
| [`regex_replace`](#regex_replace) | Sustituir con una expresión regular |
| [`string_new_array`, ...](#arrays-de-strings) | *Arrays* de *strings* de tamaño variable |

## Conceptos comunes

**Caracteres.** Un carácter es un byte (ISO 8859-1), y la primera posición es la 0. `s[i]` es el carácter de la posición `i`; una `i` negativa cuenta desde el final, así que `s[-1]` es el último. `+` concatena y `==`, `<`, ... comparan, como se describe en [1.3](01-language.md#13-tipos).

**Barras invertidas.** En una *string* de BGDScript `\` inicia un escape, así que escribe `\\` para tener una barra invertida. Esto importa en las expresiones regulares.

**En C.** Una *string* es un `char *`. Las funciones `bgc_text_...` y `bgc_regex_...` que devuelven una *string* nueva la reservan: libérala con `free`. Llama a `bgc_init` antes de usar las funciones que dependen de mayúsculas y minúsculas.

## Texto UTF-8

> **Advertencia.** Para trabajar en UTF-8 pon `#pragma NO_DECODE_UTF8_STRINGS` al principio del programa. Sin él, el compilador convierte los literales a Latin-1: `€`, el griego, el cirílico, los emojis y cualquier otro carácter que no esté en Latin-1 **se pierden** (pasan a `?`, y el compilador avisa), y un literal con acentos no es igual al mismo texto leído de un archivo.

Una *string* es una secuencia de bytes. Lo que contiene depende de su origen:

| Origen | Codificación |
|---|---|
| Literales del programa | Latin-1: el compilador los convierte desde UTF-8 |
| Literales con `#pragma NO_DECODE_UTF8_STRINGS` | UTF-8, como están escritos en el `.prg` |
| Archivos, red, nombres que da el sistema | Como vengan, normalmente UTF-8 |

En UTF-8 una `ñ` ocupa 2 bytes y `€` ocupa 3. Con texto UTF-8:

- **Funciones:** usa las [`utf8_...`](#utf8_len-utf8_substr-utf8_find-utf8_rfind-utf8_asc-utf8_chr-utf8_ucase-utf8_lcase-utf8_lpad-utf8_rpad-utf8_strrev-utf8_strtok) para contar o cortar por caracteres. Las de siempre cuentan bytes: `len("año")` da 4, `substr` y `strrev` pueden partir un carácter y `ucase` puede dañarlo.
- **Concatenar, `==`, y `split` y `regex_replace` con texto fijo** funcionan como siempre, mientras los dos lados tengan la misma codificación. Un literal Latin-1 no es igual al mismo texto en UTF-8.
- **Literales y nombres de archivo:** con `#pragma NO_DECODE_UTF8_STRINGS`, al principio del programa, los literales coinciden con el texto de los archivos y con los nombres del disco, así que `fexists("canción.txt")` encuentra el archivo. Sin él, escribe `latin1_to_utf8("canción.txt")`.
- **Dibujado:** todas las fuentes dibujan UTF-8; ver [texto y fuentes](02-text.md).
- **Conversión:** [`utf8_to_latin1` y `latin1_to_utf8`](#utf8_to_latin1-latin1_to_utf8).

## len

```
BGDScript   int len(string s)          también: strlen
C           size_t strlen(const char *s);
```

Devuelve el número de caracteres.

```bgd
say(len("Hello"));                        // 5
```

```c
printf("%d\n", (int)strlen("Hello"));     // 5
```

## substr

```
BGDScript   string substr(string s, int first)
            string substr(string s, int first, int count)
C           char *bgc_text_substr(const char *s, int first, int len);
```

Devuelve `count` caracteres desde la posición `first`, o todo el resto sin `count`. Un `first` negativo cuenta desde el final. Una posición o una cantidad que se sale de la *string* se recorta a lo que existe.

Una cantidad negativa deja caracteres fuera al final, y **los dos lenguajes cuentan distinto**: en BGDScript `-n` deja fuera `n` caracteres; en C, `-1` significa «hasta el final» y `-n` deja fuera `n - 1`.

```bgd
say(substr("Hello World", 6));            // World
say(substr("Hello World", 0, 5));         // Hello
say(substr("Hello World", -5, 3));        // Wor
say(substr("Hello World", 0, -6));        // Hello
```

```c
char *a = bgc_text_substr("Hello World", 6, -1);
char *b = bgc_text_substr("Hello World", 0, 5);
char *c = bgc_text_substr("Hello World", -5, 3);
char *d = bgc_text_substr("Hello World", 0, -7);
puts(a);                                  // World
puts(b);                                  // Hello
puts(c);                                  // Wor
puts(d);                                  // Hello
free(a); free(b); free(c); free(d);
```

## find, rfind

```
BGDScript   int find(string s, string text)
            int find(string s, string text, int first)
C           int64_t bgc_text_find(const char *s, const char *needle, int first);

BGDScript   int rfind(string s, string text)
            int rfind(string s, string text, int first)
C           int64_t bgc_text_rfind(const char *s, const char *needle, int first);
```

`find` devuelve la posición del primer `text` a partir de `first`, y `rfind` busca hacia atrás el último. Las dos devuelven -1 si no hay ninguno, o si `text` está vacío. Sin `first`, pasa 0 en C.

- En `find`, un `first` negativo cuenta desde el final.
- En `rfind`, un `first` positivo dice a qué distancia del final empieza la búsqueda, y uno negativo da la posición: `-1` es la posición 0 y `-5` la 4.

```bgd
say(find("Hello World", "o"));            // 4
say(find("Hello World", "o", 5));         // 7
say(rfind("Hello World", "o"));           // 7
say(rfind("Hello World", "o", 5));        // 4
```

```c
printf("%d\n", (int)bgc_text_find("Hello World", "o", 0));     // 4
printf("%d\n", (int)bgc_text_find("Hello World", "o", 5));     // 7
printf("%d\n", (int)bgc_text_rfind("Hello World", "o", 0));    // 7
printf("%d\n", (int)bgc_text_rfind("Hello World", "o", 5));    // 4
```

## ucase, lcase

```
BGDScript   string ucase(string s)
C           char *bgc_text_upper(const char *s);

BGDScript   string lcase(string s)
C           char *bgc_text_lower(const char *s);
```

Devuelven una copia en mayúsculas o en minúsculas.

```bgd
say(ucase("Hello"));                      // HELLO
say(lcase("Hello"));                      // hello
```

```c
char *u = bgc_text_upper("Hello");
char *l = bgc_text_lower("Hello");
puts(u);                                  // HELLO
puts(l);                                  // hello
free(u); free(l);
```

## strcasecmp

```
BGDScript   int strcasecmp(string a, string b)
C           int bgc_text_casecmp(const char *a, const char *b);
```

Compara sin distinguir mayúsculas. Devuelve 0 si son iguales, un número negativo si `a` va antes que `b`, y uno positivo si va después.

```bgd
say(strcasecmp("Ship", "SHIP"));          // 0
```

```c
printf("%d\n", bgc_text_casecmp("Ship", "SHIP"));    // 0
```

## trim

```
BGDScript   string trim(string s)
C           char *bgc_text_strip(const char *s);
```

Quita espacios, tabuladores y saltos de línea de los dos extremos.

```bgd
say("[" + trim("  a b  ") + "]");         // [a b]
```

```c
char *t = bgc_text_strip("  a b  ");
printf("[%s]\n", t);                      // [a b]
free(t);
```

## lpad, rpad

```
BGDScript   string lpad(string s, int width)
            string rpad(string s, int width)
C           char *bgc_text_pad(const char *s, int total, int align);
```

Añaden espacios hasta que la *string* tiene `width` caracteres: `lpad` a la izquierda, `rpad` a la derecha. Una *string* más larga no se corta. En C, `align` 0 es `lpad` y 1 es `rpad`.

```bgd
say("[" + lpad("42", 5) + "]");           // [   42]
say("[" + rpad("42", 5) + "]");           // [42   ]
```

```c
char *l = bgc_text_pad("42", 5, 0);
char *r = bgc_text_pad("42", 5, 1);
printf("[%s]\n", l);                      // [   42]
printf("[%s]\n", r);                      // [42   ]
free(l); free(r);
```

## strrev

```
BGDScript   string strrev(string s)
C           no BGD3 function
```

Devuelve los caracteres en orden inverso.

```bgd
say(strrev("abc"));                       // cba
```

```c
char s[] = "abc";
for (size_t i = 0, j = strlen(s) - 1; i < j; i++, j--) {
    char t = s[i]; s[i] = s[j]; s[j] = t;
}
puts(s);                                  // cba
```

## itoa, ftoa, atoi, atof

```
BGDScript   string itoa(int value)
C           snprintf(buffer, size, "%lld", (long long)value)

BGDScript   string ftoa(double value)
C           snprintf(buffer, size, "%f", value)

BGDScript   int atoi(string s)
C           long long atoll(const char *s);

BGDScript   double atof(string s)
C           double atof(const char *s);
```

`atoi` y `atof` leen el número del principio de la *string* y devuelven 0 si no lo hay. `ftoa` escribe hasta 6 decimales y quita los ceros finales. En BGDScript un número sumado a una *string* se convierte igual, así que `itoa` y `ftoa` rara vez hacen falta.

```bgd
say(itoa(-42));                           // -42
say(ftoa(3.5));                           // 3.5
say(ftoa(2.0));                           // 2
say(atoi("12abc") + 1);                   // 13
say(atof("3.5x") * 2);                    // 7
```

```c
char buffer[32];
snprintf(buffer, sizeof(buffer), "%lld", (long long)-42);
puts(buffer);                             // -42
snprintf(buffer, sizeof(buffer), "%f", 3.5);
puts(buffer);                             // 3.500000
printf("%lld\n", atoll("12abc") + 1);     // 13
printf("%g\n", atof("3.5x") * 2);         // 7
```

## format

```
BGDScript   string format(int value)
            string format(double value)
            string format(double value, int decimals)
C           char *bgc_text_format(double number, int dec, char point, char thousands);
```

Escribe un número con `,` cada tres cifras y `.` antes de los decimales. Un entero no tiene decimales, y un `double` sin `decimals` tiene 6. En C eliges los dos caracteres (`thousands` 0 para ninguno), y `dec` -1 da 6 decimales.

```bgd
say(format(1234567));                     // 1,234,567
say(format(-1234.5678, 2));               // -1,234.57
```

```c
char *a = bgc_text_format(1234567, 0, '.', ',');
char *b = bgc_text_format(-1234.5678, 2, ',', '.');
puts(a);                                  // 1,234,567
puts(b);                                  // -1.234,57
free(a); free(b);
```

## asc, chr

```
BGDScript   byte asc(string s)
C           (unsigned char)s[0]

BGDScript   string chr(int code)
C           char s[2] = { code, 0 };
```

`asc` devuelve el código del primer carácter, o 0 para una *string* vacía. `chr` devuelve una *string* de un carácter.

```bgd
say(asc("A"));                            // 65
say(chr(66));                             // B
```

```c
char s[2] = { 66, 0 };
printf("%d\n", (unsigned char)"A"[0]);    // 65
puts(s);                                  // B
```

## utf8_to_latin1, latin1_to_utf8

```
BGDScript   string utf8_to_latin1(string s)
C           char *bgc_text_utf8_to_latin1(const char *s);

BGDScript   string latin1_to_utf8(string s)
C           char *bgc_text_latin1_to_utf8(const char *s);
```

Las *strings* son ISO 8859-1 (Latin-1), un byte por carácter. El compilador convierte los literales de un `.prg` guardado en UTF-8, pero lo que llega mientras el programa se ejecuta no se convierte: archivos, la red o nombres que da el sistema, que suelen ser UTF-8. Conviértelo antes de usarlo como texto. Los caracteres mayores que 255, como `€`, pasan a `?`, también en los literales; los bytes que no forman UTF-8 válido se conservan. En C el resultado se libera con `free`.

Un nombre que da el sistema (por ejemplo `glob`) hay que devolvérselo sin cambios: convierte solo la copia que muestres o compares. Un literal es Latin-1, así que para abrir un archivo con acentos en el nombre en un sistema que usa UTF-8, escribe `latin1_to_utf8("canción.txt")`.

```bgd
string s = latin1_to_utf8("año");
say(len(s));                              // 4
say(len(utf8_to_latin1(s)));              // 3
```

```c
char *s = bgc_text_latin1_to_utf8("a\xF1o");
printf("%d\n", (int)strlen(s));           // 4
free(s);
```

## utf8_len, utf8_substr, utf8_find, utf8_rfind, utf8_asc, utf8_chr, utf8_ucase, utf8_lcase, utf8_lpad, utf8_rpad, utf8_strrev, utf8_strtok

```
BGDScript   int utf8_len(string s)
C           int64_t bgc_text_utf8_len(const char *s);

BGDScript   string utf8_substr(string s, int first)
            string utf8_substr(string s, int first, int len)
C           char *bgc_text_utf8_substr(const char *s, int first, int len);

BGDScript   int utf8_find(string s, string needle)
            int utf8_find(string s, string needle, int first)
C           int64_t bgc_text_utf8_find(const char *s, const char *needle, int first);

BGDScript   int utf8_rfind(string s, string needle)
            int utf8_rfind(string s, string needle, int first)
C           int64_t bgc_text_utf8_rfind(const char *s, const char *needle, int first);

BGDScript   int utf8_asc(string s)
C           int64_t bgc_text_utf8_asc(const char *s);

BGDScript   string utf8_chr(int code)
C           char *bgc_text_utf8_chr(int64_t code);

BGDScript   string utf8_ucase(string s)
C           char *bgc_text_utf8_upper(const char *s);

BGDScript   string utf8_lcase(string s)
C           char *bgc_text_utf8_lower(const char *s);

BGDScript   string utf8_lpad(string s, int length)
C           char *bgc_text_utf8_pad(const char *s, int total, int align);   // align: 0

BGDScript   string utf8_rpad(string s, int length)
C           char *bgc_text_utf8_pad(const char *s, int total, int align);   // align: 1

BGDScript   string utf8_strrev(string s)
C           char *bgc_text_utf8_reverse(const char *s);

BGDScript   string utf8_strtok(string s, string delimiters)
C           const char *bgc_text_utf8_tok(const char *s, const char *delimiters);
```

Las demás funciones de *strings* trabajan por bytes: en un texto UTF-8, `len` cuenta una `ñ` como 2, y `substr`, `strrev` o `ucase` pueden cortar o dañar un carácter. Estas trabajan por caracteres, reciben los mismos argumentos que la función sin `utf8_` y cuentan posiciones y longitudes en caracteres.

- Un carácter es una secuencia UTF-8 válida; cualquier otro byte es un carácter Latin-1. Se comparan por código, así que `utf8_find(s, "ñ")` la encuentra tanto si `s` está en UTF-8 como en Latin-1. `==` compara bytes y no.
- `utf8_asc` da el código del primer carácter (`€` es 8364) y `utf8_chr` la *string* de un código.
- `utf8_ucase` y `utf8_lcase` cambian las letras de Latin-1.
- `s[i]` sigue siendo un byte. Para un carácter usa `utf8_substr(s, i, 1)`.
- Con `#pragma NO_DECODE_UTF8_STRINGS` los literales del programa quedan en UTF-8, y coinciden con el texto de los archivos y con los nombres de archivo del sistema.
- `split` y `regex_replace` sirven con UTF-8 cuando el patrón es texto fijo; `.` y `[...]` ven bytes.
- Cada llamada recorre la *string* desde el principio.
- Las *strings* devueltas en C se liberan con `free`, salvo la de `bgc_text_utf8_tok`.

```bgd
string s = latin1_to_utf8("año");         // as read from a UTF-8 file
say(len(s));                              // 4
say(utf8_len(s));                         // 3
say(utf8_asc(utf8_substr(s, 1, 1)));      // 241
say(utf8_find(s, "o"));                   // 2
```

```c
printf("%d\n", (int)bgc_text_utf8_len("a\xC3\xB1o"));   // 3
```

## Funciones de caracteres

```
BGDScript   int isalpha(byte c)        C   BGC_ISALPHA(c)         letter
            int isnum(byte c)              BGC_ISNUM(c)           digit
            int isalnum(byte c)            BGC_ISALNUM(c)         letra o dígito
            int isxnum(byte c)             BGC_ISXNUM(c)          hexadecimal digit
            int isspace(byte c)            BGC_ISSPACE(c)         espacio, tabulador, salto de línea
            int iswordfirst(byte c)        BGC_ISWORDFIRST(c)     puede empezar una palabra
            int iswordchar(byte c)         BGC_ISWORDCHAR(c)      puede formar parte de una palabra
            int toupper(byte c)            BGC_TOUPPER(c)         upper case
            int tolower(byte c)            BGC_TOLOWER(c)         lower case
```

El argumento es el **código** de un carácter: pasa `s[i]` o `asc(...)`. Un literal como `"a"` se lee como número y da un resultado erróneo. `toupper` y `tolower` también devuelven un código.

En C las macros `is...` devuelven cero o distinto de cero, no siempre 1.

```bgd
string s = "a7";
say(isalpha(s[0]));                       // 1
say(isnum(s[1]));                         // 1
say(chr(toupper(s[0])));                  // A
```

```c
const char *s = "a7";
printf("%d\n", BGC_ISALPHA(s[0]) != 0);   // 1
printf("%d\n", BGC_ISNUM(s[1]) != 0);     // 1
printf("%c\n", BGC_TOUPPER(s[0]));        // A
```

## strtok

```
BGDScript   string strtok(string s, string delimiters)
C           const char *bgc_text_tok(const char *s, const char *delimiters);
```

Devuelve las palabras de `s`, separadas por cualquiera de los caracteres de `delimiters`; las palabras vacías se saltan. La primera llamada recibe `s`, y las siguientes `""` (`NULL` en C). Hay un solo recorrido para todo el programa, así que termínalo antes de empezar otro.

Cuando no quedan palabras devuelve `""` (`NULL` en C). En C el resultado pertenece a la función y vale hasta la siguiente llamada: no lo liberes.

```bgd
string item = strtok("red,green;;blue", ",;");
while (item != "")
    say(item);                            // rojo verde azul
    item = strtok("", ",;");
end
```

```c
const char *item = bgc_text_tok("red,green;;blue", ",;");
while (item) {
    puts(item);                           // rojo verde azul
    item = bgc_text_tok(NULL, ",;");
}
```

## split, join

```
BGDScript   int split(string pattern, string s, string pointer array, int size)
C           int bgc_regex_split(const char *pattern, const char *str, bgc_regex_piece *out, int max);

BGDScript   string join(string separator, string pointer array, int count)
C           char *bgc_regex_join(const char *sep, const char *const *items, int64_t count);
```

`split` corta `s` en cada coincidencia de la expresión regular `pattern` (ver [`regex`](#regex)) y devuelve el número de trozos, como máximo `size`; el texto sobrante se descarta. Dos separadores seguidos dan un trozo vacío.

En C los trozos no se copian: cada uno es una posición y una longitud dentro de `str`.

```bgd
string part[9];                           // 10 elements
int n = split(",", "a,b,,c", &part, 10);
say(n);                                   // 4
say(join("-", &part, n));                 // a-b--c
```

```c
const char *s = "a,b,,c";
bgc_regex_piece part[10];
int n = bgc_regex_split(",", s, part, 10);
printf("%d\n", n);                        // 4
printf("%.*s\n", part[1].len, s + part[1].start);    // b

const char *items[] = { "a", "b", "", "c" };
char *j = bgc_regex_join("-", items, 4);
puts(j);                                  // a-b--c
free(j);
```

## regex

```
BGDScript   int regex(string pattern, string s)
C           int bgc_regex_search(const char *pattern, const char *str, bgc_regex_groups *groups);
```

Devuelve la posición de la primera coincidencia de `pattern` en `s`, o -1. Distingue mayúsculas.

En BGDScript la coincidencia se guarda en la global `regex_reg`: el elemento 0 es todo el texto encontrado, y los siguientes son los grupos. En C, `groups` recibe el principio y el final de cada uno, y puede ser `NULL`.

La sintaxis difiere de la de otros lenguajes:

| Patrón | Significado |
|---|---|
| `.` `*` `[a-z]` `[[:digit:]]` `^` `$` | como de costumbre |
| `( )` `\|` | grupo y alternativa, sin barra invertida |
| `\+` `\?` | una o más, opcional. **Con barra invertida**: `+` y `?` solos son caracteres corrientes |

En un literal de *string*, en los dos lenguajes, `\+` se escribe `"\\+"`.

```bgd
say(regex("([a-z]\\+)@([a-z]\\+)", "mail: bob@example"));    // 6
say(regex_reg[0]);                        // bob@example
say(regex_reg[1]);                        // bob
say(regex_reg[2]);                        // example
```

```c
const char *s = "mail: bob@example";
bgc_regex_groups g;
printf("%d\n", bgc_regex_search("([a-z]\\+)@([a-z]\\+)", s, &g));    // 6
for (int i = 0; i < g.count; i++)
    printf("%.*s\n", g.end[i] - g.start[i], s + g.start[i]);         // bob@example bob example
```

## regex_replace

```
BGDScript   string regex_replace(string pattern, string replacement, string s)
C           char *bgc_regex_replace(const char *pattern, const char *str, const char *rep, bgc_regex_groups *first);
```

Devuelve `s` con todas las coincidencias de `pattern` sustituidas. En la sustitución, `\0` a `\9` representan el texto encontrado y sus grupos. **El orden de los argumentos es distinto**: en C la *string* va antes que la sustitución.

`regex_reg`, o `first` en C, recibe la primera coincidencia.

```bgd
say(regex_replace("o", "0", "foo boo"));            // f00 b00
say(regex_replace("(a)", "<\\1>", "banana"));       // b<a>n<a>n<a>
```

```c
char *a = bgc_regex_replace("o", "foo boo", "0", NULL);
char *b = bgc_regex_replace("(a)", "banana", "<\\1>", NULL);
puts(a);                                  // f00 b00
puts(b);                                  // b<a>n<a>n<a>
free(a); free(b);
```

## *Arrays* de *strings*

```
BGDScript   string pointer string_new_array()
            string pointer string_new_array(int size)
            int string_resize_array(string pointer pointer array, int size)
            int string_size_array(string pointer array)
            int string_del_array(string pointer pointer array)
C           sin funciones de BGD3: usa malloc, realloc y free
```

Un *array* de *strings* cuyo tamaño puede cambiar. `string_new_array` lo crea, con *strings* vacías; `string_resize_array` conserva los elementos que sigan cabiendo, y devuelve el nuevo tamaño; `string_del_array` lo libera y pone la variable a `null`. Las dos últimas reciben la dirección de la variable. También se llaman `string_newa`, `string_resizea`, `string_sizea` y `string_dela`.

```bgd
string pointer names;
names = (string pointer) string_new_array(2);
names[0] = "ana";
names[1] = "bo";
string_resize_array(&names, 3);
names[2] = "cy";
say(string_size_array(names));            // 3
say(join(", ", names, 3));                // ana, bo, cy
string_del_array(&names);
```

```c
int count = 2;
char **names = malloc(count * sizeof(*names));
names[0] = strdup("ana");
names[1] = strdup("bo");
names = realloc(names, ++count * sizeof(*names));
names[2] = strdup("cy");
printf("%d\n", count);                    // 3
char *all = bgc_regex_join(", ", (const char *const *)names, count);
puts(all);                                // ana, bo, cy
free(all);
while (count) free(names[--count]);
free(names);
```

## Ejemplo

Lee una lista de parejas `nombre=puntuación`.

```bgd
import "libmod_misc";

private
    string record[9], field[1];
    int i, n, total;
end

begin
    n = split(";", " ana=1200; bo=850 ;cy=2400", &record, 10);
    for (i = 0; i < n; i++)
        split("=", trim(record[i]), &field, 2);
        total += atoi(field[1]);
        say(rpad(ucase(field[0]), 5) + lpad(format(atoi(field[1])), 7));
    end
    say("total " + format(total));
end
```

El mismo programa en C:

```c
#include <stdio.h>
#include <stdlib.h>
#include <bgdcore/bgdcore.h>
#include <bgdcore/strregex.h>
#include <bgdcore/text.h>

int main(void) {
    const char *data = " ana=1200; bo=850 ;cy=2400";
    bgc_regex_piece record[10];
    long long total = 0;

    if (bgc_init(NULL) != 0) {
        fprintf(stderr, "%s\n", bgc_last_error());
        return 1;
    }
    int n = bgc_regex_split(";", data, record, 10);
    for (int i = 0; i < n; i++) {
        char *raw = bgc_text_substr(data, record[i].start, record[i].len);
        char *line = bgc_text_strip(raw);
        const char *name = bgc_text_tok(line, "=");
        char *upper = bgc_text_upper(name);
        long long score = atoll(bgc_text_tok(NULL, "="));
        char *number = bgc_text_format((double)score, 0, '.', ',');
        char *left = bgc_text_pad(upper, 5, 1);
        char *right = bgc_text_pad(number, 7, 0);

        total += score;
        printf("%s%s\n", left, right);
        free(raw); free(line); free(upper); free(number); free(left); free(right);
    }
    char *sum = bgc_text_format((double)total, 0, '.', ',');
    printf("total %s\n", sum);
    free(sum);
    bgc_shutdown();
    return 0;
}
```
