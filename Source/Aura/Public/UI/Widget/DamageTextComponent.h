// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "DamageTextComponent.generated.h"


struct FGameplayTag;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class AURA_API UDamageTextComponent : public UWidgetComponent
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintImplementableEvent , BlueprintCallable)
	void SetDamageText(float Damage, bool bBlockedHit, bool bCriticalHit , bool bDebuff ,const FGameplayTag& DamageType);
	
};
