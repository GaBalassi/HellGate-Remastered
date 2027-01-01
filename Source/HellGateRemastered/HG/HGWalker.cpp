#include "HGWalker.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AHGSupply::AHGSupply()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SupplyMesh"));
    RootComponent = Mesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetWorldScale3D(FVector(.4f));
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

AHGKey::AHGKey()
{
    SetActorScale3D(FVector(.5f));
}

AHGDoor::AHGDoor()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    RootComponent = Mesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetRelativeScale3D(FVector(.3f, 2.f, 2.f));
    Mesh->SetMobility(EComponentMobility::Movable);
    PrimaryActorTick.bCanEverTick = true;
}

void AHGDoor::Open()
{
    if (bOpening || !Mesh->IsCollisionEnabled()) return;
    OpenYaw = GetActorRotation().Yaw + 90.f;
    bOpening = true;
}

void AHGDoor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!bOpening) return;
    const float Yaw = FMath::FInterpConstantTo(GetActorRotation().Yaw, OpenYaw, DeltaTime, 75.f);
    SetActorRotation(FRotator(0.f, Yaw, 0.f));
    if (FMath::IsNearlyEqual(Yaw, OpenYaw, .5f))
    {
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        bOpening = false;
    }
}

AHGTarget::AHGTarget()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetMesh"));
    RootComponent = Mesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetRelativeScale3D(FVector(.6f));
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

bool AHGTarget::Damage(int32 Amount)
{
    Health = FMath::Max(0, Health - Amount);
    if (Health > 0) return false;
    Destroy();
    return true;
}

AHGEnemy::AHGEnemy()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyMesh"));
    RootComponent = Mesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Mesh->SetStaticMesh(Sphere.Object);
    Mesh->SetRelativeScale3D(FVector(.45f, .4f, .85f));
    Mesh->SetMobility(EComponentMobility::Movable);
    PrimaryActorTick.bCanEverTick = true;
}

void AHGEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const APlayerController* PC = GetWorld()->GetFirstPlayerController();
    AHGWalker* Hero = PC ? Cast<AHGWalker>(PC->GetPawn()) : nullptr;
    if (!Hero || Hero->GetHealth() <= 0) return;
    FVector Towards = Hero->GetActorLocation() - GetActorLocation();
    Towards.Z = 0;
    const float Distance = Towards.Size();
    if (Distance > 800.f) return;
    if (Distance > 105.f)
        SetActorLocation(GetActorLocation() + Towards.GetSafeNormal() * 175.f * DeltaTime, true);
    else if (GetWorld()->GetTimeSeconds() >= NextAttack)
    {
        FHitResult Blocker;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(HGEnemySight), false, this);
        if (GetWorld()->LineTraceSingleByChannel(Blocker, GetActorLocation(),
            Hero->GetActorLocation(), ECC_Visibility, Query) && Blocker.GetActor() != Hero) return;
        Hero->ReceiveDamage(15);
        NextAttack = GetWorld()->GetTimeSeconds() + 1.2;
    }
}

bool AHGEnemy::Damage(int32 Amount)
{
    Health = FMath::Max(0, Health - Amount);
    if (Health > 0) return false;
    Destroy();
    return true;
}

AHGMode::AHGMode()
{
    DefaultPawnClass = AHGWalker::StaticClass();
    HUDClass = AHGHud::StaticClass();
}

void AHGHud::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner || !GEngine) return;
    const AHGWalker* Walker = Cast<AHGWalker>(PlayerOwner->GetPawn());
    if (!Walker) return;
    const float Left = 24.f;
    DrawText(FString::Printf(TEXT("Fiato: %d%%"), FMath::RoundToInt(Walker->GetStamina() * 100.f)),
        FLinearColor::White, Left, 24.f, GEngine->GetSmallFont());
    DrawText(FString::Printf(TEXT("Scorte: %d"), Walker->GetSuppliesCollected()),
        FLinearColor::White, Left, 48.f, GEngine->GetSmallFont());
    DrawText(Walker->HasKey() ? TEXT("Chiave: disponibile") : TEXT("Chiave: mancante"),
        FLinearColor::White, Left, 72.f, GEngine->GetSmallFont());
    DrawText(FString::Printf(TEXT("Munizioni: %d / %d%s"), Walker->GetLoadedAmmo(),
        Walker->GetReserveAmmo(), Walker->IsReloading() ? TEXT(" (ricarica)") : TEXT("")),
        FLinearColor::White, Left, 96.f, GEngine->GetSmallFont());
    DrawText(FString::Printf(TEXT("Bersagli: %d / 2"), Walker->GetTargetsDestroyed()),
        FLinearColor::White, Left, 120.f, GEngine->GetSmallFont());
    DrawText(FString::Printf(TEXT("Vita: %d   Nemici: %d"), Walker->GetHealth(), Walker->GetEnemiesDefeated()),
        Walker->GetHealth() > 30 ? FLinearColor::White : FLinearColor::Red,
        Left, 144.f, GEngine->GetSmallFont());
    if (Walker->GetHealth() <= 0)
        DrawText(TEXT("Sei morto. Premi Invio per riprovare."), FLinearColor::Red,
            Canvas->SizeX * .35f, Canvas->SizeY * .5f, GEngine->GetMediumFont());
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

