@echo off
setlocal enabledelayedexpansion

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
rem cl/lib are only on PATH inside a Developer/Native Tools prompt. If they're
rem not here, find MSVC ourselves and load its x64 build environment.
where cl >nul 2>nul
if not errorlevel 1 goto :do_clay

set "PF=%ProgramFiles%"
set "PFX86=%ProgramFiles(x86)%"

rem Try vswhere first (ships with VS) if it happens to be present.
set "VCVARS="
set "VSWHERE=!PFX86!\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "!VSWHERE!" (
	for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
		if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
	)
)

rem Fall back to scanning the standard install locations.
if not defined VCVARS (
	for %%r in ("!PF!" "!PFX86!") do (
		for %%v in (2022 2019) do (
			for %%e in (Community Professional Enterprise BuildTools) do (
				if not defined VCVARS if exist "%%~r\Microsoft Visual Studio\%%v\%%e\VC\Auxiliary\Build\vcvars64.bat" (
					set "VCVARS=%%~r\Microsoft Visual Studio\%%v\%%e\VC\Auxiliary\Build\vcvars64.bat"
				)
			)
		)
	)
)

if not defined VCVARS (
	echo [build-clay] Could not find the MSVC toolchain ^(cl.exe^).
	echo [build-clay] Easiest fix: run this script from the
	echo [build-clay]   "x64 Native Tools Command Prompt for VS"
	echo [build-clay] It comes with your Visual Studio / Build Tools install.
	exit /b 1
)

echo [build-clay] Loading MSVC env from "!VCVARS!"
call "!VCVARS!" >nul || exit /b 1

:do_clay
cl /nologo /c /DCLAY_IMPLEMENTATION /Z7 /Od /Fo:lib\clay-odin\windows\clay.obj lib\clay-odin\clay.c || exit /b 1
lib /nologo /out:lib\clay-odin\windows\clay.lib lib\clay-odin\windows\clay.obj || exit /b 1

if not exist "lib\clay-odin\windows\clay.lib" (
	echo [build-clay] clay.lib was not produced.
	exit /b 1
)
echo [build-clay] Built lib\clay-odin\windows\clay.lib
exit /b 0
