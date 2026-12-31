# Accesos alineados a la memoria del programa

BGD no alinea las variables: en un `STRUCT` o en las privadas de un proceso un `BYTE` seguido de un `STRING` (o un `INT`) deja el hueco de 64 bits en un
desplazamiento impar. El interprete lo tolera en x86, pero desreferenciar `int64_t *` / `uint16_t *` sobre esa direccion es comportamiento indefinido en C
(UBSan: `-fsanitize=alignment`) y puede fallar en arquitecturas estrictas.

- **Tipos sin alinear** (`bgdcore/native.h`): `bgdn_i64`, `bgdn_u64`, `bgdn_i32`, `bgdn_u32`, `bgdn_i16`, `bgdn_u16` (`aligned(1)`; en x86 siguen siendo una instruccion).
  El core (`native.h`, `native_compat.h`: fijar cadenas, soltar/usar cadenas de las variables, `COPY_STRUCT`) ya los usa.
- **Plantillas `.bgdn`**: las desreferencias de punteros del programa (`( bgdn_i64 * )( intptr_t )`, `( bgdn_i64 * )( bgdn_glo ...`,
  parametros `slot`/`arr`/`args`/`out`/`reg`) se escriben con los tipos sin alinear.
- **Backend C** (`bgdapps/bgdc/c_backend.c`): emite esos tipos en los accesos a variables. El C generado se compila además con `-fwrapv`
  (los enteros de BGD dan la vuelta; el desbordamiento con signo de C sería indefinido).
- **Comprobacion**: `scripts/bgd3/native/ubsan.sh <dir> [prg...]` compila el C con `-fsanitize=alignment,undefined -fwrapv` y compara con `bgd3i`; test dedicado `tests/x02_align.prg`
  (structs con `BYTE` + `STRING` + `WORD`, arrays de structs, copias).

## Decimales (`FLOAT` y `DOUBLE`) en PS3

La PPU de la PS3 lee enteros en cualquier dirección, pero detiene el hilo en una lectura o escritura de coma flotante cuya dirección no sea múltiplo de 4.
RPCS3 no lo detecta. Como los `STRUCT` no llevan huecos, un `DOUBLE` detrás de un `BYTE` cae en una dirección así.

- `bgdcore/unaligned.h`: `bgc_ld_double`, `bgc_ld_float`, `bgc_st_double`, `bgc_st_float` pasan los bits por un entero y un temporal alineado. En PS3 llevan un
  `asm` vacío, porque sin él el compilador une los dos pasos en la instrucción de coma flotante. En las demás plataformas son la lectura o escritura normal.
  `bgc_float_array` da una copia alineada de un array de `FLOAT` cuando hace falta (uniforms de shaders).
- Lo usan el core, el intérprete, los módulos y el C generado. No se compila nada con `-mstrict-align`.
- Descriptores de tipo dentro de los datos globales (`KSORT`, `SAVE`, `LOAD`, copias de structs con cadenas): `bgdc` los marca (`c_backend_mark_type`) y el C
  generado los pasa a big endian al arrancar.
- Accesos directos que se mantienen: cada variable global, local o de proceso empieza en múltiplo de 8, y estos campos tienen delante solo campos de 8 bytes,
  así que están siempre alineados. Por normalización deberían usar también `bgc_ld_*` y `bgc_st_*`; hay que cambiarlos si se añade un campo menor de 8 bytes delante:
  - `mouse.size`, `size_x` y `size_y`: `libmod_input.wrap.bgdn` y `i_mouse.c` (`GLODOUBLE`).
  - `frame_info.frame_time`: `bgdcore/src/gfx/frame.c`.
  - Parámetros `FLOAT` al crear un proceso en big endian: `interpreter.c` (huecos de 8 bytes de `pridata`).
  - Las macros `LOCFLOAT`, `LOCDOUBLE`, `GLOFLOAT`, `GLODOUBLE`, `PRI*` y `PUB*` (`dlvaracc.h`, `instance_st.h`) leen directamente: no sirven para un campo detrás de un `BYTE`.
- Test: `scripts/bgd3/regress/unaligned.prg`.
- Pendiente: el intérprete (`bgdi`) en big endian no convierte esos descriptores; `KSORT`, `SAVE` y `LOAD` de structs están sin probar ahí.
