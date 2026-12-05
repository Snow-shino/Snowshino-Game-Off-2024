#include "NoirLeaderboardTypes.h"

int32 UNoirLeaderboardLibrary::SecondsToMs(float Seconds)
{
	if (!(Seconds > 0.f)) // also catches NaN
	{
		return 0;
	}
	const double Ms = FMath::RoundToDouble(static_cast<double>(Seconds) * 1000.0);
	return static_cast<int32>(FMath::Min(Ms, static_cast<double>(MAX_int32)));
}

FString UNoirLeaderboardLibrary::FormatRunTime(float Seconds)
{
	const int32 TotalMs = SecondsToMs(Seconds);
	const int32 Minutes = TotalMs / 60000;
	const int32 Secs = (TotalMs / 1000) % 60;
	const int32 Ms = TotalMs % 1000;
	return FString::Printf(TEXT("%d:%02d.%03d"), Minutes, Secs, Ms);
}

bool UNoirLeaderboardLibrary::IsBetterTime(int32 NewMs, int32 ExistingBestMs)
{
	if (NewMs <= 0)
	{
		return false;
	}
	return ExistingBestMs <= 0 || NewMs < ExistingBestMs;
}

FName UNoirLeaderboardLibrary::LevelIdFromMapName(const FString& MapName)
{
	FString Name = MapName;
	int32 Index = INDEX_NONE;
	if (Name.FindLastChar(TEXT('/'), Index))
	{
		Name.RightChopInline(Index + 1);
	}
	if (Name.FindChar(TEXT('.'), Index))
	{
		Name.LeftInline(Index);
	}
	// PIE maps are "UEDPIE_<n>_<Map>".
	if (Name.StartsWith(TEXT("UEDPIE_")))
	{
		const int32 SecondUnderscore = Name.Find(TEXT("_"), ESearchCase::CaseSensitive, ESearchDir::FromStart, 7);
		if (SecondUnderscore != INDEX_NONE)
		{
			Name.RightChopInline(SecondUnderscore + 1);
		}
	}
	return Name.IsEmpty() ? NAME_None : FName(*Name);
}

FString UNoirLeaderboardLibrary::MakeBoardName(const FString& Prefix, FName LevelId)
{
	return (Prefix + LevelId.ToString()).Left(128);
}
