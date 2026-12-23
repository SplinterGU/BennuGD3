# Ejemplos

Están en `examples/`. Ejecuta cualquiera desde su carpeta:

```sh
bgd3c 01-helloworld.prg && bgd3i 01-helloworld.dcb3
```

| Carpeta | Qué enseña |
|---|---|
| `01-helloworld` | Una ventana y un texto |
| `02-mouse` | Un gráfico como puntero del ratón |
| `03-test_key_event` | `key`, `key_down` y `key_up` |
| `04-sprite` | Cargar y dibujar gráficos |
| `05-spritesheet` | Animación a partir de una hoja de fotogramas |
| `06-font` | Fuentes desde archivos |
| `07-fontsheet` | Fuentes recortadas de un gráfico |
| `08-huge-map` | Moverse por un mapa muy grande |
| `09-draw` | Dibujar formas |
| `10-pathfind` | Buscar caminos con `path_find` |
| `11-test_joy` | Mandos: botones, ejes y vibración |
| `12-sound` | Música y sonidos: formatos (`12.1-decoders`), canales, posición y efectos (`12.2-sound`) |
| `13-hierarchies` | Familias de procesos y señales a ellas |
| `14-scroll` | *Scrolls* |
| `15-collision-boxes` | Cajas de colisión |
| `16-network` | Servidor y cliente, con TCP y con UDP; `client_async` conecta sin congelar el juego; `web_clock` muestra una página web y un reloj en línea |
| `17-simpleplayer` | Reproducir un vídeo, con el teclado o con un mando |
| `18-shaders` | *Shaders* sobre un proceso y sobre un mapa |
| `19-processes` | Miles de procesos, y cuánto cuesta cada efecto |
| `20-keyboard` | Todo lo que envían el teclado y el ratón |
| `21-errors` | Errores de ejecución con `onerror` |
| `22-render` | Vulkan u OpenGL: cuál se usa y cómo forzarlo |
| `23-mouse-relativo` | Ratón relativo, como para apuntar |
| `24-user-module` | Un módulo propio en C con una biblioteca externa |
| `25-joy-sensors` | Prueba guiada de los sensores de un mando |
| `26-sensors-test` | Sensores del dispositivo |
| `27-touch-test` | Pantalla táctil |
| `28-ads` | Anuncios |
| `29-ads-consent` | Consentimiento antes de mostrar anuncios |
| `30-ads-rewarded` | Anuncios con recompensa |
| `31-iap-test` | Compras dentro de la aplicación |
| `32-shader-rain` | Shader de lluvia aplicado a `map_put`: por coordenadas de la imagen o del destino |
| `33-utf8` | Texto UTF-8: contar, cortar y dibujar por caracteres, nombres de archivo con tildes |

Hay un juego completo en `games/core`.
