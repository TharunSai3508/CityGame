#pragma once

#include "CoreMinimal.h"
#include "CityCameraState.h"
#include "GameFramework/Pawn.h"
#include "CityCameraPawn.generated.h"

class UCameraComponent;

/** The player's view of the city. Input comes from ACityPlayerController. */
UCLASS()
class CITYGAME_API ACityCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ACityCameraPawn();

	virtual void Tick(float DeltaSeconds) override;

	/** Change this; the view follows smoothly. */
	FCityCameraState Target;

	/** Jumps to a view at once. Used by the benchmark and the standard screenshots. */
	void SnapTo(const FCityCameraState& State);

private:
	void ApplyView();

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	FCityCameraState Current;
};
