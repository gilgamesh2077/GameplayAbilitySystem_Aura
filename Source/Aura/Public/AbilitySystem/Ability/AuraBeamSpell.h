// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "AuraDamageGameplayAbility.h"
#include "AuraBeamSpell.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USoundBase;
class UAudioComponent;

UCLASS()
class AURA_API UAuraBeamSpell : public UAuraDamageGameplayAbility
{
	GENERATED_BODY()

public:
	/** Validate the caster and set the opening montage's facing target from the character's forward direction. */
	UFUNCTION(BlueprintCallable, Category = "Beam", meta = (ExpandBoolAsExecs = "ReturnValue"))
	bool InitializeBeamAim();

	UFUNCTION(BlueprintCallable, Category = "Beam")
	void StartBeamTracking();

	/** 松键时调用。起手期间松键也会等电束显示满最短时间。 */
	UFUNCTION(BlueprintCallable, Category = "Beam")
	void RequestBeamRelease();

	/** 当前主目标。打空、碰墙或目标死亡时返回空。 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Beam")
	AActor* GetBeamActor() const;

	/** 只返回当前连锁的存活敌人，不含主目标。 */
	UFUNCTION(BlueprintPure, Category = "Beam")
	TArray<AActor*> GetChainActors() const;

	/** 主目标排第一，后面是分支敌人。 */
	UFUNCTION(BlueprintPure, Category = "Beam")
	TArray<AActor*> GetLinkedEnemies() const;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	void UpdatePrimaryBeamVisual(AActor* PreviousHit);
	void TracePrimaryBeam();
	void FindChainTargets(AActor* Primary, TArray<AActor*>& OutTargets) const;
	bool PrepareBeamTrace(FVector& OutStart);
	void UpdateBeam();
	void RefreshChainTargets(AActor* Primary);
	void StopBeam();
	void DamageResolution();
	FTimerHandle BeamTimer;
	double BeamStartTime = 0.0;
	TOptional<double> EarliestReleaseTime;
	bool bReleaseRequested = false;
	TWeakObjectPtr<UNiagaraComponent> MainBeam;
	TWeakObjectPtr<UAudioComponent> LoopAudio;
	TMap<TWeakObjectPtr<AActor>, FGameplayCueParameters> ChainCues;
	TWeakObjectPtr<AActor> ChainOrigin;

protected:
	/** 从电束出现开始计时。仅限制主动松键，不阻止打断。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beam|Duration", meta = (ClampMin = "0.1", Units = "s"))
	float MinBeamDuration = 0.5f;

	/** 从电束出现到自动结束的秒数。上限小于下限时以上限为准。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beam|Duration", meta = (ClampMin = "0.1", Units = "s"))
	float MaxBeamDuration = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Beam")
	TObjectPtr<UNiagaraSystem> BeamEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Beam")
	TObjectPtr<USoundBase> BeamLoopSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Beam", meta = (ClampMin = "1.0", Units = "cm"))
	float MaxBeamRange = 1500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Beam", meta = (ClampMin = "0", Units = "cm"))
	float ChainRadius = 850.f;

	UPROPERTY(EditDefaultsOnly, Category = "Beam", meta = (ClampMin = "0"))
	int32 MaxNumShockTargets = 5;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY(Transient)
	TObjectPtr<AActor> BeamHitActor;

	FVector BeamEndLocation = FVector::ZeroVector;
};
