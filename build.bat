@echo off
setlocal
set "VCVARS=E:\Visual Studio 2026\VC\Auxiliary\Build\vcvars64.bat"
call "%VCVARS%" >nul
cd /d "%~dp0"
msbuild CG_SolarSystem.slnx /t:Rebuild /p:Configuration=Release /p:Platform=x64 /nologo /v:minimal
if errorlevel 1 ( echo [BUILD FAILED] & pause & exit /b 1 )
echo [BUILD OK] bin\x64\Release\CG_SolarSystem.exe
pause