// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Interaction/CombatInterface.h"
#include "AbilitySystem/Data/CharacterClassInfo.h"
#include "AuraCharacterBase.generated.h"

class UDebuffNiagaraComponent;
class UNiagaraSystem;
class UGameplayAbility;
class UAbilitySystemComponent;
class UAttributeSet;
class UGameplayEffect;
class UMotionWarpingComponent;
class UAnimMontage;
class UPassiveNiagaraComponent;

UCLASS(Abstract)
class AURA_API AAuraCharacterBase : public ACharacter, public IAbilitySystemInterface , public ICombatInterface
{
	GENERATED_BODY()

public:
	
	virtual void Tick(float DeltaTime) override;
	
	virtual void BeginPlay() override;
	
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	
	AAuraCharacterBase();
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UAttributeSet* GetAttributeSet() const { return AttributeSet; }
	
	UFUNCTION(NetMulticast, Reliable)
    	void Multicast_ShowSpawnIndicators(const TArray<FVector>& Locations, UNiagaraSystem* IndicatorSystem);
	
	virtual bool IsAttacking() const override;
	
	void UpdateAttackWarpTarget(const FVector& TargetLocation);
	
	virtual void UpdateFacingRotationFromLocation_Implementation(const FVector& Location) override;
	
	virtual FOnASCRegistered& GetOnASCRegisteredDelegate() override;
	
	virtual FOnDeath& GetOnDeathDelegate() override;
	
	FOnASCRegistered OnASCRegistered;
	
	UPROPERTY(BlueprintAssignable)
	FOnDeath OnDeath;
	
	
	UFUNCTION(NetMulticast, Reliable)
	virtual void MulticastHandleDeath(const FVector& Character_DeathImpulse , const FVector& Weapon_DeathImpulse);
	
	UPROPERTY()
	TWeakObjectPtr<AAuraCharacterBase> Master;
	/*
	 * Combat Interface
	 */
	
	UPROPERTY(EditAnywhere , Category = "Combat")
	TArray<FTaggedMontage> AttackMontages;
	
	virtual FVector GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag) const override;
	
	virtual bool IsDead_Implementation() const override;
	
	virtual AActor* GetAvatar_Implementation() override;
	
	virtual UAnimMontage* GetHitReactMontage_Implementation() override;
	
	virtual void SetHitReacting_Implementation(bool bInHitReacting) override;
	
	virtual FTaggedMontage GetTaggedMontageByTag_Implementation(const FGameplayTag& MontageTag) override;
	
	virtual TArray<FTaggedMontage> GetTaggedMontages_Implementation() const override;
    	
	virtual void Die(const FVector& Character_DeathImpulse , const FVector& Weapon_DeathImpulse) override;
	
	virtual UNiagaraSystem* GetBloodEffect_Implementation() override;

	virtual int32 GetMinionsCount_Implementation() override;
	
	virtual void SetMinionsCount_Implementation(int32 Count) override;
	
	virtual void SetMaster_Implementation(AActor* InMaster) override;
	
	virtual ECharacterClass GetCharacterClass_Implementation() override;
	
	virtual void SetCharacterMaxVelocity_Implementation(float InMaxVelocity) override;
	
	virtual USkeletalMeshComponent* GetWeapon_Implementation() override;
	
	virtual FName GetElectrocuteSocketName_Implementation() override;
	
	virtual USkeletalMeshComponent* GetCharacterMeshComponent_Implementation() override;
	
	virtual bool IsShocked_Implementation() const override;
	
	virtual void SetIsShocked_Implementation(bool InIsShocked)override;
	/*
	 * Combat Interface
	 */
	
	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bIsStunned = false;
	
	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bIsShocked= false;
	
	virtual void StunTagChanged(const FGameplayTag CallbackTag, int32 NewCount);
protected:
	
	UPROPERTY(EditAnywhere, BLueprintReadOnly ,Category = "Combat")
	TObjectPtr<USkeletalMeshComponent> Weapon;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	FName ElectrocuteSocketName;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	FName WeaponTipSocketName;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	FName LeftHandSocketName;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	FName RightHandSocketName;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	FName TailSocketName;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Motion Warping")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;
	
	
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	
	UPROPERTY()
	TObjectPtr<UAttributeSet> AttributeSet;
	
	virtual void InitAbilityActorInfo();
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere , Category = "Attributes")
	TSubclassOf<UGameplayEffect> DefaultVitalAttributes;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere , Category = "Attributes")
	TSubclassOf<UGameplayEffect> DefaultPrimaryAttributes;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere , Category = "Attributes")
	TSubclassOf<UGameplayEffect> DefaultSecondaryAttributes;
	
	void ApplyEffectToSelf(const TSubclassOf<UGameplayEffect> GameplayEffectClass , const float Level) const;
	
	virtual void InitializeDefaultAttributes()const ;
	
	void AddCharacterAbilities();
	
	/* Dissolve Effects */
	
	void Dissolve();
	
	UFUNCTION(BlueprintImplementableEvent)
	void StartDissolveTimeline(UMaterialInstanceDynamic* DynamicMaterialInstaceDynamic);
	
	UFUNCTION(BlueprintImplementableEvent)
	void StartWeaponDissolveTimeline(UMaterialInstanceDynamic* DynamicMaterialInstaceDynamic);
	
	
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UMaterialInstance> DissolveMaterialInstance;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "Combat")
	TObjectPtr<UMaterialInstance> WeaponDissolveMaterialInstance;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "Combat")
	UNiagaraSystem* BloodEffect;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "Combat")
	USoundBase* DeathSound;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "Character Class Defaults")
	ECharacterClass CharacterClass = ECharacterClass::Warrior;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly ,Category = "Combat")
	float BaseWalkSpeed = 600.f;
	
private:
	
	UPROPERTY(EditAnywhere,Category="Abilities")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;
	
	UPROPERTY(EditAnywhere,Category="Abilities")
	TArray<TSubclassOf<UGameplayAbility>> StartupPassiveAbilities;
	
	UPROPERTY(EditAnywhere,Category="Combat")
	TObjectPtr<UAnimMontage> HitReactMontage;
	
	bool bCombating;
	
	bool bDead = false;
	
	// Minions
	int32 MinionsCount = 0;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDebuffNiagaraComponent> BurnDebuffComponent;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDebuffNiagaraComponent> StunDebuffComponent;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPassiveNiagaraComponent> HaloOfProtectionNiagaraComponent;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPassiveNiagaraComponent> LifeSiphonNiagaraComponent;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPassiveNiagaraComponent> ManaSiphonNiagaraComponent;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> EffectAttachComponent;
};
