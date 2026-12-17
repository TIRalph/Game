#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NinjaGameMode.generated.h"

/**
 * Modo de jogo padrão do projeto (definido em Config/DefaultEngine.ini).
 * Se o nível não tiver uma vila, cria uma; se não tiver PlayerStart, cria um no portão.
 * Assim qualquer nível vazio já vira jogável ao apertar Play.
 */
UCLASS()
class NINJAVILA_API ANinjaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANinjaGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};
