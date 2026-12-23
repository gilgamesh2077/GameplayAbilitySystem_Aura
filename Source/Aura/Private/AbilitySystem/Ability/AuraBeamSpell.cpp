// See you in the battle


#include "AbilitySystem/Ability/AuraBeamSpell.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "Character/AuraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Interaction/CombatInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "GameplayCueFunctionLibrary.h"

namespace
{
	FGameplayTag ShockLoopTag()
	{
		static const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("GameplayCue.ShockLoop"));
		return Tag;
	}

	bool IsBeamEnemy(AActor* Caster, AActor* Target)
	{
		return IsValid(Target) && Target != Caster && Target->Implements<UCombatInterface>()
			&& !ICombatInterface::Execute_IsDead(Target)
			&& UAuraAbilitySystemLibrary::IsNotFriend(Caster, Target);
	}
}

bool UAuraBeamSpell::InitializeBeamAim()
{
	FVector Start;
	if (!PrepareBeamTrace(Start)) return false;
	ICombatInterface::Execute_UpdateFacingRotationFromLocation(OwnerCharacter, BeamEndLocation);
	return true;
}

void UAuraBeamSpell::StartBeamTracking()
{
	if (!IsActive() || BeamTimer.IsValid()) return;

	FVector Start;
	if (!PrepareBeamTrace(Start))
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		const FName Socket = ICombatInterface::Execute_GetElectrocuteSocketName(OwnerCharacter);
		if (BeamEffect)
		{
			MainBeam = UNiagaraFunctionLibrary::SpawnSystemAttached(BeamEffect, OwnerCharacter->GetMesh(),
				Socket, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset,
				false, false, ENCPoolMethod::None, false);
		}
		if (BeamLoopSound)
		{
			LoopAudio = UGameplayStatics::SpawnSoundAttached(BeamLoopSound, OwnerCharacter->GetMesh(), Socket);
		}
	}
	UpdateBeam();
}

static void LogBeamProbe(ACharacter*,AActor*,UNiagaraComponent*,FVector);
void UAuraBeamSpell::UpdateBeam()
{
	if (!IsActive() || !IsValid(OwnerCharacter))
	{
		StopBeam();
		return;
	}

	AActor* PreviousHit = BeamHitActor.Get();
	TracePrimaryBeam();
	if (!IsActive()) return;
	UpdatePrimaryBeamVisual(PreviousHit);
	LogBeamProbe(OwnerCharacter,BeamHitActor,MainBeam.Get(),BeamEndLocation);

	// Enemy ASCs replicate ShockLoop. Target selection must also run on a headless server.
	if (OwnerCharacter->HasAuthority())
	{
		AActor* Primary = IsBeamEnemy(OwnerCharacter, BeamHitActor) ? BeamHitActor.Get() : nullptr;
		if (AAuraCharacter* Caster = Cast<AAuraCharacter>(OwnerCharacter))
		{
			Caster->SetBeamPrimaryTarget(Primary);
		}
		RefreshChainTargets(Primary);
	}
	BeamTimer = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UAuraBeamSpell::UpdateBeam);
}

void UAuraBeamSpell::UpdatePrimaryBeamVisual(AActor* PreviousHit)
{
	if (!MainBeam.IsValid()) return;

	MainBeam->SetVariableVec3(TEXT("Beam End"), BeamEndLocation);
	// SpawnBeam 在生成光带时采样终点。先写入新位置，再清掉上一目标留下的长光带。
	if (!MainBeam->IsActive())
	{
		MainBeam->Activate(true);
	}
	else if (PreviousHit != BeamHitActor.Get())
	{
		MainBeam->ReinitializeSystem();
	}
}

void UAuraBeamSpell::RefreshChainTargets(AActor* Primary)
{
	if (ChainOrigin.IsStale() || ChainOrigin.Get() != Primary)
	{
		ClearChainTargets();
		ChainOrigin = Primary;
	}
	//因为允许电束打在 null 上，且更新 ChainOrigin 合法，故这句 Primary 检测放这里合适。
	if (!Primary) return;

	TArray<AActor*> Targets;
	FindChainTargets(Targets);
	for (auto It = ChainCues.CreateIterator(); It; ++It)
	{
		if (!Targets.Contains(It.Key().Get())) //说明本轮扫描，该对象已经在索敌范围外
		{
			if (AActor* Previous = It.Key().Get())
			{
				UGameplayCueFunctionLibrary::RemoveGameplayCueOnActor(Previous, ShockLoopTag(), It.Value());
			}
			It.RemoveCurrent();
		}
	}
	for (AActor* Target : Targets)
	{
		if (ChainCues.Contains(Target)) continue;
		//说明本轮扫描，该对象还不在当前的电束链中
		FGameplayCueParameters& Params = ChainCues.Add(Target);
		Params.SourceObject = Target;
		Params.Location = Target->GetActorLocation();
		Params.TargetAttachComponent = Primary->GetRootComponent();
		Params.Instigator = OwnerCharacter;
		UGameplayCueFunctionLibrary::AddGameplayCueOnActor(Target, ShockLoopTag(), Params);
	}
}

