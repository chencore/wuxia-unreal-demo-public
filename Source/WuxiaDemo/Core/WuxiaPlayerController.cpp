#include "Core/WuxiaPlayerController.h"
#include "Characters/WuxiaCharacter.h"
#include "Characters/WuxiaSupportComponents.h"
#include "Combat/WuxiaAttributes.h"
#include "Combat/WuxiaCombatComponent.h"
#include "Trial/WuxiaTrialDirector.h"
#include "Market/WuxiaMarketErrand.h"
#include "UI/WuxiaHUD.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"

bool AWuxiaPlayerController::GameplayAllowed() const
{
    const auto* Hero=Cast<AWuxiaCharacter>(GetPawn());
    const auto* Trial=AWuxiaTrialDirector::Find(GetWorld());
    return Hero && Hero->Attributes->IsAlive() && !IsPaused() && (!Trial || Trial->State.AcceptsGameplay());
}

UInputAction* AWuxiaPlayerController::Axis(FName Name,FKey Positive,FKey Negative)
{
    auto* Action=NewObject<UInputAction>(this,Name); Action->ValueType=EInputActionValueType::Axis1D;
    Actions.Add(Action); Mapping->MapKey(Action,Positive);
    if (Negative.IsValid()) Mapping->MapKey(Action,Negative).Modifiers.Add(NewObject<UInputModifierNegate>(this));
    return Action;
}
UInputAction* AWuxiaPlayerController::Button(FName Name,FKey Key,bool bWhenPaused)
{
    auto* Action=NewObject<UInputAction>(this,Name); Action->ValueType=EInputActionValueType::Boolean;
    Action->bTriggerWhenPaused=bWhenPaused; Actions.Add(Action); Mapping->MapKey(Action,Key); return Action;
}
void AWuxiaPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    auto* Input=CastChecked<UEnhancedInputComponent>(InputComponent);
    Mapping=NewObject<UInputMappingContext>(this,TEXT("WuxiaControls"));
    Input->BindAction(Axis(TEXT("MoveForward"),EKeys::W,EKeys::S),ETriggerEvent::Triggered,this,&AWuxiaPlayerController::MoveForward);
    Input->BindAction(Axis(TEXT("MoveRight"),EKeys::D,EKeys::A),ETriggerEvent::Triggered,this,&AWuxiaPlayerController::MoveRight);
    Input->BindAction(Axis(TEXT("LookYaw"),EKeys::MouseX),ETriggerEvent::Triggered,this,&AWuxiaPlayerController::LookYaw);
    Input->BindAction(Axis(TEXT("LookPitch"),EKeys::MouseY),ETriggerEvent::Triggered,this,&AWuxiaPlayerController::LookPitch);
    Input->BindAction(Axis(TEXT("CameraZoom"),EKeys::MouseWheelAxis),ETriggerEvent::Triggered,this,&AWuxiaPlayerController::ZoomCamera);
    Input->BindAction(Button(TEXT("Attack"),EKeys::LeftMouseButton,true),ETriggerEvent::Started,this,&AWuxiaPlayerController::Attack);
    auto* Guard = Button(TEXT("Guard"),EKeys::RightMouseButton,true);
    Input->BindAction(Guard,ETriggerEvent::Started,this,&AWuxiaPlayerController::StartGuard);
    Input->BindAction(Guard,ETriggerEvent::Completed,this,&AWuxiaPlayerController::ReleaseGuard);
    Input->BindAction(Guard,ETriggerEvent::Canceled,this,&AWuxiaPlayerController::ReleaseGuard);
    Input->BindAction(Button(TEXT("Special"),EKeys::Q),ETriggerEvent::Started,this,&AWuxiaPlayerController::Special);
    Input->BindAction(Button(TEXT("Dodge"),EKeys::SpaceBar),ETriggerEvent::Started,this,&AWuxiaPlayerController::Dodge);
    Input->BindAction(Button(TEXT("Lock"),EKeys::Tab),ETriggerEvent::Started,this,&AWuxiaPlayerController::Lock);
    Input->BindAction(Button(TEXT("Interact"),EKeys::E),ETriggerEvent::Started,this,&AWuxiaPlayerController::Interact);
    Input->BindAction(Button(TEXT("DrinkTea"),EKeys::F),ETriggerEvent::Started,this,&AWuxiaPlayerController::DrinkTea);
    Input->BindAction(Button(TEXT("Pause"),EKeys::Escape,true),ETriggerEvent::Started,this,&AWuxiaPlayerController::PauseToggle);
    Input->BindAction(Button(TEXT("Restart"),EKeys::Enter,true),ETriggerEvent::Started,this,&AWuxiaPlayerController::RestartTrial);
    auto* Run=Button(TEXT("Sprint"),EKeys::LeftShift);
    Input->BindAction(Run,ETriggerEvent::Started,this,&AWuxiaPlayerController::Sprint);
    Input->BindAction(Run,ETriggerEvent::Completed,this,&AWuxiaPlayerController::EndSprint);
    if (auto* Local=GetLocalPlayer()) if (auto* Sub=Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()) Sub->AddMappingContext(Mapping,0);
}
void AWuxiaPlayerController::BeginPlay()
{
    Super::BeginPlay(); SetInputMode(FInputModeGameOnly()); bShowMouseCursor=false;
    SetControlRotation(FRotator(-15,90,0));
}
void AWuxiaPlayerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!bGuardHeld || !GameplayAllowed()) return;
    if (auto* Hero = Cast<AWuxiaCharacter>(GetPawn()); Hero && Hero->CanMove())
        Hero->BeginGuard(false);
}

