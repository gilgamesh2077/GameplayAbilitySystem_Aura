// See you in the battle


#include "AbilitySystem/ExecCalc_Damage.h"
#include "AbilitySystemComponent.h"
#include "AuraAbilityTypes.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/CharacterClassInfo.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "Interaction/CombatInterface.h"
#include "Aura/AuraLogChannels.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"


static float CalculateRadialScale(double Distance, float Inner, float Outer)
{
	if (Outer <= Inner || Distance <= Inner) return 1.f;
	const float Alpha = FMath::Min(1.f, static_cast<float>((Distance - Inner) / (Outer - Inner)));
	return FMath::Lerp(0.1f, 1.f, FMath::Square(1.f - Alpha));
}

struct AuraDamageStatics
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);
	DECLARE_ATTRIBUTE_CAPTUREDEF(BlockChance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(ArmorPenetration);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitChance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitDamage);
	
	DECLARE_ATTRIBUTE_CAPTUREDEF(FireResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(ArcaneResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(LightningResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(PhysicalResistance);
	
	AuraDamageStatics()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,Armor,Target,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,BlockChance,Target,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,ArmorPenetration,Source,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,CriticalHitChance,Source,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,CriticalHitResistance,Target,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,CriticalHitDamage,Source,false);
		
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,FireResistance,Target,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,ArcaneResistance,Target,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,LightningResistance,Target,false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet,PhysicalResistance,Target,false);
	}
};

static const AuraDamageStatics& DamageStatics()
{
	static AuraDamageStatics DStatics;
	return DStatics;
}

// Built lazily on first use. Native gameplay tags are initialized during
// UAssetManager::StartInitialLoading(), which runs AFTER module load (when the
// CDO and DamageStatics() above are constructed). Building this map in the
// struct constructor would therefore key it by empty tags, so we defer it here.
static const TMap<FGameplayTag, FGameplayEffectAttributeCaptureDefinition>& GetTagsToCaptureDefs()
{
	static const TMap<FGameplayTag, FGameplayEffectAttributeCaptureDefinition> TagsToCaptureDefs = []
	{
		TMap<FGameplayTag, FGameplayEffectAttributeCaptureDefinition> Map;
		
		const FAuraGameplayTags& Tags = FAuraGameplayTags::Get();
		const AuraDamageStatics& D = DamageStatics();
		
		Map.Add(Tags.Attributes_Secondary_Armor, D.ArmorDef);
		Map.Add(Tags.Attributes_Secondary_BlockChance, D.BlockChanceDef);
		Map.Add(Tags.Attributes_Secondary_ArmorPenetration, D.ArmorPenetrationDef);
		Map.Add(Tags.Attributes_Secondary_CriticalHitChance, D.CriticalHitChanceDef);
		Map.Add(Tags.Attributes_Secondary_CriticalHitResistance, D.CriticalHitResistanceDef);
		Map.Add(Tags.Attributes_Secondary_CriticalHitDamage, D.CriticalHitDamageDef);
		
		Map.Add(Tags.Attributes_Resistance_Fire, D.FireResistanceDef);
		Map.Add(Tags.Attributes_Resistance_Arcane, D.ArcaneResistanceDef);
		Map.Add(Tags.Attributes_Resistance_Lightning, D.LightningResistanceDef);
		Map.Add(Tags.Attributes_Resistance_Physical, D.PhysicalResistanceDef);
		
		return Map;
	}();
	
	return TagsToCaptureDefs;
}


UExecCalc_Damage::UExecCalc_Damage()
{
	RelevantAttributesToCapture.Add(DamageStatics().ArmorDef);
	RelevantAttributesToCapture.Add(DamageStatics().BlockChanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().ArmorPenetrationDef);
	RelevantAttributesToCapture.Add(DamageStatics().CriticalHitChanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().CriticalHitResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().CriticalHitDamageDef);
	
	RelevantAttributesToCapture.Add(DamageStatics().FireResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().ArcaneResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().LightningResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().PhysicalResistanceDef);
}

