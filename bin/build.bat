@echo off

if not exist "data" mkdir data

set BUILD_PLATFORM=false
echo %* | findstr /C:"--build-platform" >nul
if %errorlevel%==0 set BUILD_PLATFORM=true

mkdir target
pushd target

odin build ..\src\app -out=.\app.dll.tmp -build-mode:shared -debug -error-pos-style:unix
if not errorlevel 1 (
	move /Y app.dll.tmp app.dll
	move /Y app.dll ..\data\app.dll
	if exist app.dll.pdb move /Y app.dll.pdb ..\data\app.dll.pdb
)

if "%BUILD_PLATFORM%"=="true" (
	odin build ..\src -out=.\httpclient.exe -debug -error-pos-style:unix
	if not errorlevel 1 (
		move /Y httpclient.exe ..\data\httpclient.exe
		if exist httpclient.exe.pdb move /Y httpclient.exe.pdb ..\data\httpclient.exe.pdb
	)
)

popd
