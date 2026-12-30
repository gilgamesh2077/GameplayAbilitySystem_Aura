// See you in the battle


#include "Character/AuraCharacterBase.h"

#include "AbilitySystemComponent.h"
#include "AuraGameplayTags.h"
#include "GameplayEffectTypes.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Player/AuraPlayerController.h"
#include "MotionWarpingComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Aura/AuraLogChannels.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystem/Debuff/DebuffNiagaraComponent.h"
#include "AbilitySystem/Passive/PassiveNiagaraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

AAuraCharacterBase::AAuraCharacterBase()
{
 	
	PrimaryActorTick.bCanEverTick = true;
	
	BurnDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>("BurnDebuffComponent");
	BurnDebuffComponent->SetupAttachment(GetRootComponent());
	BurnDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Burn;
	
	StunDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>("StunDebuffComponent");
	StunDebuffComponent->SetupAttachment(GetRootComponent());
	StunDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Stun;
	// 眩晕结束的表现要跟状态一起瞬间收掉，不能让残留粒子在敌人恢复行动后才慢慢消失。
	StunDebuffComponent->bDeactivateImmediately = true;
	
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera,ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);
	
	MotionWarpingComponent =  CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
	Weapon = CreateDefaultSubobject<USkeletalMeshComponent>("Weapon");
	Weapon->SetupAttachment(GetMesh(),FName("WeaponHandSocket"));
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	EffectAttachComponent = CreateDefaultSubobject<USceneComponent>("EffectAttachComponent");
	EffectAttachComponent->SetupAttachment(GetRootComponent());
	HaloOfProtectionNiagaraComponent = CreateDefaultSubobject<UPassiveNiagaraComponent>("HaloOfProtectionComponent");
	HaloOfProtectionNiagaraComponent->SetupAttachment(EffectAttachComponent);
	LifeSiphonNiagaraComponent = CreateDefaultSubobject<UPassiveNiagaraComponent>("LifeSiphonNiagaraComponent");
	LifeSiphonNiagaraComponent->SetupAttachment(EffectAttachComponent);
	ManaSiphonNiagaraComponent = CreateDefaultSubobject<UPassiveNiagaraComponent>("ManaSiphonNiagaraComponent");
	ManaSiphonNiagaraComponent->SetupAttachment(EffectAttachComponent);
}

void AAuraCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AAuraCharacterBase,bIsStunned);
	DOREPLIFETIME(AAuraCharacterBase,bIsShocked);
}

UAbilitySystemComponent* AAuraCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}


void AAuraCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	EffectAttachComponent->SetWorldRotation(FRotator::ZeroRotator);
}

void AAuraCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	
}

void AAuraCharacterBase::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	const FAuraGameplayTags GameplayTags = FAuraGameplayTags::Get();
	UAuraAbilitySystemComponent* AuraASC = nullptr;
	if (AbilitySystemComponent)
	AuraASC = CastChecked<UAuraAbilitySystemComponent>(AbilitySystemComponent);
	if (AuraASC)
	{
		
		if(PrevMovementMode == MOVE_Walking || PrevMovementMode == MOVE_NavWalking)
		{
			// 应用GA_Falling ,取消所有带Abilities_WalkingActivable标签的技能 取消GA_Walking
			FGameplayTagContainer TagContainerToCancel;
			TagContainerToCancel.AddTag(GameplayTags.Abilities_ApplyWalkingStatus);
			TagContainerToCancel.AddTag(GameplayTags.Activable_Walking);
			AuraASC->CancelAbilities(&TagContainerToCancel);
			
			const FGameplayTagContainer TagContainer(GameplayTags.Abilities_ApplyFallingStatus);
			AuraASC->TryActivateAbilitiesByTag(TagContainer);
		}
		else 
		{
			// 应用GA_Walking ,取消所有带Abilities_FallingActivable标签的技能 取消GA_Falling
			FGameplayTagContainer TagContainerToCancel;
			TagContainerToCancel.AddTag(GameplayTags.Abilities_ApplyFallingStatus);
			TagContainerToCancel.AddTag(GameplayTags.Activable_Falling);
			AuraASC->CancelAbilities(&TagContainerToCancel);
			
			const FGameplayTagContainer TagContainer(GameplayTags.Abilities_ApplyWalkingStatus);
			AuraASC->TryActivateAbilitiesByTag(TagContainer);
		}
		
	}
	
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
}

