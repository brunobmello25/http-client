@echo off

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
	cl /nologo /c /DCLAY_IMPLEMENTATION /Z7 /Od /Fo:lib\clay-odin\windows\clay.obj lib\clay-odin\clay.c
	lib /nologo /out:lib\clay-odin\windows\clay.lib lib\clay-odin\windows\clay.obj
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
