@echo off
REM Builds Luin v2.6 for Windows (MinGW-w64 g++ on PATH).
REM Full GUI needs third_party\raylib\include + third_party\raylib\lib\libraylib.a
REM Console-only: uses gui_stub.cpp (no raylib required).
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"

if not defined CXX set CXX=g++
if not defined WINDRES set WINDRES=windres

set INC=-I../third_party/raylib/include -I../deps/include
set LIBS=-L../third_party/raylib/lib -L../deps/lib -lraylib -lopengl32 -lgdi32 -lwinmm -static-libgcc -static-libstdc++ -static
set CXXFLAGS=-std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-dangling-reference -Wno-unused-variable -Wno-implicit-fallthrough

set CORE=main.cpp AST.cpp Lexer.cpp Token.cpp Parser.cpp Interpreter.cpp math.cpp time.cpp string_module.cpp random_module.cpp arrays_module.cpp os_module.cpp app_module.cpp pkg_module.cpp sxc.cpp version.cpp

if not exist bin\windows mkdir bin\windows

cd src

set "RES_OBJ="
if exist "..\resources\resource.rc" (
  echo Compiling resource.rc with windres ...
  %WINDRES% ..\resources\resource.rc -O coff -o ..\resources\resource.o
  if not errorlevel 1 set "RES_OBJ=..\resources\resource.o"
) else if exist "..\resources\resource.res" (
  echo Converting resource.res to COFF object ...
  %WINDRES% ..\resources\resource.res -O coff -o ..\resources\resource.o
  if not errorlevel 1 (
    set "RES_OBJ=..\resources\resource.o"
  ) else (
    set "RES_OBJ=..\resources\resource.res"
  )
)

REM Prefer Windows raylib under third_party; fall back to console stub if missing
if exist ..\third_party\raylib\include\raylib.h (
  if exist ..\third_party\raylib\lib\libraylib.a (
    echo Compiling Luin v2.6 FULL GUI for Windows ...
    %CXX% %CXXFLAGS% %INC% -o ..\bin\windows\Luin_v2.6.exe %CORE% gui.cpp !RES_OBJ! %LIBS%
    if errorlevel 1 (
      echo Full GUI build FAILED - try console build...
      goto console
    )
    cd ..
    echo Built .\bin\windows\Luin_v2.6.exe
    dir bin\windows\Luin_v2.6.exe
    endlocal
    exit /b 0
  )
)

:console
echo Compiling Luin v2.6 CONSOLE ^(gui_stub, no raylib^) for Windows ...
%CXX% %CXXFLAGS% -o ..\bin\windows\Luin_v2.6.exe %CORE% gui_stub.cpp !RES_OBJ! -static-libgcc -static-libstdc++ -static
if errorlevel 1 (
  echo Build FAILED
  cd ..
  exit /b 1
)
cd ..
echo Built .\bin\windows\Luin_v2.6.exe  ^(console only^)
dir bin\windows\Luin_v2.6.exe
echo.
echo NOTE: For full GUI, place Windows raylib here:
echo   third_party\raylib\include\raylib.h
echo   third_party\raylib\lib\libraylib.a
endlocal