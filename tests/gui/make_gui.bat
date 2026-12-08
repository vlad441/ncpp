@echo off
set currCD=%CD%
set gccpath=
::set clangpath=
::set msvcpath=%VS_BuildTools%\VC\Tools\MSVC\<version>\bin\Hostx64\x64

set COMPILER=GCC
set CBIN=g++
if "%~1"=="GCC"   (set "COMPILER=GCC"   & set "CBIN=g++" & shift)
if "%~1"=="GCC3"  (set "COMPILER=GCC3"  & set "CBIN=g++" & set "gccpath=%GCC3_PATH%" & shift)
if "%~1"=="GCC4"  (set "COMPILER=GCC"   & set "CBIN=g++" & set "gccpath=%GCC4_PATH%" & shift)
if "%~1"=="GCC10" (set "COMPILER=GCC"   & set "CBIN=g++" & set "gccpath=%GCC10_PATH%" & shift)
if "%~1"=="GCC15" (set "COMPILER=GCC15" & set "CBIN=g++" & set "gccpath=%GCC15_X64_PATH%" & shift)
if "%~1"=="CLANG"   (set "COMPILER=CLANG"   & set "CBIN=clang++" & set "gccpath=%clangpath%" & shift)
if "%~1"=="CLANG8"  (set "COMPILER=CLANG"   & set "CBIN=clang++" & set "gccpath=%CLANG8_PATH%" & shift)
if "%~1"=="CLANG9"  (set "COMPILER=CLANG"   & set "CBIN=clang++" & set "gccpath=%CLANG9_PATH%" & shift)
if "%~1"=="CLANG21" (set "COMPILER=CLANG"   & set "CBIN=clang++" & set "gccpath=%CLANG21_PATH%" & shift)
if "%~1"=="MSVC"    (set "COMPILER=MSVC"    & set "CBIN=cl" & set "gccpath=%msvcpath%" & shift)

if "%COMPILER%"=="MSVC" if "%msvcpath%"=="" (goto :setup_msvc)
goto :skip_msvc
:setup_msvc
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" & set "VS_INSTALL_DIR="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -all -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_INSTALL_DIR=%%I"
if not defined VS_INSTALL_DIR ( echo ^(!^) MSVC installation not found & exit /b 1 )
where cl >nul 2>nul
if %errorlevel% neq 0 (echo [MSVC] Environment vcvars64.bat initialize... & call "%VS_INSTALL_DIR%\VC\Auxiliary\Build\vcvars64.bat" >nul)
:skip_msvc

set STDCXX=c++98
if "%~1"=="C++98" (set "STDCXX=c++98" & shift)
if "%~1"=="C++11" (set "STDCXX=c++11" & shift)
if "%~1"=="C++17" (set "STDCXX=c++17" & shift)
if "%~1"=="C++23" (set "STDCXX=c++23" & shift)

set ARCH_FLAG=
set WL_ENTRY_FNAME=__start
set CLANG_TARGET=i686-w64-mingw32
if "%~1"=="x64" (set "ARCH_FLAG=-m64" & set "WL_ENTRY_FNAME=_start" & shift)
if "%~1"=="x32" (set "ARCH_FLAG=-m32" & set "WL_ENTRY_FNAME=__start" & shift)
if "%COMPILER%"=="GCC15" if "%ARCH_FLAG%"=="-m32" if not "%GCC15_X32_PATH%"=="" (set "gccpath=%GCC15_X32_PATH%")
if "%COMPILER%"=="CLANG" if not "%CLANG_TARGET%"=="" (set "ARCH_FLAG=-target %CLANG_TARGET% %ARCH_FLAG%")

set WARN_FLAGS=-Wall -Wno-misleading-indentation
set ADV_WARN_FLAGS=-Wall -Wno-misleading-indentation -Wextra
if "%COMPILER%"=="GCC15" (set "COMPILER=GCC" & set "ADV_WARN_FLAGS=%ADV_WARN_FLAGS% -Wdangling-reference")

set FNO_FLAGS=-fno-exceptions -fno-rtti
set FNO_FLAGS_WH=%FNO_FLAGS% -fwhole-program
set GCC_LIBS=-static-libgcc -static-libstdc++
if "%COMPILER%"=="GCC3" (set "COMPILER=GCC" & set "WARN_FLAGS=-w" & set "FNO_FLAGS_WH=%FNO_FLAGS%" & set "GCC_LIBS=-static-libgcc")
set OPT_FLAGS=-O2 -std=%STDCXX% %FNO_FLAGS_WH%

