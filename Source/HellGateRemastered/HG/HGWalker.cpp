#include "HGWalker.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

AHGMode::AHGMode()
{
    DefaultPawnClass = AHGWalker::StaticClass();
}

AHGWalker::AHGWalker()
{
    GetCapsuleComponent()->InitCapsuleSize(36,96);
    bUseControllerRotationYaw=true;
    auto* Move=GetCharacterMovement();
    Move->MaxWalkSpeed=HG::Walk;
    Move->MaxAcceleration=4500;
    Move->BrakingDecelerationWalking=8000;
    Move->GroundFriction=0;
    Move->AirControl=1200.f/4500;
    Move->AirControlBoostMultiplier=1;
    Move->GravityScale=HG::Gravity/980.f;
    Move->JumpZVelocity=FMath::Sqrt(2*HG::Height*HG::Gravity);
    Move->GetNavAgentPropertiesRef().bCanCrouch = true;
    Move->MaxWalkSpeedCrouched = 135.f;
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    Camera->SetRelativeLocation(FVector(0, 0, 64));
    Camera->bUsePawnControlRotation = true;
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
    Flashlight->SetupAttachment(Camera);
    Flashlight->SetRelativeLocation(FVector(15, 0, -8));
    Flashlight->SetIntensity(18.f);
    Flashlight->SetAttenuationRadius(3000.f);
    Flashlight->SetInnerConeAngle(8.f);
    Flashlight->SetOuterConeAngle(24.f);
    Flashlight->SetVisibility(false);
    PrimaryActorTick.bCanEverTick = true;
}

void AHGWalker::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward", this, &AHGWalker::Forward);
    Input->BindAxis("Strafe", this, &AHGWalker::Strafe);
    Input->BindAxis("Turn", this, &AHGWalker::Turn);
    Input->BindAxis("Look", this, &AHGWalker::Look);
    Input->BindAction("Jump", IE_Pressed, this, &AHGWalker::PressJump);
    Input->BindAction("Sprint", IE_Pressed, this, &AHGWalker::StartSprint);
    Input->BindAction("Sprint", IE_Released, this, &AHGWalker::StopSprint);
    Input->BindAction("Flashlight", IE_Pressed, this, &AHGWalker::ToggleFlashlight);
    Input->BindAction("Quiet", IE_Pressed, this, &AHGWalker::StartQuiet);
    Input->BindAction("Quiet", IE_Released, this, &AHGWalker::StopQuiet);
    Input->BindAction("Aim", IE_Pressed, this, &AHGWalker::StartAim);
    Input->BindAction("Aim", IE_Released, this, &AHGWalker::StopAim);
    Input->BindAction("Crouch", IE_Pressed, this, &AHGWalker::StartCrouch);
    Input->BindAction("Crouch", IE_Released, this, &AHGWalker::StopCrouch);
}

void AHGWalker::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const bool Moving = GetVelocity().SizeSquared2D() > 400.f;
    if (bSprinting && !bQuiet && !bAiming && Moving && Stamina > 0.f)
        Stamina = FMath::Max(0.f, Stamina - .21f * DeltaTime);
    else
        Stamina = FMath::Min(1.f, Stamina + .196f * DeltaTime);
    GetCharacterMovement()->MaxWalkSpeed = bQuiet ? 135.f : bAiming ? HG::Walk * .65f : bSprinting && Stamina > 0.f ? 640.f : HG::Walk;
    const FVector CameraPosition = Camera->GetRelativeLocation();
    Camera->SetRelativeLocation(FVector(CameraPosition.X, CameraPosition.Y,
        FMath::FInterpTo(CameraPosition.Z, bIsCrouched ? 34.f : 64.f, DeltaTime, 12.f)));
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, bAiming ? 68.f : 90.f, DeltaTime, 10.f));
}

void AHGWalker::StartSprint() { bSprinting = true; }
void AHGWalker::StopSprint() { bSprinting = false; }
void AHGWalker::ToggleFlashlight() { Flashlight->ToggleVisibility(); }
void AHGWalker::StartQuiet() { bQuiet = true; }
void AHGWalker::StopQuiet() { bQuiet = false; }
void AHGWalker::StartAim() { bAiming = true; }
void AHGWalker::StopAim() { bAiming = false; }
void AHGWalker::StartCrouch() { Crouch(); }
void AHGWalker::StopCrouch() { UnCrouch(); }

void AHGWalker::Forward(float Value)
{
    AddMovementInput(GetActorForwardVector(), Value);
}

void AHGWalker::Strafe(float Value)
{
    AddMovementInput(GetActorRightVector(), Value);
}

void AHGWalker::Turn(float Value)
{
    if (!Controller || Value == 0.f) return;
    FRotator Rotation = Controller->GetControlRotation();
    Rotation.Yaw += Value * (bAiming ? .6f : 1.f);
    Controller->SetControlRotation(Rotation);
}

void AHGWalker::Look(float Value)
{
    if (!Controller || Value == 0.f) return;
    FRotator Rotation = Controller->GetControlRotation();
    Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + Value * (bAiming ? .6f : 1.f), -85.f, 85.f);
    Controller->SetControlRotation(Rotation);
}

void AHGWalker::PressJump()
{
    Window.Press(GetWorld()->GetTimeSeconds());
}

void AHGWalker::CheckJumpInput(float DeltaTime)
{
    auto* Move=GetCharacterMovement();
    const double T=GetWorld()->GetTimeSeconds();
    if (Move->IsMovingOnGround()) Window.Ground(T);
    if ((Move->IsMovingOnGround() || Move->IsFalling()) && Window.Consume(T))
    {
        Move->Velocity.Z=Move->JumpZVelocity;
        Move->SetMovementMode(MOVE_Falling);
        OnJumped();
    }
}
