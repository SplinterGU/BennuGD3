# Examples

They are in `examples/`. Run any of them from its folder:

```sh
bgd3c 01-helloworld.prg && bgd3i 01-helloworld.dcb3
```

| Folder | What it shows |
|---|---|
| `01-helloworld` | A window and a text |
| `02-mouse` | A graphic as mouse pointer |
| `03-test_key_event` | `key`, `key_down` and `key_up` |
| `04-sprite` | Loading and drawing graphics |
| `05-spritesheet` | Animation from a sheet of frames |
| `06-font` | Fonts from files |
| `07-fontsheet` | Fonts cut from a graphic |
| `08-huge-map` | Moving over a very large map |
| `09-draw` | Drawing shapes |
| `10-pathfind` | Finding paths with `path_find` |
| `11-test_joy` | Game controllers: buttons, axes and rumble |
| `12-sound` | Music and sounds: formats (`12.1-decoders`), channels, position and effects (`12.2-sound`) |
| `13-hierarchies` | Families of processes and signals to them |
| `14-scroll` | Scrolls |
| `15-collision-boxes` | Collision boxes |
| `16-network` | Server and client, with TCP and with UDP; `client_async` connects without freezing the game; `web_clock` shows a page from the web and an online clock |
| `17-simpleplayer` | Playing a video, with the keyboard or a game pad |
| `18-shaders` | Shaders on a process and on a map |
| `19-processes` | Thousands of processes, and what each effect costs |
| `20-keyboard` | Everything the keyboard and the mouse send |
| `21-errors` | Run time errors with `onerror` |
| `22-render` | Vulkan or OpenGL: which one is used and how to force it |
| `23-mouse-relativo` | Relative mouse, as for aiming |
| `24-user-module` | A module of your own in C with an external library |
| `25-joy-sensors` | Guided test of the sensors of a controller |
| `26-sensors-test` | Sensors of the device |
| `27-touch-test` | Touch screen |
| `28-ads` | Ads |
| `29-ads-consent` | Consent before showing ads |
| `30-ads-rewarded` | Rewarded ads |
| `31-iap-test` | In-app purchases |
| `32-shader-rain` | Rain shader applied to `map_put`: by image or by screen coordinates |
| `33-utf8` | UTF-8 text: counting, cutting and drawing by characters, file names with accents |

A complete game is in `games/core`.
