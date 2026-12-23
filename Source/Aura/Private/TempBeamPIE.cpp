#include "AbilitySystem/Ability/AuraBeamSpell.h"
#include "Character/AuraEnemy.h"
#include "Character/AuraCharacter.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "NiagaraComponent.h"
#include "NiagaraSystemInstanceController.h"
#include "Components/SkeletalMeshComponent.h"
static void RunBeamTest(UWorld* W,ELevelTick Tick,float Dt)
{
 if(!W->IsGameWorld()||!W->GetFirstPlayerController())return;
 auto* P=Cast<AAuraCharacter>(W->GetFirstPlayerController()->GetPawn());
 if(!P||!P->GetAbilitySystemComponent())return;
 auto* ASC=P->GetAbilitySystemComponent();
 bool Server=P->HasAuthority();
 float t=W->GetTimeSeconds();
 static TWeakObjectPtr<AAuraEnemy> TestEnemy;
 static bool Pressed=false;
 if(Server && !TestEnemy.IsValid() && t>2){
 for(TActorIterator<AAuraEnemy> It(W);It;++It)It->Destroy();
 auto* Class=LoadClass<AAuraEnemy>(nullptr,TEXT("/Game/Blueprints/Character/Goblin_Spear/BP_Goblin_Spear.BP_Goblin_Spear_C"));
 FActorSpawnParameters Params;
 Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 Params.Name=TEXT("WalkingProbe");
 TestEnemy=W->SpawnActor<AAuraEnemy>(Class,P->GetActorLocation()+P->GetActorForwardVector()*1150,FRotator::ZeroRotator,Params);
 if(!TestEnemy.IsValid())return;
 auto* C=Cast<AAIController>(TestEnemy->GetController());
 if(C && C->GetBrainComponent()){C->GetBrainComponent()->StopLogic(TEXT("probe"));C->StopMovement();}
 auto* M=TestEnemy->GetCharacterMovement();M->SetMovementMode(MOVE_Walking);M->MaxWalkSpeed=180;M->bRunPhysicsWithNoController=true;
 auto* BClass=LoadClass<AAuraEnemy>(nullptr,TEXT("/Game/Blueprints/Character/Goblin_Slingshot/BP_Goblin_Slingshot.BP_Goblin_Slingshot_C"));
 Params.Name=TEXT("SecondProbe");
 auto* Other=W->SpawnActor<AAuraEnemy>(BClass,P->GetActorLocation()+FVector(550,400,0),FRotator::ZeroRotator,Params);
 if(Other){
 auto* AI=Cast<AAIController>(Other->GetController());
 if(AI && AI->GetBrainComponent()){AI->GetBrainComponent()->StopLogic(TEXT("probe"));AI->StopMovement();}
 Other->GetCharacterMovement()->DisableMovement();}
 auto* GA=LoadClass<UAuraBeamSpell>(nullptr,TEXT("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute.GA_Electrocute_C"));
 if(!ASC->FindAbilitySpecFromClass(GA)) ASC->GiveAbility(FGameplayAbilitySpec(GA,1));
 UE_LOG(LogTemp,Display,TEXT("PIEBEAM ready fwd %s at %s"),*P->GetActorForwardVector().ToString(),*P->GetActorLocation().ToString());
 }
 if(P->IsLocallyControlled() && !Pressed && t>3){
 for(auto& Spec:ASC->GetActivatableAbilities())if(Spec.Ability->IsA<UAuraBeamSpell>()){
 Spec.InputPressed=true;
 Pressed=true;
 bool Result=ASC->TryActivateAbility(Spec.Handle);
 UE_LOG(LogTemp,Display,TEXT("PIEBEAM cast %d"),Result);break;
 }}
 if(Server && TestEnemy.IsValid()){
 auto* E=TestEnemy.Get();
 auto* M=E->GetCharacterMovement();
 M->SetMovementMode(MOVE_Walking);
 if(t<8)E->SetActorLocation(P->GetActorLocation()+P->GetActorForwardVector()*1150-FVector(0,0,21));
 else if(t<12.3)E->AddMovementInput(-P->GetActorForwardVector(),1,true);
 else if(t<14)E->AddMovementInput(P->GetActorRightVector(),1,true);
 else E->AddMovementInput(-P->GetActorRightVector(),1,true);
 }
}
static FAutoConsoleCommand StartBeamTest(TEXT("Aura.BeginBeamTest"),TEXT("Test"),FConsoleCommandDelegate::CreateLambda([]{
 FWorldDelegates::OnWorldPostActorTick.AddStatic(&RunBeamTest);
}));


