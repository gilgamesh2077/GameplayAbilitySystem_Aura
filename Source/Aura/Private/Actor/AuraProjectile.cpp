// See you in the battle


#include "Actor/AuraProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "Aura/Aura.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Interaction/EnemyInterface.h"


// Sets default values
AAuraProjectile::AAuraProjectile()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	
	
	Sphere = CreateDefaultSubobject<USphereComponent>("Sphere");
	SetRootComponent(Sphere);
	Sphere->SetCollisionObjectType(ECC_Projectile);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Overlap);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Overlap);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
	
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovement");
	ProjectileMovement->ProjectileGravityScale = 0.f;
}

void AAuraProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AAuraProjectile, bHit);
	DOREPLIFETIME(AAuraProjectile, HomingTarget);
	DOREPLIFETIME(AAuraProjectile, RepHomingTargetLocation);
	DOREPLIFETIME(AAuraProjectile, RepHomingAcceleration);
	DOREPLIFETIME(AAuraProjectile, RepInitialSpeed);
	DOREPLIFETIME(AAuraProjectile, RepMaxSpeed);
}

void AAuraProjectile::Destroyed()
{
	if (LoopingSoundComponent)
	{
		LoopingSoundComponent->Stop();
	}
	// 服务器：命中（撞到人或墙）才播；客户端：销毁即播。
	// 不能只信复制的 bHit —— "销毁信息"与"属性复制"不保证同一帧到达，
	// bHit 早于销毁设置时通常能复制过去，但这属于引擎实现细节，不能当契约用。
	if (bHit || !HasAuthority())
	{
		OnHit();
		bHit = true;
	}
	
	Super::Destroyed();
}

// Called when the game starts or when spawned
void AAuraProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifeSpan);
	Sphere->OnComponentBeginOverlap.AddDynamic(this,&AAuraProjectile::OnSphereOverlap);
	LoopingSoundComponent = UGameplayStatics::SpawnSoundAttached(LoopingSound,GetRootComponent());
	// 不要开移动复制：客户端需要靠本地模拟才能得到平滑曲线。
	// 一旦开启，服务器的 ReplicatedMovement 会周期性把位置瞬移回来，
	// 和本地模拟互相拉扯 —— 那就是看到的抖动。
	// 命中判定本来就在服务器上做，客户端的位置只是表现，不需要服务器纠正。
	SetReplicateMovement(false);
	
	// 随机初速只在服务器掷一次，客户端靠复制拿到同一个值。
	// 如果两边各掷一次，客户端和服务器会是两条速度不同、轨迹也不同的弹。
	if (HasAuthority())
	{
		RepInitialSpeed = FMath::FRandRange(MinInitialSpeed,MaxInitialSpeed);
		RepMaxSpeed = MaxSpeed;
	}
	ApplyReplicatedMotion();
}

/** 客户端上的复制值到达时（初始复制或后续更新）再补一次 */
void AAuraProjectile::PostNetInit()
{
	Super::PostNetInit();
	ApplyReplicatedMotion();
}

void AAuraProjectile::OnRep_ReplicatedMotion()
{
	ApplyReplicatedMotion();
}

