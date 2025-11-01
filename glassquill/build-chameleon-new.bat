@echo off
echo Building GlassQuill Chameleon...

where cl >nul 2>nul
if errorlevel 1 (
  echo cl.exe not found. Open x64 Native Tools Command Prompt for VS
  exit /b 1
)

cd src
cl /nologo /W3 /EHsc /O2 /std:c++17 ^
  glassquill.cpp /Fe:../GlassQuill-Chameleon.exe ^
  user32.lib gdi32.lib opengl32.lib dwmapi.lib

if errorlevel 1 (
  echo Build failed.
  exit /b 1
)

cd ..
echo.
echo Built: GlassQuill-Chameleon.exe
echo.
echo Features:
echo - Chameleon color-changing text
echo - GLSL shader effects
echo - Transparent window
echo.
echo Run: GlassQuill-Chameleon.exe