void AWuxiaPlayerController::MoveForward(const FInputActionValue& V)
{
    if (!GameplayAllowed()) return;
    if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn()); Hero && Hero->CanMove() && !IsPaused())
        Hero->AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::X),V.Get<float>());
}
void AWuxiaPlayerController::MoveRight(const FInputActionValue& V)
{
    if (!GameplayAllowed()) return;
    if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn()); Hero && Hero->CanMove() && !IsPaused())
        Hero->AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::Y),V.Get<float>());
}
void AWuxiaPlayerController::LookYaw(const FInputActionValue& V)
{
    if (!GameplayAllowed()) return;
    if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn()); Hero && Hero->Attributes->IsAlive() && !IsPaused()) AddYawInput(V.Get<float>()*.7f);
}
void AWuxiaPlayerController::LookPitch(const FInputActionValue& V)
{
    if (!GameplayAllowed()) return;
    if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn()); Hero && Hero->Attributes->IsAlive() && !IsPaused()) AddPitchInput(-V.Get<float>()*.65f);
}
void AWuxiaPlayerController::ZoomCamera(const FInputActionValue& Value)
{
    if (!GameplayAllowed()) return;
    if (auto* Hero = Cast<AWuxiaCharacter>(GetPawn()))
        Hero->AdjustCameraZoom(Value.Get<float>());
}

void AWuxiaPlayerController::Attack()
{
    auto* Hero=Cast<AWuxiaCharacter>(GetPawn());
    if (!Hero) return;
    auto* Trial=AWuxiaTrialDirector::Find(GetWorld());
    const bool bTerminal=Trial && (Trial->State.Phase==wuxia::TrialPhase::Won || Trial->State.Phase==wuxia::TrialPhase::Lost || Trial->State.Phase==wuxia::TrialPhase::Error);
    if (IsPaused() || bTerminal) {
        if (auto* HUD=Cast<AWuxiaHUD>(GetHUD())) { float X,Y; if (GetMousePosition(X,Y)) HUD->Click(FVector2D(X,Y)); }
        return;
    }
    if (!Hero->Targeting->Target.IsValid() && Hero->CanMove()) {
        FRotator Facing(0,GetControlRotation().Yaw,0); Hero->SetActorRotation(Facing);
    }
    Hero->Combat->Attack();
}
void AWuxiaPlayerController::Special()
{
    if (!GameplayAllowed()) return;
    if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn())) {
        if (!Hero->Targeting->Target.IsValid() && Hero->CanMove()) Hero->SetActorRotation(FRotator(0,GetControlRotation().Yaw,0));
        Hero->Combat->Attack(true);
    }
}
void AWuxiaPlayerController::StartGuard()
{
    if (!GameplayAllowed()) return;
    bGuardHeld = true;
    if (auto* Hero = Cast<AWuxiaCharacter>(GetPawn())) Hero->BeginGuard();
}
void AWuxiaPlayerController::ReleaseGuard()
{
    bGuardHeld = false;
    if (auto* Hero = Cast<AWuxiaCharacter>(GetPawn())) Hero->EndGuard();
}
void AWuxiaPlayerController::Dodge()
{
    if (!GameplayAllowed()) return;
    if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn())) Hero->Combat->Dodge(Hero->GetLastMovementInputVector());
}
void AWuxiaPlayerController::Lock() { if (GameplayAllowed()) if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn())) Hero->Targeting->Toggle(); }
void AWuxiaPlayerController::Interact()
{
    if (!GameplayAllowed()) return;
    if (auto* Errand = AWuxiaMarketErrand::Find(GetWorld()); Errand && Errand->DismissConversation()) return;
    if (auto* Hero = Cast<AWuxiaCharacter>(GetPawn())) Hero->Interaction->Use();
}
void AWuxiaPlayerController::DrinkTea()
{
    if (!GameplayAllowed()) return;
    if (auto* Errand = AWuxiaMarketErrand::Find(GetWorld()))
        Errand->DrinkTea(Cast<AWuxiaCharacter>(GetPawn()));
}
void AWuxiaPlayerController::Sprint() { if (GameplayAllowed()) if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn())) Hero->GetCharacterMovement()->MaxWalkSpeed=580; }
void AWuxiaPlayerController::EndSprint() { if (auto* Hero=Cast<AWuxiaCharacter>(GetPawn())) Hero->GetCharacterMovement()->MaxWalkSpeed=390; }
void AWuxiaPlayerController::PauseToggle()
{
    if (const auto* Trial=AWuxiaTrialDirector::Find(GetWorld()); Trial && !Trial->State.AcceptsGameplay()) {
        SetPause(false); bShowMouseCursor=true; SetInputMode(FInputModeGameAndUI()); return;
    }
    const bool Paused=!IsPaused();
    if (Paused) ReleaseGuard();
    SetPause(Paused); bShowMouseCursor=Paused;
    if (Paused) SetInputMode(FInputModeGameAndUI()); else SetInputMode(FInputModeGameOnly());
}
void AWuxiaPlayerController::RestartTrial()
{
    if (auto* Trial=AWuxiaTrialDirector::Find(GetWorld())) {
        if (IsPaused() || Trial->State.Phase!=wuxia::TrialPhase::Running) {
            ReleaseGuard();
            Trial->Restart();
        }
    }
}
