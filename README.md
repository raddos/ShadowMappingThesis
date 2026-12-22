<!-- @Raddos copyright -->

# Shadow Mapping - master rad

Uporedna analiza tehnika senki u realnom vremenu: **osnovna mapa senki**,
**PCF** (Percentage-Closer Filtering) i **kaskadne mape senki (CSM)**.
OpenGL 4.5 Core, C++ (uglavnom C++17, uz par C++20 sitnica), CMake.

Sve tri tehnike dele isti interfejs (`IShadowTechnique`), istu scenu i iste
GPU tajmere, tako da je razlika u izmerenim brojevima posledica same
tehnike, a ne razlicitih uslova merenja.

## Sta je potrebno

- Windows, Visual Studio 2022 (Desktop C++ workload + "C++ CMake tools for Windows")
- CMake 3.21 ili noviji
- Git
- Graficka karta sa podrskom za OpenGL 4.5

GLAD je vec u repozitorijumu (`vendor/glad`). Uputstvo za ponovno
generisanje je u `vendor/glad/README.md`, ali normalno nije potrebno.

## Build (Visual Studio)

1. `File -> Open -> Folder...` i izabrati ovaj folder. VS sam prepozna
   `CMakePresets.json` i pokrene CMake.
2. Prvi configure preuzima GLFW, GLM, Dear ImGui, stb i Assimp preko
   FetchContent-a. Treba internet samo prvi put, a Assimp se gradi
   nekoliko minuta.
3. Izabrati preset `windows-msvc-debug` (ili `-release`), build, pokrenuti.

## Kontrole

| Taster | Akcija |
|---|---|
| W / A / S / D | kretanje kamere |
| Space / Ctrl | gore / dole |
| desni klik + mis | okretanje pogleda |

Sve ostalo je u ImGui panelu: izbor tehnike, depth bias, radijus PCF
kernela, CSM lambda i pretapanje kaskada, rezolucija mape senki,
mreza kocki ili ucitan model, dodatna svetla i debug prikazi.

## Merenja

1. Iskljuciti **VSync** (inace je vreme frejma zakucano na osvezavanje monitora).
2. Ukljuciti **Snimaj uzorke** i menjati tehnike i parametre.
3. **Izvezi CSV** upisuje `docs/measurements/measurements.csv`.

GPU vreme se meri posebno za prolaz senki i za glavni prolaz
(`GL_TIME_ELAPSED` query, tri tajmera u krug da se ne ceka GPU).

## Struktura

```
src/
  core/       aplikacija, prozor, tajmer
  renderer/   omotaci oko OpenGL-a (Shader, Mesh, Texture, Framebuffer, Camera, ModelLoader)
  shadow/     tri tehnike + zajednicki interfejs
  scene/      scena, svetla, geometrija
  ui/         ImGui panel
  profiling/  GPU tajmer i CSV logger
assets/
  shaders/    GLSL sejderi (depth prolazi i Phong varijante po tehnici)
  models/     test model (zmaj)
```

## Modeli trecih lica

- **Model zmaja** ("BGE Dragon 2.0", `assets/models/`), autor 3DHaupt
  (3DHaupt.com), preuzet sa [Blend Swap](https://www.blendswap.com/),
  licenca [CC BY](https://creativecommons.org/licenses/by/4.0/).

## Autor

Raddos
