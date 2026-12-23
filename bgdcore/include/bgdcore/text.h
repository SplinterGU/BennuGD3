/*
 * libbgdcore - utilidades de texto de BennuGD (SUBSTR, FIND, RFIND, UCASE, LCASE, STRIP, FORMAT, CASECMP, PAD, TOK).
 * Trabajan con cadenas C. Las que devuelven una cadena la reservan con malloc: liberar con free. Mayusculas y minusculas
 * usan las tablas de bgdcore/xctype.h (requieren bgc_init() o bgc_ctype_init()).
 */
#ifndef BGDCORE_TEXT_H
#define BGDCORE_TEXT_H

#include <stdint.h>
#include <bgdcore/export.h>

BGC_BEGIN_DECLS

/* SUBSTR: `first` negativo cuenta desde el final; `len` negativo = hasta `len`+1 caracteres antes del final.
 * Fuera de rango devuelve "" (nunca NULL salvo falta de memoria). */
BGC_API char *bgc_text_substr(const char *s, int first, int len);

/* FIND / RFIND: posicion de `needle` o -1. FIND empieza en `first` (negativo: desde el final); RFIND, `first` contado desde
 * el final (negativo: desde el principio). */
BGC_API int64_t bgc_text_find(const char *s, const char *needle, int first);
BGC_API int64_t bgc_text_rfind(const char *s, const char *needle, int first);

BGC_API char *bgc_text_upper(const char *s);
BGC_API char *bgc_text_lower(const char *s);

/* STRIP: sin espacios, tabuladores ni saltos de linea al principio y al final. */
BGC_API char *bgc_text_strip(const char *s);

/* FORMAT: `dec` decimales (-1 = los de %f), `point` como separador decimal y `thousands` (0 = ninguno) cada tres cifras. */
BGC_API char *bgc_text_format(double number, int dec, char point, char thousands);

/* Compara sin distinguir mayusculas: como strcmp. */
BGC_API int bgc_text_casecmp(const char *a, const char *b);

/* PAD: rellena con espacios hasta `total` caracteres; align 0 = a la izquierda del texto (texto a la derecha), 1 = a la derecha. */
BGC_API char *bgc_text_pad(const char *s, int total, int align);

/* TOK, como strtok: con `s` != NULL empieza una cadena nueva (la copia); con NULL sigue con la anterior. Devuelve el
 * siguiente trozo o NULL; el puntero vale hasta la siguiente llamada. No es reentrante. */
BGC_API const char *bgc_text_tok(const char *s, const char *delimiters);

/* UTF-8 <-> ISO-8859-1, the encoding of BennuGD strings. Characters above 255 become '?'; bytes that are not valid UTF-8 are
 * kept as ISO-8859-1. */
BGC_API char *bgc_text_utf8_to_latin1(const char *s);
BGC_API char *bgc_text_latin1_to_utf8(const char *s);

/* The operations above by character instead of by byte. A valid UTF-8 sequence is one character, any other byte is one
   Latin-1 character, and characters are compared by code. Strings returned are released with free(). */
BGC_API int bgc_text_has_utf8(const char *s);      /* 1 if s has at least one UTF-8 sequence of several bytes */
BGC_API int64_t bgc_text_utf8_len(const char *s);
BGC_API char *bgc_text_utf8_substr(const char *s, int first, int len);
BGC_API int64_t bgc_text_utf8_find(const char *s, const char *needle, int first);
BGC_API int64_t bgc_text_utf8_rfind(const char *s, const char *needle, int first);
BGC_API char *bgc_text_utf8_upper(const char *s);  /* Latin-1 letters; the rest are not changed */
BGC_API char *bgc_text_utf8_lower(const char *s);
BGC_API char *bgc_text_utf8_pad(const char *s, int total, int align);
BGC_API char *bgc_text_utf8_reverse(const char *s);
BGC_API int64_t bgc_text_utf8_asc(const char *s);  /* code of the first character, 0 if s is empty */
BGC_API char *bgc_text_utf8_chr(int64_t code);
BGC_API const char *bgc_text_utf8_tok(const char *s, const char *delimiters); /* s NULL continues, as bgc_text_tok */

BGC_END_DECLS

#endif
