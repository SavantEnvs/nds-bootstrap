#!/usr/bin/env bash
#
# mayhem/build.sh — build nds-bootstrap's fuzz targets on the host.
#
# nds-bootstrap is DS firmware (devkitARM + libnds); there is no host build. The
# hardware-independent parsers that read attacker-controlled SD-card data are
# compiled straight from the upstream sources against small libnds stand-in
# headers (mayhem/stub*/):
#   fat-retail  retail/common/source/my_fat.c     FAT12/16/32 driver (SD card image)
#   fat-hb      hb/common/source/my_fat.c         older hb-bootloader copy of the driver
#   ini         retail/arm9/libeasysave           nds-bootstrap.ini parser
#   nitrofs     retail/arm9/source/nitrofs.c      NitroFS (FNT/FAT) of the .nds ROM
#   lzx         retail/arm9/source/lzx.c          LZ11/LZ40 decoder
#   lzss-*      lzss.c                            upstream's LZSS host tool (LZS_Decode / LZS_Encode)
# plus a normally-built lzss tool for mayhem/test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
M="$SRC/mayhem"
O="$M/out"            # objects (gitignored via mayhem/.gitignore)
mkdir -p "$O"
CFL="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"
# my_fat.c computes ctz() and shifts of on-disk fields; on the ARM9/ARM7 they
# were written for, ctz(0) (rbit+clz) is 32 and a register shift by >=32 yields 0,
# so these two UBSan checks only flag the host's different semantics. Every other
# ASan/UBSan check stays on and halting. `target(x)` drops the ARM-only
# `__attribute__((target("arm")))` x86 clang rejects.
FATFL="-fno-sanitize=builtin,shift-exponent -D'target(x)='"

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$M/lsan_off.cc" -o "$O/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$O/standalone_main.o"
$CC $CFL -c "$M/harnesses/tonccpy_host.c" -o "$O/tonccpy_host.o"

link() { # link <name> <compiler> <objs...>
  local name="$1" cc="$2"; shift 2
  $cc $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$@" "$O/lsan_off.o" -o "$M/$name"
  $cc $SANITIZER_FLAGS $DEBUG_FLAGS "$@" "$O/standalone_main.o" "$O/lsan_off.o" -o "$M/$name-standalone"
}

# fat-retail
eval $CC $CFL $FATFL -I"$M/stub" -Iretail/common/include -Iretail/common/include_fat \
  -c retail/common/source/my_fat.c -o "$O/my_fat_retail.o"
$CC $CFL -I"$M/stub" -I"$M/harnesses" -Iretail/common/include -Iretail/common/include_fat \
  -c "$M/harnesses/fuzz_fat_retail.c" -o "$O/fuzz_fat_retail.o"
link fuzz_fat_retail "$CC" "$O/fuzz_fat_retail.o" "$O/my_fat_retail.o" "$O/tonccpy_host.o"

# fat-hb
eval $CC $CFL $FATFL -I"$M/stub" -Ihb/common/include -c hb/common/source/my_fat.c -o "$O/my_fat_hb.o"
$CC $CFL -I"$M/stub" -I"$M/harnesses" -Ihb/common/include \
  -c "$M/harnesses/fuzz_fat_hb.c" -o "$O/fuzz_fat_hb.o"
link fuzz_fat_hb "$CC" "$O/fuzz_fat_hb.o" "$O/my_fat_hb.o" "$O/tonccpy_host.o"

