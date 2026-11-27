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
};



USTRUCT(BlueprintType)
struct FAuraGameplayEffectContext : public FGameplayEffectContext
{
	GENERATED_BODY()
	
public:
	bool IsCriticalHit()const { return bIsCriticalHit; }
	bool IsBlockedHit()const { return bIsBlockedHit; }
	bool IsSuccessfulDebuff()const { return bIsSuccessfulDebuff; }
	
	FGameplayTag GetDamageType()const { return DamageType.IsValid() ? *DamageType : FGameplayTag::EmptyTag; }
	
	void SetIsCriticalHit(bool b) { bIsCriticalHit = b; }
	void SetIsBlockedHit(bool b) { bIsBlockedHit = b; }
	void SetIsSuccessfulDebuff(bool b) { bIsSuccessfulDebuff = b; }
	void SetDamageType(const FGameplayTag& InDamageType)
	{
		if (!DamageType.IsValid())
		{
			DamageType = MakeShared<FGameplayTag>();
		}
		*DamageType = InDamageType;
	}
	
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
	bool bIsBlockedHit = false;
	
	UPROPERTY()
	bool bIsCriticalHit = false;
	
	UPROPERTY()
	bool bIsSuccessfulDebuff = false;
	
	TSharedPtr<FGameplayTag> DamageType;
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