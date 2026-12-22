# GLAD (jednokratno, rucno podesavanje)

GLAD-ov kod se generise za tacno odredjenu OpenGL verziju i profil, pa ne
moze automatski da se preuzme preko FetchContent-a kao GLFW ili GLM.
Fajlovi su vec u repozitorijumu, a ovo je uputstvo ako ikad treba ponovo:

1. Otvoriti https://glad.dav1d.de/
2. Podesavanja:
   - Language: C/C++
   - Specification: OpenGL
   - API gl: **Version 4.5** (zbog DSA funkcija koje koriste Framebuffer i
     Texture - `glCreateTextures`, `glNamedFramebufferTexture` i sl.)
   - Profile: **Core**
   - Extensions: nisu potrebne
   - Ukljuciti "Generate a loader"
3. Kliknuti **GENERATE** i preuzeti zip.
4. Iz zipa iskopirati fajlove tako da struktura bude:
   ```
   vendor/glad/include/glad/glad.h
   vendor/glad/include/KHR/khrplatform.h
   vendor/glad/src/glad.c
   ```
5. Ponovo pokrenuti CMake configure.

Fajlovi `glad.h`, `glad.c` i `khrplatform.h` su generisani kod
(GLAD / Khronos) i nisu moj rad - zato nemaju moj potpis na vrhu.
