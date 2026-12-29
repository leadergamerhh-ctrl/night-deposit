#include "Player/NRGameMode.h"
#include "Player/NRThief.h"

ANRGameMode::ANRGameMode()
{
	DefaultPawnClass = ANRThief::StaticClass();
}
