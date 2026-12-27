#!/bin/bash
# planted.sh -- plant mistakes in a copy of this project, and see whether tools/rules.c and tools/compare.py report them. Run it in WSL; tools/selftest.sh does.
#
# The examples of tools/tests/rules can't show everything: they are code of another game, which wasn't optimised. This is about assembly, the places of
# config/proposed.csv and config/accepted.csv, the macros and registers that only some functions may use, `volatile`, the order of the functions, addresses in two halves, texts and tables.
# Each case changes one thing in the copy, runs one tool, looks for one message, and puts everything back.
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
EXE=$(sed -n 's/.*"exe": *"\([^"]*\)".*/\1/p' "$ROOT/config/game.json")
[ -f "$ROOT/orig/$EXE" ] || { echo "planted.sh: no $EXE in orig/"; exit 2; }
T=$(mktemp -d /tmp/gg-planted.XXXXXX) || exit 2
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/orig" "$T/build/bin" "$T/kept" && cp -r "$ROOT/config" "$ROOT/include" "$ROOT/src" "$ROOT/tools" "$T/" && cp "$ROOT/orig/$EXE" "$T/orig/" &&
    { [ ! -d "$ROOT/build/obj" ] || cp -r "$ROOT/build/obj" "$T/build/"; } && make -s -j 8 -C "$T/tools" 2>/dev/null || exit 2
cd "$T" || exit 2
GLOBAL=Core/game/snd/src/ps2_snd_EE_global.c TIMER=Core/game/timer/src/timer.c COUNTER=Core/game/timer/src/ps2_timer.c HEADER=Core/game/maths/inc/ps2_vecmat.h
COLLISION=Core/game/collision/src/Collision.c
PROPOSED=config/proposed.csv ACCEPTED=config/accepted.csv
bad=0 cases=0

