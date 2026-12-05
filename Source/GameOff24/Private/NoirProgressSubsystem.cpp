#include "NoirProgressSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NoirClueData.h"
#include "NoirGameSettings.h"
#include "NoirSaveGame.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirProgress, Log, All);

const TCHAR* UNoirProgressSubsystem::SlotName = TEXT("NoirProgress");

void UNoirProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		SaveData = Cast<UNoirSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	}
	if (!SaveData)
	{
		SaveData = Cast<UNoirSaveGame>(UGameplayStatics::CreateSaveGameObject(UNoirSaveGame::StaticClass()));
	}

	if (UNoirGameSettings::Get()->Levels.IsEmpty())
	{
		UE_LOG(LogNoirProgress, Warning, TEXT("No levels listed in Project Settings > Game > Noir Runner; next level / level select have nothing to open."));
	}
}

UNoirProgressSubsystem* UNoirProgressSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UNoirProgressSubsystem>() : nullptr;
}

const TArray<FNoirLevelInfo>& UNoirProgressSubsystem::GetLevels() const
{
	return UNoirGameSettings::Get()->Levels;
}

FName UNoirProgressSubsystem::GetCurrentLevelId(const UObject* WorldContext)
{
	return FName(*UGameplayStatics::GetCurrentLevelName(WorldContext, true));
}

int32 UNoirProgressSubsystem::GetCurrentLevelIndex(const UObject* WorldContext) const
{
	return UNoirGameSettings::Get()->FindLevelIndex(GetCurrentLevelId(WorldContext));
}

FText UNoirProgressSubsystem::GetCurrentLevelName(const UObject* WorldContext) const
{
	const int32 Index = GetCurrentLevelIndex(WorldContext);
	return GetLevels().IsValidIndex(Index) ? GetLevels()[Index].GetDisplayName() : FText::FromName(GetCurrentLevelId(WorldContext));
}

bool UNoirProgressSubsystem::IsLevelCompleted(FName LevelId) const
{
	return SaveData && SaveData->CompletedLevels.Contains(LevelId);
}

bool UNoirProgressSubsystem::IsLevelUnlocked(int32 LevelIndex) const
{
	const TArray<FNoirLevelInfo>& Levels = GetLevels();
	if (!Levels.IsValidIndex(LevelIndex))
	{
		return false;
	}
	if (UNoirGameSettings::Get()->bUnlockAllLevels || LevelIndex == 0)
	{
		return true;
	}
	return IsLevelCompleted(Levels[LevelIndex - 1].GetLevelId());
}

int32 UNoirProgressSubsystem::GetContinueLevelIndex() const
{
	const TArray<FNoirLevelInfo>& Levels = GetLevels();
	for (int32 i = 0; i < Levels.Num(); ++i)
	{
		if (!IsLevelCompleted(Levels[i].GetLevelId()))
		{
			return i;
		}
	}
	return 0;
}

bool UNoirProgressSubsystem::OpenLevelByIndex(const UObject* WorldContext, int32 LevelIndex)
{
	const TArray<FNoirLevelInfo>& Levels = GetLevels();
	if (!Levels.IsValidIndex(LevelIndex) || Levels[LevelIndex].Map.IsNull())
	{
		UE_LOG(LogNoirProgress, Error, TEXT("OpenLevelByIndex: no level %d in the level list."), LevelIndex);
		return false;
	}
	UGameplayStatics::OpenLevelBySoftObjectPtr(WorldContext, Levels[LevelIndex].Map);
	return true;
}

void UNoirProgressSubsystem::OpenNextLevel(const UObject* WorldContext)
{
	const int32 Index = GetCurrentLevelIndex(WorldContext);
	if (Index != INDEX_NONE && GetLevels().IsValidIndex(Index + 1))
	{
		OpenLevelByIndex(WorldContext, Index + 1);
	}
	else
	{
		OpenMainMenu(WorldContext);
	}
}

void UNoirProgressSubsystem::RestartCurrentLevel(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return;
	}
	const FString PackageName = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
	UGameplayStatics::OpenLevel(WorldContext, FName(*PackageName));
}

void UNoirProgressSubsystem::OpenMainMenu(const UObject* WorldContext)
{
	const TSoftObjectPtr<UWorld>& Menu = UNoirGameSettings::Get()->MainMenuMap;
	if (Menu.IsNull())
	{
		UE_LOG(LogNoirProgress, Warning, TEXT("No MainMenuMap in Project Settings > Game > Noir Runner; restarting the level instead."));
		RestartCurrentLevel(WorldContext);
		return;
	}
	UGameplayStatics::OpenLevelBySoftObjectPtr(WorldContext, Menu);
}

FName UNoirProgressSubsystem::GetClueId(const UNoirClueData* Clue)
{
	return Clue ? Clue->GetFName() : NAME_None;
}

bool UNoirProgressSubsystem::HasFoundClue(const UNoirClueData* Clue) const
{
	return Clue && SaveData && SaveData->FoundClues.Contains(GetClueId(Clue));
}

int32 UNoirProgressSubsystem::GetFoundClueCount() const
{
	return SaveData ? SaveData->FoundClues.Num() : 0;
}

void UNoirProgressSubsystem::ReportLevelCompleted(const FNoirLevelResult& Result, const TArray<UNoirClueData*>& CluesFound)
{
	if (SaveData)
	{
		SaveData->CompletedLevels.Add(Result.LevelId);
		for (const UNoirClueData* Clue : CluesFound)
		{
			if (Clue)
			{
				SaveData->FoundClues.Add(GetClueId(Clue));
			}
		}
		Save();
	}

	UE_LOG(LogNoirProgress, Log, TEXT("Level %s complete in %s (%d ms), %d enemies, clues %d/%d"),
		*Result.LevelId.ToString(), *NoirRun::FormatTime(Result.TimeSeconds), Result.TimeMilliseconds,
		Result.EnemiesKilled, Result.CluesFound, Result.CluesTotal);

	OnLevelCompletedNative.Broadcast(Result);
	OnLevelCompleted.Broadcast(Result);
}

void UNoirProgressSubsystem::ResetProgress()
{
	SaveData = Cast<UNoirSaveGame>(UGameplayStatics::CreateSaveGameObject(UNoirSaveGame::StaticClass()));
	Save();
}

void UNoirProgressSubsystem::Save()
{
	if (SaveData && !UGameplayStatics::SaveGameToSlot(SaveData, SlotName, 0))
	{
		UE_LOG(LogNoirProgress, Error, TEXT("Could not write save slot %s."), SlotName);
	}
}
