#include "NinjaGameMode.h"
#include "NinjaCharacter.h"

ANinjaGameMode::ANinjaGameMode()
{
	DefaultPawnClass = ANinjaCharacter::StaticClass();
}