void UAuraBeamSpell::ClearChainTargets()
{
	for (const auto& Pair : ChainCues)
	{
		if (AActor* Target = Pair.Key.Get())
		{
			UGameplayCueFunctionLibrary::RemoveGameplayCueOnActor(Target, ShockLoopTag(), Pair.Value);
		}
	}
	ChainCues.Reset();
	ChainOrigin.Reset();
}

void UAuraBeamSpell::StopBeam()
{
	if (AAuraCharacter* Caster = Cast<AAuraCharacter>(OwnerCharacter); IsValid(Caster) && Caster->HasAuthority())
	{
		Caster->SetBeamPrimaryTarget(nullptr);
	}
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(BeamTimer);
	if (LoopAudio.IsValid()) LoopAudio->FadeOut(0.3f, 0.f);
	if (MainBeam.IsValid()) MainBeam->DestroyComponent();
	ClearChainTargets();
	MainBeam.Reset();
	LoopAudio.Reset();
	BeamHitActor = nullptr;
}

void UAuraBeamSpell::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	StopBeam();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UAuraBeamSpell::PrepareBeamTrace  (FVector& OutStart)
{
	/*这一步为准备重新做电束命中追踪，每次追踪前都应该进行一次运行，主要是设置扫描初始点，和结束点。*/
	OwnerCharacter = CurrentActorInfo ? Cast<ACharacter>(CurrentActorInfo->AvatarActor.Get()) : nullptr;
	BeamHitActor = nullptr;
	BeamEndLocation = FVector::ZeroVector;
	if (!IsValid(OwnerCharacter) || !OwnerCharacter->Implements<UCombatInterface>())
	{
		return false;
	}

	const USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();
	const FName Socket = ICombatInterface::Execute_GetElectrocuteSocketName(OwnerCharacter);
	if (!IsValid(Mesh) || Socket.IsNone() || !Mesh->DoesSocketExist(Socket))
	{
		return false;
	}

	OutStart = Mesh->GetSocketLocation(Socket);
	BeamEndLocation = OutStart + OwnerCharacter->GetActorForwardVector() * MaxBeamRange;
	return true;
}

void UAuraBeamSpell::TracePrimaryBeam()
{
	FVector Start;
	if (!PrepareBeamTrace(Start))
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BeamTrace), false, OwnerCharacter);
	UWorld* World = OwnerCharacter->GetWorld();
	const FVector End = BeamEndLocation;
	if (World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(10.f), Query) &&
		FVector::DistSquared(Start, Hit.ImpactPoint) <= FMath::Square(MaxBeamRange))
	{
		BeamEndLocation = Hit.ImpactPoint;
		BeamHitActor = Hit.GetActor();
	}

	// 客户端播放施法动画时插槽会抬高，专用服务器上的骨骼姿势也可能不同。
	// 补充检测沿角色身体高度平移，起点和终点做相同偏移，避免扫过矮敌人的头顶。
	// 主光束、射程和遮挡检测仍使用真实插槽位置。
	const FVector BodyOffset = OwnerCharacter->GetActorLocation() - Start;
	TArray<FHitResult> Pawns;
	World->SweepMultiByObjectType(Pawns, Start + BodyOffset, BeamEndLocation + BodyOffset, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeCapsule(24.f, 70.f), Query);
	for (const FHitResult& PawnHit : Pawns)
	{
		AActor* Candidate = PawnHit.GetActor();
		if (!IsBeamEnemy(OwnerCharacter, Candidate)) continue;
		const FVector AimPoint = Candidate->GetActorLocation();
		if (FVector::DotProduct(AimPoint - Start, End - Start) <= 0.0 ||
			FVector::DistSquared(Start, AimPoint) > FMath::Square(MaxBeamRange)) continue;
		FHitResult Blocker;
		if (World->LineTraceSingleByChannel(Blocker, Start, AimPoint, ECC_Visibility, Query)
			&& Blocker.GetActor() != Candidate) continue;
		BeamHitActor = Candidate;
		BeamEndLocation = AimPoint;
		return;
	}

	// 仅在本地打空时用服务器的连锁起点补偿位置同步差异。转身、超距或有遮挡时不吸附。
	const AAuraCharacter* Caster = Cast<AAuraCharacter>(OwnerCharacter);
	if (BeamHitActor || !Caster || Caster->HasAuthority()) return;
	AActor* Confirmed = Caster->GetBeamPrimaryTarget();
	if (!IsBeamEnemy(OwnerCharacter, Confirmed)) return;

	const FVector AimPoint = Confirmed->GetActorLocation();
	const FVector ToTarget = AimPoint - Start;
	if (ToTarget.SizeSquared() > FMath::Square(MaxBeamRange) ||
		FVector::DotProduct(ToTarget, Caster->GetActorForwardVector()) <= 0.0) return;
	const float Tolerance = Confirmed->GetSimpleCollisionRadius() + 24.f + 25.f;
	const FVector Closest = FMath::ClosestPointOnSegment(AimPoint, Start + BodyOffset, End + BodyOffset);
	if (FVector::DistSquared2D(AimPoint, Closest) > FMath::Square(Tolerance)) return;
	FHitResult Blocker;
	if (World->LineTraceSingleByChannel(Blocker, Start, AimPoint, ECC_Visibility, Query)
		&& Blocker.GetActor() != Confirmed) return;
	BeamHitActor = Confirmed;
	BeamEndLocation = AimPoint;
}

