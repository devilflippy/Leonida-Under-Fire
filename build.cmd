@echo off
setlocal
if not exist "%~1\vise.hpp" (
  echo Usage: build.cmd "chemin\vers\vise\sdk\include"
  exit /b 2
)
set "VISE_SDK=%~f1"
if not exist "%~dp0build" mkdir "%~dp0build"
cd /d "%~dp0build" || exit /b 1
cl /nologo /std:c++20 /EHsc /O2 /MT /W4 /WX ..\test_aim.cpp /Fe:FPSAssist-Test.exe || exit /b 1
FPSAssist-Test.exe || exit /b 1
cl /nologo /std:c++20 /EHsc /O2 /MT /W4 /WX /I"%VISE_SDK%" ..\test_sling.cpp /link /OUT:FPSAssist-SlingTest.exe user32.lib || exit /b 1
FPSAssist-SlingTest.exe || exit /b 1
cl /nologo /std:c++20 /EHsc /O2 /MT /W4 /WX /LD /I"%VISE_SDK%" ..\fps_assist.cpp /link /OUT:FPSAssist.asi user32.lib
