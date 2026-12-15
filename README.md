# VOXEL LAB 

A study project focused on learning C++, Computer Graphics, and game engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

The program initializes GLFW and returns either an error message or a success message along with the GLFW version; it returns 1 for an error and 0 for success.

## ENVIRONMENT

- Windows
- GCC 16.2.0 installed by MSYS2 UCRT64 and accessible at PATH
- Compilation in C++20
- GLFW version: 3.5.1 Win32 WGL Null EGL OSMesa MinGW-w64 DLL

## COMPILE AND RUN 

In PowerShell, inside the project folder:

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGLFW_DLL -DGLFW_INCLUDE_NONE -c main.cpp -o main.o
g++ main.o -o voxel.exe -lglfw3
.\voxel.exe
``` 

## TECHNICAL DIRECTION

The project will be developed in C++20, featuring a custom renderer that initially uses OpenGL 3.3 Core. We will use GLFW for window management and input, and GLAD 2 to load OpenGL functions.

Our goal is to achieve lower resource consumption in scenarios comparable to Minecraft Java running with optimization mods. This objective will be evaluated through formal measurements; no performance comparisons exist yet.

## SETTING UP GLFW ON WINDOWS

Install via the MSYS2 UCRT64 terminal using the mingw-w64-ucrt-x86_64-glfw package. The library must correspond to the compiler's UCRT64 environment.

## LEARNING SO FAR

I learned the difference between source code and an executable, how to compile via the terminal, and how to test a change. I also encountered a syntax error and learned how to fix it.