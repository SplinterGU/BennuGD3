# 2. Reference: strings

Functions on text. In BGDScript they come from `libmod_misc`. In C they are in `<bgdcore/text.h>`, `<bgdcore/strregex.h>` and `<bgdcore/xctype.h>`; where BGD3 has no function, use the C library.

| Function | What it does |
|---|---|
| [UTF-8 text](#utf-8-text) | Accents, other characters and file names |
| [`len`](#len) | Length |
| [`substr`](#substr) | Part of a string |
| [`find`, `rfind`](#find-rfind) | Position of a text |
| [`ucase`, `lcase`](#ucase-lcase) | Upper and lower case |
| [`strcasecmp`](#strcasecmp) | Compare ignoring case |
| [`trim`](#trim) | Remove surrounding spaces |
| [`lpad`, `rpad`](#lpad-rpad) | Fill to a width |
| [`strrev`](#strrev) | Reverse |
| [`itoa`, `ftoa`, `atoi`, `atof`](#itoa-ftoa-atoi-atof) | Numbers and text |
| [`format`](#format) | Number with thousands separators |
| [`asc`, `chr`](#asc-chr) | Characters and their codes |
| [`utf8_to_latin1`, `latin1_to_utf8`](#utf8_to_latin1-latin1_to_utf8) | Convert from and to UTF-8 |
| [`utf8_len`, `utf8_substr`, `utf8_find`, `utf8_rfind`, `utf8_asc`, `utf8_chr`, `utf8_ucase`, `utf8_lcase`, `utf8_lpad`, `utf8_rpad`, `utf8_strrev`, `utf8_strtok`](#utf8_len-utf8_substr-utf8_find-utf8_rfind-utf8_asc-utf8_chr-utf8_ucase-utf8_lcase-utf8_lpad-utf8_rpad-utf8_strrev-utf8_strtok) | Text by characters, in UTF-8 |
| [`isalpha`, ..., `toupper`](#character-functions) | Classify and convert characters |
| [`strtok`](#strtok) | Cut into words |
| [`split`, `join`](#split-join) | String to array and back |
| [`regex`](#regex) | Search with a regular expression |
| [`regex_replace`](#regex_replace) | Replace with a regular expression |
| [`string_new_array`, ...](#string-arrays) | Arrays of strings that change size |

## Common concepts

**Characters.** A character is one byte (ISO 8859-1), and the first position is 0. `s[i]` is the character at position `i`; a negative `i` counts from the end, so `s[-1]` is the last one. `+` concatenates and `==`, `<`, ... compare, as described in [1.3](01-language.md#13-types).

**Backslashes.** In a BGDScript string `\` starts an escape, so write `\\` to get one backslash. This matters in regular expressions.

**In C.** A string is a `char *`. The `bgc_text_...` and `bgc_regex_...` functions that return a new string allocate it: release it with `free`. Call `bgc_init` before using the functions that depend on upper and lower case.

## UTF-8 text

> **Warning.** To work in UTF-8, put `#pragma NO_DECODE_UTF8_STRINGS` at the top of the program. Without it the compiler converts the literals to Latin-1: `€`, Greek, Cyrillic, emojis and any other character that is not in Latin-1 are **lost** (they become `?`, and the compiler warns), and a literal with accents is not equal to the same text read from a file.

A string is a sequence of bytes. What it holds depends on where it came from:

| Origin | Encoding |
|---|---|
| Literals of the program | Latin-1: the compiler converts them from UTF-8 |
| Literals with `#pragma NO_DECODE_UTF8_STRINGS` | UTF-8, as written in the `.prg` |
| Files, network, names given by the system | As they are, usually UTF-8 |

In UTF-8 an `ñ` takes 2 bytes and `€` takes 3. For UTF-8 text:

- **Functions:** use the [`utf8_...`](#utf8_len-utf8_substr-utf8_find-utf8_rfind-utf8_asc-utf8_chr-utf8_ucase-utf8_lcase-utf8_lpad-utf8_rpad-utf8_strrev-utf8_strtok) ones to count or cut by characters. The usual ones count bytes: `len("año")` is 4, `substr` and `strrev` can cut a character in two, and `ucase` can damage it.
- **Joining, `==`, `split` and `regex_replace` with plain text** work as usual, as long as both sides have the same encoding. A Latin-1 literal is not equal to the same text in UTF-8.
- **Literals and file names:** with `#pragma NO_DECODE_UTF8_STRINGS`, at the top of the program, literals match the text of files and the names on disk, so `fexists("canción.txt")` finds the file. Without it, write `latin1_to_utf8("canción.txt")`.
- **Drawing:** every font draws UTF-8; see [text and fonts](02-text.md).
- **Conversion:** [`utf8_to_latin1` and `latin1_to_utf8`](#utf8_to_latin1-latin1_to_utf8).

## len

```
BGDScript   int len(string s)          also: strlen
C           size_t strlen(const char *s);
```

Returns the number of characters.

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

Returns `count` characters from position `first`, or all the rest without `count`. A negative `first` counts from the end. A position or a count beyond the string is cut to what exists.

A negative count leaves characters out at the end, and **the two languages count differently**: in BGDScript `-n` leaves out `n` characters; in C, `-1` means "to the end" and `-n` leaves out `n - 1`.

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

`find` returns the position of the first `text` at or after `first`, and `rfind` searches backwards for the last one. Both return -1 if there is none, or if `text` is empty. Without `first`, pass 0 in C.

- In `find`, a negative `first` counts from the end.
- In `rfind`, a positive `first` says how far from the end the search starts, and a negative one gives the position, `-1` being position 0, `-5` position 4.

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

Return a copy in upper or lower case.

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

Compares ignoring case. Returns 0 if they are equal, a negative number if `a` goes before `b`, and a positive one if it goes after.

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

Removes spaces, tabs and line breaks at both ends.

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

Add spaces until the string has `width` characters: `lpad` on the left, `rpad` on the right. A longer string is not cut. In C, `align` 0 is `lpad` and 1 is `rpad`.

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

Returns the characters in reverse order.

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

`atoi` and `atof` read the number at the start of the string and return 0 if there is none. `ftoa` writes up to 6 decimals and drops the trailing zeros. In BGDScript a number added to a string is converted in the same way, so `itoa` and `ftoa` are seldom needed.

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

Writes a number with `,` every three digits and `.` before the decimals. An integer has no decimals, and a `double` without `decimals` has 6. In C you choose both characters (`thousands` 0 for none), and `dec` -1 gives 6 decimals.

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

`asc` returns the code of the first character, or 0 for an empty string. `chr` returns a string of one character.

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

Strings are ISO 8859-1 (Latin-1), one byte per character. The compiler converts the literals of a `.prg` saved in UTF-8, but what arrives while the program runs is not converted: files, the network, or names given by the system, which are usually UTF-8. Convert it before using it as text. Characters above 255, such as `€`, become `?`, also in literals; bytes that are not valid UTF-8 are kept. In C the result is released with `free`.

A name given by the system (for example by `glob`) must be passed back to it unchanged: convert only the copy that is shown or compared. A literal is Latin-1, so to open a file whose name has accents on a system that uses UTF-8, write `latin1_to_utf8("canción.txt")`.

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

The other string functions work by bytes: on UTF-8 text `len` counts an `ñ` as 2, and `substr`, `strrev` or `ucase` can cut or damage a character. These work by characters, take the same arguments as the function without `utf8_`, and count positions and lengths in characters.

- A character is a valid UTF-8 sequence; any other byte is one Latin-1 character. They are compared by code, so `utf8_find(s, "ñ")` finds it whether `s` holds UTF-8 or Latin-1. `==` compares bytes and does not.
- `utf8_asc` gives the code of the first character (`€` is 8364) and `utf8_chr` the string of a code.
- `utf8_ucase` and `utf8_lcase` change the Latin-1 letters.
- `s[i]` is still a byte. Use `utf8_substr(s, i, 1)` for a character.
- With `#pragma NO_DECODE_UTF8_STRINGS` the literals of the program stay in UTF-8, and match the text of files and the file names of the system.
- `split` and `regex_replace` work on UTF-8 when the pattern is plain text; `.` and `[...]` see bytes.
- Each call goes through the string from the start.
- Strings returned in C are released with `free`, except the one of `bgc_text_utf8_tok`.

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

## Character functions

```
BGDScript   int isalpha(byte c)        C   BGC_ISALPHA(c)         letter
            int isnum(byte c)              BGC_ISNUM(c)           digit
            int isalnum(byte c)            BGC_ISALNUM(c)         letter or digit
            int isxnum(byte c)             BGC_ISXNUM(c)          hexadecimal digit
            int isspace(byte c)            BGC_ISSPACE(c)         space, tab, line break
            int iswordfirst(byte c)        BGC_ISWORDFIRST(c)     can start a word
            int iswordchar(byte c)         BGC_ISWORDCHAR(c)      can be part of a word
            int toupper(byte c)            BGC_TOUPPER(c)         upper case
            int tolower(byte c)            BGC_TOLOWER(c)         lower case
```

The argument is the **code** of a character: pass `s[i]` or `asc(...)`. A literal such as `"a"` is read as a number and gives a wrong result. `toupper` and `tolower` return a code too.

In C the `is...` macros return zero or non-zero, not always 1.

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

Returns the words of `s`, separated by any of the characters of `delimiters`; empty words are skipped. The first call gets `s`, and the following ones `""` (`NULL` in C). There is a single walk for the whole program, so finish it before starting another.

When there are no more words it returns `""` (`NULL` in C). In C the result belongs to the function and is valid until the next call: do not free it.

```bgd
string item = strtok("red,green;;blue", ",;");
while (item != "")
    say(item);                            // red green blue
    item = strtok("", ",;");
end
```

```c
const char *item = bgc_text_tok("red,green;;blue", ",;");
while (item) {
    puts(item);                           // red green blue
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

`split` cuts `s` at every match of the regular expression `pattern` (see [`regex`](#regex)) and returns the number of pieces, at most `size`; the text left over is discarded. Two separators together give an empty piece.

In C the pieces are not copied: each one is a position and a length in `str`.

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

Returns the position of the first match of `pattern` in `s`, or -1. Case is significant.

In BGDScript the match is stored in the global `regex_reg`: element 0 is all the matched text, and the following ones are the groups. In C, `groups` receives the start and end of each, and can be `NULL`.

The syntax differs from other languages:

| Pattern | Meaning |
|---|---|
| `.` `*` `[a-z]` `[[:digit:]]` `^` `$` | as usual |
| `( )` `\|` | group and alternative, without backslash |
| `\+` `\?` | one or more, optional. **With backslash**: `+` and `?` alone are ordinary characters |

In a string literal, in both languages, `\+` is written `"\\+"`.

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

Returns `s` with every match of `pattern` replaced. In the replacement, `\0` to `\9` stand for the matched text and its groups. **The order of the arguments differs**: in C the string goes before the replacement.

`regex_reg`, or `first` in C, receives the first match.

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

## String arrays

```
BGDScript   string pointer string_new_array()
            string pointer string_new_array(int size)
            int string_resize_array(string pointer pointer array, int size)
            int string_size_array(string pointer array)
            int string_del_array(string pointer pointer array)
C           no BGD3 functions: use malloc, realloc and free
```

A string array whose size can change. `string_new_array` creates it, empty strings included; `string_resize_array` keeps the elements that still fit, and returns the new size; `string_del_array` releases it and sets the variable to `null`. The last two receive the address of the variable. Also named `string_newa`, `string_resizea`, `string_sizea` and `string_dela`.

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

## Example

Reads a list of `name=score` pairs.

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

The same program in C:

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