set DBG_LNK_FLAGS=-I. -L. %ARCH_FLAG% -lws2_32 -lpsapi -liphlpapi
if "%COMPILER%"=="CLANG" (set "DBG_LNK_FLAGS=%DBG_LNK_FLAGS% -pthread -flto")

set D_LNK_FLAGS=-s %GCC_LIBS% %DBG_LNK_FLAGS%
set LNK_FLAGS=-static %D_LNK_FLAGS% 

set AUDIO_LIBS=-lwinmm
set IMAGE_LIBS=-lgdiplus -lgdi32 -lole32

set mode=
if "%~1"=="DBG" (set "mode=%~1")
if "%~1"=="GUI" (set "mode=%~1")
if "%~1"=="SGUI" (set "mode=GUI")
if "%~1"=="GL" (set "mode=%~1")
if "%~1"=="EXP" (set "mode=%~1")
if "%~1"=="EXP_DBG" (set "mode=%~1")
if "%~1"=="ALL" (set "mode=EXP")
if "%1"=="DEF" (shift)
if not "%mode%"=="" (shift)

::if "%mode%"=="" (set "mode=EXP")

if "%COMPILER%"=="MSVC" (set "mode=MSVC")

if "%~1"=="" (set fname=gl-perspective) else (set fname=%1)
set cppfile="%CD%\%fname%.cpp"
set exefile="%CD%\%fname%.exe"
set start_time=%TIME%

if not "%gccpath%"=="" (cd /d "%gccpath%" && set CBIN=.\%CBIN%.exe)

if "%mode%"=="DBG" echo Make debug -g -Og... & %CBIN% %WARN_FLAGS% -g -Og -std=%STDCXX% %FNO_FLAGS_WH% %cppfile% -o %exefile% %DBG_LNK_FLAGS%
if "%mode%"=="GUI" echo Make for GUI... & %CBIN% -DUSE_GUI -DNOUSE_GL %WARN_FLAGS% %OPT_FLAGS% %cppfile% -o %exefile% %LNK_FLAGS% -lgdi32
if "%mode%"=="GL" echo Make for GL... & %CBIN% -DUSE_GUI %WARN_FLAGS% %OPT_FLAGS% %cppfile% -o %exefile% %LNK_FLAGS% -lopengl32 -lgdi32
if "%mode%"=="EXP_DBG" echo Make debug -g -Og ^(for Experimental^)... & %CBIN% -DUSE_GUI -DUSE_EXPERIMENTAL %WARN_FLAGS% -g -Og -std=%STDCXX% %FNO_FLAGS_WH% %cppfile% -o %exefile% %DBG_LNK_FLAGS% -lopengl32 %IMAGE_LIBS% %AUDIO_LIBS%
if "%mode%"=="" echo Make for Experimental... & %CBIN% -DUSE_GUI -DUSE_EXPERIMENTAL %WARN_FLAGS% %OPT_FLAGS% %cppfile% -o %exefile% %LNK_FLAGS% -lopengl32 %IMAGE_LIBS% %AUDIO_LIBS%


set "RCODE=%errorlevel%"
if not "%gccpath%"=="" (cd /d "%currCD%")

:: === Time calc ===
set end_time=%TIME%
set /A startMS=((1%start_time:~0,2%-100)*3600000)+((1%start_time:~3,2%-100)*60000)+(1%start_time:~6,2%*1000)+(1%start_time:~9,2%)
set /A endMS=((1%end_time:~0,2%-100)*3600000)+((1%end_time:~3,2%-100)*60000)+(1%end_time:~6,2%*1000)+(1%end_time:~9,2%)
set /A durationMS=endMS-startMS
set /A durationS=durationMS/1000
set /A durationMS=durationMS%%1000
echo Build Time: %durationS%.%durationMS% sec.
::Баг с set /A и нулями в %TIME%: в Windows %TIME% при часах < 10 часто имеет ведущий пробел (" 5:24:01.12"), а в миллисекундах/сотых могут быть ведущие нули (05). В cmd.exe число с ведущим нулём 08 или 09 в set /A может вызывть ошибку «Недопустимое число» / «Invalid number»

if %RCODE% == 0  (echo ^(#^)[Compilation Success] Code: %RCODE%)
if %RCODE% neq 0 (echo ^(!^)[Compilation Error] Code: %RCODE%)
pause
exit /b %RCODE%
::exit /b %errorlevel%
::exit /b %ERRORLEVEL%