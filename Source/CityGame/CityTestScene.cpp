#include "CityTestScene.h"

#include "CityTierAsset.h"
#include "CityTierSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double BlockPitch = 10000.0;	// 100 m from street to street
	constexpr double StreetWidth = 1800.0;
	constexpr double LaneOffset = 350.0;
	const FVector CarSize(4.5, 1.8, 1.45);	// metres; the cube is 1 m
	const FVector PersonSize(0.4, 0.4, 1.7);
	const FLinearColor BuildingColours[] = {
		FLinearColor(0.42f, 0.38f, 0.33f), FLinearColor(0.30f, 0.17f, 0.12f), FLinearColor(0.46f, 0.46f, 0.45f),
		FLinearColor(0.20f, 0.24f, 0.28f), FLinearColor(0.55f, 0.50f, 0.42f) };

	void Paint(UPrimitiveComponent& Component, const FLinearColor& Colour)
	{
		if (UMaterialInstanceDynamic* Material = Component.CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), Colour);
		}
	}
}

ACityTestScene::ACityTestScene()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->bAtmosphereSunLight = true;
	Sun->DynamicShadowDistanceMovableLight = 120000.f;

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->bAtmosphereSunLight = true;
	Moon->AtmosphereSunLightIndex = 1;
	Moon->SetRelativeRotation(FRotator(-50.0, 130.0, 0.0));
	Moon->SetLightColor(FLinearColor(0.60f, 0.72f, 1.0f));
	Moon->DynamicShadowDistanceMovableLight = 120000.f;

	Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
	Sky->SetupAttachment(Root);
	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bLowerHemisphereIsBlack = true;	// replaced by a colour in SetTimeOfDay
	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);
	Fog->FogDensity = 0.004f;

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;
	PostProcess->Settings.bOverride_AutoExposureMethod = true;
	PostProcess->Settings.AutoExposureMethod = AEM_Manual;
	PostProcess->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PostProcess->Settings.AutoExposureApplyPhysicalCameraExposure = false;
	PostProcess->Settings.bOverride_AutoExposureBias = true;

	const auto MakeMesh = [&](const FName Name, bool bHierarchical)
	{
		UInstancedStaticMeshComponent* Mesh = bHierarchical
			? CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name)
			: CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Cube.Object);
		Mesh->SetMaterial(0, Material.Object);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Mesh;
	};
	Ground = MakeMesh(TEXT("Ground"), false);
	Blocks = MakeMesh(TEXT("Blocks"), true);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(BuildingColours); ++Index)
	{
		Buildings.Add(MakeMesh(*FString::Printf(TEXT("Buildings%d"), Index), true));
	}
	Vehicles = MakeMesh(TEXT("Vehicles"), false);
	Pedestrians = MakeMesh(TEXT("Pedestrians"), false);
	Pedestrians->SetCullDistances(0, 60000);
	Pedestrians->SetCastShadow(false);
}

void ACityTestScene::BeginPlay()
{
	Super::BeginPlay();

	Paint(*Ground, FLinearColor(0.045f, 0.045f, 0.05f));
	Paint(*Blocks, FLinearColor(0.22f, 0.22f, 0.21f));
	for (int32 Index = 0; Index < Buildings.Num(); ++Index)
	{
		Paint(*Buildings[Index], BuildingColours[Index]);
	}
	Paint(*Vehicles, FLinearColor(0.45f, 0.05f, 0.04f));
	Paint(*Pedestrians, FLinearColor(0.10f, 0.14f, 0.35f));

	if (UCityTierSubsystem* Tiers = GetGameInstance()->GetSubsystem<UCityTierSubsystem>())
	{
		TierChangedHandle = Tiers->OnTierChanged.AddUObject(this, &ThisClass::BuildCity);
		if (const UCityTierAsset* Tier = Tiers->GetActiveTier())
		{
			BuildCity(*Tier);
		}
	}
	SetTimeOfDay(13.f);
}

void ACityTestScene::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UCityTierSubsystem* Tiers = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCityTierSubsystem>() : nullptr)
	{
		Tiers->OnTierChanged.Remove(TierChangedHandle);
	}
	Super::EndPlay(Reason);
}