void AHGWalker::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    GetWorld()->SpawnActor<AHGSupply>(AHGSupply::StaticClass(),
        GetActorLocation() + GetActorForwardVector() * 200.f + FVector(0, 0, 64.f),
        FRotator::ZeroRotator, Params);
    GetWorld()->SpawnActor<AHGKey>(AHGKey::StaticClass(),
        GetActorLocation() + GetActorForwardVector() * 300.f + GetActorRightVector() * 100.f + FVector(0, 0, 64.f),
        FRotator::ZeroRotator, Params);
    GetWorld()->SpawnActor<AHGDoor>(AHGDoor::StaticClass(),
        GetActorLocation() + GetActorForwardVector() * 550.f,
        GetActorRotation(), Params);
    for (const float Side : {-120.f, 120.f})
        GetWorld()->SpawnActor<AHGTarget>(AHGTarget::StaticClass(),
            GetActorLocation() + GetActorForwardVector() * 850.f + GetActorRightVector() * Side + FVector(0, 0, 64.f),
            FRotator::ZeroRotator, Params);
    GetWorld()->SpawnActor<AHGEnemy>(AHGEnemy::StaticClass(),
        GetActorLocation() + GetActorForwardVector() * 1100.f,
        FRotator::ZeroRotator, Params);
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
    Input->BindAction("Interact", IE_Pressed, this, &AHGWalker::Interact);
    Input->BindAction("Fire", IE_Pressed, this, &AHGWalker::Fire);
    Input->BindAction("Reload", IE_Pressed, this, &AHGWalker::Reload);
    Input->BindAction("Restart", IE_Pressed, this, &AHGWalker::Restart);
}

void AHGWalker::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    Kit.Update(GetWorld()->GetTimeSeconds());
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

void AHGWalker::Interact()
{
    if (bDead) return;
    FHitResult Hit;
    const FVector Origin = Camera->GetComponentLocation();
    const FVector End = Origin + Camera->GetForwardVector() * 250.f;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HGInteract), false, this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Query)) return;
    if (AHGKey* Key = Cast<AHGKey>(Hit.GetActor()))
    {
        Key->Destroy();
        bHasKey = true;
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, TEXT("Chiave raccolta"));
    }
    else if (AHGSupply* Supply = Cast<AHGSupply>(Hit.GetActor()))
    {
        Supply->Destroy();
        ++SuppliesCollected;
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green,
            FString::Printf(TEXT("Scorte raccolte: %d"), SuppliesCollected));
    }
    else if (AHGDoor* Door = Cast<AHGDoor>(Hit.GetActor()))
    {
        if (bHasKey)
        {
            Door->Open();
            bHasKey = false;
        }
        else if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, TEXT("Serve una chiave"));
    }
}

void AHGWalker::Fire()
{
    if (bDead) return;
    if (!Kit.Spend(GetWorld()->GetTimeSeconds())) return;
    FHitResult Hit;
    const FVector Origin = Camera->GetComponentLocation();
    const FVector End = Origin + Camera->GetForwardVector() * HG::Tools[0].Distance;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HGFire), false, this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Query)) return;
    if (AHGEnemy* Enemy = Cast<AHGEnemy>(Hit.GetActor()))
    {
        if (Enemy->Damage(HG::Tools[0].Power)) ++EnemiesDefeated;
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, .6f, FColor::Green, TEXT("Nemico colpito"));
    }
    else if (AHGTarget* Target = Cast<AHGTarget>(Hit.GetActor()))
    {
        if (Target->Damage(HG::Tools[0].Power)) ++TargetsDestroyed;
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, .6f, FColor::Green, TEXT("Bersaglio colpito"));
    }
}

void AHGWalker::Reload()
{
    if (bDead) return;
    if (Kit.Reload(GetWorld()->GetTimeSeconds()) && GEngine)
        GEngine->AddOnScreenDebugMessage(-1, 1.7f, FColor::Yellow, TEXT("Ricarica in corso"));
}

void AHGWalker::ReceiveDamage(int32 Amount)
{
    if (bDead || Amount <= 0) return;
    Health = FMath::Max(0, Health - Amount);
    if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Red,
        FString::Printf(TEXT("Danno: -%d"), Amount));
    if (Health == 0)
    {
        bDead = true;
        GetCharacterMovement()->DisableMovement();
    }
}

void AHGWalker::Restart()
{
    if (bDead) UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Templates/Template_Default")));
}

void AHGWalker::Forward(float Value)
{
    if (bDead) return;
    AddMovementInput(GetActorForwardVector(), Value);
}

void AHGWalker::Strafe(float Value)
{
    if (bDead) return;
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
