# 2. Referencia: anuncios

Anuncios de Google AdMob en Android. En BGDScript vienen de `libmod_ads`; en C están en `<bgdcore/ads.h>`. En otras plataformas las funciones existen y no hacen nada, así que el mismo programa compila en todas.

| Función | Qué hace |
|---|---|
| [`ads_initialize`](#ads_initialize) | Arrancar |
| [`ads_show_banner`, `ads_hide_banner`](#banner) | *Banner* |
| [`ads_load_interstitial`, ...](#intersticial) | Anuncio a pantalla completa |
| [`ads_load_rewarded`, ...](#con-recompensa) | Anuncio que se ve a cambio de una recompensa |
| [`ads_check_consent`, ...](#consentimiento-y-público) | Consentimiento y público |
| [`ads_poll_event`](#eventos) | Qué ha pasado |

## Conceptos comunes

Para los anuncios el juego debe empaquetarse con `bgd3c -t android`. El identificador de aplicación de AdMob va en `android_admob_app_id` de `package.ini`; vacío, se usa el de prueba de Google.

Cada anuncio tiene un **identificador de bloque de anuncios** creado en AdMob. Mientras desarrollas usa los bloques de prueba de Google, que nunca se cobran:

| Clase | Bloque de prueba |
|---|---|
| *Banner* | `ca-app-pub-3940256099942544/6300978111` |
| Intersticial | `ca-app-pub-3940256099942544/1033173712` |
| Con recompensa | `ca-app-pub-3940256099942544/5224354917` |

La carga lleva tiempo: pídela con antelación y comprueba antes de mostrar. Las funciones devuelven 1 cuando se hace la petición y 0 antes de `ads_initialize`, y fuera de Android.

Los ejemplos de esta página muestran los valores fuera de Android.

## Ejemplo

```bgd
import "libmod_misc";
import "libmod_ads";

private
    int coins;

begin
    say(ads_initialize());                    // 0
    ads_load_rewarded("ca-app-pub-3940256099942544/5224354917");
    frame;
    if (ads_is_rewarded_loaded())
        ads_show_rewarded();
    end
    if (ads_poll_event() == ADS_EVENT_REWARDED_EARNED)
        coins += 100;
    end
    say(coins);                               // 0
end
```

```c
#include <stdio.h>
#include <bgdcore/ads.h>

int main(void) {
    int coins = 0;
    printf("%d\n", (int)bgc_ads_initialize());    // 0
    bgc_ads_load_rewarded("ca-app-pub-3940256099942544/5224354917");
    if (bgc_ads_is_rewarded_loaded())
        bgc_ads_show_rewarded();
    if (bgc_ads_poll_event() == BGC_ADS_EVENT_REWARDED_EARNED)
        coins += 100;
    printf("%d\n", coins);                        // 0
    return 0;
}
```

## ads_initialize

```
BGDScript   int ads_initialize()
C           int64_t bgc_ads_initialize(void);
```

Arranca los anuncios. Llámala antes que a las demás. Devuelve 0 fuera de Android.

```bgd
say(ads_initialize());    // 0
```

```c
printf("%d\n", (int)bgc_ads_initialize());    // 0
```

## Banner

```
BGDScript   int ads_show_banner(string unit, int position)
            int ads_hide_banner()
C           int64_t bgc_ads_show_banner(const char *unit, int64_t position);
            int64_t bgc_ads_hide_banner(void);
```

Muestra un *banner* sobre el juego, en `ADS_BANNER_POS_TOP` (BGDScript) / `BGC_ADS_BANNER_POS_TOP` (C) o `ADS_BANNER_POS_BOTTOM` (BGDScript) / `BGC_ADS_BANNER_POS_BOTTOM` (C), sustituyendo al que hubiera.

```bgd
say(ads_show_banner("ca-app-pub-3940256099942544/6300978111", ADS_BANNER_POS_BOTTOM));    // 0
say(ads_hide_banner());                                                                   // 0
```

```c
printf("%d\n", (int)bgc_ads_show_banner("ca-app-pub-3940256099942544/6300978111", BGC_ADS_BANNER_POS_BOTTOM));    // 0
printf("%d\n", (int)bgc_ads_hide_banner());                                                                       // 0
```

## Intersticial

```
BGDScript   int ads_load_interstitial(string unit)
            int ads_is_interstitial_loaded()
            int ads_show_interstitial()
C           int64_t bgc_ads_load_interstitial(const char *unit);
            int64_t bgc_ads_is_interstitial_loaded(void);
            int64_t bgc_ads_show_interstitial(void);
```

Un anuncio a pantalla completa. `show` devuelve 0 si no hay ninguno cargado. Al cerrarse llega `ADS_EVENT_INTERSTITIAL_CLOSED` (BGDScript) / `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` (C); carga entonces el siguiente.

```bgd
ads_load_interstitial("ca-app-pub-3940256099942544/1033173712");
say(ads_is_interstitial_loaded());    // 0
say(ads_show_interstitial());         // 0
```

```c
bgc_ads_load_interstitial("ca-app-pub-3940256099942544/1033173712");
printf("%d\n", (int)bgc_ads_is_interstitial_loaded());    // 0
printf("%d\n", (int)bgc_ads_show_interstitial());         // 0
```

## Con recompensa

```
BGDScript   int ads_load_rewarded(string unit)
            int ads_is_rewarded_loaded()
            int ads_show_rewarded()
C           int64_t bgc_ads_load_rewarded(const char *unit);
            int64_t bgc_ads_is_rewarded_loaded(void);
            int64_t bgc_ads_show_rewarded(void);
```

Un anuncio que el jugador ve para conseguir algo. Da la recompensa con `ADS_EVENT_REWARDED_EARNED` (BGDScript) / `BGC_ADS_EVENT_REWARDED_EARNED` (C), no al mostrarlo. `show` devuelve 0 si no hay ninguno cargado.

```bgd
say(ads_is_rewarded_loaded());    // 0
```

```c
printf("%d\n", (int)bgc_ads_is_rewarded_loaded());    // 0
```

## Consentimiento y público

```
BGDScript   int ads_check_consent()
            int ads_show_consent_form()
            int ads_set_child_directed(int value)
C           int64_t bgc_ads_check_consent(void);
            int64_t bgc_ads_show_consent_form(void);
            int64_t bgc_ads_set_child_directed(int64_t value);
```

En el Espacio Económico Europeo hay que preguntar al jugador antes de mostrar anuncios. Llama a `ads_check_consent`, espera `ADS_EVENT_CONSENT_READY` (BGDScript) / `BGC_ADS_EVENT_CONSENT_READY` (C), llama a `ads_show_consent_form` (solo muestra el formulario si hace falta) y espera `ADS_EVENT_CONSENT_FORM_DISMISSED` (BGDScript) / `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED` (C). Una vez llamada `ads_check_consent`, no se carga ningún anuncio mientras falte el consentimiento.

`set_child_directed`: 1 para contenido dirigido a niños, 0 si no lo es, otro valor si no se especifica.

Para ver el formulario desde otro sitio, con un APK de depuración, arráncalo con `adb shell am start -n <paquete>/.Activity_<juego> --es bgd3_consent <id>`, donde `<id>` es el identificador del dispositivo que la biblioteca de consentimiento escribe en `logcat`.

```bgd
say(ads_check_consent());    // 0
```

```c
printf("%d\n", (int)bgc_ads_check_consent());    // 0
```

## Eventos

```
BGDScript   int ads_poll_event()
C           int64_t bgc_ads_poll_event(void);
```

Devuelve el siguiente evento, o `ADS_EVENT_NONE` (BGDScript) / `BGC_ADS_EVENT_NONE` (C) (0). Los eventos se acumulan en cola, por ejemplo mientras un anuncio tapa el juego. En C los nombres empiezan por `BGC_`.

| Evento (BGDScript) | C | Significado |
|---|---|---|
| `ADS_EVENT_INTERSTITIAL_LOADED` | `BGC_ADS_EVENT_INTERSTITIAL_LOADED` | Hay un anuncio a pantalla completa listo |
| `ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | `BGC_ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | No se pudo cargar |
| `ADS_EVENT_INTERSTITIAL_CLOSED` | `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` | Se cerró el anuncio a pantalla completa |
| `ADS_EVENT_REWARDED_LOADED` | `BGC_ADS_EVENT_REWARDED_LOADED` | Hay un anuncio con recompensa listo |
| `ADS_EVENT_REWARDED_LOAD_FAILED` | `BGC_ADS_EVENT_REWARDED_LOAD_FAILED` | No se pudo cargar |
| `ADS_EVENT_REWARDED_EARNED` | `BGC_ADS_EVENT_REWARDED_EARNED` | El jugador ganó la recompensa |
| `ADS_EVENT_REWARDED_CLOSED` | `BGC_ADS_EVENT_REWARDED_CLOSED` | Se cerró el anuncio con recompensa |
| `ADS_EVENT_REWARDED_SHOW_FAILED` | `BGC_ADS_EVENT_REWARDED_SHOW_FAILED` | No se pudo mostrar |
| `ADS_EVENT_CONSENT_READY`, `ADS_EVENT_CONSENT_ERROR` | `BGC_ADS_EVENT_CONSENT_READY`, `BGC_ADS_EVENT_CONSENT_ERROR` | Respuesta a `ads_check_consent` |
| `ADS_EVENT_CONSENT_FORM_DISMISSED`, `ADS_EVENT_CONSENT_FORM_ERROR` | `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED`, `BGC_ADS_EVENT_CONSENT_FORM_ERROR` | Respuesta a `ads_show_consent_form` |

Una carga también falla mientras falta el consentimiento.

```bgd
say(ads_poll_event() == ADS_EVENT_NONE);    // 1
```

```c
printf("%d\n", bgc_ads_poll_event() == BGC_ADS_EVENT_NONE);    // 1
```

Ejemplos completos: `examples/28-ads`, `29-ads-consent` y `30-ads-rewarded`.
