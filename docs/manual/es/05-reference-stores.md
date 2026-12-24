# Apéndice: constantes de `libmod_steam`, `libmod_ads` y `libmod_iap`

Estos módulos no tienen variables predefinidas. Llama a la función `*_poll_event` de cada módulo en cada *frame* hasta que devuelva 0.

## Steam

Las devuelve `steam_poll_event` ([Steam](02-steam.md)).

| BGDScript | C | Valor | Significado |
|---|---|---|---|
| `STEAM_EVENT_NONE` | `BGC_STEAM_EVENT_NONE` | 0 | Nada pendiente |
| `STEAM_EVENT_PURCHASE_OK`, `STEAM_EVENT_PURCHASE_CANCEL`, `STEAM_EVENT_PURCHASE_FAIL` | `BGC_STEAM_EVENT_PURCHASE_OK`, `BGC_STEAM_EVENT_PURCHASE_CANCEL`, `BGC_STEAM_EVENT_PURCHASE_FAIL` | 1, 2, 3 | Resultado de una compra |
| `STEAM_EVENT_INVENTORY_OK`, `STEAM_EVENT_INVENTORY_FAIL` | `BGC_STEAM_EVENT_INVENTORY_OK`, `BGC_STEAM_EVENT_INVENTORY_FAIL` | 4, 5 | El inventario se leyó, o no |
| `STEAM_EVENT_CONSUME_OK`, `STEAM_EVENT_CONSUME_FAIL` | `BGC_STEAM_EVENT_CONSUME_OK`, `BGC_STEAM_EVENT_CONSUME_FAIL` | 6, 7 | Los objetos se consumieron, o no |
| `STEAM_EVENT_PRICES_OK`, `STEAM_EVENT_PRICES_FAIL` | `BGC_STEAM_EVENT_PRICES_OK`, `BGC_STEAM_EVENT_PRICES_FAIL` | 8, 9 | Los precios llegaron, o no |

## Anuncios

Ver [anuncios](02-ads.md).

| BGDScript | C | Valor | Significado |
|---|---|---|---|
| `ADS_BANNER_POS_TOP`, `ADS_BANNER_POS_BOTTOM` | `BGC_ADS_BANNER_POS_TOP`, `BGC_ADS_BANNER_POS_BOTTOM` | 0, 1 | Dónde se muestra el *banner* |
| `ADS_EVENT_NONE` | `BGC_ADS_EVENT_NONE` | 0 | Nada pendiente |
| `ADS_EVENT_INTERSTITIAL_CLOSED` | `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` | 1 | Se cerró el anuncio a pantalla completa |
| `ADS_EVENT_REWARDED_LOADED` | `BGC_ADS_EVENT_REWARDED_LOADED` | 2 | Hay un anuncio con recompensa listo |
| `ADS_EVENT_REWARDED_SHOW_FAILED` | `BGC_ADS_EVENT_REWARDED_SHOW_FAILED` | 3 | No se pudo mostrar |
| `ADS_EVENT_REWARDED_CLOSED` | `BGC_ADS_EVENT_REWARDED_CLOSED` | 4 | Se cerró el anuncio con recompensa |
| `ADS_EVENT_REWARDED_EARNED` | `BGC_ADS_EVENT_REWARDED_EARNED` | 5 | El jugador ganó la recompensa |
| `ADS_EVENT_CONSENT_READY`, `ADS_EVENT_CONSENT_ERROR` | `BGC_ADS_EVENT_CONSENT_READY`, `BGC_ADS_EVENT_CONSENT_ERROR` | 6, 7 | Respuesta a `ads_check_consent` |
| `ADS_EVENT_CONSENT_FORM_DISMISSED`, `ADS_EVENT_CONSENT_FORM_ERROR` | `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED`, `BGC_ADS_EVENT_CONSENT_FORM_ERROR` | 8, 9 | Respuesta a `ads_show_consent_form` |
| `ADS_EVENT_INTERSTITIAL_LOADED`, `ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | `BGC_ADS_EVENT_INTERSTITIAL_LOADED`, `BGC_ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | 10, 11 | Hay un anuncio a pantalla completa listo, o no se pudo cargar |
| `ADS_EVENT_REWARDED_LOAD_FAILED` | `BGC_ADS_EVENT_REWARDED_LOAD_FAILED` | 12 | No se pudo cargar un anuncio con recompensa |

## Compras

Las devuelve `iap_poll_event` ([compras](02-iap.md)).

| BGDScript | C | Valor | Significado |
|---|---|---|---|
| `IAP_EVENT_NONE` | `BGC_IAP_EVENT_NONE` | 0 | Nada pendiente |
| `IAP_EVENT_SETUP_OK`, `IAP_EVENT_SETUP_FAIL` | `BGC_IAP_EVENT_SETUP_OK`, `BGC_IAP_EVENT_SETUP_FAIL` | 1, 2 | Conectado a la tienda, o no |
| `IAP_EVENT_PURCHASE_OK`, `IAP_EVENT_PURCHASE_CANCEL`, `IAP_EVENT_PURCHASE_FAIL` | `BGC_IAP_EVENT_PURCHASE_OK`, `BGC_IAP_EVENT_PURCHASE_CANCEL`, `BGC_IAP_EVENT_PURCHASE_FAIL` | 3, 4, 5 | Resultado de una compra |
| `IAP_EVENT_CONSUME_OK`, `IAP_EVENT_CONSUME_FAIL` | `BGC_IAP_EVENT_CONSUME_OK`, `BGC_IAP_EVENT_CONSUME_FAIL` | 6, 7 | Respuesta a `iap_consume` |
