# FCompresor
Compresor analogico industrial (VST3 / standalone). Interfaz = la imagen `assets/ui.png`.
Compilar (Windows): `cmake -B build -A x64` y `cmake --build build --config Release`
Resultado: `build/FCompresor_artefacts/Release/VST3/FCompresor.vst3` -> `C:\Program Files\Common Files\VST3\`
O subir a GitHub: el flujo `.github/workflows/build.yml` lo compila (pestaña Actions).
Probar motor: `g++ -std=c++17 -O2 test/test.cpp -o t && ./t`
Version 1.4.0 - presets de usuario: botones GUARDAR/CARGAR (carpeta Documentos/FCompresor, extension .fcpreset).
