// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NiagaraComponent.h"
#include "DebuffNiagaraComponent.generated.h"

class UAbilitySystemComponent;


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class AURA_API UDebuffNiagaraComponent : public UNiagaraComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UDebuffNiagaraComponent();
	
	UPROPERTY(VisibleAnywhere)
	FGameplayTag DebuffTag;
	
	/** true：Debuff 移除时立刻结束系统并清掉已有粒子；false：调用 Deactivate()，只停止新生成，等现有粒子自然播完 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debuff")
	bool bDeactivateImmediately = false;
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	void DebuffChanged(const FGameplayTag CallbackTag,int32 NewCount);
	UFUNCTION()
	void OnOwnerDeath(AActor* DeadActor);
	
private:
	
	/** 绑定 ASC 的 tag 事件；两条路径（立刻 / 延迟）都走这里，保证幂等 */
	void BindToAbilitySystemComponent(UAbilitySystemComponent* InASC);
	
	/** ASC 上 tag 事件的句柄：ASC 可能比组件活得久（玩家 ASC 挂在 PlayerState），EndPlay 必须退订 */
	FDelegateHandle TagEventHandle;
	
	/** 延迟绑定路径记下 ASC，EndPlay 用它退订 */
	TWeakObjectPtr<UAbilitySystemComponent> BoundAbilitySystemComponent;
};
