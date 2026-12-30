// See you in the battle


#include "AbilitySystem/Debuff/DebuffNiagaraComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Interaction/CombatInterface.h"


// Sets default values for this component's properties
UDebuffNiagaraComponent::UDebuffNiagaraComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = false;
}



void UDebuffNiagaraComponent::BeginPlay()
{
	Super::BeginPlay();
	ICombatInterface* CombatInterface = Cast<ICombatInterface>(GetOwner());
	
	if (CombatInterface)
	{
		// 死亡监听与 ASC 是否就绪无关：原来只写在 else 分支里，ASC 一早就绪时永远绑不上
		CombatInterface->GetOnDeathDelegate().AddDynamic(this,&UDebuffNiagaraComponent::OnOwnerDeath);
	}
	
	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner()))
	{
		BindToAbilitySystemComponent(ASC);
	}
	else if (CombatInterface)
	{
		// 用 AddUObject 而不是 AddLambda：lambda 没有 UserObject，EndPlay 的 RemoveAll(this) 清不掉；
		// 且 InitAbilityActorInfo 多调一次（重生 / 换 Pawn）就会多绑一份 tag 事件。
		CombatInterface->GetOnASCRegisteredDelegate().AddUObject(this,&UDebuffNiagaraComponent::BindToAbilitySystemComponent);
	}
}

void UDebuffNiagaraComponent::BindToAbilitySystemComponent(UAbilitySystemComponent* InASC)
{
	// 幂等：两条路径都调这里，重复广播不会重复注册
	if (!InASC || TagEventHandle.IsValid() || !DebuffTag.IsValid())
	{
		return;
	}
	
	BoundAbilitySystemComponent = InASC;
	TagEventHandle = InASC->RegisterGameplayTagEvent(DebuffTag,EGameplayTagEventType::NewOrRemoved)
	                      .AddUObject(this,&UDebuffNiagaraComponent::DebuffChanged);
}

void UDebuffNiagaraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ICombatInterface* CombatInterface = Cast<ICombatInterface>(GetOwner()))
	{
		CombatInterface->GetOnDeathDelegate().RemoveAll(this);
		CombatInterface->GetOnASCRegisteredDelegate().RemoveAll(this);
	}
	
	// 退订 ASC 的 tag 事件：AddUObject 持裸指针，ASC 比组件活得久时不退订就会回调到已销毁的组件
	if (UAbilitySystemComponent* ASC = BoundAbilitySystemComponent.Get())
	{
		if (TagEventHandle.IsValid())
		{
			ASC->RegisterGameplayTagEvent(DebuffTag,EGameplayTagEventType::NewOrRemoved).Remove(TagEventHandle);
		}
	}
	TagEventHandle.Reset();
	BoundAbilitySystemComponent = nullptr;
	
	Super::EndPlay(EndPlayReason);
}

void UDebuffNiagaraComponent::DebuffChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	if (NewCount > 0)
	{
		Activate();
	}
	else if (bDeactivateImmediately)
	{
		// Deactivate() 只让发射器停止生成，已经在飞的粒子会继续播完；
		// DeactivateImmediate() 才会让整个系统立刻进入 Complete 并清掉现有粒子。
		DeactivateImmediate();
	}
	else
	{
		Deactivate();
	}
}

void UDebuffNiagaraComponent::OnOwnerDeath(AActor* DeadActor)
{
	if (bDeactivateImmediately)
	{
		DeactivateImmediate();
	}
	else
	{
		Deactivate();
	}
}



