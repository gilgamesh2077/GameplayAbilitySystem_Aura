// See you in the battle


#include "AbilitySystem/Ability/ProjectileSpell.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AuraGameplayTags.h"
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


