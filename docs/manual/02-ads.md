# 2. Reference: ads

Google AdMob ads on Android. In BGDScript they come from `libmod_ads`; in C they are in `<bgdcore/ads.h>`. On other platforms the functions exist and do nothing, so the same program builds everywhere.

| Function | What it does |
|---|---|
| [`ads_initialize`](#ads_initialize) | Start |
| [`ads_show_banner`, `ads_hide_banner`](#banner) | Banner |
| [`ads_load_interstitial`, ...](#interstitial) | Full screen ad |
| [`ads_load_rewarded`, ...](#rewarded) | Ad watched for a reward |
| [`ads_check_consent`, ...](#consent-and-audience) | Consent and audience |
| [`ads_poll_event`](#events) | What happened |

## Common concepts

The ads need the game to be packaged with `bgd3c -t android`. The AdMob application ID goes in `android_admob_app_id` of `package.ini`; empty, Google's test ID is used.

Every ad has an **ad unit ID** created in AdMob. While developing use Google's test units, which are never charged:

| Kind | Test unit |
|---|---|
| Banner | `ca-app-pub-3940256099942544/6300978111` |
| Interstitial | `ca-app-pub-3940256099942544/1033173712` |
| Rewarded | `ca-app-pub-3940256099942544/5224354917` |

Loading takes time: ask in advance and check before showing. The functions return 1 when the request is made and 0 before `ads_initialize`, and outside Android.

The examples of this page show the values outside Android.

## Example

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

Starts the ads. Call it before the others. Returns 0 outside Android.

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

Shows a banner over the game, at `ADS_BANNER_POS_TOP` (BGDScript) / `BGC_ADS_BANNER_POS_TOP` (C) or `ADS_BANNER_POS_BOTTOM` (BGDScript) / `BGC_ADS_BANNER_POS_BOTTOM` (C), replacing the one there was.

```bgd
say(ads_show_banner("ca-app-pub-3940256099942544/6300978111", ADS_BANNER_POS_BOTTOM));    // 0
say(ads_hide_banner());                                                                   // 0
```

```c
printf("%d\n", (int)bgc_ads_show_banner("ca-app-pub-3940256099942544/6300978111", BGC_ADS_BANNER_POS_BOTTOM));    // 0
printf("%d\n", (int)bgc_ads_hide_banner());                                                                       // 0
```

## Interstitial

```
BGDScript   int ads_load_interstitial(string unit)
            int ads_is_interstitial_loaded()
            int ads_show_interstitial()
C           int64_t bgc_ads_load_interstitial(const char *unit);
            int64_t bgc_ads_is_interstitial_loaded(void);
            int64_t bgc_ads_show_interstitial(void);
```

A full screen ad. `show` returns 0 if none is loaded. When it closes, `ADS_EVENT_INTERSTITIAL_CLOSED` (BGDScript) / `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` (C) arrives; load the next one then.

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

## Rewarded

```
BGDScript   int ads_load_rewarded(string unit)
            int ads_is_rewarded_loaded()
            int ads_show_rewarded()
C           int64_t bgc_ads_load_rewarded(const char *unit);
            int64_t bgc_ads_is_rewarded_loaded(void);
            int64_t bgc_ads_show_rewarded(void);
```

An ad the player watches to get something. Give the reward on `ADS_EVENT_REWARDED_EARNED` (BGDScript) / `BGC_ADS_EVENT_REWARDED_EARNED` (C), not on showing it. `show` returns 0 if none is loaded.

```bgd
say(ads_is_rewarded_loaded());    // 0
```

```c
printf("%d\n", (int)bgc_ads_is_rewarded_loaded());    // 0
```

## Consent and audience

```
BGDScript   int ads_check_consent()
            int ads_show_consent_form()
            int ads_set_child_directed(int value)
C           int64_t bgc_ads_check_consent(void);
            int64_t bgc_ads_show_consent_form(void);
            int64_t bgc_ads_set_child_directed(int64_t value);
```

In the European Economic Area the player must be asked before ads are shown. Call `ads_check_consent`, wait for `ADS_EVENT_CONSENT_READY` (BGDScript) / `BGC_ADS_EVENT_CONSENT_READY` (C), call `ads_show_consent_form` (it only shows the form if one is needed) and wait for `ADS_EVENT_CONSENT_FORM_DISMISSED` (BGDScript) / `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED` (C). Once `ads_check_consent` has been called, no ad is loaded while consent is missing.

`set_child_directed`: 1 for content aimed at children, 0 for not, another value for unspecified.

To see the form from elsewhere, with a debug APK, start it with `adb shell am start -n <package>/.Activity_<game> --es bgd3_consent <id>`, where `<id>` is the device identifier that the consent library writes to `logcat`.

```bgd
say(ads_check_consent());    // 0
```

```c
printf("%d\n", (int)bgc_ads_check_consent());    // 0
```

## Events

```
BGDScript   int ads_poll_event()
C           int64_t bgc_ads_poll_event(void);
```

Returns the next event, or `ADS_EVENT_NONE` (BGDScript) / `BGC_ADS_EVENT_NONE` (C) (0). Events queue up, for example while an ad covers the game. In C the names begin with `BGC_`.

| Event (BGDScript) | C | Meaning |
|---|---|---|
| `ADS_EVENT_INTERSTITIAL_LOADED` | `BGC_ADS_EVENT_INTERSTITIAL_LOADED` | A full screen ad is ready |
| `ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | `BGC_ADS_EVENT_INTERSTITIAL_LOAD_FAILED` | It could not be loaded |
| `ADS_EVENT_INTERSTITIAL_CLOSED` | `BGC_ADS_EVENT_INTERSTITIAL_CLOSED` | The full screen ad was closed |
| `ADS_EVENT_REWARDED_LOADED` | `BGC_ADS_EVENT_REWARDED_LOADED` | A rewarded ad is ready |
| `ADS_EVENT_REWARDED_LOAD_FAILED` | `BGC_ADS_EVENT_REWARDED_LOAD_FAILED` | It could not be loaded |
| `ADS_EVENT_REWARDED_EARNED` | `BGC_ADS_EVENT_REWARDED_EARNED` | The player earned the reward |
| `ADS_EVENT_REWARDED_CLOSED` | `BGC_ADS_EVENT_REWARDED_CLOSED` | The rewarded ad was closed |
| `ADS_EVENT_REWARDED_SHOW_FAILED` | `BGC_ADS_EVENT_REWARDED_SHOW_FAILED` | It could not be shown |
| `ADS_EVENT_CONSENT_READY`, `ADS_EVENT_CONSENT_ERROR` | `BGC_ADS_EVENT_CONSENT_READY`, `BGC_ADS_EVENT_CONSENT_ERROR` | Answer to `ads_check_consent` |
| `ADS_EVENT_CONSENT_FORM_DISMISSED`, `ADS_EVENT_CONSENT_FORM_ERROR` | `BGC_ADS_EVENT_CONSENT_FORM_DISMISSED`, `BGC_ADS_EVENT_CONSENT_FORM_ERROR` | Answer to `ads_show_consent_form` |

A load also fails while consent is missing.

```bgd
say(ads_poll_event() == ADS_EVENT_NONE);    // 1
```

```c
printf("%d\n", bgc_ads_poll_event() == BGC_ADS_EVENT_NONE);    // 1
```

Complete examples: `examples/28-ads`, `29-ads-consent` and `30-ads-rewarded`.
