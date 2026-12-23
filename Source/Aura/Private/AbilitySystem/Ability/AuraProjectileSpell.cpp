// See you in the battle

#include "AbilitySystem/Ability/AuraProjectileSpell.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/AsyncTasks/TargetDataUnderMouse.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interaction/CombatInterface.h"
#include "Interaction/EnemyInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Player/AuraPlayerController.h"
#include "GameFramework/PlayerController.h"
#include "Abilities/Tasks/AbilityTask_WaitInputPress.h"
#include "AbilitySystem/AuraAttributeSet.h"

UAuraProjectileSpell::UAuraProjectileSpell()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// 旧实例还在后摇里时，新的攻击输入会先结束旧实例再重新激活（见 ASC::AbilityInputTagPressed）。
	bRetriggerInstancedAbility = true;

	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	
	SetAssetTags(FGameplayTagContainer(FAuraGameplayTags::Get().Combo));
	ComboSections = {
		{ TEXT("Attack1") },
		{ TEXT("Attack2") },
		{ TEXT("Attack3") }
	};
	MontageAttackEventTag = FGameplayTag::RequestGameplayTag(FName("Event.Montage.FireBolt"), false);

	static ConstructorHelpers::FObjectFinder<UAnimMontage> AttackMontageAsset(TEXT("/Game/Phoebe/Animation/AM_Phoebe_Attack.AM_Phoebe_Attack"));
	if (AttackMontageAsset.Succeeded())
	{
		AttackMontage = AttackMontageAsset.Object;
	}
}

void UAuraProjectileSpell::RequestTargetData()
{
	if (bWaitingForTargetData)return;
	bWaitingForTargetData = true;
	TargetDataUnderMouseTask = UTargetDataUnderMouse::CreateTargetDataUnderMouse(this);
	TargetDataUnderMouseTask->ValidData.AddDynamic(this,&ThisClass::UAuraProjectileSpell::HandleTargetDataUnderMouse); 
	TargetDataUnderMouseTask->ReadyForActivation();
}

