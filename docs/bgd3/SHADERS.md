# Shaders

Hay shaders donde el motor usa SDL_gpu: PC (Linux, Windows, macOS), Android, Switch y PS4 con Vulkan. En PS3 y en PS4 con el
renderer software (`PS4_RENDERER=software`) `shader_create` devuelve 0.

## Uso

`sh = shader_create(vertex, fragment)` compila GLSL. Si devuelve 0, `shader_get_message()` da el error.
Los atributos estandar se llaman `bgd_Vertex`, `bgd_TexCoord`, `bgd_Color` y la matriz `bgd_ModelViewProjectionMatrix`.
El shader se aplica con las variables locales `shader` y `shader_params` del proceso.

El codigo se pasa tal cual al driver: en PC suele ser GLSL de escritorio (`#version 130`); Switch y web usan GLSL ES
(`#version 100` y declarar la precision). `shader_get_language()` dice cual hay. Con Vulkan el GLSL se compila a SPIR-V al
ejecutar (`RENDER.md`). `map_shader(sh)` fija el shader con el que pinta `map_put`.

## Tiempo de vida (responsabilidad del programa)

- **Vectores y matrices** (`shader_set_param` con un puntero): se guarda la **direccion**, y los valores se leen en
  cada dibujo. Usar variables `global`, o reservar memoria (`alloc`) y que la libere quien corresponda despues de
  `shader_free_params`. Una variable `private` de un proceso que muere deja la direccion sin memoria.
- **Imagenes**: se guarda `file` y `graph`, no la memoria; si se descarga el grafico, ese parametro deja de ponerse.
  Si despues otro grafico recibe el mismo codigo, se usara ese.
- **Enteros y float sueltos**: se copia el valor.
- `shader_free` y `shader_free_params` se pueden llamar aunque algun proceso aun los tenga: dibuja sin ellos.
