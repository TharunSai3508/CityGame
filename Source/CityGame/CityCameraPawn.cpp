#include "CityCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "CityTierAsset.h"
#include "CityTierSubsystem.h"
#include "Engine/GameInstance.h"

ACityCameraPawn::ACityCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetFieldOfView(60.f);
	RootComponent = Camera;
	ApplyView();
}

void ACityCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	double HalfMapSize = 100000.0;
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		const UCityTierSubsystem* Tiers = GameInstance->GetSubsystem<UCityTierSubsystem>();
		if (const UCityTierAsset* Tier = Tiers ? Tiers->GetActiveTier() : nullptr)
		{
			HalfMapSize = Tier->MapSizeKm * 50000.0;
		}
	}
	Target.Clamp(HalfMapSize);
	Current.InterpTo(Target, DeltaSeconds, 12.0);
	ApplyView();
}

void ACityCameraPawn::SnapTo(const FCityCameraState& State)
{
	Target = State;
	Current = State;
	ApplyView();
}

void ACityCameraPawn::ApplyView()
{
	SetActorLocationAndRotation(Current.GetLocation(), Current.GetRotation());
}
