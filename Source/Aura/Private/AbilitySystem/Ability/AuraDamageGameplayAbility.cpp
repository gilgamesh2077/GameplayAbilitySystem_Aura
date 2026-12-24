// See you in the battle


#include "AbilitySystem/Ability/AuraDamageGameplayAbility.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"


void UAuraDamageGameplayAbility::CauseDamage(AActor* TargetActor)
{
	FDamageEffectParams Params = MakeDamageEffectParamsFromClassDefaults(TargetActor);
	FVector Forward = GetAvatarActorFromActorInfo()->GetActorForwardVector();
	Forward.Z = .5f;
	Params.KnockbackImpulse = Forward*Params.KnockbackMagnitude;
	UAuraAbilitySystemLibrary::ApplyDamageEffect(Params);
	
}

FDamageEffectParams UAuraDamageGameplayAbility::MakeDamageEffectParamsFromClassDefaults(AActor* TargetActor) const 
{
	FDamageEffectParams Params;
	Params.WorldContextObject = GetAvatarActorFromActorInfo();
	Params.DamageGameplayEffectClass = DamageEffectClass;
	Params.SourceAbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	Params.TargetAbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	Params.BaseDamage = Damage.GetValueAtLevel(GetAbilityLevel());
	Params.AbilityLevel = GetAbilityLevel();
	Params.DamageType = DamageType;
	Params.DebuffChance = DebuffChance;
	Params.Character_DeathImpulseMagnitude = Character_DeathImpulseMagnitude;
	Params.Weapon_DeathImpulseMagnitude = Weapon_DeathImpulseMagnitude;
	Params.KnockbackMagnitude = KnockbackMagnitude;
	Params.KnockbackChance = KnockbackChance;
	return Params;
}

float UAuraDamageGameplayAbility::GetDamageAtLevel() const 
{
	return Damage.GetValueAtLevel(GetAbilityLevel());
}

