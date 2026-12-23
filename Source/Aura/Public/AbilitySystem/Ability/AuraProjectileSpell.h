// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "ProjectileSpell.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AuraProjectileSpell.generated.h"

class UTargetDataUnderMouse;
class AAuraProjectile;
class UAbilityTask_PlayMontageAndWait;
class UAbilityTask_WaitGameplayEvent;
class UAnimInstance;
class UAnimMontage;
class UAbilityTask_WaitInputPress;
class UGameplayEffect;

USTRUCT(BlueprintType)
struct FComboAttackSectionSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combo")
	FName SectionName = NAME_None;
};

UCLASS()
class AURA_API UAuraProjectileSpell : public UProjectileSpell
{
	GENERATED_BODY()

public:
	UAuraProjectileSpell();
	
	void RequestTargetData();
	
	virtual FString GetDescription(int32 Level) override;
	virtual FString GetNextLevelDescription(int32 Level) override;


private:
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void CancelAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                           const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateCancelAbility) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	TArray<FComboAttackSectionSettings> ComboSections;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "0.1"))
	float AttackPlayRate = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	float RootMotionTranslationScale = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	FGameplayTag MontageAttackEventTag;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	FGameplayTag MontageLandedEventTag;
	// 技能信息 
	float GetManaCost(float InLevel = 1.f) const;
	float GetCooldown(float InLevel = 1.f) const; 
	
	UFUNCTION()
	void HandleTargetDataUnderMouse(const FGameplayAbilityTargetDataHandle& DataHandle);

	// Montage

	UFUNCTION()
	void HandleMontageCancelled();
	
	UFUNCTION()
	void HandleMontageCompleted();

	UFUNCTION()
	void HandleMontageAttackEvent(FGameplayEventData Payload);

	UFUNCTION()
	void HandleMontageLandedEvent(FGameplayEventData Payload);
	
	// Combo Window
	UFUNCTION()
	void HandleComboWindowClosed(FGameplayEventData Payload);
	
	UFUNCTION()
	void HandleComboWindowBegin(FGameplayEventData Payload);

	// Combo Window End
	
	bool QueueNextComboSection();
	void GoToNextComboSection(int32 NextComboSectionIndex, UAuraAbilitySystemComponent* ASC);
	void FinishComboChain();
	void CommitComboCooldownOnce();
	const FComboAttackSectionSettings* GetCurrentComboSectionSettings() const;
	void ResetComboState();

	UPROPERTY()
	TObjectPtr<UTargetDataUnderMouse> TargetDataUnderMouseTask;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> MontageTask;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> MontageAttackEventTask;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> MontageLandedEventTask;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> ComboWindowClosedTask;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> ComboWindowBeginTask;
	
	void WaitForComboInput();

	UFUNCTION()
	void HandleComboInputPressed(float TimeWaited);

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputPress> ComboInputTask;

	int32 CurrentComboSectionIndex = INDEX_NONE;
	int32 QueuedComboSectionIndex = INDEX_NONE;
	
	
private:
	FVector ProjectileTargetLocation;
	bool bWaitingForTargetData = false;
	bool bComboWindowOpen = false;
	bool bLanded = true;
};
