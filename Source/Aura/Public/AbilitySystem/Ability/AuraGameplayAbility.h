// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "AuraGameplayAbility.generated.h"

/**
 * 
 */
UCLASS()
class AURA_API UAuraGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly,Category="Input")
	FGameplayTag StartupInputTag;

	/** 连段已判定结束、正在等待玩家重新激活（用于“旧实例还活着时按新输入重新开始”）。 */
	bool IsComboChainFinished() const { return bComboCooldownCommitted; }
	
	virtual FString GetDescription(int32 Level);
	virtual FString GetNextLevelDescription(int32 Level);
	static FString GetLockedDescription(int32 Level);
	
	// 技能信息 
	float GetManaCost(float InLevel = 1.f) const;
	float GetCooldown(float InLevel = 1.f) const; 
	
	// 整段连击只提交一次冷却：窗口结束没接上 / 被取消 / 蒙太奇播完，先到者生效
	bool bComboCooldownCommitted = true;
};

