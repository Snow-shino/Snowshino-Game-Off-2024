#include "NoirLeaderboardPanel.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "NoirLeaderboardSubsystem.h"

#define LOCTEXT_NAMESPACE "NoirLeaderboardPanel"

void UNoirLeaderboardPanel::NativeConstruct()
{
	Super::NativeConstruct();
	if (UNoirLeaderboardSubsystem* Leaderboard = UNoirLeaderboardSubsystem::Get(this))
	{
		Leaderboard->OnUploadFinished.AddUniqueDynamic(this, &UNoirLeaderboardPanel::HandleUploadFinished);
	}
	Refresh();
}

void UNoirLeaderboardPanel::NativeDestruct()
{
	if (UNoirLeaderboardSubsystem* Leaderboard = UNoirLeaderboardSubsystem::Get(this))
	{
		Leaderboard->OnUploadFinished.RemoveDynamic(this, &UNoirLeaderboardPanel::HandleUploadFinished);
	}
	Super::NativeDestruct();
}

FName UNoirLeaderboardPanel::ResolvedLevelId() const
{
	return LevelId.IsNone() ? UNoirLeaderboardSubsystem::GetCurrentLevelId(this) : LevelId;
}

void UNoirLeaderboardPanel::SetScope(ENoirLeaderboardScope NewScope)
{
	Scope = NewScope;
	Refresh();
}

void UNoirLeaderboardPanel::Refresh()
{
	UNoirLeaderboardSubsystem* Leaderboard = UNoirLeaderboardSubsystem::Get(this);
	if (!Leaderboard)
	{
		ShowEntries({}, false);
		return;
	}
	if (StatusText)
	{
		StatusText->SetText(LOCTEXT("Loading", "Loading..."));
	}

	const int32 Serial = ++RequestSerial;
	TWeakObjectPtr<UNoirLeaderboardPanel> WeakThis(this);
	Leaderboard->QueryLeaderboard(ResolvedLevelId(), Scope, Count, FNoirLeaderboardQueryDone::CreateLambda(
		[WeakThis, Serial](const TArray<FNoirLeaderboardEntry>& Entries, bool bOnline)
		{
			UNoirLeaderboardPanel* This = WeakThis.Get();
			if (This && Serial == This->RequestSerial)
			{
				This->ShowEntries(Entries, bOnline);
			}
		}));
}

void UNoirLeaderboardPanel::HandleUploadFinished(FName UploadedLevel, bool bSuccess, int32 GlobalRank)
{
	if (bSuccess && UploadedLevel == ResolvedLevelId())
	{
		Refresh();
	}
}

void UNoirLeaderboardPanel::ShowEntries_Implementation(const TArray<FNoirLeaderboardEntry>& Entries, bool bOnline)
{
	if (StatusText)
	{
		FText Status;
		if (!bOnline)
		{
			Status = LOCTEXT("Offline", "Steam offline: showing your best on this PC");
		}
		else if (Entries.IsEmpty())
		{
			Status = Scope == ENoirLeaderboardScope::AroundPlayer
				? LOCTEXT("NoRank", "Finish the level to get a rank")
				: LOCTEXT("NoTimes", "No times yet");
		}
		StatusText->SetText(Status);
	}

	if (!EntryList)
	{
		return;
	}
	EntryList->ClearChildren();
	for (const FNoirLeaderboardEntry& Entry : Entries)
	{
		UTextBlock* Row = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		const FString Rank = Entry.Rank > 0 ? FString::Printf(TEXT("#%d"), Entry.Rank) : FString(TEXT("--"));
		Row->SetText(FText::FromString(FString::Printf(TEXT("%s   %s   %s"),
			*Rank, *Entry.PlayerName, *UNoirLeaderboardLibrary::FormatRunTime(Entry.TimeSeconds))));
		if (Entry.bIsLocalPlayer)
		{
			Row->SetColorAndOpacity(LocalPlayerColor);
		}
		EntryList->AddChildToVerticalBox(Row);
	}
}

#undef LOCTEXT_NAMESPACE
