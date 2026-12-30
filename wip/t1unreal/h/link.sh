#!/bin/bash
cd "$(dirname "$0")"; P=$1; T=tree$P; O=obj${P}_open; W=/tmp/claude-0/s/936695750120/scratchpad/t1unreal/repo; [ "$P" = 3 ] && W=/tmp/claude-0/s/936695750120/scratchpad/phase3_tree
[ "$2" = bot -o ! -f $O/bot.o ] && { nice clang++ -std=c++20 -O2 -w -include prelude.h -I$T -I$T/Core -I$W/Web -I$W/Tests -I$W/Source/NickelRain/Tests/plain -I/tmp/claude-0/s/936695750120/scratchpad/t1unreal/repo/Source/NickelRain/Tests/plain -c bot.cpp -o $O/bot.o || exit 1; }
nice clang++ -std=c++20 -O1 -g1 -w -include prelude.h -I$T -Istub -I. -c play.cpp -o $O/play.o || exit 1
clang++ $O/*.o -o play$P && echo linked play$P
