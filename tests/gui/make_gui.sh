#!/bin/bash
currCD=$(pwd)
gccpath=""
#gccpath="~/gcc-4.9.2/bin"
#clangpath=

COMPILER="GCC"
CBIN="g++"
case "$1" in
    "GCC") COMPILER="GCC"; CBIN="g++"; shift ;;
	"GCC4") COMPILER="GCC"; CBIN="g++"; gccpath="$GCC4_PATH"; shift ;;
    "CLANG") COMPILER="CLANG"; CBIN="clang++"; gccpath="$clangpath"; shift ;;
esac

STDCXX="c++98"
case "$1" in
    "C++98") STDCXX="c++98"; shift ;;
    "C++11") STDCXX="c++11"; shift ;;
    "C++17") STDCXX="c++17"; shift ;;
    "C++23") STDCXX="c++23"; shift ;;
esac

ARCH_FLAG=""
TARGET=""
case "$1" in
    "x64") ARCH_FLAG="-m64"; shift ;;
    "x32") ARCH_FLAG="-m32"; shift ;;
	"ARM64"|"ARM") TARGET="aarch64-linux-gnu"; shift ;;
	"ARM32") TARGET="arm-linux-gnueabihf"; shift ;;
    "RISCV64"|"RISCV") TARGET="riscv64-linux-gnu"; shift ;;
	"RISCV32") TARGET="riscv32-linux-gnu"; shift ;;
    "I386"|"I686") TARGET="i686-linux-gnu"; shift ;;
esac
[[ -n "$TARGET" ]] && [[ "$COMPILER" == "GCC" ]] && CBIN="${TARGET}-$CBIN"
[[ -n "$TARGET" ]] && [[ "$COMPILER" == "CLANG" ]] && ARCH_FLAG="-target $TARGET $ARCH_FLAG"

WARN_FLAGS="-Wall -Wno-misleading-indentation"
ADV_WARN_FLAGS=-Wall -Wno-misleading-indentation -Wextra

FNO_FLAGS="-fno-exceptions -fno-rtti"
FNO_FLAGS_WH="$FNO_FLAGS -fwhole-program"
OPT_FLAGS="-O2 -std=$STDCXX $FNO_FLAGS_WH"

GCC_LIBS="$ARCH_FLAG -static-libgcc -static-libstdc++"
DBG_LNK_FLAGS="$GCC_LIBS -Wl,--whole-archive -lpthread -Wl,--no-whole-archive"
LNK_FLAGS="-static -s $DBG_LNK_FLAGS"
D_LNK_FLAGS="-s $GCC_LIBS -lpthread"

X11_LIBS="-lXtst -lX11"
GL_LIBS="-lGL $X11_LIBS"
AUDIO_LIBS="-l:libasound.so.2"

mode=""
case "$1" in "SGUI" | "GUI" | "GL" | "EXP" | "ALL" | "EXP_SAN" | "DEF")
	mode=$1; shift ;;
esac
[ -z "$1" ] && fname=tests || fname=$1
cppfile="$currCD/$fname.cpp"
exefile="$currCD/$fname"
start_time=$(date +%s)

#if [ -z "$gccpath" ]; then gccbin="${CROSS_PREFIX}g++"; else cd "$gccpath" && gccbin="./${CROSS_PREFIX}g++"; fi
[ -n "$gccpath" ] && cd "$gccpath" && CBIN=./$CBIN

case "$mode" in
	"EXP"|"ALL") echo "Make for Experimental..."; $CBIN -DUSE_GUI -DUSE_EXPERIMENTAL $WARN_FLAGS $OPT_FLAGS "$cppfile" -o "$exefile" $GL_LIBS $AUDIO_LIBS $D_LNK_FLAGS ;;
	"EXP_SAN") echo "Make using sanitizers (for Experimental)..."; $CBIN -DUSE_GUI -DUSE_EXPERIMENTAL $WARN_FLAGS -g -Og -std=$STDCXX $FNO_FLAGS_WH "$cppfile" -o "$exefile" $GL_LIBS $AUDIO_LIBS -lpthread -fsanitize=address,undefined ;;
	*) echo "Make for GL..."; $CBIN -DUSE_GUI $WARN_FLAGS $OPT_FLAGS "$cppfile" -o "$exefile" $GL_LIBS $D_LNK_FLAGS ;;
esac
RCODE=$?;
#rm -f $fname.gcda $fname.gcno
[ -n "$gccpath" ] && cd "$currCD"

# === Time ===
echo "Build time: $(($(date +%s) - start_time)) sec."
[ "$RCODE" -eq 0 ] && echo "(#)[Compilation Success] Code: $RCODE" || { echo "(!)[Compilation Error] Code: $RCODE"; exit "$RCODE"; }
#if [ "$RCODE" -eq 0 ]; then echo "(#)[Compilation Success] Code: $RCODE"; else echo "(!)[Compilation Error] Code: $RCODE"; exit "$RCODE"; fi