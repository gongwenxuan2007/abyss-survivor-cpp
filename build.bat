@echo off
chcp 65001 >nul
echo ============================================
echo  深渊幸存者 C++ 版 - 一键编译
echo ============================================
echo.

set GXX=C:\msys64\ucrt64\bin\g++.exe
set SFML=..\SFML-2.6.2\SFML-2.6.2

if not exist "%GXX%" (
  echo [错误] 未找到编译器：%GXX%
  echo 请先安装 MSYS2 的 UCRT64 工具链：
  echo   pacman -S mingw-w64-ucrt-x86_64-gcc
  pause
  exit /b 1
)
if not exist "%SFML%\include\SFML" (
  echo [错误] 未找到 SFML：%SFML%
  echo 请把 SFML-2.6.2 文件夹放在本项目同级目录。
  pause
  exit /b 1
)

if not exist build mkdir build

echo [1/2] 编译中...
"%GXX%" -std=c++17 -O2 -Iinclude -I"%SFML%\include" ^
  src\main.cpp src\data.cpp src\world.cpp src\logic.cpp src\render.cpp src\audio.cpp ^
  -L"%SFML%\lib" -o build\AbyssSurvivor.exe ^
  -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
if errorlevel 1 (
  echo [错误] 编译失败。
  pause
  exit /b 1
)

echo [2/2] 复制运行库...
copy /Y "%SFML%\bin\*.dll" build\ >nul
copy /Y "C:\msys64\ucrt64\bin\libgcc_s_seh-1.dll" build\ >nul
copy /Y "C:\msys64\ucrt64\bin\libstdc++-6.dll" build\ >nul
copy /Y "C:\msys64\ucrt64\bin\libwinpthread-1.dll" build\ >nul

echo.
echo [完成] 可执行文件：build\AbyssSurvivor.exe
echo.
pause
