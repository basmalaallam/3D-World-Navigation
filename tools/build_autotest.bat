@echo off
rem Test build only (not part of the submission): build\Museum_autotest.exe saves screenshots to tools\shots
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSDIR=%%i
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0.."
if not exist build\test mkdir build\test
if not exist tools\shots mkdir tools\shots
cl /nologo /std:c++17 /O2 /EHsc /W3 /MD /D_CRT_SECURE_NO_WARNINGS /DAUTOTEST /Iexternal\include /Fobuild\test\ /Febuild\Museum_autotest.exe src\*.cpp tools\autotest.cpp external\src\glad.c ^
   /link /SUBSYSTEM:CONSOLE external\lib\glfw3.lib user32.lib gdi32.lib shell32.lib opengl32.lib
endlocal
