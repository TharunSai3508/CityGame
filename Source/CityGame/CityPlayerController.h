#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CityPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Camera input. Move: WASD, arrow keys or the screen edge. Rotate and tilt: middle mouse drag, Q and E.
 * Zoom: mouse wheel, towards the pointer. Shift moves faster. Left and right mouse buttons stay free for tools.
 */
UCLASS()
class CITYGAME_API ACityPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACityPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaSeconds) override;

	/** Off while the benchmark or screenshots drive the camera. */
	bool bCameraInputEnabled = true;

private:
	void CreateInput();
	void OnMove(const FInputActionValue& Value);
	void OnRotate(const FInputActionValue& Value);
	void OnDrag(const FInputActionValue& Value);
	void OnZoom(const FInputActionValue& Value);
	void MoveCamera(const FVector2D& Direction);
	FVector2D GetEdgeDirection() const;
	FVector GetGroundPointUnderPointer() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> CameraContext;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RotateAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DragAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;
};
