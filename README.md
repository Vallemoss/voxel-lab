# VOXEL LAB 

A study project focused on learning C++, Computer Graphics, and game engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

The program initializes GLFW and a 960 x 540 window, outputting either an error or success message to the console—along with the GLFW version—as well as the OpenGL context. Execution terminates when the 'X' button is clicked; the program returns 1 in the event of an error and 0 upon success.

## TECHNICAL DIRECTION

The project will be developed in C++20, featuring a custom renderer that initially uses OpenGL 3.3 Core. We will use GLFW for window management and input, and GLAD 2 to load OpenGL functions.

Our goal is to achieve lower resource consumption in scenarios comparable to Minecraft Java running with optimization mods. This objective will be evaluated through formal measurements; no performance comparisons exist yet.

## ENVIRONMENT

- Windows
- GCC 16.2.0 installed by MSYS2 UCRT64 and accessible at PATH
- Compilation in C++20
- GLFW version: 3.5.1 Win32 WGL Null EGL OSMesa MinGW-w64 DLL

## SETTING UP GLFW ON WINDOWS

Install via the MSYS2 UCRT64 terminal using the mingw-w64-ucrt-x86_64-glfw package. The library must correspond to the compiler's UCRT64 environment.

## COMPILE AND RUN 

In PowerShell, inside the project folder:

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGLFW_DLL -DGLFW_INCLUDE_NONE -c main.cpp -o main.o
g++ main.o -o voxel.exe -lglfw3
.\voxel.exe
``` 

## LEARNING SO FAR

- The difference between Source Code and an Executable.
- How to compile via the therminal.
- How to test changes.
- How to spot syntax error and how to fix then.
- Initialize GLFW and how to create a Window using it.