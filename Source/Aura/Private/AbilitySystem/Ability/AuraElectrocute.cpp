// See you in the battle


#include "AbilitySystem/Ability/AuraElectrocute.h"

FString UAuraElectrocute::GetDescription(int32 Level)
{
	const float ScaleDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = GetManaCost(Level);
	const float Cooldown = GetCooldown(Level);
	
	if (Level == 1)
		return FString::Printf(TEXT(
			//Title
			"<Title>ELECTROCUTE</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Emits a beam with a chain, "
			"dealing: </>"
			"<Damage>%.1f</><Default> lightning damage with "
			"a chance to stun</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			Level,
			-ManaCost,
			ScaleDamage,
			Cooldown);
	return FString::Printf(TEXT(
			//Title
			"<Title>ELECTROCUTE</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Emits a beam with %d chains, "
			"dealing: </>"
			"<Damage>%.1f</><Default> lightning damage with "
			"a chance to stun</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			Level,
			-ManaCost,
			FMath::Min(Level,MaxNumShockTargets),
			ScaleDamage,
			Cooldown);
}

FString UAuraElectrocute::GetNextLevelDescription(int32 Level)
{
	const int32 NextLevel = Level + 1;
	const float ScaleDamage = Damage.GetValueAtLevel(NextLevel);
	const float ManaCost = GetManaCost(NextLevel);
	const float Cooldown = GetCooldown(NextLevel);
	
	return FString::Printf(TEXT(
			//Title
			"<Title>NEXT LEVEL:</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Emits a beam with %d chains, "
			"dealing: </>"
			"<Damage>%.1f</><Default> Lightning damage with "
			"a chance to stun</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			NextLevel,
			-ManaCost,
			FMath::Min(NextLevel,MaxNumShockTargets),
			ScaleDamage,
			Cooldown);
}
