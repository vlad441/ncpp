@echo off
set currCD=%CD%
set glslang_path=

if "%~1"=="" (set fname=shaders\shDef) else (set fname=%1)

echo Compilling %fname%.vert...
%glslang_path% -V %CD%\%fname%.vert -o %CD%\%fname%.vert.spv

echo Compilling %fname%.frag...
%glslang_path% -V %CD%\%fname%.frag -o %CD%\%fname%.frag.spv