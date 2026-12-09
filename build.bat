@echo off
rem Builds build\Museum.exe with the MSVC compiler from Visual Studio.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSDIR=%%i
if not defined VSDIR (
    echo Visual Studio with C++ tools was not found.
    exit /b 1
)
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist build mkdir build
rem GLFW, GLAD, GLM, stb_image and miniaudio are in external\
cl /nologo /std:c++17 /O2 /EHsc /W3 /MD /D_CRT_SECURE_NO_WARNINGS /Iexternal\include /Fobuild\ /Febuild\Museum.exe src\*.cpp external\src\glad.c ^
   /link /SUBSYSTEM:CONSOLE external\lib\glfw3.lib user32.lib gdi32.lib shell32.lib opengl32.lib
endlocal
