// See you in the battle


#include "AbilitySystem/Ability/AuraArcaneShards.h"

FString UAuraArcaneShards::GetDescription(int32 Level)
{
	const float ScaleDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = GetManaCost(Level);
	const float Cooldown = GetCooldown(Level);
	
	if (Level == 1)
		return FString::Printf(TEXT(
			//Title
			"<Title>ARCANE SHARD</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Summon an arcane shard, "
			"dealing: </>"
			"<Damage>%.1f</><Default> arcane damage (Radial damage that decreases with distance) with "
			"a chance to weakness to magic</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			Level,
			-ManaCost,
			ScaleDamage,
			Cooldown);
	
	else
	{
		return FString::Printf(TEXT(
			//Title
			"<Title>ARCANE SHARDS</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Summon %d arcane shards, "
			"dealing: </>"
			"<Damage>%.1f</><Default> arcane damage (Radial damage that decreases with distance) with "
			"a chance to weakness to magic</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			Level,
			-ManaCost,
			FMath::Min(Level,MaxNumShards),
			ScaleDamage,
			Cooldown);
	}
}

FString UAuraArcaneShards::GetNextLevelDescription(int32 Level)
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
			"<Default>Summon %d arcane shards, "
			"dealing: </>"
			"<Damage>%.1f</><Default> arcane damage (Radial damage that decreases with distance) with "
			"a chance to weakness to magic</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			NextLevel,
			-ManaCost,
			FMath::Min(NextLevel,MaxNumShards),
			ScaleDamage,
			Cooldown);
}
