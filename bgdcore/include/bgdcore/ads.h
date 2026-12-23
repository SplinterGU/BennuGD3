/*
 * libbgdcore - anuncios (Android). Fuera de Android no hacen nada.
 */
#ifndef BGDCORE_ADS_H
#define BGDCORE_ADS_H

#include <stdint.h>
#include "export.h"

/* posición del banner */
#define BGC_ADS_BANNER_POS_TOP     0
#define BGC_ADS_BANNER_POS_BOTTOM  1

/* eventos (los envía AdsModule.java) */
#define BGC_ADS_EVENT_NONE                    0
#define BGC_ADS_EVENT_INTERSTITIAL_CLOSED     1
#define BGC_ADS_EVENT_REWARDED_LOADED         2
#define BGC_ADS_EVENT_REWARDED_SHOW_FAILED    3
#define BGC_ADS_EVENT_REWARDED_CLOSED         4
#define BGC_ADS_EVENT_REWARDED_EARNED         5
#define BGC_ADS_EVENT_CONSENT_READY           6
#define BGC_ADS_EVENT_CONSENT_ERROR           7
#define BGC_ADS_EVENT_CONSENT_FORM_DISMISSED  8
#define BGC_ADS_EVENT_CONSENT_FORM_ERROR      9
#define BGC_ADS_EVENT_INTERSTITIAL_LOADED     10
#define BGC_ADS_EVENT_INTERSTITIAL_LOAD_FAILED 11
#define BGC_ADS_EVENT_REWARDED_LOAD_FAILED    12

#ifdef __cplusplus
extern "C" {
#endif
BGC_API int64_t bgc_ads_initialize(void);
BGC_API int64_t bgc_ads_load_interstitial(const char *id);
BGC_API int64_t bgc_ads_show_interstitial(void);
BGC_API int64_t bgc_ads_is_interstitial_loaded(void);
BGC_API int64_t bgc_ads_load_rewarded(const char *id);
BGC_API int64_t bgc_ads_show_rewarded(void);
BGC_API int64_t bgc_ads_is_rewarded_loaded(void);
BGC_API int64_t bgc_ads_poll_event(void);
BGC_API int64_t bgc_ads_show_banner(const char *id, int64_t position);
BGC_API int64_t bgc_ads_hide_banner(void);
BGC_API int64_t bgc_ads_check_consent(void);
BGC_API int64_t bgc_ads_show_consent_form(void);
BGC_API int64_t bgc_ads_set_child_directed(int64_t value);
#ifdef __cplusplus
}
#endif

#endif
