#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityTestScene.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPostProcessComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UCityTierAsset;

/**
 * Stand-in city of plain boxes, used to check the camera, tiers and benchmark until the real systems exist.
 * It has the tier's number of moving vehicles and pedestrians. Stages 2 to 8 replace it.
 */
UCLASS()
class CITYGAME_API ACityTestScene : public AActor
{
	GENERATED_BODY()

public:
	ACityTestScene();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** 0 to 24. */
	void SetTimeOfDay(float Hours);
	bool IsNight() const { return bNight; }

private:
	struct FMover
	{
		bool bAlongX = false;
		double Lane = 0.0;
		double Offset = 0.0;
		double Speed = 0.0;
	};

	void BuildCity(const UCityTierAsset& Tier);
	void UpdateMovers(const TArray<FMover>& Movers, UInstancedStaticMeshComponent& Mesh, const FVector& Scale, TArray<FTransform>& Scratch);
	void UpdateNightLights();

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Moon;
	UPROPERTY()
	TObjectPtr<USkyAtmosphereComponent> Sky;
	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY()
	TObjectPtr<UPostProcessComponent> PostProcess;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Ground;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Blocks;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Buildings;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Vehicles;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Pedestrians;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> NightLights;

	TArray<FMover> VehicleMovers;
	TArray<FMover> PedestrianMovers;
	TArray<FTransform> VehicleTransforms;
	TArray<FTransform> PedestrianTransforms;
	double HalfSize = 100000.0;
	double Time = 0.0;
	bool bNight = false;
	FDelegateHandle TierChangedHandle;
};
