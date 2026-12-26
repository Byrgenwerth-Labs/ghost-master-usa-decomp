#!/bin/bash
# selftest.sh -- test the tools. Run it in WSL: wsl.exe -e bash tools/selftest.sh
#
# Each part prints its own result; the exit code is 0 when all of them pass.
#
#   rules --test    the rule checker must give exactly the findings that the examples in tools/tests/rules ask for: `//! R17 match, R7` at the end of a line.
#                   It needs build/bin/match as well, because some findings depend on what the compiler makes of an example
#   declarations    compare.py and match must report exactly the variables that tools/tests/declare asks for: `//! DECLARE NAME: what is wrong`. good/ has the
#                   original's static members, planted/ has them with another size, an initial value and one too many
#   extra           a header's inline or template function that our object has code for and the original's file doesn't must be reported: tools/tests/extra has one
#   constants       a text that nothing in the file refers to has to be in the game: it is in good/ of tools/tests/constants, and planted/ has another one
#   values          match must report exactly the initial values that only one of the two has: `//! VALUE NAME: what is wrong` in tools/tests/values. good/ has
#                   an object whose constructor the compiler makes, which must not be reported
#   marks           a function with a static object must match: the compiler's mark that its constructor has run has no record
#   moves           an address whose upper half gets into its register by a `move`: tools/tests/moves must match, and with another number in the
#                   `addiu` behind the `move` of the original that instruction alone must be reported
#   places          places.py must find an empty arm and a switch whose cases only break where `//! PLACE` in tools/tests/places says
ROOT=$(cd "$(dirname "$0")/.." && pwd)
make -s -C "$ROOT/tools" ../build/bin/match ../build/bin/rules || exit 2
cd "$ROOT" || exit 2
failed=0
build/bin/rules --test || failed=1

found() { tr -d '\r' | sed -n 's/^  DECLARE [^ ]* *//p' | sort; }
checked=0
for part in good planted; do
    folder=tools/tests/declare/$part
    want=$(grep -rh '//! DECLARE ' $folder | tr -d '\r' | sed 's/.*\/\/! DECLARE //' | sort)
    for tool in compare.py match; do
        if [ $tool = match ]; then have=$(build/bin/match -s $folder 2>&1 | found); else have=$(HH_SRC=$folder HH_BUILD=build/selftest/$part python3 tools/compare.py 2>&1 | found); fi
        if [ "$have" != "$want" ]; then
            echo "$tool on $folder: expected (<) and found (>)"
            diff <(echo "$want") <(echo "$have")
            failed=1
        fi
    done
    checked=$((checked + $(grep -rh '//! DECLARE ' $folder | wc -l)))
done
[ $failed = 0 ] && echo "$checked planted declarations, by compare.py and by match: all as expected"

extra=0
folder=tools/tests/extra
want=$(grep -rh '//! EXTRA ' $folder | tr -d '\r' | sed 's/.*\/\/! EXTRA //')
for tool in compare.py match; do
    if [ $tool = match ]; then have=$(build/bin/match -s $folder 2>&1); else have=$(HH_SRC=$folder HH_BUILD=build/selftest/extra python3 tools/compare.py 2>&1); fi
    have=$(tr -d '\r' <<< "$have" | sed -n 's/^  EXTRA *[^ ]* \([^ ]*\) .*/\1/p')
    [ "$have" = "$want" ] || { echo "$tool on $folder: found '$have', expected '$want'"; extra=1; }
done
[ $extra = 0 ] && echo "a header's function that the original's file has no code of: reported, by compare.py and by match" || failed=1

constants=0
for part in good planted; do
    folder=tools/tests/constants/$part
    want=$(grep -rh '//! CONSTANTS ' $folder | tr -d '\r' | sed 's/.*\/\/! CONSTANTS //')
    for tool in compare.py match; do
        if [ $tool = match ]; then have=$(build/bin/match -s $folder 2>&1); else have=$(HH_SRC=$folder HH_BUILD=build/selftest/constants_$part python3 tools/compare.py 2>&1); fi
        have=$(tr -d '\r' <<< "$have" | sed -n 's/^  CONSTANTS [^ ]* *//p')
        [ "$have" = "$want" ] || { echo "$tool on $folder: found '$have', expected '$want'"; constants=1; }
    done
done
[ $constants = 0 ] && echo "a text that nothing refers to: the game's passes, another one is reported, by compare.py and by match" || failed=1

values=0
for part in good planted; do
    folder=tools/tests/values/$part
    want=$(grep -rh '//! VALUE ' $folder | tr -d '\r' | sed 's/.*\/\/! VALUE //' | sort)
    have=$(build/bin/match -s $folder 2>&1 | tr -d '\r' | sed -n 's/^  VALUE *[^ ]* *//p' | sort)
    [ "$have" = "$want" ] || { echo "match on $folder: found '$have', expected '$want'"; values=1; }
