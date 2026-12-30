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
		return IsValid(Caster) && IsValid(Target) && Target != Caster && Target->Implements<UCombatInterface>()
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
	BeamStartTime = GetWorld()->GetTimeSeconds();
	UpdateBeam();
}

void UAuraBeamSpell::RequestBeamRelease()
{
	// 松键可能早于起手蒙太奇的 OnCompleted，交给持续更新统一处理。
	bReleaseRequested = true;
}

AActor* UAuraBeamSpell::GetBeamActor() const
{
	return IsBeamEnemy(OwnerCharacter, BeamHitActor) ? BeamHitActor.Get() : nullptr;
}

TArray<AActor*> UAuraBeamSpell::GetChainActors() const
{
	TArray<AActor*> Result;
	AActor* Primary = GetBeamActor();
	if (!Primary) return Result;

	if (OwnerCharacter->HasAuthority())
	{
		if (ChainOrigin.Get() != Primary) return Result;
		for (const auto& Pair : ChainCues)
		{
			if (IsBeamEnemy(OwnerCharacter, Pair.Key.Get())) Result.Add(Pair.Key.Get());
		}
	}
	else if (const AAuraCharacter* Caster = Cast<AAuraCharacter>(OwnerCharacter))
	{
		// 本地已转向新敌人时，不把上一个主目标的分支带过来。
		const auto& Targets = Caster->GetBeamTargets();
		if (Targets.IsEmpty() || Targets[0] != Primary) return Result;
		for (int32 Index = 1; Index < Targets.Num(); ++Index)
		{
			if (IsBeamEnemy(OwnerCharacter, Targets[Index])) Result.Add(Targets[Index]);
		}
	}
	return Result;
}

TArray<AActor*> UAuraBeamSpell::GetLinkedEnemies() const
{
	TArray<AActor*> Result = GetChainActors();
	if (AActor* Primary = GetBeamActor()) Result.Insert(Primary, 0);
	return Result;
}