# ini (libeasysave; upstream builds it with newlib's __getline). refresh.cpp
# indexes std::string with -1 on every blank line and every "=value" line
# (line[lineEnd] / name[end] after the index walks below 0); the index lands
# inside the std::string object (short-string buffer), so ASan never sees it, but
# UBSan's pointer-overflow check stops on the first blank line of any INI file.
# That one check is off for the libeasysave objects; the rest stays on.
INIFL="-fno-sanitize=pointer-overflow"
INI_OBJS=()
for s in retail/arm9/libeasysave/source/ini/*.cpp; do
  o="$O/ini_$(basename "$s" .cpp).o"
  $CXX $CFL $INIFL -D__getline=getline -Iretail/arm9/libeasysave/include -c "$s" -o "$o"
  INI_OBJS+=("$o")
done
$CXX $CFL -Iretail/arm9/libeasysave/include -c "$M/harnesses/fuzz_ini.cpp" -o "$O/fuzz_ini.o"
link fuzz_ini "$CXX" "$O/fuzz_ini.o" "${INI_OBJS[@]}"

# lzx
$CC $CFL -I"$M/stub" -Iretail/arm9/include -c retail/arm9/source/lzx.c -o "$O/lzx.o"
$CC $CFL -c "$M/harnesses/fuzz_lzx.c" -o "$O/fuzz_lzx.o"
link fuzz_lzx "$CC" "$O/fuzz_lzx.o" "$O/lzx.o"

# nitrofs. nitroFSDirOpen computes `dirpath = cptr + 1` with cptr == NULL after
# the last path component and never uses the result (the loop then exits), which
# UBSan's pointer-overflow check reports on every sub-directory lookup; that one
# check is off for nitrofs.c only.
$CC $CFL -fno-sanitize=pointer-overflow -I"$M/stub_nitrofs" -I"$M/stub" -Iretail/arm9/include -Iretail/common/include \
  -c retail/arm9/source/nitrofs.c -o "$O/nitrofs.o"
$CC $CFL -I"$M/stub_nitrofs" -I"$M/stub" -Iretail/arm9/include \
  -c "$M/harnesses/fuzz_nitrofs.c" -o "$O/fuzz_nitrofs.o"
link fuzz_nitrofs "$CC" "$O/fuzz_nitrofs.o" "$O/nitrofs.o" "$O/tonccpy_host.o"

# lzss.c: upstream's own CLI tool. Its main() is renamed (-Dmain=) and the
# harness calls the tool's own per-file entry points, LZS_Decode / LZS_Encode,
# on a scratch file; it only exit()s on file I/O errors and on sizes outside
# the bounds Load() is given, which the harness rejects up front.
$CC $CFL -Dmain=lzss_tool_main -c lzss.c -o "$O/lzss.o"
$CC $CFL -c "$M/harnesses/fuzz_lzss.c" -o "$O/fuzz_lzss_decode.o"
$CC $CFL -DLZSS_ENCODE -c "$M/harnesses/fuzz_lzss.c" -o "$O/fuzz_lzss_encode.o"
link fuzz_lzss_decode "$CC" "$O/fuzz_lzss_decode.o" "$O/lzss.o"
link fuzz_lzss_encode "$CC" "$O/fuzz_lzss_encode.o" "$O/lzss.o"

# Test build (normal flags, no sanitizers) for mayhem/test.sh: the lzss tool and
# known-answer drivers over the same FAT / LZX / NitroFS / INI sources.
T="$O/test"; mkdir -p "$T"
TF="-O2 $COVERAGE_FLAGS"
$CC $TF lzss.c -o "$M/lzss_test"
eval $CC $TF -fno-sanitize=all "-D'target(x)='" -I"$M/stub" -Iretail/common/include -Iretail/common/include_fat \
  -c retail/common/source/my_fat.c -o "$T/my_fat.o"
$CC $TF -I"$M/stub" -I"$M/harnesses" -Iretail/common/include -Iretail/common/include_fat \
  -c "$M/harnesses/selftest.c" -o "$T/selftest.o"
$CC $TF -I"$M/stub" -Iretail/arm9/include -c retail/arm9/source/lzx.c -o "$T/lzx.o"
$CC $TF -I"$M/stub_nitrofs" -I"$M/stub" -Iretail/arm9/include -Iretail/common/include \
  -c retail/arm9/source/nitrofs.c -o "$T/nitrofs.o"
$CC $TF -I"$M/stub_nitrofs" -I"$M/stub" -Iretail/arm9/include -c "$M/harnesses/selftest_nitro.c" -o "$T/selftest_nitro.o"
$CC $TF -c "$M/harnesses/tonccpy_host.c" -o "$T/tonccpy.o"
$CC $TF "$T/selftest.o" "$T/selftest_nitro.o" "$T/my_fat.o" "$T/lzx.o" "$T/nitrofs.o" "$T/tonccpy.o" -o "$M/selftest"
$CXX $TF -D__getline=getline -Iretail/arm9/libeasysave/include "$M/harnesses/selftest_ini.cpp" \
  retail/arm9/libeasysave/source/ini/*.cpp -o "$M/selftest_ini"
echo "build.sh: done"
