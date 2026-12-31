#!/bin/bash
# android_apk.sh <abis> <paquete> <nombre> <game.dcb3|libmain.so> <salida.apk> [carpeta de assets]
# Empaqueta un APK de BGD3. Depuracion sin anuncios ni compras: solo herramientas del SDK (javac, d8, aapt2, zipalign, apksigner).
# Con anuncios o compras (BGD_STORE=1) o para publicar (BGD_KEYSTORE) se usa Gradle; publicar deja ademas el AAB junto al APK.
#   <abis>: x86_64 | arm64-v8a | armeabi-v7a | x86, o varias separadas por comas  (build/<triplete> compilado con ./build.sh android)
#   4o argumento: un .dcb3 -> se usa el libmain.so de bgd3i y va a assets/game.dcb3
#                 un .so   -> el libmain.so del programa compilado desde C; {abi} se sustituye por cada ABI
# Publicar: BGD_KEYSTORE (fichero de claves), BGD_KEYALIAS (bgd3), BGD_KEYSTORE_PASS, BGD_KEY_PASS (si es distinta)
# Datos: BGD_APP_NAME, BGD_VERSION (1.0), BGD_VERSION_CODE (1), BGD_ICON (png), BGD_ADMOB_APP_ID (el de prueba)
# Variables: ANDROID_HOME (~/Android/Sdk), BUILD_TOOLS (35.0.0), PLATFORM (android-36), WORK (carpeta temporal)
set -e
R=$(cd "$(dirname "$0")/../../.." && pwd)
ABIS=$(echo "${1:?abi}" | tr ',' ' '); PKG=${2:?paquete}; NAME=${3:?nombre}; IN=${4:?game.dcb3 o libmain.so}; OUT=$(realpath -m "${5:?salida.apk}"); ASSETS=$6
S=${ANDROID_HOME:-$HOME/Android/Sdk}; BT=$S/build-tools/${BUILD_TOOLS:-35.0.0}; PLATFORM=${PLATFORM:-android-36}; API=${PLATFORM#android-}; AJ=$S/platforms/$PLATFORM/android.jar
[ -f "$AJ" ] || { echo "falta la plataforma $PLATFORM: sdkmanager \"platforms;$PLATFORM\"" >&2; exit 1; }
VNAME=${BGD_VERSION:-1.0}; VCODE=${BGD_VERSION_CODE:-1}
if [ -n "$BGD_KEYSTORE" ]; then
    # las preguntas van a la terminal: bgd3c manda la salida de este script a build.log
    ask() { printf '%s' "$1" > /dev/tty; stty -echo < /dev/tty; read -r REPLY < /dev/tty; stty echo < /dev/tty; echo > /dev/tty; }
    TTY=; if { : < /dev/tty; } 2>/dev/null; then TTY=1; fi
    if [ ! -f "$BGD_KEYSTORE" ]; then
        [ -n "$BGD_KEYSTORE_NEW" ] || { echo "error: no existe el fichero de claves $BGD_KEYSTORE" >&2; exit 1; }
        if [ -z "$BGD_KEYSTORE_PASS" ]; then
            [ -n "$TTY" ] || { echo "error: falta BGD_KEYSTORE_PASS para crear $BGD_KEYSTORE" >&2; exit 1; }
            printf 'Se va a crear tu clave de firma de Android en %s\n' "$BGD_KEYSTORE" > /dev/tty
            ask 'Contrasena nueva (6 o mas caracteres): '; BGD_KEYSTORE_PASS=$REPLY
            ask 'Repitela: '; [ "$REPLY" = "$BGD_KEYSTORE_PASS" ] || { echo "error: las contrasenas no coinciden" >&2; exit 1; }
        fi
        [ ${#BGD_KEYSTORE_PASS} -ge 6 ] || { echo "error: la contrasena necesita 6 o mas caracteres" >&2; exit 1; }
        mkdir -p "$(dirname "$BGD_KEYSTORE")"; export BGD_KEYSTORE_PASS
        (umask 077; keytool -genkeypair -keystore "$BGD_KEYSTORE" -storepass:env BGD_KEYSTORE_PASS -keypass:env BGD_KEYSTORE_PASS \
                -alias "${BGD_KEYALIAS:-bgd3}" -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=BGD3" >&2)
        AVISO="GUARDA UNA COPIA de $BGD_KEYSTORE y de su contrasena: sin ellas no podras actualizar tus juegos publicados"
        if [ -n "$TTY" ]; then echo "$AVISO" > /dev/tty; else echo "$AVISO" >&2; fi
    fi
    if [ -z "$BGD_KEYSTORE_PASS" ]; then
        [ -n "$TTY" ] || { echo "error: falta BGD_KEYSTORE_PASS (contrasena de $BGD_KEYSTORE)" >&2; exit 1; }
        ask "Contrasena de $BGD_KEYSTORE: "; BGD_KEYSTORE_PASS=$REPLY
    fi
    export BGD_KEYSTORE=$(realpath "$BGD_KEYSTORE") BGD_KEYSTORE_PASS BGD_KEY_PASS="${BGD_KEY_PASS:-$BGD_KEYSTORE_PASS}" BGD_KEYALIAS="${BGD_KEYALIAS:-bgd3}"
fi
W=${WORK:-$R/tmp/apk_$NAME}; rm -rf "$W/cls" "$W/dex"; mkdir -p "$W"/{cls,dex,res,src}
T=$R/android_template/app/src/main
# Java: SDL + una Activity propia (sin Ads/IAP)
rm -rf "$W/src"; mkdir -p "$W/src"; cp -r $T/java/org "$W/src/"; rm -f "$W/src/org/libsdl/app/"{AdsModule,IAPModule}.java
mkdir -p "$W/src/${PKG//.//}"
printf 'package %s;\nimport org.libsdl.app.SDLActivity;\npublic class Activity_%s extends SDLActivity { }\n' "$PKG" "$NAME" > "$W/src/${PKG//.//}/Activity_$NAME.java"
javac -source 8 -target 8 -cp "$AJ" -d "$W/cls" $(find "$W/src" -name '*.java') 2>&1 | grep -v "^Note\|warning" || true
$BT/d8 --min-api 21 --lib "$AJ" --output "$W/dex" $(find "$W/cls" -name '*.class')
# manifiesto y recursos
sed -z -e "s|<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\"|& package=\"$PKG\"|g" \
    -e 's|<uses-permission android:name="com.google.android.gms.permission.AD_ID"/>||g' \
    -e 's|<meta-data[[:space:]]\+android:name="com.google.android.gms.ads.APPLICATION_ID"[^>]*/>||g' \
    -e "s|android:name=\"SDLActivity\"|android:name=\"$PKG.Activity_$NAME\"|g" \
    -e "s|android:name=\"Activity_hello\"|android:name=\"$PKG.Activity_$NAME\"|g" \
    -e "s|<application |<uses-sdk android:minSdkVersion=\"21\" android:targetSdkVersion=\"$API\"/>\n    <application |" \
    "$T/AndroidManifest.xml" > "$W/AndroidManifest.xml"
rm -rf "$W/res"; mkdir -p "$W/res"; cp -r $T/res/. "$W/res/"
LABEL=$(printf '%s' "${BGD_APP_NAME:-$NAME}" | sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e "s/['\"]/\\\\&/g")
printf '<resources><string name="app_name">%s</string></resources>\n' "$LABEL" > "$W/res/values/strings.xml"
[ -z "$BGD_ICON" ] || for i in "$W"/res/mipmap-*/ic_launcher.png; do cp "$BGD_ICON" "$i"; done
$BT/aapt2 compile --dir "$W/res" -o "$W/res.zip"
$BT/aapt2 link -o "$W/base.apk" -I "$AJ" --manifest "$W/AndroidManifest.xml" "$W/res.zip"
# bibliotecas nativas
rm -rf "$W/stage"; mkdir -p "$W/stage/assets"
for ABI in $ABIS; do
    case $ABI in x86_64) TR=x86_64-linux-android;; arm64-v8a) TR=aarch64-linux-android;; armeabi-v7a) TR=armv7a-linux-androideabi;; x86) TR=i686-linux-android;; *) echo "abi desconocido: $ABI" >&2; exit 1;; esac
    L=$W/stage/lib/$ABI; mkdir -p "$L"
    cp $R/vendor/android/$TR/$ABI/lib/*.so "$L/"; cp $R/vendor/sdl-gpu/build/$TR/SDL_gpu/lib/libSDL2_gpu.so "$L/"
    SO=${IN//\{abi\}/$ABI}
    # el juego compilado desde C lleva el motor dentro: del build de BGD3 no necesita nada. El interprete (DCB), todo
    case $SO in
        *.so) if grep -aq 'libbgd3core\.so' "$SO"; then cp "$R/build/$TR/bin/libbgd3core.so" "$L/"; fi ;;
        *) cp $R/build/$TR/bin/*.so "$L/" ;;
    esac
    case $SO in *.dcb3) cp "$SO" "$W/stage/assets/game.dcb3";; *.dcb) cp "$SO" "$W/stage/assets/game.dcb";; *.so) cp "$SO" "$L/libmain.so";; *) echo "el 4o argumento debe ser un .dcb3 o un .so: $SO" >&2; exit 1;; esac
done
[ -n "$ASSETS" ] && cp -r "$ASSETS"/. "$W/stage/assets/"
# lista de ficheros para glob/dir_open: el contenido de un APK no se puede recorrer como una carpeta
(cd "$W/stage/assets" && find . -type f ! -name bgd_files.txt | sed 's|^\./||' | LC_ALL=C sort > bgd_files.txt)
# Gradle: anuncios y compras (las bibliotecas de Google solo entran asi) o publicar (AAB). Sin red si ya esta en su cache.
if [ -n "$BGD_STORE$BGD_KEYSTORE" ]; then
    G=$W/gradle; rm -rf "$G"; M=$G/app/src/main; mkdir -p "$M/jniLibs" "$M/assets"
    cp -r "$W/src" "$M/java"; cp -r "$W/stage/lib/." "$M/jniLibs/"; cp -r "$W/stage/assets/." "$M/assets/"; cp -r "$W/res" "$M/res"
    ACT="s/android:name=\"SDLActivity\"/android:name=\"$PKG.Activity_$NAME\"/;s/android:name=\"Activity_hello\"/android:name=\"$PKG.Activity_$NAME\"/"
    if [ -n "$BGD_STORE" ]; then
        cp "$R/bgdmodules/libmod_ads/AdsModule.java" "$R/bgdmodules/libmod_iap/IAPModule.java" "$M/java/org/libsdl/app/"
        sed -e "$ACT" -e "s|ca-app-pub-3940256099942544~3347511713\"/>|${BGD_ADMOB_APP_ID:-ca-app-pub-3940256099942544~3347511713}\"/>|" "$T/AndroidManifest.xml" > "$M/AndroidManifest.xml"
    else
        sed -e 's| package="[^"]*"||' -e '/<uses-sdk /d' "$W/AndroidManifest.xml" > "$M/AndroidManifest.xml"
    fi
    printf "pluginManagement { repositories { google(); mavenCentral(); gradlePluginPortal() } }\nrootProject.name = '%s'\ninclude ':app'\n" "$NAME" > "$G/settings.gradle"
    cp "$R/android_template/gradle.properties" "$G/"; echo "sdk.dir=$S" > "$G/local.properties"
    sed -n '/^buildscript/,/^task clean/p' "$R/android_template/build.gradle" | sed '/^task clean/d' > "$G/build.gradle"
    {
        echo "apply plugin: 'com.android.application'"
        echo "android {"
        echo "    namespace \"$PKG\""
        echo "    compileSdkVersion $API"
        echo "    defaultConfig { applicationId \"$PKG\"; minSdkVersion 21; targetSdkVersion $API; versionCode $VCODE; versionName \"$VNAME\" }"
        echo "    lint { abortOnError false; checkReleaseBuilds false }"
        if [ -n "$BGD_KEYSTORE" ]; then   # las contrasenas se leen del entorno: no quedan en ningun fichero
            echo "    signingConfigs { release { storeFile file(System.getenv('BGD_KEYSTORE')); storePassword System.getenv('BGD_KEYSTORE_PASS')"
            echo "        keyAlias System.getenv('BGD_KEYALIAS'); keyPassword System.getenv('BGD_KEY_PASS') } }"
            echo "    buildTypes { release { signingConfig signingConfigs.release; minifyEnabled false } }"
        fi
        echo "}"
        if [ -n "$BGD_STORE" ]; then echo "dependencies {"; grep -E '^ *implementation "' "$R/android_template/app/build.gradle"; echo "}"; fi
    } > "$G/app/build.gradle"
    GW=$R/android_template/gradlew
    if [ -n "$BGD_KEYSTORE" ]; then TASKS=":app:assembleRelease :app:bundleRelease"; else TASKS=":app:assembleDebug"; fi
    bash "$GW" -p "$G" --offline -q $TASKS >&2 || bash "$GW" -p "$G" -q $TASKS >&2
    if [ -n "$BGD_KEYSTORE" ]; then
        cp "$G/app/build/outputs/apk/release/app-release.apk" "$OUT"; cp "$G/app/build/outputs/bundle/release/app-release.aab" "${OUT%.apk}.aab"
        echo "APK: $OUT"; echo "AAB: ${OUT%.apk}.aab (el que se sube a Google Play)"
    else
        cp "$G/app/build/outputs/apk/debug/app-debug.apk" "$OUT"; echo "APK: $OUT"
    fi
    exit 0
fi
cp "$W/dex/classes.dex" "$W/stage/"
cp "$W/base.apk" "$W/unsigned.apk"
jar --update --no-manifest --file "$W/unsigned.apk" -C "$W/stage" .
# la clave de depuracion de Android (la misma que usa Gradle): asi el juego se actualiza aunque se compile en otra carpeta
DK=${ANDROID_USER_HOME:-$HOME/.android}/debug.keystore
[ -f "$DK" ] || { mkdir -p "$(dirname "$DK")"; keytool -genkeypair -keystore "$DK" -storepass android -keypass android -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US" >/dev/null 2>&1; }
rm -f "$W/aligned.apk" "$OUT" "$OUT.idsig"
$BT/zipalign -f -P 16 4 "$W/unsigned.apk" "$W/aligned.apk"
$BT/apksigner sign --ks "$DK" --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --out "$OUT" "$W/aligned.apk"
echo "APK: $OUT"