void UAuraBeamSpell::FindChainTargets(TArray<AActor*>& OutTargets) const
{
	OutTargets.Reset();
	if (!IsBeamEnemy(OwnerCharacter, BeamHitActor) || MaxNumShockTargets <= 0 || ChainRadius <= 0.f)
	{
		return;
	}

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(OwnerCharacter);
	ActorsToIgnore.Add(BeamHitActor);

	TArray<AActor*> OverlappingActors;
	UAuraAbilitySystemLibrary::GetLivePlayersWithRadius(
		OwnerCharacter,
		OverlappingActors,
		ActorsToIgnore,
		ChainRadius,
		BeamHitActor->GetActorLocation());

	OverlappingActors.RemoveAll([this](AActor* Target)
	{
		return !IsBeamEnemy(OwnerCharacter, Target) ||
			FVector::DistSquared(Target->GetActorLocation(), BeamHitActor->GetActorLocation()) > FMath::Square(ChainRadius);
	});
	UAuraAbilitySystemLibrary::GetClosedTargets(MaxNumShockTargets, OverlappingActors, OutTargets, BeamHitActor->GetActorLocation());
}

#include "GameplayCueNotify_Actor.h"
#include "NiagaraSystemInstanceController.h"
#include "EngineUtils.h"
#include "Character/AuraEnemy.h"
static void LogBeamProbe(ACharacter* P,AActor* Hit,UNiagaraComponent* Fx,FVector Target)
{
 auto* W=P->GetWorld();
 int Links=0;
 for(TActorIterator<AGameplayCueNotify_Actor> C(W);C;++C) if(C->GetName().Contains(TEXT("ShockLoop")) && C->IsActorTickEnabled()) ++Links;
 for(TActorIterator<AAuraEnemy> It(W);It;++It){
 if(!It->GetName().Contains(TEXT("WalkingProbe")) && !It->GetName().Contains(TEXT("Goblin_Spear")))continue;
 FVector D=It->GetActorLocation()-P->GetActorLocation();
 FVector S=P->GetMesh()->GetSocketLocation(TEXT("ElectrocuteSocket"));
 double MaxX=0;
 if(Fx && Fx->GetSystemInstanceController()){
 auto Box=Fx->GetSystemInstanceController()->GetLocalBounds().TransformBy(Fx->GetComponentTransform());
 MaxX=(Box.GetCenter()-P->GetActorLocation()).Size()*2;
 }
 UE_LOG(LogTemp,Display,TEXT("BTRACE %d %.3f %.1f %.1f %.1f %.1f %.1f %s"),int(W->GetNetMode()),W->GetTimeSeconds(),D.Dot(P->GetActorForwardVector()),D.Dot(P->GetActorRightVector()),double(Links),(Target-S).Size(),MaxX,*GetNameSafe(Hit));break;
 }
}




