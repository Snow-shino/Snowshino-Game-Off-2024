#include "NoirLeaderboardPanel.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "NoirLeaderboardSubsystem.h"
#include "NoirRankTypes.h"

#define LOCTEXT_NAMESPACE "NoirLeaderboardPanel"

namespace NoirPanel
{
	static UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Text);
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Block->SetFont(Font);
		return Block;
	}
}

TSharedRef<SWidget> UNoirLeaderboardPanel::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UNoirLeaderboardPanel::BuildDefaultLayout()
{
	using namespace NoirPanel;

	// Full-screen dim, card in the middle.
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Dim->SetHorizontalAlignment(HAlign_Center);
	Dim->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Dim;

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Card->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.92f));
	Card->SetPadding(FMargin(32.f, 24.f));
	Dim->SetContent(Card);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Column);

	TitleText = MakeText(WidgetTree, FText::GetEmpty(), 28);
	Column->AddChildToVerticalBox(TitleText)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Column->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	auto AddTab = [this, Tabs](const FText& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* Text = MakeText(WidgetTree, Label, 16);
		Text->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		Button->AddChild(Text);
		Tabs->AddChildToHorizontalBox(Button)->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		return Button;
	};
	AddTab(LOCTEXT("TabGlobal", "Global"))->OnClicked.AddDynamic(this, &UNoirLeaderboardPanel::OnGlobalTab);
	AddTab(LOCTEXT("TabAround", "Around you"))->OnClicked.AddDynamic(this, &UNoirLeaderboardPanel::OnAroundTab);
	AddTab(LOCTEXT("TabFriends", "Friends"))->OnClicked.AddDynamic(this, &UNoirLeaderboardPanel::OnFriendsTab);

	StatusText = MakeText(WidgetTree, FText::GetEmpty(), 14);
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
	Column->AddChildToVerticalBox(StatusText)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));

	EntryList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChildToVerticalBox(EntryList);
}

void UNoirLeaderboardPanel::UpdateTitle()
{
	if (!TitleText)
	{
		return;
	}
	FText ScopeName;
	switch (Scope)
	{
	case ENoirLeaderboardScope::AroundPlayer: ScopeName = LOCTEXT("ScopeAround", "Around you"); break;
	case ENoirLeaderboardScope::Friends: ScopeName = LOCTEXT("ScopeFriends", "Friends"); break;
	default: ScopeName = LOCTEXT("ScopeGlobal", "Global"); break;
	}
	TitleText->SetText(FText::Format(LOCTEXT("TitleFmt", "{0}  |  {1}"), FText::FromName(ResolvedLevelId()), ScopeName));
}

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
	UpdateTitle();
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
		UTextBlock* Row = NoirPanel::MakeText(WidgetTree, FText::GetEmpty(), 18);
		const FString Rank = Entry.Rank > 0 ? FString::Printf(TEXT("#%d"), Entry.Rank) : FString(TEXT("--"));
		const FString Grade = UNoirRankLibrary::RankToText(UNoirRankLibrary::GetRankForLevel(ResolvedLevelId(), Entry.TimeSeconds).Rank).ToString();
		Row->SetText(FText::FromString(FString::Printf(TEXT("%s   %s   %s   %s"),
			*Rank, *Entry.PlayerName, *UNoirLeaderboardLibrary::FormatRunTime(Entry.TimeSeconds), *Grade)));
		if (Entry.bIsLocalPlayer)
		{
			Row->SetColorAndOpacity(LocalPlayerColor);
		}
		EntryList->AddChildToVerticalBox(Row);
	}
}

#undef LOCTEXT_NAMESPACE
