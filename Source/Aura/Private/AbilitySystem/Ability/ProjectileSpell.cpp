// See you in the battle


#include "AbilitySystem/Ability/ProjectileSpell.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Pawn.h"
#include "Interaction/CombatInterface.h"
#include "Actor/AuraProjectile.h"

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


void UProjectileSpell::SpawnProjectiles(FVector AimLocation, const struct FGameplayTag SocketTag, AActor* HomingTarget)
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
	
	FRotator Rotation = (AimLocation - SocketLocation).Rotation();
	const FVector Forward = Rotation.Vector();
	const FVector LeftOfSpread = Forward.RotateAngleAxis(-ProjectileSpread / 2.f,FVector::UpVector);
	const FVector RightOfSpread = Forward.RotateAngleAxis(ProjectileSpread / 2.f,FVector::UpVector);
	
	
	const int32 NumProjectiles = FMath::Min(MaxNumProjectiles,GetAbilityLevel());
	if (NumProjectiles > 1)
	{
		for (int i = 0 ; i < NumProjectiles ; ++i)
		{
			
		}
	}
	else
	{
		// Single Projectile
	}
}