done
[ $values = 0 ] && echo "initial values that only one of the two has: reported by match, and nothing for an object with a constructor" || failed=1

marks=0
folder=tools/tests/marks
for tool in compare.py match; do
    if [ $tool = match ]; then have=$(build/bin/match -a -s $folder 2>&1); else have=$(HH_SRC=$folder HH_BUILD=build/selftest/marks python3 tools/compare.py 2>&1); fi
    grep -q '^  MATCH .* get_rand_plus_minus__' <<< "$have" || { echo "$tool on $folder: get_rand_plus_minus doesn't match"; marks=1; }
done
[ $marks = 0 ] && echo "the mark of a static with a constructor: found in the original, by compare.py and by match" || failed=1

moves=0
name=level_init_summoners_folly__Fv
folder=build/selftest/moves
mkdir -p $folder/src && (cd src && find . -name '*.h' -exec cp --parents {} "$ROOT/$folder/src/" \;) && cp -r tools/tests/moves/. $folder/src/
python3 tools/tests/other_word.py 1DF9F8 26527954 $folder/other.elf || moves=1
for tool in compare.py match; do
    for exe in "" $folder/other.elf; do
        [ -n "$exe" ] && export HH_EXE=$exe
        if [ $tool = match ]; then have=$(build/bin/match -s $folder/src GhostMaster/Game/LevelInit.cpp 2>&1 | grep "$name")
        else have=$(HH_SRC=$folder/src HH_BUILD=$folder/obj python3 tools/compare.py --diff $name 2>&1 | grep "$name\|^\*"); fi
        unset HH_EXE
        case "$exe $tool" in
        " match")      grep -q "^  MATCH " <<< "$have" ;;
        " compare.py") grep -q "$name: match" <<< "$have" ;;
        *" match")     grep -q "^  DIFFERS .*(1 of 972 instructions)" <<< "$have" ;;
        *)             [ "$(grep -c '^\*' <<< "$have")" = 1 ] && grep -q '^\*  658 .*original at 0x317954' <<< "$have" ;;
        esac || { echo "$tool with ${exe:-the original}: $have"; moves=1; }
    done
done
rm -f build/selftest/moves/other.elf
[ $moves = 0 ] && echo "an upper half that a \`move\` copies: the right address matches, a wrong one is reported, by compare.py and by match" || failed=1

# functions of src/ with something special in their addresses: they match, and with one number of the original changed that instruction alone is reported
special() {      # NAME FILE ADDRESS WORD INSTRUCTIONS PLACE: at ADDRESS, PLACE bytes behind the function's start, the changed original has WORD
    local folder=build/selftest/special exe one two bad=0
    mkdir -p $folder && python3 tools/tests/other_word.py $3 $4 $folder/other.elf || return 1
    for exe in "" $folder/other.elf; do
        [ -n "$exe" ] && export HH_EXE=$exe
        one=$(build/bin/match $2 2>&1 | grep " $1"); two=$(python3 tools/compare.py --diff $1 2>&1 | grep "$1\|^\*")
        unset HH_EXE
        if [ -z "$exe" ]; then grep -q "^  MATCH " <<< "$one" && grep -q "$1: match" <<< "$two"
        else grep -q "^  DIFFERS .*(1 of $5 instructions)" <<< "$one" && [ "$(grep -c '^\*' <<< "$two")" = 1 ] && grep -q "^\* *$6 " <<< "$two"; fi || { echo "with ${exe:-the original}: $one; $two"; bad=1; }
    done
    rm -f build/selftest/special/other.elf
    return $bad
}
special execute__5Panel GhostMaster/Game/Panel.cpp 1F77CC 3C080029 3340 263c &&
    echo "an upper half that no instruction reads: the right one matches, a wrong one is reported, by compare.py and by match" || failed=1
special build_world_dma__9RenderMgri GhostMaster/PS2/T_Managers/RenderMgr.cpp 216770 8F82B660 414 58 &&
    echo "a static with a destructor, whose function __tcf_0 stands in front of its own: its mark is found, a wrong one is reported, by compare.py and by match" || failed=1
special get_mesh_first_vert__FP7TriMesh GhostMaster/Shared/Managers/BaseRenderMgr.cpp 102A74 8F82B494 33 c &&
    echo "a mark at the address of _fbss, a mark of the linker without a size: found, a wrong one is reported, by compare.py and by match" || failed=1

folder=tools/tests/places
want=$(grep -rh '^//! PLACE ' $folder | tr -d '\r' | sed 's/^\/\/! PLACE //')
have=$(HH_SRC=$folder HH_BUILD=build/selftest/places python3 tools/places.py GhostMaster/Shared/AI/AIHuman.cpp 2>&1 | tr -d '\r' | grep -v '^compiled ')
if [ "$have" = "$want" ]; then echo "places without effect: places.py finds them at their addresses"; else echo "places.py on $folder: found '$have', expected '$want'"; failed=1; fi
exit $failed