FVector AAuraCharacterBase::GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag) const
{
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_Weapon) && IsValid(Weapon))
	{
		return Weapon -> GetSocketLocation(WeaponTipSocketName);
	}
	
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_LeftHand))
	{
		return GetMesh()->GetSocketLocation(LeftHandSocketName);
	}
	
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_RightHand))
	{
		return GetMesh()-> GetSocketLocation(RightHandSocketName);
	}
	
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_Tail))
	{
		return GetMesh()-> GetSocketLocation(TailSocketName);
	}
	
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1,2.f,FColor::Green,FString::Printf( TEXT("WeaponSocketWrong")));
	}
	return FVector::ZeroVector;
}


bool AAuraCharacterBase::IsDead_Implementation() const
{
	return bDead;
}

AActor* AAuraCharacterBase::GetAvatar_Implementation()
{
	return this;
}

bool AAuraCharacterBase::IsAttacking() const
{
	const AAuraPlayerController* APC =Cast<AAuraPlayerController>(GetController());
	return APC ? APC->bAttacking : false;
}

void AAuraCharacterBase::UpdateAttackWarpTarget(const FVector& TargetLocation)
{
	FVector WarpLocation = TargetLocation;
	WarpLocation.Z = GetActorLocation().Z; // 普通地面攻击通常不扭曲高度

	FVector Direction = WarpLocation - GetActorLocation();
	Direction.Z = 0.f;

	if (Direction.IsNearlyZero())
	{
		return;
	}

	const FRotator FacingRotation = Direction.Rotation();

	MotionWarpingComponent->AddOrUpdateWarpTargetFromTransform(
		TEXT("FacingTarget"),
		FTransform(FacingRotation, WarpLocation));
}

void AAuraCharacterBase::UpdateFacingRotationFromLocation_Implementation(const FVector& Location)
{
	UpdateAttackWarpTarget(Location);
}

FOnASCRegistered& AAuraCharacterBase::GetOnASCRegisteredDelegate()
{
	return OnASCRegistered;
}

FOnDeath& AAuraCharacterBase::GetOnDeathDelegate()
{
	return OnDeath;
}

UAnimMontage* AAuraCharacterBase::GetHitReactMontage_Implementation()
{
	return HitReactMontage;	
}

void AAuraCharacterBase::SetHitReacting_Implementation(bool bInHitReacting)
{
	// 基类默认不维护受击硬直状态（玩家不走这套），目前只有 AAuraEnemy 覆写
}

FTaggedMontage AAuraCharacterBase::GetTaggedMontageByTag_Implementation(const FGameplayTag& MontageTag)
{
	for (FTaggedMontage TaggedMontage : AttackMontages)
	{
		if (TaggedMontage.MontageTag == MontageTag) return TaggedMontage;
	}
	return FTaggedMontage();
}

TArray<FTaggedMontage> AAuraCharacterBase::GetTaggedMontages_Implementation() const
{
	return AttackMontages;
}

void AAuraCharacterBase::Die(const FVector& Character_DeathImpulse , const FVector& Weapon_DeathImpulse)
{
	if (bDead)
	{
		return; // 已死亡：防止重复处理，也避免重复扣减 master 的随从计数
	}

	// 若自身是被召唤出的随从，死亡时通知 master 更新其拥有的随从数量
	if (Master.IsValid())
	{
		Execute_SetMinionsCount(Master.Get(),FMath::Max(0,Execute_GetMinionsCount(Master.Get()) - 1));
	}

	Weapon->DetachFromComponent(FDetachmentTransformRules(EDetachmentRule::KeepWorld,true));
	MulticastHandleDeath(Character_DeathImpulse,Weapon_DeathImpulse);
}

UNiagaraSystem* AAuraCharacterBase::GetBloodEffect_Implementation()
{
	return BloodEffect;
}

int32 AAuraCharacterBase::GetMinionsCount_Implementation()
{
	return MinionsCount;
}

void AAuraCharacterBase::SetMinionsCount_Implementation(int32 Count)
{
	MinionsCount = Count;
}

void AAuraCharacterBase::SetMaster_Implementation(AActor* InMaster)
{
	Master = Cast<AAuraCharacterBase>(InMaster);
}

