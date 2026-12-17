#include "NinjaHUD.h"
#include "NinjaCharacter.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void ANinjaHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	const ANinjaCharacter* Ninja = Cast<ANinjaCharacter>(GetOwningPawn());
	if (!Ninja)
	{
		return;
	}

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	const float ScreenW = Canvas->ClipX;
	const float ScreenH = Canvas->ClipY;
	const FLinearColor White(1.f, 1.f, 1.f, 0.9f);
	const FLinearColor Shade(0.f, 0.f, 0.f, 0.5f);

	// Mira
	DrawRect(White, ScreenW * 0.5f - 1.f, ScreenH * 0.5f - 8.f, 2.f, 16.f);
	DrawRect(White, ScreenW * 0.5f - 8.f, ScreenH * 0.5f - 1.f, 16.f, 2.f);

	// Chakra
	const float BarX = 40.f;
	const float BarY = ScreenH - 70.f;
	const float BarW = 320.f;
	const float Ratio = Ninja->GetMaxChakra() > 0.f ? Ninja->GetChakra() / Ninja->GetMaxChakra() : 0.f;
	DrawRect(Shade, BarX - 3.f, BarY - 3.f, BarW + 6.f, 28.f);
	DrawRect(FLinearColor(0.1f, 0.55f, 1.f, 0.9f), BarX, BarY, BarW * FMath::Clamp(Ratio, 0.f, 1.f), 22.f);
	DrawText(TEXT("CHAKRA"), White, BarX, BarY - 26.f, Font, 1.f);

	// Investida
	const float DashY = BarY + 30.f;
	DrawRect(Shade, BarX - 3.f, DashY - 3.f, 160.f + 6.f, 14.f);
	DrawRect(FLinearColor(1.f, 0.75f, 0.2f, 0.9f), BarX, DashY, 160.f * Ninja->GetDashReadyRatio(), 8.f);

	if (Ninja->IsClimbing())
	{
		DrawText(TEXT("Escalando (Espaco: pulo de parede)"), White, BarX + BarW + 30.f, BarY, Font, 1.f);
	}

	DrawText(FString::Printf(TEXT("Alvos atingidos: %d"), Ninja->GetTargetHits()), White, ScreenW - 260.f, 40.f, Font, 1.f);

	if (Ninja->ShouldShowHelp())
	{
		static const TCHAR* Lines[] = {
			TEXT("WASD mover   |   Mouse camera"),
			TEXT("Espaco pular (2x = pulo duplo)"),
			TEXT("Shift corrida ninja"),
			TEXT("Correndo ou no ar contra a parede: escala com chakra"),
			TEXT("Q investida   |   Botao esquerdo: kunai"),
			TEXT("R voltar ao portao   |   H esconder ajuda"),
		};
		float Y = 40.f;
		DrawRect(Shade, 30.f, 30.f, 470.f, 24.f * UE_ARRAY_COUNT(Lines) + 16.f);
		for (const TCHAR* Line : Lines)
		{
			DrawText(Line, White, 40.f, Y, Font, 1.f);
			Y += 24.f;
		}
	}
}
