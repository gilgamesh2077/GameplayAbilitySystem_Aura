#pragma once

#include "GameplayEffectTypes.h"
#include "AuraAbilityTypes.generated.h"

class UGameplayEffect;

USTRUCT(BlueprintType)
struct FDamageEffectParams
{
	GENERATED_BODY()
	
	FDamageEffectParams(){};
	
	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject = nullptr;
	
	UPROPERTY()
	TSubclassOf<UGameplayEffect> DamageGameplayEffectClass = nullptr;
	
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> SourceAbilitySystemComponent;
	
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> TargetAbilitySystemComponent;
	
	UPROPERTY()
	float BaseDamage = 0.f;
	
	UPROPERTY()
	float AbilityLevel = 1.f;
	
	UPROPERTY()
	FGameplayTag DamageType  = FGameplayTag();
	
	UPROPERTY()
	float DebuffChance = 0.f;
	
	UPROPERTY()
	float Character_DeathImpulseMagnitude = 0.f;
	
	UPROPERTY()
	float Weapon_DeathImpulseMagnitude = 0.f;
	
	UPROPERTY()
	FVector Character_DeathImpulse = FVector::ZeroVector;
	
	UPROPERTY()
	FVector Weapon_DeathImpulse = FVector::ZeroVector;
	
	UPROPERTY()
	float KnockbackMagnitude = 60.f;
	
	UPROPERTY()
	float KnockbackChance = 60.f;
	
	UPROPERTY()
	FVector KnockbackImpulse = FVector::ZeroVector;
	
	UPROPERTY(BlueprintReadWrite)
	bool bIsRadiusDamage = false;
	
	UPROPERTY(BlueprintReadWrite)
	float RadiusDamageInnerRadius = 0.f;
	
	UPROPERTY(BlueprintReadWrite)
	float RadiusDamageOuterRadius = 0.f;
	
	UPROPERTY(BlueprintReadWrite)
	FVector RadiusDamageOrigin = FVector::ZeroVector;
};



USTRUCT(BlueprintType)
struct FAuraGameplayEffectContext : public FGameplayEffectContext
{
	GENERATED_BODY()
	
public:
	bool IsCriticalHit()const { return bIsCriticalHit; }
	bool IsBlockedHit()const { return bIsBlockedHit; }
	bool IsSuccessfulDebuff()const { return bIsSuccessfulDebuff; }
	bool IsKnockback()const { return bKnockback; }
	FGameplayTag GetDamageType()const { return DamageType.IsValid() ? *DamageType : FGameplayTag::EmptyTag; }
	FVector GetCharacter_DeathImpulse() const {return Character_DeathImpulse;}
	FVector GetWeapon_DeathImpulse() const {return Weapon_DeathImpulse;}
	FVector GetKnockbackImpulse() const {return KnockbackImpulse;}
	bool IsRadiusDamage() const {return bIsRadiusDamage;}
	float GetRadiusDamageInnerRadius() const {return RadiusDamageInnerRadius;}
	float GetRadiusDamageOuterRadius() const {return RadiusDamageOuterRadius;}
	FVector GetRadiusDamageOrigin() const {return RadiusDamageOrigin;}
	
	void SetIsCriticalHit(bool b) { bIsCriticalHit = b; }
	void SetIsBlockedHit(bool b) { bIsBlockedHit = b; }
	void SetIsSuccessfulDebuff(bool b) { bIsSuccessfulDebuff = b; }
	void SetIsKnockback(bool b) { bKnockback = b; }
	void SetCharacter_DeathImpulse(const FVector& InImpulse) { Character_DeathImpulse = InImpulse;}
	void SetWeapon_DeathImpulse(const FVector& InImpulse) { Weapon_DeathImpulse = InImpulse;}
	void SetDamageType(const FGameplayTag& InDamageType)
	{
		if (!DamageType.IsValid())
		{
			DamageType = MakeShared<FGameplayTag>();
		}
		*DamageType = InDamageType;
	}
	void SetKnockbackImpulse(const FVector& InImpulse) { KnockbackImpulse = InImpulse;}
	void SetIsRadiusDamage(bool bInIsRadiusDamage) {bIsRadiusDamage = bInIsRadiusDamage;}
	void SetRadiusDamageInnerRadius(float InRadiusDamageInnerRadius) {RadiusDamageInnerRadius = InRadiusDamageInnerRadius;}
	void SetRadiusDamageOuterRadius(float InRadiusDamageOuterRadius) {RadiusDamageOuterRadius = InRadiusDamageOuterRadius;}
	void SetRadiusDamageOrigin(const FVector& InRadiusDamageOrigin) {RadiusDamageOrigin = InRadiusDamageOrigin;}
	
	virtual UScriptStruct* GetScriptStruct() const override
	{
		return StaticStruct();
	}

	virtual FGameplayEffectContext* Duplicate() const override
	{
		FAuraGameplayEffectContext* NewContext = new FAuraGameplayEffectContext();
		*NewContext = *this;
		// *this copies the TSharedPtr shallowly - give the duplicate its own tag object,
		// otherwise both contexts would mutate the same FGameplayTag.
		if (DamageType.IsValid())
		{
			NewContext->DamageType = MakeShared<FGameplayTag>(*DamageType);
		}
		if (GetHitResult())
		{
			// Does a deep copy of the hit result
			NewContext->AddHitResult(*GetHitResult(), true);
		}
		return NewContext;
	}

	virtual bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess) override;
protected:
	
	UPROPERTY()
	FVector KnockbackImpulse = FVector::ZeroVector;
	
	UPROPERTY()
	bool bKnockback = false;
	
	UPROPERTY()
	bool bIsBlockedHit = false;
	
	UPROPERTY()
	bool bIsCriticalHit = false;
	
	UPROPERTY()
	bool bIsSuccessfulDebuff = false;
	
	TSharedPtr<FGameplayTag> DamageType;
	
	UPROPERTY()
	FVector Character_DeathImpulse = FVector::ZeroVector;
	
	UPROPERTY()
	FVector Weapon_DeathImpulse = FVector::ZeroVector;
	
	UPROPERTY()
	bool bIsRadiusDamage = false;
	
	UPROPERTY()
	float RadiusDamageInnerRadius = 0.f;
	
	UPROPERTY()
	float RadiusDamageOuterRadius = 0.f;
	
	UPROPERTY()
	FVector RadiusDamageOrigin = FVector::ZeroVector;
};

template<>
struct TStructOpsTypeTraits<FAuraGameplayEffectContext> : public TStructOpsTypeTraitsBase2<FAuraGameplayEffectContext>
{
	enum
	{
		WithNetSerializer = true,
		WithCopy = true
	};
};
