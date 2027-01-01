#include "CityHud.h"

#include "CityCapture.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "HAL/PlatformApplicationMisc.h"

void ACityHud::DrawHUD()
{
	Super::DrawHUD();
	if (ACityCapture::IsRequested() || !GEngine)
	{
		return;
	}
	UFont* Font = GEngine->GetMediumFont();
	const auto DrawLine = [this, Font](const FString& Text, float Y, float Scale, const FLinearColor& Colour, bool bCentre)
	{
		float Width = 0.f;
		float Height = 0.f;
		GetTextSize(Text, Width, Height, Font, Scale);
		const float X = bCentre ? (Canvas->ClipX - Width) * 0.5f : 24.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 10.f, Y - 6.f, Width + 20.f, Height + 12.f);
		DrawText(Text, Colour, X, Y, Font, Scale);
	};
	DrawLine(TEXT("Move: WASD or arrows   Rotate: Q and E   Tilt: R and F   Rotate and tilt: drag with middle mouse, or Alt and left mouse   Zoom: wheel   Faster: Shift   Quit: Alt+F4"),
		Canvas->ClipY - 44.f, 1.f, FLinearColor::White, false);
	if (!FPlatformApplicationMisc::IsThisApplicationForeground())
	{
		DrawLine(TEXT("Click here to use the keyboard"), Canvas->ClipY * 0.45f, 2.f, FLinearColor(1.f, 0.82f, 0.35f), true);
	}
}
