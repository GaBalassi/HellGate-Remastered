#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "HGRules.h"
#include "HGWalker.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UStaticMeshComponent;

namespace HG
{
    constexpr float Walk=380, Gravity=2500, Height=120;
    struct FJumpWindow
    {
        double Edge=-1, Pending=-1;
        bool Used=true;
        void Ground(double T) { Edge=T+.10; Used=false; }
        void Press(double T) { Pending=T+.12; }
        bool Consume(double T)
        {
            if (Used || T>Pending || T>Edge) return false;
            Pending=-1; Used=true; return true;
        }
    };
}

UCLASS()
class AHGSupply : public AActor
{
    GENERATED_BODY()

public:
    AHGSupply();

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class AHGKey : public AHGSupply
{
    GENERATED_BODY()

public:
    AHGKey();
};

UCLASS()
class AHGDoor : public AActor
{
    GENERATED_BODY()

public:
    AHGDoor();
    virtual void Tick(float DeltaTime) override;
    void Open();

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    bool bOpening = false;
    float OpenYaw = 0.f;
};

UCLASS()
class AHGTarget : public AActor
{
    GENERATED_BODY()

public:
    AHGTarget();
    bool Damage(int32 Amount);

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    int32 Health = 50;
};

UCLASS()
class AHGEnemy : public AActor
{
    GENERATED_BODY()

public:
    AHGEnemy();
    virtual void Tick(float DeltaTime) override;
    bool Damage(int32 Amount);

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    int32 Health = 100;
    double NextAttack = 0;
};

UCLASS()
class AHGWalker : public ACharacter
{
    GENERATED_BODY()

public:
    AHGWalker();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void CheckJumpInput(float DeltaTime) override;
    virtual void Tick(float DeltaTime) override;
    float GetStamina() const { return Stamina; }
    int32 GetSuppliesCollected() const { return SuppliesCollected; }
    bool HasKey() const { return bHasKey; }
    int32 GetLoadedAmmo() const { return Kit.Loaded[0]; }
    int32 GetReserveAmmo() const { return Kit.Total[0] - Kit.Loaded[0]; }
    bool IsReloading() const { return Kit.Ready > 0; }
    int32 GetTargetsDestroyed() const { return TargetsDestroyed; }
    int32 GetHealth() const { return Health; }
    int32 GetEnemiesDefeated() const { return EnemiesDefeated; }
    void ReceiveDamage(int32 Amount);

private:
    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;
    UPROPERTY()
    TObjectPtr<USpotLightComponent> Flashlight;
    HG::FJumpWindow Window;
    bool bSprinting = false;
    bool bQuiet = false;
    bool bAiming = false;
    float Stamina = 1.f;
    int32 SuppliesCollected = 0;
    bool bHasKey = false;
    HG::FInventory Kit;
    int32 TargetsDestroyed = 0;
    int32 Health = 100;
    int32 EnemiesDefeated = 0;
    bool bDead = false;
    void Forward(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void Look(float Value);
    void PressJump();
    void StartSprint();
    void StopSprint();
    void ToggleFlashlight();
    void StartQuiet();
    void StopQuiet();
    void StartAim();
    void StopAim();
    void StartCrouch();
    void StopCrouch();
    void Interact();
    void Fire();
    void Reload();
    void Restart();
};

UCLASS()
class AHGHud : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};

UCLASS()
class AHGMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AHGMode();
};
