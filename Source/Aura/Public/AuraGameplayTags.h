// See you in the battle

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"


/*
 * AuraGameplayTags
 * 
 * Singleton containing native Gameplay Tags
 */

struct FAuraGameplayTags
{
public:
	static const FAuraGameplayTags& Get() {return GameplayTags;}
	
	static void InitializeNativeGameplayTags();
	
	//Primary Attributes
	FGameplayTag Attributes_Primary_Strength;
	FGameplayTag Attributes_Primary_Intelligence;
	FGameplayTag Attributes_Primary_Resilience;
	FGameplayTag Attributes_Primary_Vigor;
	
	//Secondary Attributes
	FGameplayTag Attributes_Secondary_Armor;
	FGameplayTag Attributes_Secondary_ArmorPenetration;
	FGameplayTag Attributes_Secondary_BlockChance;
	FGameplayTag Attributes_Secondary_CriticalHitChance;
	FGameplayTag Attributes_Secondary_CriticalHitDamage;
	FGameplayTag Attributes_Secondary_CriticalHitResistance;
	FGameplayTag Attributes_Secondary_HealthRegeneration;
	FGameplayTag Attributes_Secondary_ManaRegeneration;
	FGameplayTag Attributes_Secondary_MaxHealth;
	FGameplayTag Attributes_Secondary_MaxMana;
	
	
	
	//Meta
	FGameplayTag Attributes_Meta_IncomingXP;
	
	//InputAction
	FGameplayTag InputTag_LMB;
	FGameplayTag InputTag_RMB;
	FGameplayTag InputTag_1;
	FGameplayTag InputTag_2;
	FGameplayTag InputTag_3;
	FGameplayTag InputTag_4;
	FGameplayTag InputTag_Passive_1;
	FGameplayTag InputTag_Passive_2;
	FGameplayTag InputTag_Space;
	FGameplayTag InputTag_None;
	
	FGameplayTag Damage;
	FGameplayTag Damage_Fire;
	FGameplayTag Damage_Lightning;
	FGameplayTag Damage_Arcane;
	FGameplayTag Damage_Physical;
	
	FGameplayTag Attributes_Resistance_Fire;
	FGameplayTag Attributes_Resistance_Lightning;
	FGameplayTag Attributes_Resistance_Arcane;
	FGameplayTag Attributes_Resistance_Physical;
	
	FGameplayTag Debuff_Burn;
	FGameplayTag Debuff_Stun;
	FGameplayTag Debuff_WeaknessToMagic;
	FGameplayTag Debuff_ShatteredArmor;
	
	FGameplayTag Debuff_Chance;
	//Knockback
	FGameplayTag Knockback_Chance;
	
	//Abilities 注意一个技能只能配上一个Abilities标签 因为广播需要
	FGameplayTag Abilities_Attack;
	FGameplayTag Abilities_Summon;
	FGameplayTag Abilities_Fire_FireBolt;
	FGameplayTag Abilities_Lightning_Electrocute;
	FGameplayTag Abilities_Arcane_ArcaneShards;
	FGameplayTag Abilities_HitReact;
	FGameplayTag Abilities_ApplyMaxWalkSpeed;
	FGameplayTag Abilities_ApplyFallingStatus;
	FGameplayTag Abilities_ApplyWalkingStatus;
	
	FGameplayTag Abilities_Passive_HaloOfProtection;
	FGameplayTag Abilities_Passive_LifeSiphon;
	FGameplayTag Abilities_Passive_ManaSiphon;
	
	FGameplayTag Abilities_None;
	
	FGameplayTag Abilities_Status_Locked;
	FGameplayTag Abilities_Status_Eligible;
	FGameplayTag Abilities_Status_Unlocked;
	FGameplayTag Abilities_Status_Equipped;
	
	FGameplayTag Abilities_Type_Offensive;
	FGameplayTag Abilities_Type_Passive;
	FGameplayTag Abilities_Type_StatusChange;
	FGameplayTag Abilities_Type_None;
	
	//Abilities Activatable
	FGameplayTag Activable_Falling;
	FGameplayTag Activable_Walking;
	
	//Cooldown
	FGameplayTag Cooldown_Summon;
	FGameplayTag Cooldown_Fire_FireBolt;
	FGameplayTag Cooldown_Lightning_Electrocute;
	FGameplayTag Cooldown_Arcane_ArcaneShards;
	
	//CombatSocket
	FGameplayTag CombatSocket_Weapon;
	FGameplayTag CombatSocket_RightHand;
	FGameplayTag CombatSocket_LeftHand;
	FGameplayTag CombatSocket_Tail;
	
	//MontageAttackTag
	
	FGameplayTag Montage_Attack_1;
	FGameplayTag Montage_Attack_2;
	FGameplayTag Montage_Attack_3;
	FGameplayTag Montage_Attack_4;
	
	TMap<FGameplayTag , FGameplayTag> DamageTypesToResistances;
	TMap<FGameplayTag/*Damage Type*/ , FGameplayTag/*Debuff Type*/> DamageTypesToDebuffs;
	
	//Block
	FGameplayTag Block_ClickNiagaraSystem;
	FGameplayTag Block_HitReact;
	FGameplayTag Block_FallingActivatable;
	FGameplayTag Block_WalkingActivatable;
	
	//Status
	FGameplayTag Status_HitReact;
	FGameplayTag Status_Invulnerable;
	FGameplayTag Status_Falling;
	FGameplayTag Status_Walking;
	
	//combo
	FGameplayTag Combo;
	FGameplayTag Event_Montage_ComboWindowClosed;
	FGameplayTag Event_Montage_ComboWindowBegin;
	FGameplayTag Event_Montage_Landed;

private:
	
	static FAuraGameplayTags GameplayTags;
};
