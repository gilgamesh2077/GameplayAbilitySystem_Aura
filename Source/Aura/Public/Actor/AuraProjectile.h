// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "AuraAbilityTypes.h"
#include "GameFramework/Actor.h"
#include "AuraProjectile.generated.h"

class UNiagaraSystem;
class USphereComponent;
class UProjectileMovementComponent;
class UAudioComponent;
UCLASS()
class AURA_API AAuraProjectile : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AAuraProjectile();
	
	virtual void Destroyed() override;
	
	/** bHit 是 UPROPERTY(Replicated)，没有这个注册就永远不会复制 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;
	
	UPROPERTY(BlueprintReadWrite ,meta = (ExposeOnSpawn = true))
	FDamageEffectParams DamageEffectParams;
	
	/** 追敌人时复制这个引用，客户端直接用它的 RootComponent 当追踪目标 */
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedMotion)
	AActor* HomingTarget = nullptr;
	
	UPROPERTY()
	TObjectPtr<USceneComponent> HomingTargetSceneComponent;
	
	/**
	 * 运动参数只在服务器掷一次随机数，再复制给客户端。
	 * 之前客户端的 ProjectileMovement 拿的是 CDO 的默认值（550、无追踪目标），
	 * 所以本地模拟出来永远是直线，而且速度和服务器不一致。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedMotion)
	FVector RepHomingTargetLocation = FVector::ZeroVector;
	
	UPROPERTY(Replicated)
	float RepHomingAcceleration = 0.f;
	
	UPROPERTY(Replicated)
	float RepInitialSpeed = 0.f;
	
	UPROPERTY(Replicated)
	float RepMaxSpeed = 0.f;
	
	/** 服务器/客户端共用：把（复制来的）运动参数应用到 ProjectileMovement 并搭好追踪目标 */
	void ApplyReplicatedMotion();
	
	virtual void PostNetInit() override;
	
	UFUNCTION()
	void OnRep_ReplicatedMotion();
	
	UPROPERTY(EditDefaultsOnly)
	float MaxInitialSpeed = 1600.f;
	
	UPROPERTY(EditDefaultsOnly)
	float MinInitialSpeed = 1000.f;
	
	UPROPERTY(EditDefaultsOnly)
	float Acceleration = 300.f;
	
	UPROPERTY(EditDefaultsOnly)
	float MaxSpeed = 2000;
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float LifeSpan = 15.f;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	void OnHit();
	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,int32 OtherBodyIndex,bool bFromSweep,const FHitResult& SweepResult);
	
	virtual void Tick(float DeltaSeconds) override;
private:
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Sphere;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UNiagaraSystem> ImpactEffect;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> ImpactSound;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundBase> LoopingSound;
	
	UPROPERTY()
	TObjectPtr<UAudioComponent> LoopingSoundComponent;
	
	
	
	UPROPERTY(Replicated)
	bool bHit = false;
	
	/** 初速/最大速度只需要同步一次，OnRep 晚到时不要重复改写飞行中的速度 */
	bool bMotionApplied = false;
};
