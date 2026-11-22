// See you in the battle


#include "AbilitySystem/AsyncTasks/WaitCooldownChange.h"
#include "AbilitySystemComponent.h"
UWaitCooldownChange* UWaitCooldownChange::WaitForCooldownChange(UAbilitySystemComponent* AbilitySystemComponent,
	const FGameplayTag& InCooldownTag)
{
	UWaitCooldownChange* WaitCooldownChange = NewObject<UWaitCooldownChange>();
	
	WaitCooldownChange->ASC = AbilitySystemComponent;
	WaitCooldownChange->CooldownTag = InCooldownTag;
	
	if (!IsValid(AbilitySystemComponent) || !InCooldownTag.IsValid())
	{
		WaitCooldownChange->EndTask();
		return nullptr;
	}
	//记录何时停止
	AbilitySystemComponent->RegisterGameplayTagEvent(InCooldownTag,EGameplayTagEventType::NewOrRemoved).AddUObject(WaitCooldownChange,&UWaitCooldownChange::CooldownTagChanged);
	//记录何时开始
	AbilitySystemComponent->OnActiveGameplayEffectAddedDelegateToSelf.AddUObject(WaitCooldownChange,&UWaitCooldownChange::OnActiveEffectAdded);
	//绑定时的冷却刷新
	if (UWorld* World = AbilitySystemComponent->GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(WaitCooldownChange, &UWaitCooldownChange::ReplayCurrentCooldown);
	}
	return WaitCooldownChange;
}

void UWaitCooldownChange::EndTask()
{
	
	if (!IsValid(ASC)) {SetReadyToDestroy();return;}
	ASC->RegisterGameplayTagEvent(CooldownTag,EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
	ASC->OnActiveGameplayEffectAddedDelegateToSelf.RemoveAll(this);
	SetReadyToDestroy();
	MarkAsGarbage();
}

void UWaitCooldownChange::CooldownTagChanged(const FGameplayTag InCooldownTag, int32 NewCount)
{
	if (NewCount == 0)
	{
		CooldownEnd.Broadcast(0.f);
	}
}

void UWaitCooldownChange::OnActiveEffectAdded(UAbilitySystemComponent* TargetASC,
	const FGameplayEffectSpec& SpecApplied, FActiveGameplayEffectHandle ActiveEffectHandle)
{
	FGameplayTagContainer AssetTags;
	SpecApplied.GetAllAssetTags(AssetTags);
	
	FGameplayTagContainer GrantedTags;
	SpecApplied.GetAllGrantedTags(GrantedTags);
	
	if (AssetTags.HasTagExact(CooldownTag) || GrantedTags.HasTagExact(CooldownTag))
	{
		const FActiveGameplayEffect* ActiveGE = ASC->GetActiveGameplayEffect(ActiveEffectHandle);
		if (!ActiveGE) return;
		const float TimeRemaining = ActiveGE->GetDuration();
		CooldownStart.Broadcast(FMath::Max(TimeRemaining, 0.f));
	}
}

void UWaitCooldownChange::ReplayCurrentCooldown()
{
	if (!IsValid(ASC) || !CooldownTag.IsValid()) return;
	
	const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(CooldownTag.GetSingleTagContainer());

	const TArray<TPair<float, float>> Pairs = ASC->GetActiveEffectsTimeRemainingAndDuration(Query);
	float MaxRemaining = 0.f;
	for (const TPair<float, float>& Pair : Pairs)   // Key = remaining, Value = duration
	{
		MaxRemaining = FMath::Max(MaxRemaining, Pair.Key);
	}
	if (MaxRemaining > 0.f)
	{
		CooldownStart.Broadcast(MaxRemaining);
	}
}
