// See you in the battle


#include "AbilitySystem/Ability/ProjectileSpell.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "GameFramework/Pawn.h"
#include "Interaction/CombatInterface.h"
#include "Actor/AuraProjectile.h"
#include "Interaction/EnemyInterface.h"
#include "GameFramework/ProjectileMovementComponent.h"

void UProjectileSpell::SpawnProjectile_Implementation(FVector AimLocation ,const struct FGameplayTag SocketTag)
{
	if (!HasAuthority(&CurrentActivationInfo) || !ProjectileClass) return;

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor) return;

	const UAbilitySystemComponent* SourceASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AvatarActor);
	if (!SourceASC) return;

	const FVector SocketLocation = ICombatInterface::Execute_GetCombatSocketLocation(
		AvatarActor,
		SocketTag);

	FTransform SpawnTransform;
	AimLocation.Z = SocketLocation.Z;
	FRotator Rotation = (AimLocation - SocketLocation).Rotation();
	SpawnTransform.SetRotation(Rotation.Quaternion());
	SpawnTransform.SetLocation(SocketLocation);

	AAuraProjectile* Projectile = GetWorld()->SpawnActorDeferred<AAuraProjectile>(
		ProjectileClass,
		SpawnTransform,
		GetOwningActorFromActorInfo(),
		Cast<APawn>(AvatarActor),
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	Projectile->DamageEffectParams = MakeDamageEffectParamsFromClassDefaults();
	
	Projectile->FinishSpawning(SpawnTransform);
}


void UProjectileSpell::SpawnProjectiles(FVector AimLocation, const struct FGameplayTag SocketTag, AActor* InHomingTarget)
{
	if (!HasAuthority(&CurrentActivationInfo) || !ProjectileClass) return;
	
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor) return;

	const UAbilitySystemComponent* SourceASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AvatarActor);
	if (!SourceASC) return;

	const FVector SocketLocation = ICombatInterface::Execute_GetCombatSocketLocation(
		AvatarActor,
		SocketTag);
	
	const FVector ClickPoint = AimLocation; //真实打击点
	AimLocation.Z = SocketLocation.Z;
	FRotator Rotation = (AimLocation - SocketLocation).Rotation();
	const FVector Forward = Rotation.Vector();
	NumProjectiles = FMath::Min(MaxNumProjectiles,GetAbilityLevel());
	
	TArray<FRotator> Rotations = UAuraAbilitySystemLibrary::EvenlySpacedRotators(Forward,FVector::UpVector,ProjectileSpread,NumProjectiles);
	
	for (FRotator& Rot : Rotations)
	{
		FTransform SpawnTransform;
		SpawnTransform.SetRotation(Rot.Quaternion());
		SpawnTransform.SetLocation(SocketLocation);

		AAuraProjectile* Projectile = GetWorld()->SpawnActorDeferred<AAuraProjectile>(
			ProjectileClass,
			SpawnTransform,
			GetOwningActorFromActorInfo(),
			Cast<APawn>(AvatarActor),
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		

		Projectile->DamageEffectParams = MakeDamageEffectParamsFromClassDefaults();
		
		// 追踪参数必须在 FinishSpawning 之前填好：
		// 这些字段要进初始复制包，客户端才能跑出同一条曲线
		// （否则客户端的 ProjectileMovement 只有 CDO 默认值：无追踪、550 初速）
		const float HomingAccel = FMath::FRandRange(HomingAccelerationMin,HomingAccelerationMax);
		// 只有"真敌人"才复制引用；地板/墙这类命中对象只走 ClickPoint 分支，
		// 否则客户端会去追它们的 RootComponent（常常在地图原点）
		const bool bEnemyTarget = bLaunchHomingProjectiles
			&& InHomingTarget && InHomingTarget->Implements<UEnemyInterface>();
		Projectile->RepHomingTargetLocation = bLaunchHomingProjectiles ? ClickPoint : FVector::ZeroVector;
		Projectile->RepHomingAcceleration = bLaunchHomingProjectiles ? HomingAccel : 0.f;
		Projectile->ProjectileMovement->bIsHomingProjectile = bLaunchHomingProjectiles;
		Projectile->HomingTarget = bEnemyTarget ? InHomingTarget : nullptr;
		
		Projectile->FinishSpawning(SpawnTransform);
		
		// 服务器的追踪目标组件：等 actor 生成完再建，避免在 deferred spawn 期间注册组件
		if (bLaunchHomingProjectiles)
		{
			if (bEnemyTarget)
			{
				Projectile->ProjectileMovement->HomingTargetComponent = InHomingTarget->GetRootComponent();
			}
			else
			{
				USceneComponent* Point = NewObject<USceneComponent>(Projectile);
				Point->RegisterComponent();
				Point->SetWorldLocation(ClickPoint);
				Projectile->HomingTargetSceneComponent = Point;
				Projectile->ProjectileMovement->HomingTargetComponent = Point;
			}
			
			Projectile->ProjectileMovement->HomingAccelerationMagnitude = HomingAccel;
		}
		
		
	}
	// 生成完毕后，即将技能追踪目标清除
	HomingTarget = nullptr;
}
