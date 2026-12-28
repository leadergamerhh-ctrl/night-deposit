#include "Player/NRGameMode.h"
#include "Heist/NRHud.h"
#include "Player/NRThief.h"

ANRGameMode::ANRGameMode()
{
	DefaultPawnClass = ANRThief::StaticClass();
	HUDClass = ANRHud::StaticClass();
}