void UAuraBeamSpell::UpdateBeam()
{
	if (!IsActive() || !IsValid(OwnerCharacter))
	{
		StopBeam();
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const bool bTimedOut = Now - BeamStartTime >= FMath::Max(0.1f, MaxBeamDuration);
	if (bTimedOut || (bReleaseRequested && EarliestReleaseTime.IsSet() && Now >= EarliestReleaseTime.GetValue()))
	{
		// WaitInputRelease 已同步松键。预测技能两端各自计时，避免服务器先播完
		// 起手时提前截断客户端的最短显示时间。外部打断仍走正常的同步取消。
		if (GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)
		{
			K2_EndAbilityLocally();
		}
		else
		{
			K2_EndAbility();
		}
		return;
	}

	AActor* PreviousHit = BeamHitActor.Get();
	TracePrimaryBeam();
	if (!IsActive()) return;
	UpdatePrimaryBeamVisual(PreviousHit);

	// Niagara 首次加载可能异步激活。最短显示从首次激活算，最长施法始终有硬上限。
	if (!EarliestReleaseTime.IsSet() && (!MainBeam.IsValid() || MainBeam->IsActive()))
	{
		EarliestReleaseTime = Now + FMath::Max(0.1f, MinBeamDuration);
	}

	// Enemy ASCs replicate ShockLoop. Target selection must also run on a headless server.
	if (OwnerCharacter->HasAuthority())
	{
		RefreshChainTargets(GetBeamActor());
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
	TArray<AActor*> Targets;
	if (Primary) FindChainTargets(Primary, Targets);

	const bool bOriginChanged = ChainOrigin.IsStale() || ChainOrigin.Get() != Primary;
	// Primary 不是 ChainCues 的 key，旧主目标必须在这里单独清。
	// 之前用 ChainOrigin 赋值后的旧指针同时做 false/true，导致旧主目标永远停在 ShockLoop，
	// 新主目标也要等下一帧才进入 ShockLoop。
	AActor* PreviousOrigin = ChainOrigin.Get();
	
	for (auto It = ChainCues.CreateIterator(); It; ++It)
	{
		if (bOriginChanged || !Targets.Contains(It.Key().Get()))
		{
			if (AActor* Previous = It.Key().Get())
			{
				UGameplayCueFunctionLibrary::RemoveGameplayCueOnActor(Previous, ShockLoopTag(), It.Value());
				if (Previous->Implements<UCombatInterface>())
				{
					ICombatInterface::Execute_SetIsShocked(Previous, false);
				}
			}
			It.RemoveCurrent();
		}
	}

	if (bOriginChanged)
	{
		// 新主目标可能刚从旧主目标的分支列表中移除，所以要在清理旧分支之后再把它置为 true。
		if (PreviousOrigin && PreviousOrigin->Implements<UCombatInterface>())
		{
			ICombatInterface::Execute_SetIsShocked(PreviousOrigin, false);
		}
		ChainOrigin = Primary;
		if (Primary && Primary->Implements<UCombatInterface>())
		{
			ICombatInterface::Execute_SetIsShocked(Primary, true);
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
		if (Target->Implements<UCombatInterface>())
		{
			ICombatInterface::Execute_SetIsShocked(Target, true);
		}
	}
	if (AAuraCharacter* Caster = Cast<AAuraCharacter>(OwnerCharacter); IsValid(Caster))
	{
		Caster->SetBeamTargets(Primary, Targets);
	}
}

void UAuraBeamSpell::StopBeam()
{
	if (ChainOrigin.IsValid() || ChainOrigin.IsStale() || !ChainCues.IsEmpty())
	{
		RefreshChainTargets(nullptr);
	}
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(BeamTimer);
	if (LoopAudio.IsValid()) LoopAudio->FadeOut(0.3f, 0.f);
	if (MainBeam.IsValid()) MainBeam->DestroyComponent();
	MainBeam.Reset();
	LoopAudio.Reset();
	bReleaseRequested = false;
	BeamStartTime = 0.0;
	EarliestReleaseTime.Reset();
	OwnerCharacter = nullptr;
	BeamEndLocation = FVector::ZeroVector;
	BeamHitActor = nullptr;
}

void UAuraBeamSpell::DamageResolution()
{
	TArray<AActor*> ChainTargetsEnemies = GetLinkedEnemies();
	for (auto Target : ChainTargetsEnemies)
	{
		FDamageEffectParams Params = MakeDamageEffectParamsFromClassDefaults(Target);
		UAuraAbilitySystemLibrary::ApplyDamageEffect(Params);
	}
}

void UAuraBeamSpell::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	DamageResolution();
	StopBeam();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UAuraBeamSpell::PrepareBeamTrace(FVector& OutStart)
{
	OwnerCharacter = CurrentActorInfo ? Cast<ACharacter>(CurrentActorInfo->AvatarActor.Get()) : nullptr;
	BeamHitActor = nullptr;
	BeamEndLocation = FVector::ZeroVector;
	if (!IsValid(OwnerCharacter) || !OwnerCharacter->Implements<UCombatInterface>() ||
		ICombatInterface::Execute_IsDead(OwnerCharacter))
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
	constexpr float BeamRadius = 24.f;
	const FVector BodyOffset = OwnerCharacter->GetActorLocation() - Start;
	TArray<FHitResult> Pawns;
	World->SweepMultiByObjectType(Pawns, Start + BodyOffset, BeamEndLocation + BodyOffset, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeCapsule(BeamRadius, 70.f), Query);
	const auto TrySelect = [&](AActor* Candidate)
	{
		if (!IsBeamEnemy(OwnerCharacter, Candidate)) return false;
		const FVector AimPoint = Candidate->GetActorLocation();
		if (FVector::DotProduct(AimPoint - Start, End - Start) <= 0.0 ||
			FVector::DistSquared(Start, AimPoint) > FMath::Square(MaxBeamRange)) return false;
		FHitResult Blocker;
		if (World->LineTraceSingleByChannel(Blocker, Start, AimPoint, ECC_Visibility, Query)
			&& Blocker.GetActor() != Candidate) return false;
		BeamHitActor = Candidate;
		BeamEndLocation = AimPoint;
		return true;
	};

	for (const FHitResult& PawnHit : Pawns)
	{
		if (TrySelect(PawnHit.GetActor())) return;
	}

	// 仅在本地打空时用服务器的连锁起点补偿位置同步差异。转身、超距或有遮挡时不吸附。
	const AAuraCharacter* Caster = Cast<AAuraCharacter>(OwnerCharacter);
	if (BeamHitActor || !Caster || Caster->HasAuthority()) return;
	const auto& Targets = Caster->GetBeamTargets();
	if (Targets.IsEmpty() || !IsValid(Targets[0])) return;
	AActor* Confirmed = Targets[0];
	const FVector AimPoint = Confirmed->GetActorLocation();
	const float Tolerance = Confirmed->GetSimpleCollisionRadius() + BeamRadius + 25.f;
	const FVector Closest = FMath::ClosestPointOnSegment(AimPoint, Start + BodyOffset, End + BodyOffset);
	if (FVector::DistSquared2D(AimPoint, Closest) <= FMath::Square(Tolerance)) TrySelect(Confirmed);
}

void UAuraBeamSpell::FindChainTargets(AActor* Primary, TArray<AActor*>& OutTargets) const
{
	OutTargets.Reset();
	if (MaxNumShockTargets <= 0 || ChainRadius <= 0.f)
	{
		return;
	}

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(OwnerCharacter);
	ActorsToIgnore.Add(Primary);

	TArray<AActor*> OverlappingActors;
	UAuraAbilitySystemLibrary::GetLivePlayersWithRadius(
		OwnerCharacter,
		OverlappingActors,
		ActorsToIgnore,
		ChainRadius,
		Primary->GetActorLocation());

	OverlappingActors.RemoveAll([this, Primary](AActor* Target)
	{
		return !IsBeamEnemy(OwnerCharacter, Target) ||
			FVector::DistSquared(Target->GetActorLocation(), Primary->GetActorLocation()) > FMath::Square(ChainRadius);
	});
	
	int32 ChainTargetsNum = FMath::Min(GetAbilityLevel(),MaxNumShockTargets);
	UAuraAbilitySystemLibrary::GetClosedTargets(ChainTargetsNum, OverlappingActors, OutTargets, Primary->GetActorLocation());
}
