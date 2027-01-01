#include "CityPlayerController.h"

#include "CityCameraPawn.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	constexpr double EdgePixels = 6.0;
	constexpr double FastFactor = 3.0;
	/** Screen heights per second, roughly, at any zoom. */
	constexpr double MoveSpeed = 0.9;
	constexpr double RotateDegreesPerSecond = 90.0;
	constexpr double DragDegreesPerCount = 2.0;
	constexpr double ZoomStep = 0.82;
}

ACityPlayerController::ACityPlayerController()
{
	bShowMouseCursor = true;
}

void ACityPlayerController::CreateInput()
{
	const auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = MakeAction(TEXT("IA_CameraMove"), EInputActionValueType::Axis2D);
	RotateAction = MakeAction(TEXT("IA_CameraRotate"), EInputActionValueType::Axis1D);
	DragAction = MakeAction(TEXT("IA_CameraDrag"), EInputActionValueType::Axis2D);
	ZoomAction = MakeAction(TEXT("IA_CameraZoom"), EInputActionValueType::Axis1D);

	CameraContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Camera"));
	const auto MapAxis = [this](const UInputAction* Action, FKey Key, bool bVertical, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = CameraContext->MapKey(Action, Key);
		if (bVertical)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(CameraContext));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(CameraContext));
		}
	};
	MapAxis(MoveAction, EKeys::W, true, false);
	MapAxis(MoveAction, EKeys::Up, true, false);
	MapAxis(MoveAction, EKeys::S, true, true);
	MapAxis(MoveAction, EKeys::Down, true, true);
	MapAxis(MoveAction, EKeys::D, false, false);
	MapAxis(MoveAction, EKeys::Right, false, false);
	MapAxis(MoveAction, EKeys::A, false, true);
	MapAxis(MoveAction, EKeys::Left, false, true);
	MapAxis(RotateAction, EKeys::E, false, false);
	MapAxis(RotateAction, EKeys::Q, false, true);
	CameraContext->MapKey(DragAction, EKeys::Mouse2D);
	CameraContext->MapKey(ZoomAction, EKeys::MouseWheelAxis);
}

void ACityPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	CreateInput();

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::OnMove);
	Input->BindAction(RotateAction, ETriggerEvent::Triggered, this, &ThisClass::OnRotate);
	Input->BindAction(DragAction, ETriggerEvent::Triggered, this, &ThisClass::OnDrag);
	Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &ThisClass::OnZoom);
}

void ACityPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);

	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->AddMappingContext(CameraContext, 0);
	}
}

void ACityPlayerController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);
	MoveCamera(GetEdgeDirection());
}

void ACityPlayerController::OnMove(const FInputActionValue& Value)
{
	MoveCamera(Value.Get<FVector2D>().GetClampedToMaxSize(1.0));
}

void ACityPlayerController::MoveCamera(const FVector2D& Direction)
{
	ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>();
	if (!CityCamera || !bCameraInputEnabled || Direction.IsNearlyZero())
	{
		return;
	}
	const bool bFast = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	const double Step = CityCamera->Target.Distance * MoveSpeed * (bFast ? FastFactor : 1.0) * GetWorld()->GetDeltaSeconds();
	CityCamera->Target.Move(Direction * Step);
}

void ACityPlayerController::OnRotate(const FInputActionValue& Value)
{
	if (ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>(); CityCamera && bCameraInputEnabled)
	{
		CityCamera->Target.Yaw += Value.Get<float>() * RotateDegreesPerSecond * GetWorld()->GetDeltaSeconds();
	}
}

void ACityPlayerController::OnDrag(const FInputActionValue& Value)
{
	ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>();
	if (CityCamera && bCameraInputEnabled && IsInputKeyDown(EKeys::MiddleMouseButton))
	{
		const FVector2D Delta = Value.Get<FVector2D>() * DragDegreesPerCount;
		CityCamera->Target.Yaw += Delta.X;
		CityCamera->Target.Pitch -= Delta.Y;
	}
}

void ACityPlayerController::OnZoom(const FInputActionValue& Value)
{
	if (ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>(); CityCamera && bCameraInputEnabled)
	{
		CityCamera->Target.ZoomTowards(GetGroundPointUnderPointer(), FMath::Pow(ZoomStep, Value.Get<float>()));
	}
}

FVector2D ACityPlayerController::GetEdgeDirection() const
{
	// Only while the game window is in front, so the camera does not drift when the player switches away.
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive() || IsInputKeyDown(EKeys::MiddleMouseButton))
	{
		return FVector2D::ZeroVector;
	}
	double X = 0.0;
	double Y = 0.0;
	int32 Width = 0;
	int32 Height = 0;
	GetViewportSize(Width, Height);
	if (Width <= 0 || !GetMousePosition(X, Y))
	{
		return FVector2D::ZeroVector;
	}
	FVector2D Direction = FVector2D::ZeroVector;
	Direction.X = X <= EdgePixels ? -1.0 : (X >= Width - 1 - EdgePixels ? 1.0 : 0.0);
	Direction.Y = Y <= EdgePixels ? 1.0 : (Y >= Height - 1 - EdgePixels ? -1.0 : 0.0);
	return Direction.GetClampedToMaxSize(1.0);
}

FVector ACityPlayerController::GetGroundPointUnderPointer() const
{
	const ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>();
	FVector Origin;
	FVector Direction;
	// Above or near the horizon there is no useful ground point, so zoom on the centre instead.
	if (DeprojectMousePositionToWorld(Origin, Direction) && Direction.Z < -0.05)
	{
		return Origin + Direction * ((CityCamera->Target.Focus.Z - Origin.Z) / Direction.Z);
	}
	return CityCamera->Target.Focus;
}
