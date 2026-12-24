# 2. Reference: mathematics

In BGDScript these functions come from `libmod_misc`. In C they are in `<bgdcore/math.h>`, `<bgdcore/fmath.h>`, `<bgdcore/geometry.h>` and `<bgdcore/util.h>`; where BGD3 has no function, use `<math.h>`.

| Function | What it does |
|---|---|
| [`abs`, `sgn`, `min`, `max`](#abs-sgn-min-max) | Sign and extremes |
| [`round`, ...](#rounding) | Rounding and decimals |
| [`sqrt`, `pow`, ...](#powers-and-logarithms) | Powers and logarithms |
| [`fmod`, `modulus`](#remainders) | Remainder of a division |
| [`isinf`, `isnan`, `finite`](#special-values) | Special values |
| [`sin`, `cos`, ...](#trigonometry) | Trigonometry |
| [`near_angle`](#near_angle) | Turn towards an angle |
| [`distance`, `fget_angle`, ...](#points-and-vectors) | Points and vectors |
| [`clamp`, `between`, `rangechk`, `wrap`](#ranges) | Keep or test a range |
| [`towards`](#towards) | Advance to a value |
| [`lerp`, `remap`, ...](#interpolation) | Interpolation |
| [`intersect`, `ortho`, ...](#geometry) | Lines and circles |
| [`rand`, `rand_seed`](#random-numbers) | Random numbers |

## Common concepts

**Angles** are integers in thousandths of a degree: 90000 is 90°. In BGDScript `PI` is 180000; in C write `180000`. Angles grow counterclockwise on screen, with 0 to the right; screen `y` grows downwards.

**Types.** `clamp`, `between`, `rangechk`, `towards`, `remap`, `normalize` and `sgn` have an integer and a `double` form, chosen by the arguments.

## abs, sgn, min, max

```
BGDScript   double abs(double v)                  C   fabs(v)
            int sgn(int v)                            int64_t bgc_sign_int(int64_t v);
            double sgn(double v)                      double bgc_sign(double v);
            double min(double a, double b)            fmin(a, b)
            double max(double a, double b)            fmax(a, b)
```

`sgn` returns -1, 0 or 1.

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

## Rounding

```
BGDScript   double round(double v)                C   round(v)
            double floor(double v)                    floor(v)
            double ceil(double v)                     ceil(v)
            double trunc(double v)                    trunc(v)
            double frac(double v)                     double bgc_frac(double v);
            double decimal(double v)                  double bgc_decimal(double v);
```

`round` goes to the nearest integer, halves away from zero; `floor` down, `ceil` up and `trunc` towards zero. `frac` is `v - floor(v)`, never negative; `decimal` is `v - trunc(v)`, with the sign of `v`.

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

## Powers and logarithms

```
BGDScript   double sqrt(double v)                 C   sqrt(v)
            double pow(double base, double exp)       pow(base, exp)
            double exp(double v)                      exp(v)
            double log(double v)                      log(v)
            double log10(double v)                    log10(v)
```

`log` is the natural logarithm.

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

## Remainders

```
BGDScript   double fmod(double a, double b)       C   fmod(a, b)
            double modulus(double a, double b)        double bgc_modulus(double a, double b);
```

`fmod` keeps the sign of `a`. `modulus` (also `mmod`) adds `b` to a negative result, so with a positive `b` it is never negative.

```bgd
say(fmod(-7, 5));                         // -2
say(modulus(-7, 5));                      // 3
```

```c
printf("%g\n", fmod(-7, 5));              // -2
printf("%g\n", bgc_modulus(-7, 5));       // 3
```

## Special values

```
BGDScript   int isinf(double v)                   C   isinf(v)
            int isnan(double v)                       isnan(v)
            int finite(double v)                      isfinite(v)
```

`isinf` returns 1 or -1 for an infinity, with its sign, and 0 otherwise.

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

## Trigonometry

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

Angles and results of the inverse functions are in thousandths of a degree. `rad` and `deg` convert to and from radians; `deg` drops the decimals.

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

Moves `angle` at most `step` towards `target`, the short way round. The result is between 0 and 359999.

```bgd
say(near_angle(350000, 10000, 5000));     // 355000
```

```c
printf("%d\n", (int)bgc_near_angle(350000, 10000, 5000));    // 355000
```

## Points and vectors

```
BGDScript   double distance(double x1, double y1, double x2, double y2)     also: dist, fget_dist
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

`distance` and `fget_angle` go from the first point to the second. `mag` is the length of a vector. `get_distx` and `get_disty` give how much `x` and `y` change when advancing `distance` at `angle`.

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

## Ranges

```
BGDScript   clamp(v, low, high)          C   bgc_clamp_int(v, low, high)          bgc_clamp
            between(v, a, b)                 bgc_between_int(v, a, b)             bgc_between
            rangechk(v, a, b)                bgc_range_check_int(v, a, b)         bgc_range_check
            wrap(int v, int a, int b)        bgc_wrap_int(v, a, b)
```

The second column of C names is the `double` form.

- `clamp` returns `v` limited to the range; `low` must be the smaller one.
- `between` returns 1 if `v` is in the range, limits included.
- `rangechk` returns -1 below the range, 0 inside and 1 above.
- `wrap` brings `v` into the range as a circle. A `v` further below the range than its size is not handled.

`between` and `rangechk` accept the limits in either order.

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

Returns `from` moved by `step` towards `to`, without passing it. The sign of `step` does not matter.

```bgd
say(towards(10, 0, 3));                   // 7
say(towards(1, 0, 3));                    // 0
```

```c
printf("%d\n", (int)bgc_towards_int(10, 0, 3));          // 7
printf("%d\n", (int)bgc_towards_int(1, 0, 3));           // 0
```

## Interpolation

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

`lerp` gives the point at fraction `a` between `x` and `y`, and `invlerp` the fraction where `value` is. `remap` moves a value from one range to another; with integers the division is an integer one. `normalize` is `(value - low) / (high - low)`.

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

## Geometry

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

All values are `double`, and results are written through the pointers.

- `intersect` returns 1 and the point where two segments cross, or 0.
- `intersect_line_circle` and `intersect_circle` return how many points there are: 0, 1 or 2.
- `ortho` returns the distance from the point `(px, py)` to the line, and the closest point of the line.
- `project` moves the segment in parallel so that its line passes through `(px, py)`, and returns the distance between both lines.

**The order of `intersect_circle` differs**: BGDScript takes both centres and then both radii; C takes each radius after its centre.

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

## Random numbers

```
BGDScript   int rand(int a, int b)
C           int64_t bgc_rand_range(int64_t a, int64_t b);

BGDScript   int rand_seed(int seed)
C           void bgc_rand_seed(int64_t seed);
```

`rand` returns an integer from `a` to `b`, both included. The same seed gives the same sequence on the same platform.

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

## Example

A shot that turns towards its target until it reaches it.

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

The same program in C:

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
