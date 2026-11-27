// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/GameModeBase.h"
#include "AuraGameModeBase.generated.h"


class UCharacterClassInfo;
class UAbilityInfo;
class UGameplayEffect;
/**
 * 
 */
UCLASS()
class AURA_API AAuraGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly , Category = "Character Class Defaults")
	TObjectPtr<UCharacterClassInfo> CharacterClassInfo;
	
	UPROPERTY(EditDefaultsOnly, Category = "Ability Info")
	TObjectPtr<UAbilityInfo> AbilityInfo;
	
	/**
	 * Debuff 标签 → Debuff GE 资产。
	 * 必须是资产：运行时 NewObject 出来的动态 GE 没有资源路径，复制到客户端时无法解析，
	 * 会报 "no UGameplayEffect def"，而且 owner 端（玩家自己）连 tag 都拿不到。
	 */
	UPROPERTY(EditDefaultsOnly , Category = "Debuff")
	TMap<FGameplayTag, TSubclassOf<UGameplayEffect>> DebuffEffectClasses;
};
