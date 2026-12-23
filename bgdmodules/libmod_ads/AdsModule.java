// AdsModule.java
package org.libsdl.app;

import android.app.Activity;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.widget.RelativeLayout;
import androidx.annotation.NonNull;
import com.google.android.gms.ads.*;
import com.google.android.gms.ads.interstitial.InterstitialAd;
import com.google.android.gms.ads.interstitial.InterstitialAdLoadCallback;
import com.google.android.gms.ads.rewarded.RewardedAd;
import com.google.android.gms.ads.rewarded.RewardedAdLoadCallback;
import com.google.android.ump.*;
import com.google.android.gms.ads.rewarded.RewardItem;

public class AdsModule {
    private static Activity activity;
    private static volatile InterstitialAd mInterstitialAd;
    private static volatile RewardedAd mRewardedAd;
    private static AdView bannerAd;
    private static ConsentInformation consentInformation;
    private static final String TAG = "AdsModule";

    // Event tracking
    // en cola: con la app en pausa llegan varios seguidos (recompensa ganada y anuncio cerrado) y uno pisaba al otro
    private static final java.util.concurrent.ConcurrentLinkedQueue<Integer> events = new java.util.concurrent.ConcurrentLinkedQueue<>();
    // Event constants (must match C defines)
    public static final int EVENT_NONE = 0;
    public static final int EVENT_INTERSTITIAL_CLOSED = 1;
    public static final int EVENT_REWARDED_LOADED = 2;
    public static final int EVENT_REWARDED_SHOW_FAILED = 3;
    public static final int EVENT_REWARDED_CLOSED = 4;
    public static final int EVENT_REWARDED_EARNED = 5;
    public static final int EVENT_CONSENT_READY = 6;
    public static final int EVENT_CONSENT_ERROR = 7;
    public static final int EVENT_CONSENT_FORM_DISMISSED = 8;
    public static final int EVENT_CONSENT_FORM_ERROR = 9;
    public static final int EVENT_INTERSTITIAL_LOADED = 10;
    public static final int EVENT_INTERSTITIAL_LOAD_FAILED = 11;
    public static final int EVENT_REWARDED_LOAD_FAILED = 12;

    // Método para inicializar con la actividad de SDL2
    public static void initialize(Activity act) {
        activity = act;
        MobileAds.initialize(activity, initializationStatus -> {
        });
        events.clear();
    }

    // Método para obtener el layout principal de SDL2
    private static ViewGroup getSDLViewGroup() {
        // la RelativeLayout de SDL: en android.R.id.content (FrameLayout) la posicion del banner se ignoraba
        ViewGroup content = (ViewGroup) activity.getWindow().getDecorView().findViewById(android.R.id.content);
        return content.getChildAt(0) instanceof RelativeLayout ? (ViewGroup) content.getChildAt(0) : content;
    }

    // --- Events ---
    public static int pollEvent() {
        Integer e = events.poll();
        return e == null ? EVENT_NONE : e;
    }

    // --- Consent (UMP) ---
    // si el juego pide el consentimiento, no se cargan anuncios sin el; si no lo pide, como siempre
    private static boolean allowed() {
        if (consentInformation == null || consentInformation.canRequestAds()) return true;
        Log.w(TAG, "anuncio no cargado: falta el consentimiento");
        return false;
    }

