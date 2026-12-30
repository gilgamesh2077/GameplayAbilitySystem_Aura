// See you in the battle


#include "AbilitySystem/Ability/AuraFireBlast.h"

FString UAuraFireBlast::GetDescription(int32 Level)
{
	const float ScaleDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = GetManaCost(Level);
	const float Cooldown = GetCooldown(Level);
	
	if (Level == 1)
	{
		return FString::Printf(TEXT(
			//Title
			"<Title>FIRE BOLT</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Launches a bolt of fire, "
			"exploding on impact and dealing: </>"
			"<Damage>%.1f</><Default> fire damage with "
			"a chance to burn</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			//Values
			Level,
			-ManaCost,
			ScaleDamage,
			Cooldown);
	}
	else
	{
		return FString::Printf(TEXT(
			//Title
			"<Title>FIRE BOLT</>\n\n"
			//Level
			"<Small>Level:</><Level>%d</>\n"
			//ManaCost
			"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
			//Damage
			"<Default>Launches %d bolts of fire,"
			" exploding on impact and dealing: </>:"
			"<Damage>%.1f</><Default> fire damage with"
			" a chance to burn</>\n\n"
			//Cooldown
			"<Small>Cooldown: </><Cooldown>%.1f</>\n"
			),
			Level,
			-ManaCost,
			FMath::Min(Level , NumFireBalls),
			ScaleDamage,
			Cooldown);
	}
}

FString UAuraFireBlast::GetNextLevelDescription(int32 Level)
{
	const float ScaleDamage = Damage.GetValueAtLevel(Level+1);
	const float NextLevelManaCost = GetManaCost(Level+1);
	const float NextLevelCooldown = GetCooldown(Level+1);
	
	return FString::Printf(TEXT(
		//Title
		"<Title>NEXT LEVEL:</>\n\n"
		//Level
		"<Small>Level:</><Level>%d</>\n"
		//ManaCost
		"<Small>ManaCost: </><ManaCost>%.1f</>\n\n"
		//Damage
		"<Default>Launches %d bolts of fire,"
		" exploding on impact and dealing: </>"
		"<Damage>%.1f</><Default> fire damage with"
		" a chance to burn</>\n\n"
		//Cooldown
		"<Small>Cooldown: </><Cooldown>%.1f</>\n"
		),
		Level+1,
		-NextLevelManaCost,
		FMath::Min(Level+1 , NumFireBalls),
		ScaleDamage,
		NextLevelCooldown);
}
