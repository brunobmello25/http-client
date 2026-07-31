@echo off
setlocal

if not exist "data" mkdir data
if not exist "target" mkdir target
if not exist "lib\clay-odin\windows" mkdir lib\clay-odin\windows

set BUILD_PLATFORM=false
echo %* | findstr /C:"--build-platform" >nul
if %errorlevel%==0 set BUILD_PLATFORM=true

set BUILD_CLAY=false
echo %* | findstr /C:"--build-clay" >nul
if %errorlevel%==0 set BUILD_CLAY=true

if "%BUILD_CLAY%"=="true" (
	call :build_clay || exit /b 1
)

pushd data

odin build ..\src\app -out=.\app.dll.tmp -build-mode:shared -debug -error-pos-style:unix
if not errorlevel 1 (
	move /Y app.dll.tmp app.dll
)

if "%BUILD_PLATFORM%"=="true" (
	odin build ..\src -out=.\app.exe -debug -error-pos-style:unix
)

popd
exit /b 0

:build_clay
rem cl/lib are only on PATH inside a Developer Command Prompt. If they're not
rem here, locate the VS install with vswhere and load the x64 build env.
where cl >nul 2>nul
if errorlevel 1 (
	set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
	if not exist "%VSWHERE%" (
		echo [build-clay] Could not find vswhere.exe. Is Visual Studio / Build Tools installed?
		exit /b 1
	)
	for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
	if not defined VSPATH (
		echo [build-clay] Could not find an MSVC toolchain via vswhere.
		exit /b 1
	)
	call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
)

cl /nologo /c /DCLAY_IMPLEMENTATION /Z7 /Od /Fo:lib\clay-odin\windows\clay.obj lib\clay-odin\clay.c || exit /b 1
lib /nologo /out:lib\clay-odin\windows\clay.lib lib\clay-odin\windows\clay.obj || exit /b 1

if not exist "lib\clay-odin\windows\clay.lib" (
	echo [build-clay] clay.lib was not produced.
	exit /b 1
)
echo [build-clay] Built lib\clay-odin\windows\clay.lib
exit /b 0