# expect NAME PATTERN COMMAND...: the output of COMMAND must have a line that fits PATTERN, or with "none PATTERN" must not have one
expect() {
    local name=$1 want=$2 out no=; shift 2
    [ "$want" != "${want#none }" ] && no=1 && want=${want#none }
    out=$("$@" 2>&1); cases=$((cases + 1))
    if grep -q -- "$want" <<< "$out"; then found=1; else found=; fi
    if [ "$found" = "$no" ]; then
        bad=$((bad + 1)); echo "FAILED: $name: ${no:+not }wanted: $want"; grep '\[match\]\|CONSTANTS\|rror\|not in\|needs four' <<< "$out" | head -5 | cut -c1-250
    fi
}
# plant NAME FILE PERL PATTERN COMMAND...: change FILE with a perl expression first; it must change something
plant() {
    local name=$1 f=$2 change=$3; shift 3
    mkdir -p "kept/$(dirname "$f")"; cp "$f" "kept/$f"
    perl -0777 -i -pe "$change" "$f"
    if cmp -s "$f" "kept/$f"; then bad=$((bad + 1)); echo "FAILED: $name: nothing was planted in $f"; else expect "$name" "$@"; fi
    cp "kept/$f" "$f"
}
# upper ADDRESS VALUE: the upper half that the lui at ADDRESS of the original loads, or the number of an addiu
upper() {
    python3 - "orig/$EXE" "$1" "$2" <<'END'
import struct, sys
path, address, value = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
with open(path, "r+b") as f:
    d = f.read()
    table, n = struct.unpack_from("<I", d, 28)[0], struct.unpack_from("<H", d, 44)[0]
    for kind, offset, start, _p, size in (struct.unpack_from("<5I", d, table + 32 * i) for i in range(n)):
        if kind == 1 and start <= address < start + size:
            f.seek(address - start + offset)
            f.write(struct.pack("<H", value))
END
}
rules() { build/bin/rules "$@"; }
ASM='static inline void Snd_Invented(float *p)    \/\/ our name\n{\n    __asm__("lqc2 \$vf1, 0(%0)\\n sqc2 \$vf1, 0(%0)" : : "r"(p));\n}\n\n'
END='s/(void Timer_Term\(void\)\n\{\n.*?)(\n\}\n)/$1\n    '                                          # one more statement at the end of Timer_Term

expect "as it is" 'functions: 0 \[match\]' rules $GLOBAL $TIMER $COUNTER $COLLISION

echo "assembly"
plant "an invented inline function of a .c file" src/$GLOBAL "s/(?=\/\*\n=+\nSnd_SetGlobalMode\n)/$ASM/" 'Snd_Invented: R18 \[match\]' rules $GLOBAL
plant "assembly that C could give" src/$TIMER "$END"'__asm__("nop");$2/s' 'Timer_Term: R18 \[match\]' rules $TIMER
plant "the same on the list of proposed places" src/$TIMER "$END"'__asm__("nop");$2/s; system q(echo "Timer_Term,asm,,planted" >> config/proposed.csv)' "Timer_Term: R18 advisory.*waits for a decision" rules $TIMER
sed -i '/planted$/d' $PROPOSED
plant "a function of the header that isn't on a list" $ACCEPTED 's/Mat44_Mul,asm[^\n]*\n//' 'Mat44_Mul: R18 \[match\]' rules $HEADER
expect "the header as it is" 'none R18 \[match\]' rules $HEADER
expect "the header's assembly" ' 0 pieces with a difference' python3 tools/inline_asm.py
plant "another instruction in the header" src/$HEADER 's/(void Mat44_Mul.*?vmaddw\.xyzw +vf16, )vf23/$1vf22/s' ' 1 pieces with a difference' python3 tools/inline_asm.py

echo "code that gives nothing"
plant "an unread local" src/$TIMER 's/(void Timer_Term\(void\)\n\{\n)/$1    u32 other;\n\n    other = gTimer.time;    \/\/ unused\n/' 'Timer_Term: R17 \[match\] local other' rules $TIMER
plant "an empty if" src/$TIMER "$END"'if (gTimer.time) {\n    }$2/s' 'Timer_Term: R17 \[match\] empty if' rules $TIMER
for list in $PROPOSED $ACCEPTED; do
    plant "code behind a return where nothing shows it ($list)" src/$TIMER "$END"'return;    \/\/ the rest is never reached\n\n    gTimer.time = 0;$2/s; system q(echo "Timer_Term,return,,planted" >> '"$list"')' 'Timer_Term: R17 \[match\].*the same without it' rules $TIMER
    sed -i '/planted$/d' $list
    plant "an entry that nothing needs ($list)" $list 's/\z/Timer_Term,unread,i,planted\n/' "Timer_Term: R17 \[match\] $list has" rules $TIMER
    plant "an entry for a function that the game hasn't got ($list)" $list 's/\z/Timer_Invented,unread,i,planted\n/' 'needs four fields' rules $TIMER
done
plant "an empty macro that isn't on a list" src/$TIMER 's/(#include "common\.h"\n)/$1#define NOTHING() while (0) { }\n/; '"$END"'NOTHING();$2/s' 'Timer_Term: R17 \[match\] a macro that gives an empty loop' rules $TIMER
plant "a volatile local" src/$TIMER 's/(void Timer_Init\(u32 vidMode\)\n\{\n)    u32 i;/$1    volatile u32 i;    \/\/ volatile: planted/' 'Timer_Init: R17 \[match\] volatile local' rules $TIMER

echo "registers, macros and volatile"
plant "a register in a function that isn't on the list" src/$TIMER "$END"'*D2_CHCR = 0;$2/s' 'Timer_Term: R17 \[match\] D2_CHCR: only the functions' rules $TIMER
plant "... and one that a function of its header may use" src/$TIMER "$END"'*T1_COUNT = 0;$2/s' 'Timer_Term: R17 \[match\] T1_COUNT: only the functions' rules $TIMER
plant "sync.l in such a function" src/$TIMER "$END"'SYNC();$2/s' 'Timer_Term: R17 \[match\] SYNC: only the functions' rules $TIMER
plant "... which is assembly without an entry, too" src/$TIMER "$END"'SYNC();$2/s' 'Timer_Term: R18 \[match\]' rules $TIMER
plant "a register by its address" src/$TIMER "$END"'*(volatile u32 *) 0x1000A000 = 0;$2/s' 'Timer_Term: R17 \[match\] volatile' rules $TIMER
plant "a macro of the file's own around a register" src/$TIMER 's/(#include "common\.h"\n)/$1#define KICK() (*D2_CHCR = 0)\n/' 'R17 \[match\] D2_CHCR outside a function' rules $TIMER
plant "a volatile variable with a note that isn't on the list" src/$TIMER 's/\nsTimer gTimer;/\nvolatile sTimer gTimer;    \/\/ volatile: planted/' 'R17 \[match\] volatile gTimer: config' rules $TIMER
plant "an entry whose name its function doesn't use" $ACCEPTED 's/\z/Timer_Term,uses,D2_CHCR,planted\n/' "Timer_Term: R17 \[match\] $ACCEPTED has D2_CHCR" rules $TIMER
plant "an entry that names the file, too" $ACCEPTED 's/\z/Core\/game\/timer\/src\/timer.c:Timer_Term,unread,i,planted\n/' "Timer_Term: R17 \[match\] $ACCEPTED has" rules $TIMER
plant "... and the wrong one" $ACCEPTED 's/\z/Core\/game\/timer\/src\/ps2_timer.c:Timer_Term,unread,i,planted\n/' 'needs four fields' rules $TIMER
expect "the registers of a function on the list" 'none R17 \[match\]' rules $COUNTER
plant "... without its entry" $ACCEPTED 's/PlatformTimer_Init,uses[^\n]*\n//' 'PlatformTimer_Init: R17 \[match\] T1_COUNT: only the functions' rules $COUNTER
plant "a header's function without its entry" $ACCEPTED 's/Timer_Update,uses[^\n]*\n//' 'Timer_Update: R17 \[match\] ' rules Core/game/timer/inc/ps2_timer.h
expect "a function with registers matches" 'MATCH .*PlatformTimer_Init' build/bin/match PlatformTimer_Init

plant "a loop that never runs, without its entry" $ACCEPTED 's/Ptl_UpdateRuntimeLightInfo,loop[^\n]*\n//' 'Ptl_UpdateRuntimeLightInfo: R17 \[match\] a loop that never runs' rules Arden/game/PORTALS/src/Ptl_RTLighting.c
plant "a loop that never runs in a function that isn't on the list" src/Arden/game/PORTALS/src/Ptl_LinkedList.c 's/(\n    return )/\n    while (0) {\n    }\n$1/' 'R17 \[match\] a loop that never runs' rules Arden/game/PORTALS/src/Ptl_LinkedList.c

plant "one of two enumerations with the same name isn't the recorded one" src/Arden/game/Dbg/src/Dbg_menu_ai.c 's/PAGE_AI_SHOW_BEHAVIOURS = 3/PAGE_AI_SHOW_BEHAVIOUR = 3/; s/PAGE_AI_SHOW_BEHAVIOURS:/PAGE_AI_SHOW_BEHAVIOUR:/g' 'R1 \[match\] enum _eMenuDebug is also defined in' rules Arden/game/Dbg/src/Dbg_menu_ai.c

echo "order, addresses, texts and tables"
plant "two functions in the wrong order" src/$COLLISION 's/(\/\*\n=+\nCol_PtInAABB\n.*?\n\}\n)\n(\/\*\n=+\nCol_PtInOBB\n.*?\n\}\n)/$2\n$1/s' 'Col_PtInAABB: R15 .*stands after Col_PtInOBB' rules $COLLISION
for tool in "python3 tools/compare.py" "build/bin/match Timer_Init"; do
    expect "an address in two halves: $tool" 'MATCH .*Timer_Init$' $tool
    upper 189DC0 40
    expect "the upper half of another address: $tool" 'DIFFERS.*Timer_Init ' $tool
    upper 189DC0 3F
done
for tool in "python3 tools/compare.py" "build/bin/match spect_decomp"; do
    expect "a loop with three halves: $tool" 'MATCH .*spect_decomp' $tool
    for at in 174434 1745D0 1749CC; do
        upper $at 30
        expect "another address at $at: $tool" 'DIFFERS.*spect_decomp' $tool
        upper $at 2F
    done
done
expect "put back" 'none DIFFERS' python3 tools/compare.py
for tool in "python3 tools/compare.py" "build/bin/match $TIMER"; do
    plant "a letter of a text: $tool" src/$TIMER 's/number invalid/number invalit/' 'DIFFERS.*Timer_InitSection' $tool
done
for tool in "python3 tools/compare.py" "build/bin/match $COUNTER"; do
    plant "the last place of a float: $tool" src/$COUNTER 's/0\.06355562f/0.06355563f/' 'DIFFERS.*PlatformTimer_Init' $tool
done
for tool in "python3 tools/compare.py" "build/bin/match $COLLISION"; do
    plant "a number in a table: $tool" src/$COLLISION 's/\{ 73, /{ 74, /' '\(DECLARE\|VALUE\|DIFFERS\).*gOBBHier\|DIFFERS.*OBBHier' $tool
    plant "a member of the same type: $tool" src/$COLLISION 's/(BOOL Col_PtInAABB.*?)pBox->h\.y/$1pBox->h.z/s' 'DIFFERS.*Col_PtInAABB ' $tool
done
for tool in "python3 tools/compare.py" "build/bin/match Arden/game/shell/src/main.c"; do
    plant "a variable with another value: $tool" src/Arden/game/shell/src/main.c 's/CONTROL_CHARACTER/CONTROL_CAMERA/' '\(VALUE\|DECLARE\).*gControl' $tool
done
plant "a header is missing whose constants nothing uses" src/Arden/game/GameObj/src/obj_point.c 's/#include "Core\/game\/maths\/inc\/ps2_vecmat.h"\n//' 'CONSTANTS .*obj_volume.c .*bytes are missing at the end, before .*obj_point.c' python3 tools/compare.py
plant "the same between files that only their neighbours place" src/Core/game/rdr2/src/ps2_rdr_sprite.c 's/#include "Core\/game\/maths\/inc\/ps2_vecmat.h"\n//' 'CONSTANTS .*ps2_rdr_.* are missing at the end' python3 tools/compare.py
plant "a file isn't complete, so those behind it are placed from the other side, up to one that starts at a multiple of 16" src/Core/game/rdr2/src/ps2_rdr_font.c 's/\/\*\n=+\nRdr_FntStrlen\n.*//s' 'none CONSTANTS .*ps2_rdr_' python3 tools/compare.py
plant "a header too many" src/Core/game/mem/src/mem.c 's/#include "common.h"\n/#include "common.h"\n#include "Core\/game\/maths\/inc\/ps2_vecmat.h"\n/' 'CONSTANTS .*\(mem.c\|res.c\) ' python3 tools/compare.py
plant "a variable that is missing, which only compare.py reports" src/Arden/game/shell/src/main.c 's/char gCmdLineParams\[[^\n]*\n//' 'DECLARE.*gCmdLineParams: the original defines it' python3 tools/compare.py
plant "a variable without its value, which only match reports" src/Arden/game/shell/src/main.c 's/gLevel = 0;/gLevel;/' 'VALUE.*gLevel' build/bin/match Arden/game/shell/src/main.c
echo "$cases planted cases, $bad not as expected"
[ $bad = 0 ]
