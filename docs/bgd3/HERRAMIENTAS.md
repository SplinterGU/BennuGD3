# HERRAMIENTAS - bgd3c, bgd3i y los scripts de `scripts/bgd3/native/`

Los scripts usan `build/linux-gnu` salvo que se defina **`BGD_BUILD=<dir de build>`**; las bibliotecas se buscan en `<build>/bin`
(`export LD_LIBRARY_PATH=<build>/bin` para llamar a `bgd3c`/`bgd3i` a mano). Los temporales van siempre a un directorio de trabajo que se pasa como
argumento y los scripts **no borran nada**.

## bgd3c - el compilador

`bgd3c [opciones] programa.prg` (sin argumentos imprime la ayuda).

| opción | efecto |
|---|---|
| `-o fichero` | fichero de salida (`.dcb3`, o el `.c` con `-t c`); por defecto, el nombre del .prg con `.dcb3` (`.dcl` con `--libmode`) |
| `-t dcb` / `-t c` / `-t ps4` | destino: DCB para bgd3i (por defecto), código C (`NATIVE.md`) o paquete `.pkg` de PS4 |
| `--project <dir>` | genera además un proyecto compilable en `<dir>` (implica `-t c`); con `--platform`, `--bgdcore`, `--data` (`PROYECTO_C.md`) |
| `-i <dir>` | añade un directorio a la ruta de búsqueda de includes, ficheros y `.bgdn` |
| `-d` | modo depuración del compilador (repetido: más nivel; `-d2`) |
| `-g` | guarda información de depuración en el DCB (para `bgd3i -d`) |
| `-z` | DCB comprimido |
| `-s <stub>` | genera un ejecutable autónomo a partir de un stub (el stub se une al DCB); hay que darle permiso de ejecución (`chmod +x`) |
| `-f <fichero>` / `-a` | incrusta un fichero / todos los ficheros usados en el DCB |
| `-D macro=texto` | define una macro (`-DSALUDO=\"buenas\"`) |
| `-l <idioma>` | configuración regional |
| `-p`, `--pedantic` | sin declaración automática de variables; `-Ca` la activa |
| `--libmode`, `-L <lib>` | construir / incluir una biblioteca (`.dcl`) |

Variables de entorno: `BGDN_PATH` (carpetas con `.bgdn` de módulos de terceros; sustituye a `<bgd3c>/bgdn`) y `BGDC_TEMPLATES` (plantillas de `--project`).

```sh
bgd3c hola.prg                                  # -> hola.dcb3
bgd3i hola.dcb3
bgd3c -o saludo.dcb3 -DSALUDO=\"buenas\" hola.prg
bgd3c -g -z -o hola_gz.dcb3 hola.prg            # con depuración y comprimido
bgd3c -s build/linux-gnu/bin/bgd3i -o hola hola.prg && chmod +x hola    # ejecutable autónomo
bgd3c -t c -o hola.c hola.prg                   # C que solo enlaza libbgd3core
```

## bgd3i - el intérprete

`bgd3i [-d] [-i dir] programa[.dcb3] [argumentos del programa]` (también ejecuta un `.dcb` de BGD2): ejecuta un DCB. `-d` activa la depuración (repetido, más nivel); `-i` añade rutas de búsqueda.
Carga los módulos (`libbgd3mod`, `libmod3_*`) con `dlopen` desde `LD_LIBRARY_PATH`. Para ejecutar el C en lugar del DCB basta compilar el `.c` (ver `run_prg.sh`).

El lanzador `bgd3 build|run` llama a los dos.

## scripts de `scripts/bgd3/native/`

### Comprobar que el C generado hace lo mismo que bgd3i

* **`compare.sh <dir> [prg...]`** - por cada programa (por defecto `tests/*.prg`): compila a DCB y a C, enlaza el C con gcc, ejecuta ambos bajo xvfb
  (audio `dummy`) y compara la salida. Imprime `IGUAL`, `DIFIERE`, `NO COMPILA` o `GCC FALLA` y `N programas, fallos=K`.
  Los tests no deben depender del hardware (mandos, etc.).
