Version 1 of the job in Unreal, stopped half way. Nothing in this folder is compiled: the names end in .txt so that Unreal leaves them alone.

NRHeistDirector.h was rewritten (nights, city memory, sounds, reading, hints), NRHeistDirector.cpp and NRHud.cpp still belong to the older header.
Together they cannot compile: about 35 of the functions in the header have no body. The header also keeps rules in TUniquePtr of types it only names;
Unreal's generated code may ask for the whole type there. TSharedPtr, as in Trial/, has no such trouble.

Who goes on with it: take the .txt off, finish the director, give ANRThief back its calls to it (git show 1dbf680:Source/NickelRain/Player/NRThief.cpp)
and name ANRHud in NRGameMode.cpp. NRCity.h stays where it was; the tests of the rules use it.