void AAuraProjectile::ApplyReplicatedMotion()
{
	// 复制值还没到（客户端 BeginPlay 可能早于初始复制）
	if (RepInitialSpeed <= 0.f) return;
	
	if (!bMotionApplied)
	{
		ProjectileMovement->InitialSpeed = RepInitialSpeed;
		ProjectileMovement->MaxSpeed = RepMaxSpeed > 0.f ? RepMaxSpeed : MaxSpeed;
		// InitialSpeed 只在 InitializeComponent 里生效一次，这里显式把初速补上，
		// 否则客户端会停在 CDO 的 550
		ProjectileMovement->Velocity = GetActorForwardVector() * RepInitialSpeed;
		bMotionApplied = true;
	}
	
	// 服务器的追踪目标在 SpawnProjectiles 里已经按"敌人 / 点击点"建好了
	if (HasAuthority()) return;
	
	// 客户端：优先追复制的敌人引用（位置实时），否则退回点击点。
	// 必须和服务器用同一个判断：只有实现 UEnemyInterface 的 Actor 才按 RootComponent 追，
	// 否则鼠标打到地板/墙时，客户端会去追那个 Actor 的根组件（往往是地图原点）。
	USceneComponent* DesiredTarget = nullptr;
	if (IsValid(HomingTarget) && HomingTarget->Implements<UEnemyInterface>())
	{
		DesiredTarget = HomingTarget->GetRootComponent();
	}
	else if (!RepHomingTargetLocation.IsNearlyZero())
	{
		if (!HomingTargetSceneComponent)
		{
			USceneComponent* Point = NewObject<USceneComponent>(this);
			Point->RegisterComponent();
			HomingTargetSceneComponent = Point;
		}
		HomingTargetSceneComponent->SetWorldLocation(RepHomingTargetLocation);
		DesiredTarget = HomingTargetSceneComponent;
	}
	
	if (!DesiredTarget) return;
	// 幂等：BeginPlay / PostNetInit / OnRep 都会调到这里；敌人引用晚到时允许替换目标
	if (ProjectileMovement->HomingTargetComponent.Get() == DesiredTarget) return;
	
	ProjectileMovement->HomingTargetComponent = DesiredTarget;
	ProjectileMovement->HomingAccelerationMagnitude = RepHomingAcceleration;
	ProjectileMovement->bIsHomingProjectile = true;
}

void AAuraProjectile::OnHit()
{
	UGameplayStatics::PlaySoundAtLocation(this,ImpactSound,GetActorLocation(),FRotator::ZeroRotator);
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,ImpactEffect,GetActorLocation(),GetActorRotation());
	if (LoopingSoundComponent)
	{
		LoopingSoundComponent->Stop();
	}
}

void AAuraProjectile::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (HasAuthority())
	{
		if (!DamageEffectParams.SourceAbilitySystemComponent) {Destroy();return;}
		AActor* SourceAvatarActor = DamageEffectParams.SourceAbilitySystemComponent->GetAvatarActor();
		if (SourceAvatarActor == OtherActor)  return;
		if (!UAuraAbilitySystemLibrary::IsNotFriend(SourceAvatarActor, OtherActor)) return;
		
		if (UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OtherActor))
		{
			// 方向 × 标量：Character_DeathImpulse 是 FVector，不能拿它当倍数用。
			// FVector * FVector 在 UE 里是逐分量相乘（且此时向量还是 ZeroVector），
			// 结果恒为 0，AddImpulse 自然看不到效果。
			FVector Forward = GetActorForwardVector();
			Forward.Z = .5f;
			DamageEffectParams.Character_DeathImpulse = Forward * DamageEffectParams.Character_DeathImpulseMagnitude;
			DamageEffectParams.Weapon_DeathImpulse = Forward * DamageEffectParams.Weapon_DeathImpulseMagnitude;
			
			DamageEffectParams.KnockbackImpulse = Forward * DamageEffectParams.KnockbackMagnitude;
			
			DamageEffectParams.TargetAbilitySystemComponent = TargetASC;
			UAuraAbilitySystemLibrary::ApplyDamageEffect(DamageEffectParams);
		}
		
		// 撞到任何东西（人 / 墙）都算命中：先置位再销毁，Destroyed() 据此播命中表现
		bHit = true;
		Destroy();
	}
}

void AAuraProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	// 服务器：让复制的"点击点"实时跟随敌人。
	// 这样即使客户端拿不到敌人 Actor 引用（没复制过来 / 晚到），
	// 退回点击点分支时也能追到同一个位置，而不是停在开火那一刻的旧点。
	if (HasAuthority() && IsValid(HomingTarget))
	{
		RepHomingTargetLocation = HomingTarget->GetActorLocation();
	}
	
	ProjectileMovement->AddForce(ProjectileMovement->Velocity.GetSafeNormal() * Acceleration);
	
	if (ProjectileMovement->HomingTargetComponent.IsValid())
	{
		const FVector ToTarget = ProjectileMovement->HomingTargetComponent->GetComponentLocation() - GetActorLocation();
		if (ToTarget.SizeSquared() < FMath::Square(150.f) || FVector::DotProduct(GetVelocity(), ToTarget) < 0.f)
		{
			ProjectileMovement->bIsHomingProjectile = false;
		}
	}
	
}


