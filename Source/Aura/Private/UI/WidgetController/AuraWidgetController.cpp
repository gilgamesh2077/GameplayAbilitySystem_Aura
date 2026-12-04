// See you in the battle


#include "UI/WidgetController/AuraWidgetController.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/AbilityInfo.h"
#include "Player/AuraPlayerController.h"
#include "Player/AuraPlayerState.h"

void UAuraWidgetController::SetWidgetControllerParams(const FWidgetControllerParams& WcParams)
{
	PlayerController = WcParams.PlayerController;
	PlayerState = WcParams.PlayerState;
	AbilitySystemComponent = WcParams.AbilitySystemComponent;
	AttributeSet = WcParams.AttributeSet;
}

void UAuraWidgetController::BroadcastInitialValues()
{
}

void UAuraWidgetController::BindCallbacksToDependencies()
{

}

void UAuraWidgetController::OnAbilityEquipped(const FGameplayTag& AbilityTag, const FGameplayTag& Status,
	const FGameplayTag& Slot, const FGameplayTag& PreviousSlot)
{
}

void UAuraWidgetController::BroadcastAbilityInfo()
{
	if (!GetAuraASC() || !GetAuraASC()->bStartupAbilitiesGiven) return;
	if (!AbilityInfo) return; // 没配 AbilityInfo 数据资产时直接跳过，别静默走空指针
	
	FForEachAbility BroadcastDelegate;
	BroadcastDelegate.BindLambda([this](const FGameplayAbilitySpec& AbilitySpec)
	{
		// 优先取"数据资产里存在的那一个" Abilities.* 标签：
		// 否则像 Abilities.WalkingActivable 这种修饰标签会把查表打穿（Icon 为空 -> 白块）
		const FGameplayTag AbilityTag = GetAuraASC()->GetAbilityTagFromSpec(AbilitySpec, AbilityInfo);
		if (AbilityTag.IsValid())
		{
			FAuraAbilityInfo Info = AbilityInfo->FindAbilityInfoFromTag(AbilityTag);
			Info.InputTag = GetAuraASC()->GetInputTagFromSpec(AbilitySpec);
			Info.StatusTag = GetAuraASC()->GetStatusFromSpec(AbilitySpec);
			
			const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
			
			// 状态类技能（走路 / 下落 / 移速）默认只是逻辑技能：没装进任何 UI 槽位就不要广播，
			// 避免技能菜单里多出一颗没有图标的空球；真正装了被动槽/按键的被动照常广播。
			const bool bUnslottedStatusAbility =
				Info.AbilityType.MatchesTagExact(GameplayTags.Abilities_Type_StatusChange) &&
				(!Info.InputTag.IsValid() || Info.InputTag.MatchesTagExact(GameplayTags.InputTag_None));
			if (bUnslottedStatusAbility) return;
			
			AbilityInfoDelegate.Broadcast(Info);
		}
		
	});
	GetAuraASC()->ForEachAbility(BroadcastDelegate);
}


AAuraPlayerController* UAuraWidgetController::GetAuraPC()
{
	if (!AuraPlayerController)
	{
		AuraPlayerController = Cast<AAuraPlayerController>(PlayerController);
	}
	return AuraPlayerController;
}

AAuraPlayerState* UAuraWidgetController::GetAuraPS()
{
	if (!AuraPlayerState)
	{
		AuraPlayerState = Cast<AAuraPlayerState>(PlayerState);
	}
	return AuraPlayerState;
}

UAuraAbilitySystemComponent* UAuraWidgetController::GetAuraASC()
{
	if (!AuraAbilitySystemComponent)
	{
		AuraAbilitySystemComponent = Cast<UAuraAbilitySystemComponent>(AbilitySystemComponent);
	}
	return AuraAbilitySystemComponent;
}

UAuraAttributeSet* UAuraWidgetController::GetAuraAS()
{
	if (!AuraAttributeSet)
	{
		AuraAttributeSet = Cast<UAuraAttributeSet>(AttributeSet);
	}
	return AuraAttributeSet;
}
