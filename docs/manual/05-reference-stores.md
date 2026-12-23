# Appendix: constants of `libmod_steam`, `libmod_ads` and `libmod_iap`

These modules have no predefined variables. Call the `*_poll_event` function of each module every frame until it returns 0.

## Steam

Returned by `steam_poll_event` ([Steam](02-steam.md)).

| Constant | Value | Meaning |
|---|---|---|
| `STEAM_EVENT_NONE` | 0 | Nothing pending |
| `STEAM_EVENT_PURCHASE_OK`, `_CANCEL`, `_FAIL` | 1, 2, 3 | Result of a purchase |
| `STEAM_EVENT_INVENTORY_OK`, `_FAIL` | 4, 5 | The inventory was read, or not |
| `STEAM_EVENT_CONSUME_OK`, `_FAIL` | 6, 7 | The items were consumed, or not |
| `STEAM_EVENT_PRICES_OK`, `_FAIL` | 8, 9 | The prices arrived, or not |

## Ads

See [ads](02-ads.md).

| Constant | Value | Meaning |
|---|---|---|
| `ADS_BANNER_POS_TOP`, `_BOTTOM` | 0, 1 | Where the banner is shown |
| `ADS_EVENT_NONE` | 0 | Nothing pending |
| `ADS_EVENT_INTERSTITIAL_CLOSED` | 1 | The full screen ad was closed |
| `ADS_EVENT_REWARDED_LOADED` | 2 | A rewarded ad is ready |
| `ADS_EVENT_REWARDED_SHOW_FAILED` | 3 | It could not be shown |
| `ADS_EVENT_REWARDED_CLOSED` | 4 | The rewarded ad was closed |
| `ADS_EVENT_REWARDED_EARNED` | 5 | The player earned the reward |
| `ADS_EVENT_CONSENT_READY`, `_ERROR` | 6, 7 | Answer to `ads_check_consent` |
| `ADS_EVENT_CONSENT_FORM_DISMISSED`, `_ERROR` | 8, 9 | Answer to `ads_show_consent_form` |
| `ADS_EVENT_INTERSTITIAL_LOADED`, `_LOAD_FAILED` | 10, 11 | A full screen ad is ready, or could not be loaded |
| `ADS_EVENT_REWARDED_LOAD_FAILED` | 12 | A rewarded ad could not be loaded |

## Purchases

Returned by `iap_poll_event` ([purchases](02-iap.md)).

| Constant | Value | Meaning |
|---|---|---|
| `IAP_EVENT_NONE` | 0 | Nothing pending |
| `IAP_EVENT_SETUP_OK`, `_FAIL` | 1, 2 | Connected to the store, or not |
| `IAP_EVENT_PURCHASE_OK`, `_CANCEL`, `_FAIL` | 3, 4, 5 | Result of a purchase |
| `IAP_EVENT_CONSUME_OK`, `_FAIL` | 6, 7 | Answer to `iap_consume` |
