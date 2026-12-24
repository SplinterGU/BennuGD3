# 2. Referencia: matemáticas

En BGDScript estas funciones vienen de `libmod_misc`. En C están en `<bgdcore/math.h>`, `<bgdcore/fmath.h>`, `<bgdcore/geometry.h>` y `<bgdcore/util.h>`; donde BGD3 no tiene función, usa `<math.h>`.

| Función | Qué hace |
|---|---|
| [`abs`, `sgn`, `min`, `max`](#abs-sgn-min-max) | Signo y extremos |
| [`round`, ...](#redondeo) | Redondeo y decimales |
| [`sqrt`, `pow`, ...](#potencias-y-logaritmos) | Potencias y logaritmos |
| [`fmod`, `modulus`](#restos) | Resto de una división |
| [`isinf`, `isnan`, `finite`](#valores-especiales) | Valores especiales |
| [`sin`, `cos`, ...](#trigonometría) | Trigonometría |
| [`near_angle`](#near_angle) | Girar hacia un ángulo |
| [`distance`, `fget_angle`, ...](#puntos-y-vectores) | Puntos y vectores |
| [`clamp`, `between`, `rangechk`, `wrap`](#rangos) | Mantener o comprobar un rango |
| [`towards`](#towards) | Avanzar hasta un valor |
| [`lerp`, `remap`, ...](#interpolación) | Interpolación |
| [`intersect`, `ortho`, ...](#geometría) | Rectas y circunferencias |
| [`rand`, `rand_seed`](#números-aleatorios) | Números aleatorios |

## Conceptos comunes

Los **ángulos** son enteros en milésimas de grado: 90000 son 90°. En BGDScript `PI` vale 180000; en C se escribe `180000`. Los ángulos crecen en sentido contrario a las agujas del reloj en la pantalla, con 0 hacia la derecha; la `y` de la pantalla crece hacia abajo.

**Tipos.** `clamp`, `between`, `rangechk`, `towards`, `remap`, `normalize` y `sgn` tienen una forma entera y otra `double`, que se elige según los argumentos.

## abs, sgn, min, max

```
BGDScript   double abs(double v)                  C   fabs(v)
            int sgn(int v)                            int64_t bgc_sign_int(int64_t v);
            double sgn(double v)                      double bgc_sign(double v);
            double min(double a, double b)            fmin(a, b)
            double max(double a, double b)            fmax(a, b)
```

`sgn` devuelve -1, 0 o 1.

```bgd
say(abs(-3));                             // 3
say(sgn(-2.5));                           // -1
say(min(4, 9));                           // 4
say(max(4, 9));                           // 9
```

```c
printf("%g\n", fabs(-3.0));               // 3
printf("%g\n", bgc_sign(-2.5));           // -1
printf("%g\n", fmin(4, 9));               // 4
printf("%g\n", fmax(4, 9));               // 9
```

## Redondeo

```
BGDScript   double round(double v)                C   round(v)
            double floor(double v)                    floor(v)
            double ceil(double v)                     ceil(v)
            double trunc(double v)                    trunc(v)
            double frac(double v)                     double bgc_frac(double v);
            double decimal(double v)                  double bgc_decimal(double v);
```

`round` va al entero más cercano, y las mitades se alejan de cero; `floor` hacia abajo, `ceil` hacia arriba y `trunc` hacia cero. `frac` es `v - floor(v)`, nunca negativo; `decimal` es `v - trunc(v)`, con el signo de `v`.

```bgd
say(round(-2.5));                         // -3
say(floor(-2.5));                         // -3
say(ceil(-2.5));                          // -2
say(trunc(-2.5));                         // -2
say(frac(-2.25));                         // 0.75
say(decimal(-2.25));                      // -0.25
```

```c
printf("%g\n", round(-2.5));              // -3
printf("%g\n", floor(-2.5));              // -3
printf("%g\n", ceil(-2.5));               // -2
printf("%g\n", trunc(-2.5));              // -2
printf("%g\n", bgc_frac(-2.25));          // 0.75
printf("%g\n", bgc_decimal(-2.25));       // -0.25
```

## Potencias y logaritmos

```
BGDScript   double sqrt(double v)                 C   sqrt(v)
            double pow(double base, double exp)       pow(base, exp)
            double exp(double v)                      exp(v)
            double log(double v)                      log(v)
            double log10(double v)                    log10(v)
```

`log` es el logaritmo natural.

```bgd
say(sqrt(16));                            // 4
say(pow(2, 10));                          // 1024
say(log10(1000));                         // 3
```

```c
printf("%g\n", sqrt(16));                 // 4
printf("%g\n", pow(2, 10));               // 1024
printf("%g\n", log10(1000));              // 3
```

## Restos

```
BGDScript   double fmod(double a, double b)       C   fmod(a, b)
            double modulus(double a, double b)        double bgc_modulus(double a, double b);
```

`fmod` conserva el signo de `a`. `modulus` (también `mmod`) suma `b` a un resultado negativo, así que con `b` positivo nunca es negativo.

```bgd
say(fmod(-7, 5));                         // -2
say(modulus(-7, 5));                      // 3
```

```c
printf("%g\n", fmod(-7, 5));              // -2
printf("%g\n", bgc_modulus(-7, 5));       // 3
```

## Valores especiales

```
BGDScript   int isinf(double v)                   C   isinf(v)
            int isnan(double v)                       isnan(v)
            int finite(double v)                      isfinite(v)
```

`isinf` devuelve 1 o -1 para un infinito, según su signo, y 0 en otro caso.

```bgd
say(isinf(-log(0)));                      // 1
say(isnan(sqrt(-1)));                     // 1
say(finite(1.5));                         // 1
```

```c
printf("%d\n", isinf(-log(0)) != 0);      // 1
printf("%d\n", isnan(sqrt(-1)) != 0);     // 1
printf("%d\n", isfinite(1.5) != 0);       // 1
```

## Trigonometría

```
BGDScript   double sin(int angle)                 C   double bgc_sin_deg(int64_t angle);
            double cos(int angle)                     double bgc_cos_deg(int64_t angle);
            double tan(int angle)                     double bgc_tan_deg(int64_t angle);
            double asin(double v)                     double bgc_asin_deg(double v);
            double acos(double v)                     double bgc_acos_deg(double v);
            double atan(double v)                     double bgc_atan_deg(double v);
            double atan2(double y, double x)          double bgc_atan2_deg(double y, double x);
            double rad(int angle)                     double bgc_rad_from_deg(int64_t angle);
            int deg(double radians)                   int64_t bgc_deg_from_rad(double rad);
```

Los ángulos y los resultados de las funciones inversas van en milésimas de grado. `rad` y `deg` convierten a radianes y desde radianes; `deg` pierde los decimales.

```bgd
say(sin(30000));                          // 0.5
say(cos(60000));                          // 0.5
say(atan2(1, 1));                         // 45000
say(rad(PI));                             // 3.141593
```

```c
printf("%g\n", bgc_sin_deg(30000));       // 0.5
printf("%g\n", bgc_cos_deg(60000));       // 0.5
printf("%g\n", bgc_atan2_deg(1, 1));      // 45000
printf("%f\n", bgc_rad_from_deg(180000)); // 3.141593
```

## near_angle

```
BGDScript   int near_angle(int angle, int target, int step)
C           int64_t bgc_near_angle(int64_t angle, int64_t dest, int64_t step);
```

Mueve `angle` como máximo `step` hacia `target`, por el camino corto. El resultado está entre 0 y 359999.

```bgd
say(near_angle(350000, 10000, 5000));     // 355000
```

```c
printf("%d\n", (int)bgc_near_angle(350000, 10000, 5000));    // 355000
```

## Puntos y vectores

```
BGDScript   double distance(double x1, double y1, double x2, double y2)     también: dist, fget_dist
C           double bgc_point_distance(double x1, double y1, double x2, double y2);

BGDScript   int fget_angle(double x1, double y1, double x2, double y2)
C           int64_t bgc_point_angle(double x1, double y1, double x2, double y2);

BGDScript   double mag(double dx, double dy)
C           double bgc_magnitude(double dx, double dy);

BGDScript   double get_distx(int angle, double distance)
C           double bgc_distx(int64_t angle, double distance);

BGDScript   double get_disty(int angle, double distance)
C           double bgc_disty(int64_t angle, double distance);
```

`distance` y `fget_angle` van del primer punto al segundo. `mag` es la longitud de un vector. `get_distx` y `get_disty` dan cuánto cambian `x` e `y` al avanzar `distance` en el ángulo `angle`.

```bgd
say(distance(0, 0, 3, 4));                // 5
say(fget_angle(0, 0, 0, -10));            // 90000
say(mag(3, 4));                           // 5
say(get_distx(0, 10));                    // 10
say(get_disty(90000, 10));                // -10
```

```c
printf("%g\n", bgc_point_distance(0, 0, 3, 4));          // 5
printf("%d\n", (int)bgc_point_angle(0, 0, 0, -10));      // 90000
printf("%g\n", bgc_magnitude(3, 4));                     // 5
printf("%g\n", bgc_distx(0, 10));                        // 10
printf("%g\n", bgc_disty(90000, 10));                    // -10
```

## Rangos

```
BGDScript   clamp(v, low, high)          C   bgc_clamp_int(v, low, high)          bgc_clamp
            between(v, a, b)                 bgc_between_int(v, a, b)             bgc_between
            rangechk(v, a, b)                bgc_range_check_int(v, a, b)         bgc_range_check
            wrap(int v, int a, int b)        bgc_wrap_int(v, a, b)
```

La segunda columna de nombres en C es la forma `double`.

- `clamp` devuelve `v` limitado al rango; `low` debe ser el menor.
- `between` devuelve 1 si `v` está en el rango, límites incluidos.
- `rangechk` devuelve -1 por debajo del rango, 0 dentro y 1 por encima.
- `wrap` trae `v` al rango como en un círculo. No se trata un `v` que quede por debajo del rango más que su tamaño.

`between` y `rangechk` aceptan los límites en cualquier orden.

```bgd
say(clamp(15, 0, 10));                    // 10
say(between(5, 10, 0));                   // 1
say(rangechk(-1, 0, 10));                 // -1
say(wrap(12, 0, 9));                      // 2
say(wrap(-1, 0, 9));                      // 9
```

```c
printf("%d\n", (int)bgc_clamp_int(15, 0, 10));           // 10
printf("%d\n", bgc_between_int(5, 10, 0));               // 1
printf("%d\n", bgc_range_check_int(-1, 0, 10));          // -1
printf("%d\n", (int)bgc_wrap_int(12, 0, 9));             // 2
printf("%d\n", (int)bgc_wrap_int(-1, 0, 9));             // 9
```

## towards

```
BGDScript   int towards(int from, int to, int step)
            double towards(double from, double to, double step)
C           int64_t bgc_towards_int(int64_t from, int64_t to, int64_t step);
            double bgc_towards(double from, double to, double step);
```

Devuelve `from` movido `step` hacia `to`, sin pasarse. El signo de `step` no importa.

```bgd
say(towards(10, 0, 3));                   // 7
say(towards(1, 0, 3));                    // 0
```

```c
printf("%d\n", (int)bgc_towards_int(10, 0, 3));          // 7
printf("%d\n", (int)bgc_towards_int(1, 0, 3));           // 0
```

## Interpolación

```
BGDScript   double lerp(double x, double y, double a)
C           double bgc_lerp(double x, double y, double a);

BGDScript   double invlerp(double x, double y, double value)
C           double bgc_inverse_lerp(double x, double y, double value);

BGDScript   remap(value, from_low, from_high, to_low, to_high)
C           bgc_remap_int(...)   bgc_remap(...)

BGDScript   double normalize(value, low, high)
C           double bgc_normalize(double value, double low, double high);
```

`lerp` da el punto en la fracción `a` entre `x` e `y`, e `invlerp` la fracción en la que está `value`. `remap` pasa un valor de un rango a otro; con enteros la división es entera. `normalize` es `(value - low) / (high - low)`.

```bgd
say(lerp(10, 20, 0.25));                  // 12.5
say(invlerp(10, 20, 15));                 // 0.5
say(remap(5, 0, 10, 0, 100));             // 50
say(normalize(5, 0, 20));                 // 0.25
```

```c
printf("%g\n", bgc_lerp(10, 20, 0.25));                  // 12.5
printf("%g\n", bgc_inverse_lerp(10, 20, 15));            // 0.5
printf("%d\n", (int)bgc_remap_int(5, 0, 10, 0, 100));    // 50
printf("%g\n", bgc_normalize(5, 0, 20));                 // 0.25
```

## Geometría

```
BGDScript   int intersect(x1, y1, x2, y2, x3, y3, x4, y4, &x, &y)
C           int bgc_intersect_segment_segment(x1, y1, x2, y2, x3, y3, x4, y4, &x, &y)

BGDScript   int intersect_line_circle(x1, y1, x2, y2, cx, cy, r, &xa, &ya, &xb, &yb)
C           int bgc_intersect_segment_circle(x1, y1, x2, y2, cx, cy, r, &xa, &ya, &xb, &yb)

BGDScript   int intersect_circle(cx1, cy1, cx2, cy2, r1, r2, &xa, &ya, &xb, &yb)
C           int bgc_intersect_circle_circle(cx1, cy1, r1, cx2, cy2, r2, &xa, &ya, &xb, &yb)

BGDScript   double ortho(x1, y1, x2, y2, px, py, &x, &y)
C           double bgc_orthogonal_projection(x1, y1, x2, y2, px, py, &x, &y)

BGDScript   double project(x1, y1, x2, y2, px, py, &x4, &y4, &x5, &y5)
C           double bgc_parallel_through_point(x1, y1, x2, y2, px, py, &x4, &y4, &x5, &y5)
```

Todos los valores son `double`, y los resultados se escriben a través de los punteros.

- `intersect` devuelve 1 y el punto donde se cruzan dos segmentos, o 0.
- `intersect_line_circle` e `intersect_circle` devuelven cuántos puntos hay: 0, 1 o 2.
- `ortho` devuelve la distancia del punto `(px, py)` a la recta, y el punto más cercano de la recta.
- `project` mueve el segmento en paralelo para que su recta pase por `(px, py)`, y devuelve la distancia entre las dos rectas.

**El orden de `intersect_circle` es distinto**: BGDScript recibe los dos centros y después los dos radios; C recibe cada radio tras su centro.

```bgd
double x, y, x2, y2;
say(intersect(0, 0, 10, 10, 0, 10, 10, 0, &x, &y));               // 1
say(x + " " + y);                                                 // 5 5
say(intersect_circle(0, 0, 8, 0, 5, 5, &x, &y, &x2, &y2));        // 2
say(ortho(0, 0, 10, 0, 4, 3, &x, &y));                            // 3
say(x + " " + y);                                                 // 4 0
```

```c
double x, y, x2, y2;
printf("%d\n", bgc_intersect_segment_segment(0, 0, 10, 10, 0, 10, 10, 0, &x, &y));    // 1
printf("%g %g\n", x, y);                                                              // 5 5
printf("%d\n", bgc_intersect_circle_circle(0, 0, 5, 8, 0, 5, &x, &y, &x2, &y2));      // 2
printf("%g\n", bgc_orthogonal_projection(0, 0, 10, 0, 4, 3, &x, &y));                 // 3
printf("%g %g\n", x, y);                                                              // 4 0
```

## Números aleatorios

```
BGDScript   int rand(int a, int b)
C           int64_t bgc_rand_range(int64_t a, int64_t b);

BGDScript   int rand_seed(int seed)
C           void bgc_rand_seed(int64_t seed);
```

`rand` devuelve un entero de `a` a `b`, los dos incluidos. La misma semilla da la misma secuencia en la misma plataforma.

```bgd
rand_seed(7);
int first = rand(1, 6);
rand_seed(7);
say(rand(1, 6) == first);                 // 1
say(between(first, 1, 6));                // 1
```

```c
bgc_rand_seed(7);
int64_t first = bgc_rand_range(1, 6);
bgc_rand_seed(7);
printf("%d\n", bgc_rand_range(1, 6) == first);     // 1
printf("%d\n", bgc_between_int(first, 1, 6));      // 1
```

## Ejemplo

Un disparo que gira hacia su objetivo hasta alcanzarlo.

```bgd
import "libmod_misc";

private
    double x, y;
    int angle, steps;
end

begin
    while (distance(x, y, 100, -100) > 10 && steps < 100)
        angle = near_angle(angle, fget_angle(x, y, 100, -100), 15000);
        x += get_distx(angle, 10);
        y += get_disty(angle, 10);
        steps++;
    end
    say(steps + " steps, angle " + angle);
end
```

El mismo programa en C:

```c
#include <stdio.h>
#include <bgdcore/bgdcore.h>

int main(void) {
    double x = 0, y = 0;
    int64_t angle = 0;
    int steps = 0;

    while (bgc_point_distance(x, y, 100, -100) > 10 && steps < 100) {
        angle = bgc_near_angle(angle, bgc_point_angle(x, y, 100, -100), 15000);
        x += bgc_distx(angle, 10);
        y += bgc_disty(angle, 10);
        steps++;
    }
    printf("%d steps, angle %d\n", steps, (int)angle);
    return 0;
}
```
