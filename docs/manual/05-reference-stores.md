# Appendix: constants of `libmod_steam`, `libmod_ads` and `libmod_iap`

These modules have no predefined variables. Call the `*_poll_event` function of each module every frame until it returns 0.

## Steam

Returned by `steam_poll_event` ([Steam](02-steam.md)).

| BGDScript | C | Value | Meaning |
|---|---|---|---|
| `STEAM_EVENT_NONE` | `BGC_STEAM_EVENT_NONE` | 0 | Nothing pending |
| `STEAM_EVENT_PURCHASE_OK`, `STEAM_EVENT_PURCHASE_CANCEL`, `STEAM_EVENT_PURCHASE_FAIL` | `BGC_STEAM_EVENT_PURCHASE_OK`, `BGC_STEAM_EVENT_PURCHASE_CANCEL`, `BGC_STEAM_EVENT_PURCHASE_FAIL` | 1, 2, 3 | Result of a purchase |
| `STEAM_EVENT_INVENTORY_OK`, `STEAM_EVENT_INVENTORY_FAIL` | `BGC_STEAM_EVENT_INVENTORY_OK`, `BGC_STEAM_EVENT_INVENTORY_FAIL` | 4, 5 | The inventory was read, or not |
| `STEAM_EVENT_CONSUME_OK`, `STEAM_EVENT_CONSUME_FAIL` | `BGC_STEAM_EVENT_CONSUME_OK`, `BGC_STEAM_EVENT_CONSUME_FAIL` | 6, 7 | The items were consumed, or not |
| `STEAM_EVENT_PRICES_OK`, `STEAM_EVENT_PRICES_FAIL` | `BGC_STEAM_EVENT_PRICES_OK`, `BGC_STEAM_EVENT_PRICES_FAIL` | 8, 9 | The prices arrived, or not |

## Ads

See [ads](02-ads.md).

| BGDScript | C | Value | Meaning |
|---|---|---|---|
| `ADS_BANNER_POS_TOP`, `ADS_BANNER_POS_BOTTOM` | `BGC_ADS_BANNER_POS_TOP`, `BGC_ADS_BANNER_POS_BOTTOM` | 0, 1 | Where the banner is shown |
| `ADS_EVENT_NONE` | `BGC_ADS_EVENT_NONE` | 0 | Nothing pending |
| `ADS_EVENT_INTERSTITIAL_CLOSED` | `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` | 1 | The full screen ad was closed |
| `ADS_EVENT_REWARDED_LOADED` | `BGC_ADS_EVENT_REWARDED_LOADED` | 2 | A rewarded ad is ready |
| `ADS_EVENT_REWARDED_SHOW_FAILED` | `BGC_ADS_EVENT_REWARDED_SHOW_FAILED` | 3 | It could not be shown |
| `ADS_EVENT_REWARDED_CLOSED` | `BGC_ADS_EVENT_REWARDED_CLOSED` | 4 | The rewarded ad was closed |
| `ADS_EVENT_REWARDED_EARNED` | `BGC_ADS_EVENT_REWARDED_EARNED` | 5 | The player earned the reward |
| `ADS_EVENT_CONSENT_READY`, `ADS_EVENT_CONSENT_ERROR` | `BGC_ADS_EVENT_CONSENT_READY`, `BGC_ADS_EVENT_CONSENT_ERROR` | 6, 7 | Answer to `ads_check_consent` |
| `ADS_EVENT_CONSENT_FORM_DISMISSED`, `ADS_EVENT_CONSENT_FORM_ERROR` | `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED`, `BGC_ADS_EVENT_CONSENT_FORM_ERROR` | 8, 9 | Answer to `ads_show_consent_form` |
| `ADS_EVENT_INTERSTITIAL_LOADED`, `ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | `BGC_ADS_EVENT_INTERSTITIAL_LOADED`, `BGC_ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | 10, 11 | A full screen ad is ready, or could not be loaded |
| `ADS_EVENT_REWARDED_LOAD_FAILED` | `BGC_ADS_EVENT_REWARDED_LOAD_FAILED` | 12 | A rewarded ad could not be loaded |

## Purchases

Returned by `iap_poll_event` ([purchases](02-iap.md)).

| BGDScript | C | Value | Meaning |
|---|---|---|---|
| `IAP_EVENT_NONE` | `BGC_IAP_EVENT_NONE` | 0 | Nothing pending |
| `IAP_EVENT_SETUP_OK`, `IAP_EVENT_SETUP_FAIL` | `BGC_IAP_EVENT_SETUP_OK`, `BGC_IAP_EVENT_SETUP_FAIL` | 1, 2 | Connected to the store, or not |
| `IAP_EVENT_PURCHASE_OK`, `IAP_EVENT_PURCHASE_CANCEL`, `IAP_EVENT_PURCHASE_FAIL` | `BGC_IAP_EVENT_PURCHASE_OK`, `BGC_IAP_EVENT_PURCHASE_CANCEL`, `BGC_IAP_EVENT_PURCHASE_FAIL` | 3, 4, 5 | Result of a purchase |
| `IAP_EVENT_CONSUME_OK`, `IAP_EVENT_CONSUME_FAIL` | `BGC_IAP_EVENT_CONSUME_OK`, `BGC_IAP_EVENT_CONSUME_FAIL` | 6, 7 | Answer to `iap_consume` |