void UExecCalc_Damage::DetermineDebuff(const FGameplayEffectCustomExecutionParameters& ExecutionParams, const FGameplayEffectSpec& Spec, FAggregatorEvaluateParameters EvaluationParameters) const
{
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
	
	for (TTuple<FGameplayTag,FGameplayTag> Pair : GameplayTags.DamageTypesToDebuffs)
	{
		FGameplayTag& DamageType = Pair.Key;
		const FGameplayTag& DebuffType = Pair.Value;
		const float TypeDamage = Spec.GetSetByCallerMagnitude(DamageType,false,-1.f);
		if (TypeDamage > -.5f)
		{
			const float SourceDebuffChance = Spec.GetSetByCallerMagnitude(GameplayTags.Debuff_Chance,false,-1.f);
            		
			// 必须用 Find：TMap 的 const operator[] 内部是 FindChecked，
			// 只加了 DamageTypesToDebuffs 却漏配 DamageTypesToResistances 时不是跳过而是直接 check 崩溃。
			const FGameplayTag* ResistanceTag = GameplayTags.DamageTypesToResistances.Find(DamageType);
			if (!ResistanceTag)
			{
				UE_LOG(LogAura, Warning, TEXT("[Debuff] DamageType %s has no resistance mapping"), *DamageType.ToString());
				continue;
			}
			
			const FGameplayEffectAttributeCaptureDefinition* ResistanceCaptureDef = GetTagsToCaptureDefs().Find(*ResistanceTag);
			if (!ResistanceCaptureDef)
			{
				UE_LOG(LogAura, Warning, TEXT("[Debuff] Resistance tag %s has no capture definition"), *ResistanceTag->ToString());
				continue;
			}
			
			float TargetDebuffResistance = 0.f;
			ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(*ResistanceCaptureDef,EvaluationParameters,TargetDebuffResistance);
			TargetDebuffResistance = FMath::Max<float>(TargetDebuffResistance,0.f);
			const float EffectiveDebuffChance = SourceDebuffChance*(100.f - TargetDebuffResistance) / 100.f;
			const bool bDebuff  = FMath::RandRange(1,100) <= EffectiveDebuffChance;
			if (bDebuff)
			{
				FGameplayEffectContextHandle ContextHandle = Spec.GetContext();
				
				UAuraAbilitySystemLibrary::SetIsSuccessfulDebuff(ContextHandle,true);
				UAuraAbilitySystemLibrary::SetDamageType(ContextHandle,DamageType);
			}
		}	
		
	}
}

void UExecCalc_Damage::DetermineKnockback(const FGameplayEffectSpec& Spec) const
{
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
	const float SourceKnockbackChance = Spec.GetSetByCallerMagnitude(GameplayTags.Knockback_Chance,false,-1.f);
	if (const bool bKnockback = FMath::RandRange(1,100) <= SourceKnockbackChance)
	{
		FGameplayEffectContextHandle ContextHandle = Spec.GetContext();
		UAuraAbilitySystemLibrary::SetIsKnockback(ContextHandle,bKnockback);
	}
}


