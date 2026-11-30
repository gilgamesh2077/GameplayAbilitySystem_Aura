// See you in the battle


#include "Character/AuraEnemy.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "Aura/Aura.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UI/Widget/AuraUserWidget.h"
#include "AuraGameplayTags.h"
#include "AI/AuraAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"

void AAuraEnemy::BeginPlay()
{

	Super::BeginPlay();
	InitAbilityActorInfo();
	if (HasAuthority())
	{
		UAuraAbilitySystemLibrary::GiveStartupAbilities(this,AbilitySystemComponent , CharacterClass , Level);
	}
	
	if (UAuraUserWidget* AuraUserWidget = Cast<UAuraUserWidget>(HealthBar->GetUserWidgetObject()))
	{
		AuraUserWidget->SetWidgetController(this);
	}
	UAuraAttributeSet* AuraAS = Cast<UAuraAttributeSet>(AttributeSet);
	if (AuraAS)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAS->GetHealthAttribute()).AddLambda
		(
			[this](const FOnAttributeChangeData& Data)
			{
				OnHealthChanged.Broadcast(Data.NewValue);
			}
		);
		
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAS->GetMaxHealthAttribute()).AddLambda
		(
			[this](const FOnAttributeChangeData& Data)
			{
				OnMaxHealthChanged.Broadcast(Data.NewValue);
			}
		);
		
		float temp1 = AuraAS->GetMaxHealth();
		float temp2 = AuraAS->GetHealth();
		OnMaxHealthChanged.Broadcast(AuraAS->GetMaxHealth());
		OnHealthChanged.Broadcast(AuraAS->GetHealth());
		
	}
	
	UE_LOG(LogTemp, Warning, TEXT("[血条] WidgetObject=%s ControllerWidget=%s"),
	*GetNameSafe(HealthBar->GetUserWidgetObject()),
	*GetNameSafe(HealthBar->GetWidgetClass()));
}

void AAuraEnemy::InitAbilityActorInfo()
{

	
	AbilitySystemComponent->InitAbilityActorInfo(this,this);
	UAuraAbilitySystemComponent* AuraASC = Cast<UAuraAbilitySystemComponent>(AbilitySystemComponent);
	AuraASC->AbilitySystemInfoSet();

	if (HasAuthority())
	{
		InitializeDefaultAttributes();
	}
	
	OnASCRegistered.Broadcast(AbilitySystemComponent);
}

void AAuraEnemy::InitializeDefaultAttributes() const
{
	UAuraAbilitySystemLibrary::InitializeDefaultAttributes(this,CharacterClass, Level, AbilitySystemComponent);
}

void AAuraEnemy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AAuraEnemy,CombatTarget);
}

AAuraEnemy::AAuraEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);

	// 敌人胶囊体对 Pawn 设为 Overlap：敌人之间不再互相阻挡/推动（避免集群攻击时被挤得位移）。
	// 玩家胶囊体对 Pawn 仍是 Block，而 Unreal 的碰撞合并规则是「Block 优先于 Overlap」，
	// 所以敌人 ↔ 玩家仍是 Block，玩家依然会被敌人挡住。
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	AbilitySystemComponent = CreateDefaultSubobject<UAuraAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	// 让 AI 持续朝向目标时转动平滑（而不是瞬间摆头）
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	
	AttributeSet = CreateDefaultSubobject<UAuraAttributeSet>("AttributeSet");
	
	HealthBar = CreateDefaultSubobject<UWidgetComponent>("HealthBar");
	HealthBar->SetupAttachment(GetRootComponent());
	
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
}

