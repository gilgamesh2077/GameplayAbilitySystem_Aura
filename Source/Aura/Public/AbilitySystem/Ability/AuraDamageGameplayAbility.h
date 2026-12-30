// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "AuraGameplayAbility.h"
#include "AuraAbilityTypes.h"
#include "AuraDamageGameplayAbility.generated.h"

/**
 * 
 */
UCLASS()
class AURA_API UAuraDamageGameplayAbility : public UAuraGameplayAbility
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintCallable)
	void CauseDamage(AActor* TargetActor);
	
	UFUNCTION(BlueprintPure)
	FDamageEffectParams MakeDamageEffectParamsFromClassDefaults(AActor* TargetActor = nullptr , FVector InRadiusDamageOrigin = FVector::ZeroVector) const;
	
	UFUNCTION(BlueprintPure)
	float GetDamageAtLevel() const;
	
	protected:
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> DamageEffectClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	FGameplayTag DamageType;
	
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	FScalableFloat Damage;
	
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float DebuffChance = 20.f;
	
	UPROPERTY(EditDefaultsOnly , Category = "Damage")
	float Character_DeathImpulseMagnitude = 60.f;
	
	UPROPERTY(EditDefaultsOnly , Category = "Damage")
	float Weapon_DeathImpulseMagnitude = 60.f;
	
	UPROPERTY(EditDefaultsOnly , Category = "Knockback")
	float KnockbackMagnitude = 60.f;
	
	UPROPERTY(EditDefaultsOnly , Category = "Knockback")
	float KnockbackChance = 60.f;
	
	UPROPERTY(EditDefaultsOnly , Category = "Damage")
	bool bIsRadiusDamage = false;
	
	UPROPERTY(EditDefaultsOnly , BlueprintReadOnly, Category = "Damage")
	float RadiusDamageInnerRadius = 0.f;
	
	UPROPERTY(EditDefaultsOnly , BlueprintReadOnly, Category = "Damage")
	float RadiusDamageOuterRadius = 0.f;
};