void ACityTestScene::BuildCity(const UCityTierAsset& Tier)
{
	// Same seed every time, so results can be compared between runs.
	FRandomStream Random(1234);
	HalfSize = Tier.MapSizeKm * 50000.0;
	const int32 BlocksPerSide = FMath::FloorToInt32(HalfSize * 2.0 / BlockPitch);

	Ground->ClearInstances();
	Ground->AddInstance(FTransform(FQuat::Identity, FVector(0.0, 0.0, -50.0), FVector(HalfSize / 50.0 * 1.5, HalfSize / 50.0 * 1.5, 1.0)));

	TArray<FTransform> BlockTransforms;
	TArray<FTransform> BuildingTransforms[UE_ARRAY_COUNT(BuildingColours)];
	const double BlockSize = BlockPitch - StreetWidth;
	for (int32 X = 0; X < BlocksPerSide; ++X)
	{
		for (int32 Y = 0; Y < BlocksPerSide; ++Y)
		{
			const FVector Centre((X + 0.5) * BlockPitch - HalfSize, (Y + 0.5) * BlockPitch - HalfSize, 0.0);
			BlockTransforms.Emplace(FQuat::Identity, Centre + FVector(0.0, 0.0, 7.5), FVector(BlockSize / 100.0, BlockSize / 100.0, 0.15));

			// Towers in the centre, houses at the edge.
			const double Centrality = FMath::Clamp(1.0 - Centre.Size2D() / HalfSize, 0.0, 1.0);
			for (int32 Lot = 0; Lot < 9; ++Lot)
			{
				const double Width = Random.FRandRange(1300.0, 2100.0);
				const double Depth = Random.FRandRange(1300.0, 2100.0);
				const int32 Floors = 2 + FMath::RoundToInt32(Random.FRandRange(0.5, 1.5) * 34.0 * Centrality * Centrality * Centrality);
				const double Height = Floors * 350.0;
				const FVector Lane((Lot % 3 - 1) * BlockSize / 3.0, (Lot / 3 - 1) * BlockSize / 3.0, 15.0 + Height / 2.0);
				BuildingTransforms[Random.RandHelper(UE_ARRAY_COUNT(BuildingColours))].Emplace(FQuat::Identity, Centre + Lane, FVector(Width, Depth, Height) / 100.0);
			}
		}
	}
	Blocks->ClearInstances();
	Blocks->AddInstances(BlockTransforms, false);
	for (int32 Index = 0; Index < Buildings.Num(); ++Index)
	{
		Buildings[Index]->ClearInstances();
		Buildings[Index]->AddInstances(BuildingTransforms[Index], false);
	}

	const auto MakeMovers = [&](TArray<FMover>& Movers, int32 Count, double SideOffset, double MinSpeed, double MaxSpeed)
	{
		Movers.Reset(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FMover& Mover = Movers.AddDefaulted_GetRef();
			const double Side = Random.FRand() < 0.5f ? -1.0 : 1.0;
			Mover.bAlongX = Random.FRand() < 0.5f;
			Mover.Lane = Random.RandRange(1, FMath::Max(1, BlocksPerSide - 1)) * BlockPitch - HalfSize + Side * SideOffset;
			Mover.Offset = Random.FRandRange(0.0, HalfSize * 2.0);
			Mover.Speed = Side * Random.FRandRange(MinSpeed, MaxSpeed);
		}
	};
	MakeMovers(VehicleMovers, Tier.MaxVisibleVehicles, LaneOffset, 700.0, 1400.0);
	MakeMovers(PedestrianMovers, Tier.MaxVisiblePedestrians, StreetWidth / 2.0 + 150.0, 90.0, 160.0);
	Vehicles->ClearInstances();
	Pedestrians->ClearInstances();

	for (UPointLightComponent* Light : NightLights)
	{
		Light->DestroyComponent();
	}
	NightLights.Reset();
	for (int32 Index = 0; Index < Tier.MaxNightLights; ++Index)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Root);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetCastShadows(false);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(60.f);
		Light->SetLightColor(FLinearColor(1.f, 0.72f, 0.42f));
		Light->SetAttenuationRadius(2800.f);
		Light->SetVisibility(bNight);
		Light->RegisterComponent();
		NightLights.Add(Light);
	}
}

void ACityTestScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	UpdateMovers(VehicleMovers, *Vehicles, CarSize, VehicleTransforms);
	UpdateMovers(PedestrianMovers, *Pedestrians, PersonSize, PedestrianTransforms);
	if (bNight)
	{
		UpdateNightLights();
	}
}

void ACityTestScene::UpdateMovers(const TArray<FMover>& Movers, UInstancedStaticMeshComponent& Mesh, const FVector& Scale, TArray<FTransform>& Scratch)
{
	Scratch.SetNum(Movers.Num(), EAllowShrinking::No);
	for (int32 Index = 0; Index < Movers.Num(); ++Index)
	{
		const FMover& Mover = Movers[Index];
		double Along = FMath::Fmod(Mover.Offset + Mover.Speed * Time, HalfSize * 2.0);
		Along += (Along < 0.0 ? HalfSize * 2.0 : 0.0) - HalfSize;
		const double Z = Scale.Z * 50.0 + 15.0;
		const FVector Location = Mover.bAlongX ? FVector(Along, Mover.Lane, Z) : FVector(Mover.Lane, Along, Z);
		Scratch[Index] = FTransform(FRotator(0.0, Mover.bAlongX ? 0.0 : 90.0, 0.0), Location, Scale);
	}
	if (Mesh.GetInstanceCount() != Scratch.Num())
	{
		Mesh.ClearInstances();
		Mesh.AddInstances(Scratch, false);
	}
	else if (!Scratch.IsEmpty())
	{
		Mesh.BatchUpdateInstancesTransforms(0, Scratch, false, true);
	}
}

void ACityTestScene::UpdateNightLights()
{
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera || NightLights.IsEmpty())
	{
		return;
	}
	// Lamps stand at the street crossings. Light the ones nearest to where the camera looks.
	const FVector Direction = Camera->GetCameraRotation().Vector();
	const FVector Location = Camera->GetCameraLocation();
	const double Reach = Direction.Z < -0.05 ? FMath::Min(-Location.Z / Direction.Z, 60000.0) : 20000.0;
	const FVector Look = Location + Direction * Reach;
	const int32 Side = FMath::CeilToInt32(FMath::Sqrt(static_cast<double>(NightLights.Num())));
	const double Step = BlockPitch / 2.0;
	for (int32 Index = 0; Index < NightLights.Num(); ++Index)
	{
		const double X = (FMath::RoundToDouble((Look.X + HalfSize) / BlockPitch) * BlockPitch - HalfSize) + (Index % Side - Side / 2) * Step;
		const double Y = (FMath::RoundToDouble((Look.Y + HalfSize) / BlockPitch) * BlockPitch - HalfSize) + (Index / Side - Side / 2) * BlockPitch;
		NightLights[Index]->SetWorldLocation(FVector(X, Y, 800.0));
	}
}

void ACityTestScene::SetTimeOfDay(float Hours)
{
	constexpr double Sunrise = 6.0;
	constexpr double DayLength = 13.0;
	const double DayPart = (Hours - Sunrise) / DayLength;
	bNight = DayPart <= 0.0 || DayPart >= 1.0;

	const double Elevation = bNight ? -15.0 : FMath::Sin(DayPart * UE_DOUBLE_PI) * 58.0;
	Sun->SetWorldRotation(FRotator(-Elevation, 90.0 + DayPart * 180.0, 0.0));
	Sun->SetIntensity(bNight ? 0.f : 7.f);
	Moon->SetIntensity(bNight ? 0.25f : 0.f);
	// Light from below: sunlight off the ground by day, the glow of the city by night. No wall may go fully black.
	const double SunHeight = FMath::Clamp(Elevation / 58.0, 0.0, 1.0);
	SkyLight->SetIntensity(1.f);
	SkyLight->SetLowerHemisphereColor(bNight ? FLinearColor(0.060f, 0.050f, 0.042f) : FLinearColor(0.50f, 0.47f, 0.42f) * FMath::Lerp(0.12f, 1.f, static_cast<float>(SunHeight)));
	PostProcess->Settings.AutoExposureBias = bNight ? 1.5f : FMath::Lerp(1.3f, 0.f, static_cast<float>(FMath::Min(SunHeight * 3.0, 1.0)));
	for (UPointLightComponent* Light : NightLights)
	{
		Light->SetVisibility(bNight);
	}
	SkyLight->RecaptureSky();
}
