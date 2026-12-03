#!/bin/sh
# Builds Emu6802.exe with Open Watcom 2 on macOS or Linux.
# Needs WATCOM (an Open Watcom 2 install) and PMODEW (a folder with PMODE/W's pmodew.exe).
set -eu
: "${WATCOM:?set WATCOM to an Open Watcom 2 install}"
: "${PMODEW:?set PMODEW to the folder holding pmodew.exe from PMODE/W}"
case "$(uname -s)" in
    Darwin) bin=bino64 ;;
    *) bin=binl64 ;;
esac
export PATH="$WATCOM/$bin:$PATH" INCLUDE="$WATCOM/h"
out="${1:-build}"
mkdir -p "$out"
cp ./*.CPP ./*.H "$PMODEW/pmodew.exe" "$out/"
cd "$out"
# -zf keeps Watcom 11's for-loop scoping, which the source relies on.
for f in MC6802 PROCESA DPMI; do wpp386 -q -zf -bt=dos -ot "$f.CPP"; done
wlink option quiet system pmodew file MC6802,PROCESA,DPMI name Emu6802.exe
echo "built $out/Emu6802.exe; run 'pmwsetup /B0 Emu6802.exe' in DOS to drop the PMODE/W banner"
