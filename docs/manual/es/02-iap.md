# 2. Referencia: compras dentro de la aplicación

Compras de productos de un solo pago en Google Play, en Android. En BGDScript vienen de `libmod_iap`; en C están en `<bgdcore/iap.h>`. En otras plataformas las funciones existen y no hacen nada. Para Steam, ver [compras en Steam](02-steam.md#compras).

| Función | Qué hace |
|---|---|
| [`iap_initialize`](#iap_initialize) | Conectar con Google Play |
| [`iap_get_price`](#iap_get_price) | Precio de un producto |
| [`iap_purchase`](#iap_purchase) | Comprar |
| [`iap_poll_event`](#eventos) | Qué ha pasado |
| [`iap_get_last_purchase_sku`, `..._token`](#la-compra) | Qué se compró |
| [`iap_consume`](#iap_consume) | Gastar un producto, para poder comprarlo otra vez |

## Conceptos comunes

El juego debe empaquetarse con `bgd3c -t android`. Las compras reales necesitan la aplicación publicada en Google Play Console (basta una pista de pruebas) con sus productos creados allí; un producto se nombra por su identificador, aquí `sku`.

Los ejemplos de esta página muestran los valores fuera de Android.

## Ejemplo

```bgd
import "libmod_misc";
import "libmod_iap";

private
    int coins;

begin
    iap_initialize();
    frame;
    switch (iap_poll_event())
        case IAP_EVENT_SETUP_OK:
            iap_purchase("coins_100");
        end
        case IAP_EVENT_PURCHASE_OK:
            coins += 100;
            iap_consume(iap_get_last_purchase_token());
        end
    end
    say(coins);                               // 0
end
```

```c
#include <stdio.h>
#include <bgdcore/iap.h>

int main(void) {
    int coins = 0;
    bgc_iap_initialize();
    switch (bgc_iap_poll_event()) {
        case BGC_IAP_EVENT_SETUP_OK:
            bgc_iap_purchase("coins_100");
            break;
        case BGC_IAP_EVENT_PURCHASE_OK:
            coins += 100;
            bgc_iap_consume(bgc_iap_get_last_purchase_token());
            break;
    }
    printf("%d\n", coins);                    // 0
    return 0;
}
```

## iap_initialize

```
BGDScript   int iap_initialize()
C           int64_t bgc_iap_initialize(void);
```

Inicia la conexión, que se responde con `IAP_EVENT_SETUP_OK` (BGDScript) / `BGC_IAP_EVENT_SETUP_OK` (C) o `IAP_EVENT_SETUP_FAIL` (BGDScript) / `BGC_IAP_EVENT_SETUP_FAIL` (C). Devuelve 1, o 0 donde no hay compras. Tras conectar, las compras pagadas y no consumidas (el juego se cerró a medias) llegan de nuevo como `IAP_EVENT_PURCHASE_OK` (BGDScript) / `BGC_IAP_EVENT_PURCHASE_OK` (C).

```bgd
say(iap_initialize());    // 0
```

```c
printf("%d\n", (int)bgc_iap_initialize());    // 0
```

## iap_get_price

```
BGDScript   string iap_get_price(string sku)
C           const char *bgc_iap_get_price(const char *sku);
```

El precio con su moneda, como lo escribe Google Play. La primera llamada lo pide y devuelve `"..."` hasta que llega, así que puede llamarse en cada *frame*. `"N/A"` significa que Play no conoce el producto o que no hay compras en la plataforma; `"0.00"`, en Android, que no se llamó a `iap_initialize`.

```bgd
say(iap_get_price("coins_100"));    // N/A
```

```c
puts(bgc_iap_get_price("coins_100"));    // N/A
```

## iap_purchase

```
BGDScript   int iap_purchase(string sku)
C           int64_t bgc_iap_purchase(const char *sku);
```

Abre la pantalla de compra de Google Play. El resultado llega como evento.

```bgd
say(iap_purchase("coins_100"));    // 0
```

```c
printf("%d\n", (int)bgc_iap_purchase("coins_100"));    // 0
```

## Eventos

```
BGDScript   int iap_poll_event()
C           int64_t bgc_iap_poll_event(void);
```

Devuelve el siguiente evento, o `IAP_EVENT_NONE` (BGDScript) / `BGC_IAP_EVENT_NONE` (C) (0). En C los nombres empiezan por `BGC_`.

| Evento (BGDScript) | C | Significado |
|---|---|---|
| `IAP_EVENT_SETUP_OK`, `IAP_EVENT_SETUP_FAIL` | `BGC_IAP_EVENT_SETUP_OK`, `BGC_IAP_EVENT_SETUP_FAIL` | Conectado a Google Play, o no |
| `IAP_EVENT_PURCHASE_OK` | `BGC_IAP_EVENT_PURCHASE_OK` | Se compró un producto |
| `IAP_EVENT_PURCHASE_CANCEL`, `IAP_EVENT_PURCHASE_FAIL` | `BGC_IAP_EVENT_PURCHASE_CANCEL`, `BGC_IAP_EVENT_PURCHASE_FAIL` | El jugador canceló, o falló |
| `IAP_EVENT_CONSUME_OK`, `IAP_EVENT_CONSUME_FAIL` | `BGC_IAP_EVENT_CONSUME_OK`, `BGC_IAP_EVENT_CONSUME_FAIL` | Respuesta a `iap_consume` |

Una compra pendiente de pago envía `PURCHASE_OK` solo cuando se paga.

```bgd
say(iap_poll_event() == IAP_EVENT_NONE);    // 1
```

```c
printf("%d\n", bgc_iap_poll_event() == BGC_IAP_EVENT_NONE);    // 1
```

## La compra

```
BGDScript   string iap_get_last_purchase_sku()
            string iap_get_last_purchase_token()
C           const char *bgc_iap_get_last_purchase_sku(void);
            const char *bgc_iap_get_last_purchase_token(void);
```

El producto y el *token* del último `IAP_EVENT_PURCHASE_OK` (BGDScript) / `BGC_IAP_EVENT_PURCHASE_OK` (C) devuelto por `iap_poll_event`. Un juego que venda algo de valor debería verificar el *token* en su propio servidor.

```bgd
say("[" + iap_get_last_purchase_sku() + "]");    // []
```

```c
printf("[%s]\n", bgc_iap_get_last_purchase_sku());    // []
```

## iap_consume

```
BGDScript   int iap_consume(string token)
C           int64_t bgc_iap_consume(const char *token);
```

Marca una compra como gastada, para productos que se compran una y otra vez (monedas, vidas). Un producto que se conserva para siempre no se consume. El reconocimiento de cada compra es automático.

```bgd
say(iap_consume("token"));    // 0
```

```c
printf("%d\n", (int)bgc_iap_consume("token"));    // 0
```

Ejemplo completo: `examples/31-iap-test`.
