// See you in the battle


#include "Player/AuraPlayerController.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AuraGameplayTags.h"
#include "EnhancedInputSubsystems.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Input/AuraInputComponent.h"
#include "Interaction/EnemyInterface.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "Aura/Aura.h"
#include "Components/SplineComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerInput.h"
#include "KeyState.h"
#include "UI/Widget/DamageTextComponent.h"
#include "Actor/MagicCircle.h"
#include "Components/DecalComponent.h"

AAuraPlayerController::AAuraPlayerController()
{
	bReplicates = true;
	
	Spline = CreateDefaultSubobject<USplineComponent>("Spline");
}

void AAuraPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	CursorTrace();
	AutoRun();
	UpdateMagicCircleLocation();
}

void AAuraPlayerController::ShowDamageNumber_Implementation(float DamageAmount , ACharacter * TargetCharacter, bool bBlockedHit, bool bCriticalHit , bool bDebuff,const FGameplayTag& DamageType)
{
	if (IsValid(TargetCharacter) && DamageTextComponentClass && IsLocalController())
	{
		UDamageTextComponent* DamageText = NewObject<UDamageTextComponent>(TargetCharacter,DamageTextComponentClass);
		DamageText->RegisterComponent();
		DamageText->AttachToComponent(TargetCharacter->GetRootComponent(),FAttachmentTransformRules::KeepRelativeTransform);
		DamageText->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		DamageText->SetDamageText(DamageAmount,bBlockedHit,bCriticalHit,bDebuff,DamageType);
	}
}

void AAuraPlayerController::AutoRun()
{
	if (!bAutoRunning)return;
	
	if (!StopAttackingByMovement()) return;
	
	if (APawn* ControlledPawn = GetPawn())
	{
		const FVector LocationOnSpline = Spline->FindLocationClosestToWorldLocation(ControlledPawn->GetActorLocation(),ESplineCoordinateSpace::World);
		const FVector Direction = Spline->FindDirectionClosestToWorldLocation(LocationOnSpline,ESplineCoordinateSpace::World);
		ControlledPawn->AddMovementInput(Direction);
		
		const float DistanceToDestination = (LocationOnSpline - CachedDestination).Length();
		if (DistanceToDestination <= AutoRunAcceptanceRadius)
		{
			bAutoRunning = false;
		}
	}
}

void AAuraPlayerController::CursorTrace()
{
	// 魔法阵和技能共用地面落点，敌人悬停检测不能覆盖它。
	const bool bAimingCircle = IsValid(MagicCircle);
	GetHitResultUnderCursor(bAimingCircle ? ECC_ExcludePlayers : ECC_Visibility, false, CursorHit);
	if (!CursorHit.bBlockingHit)
	{
		// 鼠标指向地图外（天空/地图边界外）：必须清掉悬停目标。
		// 不能直接 return —— 那样 ThisActor 会保留上一帧的敌人，
		// bTargeting 一直是 true，点击天空也会释放一次空法术。
		LastActor = ThisActor;
		ThisActor = nullptr;
		if (LastActor) LastActor->UnHighlightActor();
		return;
	}
	
	FHitResult HoverHit;
	if (bAimingCircle)
	{
		GetHitResultUnderCursor(ECC_Visibility, false, HoverHit);
	}
	LastActor = ThisActor;
	ThisActor = Cast<IEnemyInterface>(bAimingCircle ? HoverHit.GetActor() : CursorHit.GetActor());
	
	/*
	 * 对于鼠标的线性追踪，结果有如下情况
	 * A：LastActor is nullptr and ThisActor is nullptr
	 * 什么都不做
	 * B：LastActor is nullptr and ThisActor is valid
	 * 高亮ThisActor
	 * C：Both lastActor and ThisActor are valid ,but are not equal
	 * 高亮ThisActor 取消LastActor的高亮
	 * D：Both lastActor and ThisActor are valid and equal
	 * 什么都不做
	 * E：LastActor is valid and ThisActor is nullptr
	 * 取消LastActor的高亮
	 */
	if (LastActor != ThisActor)
	{
		if (LastActor) LastActor->UnHighlightActor();
		if (ThisActor) ThisActor->HighlightActor();
	}
}

bool AAuraPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	const bool bHandled = Super::InputKey(Params);
	if (Params.Event != IE_Released || !PlayerInput || !InputConfig) return bHandled;

	// 同一帧按下又松开时，数字键的最终值为 0，Enhanced Input 可能跳过 Started。
	const FKeyState* State = PlayerInput->GetKeyState(Params.Key);
	if (!State || State->bDownPrevious || State->EventAccumulator[IE_Pressed].IsEmpty()
		|| State->EventAccumulator[IE_Released].IsEmpty()) return bHandled;

	auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	UAuraAbilitySystemComponent* ASC = GetASC();
	if (!Subsystem || !ASC) return bHandled;
	for (const FAuraInputAction& Action : InputConfig->AbilityInputAction)
	{
		if (!Action.InputAction || Action.InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_LMB)
			|| !ASC->IsBeamInput(Action.InputTag)) continue;
		if (!Subsystem->QueryKeysMappedToAction(Action.InputAction).Contains(Params.Key)) continue;

		// 仅补一帧电束输入，下一帧自然触发 Completed，仍走正常的冷却和松键流程。
		Subsystem->InjectInputForAction(Action.InputAction, FInputActionValue(true), {}, {});
		return true;
	}
	return bHandled;
}

