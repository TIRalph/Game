#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NinjaHUD.generated.h"

/** HUD simples desenhado no Canvas: mira, chakra, investida, alvos e controles. */
UCLASS()
class NINJAVILA_API ANinjaHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