* **`corpus.sh <dir>`** - traduce todos los `.prg` de `examples/` y `games/` y cuenta cuántos traducen y cuántos compilan y enlazan con gcc; lista los mensajes de lo que falta.
* **`ubsan.sh <dir> [prg...]`** - lo mismo que `compare.sh` pero compilando el C con `-fsanitize=alignment,undefined -fwrapv` (`ALINEACION.md`).
* **`multidraw.sh <dir> [--sin-compilar]`** - compila un build aparte con `BGDCORE_MULTIDRAW=ON` y pasa `tests_multidraw/` por `compare.sh`.
* **`net_pair.sh <dir>`** - arranca servidor y cliente TCP y UDP de los ejemplos de red (traducidos a C) y comprueba el ping/pong.
* **`../regress/run.sh <dir> [prg...]`** - regresión de la capa BGD: el mismo `.dcb` con el bgd3i de referencia (master) y el de BGD3, y el programa compilado por
  el bgd3c de BGD3. `BGD_NEW=<build>` elige el build de BGD3. Con Xvfb usar `VIDEO_RENDERER=opengl`.

### Ejecutar y empaquetar

* **`run_prg.sh programa.prg`** - traduce a C, compila (`NOMBRE.c`, `NOMBRE.nat` junto al .prg) y ejecuta desde la carpeta del programa.
* **`package_all.py [--zip] [--only nombre] [--out dir] [--from carpeta] [--project-layout]`** - un paquete autónomo por programa de `examples/` y `games/`:
  `start.sh`, ejecutable, `lib/`, `data/`, `common/`, `src/`. No sobrescribe: usa una carpeta `--out` nueva. `BGD_BUILD` elige el build.
  `--project-layout` deja además `project/` (CMakeLists.txt, Makefile, README-build.txt, scripts) generado por `bgd3c --project`; sus rutas a libbgd3core son las del build usado.
  (el `project/` de un paquete compila: `cmake -S project -B <dir nuevo> && cmake --build <dir nuevo>`.)
* **`smoke_pkgs.sh [nombre...]`** - arranca cada paquete 6 s bajo xvfb y resume `vivo`/`salio N`, si la captura es `imagen` o `NEGRA` y la primera línea de error.
  `PKGDIR=<paquetes>` (por defecto `release/native`) y `SMOKEDIR=<salida>` (por defecto `tmp/native/smoke`).
* **`ref_shot.sh <grupo/dir> <prg sin extensión> [segundos]`** - captura de referencia con bgd3i bajo xvfb en `tmp/native/ref/` (para comparar con la del C).

### Manifiestos `.bgdn` de los módulos
* **`gen_bgdn.py <dir del módulo> [--build <dir>] [--check] [--accept NOMBRE,...|all]`** - mantiene al día el manifiesto de un módulo. Genera las
  traducciones desde las tablas `FUNC` y el código C (llamada directa, copia del envoltorio, firma C real y accesos sin alinear) en `tmp/gen_bgdn/` y
  pasa al manifiesto solo lo necesario; las líneas escritas a mano no se pierden.
  * `<módulo>.bgdn.state` guarda, por función, una huella del código C que usa y otra de su traducción. Se commitea junto al manifiesto.
  * Función nueva: se añade. C cambiado y traducción generada: se regenera. C cambiado y traducción a mano: no se toca y se avisa. La primera vez
    solo registra el estado actual, así que no detecta diferencias anteriores.
  * También avisa de funciones que el módulo ya no exporta, de `@hook`/`@init`/`@fini` que faltan o cuyo C cambió, de los `FLOAT`/`DOUBLE` leídos o escritos
    directamente por un puntero del programa (en PS3 detienen el hilo si no están alineados), y dice por qué una función queda `@pending`. Termina con estado 1 si hay algo que revisar; `--accept` lo da por revisado.
  * `--check` informa sin escribir. Necesita un árbol compilado (`--build`, `BGD_BUILD` o `build/linux-gnu`) y `gcc`.
* Las firmas con cadenas, decimales o punteros se escriben a mano (ver `docs/manual/04-modules.md`).

* **`modulo_usuario.sh`** y **`onerror_modulo.sh`** - prueban el módulo de `examples/24-user-module` y el error de un módulo con `ONERROR`.
