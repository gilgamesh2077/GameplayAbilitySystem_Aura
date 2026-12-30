// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "Character/AuraCharacterBase.h"
#include "Interaction/EnemyInterface.h"
#include "UI/WidgetController/OverlayWidgetController.h"
#include "AuraEnemy.generated.h"


class AAuraAIController;
class UBehaviorTree;
class UWidgetComponent;
/**
 * 
 */
UCLASS()
class AURA_API AAuraEnemy : public AAuraCharacterBase,public IEnemyInterface
{
	GENERATED_BODY()
	
protected:
	
	
	virtual void InitAbilityActorInfo() override;
	
	virtual void InitializeDefaultAttributes() const override;
	
	
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	virtual void BeginPlay() override;	
	
	virtual void Tick(float DeltaSeconds) override;
	
	AAuraEnemy();
	
	virtual void PossessedBy(AController* NewController) override;
	
	/* Enemy Interface */
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;
	
	virtual void SetCombatTarget_Implementation(AActor* InCombatTarget) override;
	virtual AActor* GetCombatTarget_Implementation() override ;
	/* End Enemy Interface */
	
	/* Combat Interface*/
	virtual int32 GetAuraCharacterLevel_Implementation() const override;
	
	virtual void Die(const FVector& Character_DeathImpulse , const FVector& Weapon_DeathImpulse) override;
	
	virtual void SetHitReacting_Implementation(bool bInHitReacting) override;
	/*End Combat Interface*/
	
	UPROPERTY(BlueprintAssignable)
	FOnAttributeChangedSignature OnHealthChanged;
	
	UPROPERTY(BlueprintAssignable)
	FOnAttributeChangedSignature OnMaxHealthChanged;
	
	virtual bool IsPlayer_Implementation() const override;
	
	
	UPROPERTY(BlueprintReadOnly ,Category = "Combat")
	bool bHitReacting = false;
	
	UPROPERTY(BlueprintReadOnly ,Category = "Combat")
	bool bAttacking = false;
	
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly ,Category = "Combat")
	float LifeSpan = 5.f;
	
	UPROPERTY(Replicated,BlueprintReadOnly ,Category = "Combat")
	TObjectPtr<AActor> CombatTarget;
	
	virtual void StunTagChanged(const FGameplayTag CallbackTag, int32 NewCount) override;
	
	virtual void SetIsShocked_Implementation(bool InIsShocked) override;
protected:
	
	/* 返回敌人当前应朝向的目标（优先黑名单 TargetToFollow，回退到 CombatTarget） */
	AActor* GetFacingTarget() const;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly , Category = "Character Class Defaults")
	int32 Level = 1;
	
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly)
	TObjectPtr<UWidgetComponent> HealthBar;
	
	UPROPERTY(EditAnywhere, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;
	
	UPROPERTY()
	 TObjectPtr<AAuraAIController> AuraAIController;
	
};