FString UAuraProjectileSpell::GetDescription(int32 Level)
{
	const int32 ScaleDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = GetManaCost(Level);
	const float Cooldown = GetCooldown(Level);
	
	if (Level == 1)
	{
		return FString::Printf(TEXT(
			//Title
			"<Title>FIRE BOLT</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Launches a bolt of fire, "
			"exploding on impact and dealing: </>"
			"<Damage>%d</><Default> fire damage with "
			"a chance to burn</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			Level,
			-ManaCost,
			ScaleDamage,
			Cooldown);
	}
	else
	{
		return FString::Printf(TEXT(
			//Title
			"<Title>FIRE BOLT</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Launches %d bolts of fire,"
			" exploding on impact and dealing: </>:"
			"<Damage>%d</><Default> fire damage with"
			" a chance to burn</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			Level,
			-ManaCost,
			FMath::Min(Level , MaxNumProjectiles),
			ScaleDamage,
			Cooldown);
	}
}

FString UAuraProjectileSpell::GetNextLevelDescription(int32 Level)
{
	const int32 ScaleDamage = Damage.GetValueAtLevel(Level+1);
	const float NextLevelManaCost = GetManaCost(Level+1);
	const float NextLevelCooldown = GetCooldown(Level+1);
	
	return FString::Printf(TEXT(
		//Title
		"<Title>Next Level</>\n\n"
		//Level
		"<Small>Level:</><Level>%d</>\n"
		//ManaCost
		"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
		//Damage
		"<Default>Launches %d bolts of fire,"
		" exploding on impact and dealing: </>"
		"<Damage>%d</><Default> fire damage with"
		" a chance to burn</>\n\n"
		//Cooldown
		"<Small>Cooldown: </><Cooldown>%.1f</>\n"
		),
		Level+1,
		-NextLevelManaCost,
		FMath::Min(Level+1 , MaxNumProjectiles),
		ScaleDamage,
		NextLevelCooldown);
	
	
}


void UAuraProjectileSpell::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                           const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                           const FGameplayEventData* TriggerEventData)
{
	// 敌人（AI）：完全交给蓝图的 Event ActivateAbility 驱动（播蒙太奇 → 蓝图通知 → 生成投射物）
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (AvatarActor && AvatarActor->Implements<UEnemyInterface>())
	{
		Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
		return;
	}

	// —— 以下为玩家逻辑 ——
	// 连击属于同一次技能：起手只检查并扣除消耗。冷却由整段连击共享，
	// 在连击真正结束（FinishComboChain）时才提交，避免冷却从 Attack1 起手就被消耗掉。
	// 冷却期间的拦截仍由激活阶段的 CanActivateAbility → CheckCooldown 完成。
	
	if (!CommitAbilityCost(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	USkeletalMeshComponent* Mesh = GetAvatarActorFromActorInfo()
		? GetAvatarActorFromActorInfo()->FindComponentByClass<USkeletalMeshComponent>()
		: nullptr;
	if (!AttackMontage || ComboSections.IsEmpty() || !Mesh || !Mesh->GetAnimInstance())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CurrentComboSectionIndex = 0;
	bComboCooldownCommitted = false;
	AAuraPlayerController* APC = Cast<AAuraPlayerController>(ActorInfo->PlayerController);
	if (APC)
	{
		APC->bAttacking = true;
	}
	
	if (UAuraAbilitySystemComponent* ASC = Cast<UAuraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo()))
	{
		ASC->ResetComboAttackWindow();
	}
	
	bLanded = false;
	RequestTargetData();
	
	MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, NAME_None, AttackMontage, AttackPlayRate, ComboSections[CurrentComboSectionIndex].SectionName, true, RootMotionTranslationScale);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::HandleMontageCancelled);
	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::HandleMontageCompleted);
	MontageTask->ReadyForActivation();
	// 开始监听鼠标输入数据
	WaitForComboInput();

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		for (const FComboAttackSectionSettings& Section : ComboSections)
		{
			ASC->CurrentMontageSetNextSectionName(
				Section.SectionName,
				NAME_None);
		}
	}

	if (MontageAttackEventTag.IsValid())
	{
		MontageAttackEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, MontageAttackEventTag, nullptr, false, true);
		MontageAttackEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleMontageAttackEvent);
		MontageAttackEventTask->ReadyForActivation();
	}
	
	if (MontageLandedEventTag.IsValid())
	{
		MontageLandedEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, MontageLandedEventTag, nullptr, false, true);
		MontageLandedEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleMontageLandedEvent);
		MontageLandedEventTask->ReadyForActivation();
	}

	ComboWindowClosedTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this, FAuraGameplayTags::Get().Event_Montage_ComboWindowClosed, nullptr, false, true);
	ComboWindowClosedTask->EventReceived.AddDynamic(this, &ThisClass::HandleComboWindowClosed);
	ComboWindowClosedTask->ReadyForActivation();
	
	ComboWindowBeginTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this, FAuraGameplayTags::Get().Event_Montage_ComboWindowBegin, nullptr, false, true);
	ComboWindowBeginTask->EventReceived.AddDynamic(this, &ThisClass::HandleComboWindowBegin);
	ComboWindowBeginTask->ReadyForActivation();
}



void UAuraProjectileSpell::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                      const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                      bool bReplicateEndAbility, bool bWasCancelled)
{
	AAuraPlayerController* APC = ActorInfo ? Cast<AAuraPlayerController>(ActorInfo->PlayerController) : nullptr;
	if (APC)
	{
		APC->bAttacking = false;
	}
	ResetComboState();
	if (UAuraAbilitySystemComponent* ASC = Cast<UAuraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo()))
	{
		ASC->ResetComboAttackWindow();
		ASC->SetComboAttackInterruptible(true);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UAuraProjectileSpell::CancelAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo,
                                         const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateCancelAbility)
{
	// 移动等取消操作同样要消耗整段连击共享的冷却：能力还处于激活状态时先提交冷却，
	// 再交给父类执行正常的取消 → EndAbility 流程。
	if (IsActive() && CanBeCanceled())
	{
		CommitComboCooldownOnce();
	}

	Super::CancelAbility(Handle, ActorInfo, ActivationInfo, bReplicateCancelAbility);
}

