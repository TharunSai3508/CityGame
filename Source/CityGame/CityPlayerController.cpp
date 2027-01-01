#include "CityPlayerController.h"

#include "CityCameraPawn.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Widgets/SWindow.h"

namespace
{
	constexpr double EdgePixels = 6.0;
	constexpr double FastFactor = 3.0;
	/** Screen heights per second, roughly, at any zoom. */
	constexpr double MoveSpeed = 0.9;
	constexpr double RotateDegreesPerSecond = 90.0;
	constexpr double TiltDegreesPerSecond = 50.0;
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
	TiltAction = MakeAction(TEXT("IA_CameraTilt"), EInputActionValueType::Axis1D);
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
	MapAxis(TiltAction, EKeys::F, false, false);
	MapAxis(TiltAction, EKeys::R, false, true);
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
	Input->BindAction(TiltAction, ETriggerEvent::Triggered, this, &ThisClass::OnTilt);
	Input->BindAction(DragAction, ETriggerEvent::Triggered, this, &ThisClass::OnDrag);
	Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &ThisClass::OnZoom);
}

void ACityPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bLogInput = FParse::Param(FCommandLine::Get(), TEXT("CityInputLog"));

	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);

	// A slow start can leave another window active. The game would then show, and zoom, but ignore the keyboard.
	if (GetWorld()->WorldType == EWorldType::Game && !FPlatformApplicationMisc::IsThisApplicationForeground())
	{
		const UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
		if (const TSharedPtr<SWindow> Window = Viewport ? Viewport->GetWindow() : nullptr)
		{
			Window->HACK_ForceToFront();
		}
	}
	FSlateApplication::Get().SetAllUserFocusToGameViewport();

	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->AddMappingContext(CameraContext, 0);
	}
}

void ACityPlayerController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);
	MoveCamera(GetEdgeDirection());
	if (bLogInput)
	{
		LogInputState();
	}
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

void ACityPlayerController::OnTilt(const FInputActionValue& Value)
{
	if (ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>(); CityCamera && bCameraInputEnabled)
	{
		CityCamera->Target.Pitch += Value.Get<float>() * TiltDegreesPerSecond * GetWorld()->GetDeltaSeconds();
	}
}

bool ACityPlayerController::IsDraggingCamera() const
{
	const bool bAlt = IsInputKeyDown(EKeys::LeftAlt) || IsInputKeyDown(EKeys::RightAlt);
	return IsInputKeyDown(EKeys::MiddleMouseButton) || (bAlt && IsInputKeyDown(EKeys::LeftMouseButton));
}

void ACityPlayerController::OnDrag(const FInputActionValue& Value)
{
	ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>();
	if (CityCamera && bCameraInputEnabled && IsDraggingCamera())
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
	if (!FPlatformApplicationMisc::IsThisApplicationForeground() || IsDraggingCamera())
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

void ACityPlayerController::LogInputState()
{
	const ACityCameraPawn* CityCamera = GetPawn<ACityCameraPawn>();
	const double Now = FPlatformTime::Seconds();
	if (!CityCamera || Now < NextLogTime)
	{
		return;
	}
	NextLogTime = Now + 0.2;

	double X = -1.0;
	double Y = -1.0;
	int32 Width = 0;
	int32 Height = 0;
	GetMousePosition(X, Y);
	GetViewportSize(Width, Height);
	const TSharedPtr<SWidget> Focus = FSlateApplication::Get().GetKeyboardFocusedWidget();
	const FCityCameraState& State = CityCamera->Target;
	UE_LOG(LogTemp, Display, TEXT("CITYINPUT x=%.0f y=%.0f yaw=%.2f pitch=%.2f distance=%.0f active=%d focus=%s mouse=%.0f,%.0f view=%dx%d D=%d Middle=%d"),
		State.Focus.X, State.Focus.Y, State.Yaw, State.Pitch, State.Distance, FPlatformApplicationMisc::IsThisApplicationForeground() ? 1 : 0,
		Focus ? *Focus->GetTypeAsString() : TEXT("none"), X, Y, Width, Height,
		IsInputKeyDown(EKeys::D) ? 1 : 0, IsInputKeyDown(EKeys::MiddleMouseButton) ? 1 : 0);
}
