# 2. Reference: in-app purchases

Google Play purchases of one-time products on Android. In BGDScript they come from `libmod_iap`; in C they are in `<bgdcore/iap.h>`. On other platforms the functions exist and do nothing. For Steam, see [Steam purchases](02-steam.md#purchases).

| Function | What it does |
|---|---|
| [`iap_initialize`](#iap_initialize) | Connect to Google Play |
| [`iap_get_price`](#iap_get_price) | Price of a product |
| [`iap_purchase`](#iap_purchase) | Buy |
| [`iap_poll_event`](#events) | What happened |
| [`iap_get_last_purchase_sku`, `..._token`](#the-purchase) | What was bought |
| [`iap_consume`](#iap_consume) | Spend a product, so it can be bought again |

## Common concepts

The game must be packaged with `bgd3c -t android`. Real purchases need the application published in Google Play Console (a test track is enough) with its products created there; a product is named by its ID, here `sku`.

The examples of this page show the values outside Android.

## Example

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

Starts the connection, answered by `IAP_EVENT_SETUP_OK` (BGDScript) / `BGC_IAP_EVENT_SETUP_OK` (C) or `IAP_EVENT_SETUP_FAIL` (BGDScript) / `BGC_IAP_EVENT_SETUP_FAIL` (C). Returns 1, or 0 where there are no purchases. After connecting, purchases that were paid and not consumed (the game was closed half way) arrive again as `IAP_EVENT_PURCHASE_OK` (BGDScript) / `BGC_IAP_EVENT_PURCHASE_OK` (C).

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

The price with its currency, as Google Play writes it. The first call asks for it and returns `"..."` until it arrives, so it can be called every frame. `"N/A"` means Play does not know the product or there are no purchases on the platform; `"0.00"`, on Android, that `iap_initialize` was not called.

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

Opens the purchase screen of Google Play. The outcome arrives as an event.

```bgd
say(iap_purchase("coins_100"));    // 0
```

```c
printf("%d\n", (int)bgc_iap_purchase("coins_100"));    // 0
```

## Events

```
BGDScript   int iap_poll_event()
C           int64_t bgc_iap_poll_event(void);
```

Returns the next event, or `IAP_EVENT_NONE` (BGDScript) / `BGC_IAP_EVENT_NONE` (C) (0). In C the names begin with `BGC_`.

| Event (BGDScript) | C | Meaning |
|---|---|---|
| `IAP_EVENT_SETUP_OK`, `IAP_EVENT_SETUP_FAIL` | `BGC_IAP_EVENT_SETUP_OK`, `BGC_IAP_EVENT_SETUP_FAIL` | Connected to Google Play, or not |
| `IAP_EVENT_PURCHASE_OK` | `BGC_IAP_EVENT_PURCHASE_OK` | A product was bought |
| `IAP_EVENT_PURCHASE_CANCEL`, `IAP_EVENT_PURCHASE_FAIL` | `BGC_IAP_EVENT_PURCHASE_CANCEL`, `BGC_IAP_EVENT_PURCHASE_FAIL` | The player cancelled, or it failed |
| `IAP_EVENT_CONSUME_OK`, `IAP_EVENT_CONSUME_FAIL` | `BGC_IAP_EVENT_CONSUME_OK`, `BGC_IAP_EVENT_CONSUME_FAIL` | Answer to `iap_consume` |

A purchase pending payment sends `PURCHASE_OK` only once it is paid.

```bgd
say(iap_poll_event() == IAP_EVENT_NONE);    // 1
```

```c
printf("%d\n", bgc_iap_poll_event() == BGC_IAP_EVENT_NONE);    // 1
```

## The purchase

```
BGDScript   string iap_get_last_purchase_sku()
            string iap_get_last_purchase_token()
C           const char *bgc_iap_get_last_purchase_sku(void);
            const char *bgc_iap_get_last_purchase_token(void);
```

The product and the token of the last `IAP_EVENT_PURCHASE_OK` (BGDScript) / `BGC_IAP_EVENT_PURCHASE_OK` (C) returned by `iap_poll_event`. A game that sells something of value should verify the token on its own server.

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

Marks a purchase as spent, for products bought again and again (coins, lives). A product that is kept for ever is not consumed. Every purchase is acknowledged by itself.

```bgd
say(iap_consume("token"));    // 0
```

```c
printf("%d\n", (int)bgc_iap_consume("token"));    // 0
```

Complete example: `examples/31-iap-test`.