bool UAuraProjectileSpell::QueueNextComboSection()
{
	if (QueuedComboSectionIndex != INDEX_NONE) return false;
	if (!IsActive() || CurrentComboSectionIndex == INDEX_NONE ) return false;

	USkeletalMeshComponent* Mesh = GetAvatarActorFromActorInfo()
		? GetAvatarActorFromActorInfo()->FindComponentByClass<USkeletalMeshComponent>()
		: nullptr;
	UAnimInstance* AnimInstance = Mesh ? Mesh->GetAnimInstance() : nullptr;
	if (!AnimInstance || !bComboWindowOpen) return false;

	const FName CurrentSection = ComboSections[CurrentComboSectionIndex].SectionName;
	if (AnimInstance->Montage_GetCurrentSection(AttackMontage) != CurrentSection) return false;
	
	if (ProjectileTargetLocation == FVector()) return false;
	
	QueuedComboSectionIndex = CurrentComboSectionIndex + 1;

	return true;
}

const FComboAttackSectionSettings* UAuraProjectileSpell::GetCurrentComboSectionSettings() const
{
	return ComboSections.IsValidIndex(CurrentComboSectionIndex) ? &ComboSections[CurrentComboSectionIndex] : nullptr;
}


float UAuraProjectileSpell::GetManaCost(float InLevel) const 
{
	float ManaCost = 0.f;
	if (const UGameplayEffect* CostEffect = GetCostGameplayEffect())
	{
		for (FGameplayModifierInfo Mod : CostEffect->Modifiers)
		{
			if (Mod.Attribute == UAuraAttributeSet::GetManaAttribute())
			{
				Mod.ModifierMagnitude.GetStaticMagnitudeIfPossible(InLevel,ManaCost);
				break;
			}
		}
	}
	return ManaCost;
}

float UAuraProjectileSpell::GetCooldown(float InLevel) const
{
	float Cooldown = 0.f;
	if (const UGameplayEffect* CooldownEffect = GetCooldownGameplayEffect())
	{
		CooldownEffect->DurationMagnitude.GetStaticMagnitudeIfPossible(InLevel,Cooldown);
	}
	return Cooldown;
}

void UAuraProjectileSpell::HandleTargetDataUnderMouse(const FGameplayAbilityTargetDataHandle& DataHandle)
{
	HomingTarget = nullptr;
	ProjectileTargetLocation = FVector();
	if (DataHandle.IsValid(0))
	{
		const FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(DataHandle, 0);
		if (HitResult.bBlockingHit)
		{
			if (HitResult.GetActor())
			{
				HomingTarget = HitResult.GetActor();
			}
			ProjectileTargetLocation = HitResult.Location;
			ICombatInterface::Execute_UpdateFacingRotationFromLocation(GetAvatarActorFromActorInfo(),ProjectileTargetLocation);
		}
	}
	
	if (TargetDataUnderMouseTask)
	{
		TargetDataUnderMouseTask->EndTask();
	}
	TargetDataUnderMouseTask = nullptr;
	bWaitingForTargetData = false;
}

void UAuraProjectileSpell::HandleMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UAuraProjectileSpell::HandleMontageCompleted()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UAuraProjectileSpell::HandleMontageAttackEvent(FGameplayEventData Payload)
{
	SpawnProjectiles(ProjectileTargetLocation ,FAuraGameplayTags::Get().CombatSocket_Weapon,HomingTarget);
	ProjectileTargetLocation = FVector();
}

void UAuraProjectileSpell::HandleMontageLandedEvent(FGameplayEventData Payload)
{
	bLanded = true;
	// 人物已经落地：从这一刻起才允许用移动打断当前连击。
	// 在此之前移动输入会被锁定，保证挥砍前摇不会被打断。
	UAuraAbilitySystemComponent* ASC = Cast<UAuraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	if (!ASC) return;
	ASC->SetComboAttackInterruptible(true);
	
	//连段之前窗口已经排上则立刻触发
	if (QueuedComboSectionIndex == INDEX_NONE) return;
	GoToNextComboSection(QueuedComboSectionIndex,ASC);
}

void UAuraProjectileSpell::GoToNextComboSection(const int32 NextComboSectionIndex, UAuraAbilitySystemComponent* ASC)
{
	if (!ASC || NextComboSectionIndex == INDEX_NONE) return;
	if (ProjectileTargetLocation == FVector()) return;
	if (!ComboSections.IsValidIndex(NextComboSectionIndex))
	{
		//已经是最后一段连击
		//整段连击结束。
		FinishComboChain();
		return;
	}
	CurrentComboSectionIndex = NextComboSectionIndex;
	QueuedComboSectionIndex = INDEX_NONE;
	// 进入下一段后重新锁定移动，直到该段自己的火球出手。
	ASC->SetComboAttackInterruptible(false);
	bLanded = false;
	ASC->CurrentMontageJumpToSection(ComboSections[CurrentComboSectionIndex].SectionName);
}