void UExecCalc_Damage::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
                                              FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
	const UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();
	
	AActor* SourceAvatar = SourceASC ? SourceASC->GetAvatarActor() : nullptr;
	AActor* TargetAvatar = TargetASC ? TargetASC->GetAvatarActor() : nullptr;
	
	int32 SourceAvatarLevel = 1;
	if (SourceAvatar->Implements<UCombatInterface>())
		SourceAvatarLevel = ICombatInterface::Execute_GetAuraCharacterLevel(SourceAvatar);
	int32 TargetAvatarLevel = 1;
	if (TargetAvatar->Implements<UCombatInterface>())
		TargetAvatarLevel = ICombatInterface::Execute_GetAuraCharacterLevel(TargetAvatar);
	
	
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	FGameplayEffectContextHandle EffectContextHandle = Spec.GetContext();
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	// 无敌：目标带有 Status.Invulnerable 标签时直接返回，不结算任何伤害
	if (TargetTags && TargetTags->HasTag(FAuraGameplayTags::Get().Status_Invulnerable))
	{
		return;
	}

	FAggregatorEvaluateParameters EvaluationParameters;
	EvaluationParameters.SourceTags = SourceTags;
	EvaluationParameters.TargetTags = TargetTags;
	
	float DamageScale = 1.f;
	if (UAuraAbilitySystemLibrary::IsRadiusDamage(EffectContextHandle))
	{
		const FVector Origin = UAuraAbilitySystemLibrary::GetRadiusDamageOrigin(EffectContextHandle);
		const double Distance = FVector::Dist2D(Origin, TargetAvatar->GetActorLocation());
		const float Outer = UAuraAbilitySystemLibrary::GetRadiusDamageOuterRadius(EffectContextHandle);
		const float Inner = FMath::Max(0.f, UAuraAbilitySystemLibrary::GetRadiusDamageInnerRadius(EffectContextHandle));
		const ACharacter* Character = Cast<ACharacter>(TargetAvatar);
		const float Radius = Character ? Character->GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.f;
		// The overlap query can select a character whose center is outside the blast.
		if (Outer > 0.f && Distance > Outer + Radius)
		{
			return;
		}
		DamageScale = CalculateRadialScale(Distance, Inner, Outer);
	}

	// Knockback
	DetermineKnockback(Spec);
	
	// Debuff
	DetermineDebuff(ExecutionParams, Spec, EvaluationParameters);
	
	// Get Damage Set by Caller
	
	float Damage = 0.f;
	
	for (const auto& Pair :FAuraGameplayTags::Get().DamageTypesToResistances)
	{
		const FGameplayTag DamageTypeTag = Pair.Key;
		const FGameplayTag ResistanceTag = Pair.Value;
		
		checkf(GetTagsToCaptureDefs().Contains(ResistanceTag), TEXT("TagsToCaptureDefs doesn't contain Tag: [%s] in ExeCalc_Damage"),*ResistanceTag.ToString());
		const FGameplayEffectAttributeCaptureDefinition CaptureDef = GetTagsToCaptureDefs()[ResistanceTag];
		
		float DamageTypeValue = Spec.GetSetByCallerMagnitude(DamageTypeTag ,false);
		
		float Resistance = 0.f;
		
		ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(CaptureDef,EvaluationParameters,Resistance);
		Resistance = FMath::Clamp<float>(Resistance,0.f,100.f);
		
		DamageTypeValue *= (100.f - Resistance)/ 100.f;
		
		Damage += DamageTypeValue;
	}
	
	// get coefficient
	const UCharacterClassInfo* CharacterClassInfo = UAuraAbilitySystemLibrary::GetCharacterClassInfo(SourceAvatar);
	if (!CharacterClassInfo || !CharacterClassInfo->DamageCalculationCoefficients)
	{
		return;
	}
	
	// Capture BlockChance on Target, and determine if there was a successful Block
	float TargetBlockChance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().BlockChanceDef,EvaluationParameters,TargetBlockChance);
	TargetBlockChance = FMath::Max<float>(TargetBlockChance,0.f);
	
	const bool bBlocked = FMath::RandRange(1,100) <= TargetBlockChance;
	UAuraAbilitySystemLibrary::SetIsBlockedHit(EffectContextHandle,bBlocked);
	
	// If Block, halve the damage.
	Damage = bBlocked ? Damage * 0.5f : Damage;
	
	// ArmorPenetration ignores a percentage of the Target's Armor.
	float TargetArmor = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().ArmorDef,EvaluationParameters,TargetArmor);
	TargetArmor = FMath::Max<float>(TargetArmor,0.f);
	
	float SourceArmorPenetration = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().ArmorPenetrationDef,EvaluationParameters,SourceArmorPenetration);
	SourceArmorPenetration = FMath::Max<float> (SourceArmorPenetration,0.f);
	
	
	const FRealCurve* ArmorPenetrationCurve = CharacterClassInfo->DamageCalculationCoefficients->FindCurve(FName("ArmorPenetration"),FString());
	if (!ArmorPenetrationCurve) return;
	const float ArmorPenetrationCoefficient = ArmorPenetrationCurve->Eval(SourceAvatarLevel);
	
	// ArmorPenetration ignores a percentage of The Target's Armor
	const float EffectiveArmor = TargetArmor * (100 - SourceArmorPenetration * ArmorPenetrationCoefficient) / 100.f;
	
	const FRealCurve* EffectiveArmorCurve = CharacterClassInfo->DamageCalculationCoefficients->FindCurve(FName("EffectiveArmor"),FString());
	if (!EffectiveArmorCurve) return;
	const float EffectiveArmorCoefficient = EffectiveArmorCurve->Eval(TargetAvatarLevel);
	
	// Armor ignores a percentage of incoming Damage
	Damage *= (100 - EffectiveArmor * EffectiveArmorCoefficient) / 100.f;
	
	
	// Capture Critical Hit Chance on Source ,and determine if there was a Critical Hit
	float SourceCriticalHitChance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().CriticalHitChanceDef,EvaluationParameters,SourceCriticalHitChance);
	SourceCriticalHitChance = FMath::Max<float>(SourceCriticalHitChance,0.f);
	
	// Capture Critical Hit Resistance on Target , and determine if there was a Critical Hit Resistance
	float TargetCriticalHitResistance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().CriticalHitResistanceDef,EvaluationParameters,TargetCriticalHitResistance);
	TargetCriticalHitResistance = FMath::Max<float>(TargetCriticalHitResistance,0.f);
	
	const FRealCurve* CriticalHitResistanceCurve = CharacterClassInfo->DamageCalculationCoefficients->FindCurve(FName("CriticalHitResistance"),FString());
	if (!CriticalHitResistanceCurve) return;
	const float CriticalHitResistanceCoefficient = CriticalHitResistanceCurve->Eval(TargetAvatarLevel);
	
	float EffectiveCriticalHitChance = SourceCriticalHitChance - TargetCriticalHitResistance * CriticalHitResistanceCoefficient;
	EffectiveCriticalHitChance = FMath::Max<float>(EffectiveCriticalHitChance,0.f);
	
	const bool bCriticalHit = FMath::RandRange(1,100) <= EffectiveCriticalHitChance;
	
	UAuraAbilitySystemLibrary::SetIsCriticalHit(EffectContextHandle,bCriticalHit);
	
	// if CriticalHit happens , bonus Damage
	if (bCriticalHit)
	{
		// Capture Critical Hit Damage on Source
		float SourceCriticalHitDamage = 0.f;
		ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().CriticalHitDamageDef,EvaluationParameters,SourceCriticalHitDamage);
		SourceCriticalHitDamage = FMath::Max<float>(SourceCriticalHitDamage,0.f);
		
		Damage = Damage * 2.f + SourceCriticalHitDamage;
	}
	
	Damage *= DamageScale;
	if (UAuraAbilitySystemLibrary::IsRadiusDamage(EffectContextHandle))
	{
		UE_LOG(LogAura, Log, TEXT("[RadialDamage] %s FinalDamage=%.3f"), *GetNameSafe(TargetAvatar), Damage);
	}
	const FGameplayModifierEvaluatedData EvaluationData(UAuraAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, Damage);
	OutExecutionOutput.AddOutputModifier(EvaluationData);
}
