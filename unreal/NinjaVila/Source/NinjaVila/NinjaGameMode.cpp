#include "NinjaGameMode.h"
#include "NinjaCharacter.h"
#include "NinjaHUD.h"
#include "VillageGenerator.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"

ANinjaGameMode::ANinjaGameMode()
{
	DefaultPawnClass = ANinjaCharacter::StaticClass();
	HUDClass = ANinjaHUD::StaticClass();
}

void ANinjaGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AVillageGenerator* Village = nullptr;
	for (TActorIterator<AVillageGenerator> It(World); It; ++It)
	{
		Village = *It;
		break;
	}
	if (!Village)
	{
		Village = World->SpawnActor<AVillageGenerator>(AVillageGenerator::StaticClass(), FTransform::Identity, Params);
	}

	bool bHasPlayerStart = false;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		bHasPlayerStart = true;
		break;
	}
	if (!bHasPlayerStart && Village)
	{
		World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), Village->GetPlayerSpawnTransform(), Params);
	}
}