ECharacterClass AAuraCharacterBase::GetCharacterClass_Implementation()
{
	return CharacterClass;
}

void AAuraCharacterBase::SetCharacterMaxVelocity_Implementation(float InMaxVelocity)
{
	GetCharacterMovement()->MaxWalkSpeed = InMaxVelocity;
}

USkeletalMeshComponent* AAuraCharacterBase::GetWeapon_Implementation()
{
	return Weapon;
}

FName AAuraCharacterBase::GetElectrocuteSocketName_Implementation()
{
	return ElectrocuteSocketName;
}

USkeletalMeshComponent* AAuraCharacterBase::GetCharacterMeshComponent_Implementation()
{
	return GetMesh();
}

bool AAuraCharacterBase::IsShocked_Implementation() const
{
	return bIsShocked;
}

void AAuraCharacterBase::SetIsShocked_Implementation(bool InIsShocked)
{
	bIsShocked = InIsShocked;
}

void AAuraCharacterBase::StunTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bIsStunned = NewCount > 0;
	GetCharacterMovement()->MaxWalkSpeed = bIsStunned ? 0.f : BaseWalkSpeed;
}


void AAuraCharacterBase::MulticastHandleDeath_Implementation(const FVector& Character_DeathImpulse , const FVector& Weapon_DeathImpulse)
{
	
	UGameplayStatics::PlaySoundAtLocation(this,DeathSound,GetActorLocation());
	OnDeath.Broadcast(this);
	Weapon->SetSimulatePhysics(true);
	Weapon->SetEnableGravity(true);
	Weapon->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	Weapon->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
	// 第三个参数 bVelChange=true：把向量当成直接的速度改变量。
	// 默认的 false 会把冲量除以骨骼质量，技能里配置的 60 会被压到几乎为零，
	// 现象就是"明明传了向量却完全看不出被击飞"。
	Weapon->AddImpulse(Weapon_DeathImpulse, NAME_None, true);
	
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetEnableGravity(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
	GetMesh()->AddImpulse(Character_DeathImpulse, NAME_None, true);
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dissolve();
	bDead = true;
	
}

void AAuraCharacterBase::InitAbilityActorInfo()
{
}

void AAuraCharacterBase::ApplyEffectToSelf(const TSubclassOf<UGameplayEffect> GameplayEffectClass,const float Level) const 
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	
	FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
	ContextHandle.AddSourceObject(this);
	const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(GameplayEffectClass,Level,ContextHandle);
	const FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}

void AAuraCharacterBase::InitializeDefaultAttributes() const
{
	ApplyEffectToSelf(DefaultPrimaryAttributes,1.f);
	ApplyEffectToSelf(DefaultSecondaryAttributes,1.f);
	ApplyEffectToSelf(DefaultVitalAttributes,1.f);
}

void AAuraCharacterBase::AddCharacterAbilities()
{
	UAuraAbilitySystemComponent* AuraASC = CastChecked<UAuraAbilitySystemComponent>(AbilitySystemComponent);
	if (!HasAuthority()) return;
	
	AuraASC->AddCharacterAbilities(StartupAbilities);
	AuraASC->AddCharacterPassiveAbilities(StartupPassiveAbilities);
}

void AAuraCharacterBase::Dissolve()
{
	if (IsValid(DissolveMaterialInstance))
	{
		UMaterialInstanceDynamic* DynamicMatInst = UMaterialInstanceDynamic::Create(DissolveMaterialInstance,this);
		GetMesh()->SetMaterial(0,DynamicMatInst);
		StartDissolveTimeline(DynamicMatInst);
	}
	if (IsValid(WeaponDissolveMaterialInstance))
	{
		UMaterialInstanceDynamic* DynamicMatInst = UMaterialInstanceDynamic::Create(WeaponDissolveMaterialInstance,this);
		Weapon->SetMaterial(0,DynamicMatInst);
		StartWeaponDissolveTimeline(DynamicMatInst);
	}
}

void AAuraCharacterBase::Multicast_ShowSpawnIndicators_Implementation(const TArray<FVector>& Locations,
	UNiagaraSystem* IndicatorSystem)
{
	if (!IndicatorSystem) { UE_LOG(LogAura, Warning, TEXT("%s: SpawnIndicator Niagara is null"), *GetName()); return; }
	for (auto & Location: Locations)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,IndicatorSystem,Location);
	}
}

