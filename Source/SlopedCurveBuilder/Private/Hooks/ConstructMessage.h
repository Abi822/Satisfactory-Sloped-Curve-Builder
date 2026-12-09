#pragma once

#include "CoreMinimal.h"

class AFGHologram;

struct FConstructMessage
{
	static bool IsCarriedBy(const AFGHologram& Hologram);
	static void Serialize(FArchive& Archive, AFGHologram& Hologram);

private:
	static void Write(FArchive& Archive, const AFGHologram& Hologram);
	static void Read(FArchive& Archive, AFGHologram& Hologram);
};