void AAuraPlayerController::ShowMagicCircle(UMaterialInterface* DecalMaterial)
{
	if (!IsValid(MagicCircle))
	{
		MagicCircle = GetWorld()->SpawnActor<AMagicCircle>(MagicCircleClass);
		// 首帧也使用地面落点，避免沿用上一帧的敌人表面坐标。
		CursorTrace();
		UpdateMagicCircleLocation();

		if (IsValid(MagicCircle) && DecalMaterial)
		{
			MagicCircle->MagicCircleDecal->SetMaterial(0,DecalMaterial);
		}
	}
}


void AAuraPlayerController::HideMagicCircle()
{
	if (IsValid(MagicCircle))
	{
		MagicCircle->Destroy();
	}
}

void AAuraPlayerController::AbilityInputTagPressed(FGameplayTag InputTag)
{
	// 电束由角色朝向瞄准。独立技能键不依赖鼠标命中，左键仍保留点地移动规则。
	UAuraAbilitySystemComponent* ASC = GetASC();
	const bool bLeftClick = InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_LMB);
	if (!bLeftClick && ASC && ASC->IsBeamInput(InputTag))
	{
		bAutoRunning = false;
		ASC->AbilityInputTagPressed(InputTag);
		return;
	}

	// 用一次新的射线，而不是上一帧缓存下来的 CursorHit：
	// 鼠标指向地图外（没有 blocking hit）时，这次点击应当完全没有响应
	FHitResult PressHit;
	GetHitResultUnderCursor(ECC_Target,false,PressHit);
	if (!PressHit.bBlockingHit)
	{
		// 必须把 bTargeting 清掉：Held 事件紧接着也会触发，
		// 而 ASC 的 AbilityInputTagHeld 会直接 TryActivateAbility。
		// 只 return 不清标志的话，会沿用上一次的 true，点空气照样挥刀。
		bTargeting = false;
		bAutoRunning = false;
		return;
		
	}
		
	bTargeting = PressHit.GetActor() != nullptr;
	bIsEnemy = bTargeting && PressHit.GetActor()->Implements<UEnemyInterface>();
	if (bShiftKeyDown || bIsEnemy || !bLeftClick)
	{// 如果一直按住shift 或者是 敌人 或者 不是鼠标左键 直接判定为技能释放
		if (!InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_Space))//如果不是space 则判定为攻击 阻止自动运动
		bAutoRunning = false;
		if (ASC)
		{
			ASC->AbilityInputTagPressed(InputTag);
		}
	}
}

void AAuraPlayerController::AbilityInputTagReleased(FGameplayTag InputTag)
{
	if (!InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_LMB))
	{
		// 快速松键时 CursorHit 可能还没有刷新，移出地面后也要把松键送达。
		UAuraAbilitySystemComponent* ASC = GetASC();
		if (ASC && (CursorHit.bBlockingHit || ASC->IsBeamInput(InputTag)
			|| InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_Space)))
		{
			ASC->AbilityInputTagReleased(InputTag);
		}
		return;
	}
	
	if (!bShiftKeyDown && !bIsEnemy)
	{
		// 鼠标指向地图外：既不攻击也不移动，直接忽略这次点击
		if (!CursorHit.bBlockingHit)
		{
			FollowTime = 0.f;
			return;
		}
		
		// 火球未出手时锁定点地移动，出手后才允许点击地面打断连击。
		if (bAttacking && GetASC() && !GetASC()->IsComboAttackInterruptible())
		{
			FollowTime = 0.f;
			return;
		}
		//以下为鼠标点击移动逻辑
		const APawn* ControlledPawn = GetPawn();
		if (FollowTime <= ShortPressThreshold && ControlledPawn) //鼠标点击移动
		{
			if (UNavigationPath* NavPath = UNavigationSystemV1::FindPathToLocationSynchronously(this,ControlledPawn->GetActorLocation(),CachedDestination))
			{
				Spline->ClearSplinePoints();
				for (const FVector& PointLoc : NavPath->PathPoints)
				{
					Spline->AddSplinePoint(PointLoc,ESplineCoordinateSpace::World);
				}
				
				if (NavPath->PathPoints.Num() > 0)
				{
					CachedDestination = NavPath->PathPoints[NavPath->PathPoints.Num()-1];
					bAutoRunning = true;
				}
				
			}
			if (GetASC())
			{
				if (!GetASC()->HasMatchingGameplayTag(FAuraGameplayTags::Get().Block_ClickNiagaraSystem))
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,ClickNiagaraSystem,CachedDestination);
				}
			}
			
		}
		FollowTime = 0.f;
		return;
	}
	
	if (GetASC() && (bShiftKeyDown || bIsEnemy))
	{
		GetASC()->AbilityInputTagReleased(InputTag);
	}
	
	FollowTime = 0.f;
}

