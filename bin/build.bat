@echo off

if not exist "data" mkdir data

set BUILD_PLATFORM=false
echo %* | findstr /C:"--build-platform" >nul
if %errorlevel%==0 set BUILD_PLATFORM=true

pushd data

odin build ..\src\app -out=.\app.dll.tmp -build-mode:shared -debug -error-pos-style:unix
if not errorlevel 1 (
	move /Y app.dll.tmp app.dll
)

if "%BUILD_PLATFORM%"=="true" (
	odin build ..\src -out=.\app.exe -debug -error-pos-style:unix
)

popd
