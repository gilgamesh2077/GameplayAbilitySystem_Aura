#include "AuraAbilityTypes.h"

bool FAuraGameplayEffectContext::NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
{
	// One bit per "does this field have a payload" flag. Bits are cheap (4 flags still fit in one
	// byte), the payload behind them is what costs bandwidth, so anything that is usually zero
	// (damage type) is only written when it exists.
	uint32 RepBits = 0;
	if (Ar.IsSaving())
	{
		if (bIsBlockedHit)
		{
			RepBits |= 1 << 0;
		}
		if (bIsCriticalHit)
		{
			RepBits |= 1 << 1;
		}
		if (bIsSuccessfulDebuff)
		{
			RepBits |= 1 << 2;
		}
		if (DamageType.IsValid())
		{
			RepBits |= 1 << 3;
		}
		if (!Character_DeathImpulse.IsZero())
		{
			RepBits |= 1 << 4;
		}
		if (!Weapon_DeathImpulse.IsZero())
		{
			RepBits |= 1 << 5;
		}
		if (bKnockback)
		{
			RepBits |= 1 << 6;
		}
		if (bIsRadiusDamage)
		{
			RepBits |= 1 << 7;
			
			if (RadiusDamageInnerRadius > 0.f)
			{
				RepBits |= 1 << 8;
			}
			
			if (RadiusDamageOuterRadius > 0.f)
			{
				RepBits |= 1 << 9;
			}
			
			if (!RadiusDamageOrigin.IsZero())
			{
				RepBits |= 1 << 10;
			}
		}
	}

	// Super writes its own RepBits + payload first (Instigator, EffectCauser, SourceObject,
	// Actors, HitResult, WorldOrigin). Our data must follow it in the exact same order on
	// both ends - never write a payload before the bits that describe it.
	Super::NetSerialize(Ar, Map, bOutSuccess);
	
	Ar.SerializeBits(&RepBits, 11);

	// Pure flag fields: they carry no extra bytes, so deriving them from RepBits on load is
	// enough. These do NOT need to be written again.
	bIsBlockedHit = (RepBits & (1 << 0)) != 0;
	bIsCriticalHit = (RepBits & (1 << 1)) != 0;
	bIsSuccessfulDebuff = (RepBits & (1 << 2)) != 0;
	bKnockback = (RepBits & (1 << 6)) != 0;
	bIsRadiusDamage = (RepBits & (1 << 7)) != 0;

	// Fields with a payload: the SAME bit test must gate the read and the write, and both
	// ends must execute them in the same order, otherwise the archive stream desyncs.
	if (RepBits & (1 << 3))
	{
		// The flag says a tag was written; on load the shared tag does not exist yet,
		// so allocate it before deserializing into it.
		if (Ar.IsLoading() && !DamageType.IsValid())
		{
			DamageType = MakeShared<FGameplayTag>();
		}
		// FGameplayTag::operator<< serializes TagName (an FName).
		// For network-only archives DamageType->NetSerialize(Ar, Map, bOutSuccess) is tighter
		// (packed tag index), but it requires a valid Map and cannot be used for save archives.
		Ar << *DamageType;
	}
	
	if (RepBits & (1 << 4))
	{
		Character_DeathImpulse.NetSerialize(Ar,Map,bOutSuccess);
	}
	if (RepBits & (1 << 5))
	{
		Weapon_DeathImpulse.NetSerialize(Ar,Map,bOutSuccess);
	}
	
	if (RepBits & (1 << 6))
	{
		KnockbackImpulse.NetSerialize(Ar,Map,bOutSuccess);
	}
	
	if (RepBits & (1 << 7))
	{
		if (RepBits & (1 << 8))
		{
			Ar << RadiusDamageInnerRadius;
		}
		if (RepBits & (1 << 9))
		{
			Ar << RadiusDamageOuterRadius;
		}
		if (RepBits & (1 << 10))
		{
			RadiusDamageOrigin.NetSerialize(Ar,Map,bOutSuccess);
		}
	}

	bOutSuccess = true;
	return true;
}
