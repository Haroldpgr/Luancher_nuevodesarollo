# Minecraft Launcher en C++ (Qt)

## Requisitos

- Qt5 (o Qt6)
- CMake
- Un compilador C++ compatible

## Compilación

Asegúrate de tener Qt 6.9.1 instalado y localiza la ruta donde está el archivo `Qt6Config.cmake`.  
Por ejemplo: `C:/Qt/6.9.1/msvc2019_64/lib/cmake`.

```sh
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Dev/6.9.1/msvc2019_64/lib/cmake"
cmake --build .
```

## Ejecución

Ejecuta el binario generado en la carpeta `build`.