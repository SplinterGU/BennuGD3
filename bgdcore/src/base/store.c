/*
 * libbgdcore - anuncios y compras (Android). El codigo Java esta en bgdmodules/libmod_ads y bgdmodules/libmod_iap y solo entra en el
 * APK construido con Gradle. Fuera de Android las funciones no hacen nada.
 */
#include <stdio.h>
#include <SDL.h>
#include <bgdcore/ads.h>
#include <bgdcore/iap.h>

#ifdef __ANDROID__
#include <jni.h>
#include <android/log.h>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "bgd3-store", __VA_ARGS__)

/* La clase del modulo, o NULL si el APK no la lleva. FindClass solo ve las clases de la app desde el hilo de SDL. */
static jclass module_class(JNIEnv *env, jclass *cache, const char *name) {
    if (!*cache) {
        jclass local = (*env)->FindClass(env, name);
        if (!local) { (*env)->ExceptionClear(env); LOGE("falta la clase %s (APK sin Gradle)", name); return NULL; }
        *cache = (*env)->NewGlobalRef(env, local);
        (*env)->DeleteLocalRef(env, local);
    }
    return *cache;
}

static jclass g_ads, g_iap;
static int g_ads_ready, g_iap_ready;

#define ENTER(cls, cache, name, method, sig, fail) \
    JNIEnv *env = SDL_AndroidGetJNIEnv(); \
    jclass cls = env ? module_class(env, &cache, name) : NULL; \
    jmethodID m; \
    if (!cls) return fail; \
    m = (*env)->GetStaticMethodID(env, cls, method, sig)
#define ADS(method, sig, fail) ENTER(cls, g_ads, "org/libsdl/app/AdsModule", method, sig, fail)
#define IAP(method, sig, fail) ENTER(cls, g_iap, "org/libsdl/app/IAPModule", method, sig, fail)

int64_t bgc_ads_initialize(void) {
    ADS("initialize", "(Landroid/app/Activity;)V", 0);
    jobject activity = (jobject)SDL_AndroidGetActivity();
    (*env)->CallStaticVoidMethod(env, cls, m, activity);
    (*env)->DeleteLocalRef(env, activity);
    g_ads_ready = 1;
    return 1;
}

int64_t bgc_ads_load_interstitial(const char *id) {
    if (!g_ads_ready || !id) return 0;
    ADS("loadInterstitial", "(Ljava/lang/String;)V", 0);
    jstring s = (*env)->NewStringUTF(env, id);
    (*env)->CallStaticVoidMethod(env, cls, m, s);
    (*env)->DeleteLocalRef(env, s);
    return 1;
}

int64_t bgc_ads_show_interstitial(void) {
    if (!g_ads_ready) return 0;
    ADS("showInterstitial", "()Z", 0);
    return (*env)->CallStaticBooleanMethod(env, cls, m);
}

int64_t bgc_ads_is_interstitial_loaded(void) {
    if (!g_ads_ready) return 0;
    ADS("isInterstitialLoaded", "()Z", 0);
    return (*env)->CallStaticBooleanMethod(env, cls, m);
}

int64_t bgc_ads_load_rewarded(const char *id) {
    if (!g_ads_ready || !id) return 0;
    ADS("loadRewarded", "(Ljava/lang/String;)V", 0);
    jstring s = (*env)->NewStringUTF(env, id);
    (*env)->CallStaticVoidMethod(env, cls, m, s);
    (*env)->DeleteLocalRef(env, s);
    return 1;
}

int64_t bgc_ads_show_rewarded(void) {
    if (!g_ads_ready) return 0;
    ADS("showRewarded", "()Z", 0);
    return (*env)->CallStaticBooleanMethod(env, cls, m);
}

int64_t bgc_ads_is_rewarded_loaded(void) {
    if (!g_ads_ready) return 0;
    ADS("isRewardedLoaded", "()Z", 0);
    return (*env)->CallStaticBooleanMethod(env, cls, m);
}

int64_t bgc_ads_poll_event(void) {
    if (!g_ads_ready) return 0;
    ADS("pollEvent", "()I", 0);
    return (*env)->CallStaticIntMethod(env, cls, m);
}

int64_t bgc_ads_show_banner(const char *id, int64_t position) {
    if (!g_ads_ready || !id) return 0;
    ADS("showBanner", "(Ljava/lang/String;I)V", 0);
    jstring s = (*env)->NewStringUTF(env, id);
    (*env)->CallStaticVoidMethod(env, cls, m, s, (jint)position);
    (*env)->DeleteLocalRef(env, s);
    return 1;
}

int64_t bgc_ads_hide_banner(void) {
    if (!g_ads_ready) return 0;
    ADS("hideBanner", "()V", 0);
    (*env)->CallStaticVoidMethod(env, cls, m);
    return 1;
}

int64_t bgc_ads_check_consent(void) {
    if (!g_ads_ready) return 0;
    ADS("checkConsent", "()V", 0);
    (*env)->CallStaticVoidMethod(env, cls, m);
    return 1;
}

