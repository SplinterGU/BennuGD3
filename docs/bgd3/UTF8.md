# UTF-8

Las *strings* son secuencias de bytes y las funciones de siempre trabajan por bytes. El texto UTF-8 se maneja con las funciones
`utf8_*`, sin *pragmas* ni tipos nuevos.

## Hecho

- **Carácter:** una secuencia UTF-8 válida; cualquier otro byte es un carácter Latin-1. Se comparan por código, así que un literal
  Latin-1 y el mismo carácter en UTF-8 coinciden en las funciones `utf8_*` (no en `==`, que compara bytes).
- **Funciones:** `utf8_len`, `utf8_substr`, `utf8_find`, `utf8_rfind`, `utf8_asc`, `utf8_chr`, `utf8_ucase`, `utf8_lcase`,
  `utf8_lpad`, `utf8_rpad`, `utf8_strrev`, `utf8_strtok`, en BGDScript y en C (`bgc_text_utf8_*`).
- **Conversión:** `utf8_to_latin1`, `latin1_to_utf8`.
- **Dibujado:** todas las fuentes reconocen las secuencias UTF-8. Lo que no cabe en sus 256 glifos sale como `?`.

## Pendiente

- **Expresiones regulares:** `utf8_split`, `utf8_regex`, `utf8_regex_replace`. `bgdcore/src/base/regex.c` trabaja por bytes, así
  que `.` y `[ñ]` no entienden caracteres de varios bytes. Con texto fijo, `split` y `regex_replace` sirven.
- **Fuente extendida** (FNTX): más de 256 glifos, indexados por código Unicode. Las FNT actuales siguen valiendo.
- Las funciones `utf8_*` recorren la *string* en cada llamada: un bucle con `utf8_substr` sobre un texto largo es cuadrático.
