# NATIVE - de BGDScript a C (`bgd3c -t c`)

`bgd3c` compila a DCB (para `bgd3i`) o a C. El C generado solo enlaza **`libbgd3core`** (y `-lm`), ningún `libmod_*`.

```sh
bgd3c -t c -o prog.c prog.prg                    # solo el .c
bgd3c -v prog.prg                                # avisa además de las conversiones que pierden decimales
bgd3c -t c --project out/ prog.prg               # proyecto compilable (PROYECTO_C.md)
```

## Cómo funciona
Un solo compilador: el backend C (`bgdapps/bgdc/c_backend.c`) parte del mismo código intermedio que se guarda en el DCB, así que
sintaxis, tipos y errores son los mismos. La memoria de variables tiene el mismo layout que el DCB. `FRAME` guarda el punto de
reanudación; las cadenas llevan contador de referencias (`CADENAS.md`); los accesos sin alinear están en `ALINEACION.md`.

**Cobertura:** traducen y enlazan los programas de `examples/` y `games/` (`scripts/bgd3/native/corpus.sh`; el ejemplo
24 necesita compilar antes su módulo) y las pruebas de `scripts/bgd3/native/tests` dan la misma salida que `bgd3i`
(`compare.sh`). `ONERROR` / `ON ERROR` incluidos (`ONERROR.md`). No hay depurador ni compilación de librerías (`--libmode`).

## Módulos: el manifiesto `.bgdn`
El compilador no conoce las funciones de los módulos: lee un fichero de texto por módulo (`bgdmodules/<mod>/<mod>.bgdn`), que el
build copia a `<bin>/bgdn/`. `BGDN_PATH` sustituye esa carpeta. El intérprete no los usa. Módulos propios: `MODULOS_USUARIO.md`.

```
@include <bgdcore/gfx.h>            # cabeceras que necesita el código (una vez en el .c)

NOMBRE   FIRMA : expresión C        # $0..$99 argumentos, $sN = cadena como const char *, `me` = proceso que llama
MAP_NEW  II    : bgc_gfx_map_new($0, $1)

@helper bgdn_nombre                 # función auxiliar; se emite solo si se usa, después de las que nombra
...
@end

@init / @fini / @oncreate / @ondestroy / @onexec ... @end      # ciclo de vida del módulo
@hook prioridad expresión()                                    # una vez por cuadro
```

**Orden de inicialización.** El código generado tiene una función por módulo importado, que se ejecuta una sola vez, en el orden de los `import`. Un `@init` que necesite otro módulo ya inicializado escribe `bgd_module_initialize("libmod_x");` (nombre entre comillas), que el traductor convierte en la llamada directa; el módulo tiene que estar en las dependencias, o la traducción da error. En `bgd3i` es la función del mismo nombre de `bgdrtm`, que además carga el módulo si falta. Los `@fini` se ejecutan en el orden inverso al real.
- `NOMBRE` y `FIRMA` son los de la tabla `FUNC` del módulo (una línea por sobrecarga). `-` = sin parámetros.
- Variables del módulo: `$glo(nombre)` y `$loc(nombre)` (desplazamientos en globales y locales).
- Lo que sea lógica del motor va al core (`bgc_...`); en el `.bgdn` queda la llamada o un helper propio `bgdn_<módulo>_...`.
- Una función que devuelve cadena la entrega ya «usada» (`bgdn_str_dup`); las que recibe las gestiona el backend.
- Una función sin línea da error al compilar, con su nombre y firma.
