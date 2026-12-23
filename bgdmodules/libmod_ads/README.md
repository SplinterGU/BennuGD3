# libmod_ads

Google AdMob ads for BennuGD3 on Android: banners, interstitials, rewarded ads and the consent form (UMP). On other platforms the functions exist and do nothing, so the same program builds everywhere.

`bgd3c -t android` adds the Java source, the Gradle dependencies and the manifest entries: there are no manual steps. Set the AdMob application ID in `android_admob_app_id` of `package.ini`; if it is empty, Google's test ID is used.

The functions, events and test ad units are described in the manual: [docs/manual/02-ads.md](../../docs/manual/02-ads.md). Examples: `examples/28-ads`, `examples/29-ads-consent`, `examples/30-ads-rewarded`.
