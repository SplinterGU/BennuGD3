/*
 * libbgdcore - rutas del sistema y datos de la plataforma (donde esta el programa, donde guardar datos de usuario, idioma).
 * Todas devuelven una cadena nueva (malloc; liberar con free) o NULL si el dato no esta disponible.
 */
#ifndef BGDCORE_PATHS_H
#define BGDCORE_PATHS_H

#include <bgdcore/export.h>

BGC_BEGIN_DECLS

/* Carpeta del ejecutable, con barra final (en Switch, "romfs:/"). */
BGC_API char *bgc_path_base( void );

/* Carpeta para guardar datos de usuario de `organization`/`application`, con barra final; la crea si no existe. */
BGC_API char *bgc_path_pref( const char *organization, const char *application );

/* Idioma preferido del usuario (codigo corto, p.ej. "es"), o NULL. */
BGC_API char *bgc_system_preferred_language( void );

/* Arranque de un programa: deja las rutas relativas apuntando a sus recursos. Switch: monta romfs y entra en "romfs:/".
 * PS3: usa la carpeta de argv0. En un .app de macOS entra en Contents/Resources. */
BGC_API void bgc_app_start( const char *argv0 );

BGC_END_DECLS

#endif