int64_t bgc_ads_show_consent_form(void) {
    if (!g_ads_ready) return 0;
    ADS("showConsentForm", "()V", 0);
    (*env)->CallStaticVoidMethod(env, cls, m);
    return 1;
}

int64_t bgc_ads_set_child_directed(int64_t value) {
    if (!g_ads_ready) return 0;
    ADS("setChildDirected", "(I)V", 0);
    (*env)->CallStaticVoidMethod(env, cls, m, (jint)value);
    return 1;
}

int64_t bgc_iap_initialize(void) {
    IAP("initialize", "(Landroid/app/Activity;)V", 0);
    jobject activity = (jobject)SDL_AndroidGetActivity();
    (*env)->CallStaticVoidMethod(env, cls, m, activity);
    (*env)->DeleteLocalRef(env, activity);
    g_iap_ready = 1;
    return 1;
}

int64_t bgc_iap_purchase(const char *sku) {
    if (!g_iap_ready || !sku) return 0;
    IAP("purchase", "(Ljava/lang/String;)V", 0);
    jstring s = (*env)->NewStringUTF(env, sku);
    (*env)->CallStaticVoidMethod(env, cls, m, s);
    (*env)->DeleteLocalRef(env, s);
    return 1;
}

int64_t bgc_iap_consume(const char *token) {
    if (!g_iap_ready || !token) return 0;
    IAP("consume", "(Ljava/lang/String;)V", 0);
    jstring s = (*env)->NewStringUTF(env, token);
    (*env)->CallStaticVoidMethod(env, cls, m, s);
    (*env)->DeleteLocalRef(env, s);
    return 1;
}

int64_t bgc_iap_poll_event(void) {
    if (!g_iap_ready) return 0;
    IAP("pollEvent", "()I", 0);
    return (*env)->CallStaticIntMethod(env, cls, m);
}

/* copia la cadena Java en out (vacia si no hay) */
static const char *take(JNIEnv *env, jstring js, char *out, size_t size) {
    out[0] = '\0';
    if (js) {
        const char *s = (*env)->GetStringUTFChars(env, js, NULL);
        if (s) { snprintf(out, size, "%s", s); (*env)->ReleaseStringUTFChars(env, js, s); }
        (*env)->DeleteLocalRef(env, js);
    }
    return out;
}

const char *bgc_iap_get_price(const char *sku) {
    static char out[64];
    if (!g_iap_ready || !sku) return "0.00";
    IAP("getPrice", "(Ljava/lang/String;)Ljava/lang/String;", "0.00");
    jstring s = (*env)->NewStringUTF(env, sku);
    jstring r = (jstring)(*env)->CallStaticObjectMethod(env, cls, m, s);
    (*env)->DeleteLocalRef(env, s);
    return r ? take(env, r, out, sizeof(out)) : "N/A";
}

const char *bgc_iap_get_last_purchase_sku(void) {
    static char out[256];
    if (!g_iap_ready) return "";
    IAP("getLastPurchaseSku", "()Ljava/lang/String;", "");
    return take(env, (jstring)(*env)->CallStaticObjectMethod(env, cls, m), out, sizeof(out));
}

const char *bgc_iap_get_last_purchase_token(void) {
    static char out[1024];
    if (!g_iap_ready) return "";
    IAP("getLastPurchaseToken", "()Ljava/lang/String;", "");
    return take(env, (jstring)(*env)->CallStaticObjectMethod(env, cls, m), out, sizeof(out));
}

#else

int64_t bgc_ads_initialize(void) { return 0; }
int64_t bgc_ads_load_interstitial(const char *id) { (void)id; return 0; }
int64_t bgc_ads_show_interstitial(void) { return 0; }
int64_t bgc_ads_is_interstitial_loaded(void) { return 0; }
int64_t bgc_ads_load_rewarded(const char *id) { (void)id; return 0; }
int64_t bgc_ads_show_rewarded(void) { return 0; }
int64_t bgc_ads_is_rewarded_loaded(void) { return 0; }
int64_t bgc_ads_poll_event(void) { return 0; }
int64_t bgc_ads_show_banner(const char *id, int64_t position) { (void)id; (void)position; return 0; }
int64_t bgc_ads_hide_banner(void) { return 0; }
int64_t bgc_ads_check_consent(void) { return 0; }
int64_t bgc_ads_show_consent_form(void) { return 0; }
int64_t bgc_ads_set_child_directed(int64_t value) { (void)value; return 0; }
int64_t bgc_iap_initialize(void) { return 0; }
int64_t bgc_iap_purchase(const char *sku) { (void)sku; return 0; }
int64_t bgc_iap_consume(const char *token) { (void)token; return 0; }
int64_t bgc_iap_poll_event(void) { return 0; }
const char *bgc_iap_get_price(const char *sku) { (void)sku; return "N/A"; }
const char *bgc_iap_get_last_purchase_sku(void) { return ""; }
const char *bgc_iap_get_last_purchase_token(void) { return ""; }

#endif