void AAuraEnemy::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	if (!HasAuthority()) return;
	AuraAIController = Cast<AAuraAIController>(NewController);
	
	AuraAIController->GetBlackboardComponent()->InitializeBlackboard(*BehaviorTree->BlackboardAsset);
	
	// 先写黑板键，再启动行为树：避免行为树首帧读到这些键的默认值(false)后不再重估
	AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"),false);
	AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("RangedAttacker"),CharacterClass == ECharacterClass::Ranger);
	AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("ElementalistAttacker"),CharacterClass == ECharacterClass::Elementalist);
	AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("RemoteAttacker"),CharacterClass != ECharacterClass::Warrior);
	
	const bool bStarted = AuraAIController->RunBehaviorTree(BehaviorTree);
	
	UE_LOG(LogTemp, Warning,
	TEXT("RunBehaviorTree: %s, BT: %s, Brain: %s"),
	bStarted ? TEXT("Success") : TEXT("Failed"),
	*GetNameSafe(BehaviorTree),
	*GetNameSafe(AuraAIController->BrainComponent));
}

void AAuraEnemy::HighlightActor()
{
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
	Weapon->SetRenderCustomDepth(true);
	Weapon->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
}

void AAuraEnemy::UnHighlightActor()
{
	GetMesh()->SetRenderCustomDepth(false);
	Weapon->SetRenderCustomDepth(false);
}

void AAuraEnemy::SetCombatTarget_Implementation(AActor* InCombatTarget)
{
	CombatTarget = InCombatTarget;
}

AActor* AAuraEnemy::GetCombatTarget_Implementation() 
{
	return CombatTarget;
}

int32 AAuraEnemy::GetAuraCharacterLevel_Implementation() const
{
	return Level;
}

void AAuraEnemy::SetHitReacting_Implementation(bool bInHitReacting)
{
	// 受击状态只由受击技能的激活/EndAbility 驱动。用 bool 而不是 tag 计数：
	// bool 天然幂等，重复置 true / 重复置 false 都不会卡在中间态，
	// 也不会出现「计数从 2 掉到 1 但回调不触发」导致永久卡死。
	bHitReacting = bInHitReacting;
	
	GetCharacterMovement()->MaxWalkSpeed = bHitReacting ? 0.f : BaseWalkSpeed;
	
	if (AuraAIController && AuraAIController->GetBlackboardComponent())
	{
		if (bHitReacting) AuraAIController->StopMovement();          // 结束 MoveTo
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"),bHitReacting);
	}
}

bool AAuraEnemy::IsPlayer_Implementation() const
{
	return false;
}


void AAuraEnemy::Die(const FVector& Character_DeathImpulse , const FVector& Weapon_DeathImpulse)
{
	SetLifeSpan(LifeSpan);
	
	// 死亡时强制清掉受击状态：即使受击技能因为被打断/随死亡销毁而没有走到 EndAbility，
	// 也不会给尸体留下 bHitReacting=true、MaxWalkSpeed=0、黑板 HitReacting=true。
	SetHitReacting_Implementation(false);
	
	if (AuraAIController) AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("Dead"), true);
	Super::Die(Character_DeathImpulse,Weapon_DeathImpulse);
}

void AAuraEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 死亡或受击硬直时不强制转头
	if (IsDead_Implementation() || bHitReacting)
	{
		return;
	}
	
	AActor* Target = GetFacingTarget();
	AActor* CurrentFocus = nullptr;
	if (AuraAIController)
	{
		CurrentFocus = AuraAIController->GetFocusActor();
	}
	

	if (IsValid(Target) && AuraAIController)
	{
		if (CurrentFocus != Target)
		{
			// 借助 bUseControllerDesiredRotation，让敌人持续平滑地朝向玩家，
			// 攻击瞬间就不再需要运动扭曲硬掰朝向。
			AuraAIController->SetFocus(Target);
		}
	}
	else if (CurrentFocus)
	{
		AuraAIController->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

AActor* AAuraEnemy::GetFacingTarget() const
{
	if (!AuraAIController) return nullptr;
	
	if (AActor* Target = Cast<AActor>(AuraAIController->GetBlackboardComponent()->GetValueAsObject(FName("TargetToFollow"))))
	{
		return Target;
	}
	

	return CombatTarget && IsValid(CombatTarget.Get()) ? CombatTarget.Get() : nullptr;
}
