// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "AuraDamageGameplayAbility.h"
#include "AuraBeamSpell.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USoundBase;
class UAudioComponent;

/**
 *
 */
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

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	void UpdatePrimaryBeamVisual(AActor* PreviousHit);
	void TracePrimaryBeam();
	void FindChainTargets(TArray<AActor*>& OutTargets) const;
	bool PrepareBeamTrace(FVector& OutStart);
	void UpdateBeam();
	void RefreshChainTargets(AActor* Primary);
	void ClearChainTargets();
	void StopBeam();
	FTimerHandle BeamTimer;
	TWeakObjectPtr<UNiagaraComponent> MainBeam;
	TWeakObjectPtr<UAudioComponent> LoopAudio;
	TMap<TWeakObjectPtr<AActor>, FGameplayCueParameters> ChainCues;
	TWeakObjectPtr<AActor> ChainOrigin;

protected:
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
