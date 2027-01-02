// An enemy bullet: flies straight, hurts the first pawn it touches (not enemies), pops on walls.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirEnemyProjectile.generated.h"

class UNiagaraSystem;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirEnemyProjectile : public AActor
{
	GENERATED_BODY()

public:
	ANoirEnemyProjectile();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	/** Demon rounds use the ink plane. Boss bullets retain their custom mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> Movement;

	/** Played where it hits (NS_BulletBurst). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.1"))
	float MaxLifetime = 6.f;

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void Launch(const FVector& Velocity, float InDamage);

	UFUNCTION(BlueprintPure, Category = "Projectile")
	float GetDamage() const { return Damage; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStop(const FHitResult& Hit);

	void Pop(const FVector& Where);
	void SetUpInkRound();

	UPROPERTY() TObjectPtr<UStaticMesh> InkPlane;
	UPROPERTY() TObjectPtr<UMaterialInterface> InkMaterial;
	UPROPERTY() TObjectPtr<UTexture> InkDrop;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> InkOutline;

	float Damage = 100.f;
	bool bPopped = false;
};
