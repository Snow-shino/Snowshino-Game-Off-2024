#include "NoirRankTypes.h"

#include "NoirGameSettings.h"
#include "NoirLeaderboardSubsystem.h"
#include "NoirLeaderboardTypes.h"

#define LOCTEXT_NAMESPACE "NoirRank"

FNoirRankTargets FNoirRankTargets::Resolved() const
{
	FNoirRankTargets Out = *this;
	if (!IsSet())
	{
		return FNoirRankTargets();
	}
	if (Out.A <= 0.f) Out.A = Out.S * 1.25f;
	if (Out.B <= 0.f) Out.B = Out.S * 1.5f;
	if (Out.C <= 0.f) Out.C = Out.S * 2.f;
	// Keep the ladder in order even if someone typed them backwards.
	Out.A = FMath::Max(Out.A, Out.S);
	Out.B = FMath::Max(Out.B, Out.A);
	Out.C = FMath::Max(Out.C, Out.B);
	return Out;
}

float FNoirRankTargets::GetTime(ENoirRank Rank) const
{
	switch (Rank)
	{
	case ENoirRank::S: return S;
	case ENoirRank::A: return A;
	case ENoirRank::B: return B;
	case ENoirRank::C: return C;
	default: return 0.f;
	}
}

FNoirRankResult UNoirRankLibrary::ComputeRank(const FNoirRankTargets& InTargets, float TimeSeconds)
{
	FNoirRankResult Result;
	const FNoirRankTargets Targets = InTargets.Resolved();
	if (!Targets.IsSet() || !(TimeSeconds > 0.f))
	{
		return Result;
	}

	// Compare in whole milliseconds, like the leaderboard, so 40.0004 s still counts as 40.000.
	const int32 Ms = UNoirLeaderboardLibrary::SecondsToMs(TimeSeconds);
	auto Beats = [Ms](float Target) { return Ms <= UNoirLeaderboardLibrary::SecondsToMs(Target); };

	if (Beats(Targets.S)) Result.Rank = ENoirRank::S;
	else if (Beats(Targets.A)) Result.Rank = ENoirRank::A;
	else if (Beats(Targets.B)) Result.Rank = ENoirRank::B;
	else if (Beats(Targets.C)) Result.Rank = ENoirRank::C;
	else Result.Rank = ENoirRank::D;

	if (Result.Rank != ENoirRank::S)
	{
		Result.NextRank = static_cast<ENoirRank>(static_cast<uint8>(Result.Rank) + 1);
		Result.NextRankTime = Targets.GetTime(Result.NextRank);
		Result.SecondsToNextRank = FMath::Max(0.f, TimeSeconds - Result.NextRankTime);
	}
	return Result;
}

FNoirRankTargets UNoirRankLibrary::GetRankTargets(FName LevelId)
{
	const UNoirGameSettings* Settings = UNoirGameSettings::Get();
	if (!Settings)
	{
		return FNoirRankTargets();
	}
	const int32 Index = Settings->FindLevelIndex(LevelId);
	if (Settings->Levels.IsValidIndex(Index) && Settings->Levels[Index].RankTargets.IsSet())
	{
		return Settings->Levels[Index].RankTargets.Resolved();
	}
	return Settings->DefaultRankTargets.Resolved();
}

FNoirRankResult UNoirRankLibrary::GetRankForLevel(FName LevelId, float TimeSeconds)
{
	return ComputeRank(GetRankTargets(LevelId), TimeSeconds);
}

ENoirRank UNoirRankLibrary::GetBestRank(const UObject* WorldContextObject, FName LevelId)
{
	const UNoirLeaderboardSubsystem* Leaderboard = UNoirLeaderboardSubsystem::Get(WorldContextObject);
	float Best = 0.f;
	if (!Leaderboard || !Leaderboard->GetLocalBestTime(LevelId, Best))
	{
		return ENoirRank::None;
	}
	return GetRankForLevel(LevelId, Best).Rank;
}

FText UNoirRankLibrary::RankToText(ENoirRank Rank)
{
	switch (Rank)
	{
	case ENoirRank::S: return LOCTEXT("S", "S");
	case ENoirRank::A: return LOCTEXT("A", "A");
	case ENoirRank::B: return LOCTEXT("B", "B");
	case ENoirRank::C: return LOCTEXT("C", "C");
	case ENoirRank::D: return LOCTEXT("D", "D");
	default: return FText::GetEmpty();
	}
}

FLinearColor UNoirRankLibrary::RankColor(ENoirRank Rank)
{
	switch (Rank)
	{
	case ENoirRank::S: return FLinearColor(1.f, 0.78f, 0.2f);
	case ENoirRank::A: return FLinearColor(0.85f, 0.15f, 0.12f);
	case ENoirRank::B: return FLinearColor(0.9f, 0.9f, 0.9f);
	case ENoirRank::C: return FLinearColor(0.6f, 0.6f, 0.6f);
	default: return FLinearColor(0.4f, 0.4f, 0.4f);
	}
}

FText UNoirRankLibrary::DescribeRank(const FNoirRankResult& Result)
{
	if (Result.Rank == ENoirRank::None)
	{
		return FText::GetEmpty();
	}
	const FText RankLine = FText::Format(LOCTEXT("RankLine", "RANK {0}"), RankToText(Result.Rank));
	if (Result.NextRank == ENoirRank::None)
	{
		return RankLine;
	}
	FNumberFormattingOptions TwoDecimals;
	TwoDecimals.MinimumFractionalDigits = 2;
	TwoDecimals.MaximumFractionalDigits = 2;
	return FText::Format(LOCTEXT("RankNext", "{0}   |   {1} at {2} ({3} s faster)"),
		RankLine, RankToText(Result.NextRank),
		FText::FromString(UNoirLeaderboardLibrary::FormatRunTime(Result.NextRankTime)),
		FText::AsNumber(Result.SecondsToNextRank, &TwoDecimals));
}

#undef LOCTEXT_NAMESPACE
