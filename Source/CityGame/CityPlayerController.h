#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CityPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Camera input. Move: WASD, arrow keys or the screen edge. Rotate: Q and E. Tilt: R and F.
 * Rotate and tilt: drag with the middle button, or with Alt and the left button for touchpads.
 * Zoom: mouse wheel, towards the pointer. Shift moves faster. Without Alt, the left and right buttons stay free for tools.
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
	void OnTilt(const FInputActionValue& Value);
	void OnDrag(const FInputActionValue& Value);
	void OnZoom(const FInputActionValue& Value);
	void MoveCamera(const FVector2D& Direction);
	bool IsDraggingCamera() const;
	FVector2D GetEdgeDirection() const;
	FVector GetGroundPointUnderPointer() const;

	/** With -CityInputLog, writes the camera and input state to the log five times a second. Used by Tools/TestInput.ps1. */
	void LogInputState();
	bool bLogInput = false;
	double NextLogTime = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> CameraContext;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RotateAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TiltAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DragAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;
};
