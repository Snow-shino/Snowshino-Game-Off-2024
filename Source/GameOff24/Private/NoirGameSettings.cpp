#include "NoirGameSettings.h"

#include "Engine/World.h"

UNoirGameSettings::UNoirGameSettings()
{
	SectionName = TEXT("Noir Runner");
}

int32 UNoirGameSettings::FindLevelIndex(FName LevelId) const
{
	return Levels.IndexOfByPredicate([LevelId](const FNoirLevelInfo& Info) { return Info.GetLevelId() == LevelId; });
}

namespace NoirRun
{
	FString FormatTime(double Seconds)
	{
		if (Seconds < 0.0)
		{
			return TEXT("--:--.---");
		}
		const int64 TotalMs = static_cast<int64>(FMath::RoundToDouble(Seconds * 1000.0));
		const int64 Minutes = TotalMs / 60000;
		const int64 Secs = (TotalMs / 1000) % 60;
		const int64 Ms = TotalMs % 1000;
		return FString::Printf(TEXT("%lld:%02lld.%03lld"), Minutes, Secs, Ms);
	}

	int32 ToMilliseconds(double Seconds)
	{
		const double Ms = FMath::RoundToDouble(FMath::Max(0.0, Seconds) * 1000.0);
		return static_cast<int32>(FMath::Min(Ms, static_cast<double>(MAX_int32)));
	}
}