void UAuraProjectileSpell::HandleComboWindowClosed(FGameplayEventData Payload)
{
	bComboWindowOpen = false;
	if (ProjectileTargetLocation == FVector() /* 窗口关闭后，鼠标数据没有有效目标 */)
	{
		FinishComboChain();
	}
}

void UAuraProjectileSpell::HandleComboWindowBegin(FGameplayEventData Payload)
{
	bComboWindowOpen = true;
	HomingTarget = nullptr;
	ProjectileTargetLocation = FVector();
}

void UAuraProjectileSpell::ResetComboState()
{
	bLanded = true;
	bComboWindowOpen = false;
	bWaitingForTargetData = false;
	CurrentComboSectionIndex = INDEX_NONE;
	QueuedComboSectionIndex = INDEX_NONE;
	bComboCooldownCommitted = true;
	ProjectileTargetLocation = FVector();
	HomingTarget = nullptr;
	if (ComboWindowClosedTask)
	{
		ComboWindowClosedTask->EndTask();
		ComboWindowClosedTask = nullptr;
	}
	if (ComboWindowBeginTask)
	{
		ComboWindowBeginTask->EndTask();
		ComboWindowBeginTask = nullptr;
	}
	if (MontageAttackEventTask)
	{
		MontageAttackEventTask->EndTask();
		MontageAttackEventTask = nullptr;
	}
	if (MontageLandedEventTask)
	{
		MontageLandedEventTask->EndTask();
		MontageLandedEventTask = nullptr;
	}
	if (MontageTask)
	{
		// 不要在这里手动 EndTask：UGameplayTask::EndTask 走的是 OnDestroy(false)，
		// PlayMontageAndWait 不会执行 StopPlayingMontage，蒙太奇会在能力结束后继续播放。
		// 保留给 Super::EndAbility 的 TaskOwnerEnded → OnDestroy(true) 去停蒙太奇。
		MontageTask = nullptr;
	}
	if (TargetDataUnderMouseTask)
	{
		TargetDataUnderMouseTask->EndTask();
		TargetDataUnderMouseTask = nullptr;
	}
	if (ComboInputTask)
	{
		ComboInputTask->EndTask();
		ComboInputTask = nullptr;
	}
}

void UAuraProjectileSpell::WaitForComboInput()
{
	if (!IsActive())
	{
		return;
	}
	
	ComboInputTask =
		UAbilityTask_WaitInputPress::WaitInputPress(this, false);

	ComboInputTask->OnPress.AddDynamic(
		this,
		&ThisClass::HandleComboInputPressed);

	ComboInputTask->ReadyForActivation();
}

void UAuraProjectileSpell::HandleComboInputPressed(float TimeWaited)
{
	ComboInputTask = nullptr;

	// 只有连击窗口内的输入才会排队下一段；窗口外（前摇/后摇）的输入一律忽略。
	// 后摇中的再次攻击由 ASC::AbilityInputTagPressed 走“重新激活”分支处理。
	
	RequestTargetData();
	UAuraAbilitySystemComponent* AuraASC = Cast<UAuraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	if (QueueNextComboSection() && bLanded) GoToNextComboSection(QueuedComboSectionIndex,AuraASC);
	
	if (IsActive())
	{
		WaitForComboInput();
	}
}

void UAuraProjectileSpell::CommitComboCooldownOnce()
{
	if (bComboCooldownCommitted)
	{
		return;
	}

	bComboCooldownCommitted = true;

	// ForceCooldown = true：跳过 CheckCooldown，避免已有的冷却标签让本次提交失败。
	CommitAbilityCooldown(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
}

void UAuraProjectileSpell::FinishComboChain()
{
	if (!IsActive())
	{
		return;
	}

	// 整段连击（Attack1/2/3）共享同一份冷却：窗口结束没接上时已经提交过，这里只做兜底。
	CommitComboCooldownOnce();
}
