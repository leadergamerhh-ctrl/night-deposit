cd /tmp/claude-0/s/936695750120/scratchpad/t1unreal/hr; W=/tmp/claude-0/s/936695750120/scratchpad/t1unreal/repo; O=obj_open
nice clang++ -std=c++20 -O2 -w -include prelude.h -Itree -Itree/Core -I$W/Web -I$W/Source/NickelRain/Tests/plain -c bot.cpp -o $O/bot.o || exit 1
nice clang++ -std=c++20 -O1 -g1 -w -include prelude.h -Itree -Istub -I. -c t1play.cpp -o $O/play.o || exit 1
clang++ $O/*.o -o t1play && echo linked
