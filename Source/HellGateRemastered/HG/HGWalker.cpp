#include "HGWalker.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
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
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    Camera->SetRelativeLocation(FVector(0, 0, 64));
    Camera->bUsePawnControlRotation = true;
}

void AHGWalker::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward", this, &AHGWalker::Forward);
    Input->BindAxis("Strafe", this, &AHGWalker::Strafe);
    Input->BindAxis("Turn", this, &AHGWalker::Turn);
    Input->BindAxis("Look", this, &AHGWalker::Look);
    Input->BindAction("Jump", IE_Pressed, this, &AHGWalker::PressJump);
}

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
    Rotation.Yaw += Value;
    Controller->SetControlRotation(Rotation);
}

void AHGWalker::Look(float Value)
{
    if (!Controller || Value == 0.f) return;
    FRotator Rotation = Controller->GetControlRotation();
    Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + Value, -85.f, 85.f);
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