    public static void checkConsent() {
        activity.runOnUiThread(() -> {
            ConsentRequestParameters.Builder builder = new ConsentRequestParameters.Builder()
                    .setTagForUnderAgeOfConsent(false);

            consentInformation = UserMessagingPlatform.getConsentInformation(activity);

            // Probar el formulario sin estar en Europa (solo APK de depuracion): olvida lo aceptado y simula la region.
            //   adb shell am start -n <paquete>/.Activity_<juego> --es bgd3_consent <id del telefono que escribe UMP en logcat>
            String testId = activity.getIntent().getStringExtra("bgd3_consent");
            if (testId != null && (activity.getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) {
                consentInformation.reset();
                builder.setConsentDebugSettings(new ConsentDebugSettings.Builder(activity)
                        .setDebugGeography(ConsentDebugSettings.DebugGeography.DEBUG_GEOGRAPHY_EEA)
                        .addTestDeviceHashedId(testId)
                        .build());
            }
            ConsentRequestParameters params = builder.build();

            consentInformation.requestConsentInfoUpdate(
                    activity,
                    params,
                    (ConsentInformation.OnConsentInfoUpdateSuccessListener) () -> {
                        // The consent information state was updated.
                        Log.i(TAG, "consentimiento: estado " + consentInformation.getConsentStatus()
                                + " formulario " + consentInformation.isConsentFormAvailable()
                                + " puede pedir anuncios " + consentInformation.canRequestAds());
                        // Now we check if a form is available.
                        if (consentInformation.isConsentFormAvailable()) {
                            events.add(EVENT_CONSENT_READY);
                        } else {
                            // No form needed, effectively ready
                            events.add(EVENT_CONSENT_READY);
                        }
                    },
                    (ConsentInformation.OnConsentInfoUpdateFailureListener) formError -> {
                        // Handle the error.
                        Log.w(TAG, "consentimiento: " + formError.getMessage());
                        events.add(EVENT_CONSENT_ERROR);
                    });
        });
    }

    public static void showConsentForm() {
        activity.runOnUiThread(() -> {
            UserMessagingPlatform.loadAndShowConsentFormIfRequired(
                    activity,
                    (ConsentForm.OnConsentFormDismissedListener) loadAndShowError -> {
                        if (loadAndShowError != null) {
                            // Consent gathering failed.
                            Log.w(TAG, "formulario: " + loadAndShowError.getMessage());
                            events.add(EVENT_CONSENT_FORM_ERROR);
                        } else {
                            // Consent has been gathered.
                            if (consentInformation.canRequestAds()) {
                                MobileAds.initialize(activity, initializationStatus -> {
                                });
                            }
                            events.add(EVENT_CONSENT_FORM_DISMISSED);
                        }
                    });
        });
    }

    public static void setChildDirected(int childDirected) {
        activity.runOnUiThread(() -> {
            RequestConfiguration.Builder requestConfigurationBuilder = MobileAds.getRequestConfiguration().toBuilder();

            if (childDirected == 1) {
                requestConfigurationBuilder
                        .setTagForChildDirectedTreatment(RequestConfiguration.TAG_FOR_CHILD_DIRECTED_TREATMENT_TRUE);
            } else if (childDirected == 0) {
                requestConfigurationBuilder
                        .setTagForChildDirectedTreatment(RequestConfiguration.TAG_FOR_CHILD_DIRECTED_TREATMENT_FALSE);
            } else {
                requestConfigurationBuilder.setTagForChildDirectedTreatment(
                        RequestConfiguration.TAG_FOR_CHILD_DIRECTED_TREATMENT_UNSPECIFIED);
            }

            MobileAds.setRequestConfiguration(requestConfigurationBuilder.build());
        });
    }

    // --- Interstitial ---

    public static void loadInterstitial(String adUnitId) {
        activity.runOnUiThread(() -> {
            if (!allowed()) {
                events.add(EVENT_INTERSTITIAL_LOAD_FAILED);
                return;
            }

            AdRequest adRequest = new AdRequest.Builder().build();

            InterstitialAd.load(activity, adUnitId, adRequest,
                    new InterstitialAdLoadCallback() {
                        @Override
                        public void onAdLoaded(@NonNull InterstitialAd interstitialAd) {
                            mInterstitialAd = interstitialAd;
                            events.add(EVENT_INTERSTITIAL_LOADED);

                            mInterstitialAd.setFullScreenContentCallback(new FullScreenContentCallback() {
                                @Override
                                public void onAdDismissedFullScreenContent() {
                                    if (mInterstitialAd == interstitialAd) {
                                        mInterstitialAd = null;
                                    }
                                    events.add(EVENT_INTERSTITIAL_CLOSED);
                                }

                                @Override
                                public void onAdFailedToShowFullScreenContent(AdError adError) {
                                    if (mInterstitialAd == interstitialAd) {
                                        mInterstitialAd = null;
                                    }
                                }

                                @Override
                                public void onAdShowedFullScreenContent() {
                                    // Do nothing
                                }
                            });
                        }

                        @Override
                        public void onAdFailedToLoad(@NonNull LoadAdError loadAdError) {
                            mInterstitialAd = null;
                            events.add(EVENT_INTERSTITIAL_LOAD_FAILED);
                        }
                    });
        });
    }

    public static boolean showInterstitial() {
        // se saca aqui: la tarea del hilo de interfaz no puede encontrarlo ya a null, ni mostrarlo dos veces
        InterstitialAd ad = mInterstitialAd;
        if (ad == null) return false;
        mInterstitialAd = null;
        activity.runOnUiThread(() -> ad.show(activity));
        return true;
    }

    public static boolean isInterstitialLoaded() {
        return mInterstitialAd != null;
    }

    // --- Rewarded ---

    public static void loadRewarded(String adUnitId) {
        activity.runOnUiThread(() -> {
            if (!allowed()) {
                events.add(EVENT_REWARDED_LOAD_FAILED);
                return;
            }
            AdRequest adRequest = new AdRequest.Builder().build();
            RewardedAd.load(activity, adUnitId, adRequest,
                    new RewardedAdLoadCallback() {
                        @Override
                        public void onAdFailedToLoad(@NonNull LoadAdError loadAdError) {
                            events.add(EVENT_REWARDED_LOAD_FAILED);
                        }

                        @Override
                        public void onAdLoaded(@NonNull RewardedAd rewardedAd) {
                            mRewardedAd = rewardedAd;
                            events.add(EVENT_REWARDED_LOADED);

                            mRewardedAd.setFullScreenContentCallback(new FullScreenContentCallback() {
                                @Override
                                public void onAdShowedFullScreenContent() {
                                }

                                @Override
                                public void onAdFailedToShowFullScreenContent(AdError adError) {
                                    if (mRewardedAd == rewardedAd) {
                                        mRewardedAd = null;
                                    }
                                    events.add(EVENT_REWARDED_SHOW_FAILED);
                                }

                                @Override
                                public void onAdDismissedFullScreenContent() {
                                    if (mRewardedAd == rewardedAd) {
                                        mRewardedAd = null;
                                    }
                                    events.add(EVENT_REWARDED_CLOSED);
                                }
                            });
                        }
                    });
        });
    }

    public static boolean showRewarded() {
        // como showInterstitial: se saca antes de encolar la tarea
        RewardedAd ad = mRewardedAd;
        if (ad == null) return false;
        mRewardedAd = null;
        activity.runOnUiThread(() -> ad.show(activity, new OnUserEarnedRewardListener() {
            @Override
            public void onUserEarnedReward(@NonNull RewardItem rewardItem) {
                events.add(EVENT_REWARDED_EARNED);
            }
        }));
        return true;
    }

public static boolean isRewardedLoaded() {
        return mRewardedAd != null;
    }

    // --- Banner ---

    public static void showBanner(String adUnitId, int position) {
        activity.runOnUiThread(() -> {
            if (!allowed()) return;
            // Eliminar banner existente
            if (bannerAd != null) {
                ViewGroup parent = (ViewGroup) bannerAd.getParent();
                if (parent != null)
                    parent.removeView(bannerAd);
                bannerAd.destroy();
                bannerAd = null;
            }

            // Crear nuevo banner
            bannerAd = new AdView(activity);
            bannerAd.setAdSize(AdSize.BANNER);
            bannerAd.setAdUnitId(adUnitId);

            // Configurar layout params para SDL2
            RelativeLayout.LayoutParams params = new RelativeLayout.LayoutParams(
                    RelativeLayout.LayoutParams.WRAP_CONTENT,
                    RelativeLayout.LayoutParams.WRAP_CONTENT);

            if (position == 0) { // Top
                params.addRule(RelativeLayout.ALIGN_PARENT_TOP);
                params.addRule(RelativeLayout.CENTER_HORIZONTAL);
            } else { // Bottom
                params.addRule(RelativeLayout.ALIGN_PARENT_BOTTOM);
                params.addRule(RelativeLayout.CENTER_HORIZONTAL);
            }

            // Añadir a la vista principal de SDL2
            getSDLViewGroup().addView(bannerAd, params);

            // Cargar anuncio
            AdRequest adRequest = new AdRequest.Builder().build();
            bannerAd.loadAd(adRequest);
        });
    }

    public static void hideBanner() {
        activity.runOnUiThread(() -> {
            if (bannerAd != null) {
                // remove from parent entirely to be safe
                ViewGroup parent = (ViewGroup) bannerAd.getParent();
                if (parent != null)
                    parent.removeView(bannerAd);
                bannerAd.destroy();
                bannerAd = null;
            }
        });
    }
}