void AAuraPlayerController::AbilityInputTagHeld(FGameplayTag InputTag)
{
	if (!InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_LMB))
	{
		if (GetASC() && (CursorHit.bBlockingHit 
			|| InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_Space)))
		{
			GetASC()->AbilityInputTagHeld(InputTag);
		}
		return ;
	}
	
	// 鼠标没指向任何表面
	if (!CursorHit.bBlockingHit) return;
	if (!CursorHit.GetActor()) return;
	
	if (bShiftKeyDown || CursorHit.GetActor()->Implements<UEnemyInterface>())// 技能触发
	{
		bAutoRunning = false;
		if (GetASC())
		{
			GetASC()->AbilityInputTagHeld(InputTag);
		}
		FollowTime = 0.f;
		return;
	}
		
	FollowTime += GetWorld()->GetDeltaSeconds();
		
	if (CursorHit.bBlockingHit)
	{
		CachedDestination = CursorHit.ImpactPoint;
	}
	
	if (!StopAttackingByMovement())
	{
		FollowTime = 0.f;
		return;
	}
		
	if (APawn* ControlledPawn = GetPawn())
	{
		bAutoRunning = false;
		const FVector WorldDirection = (CachedDestination - ControlledPawn->GetActorLocation()).GetSafeNormal();
		ControlledPawn->AddMovementInput(WorldDirection);
	}
	
}

UAuraAbilitySystemComponent* AAuraPlayerController::GetASC()
{
	if (AuraAbilitySystemComponent == nullptr) 
	{
		AuraAbilitySystemComponent = Cast<UAuraAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn<APawn>()));
	}
	return AuraAbilitySystemComponent;
}

void AAuraPlayerController::BeginPlay()
{
	Super::BeginPlay();
	check(AuraContext);
	
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem)
	{
		Subsystem->AddMappingContext( AuraContext , 0 );
	}
	
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	
	FInputModeGameAndUI InputModeData;
	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputModeData.SetHideCursorDuringCapture(false);
	SetInputMode(InputModeData);
}

void AAuraPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	
	UAuraInputComponent* AuraInputComponent = CastChecked<UAuraInputComponent>(InputComponent);
	
	AuraInputComponent->BindAction(MoveAction,ETriggerEvent::Triggered,this,&AAuraPlayerController::Move);
	AuraInputComponent->BindAction(ShiftAction,ETriggerEvent::Started,this,&AAuraPlayerController::ShiftPressed);
	AuraInputComponent->BindAction(ShiftAction,ETriggerEvent::Completed,this,&AAuraPlayerController::ShiftReleased);
	AuraInputComponent->BindAbilityActions(InputConfig,this,&ThisClass::AbilityInputTagPressed,&ThisClass::AbilityInputTagReleased,&ThisClass::AbilityInputTagHeld);
}

bool AAuraPlayerController::StopAttackingByMovement()
{
	if (bAttacking)
	{
		UAuraAbilitySystemComponent* ASC = GetASC();
		if (ASC && ASC->IsComboAttackInterruptible())
		{
			CancelComboAttackForMovement();
			return true;
		}
		return false;
	}
	return true;
}

void AAuraPlayerController::Move(const FInputActionValue& InputActionValue)
{
	bAutoRunning = false;
	const FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();
	if (InputAxisVector.IsNearlyZero()) return;
	if (!StopAttackingByMovement()) return;
	const FRotator YawRotation (0.f,GetControlRotation().Yaw,0.f);
	
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	
	if (APawn* ControlledPawn = GetPawn<APawn>())
	{
		ControlledPawn->AddMovementInput(ForwardDirection,InputAxisVector.Y);
		ControlledPawn->AddMovementInput(RightDirection,InputAxisVector.X);
	}
}

void AAuraPlayerController::CancelComboAttackForMovement()
{
	UAuraAbilitySystemComponent* ASC = GetASC();
	if (ASC && ASC->IsComboAttackInterruptible())// 只有在可以打断的时候才可以通过移动打断
	{
		ASC->CancelComboAttackAbilities();
	}
}

bool AAuraPlayerController::GetMagicCircleHit(FHitResult& OutHit) const
{
	if (!IsValid(MagicCircle) || !CursorHit.bBlockingHit) return false;
	OutHit = CursorHit;
	OutHit.Location = OutHit.ImpactPoint = MagicCircle->GetActorLocation();
	return true;
}

void AAuraPlayerController::UpdateMagicCircleLocation()
{
	if (IsValid(MagicCircle) && CursorHit.bBlockingHit)
	{
		MagicCircle->SetActorLocation(CursorHit.ImpactPoint);
	}
}
