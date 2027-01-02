#include "NoirWidgets.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Engine/Texture2D.h"
#include "NoirGameSettings.h"
#include "NoirLeaderboardSubsystem.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NoirCardComponent.h"
#include "NoirCardData.h"
#include "NoirCaseComponent.h"
#include "NoirCaseData.h"
#include "NoirGameMode.h"
#include "NoirPlayerController.h"
#include "NoirPlaySettings.h"
#include "NoirProgressSubsystem.h"

#define LOCTEXT_NAMESPACE "NoirUI"

namespace
{
	const FLinearColor NoirRed(0.85f, 0.08f, 0.08f, 1.f);
	const FLinearColor NoirGrey(0.65f, 0.65f, 0.65f, 1.f);
}

// ---------- UNoirWidget ----------

void UNoirWidget::NativeOnInitialized()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	Super::NativeOnInitialized();
}

ANoirGameMode* UNoirWidget::GetNoirGameMode() const
{
	return ANoirGameMode::Get(this);
}

ANoirPlayerController* UNoirWidget::GetNoirController() const
{
	return Cast<ANoirPlayerController>(GetOwningPlayer());
}

UCanvasPanel* UNoirWidget::MakeRootCanvas()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	return Root;
}

UTextBlock* UNoirWidget::MakeText(const FText& Text, int32 Size, const FLinearColor& Color)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(Text);
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = Size;
	Block->SetFont(Font);
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetShadowOffset(FVector2D(2.f, 2.f));
	Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f));
	Block->SetJustification(ETextJustify::Center);
	return Block;
}

UButton* UNoirWidget::MakeButton(const FText& Label, UPanelWidget* Parent)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor(0.05f, 0.05f, 0.05f, 0.9f));
	Button->AddChild(MakeText(Label, 26));
	if (UVerticalBox* Box = Cast<UVerticalBox>(Parent))
	{
		UVerticalBoxSlot* BoxSlot = Box->AddChildToVerticalBox(Button);
		BoxSlot->SetPadding(FMargin(0.f, 6.f));
		BoxSlot->SetHorizontalAlignment(HAlign_Fill);
	}
	else if (Parent)
	{
		Parent->AddChild(Button);
	}
	return Button;
}

FReply UNoirWidget::Navigate(const FKeyEvent& Event, const TArray<UButton*>& Buttons)
{
	const FKey Key = Event.GetKey();
	const bool Up = Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;
	const bool Down = Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;
	const bool Select = Key == EKeys::Gamepad_FaceButton_Bottom;
	if (!Up && !Down && !Select) return FReply::Unhandled();
	TArray<UButton*> Available;
	int32 Current = INDEX_NONE;
	for (UButton* Button : Buttons)
	{
		if (!Button || !Button->GetIsEnabled() || !Button->IsVisible()) continue;
		if (Button->HasKeyboardFocus()) Current = Available.Num();
		Available.Add(Button);
	}
	if (Available.IsEmpty()) return FReply::Unhandled();
	if (Select)
	{
		if (!Event.IsRepeat()) Available[FMath::Max(0, Current)]->OnClicked.Broadcast();
	}
	else
	{
		// The first entry is selected even if Slate is still focusing the parent widget.
		const int32 Target = (FMath::Max(0, Current) + (Up ? -1 : 1) + Available.Num()) % Available.Num();
		Available[Target]->SetKeyboardFocus();
	}
	return FReply::Handled();
}

UVerticalBox* UNoirWidget::MakeCentredColumn(UCanvasPanel* Root, float DimAlpha)
{
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Dim"));
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, DimAlpha));
	UCanvasPanelSlot* DimSlot = Root->AddChildToCanvas(Dim);
	DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	DimSlot->SetOffsets(FMargin(0.f));

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column);
	ColumnSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	ColumnSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ColumnSlot->SetAutoSize(true);
	return Column;
}

void UNoirWidget::AddAnchored(UCanvasPanel* Root, UWidget* Child, const FVector2D& Anchor, const FVector2D& Offset)
{
	UCanvasPanelSlot* ChildSlot = Root->AddChildToCanvas(Child);
	ChildSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
	ChildSlot->SetAlignment(Anchor);
	ChildSlot->SetPosition(Offset);
	ChildSlot->SetAutoSize(true);
}

static void AddToColumn(UVerticalBox* Column, UWidget* Child, float PadBottom = 8.f)
{
	UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(Child);
	BoxSlot->SetHorizontalAlignment(HAlign_Center);
	BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, PadBottom));
}

// ---------- HUD ----------

void UNoirHUDWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();
	TimerText = MakeText(FText::FromString(NoirRun::FormatTime(0.0)), 40);
	EnemiesText = MakeText(FText::GetEmpty(), 28, NoirRed);
	CardText = MakeText(FText::GetEmpty(), 26);
	AmmoText = MakeText(FText::GetEmpty(), 34);
	CluesText = MakeText(FText::GetEmpty(), 22, NoirGrey);
	MessageText = MakeText(FText::GetEmpty(), 30);
	MessageText->SetAutoWrapText(true);
	MessageText->SetWrapTextAt(1100.f);
	CrosshairText = MakeText(FText::FromString(TEXT("+")), 28);
	CaseText = MakeText(FText::GetEmpty(), 22, NoirRed);
	CaseText->SetJustification(ETextJustify::Left);
	CluesText->SetJustification(ETextJustify::Left);

	AddAnchored(Root, TimerText, FVector2D(0.5f, 0.f), FVector2D(0.f, 24.f));
	AddAnchored(Root, EnemiesText, FVector2D(1.f, 0.f), FVector2D(-32.f, 24.f));
	AddAnchored(Root, CluesText, FVector2D(0.f, 0.f), FVector2D(32.f, 24.f));
	AddAnchored(Root, CaseText, FVector2D(0.f, 0.f), FVector2D(32.f, 56.f));
	AddAnchored(Root, CardText, FVector2D(1.f, 1.f), FVector2D(-32.f, -80.f));
	AddAnchored(Root, AmmoText, FVector2D(1.f, 1.f), FVector2D(-32.f, -32.f));
	// Under the timer, clear of suspects' labels at eye height.
	AddAnchored(Root, MessageText, FVector2D(0.5f, 0.f), FVector2D(0.f, 84.f));
	AddAnchored(Root, CrosshairText, FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
}

void UNoirHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (ANoirGameMode* GM = GetNoirGameMode())
	{
		GM->OnGameMessage.AddUniqueDynamic(this, &UNoirHUDWidget::HandleGameMessage);
		GM->OnEnemyCountChanged.AddUniqueDynamic(this, &UNoirHUDWidget::HandleEnemyCountChanged);
	}
	if (MessageText)
	{
		MessageText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UNoirHUDWidget::HandleEnemyCountChanged(int32 Remaining, int32 Total)
{
	// A count in an old message ("3 still standing") is stale once someone dies.
	MessageTimeLeft = 0.f;
	if (MessageText)
	{
		MessageText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UNoirHUDWidget::HandleGameMessage(const FText& Message)
{
	ShowMessage(Message);
}

void UNoirHUDWidget::ShowMessage(const FText& Message)
{
	if (MessageText)
	{
		MessageText->SetText(Message);
		MessageText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	// Clue hints are sentences; give longer messages time to be read.
	MessageTimeLeft = FMath::Max(MessageDuration, Message.ToString().Len() / 22.f);
}

void UNoirHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (MessageTimeLeft > 0.f)
	{
		MessageTimeLeft -= InDeltaTime;
		if (MessageTimeLeft <= 0.f && MessageText)
		{
			MessageText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (const ANoirGameMode* GM = GetNoirGameMode())
	{
		if (TimerText)
		{
			TimerText->SetText(FText::FromString(NoirRun::FormatTime(GM->GetRunTime())));
		}
		if (EnemiesText)
		{
			EnemiesText->SetText(GM->GetEnemiesTotal() == 0 ? FText::GetEmpty()
				: GM->IsLevelCleared() ? LOCTEXT("ExitOpen", "EXIT OPEN")
				: FText::Format(LOCTEXT("Enemies", "Enemies {0} / {1}"), FText::AsNumber(GM->GetEnemiesRemaining()), FText::AsNumber(GM->GetEnemiesTotal())));
		}
		if (CluesText)
		{
			CluesText->SetText(GM->GetCluesTotal() == 0 ? FText::GetEmpty()
				: FText::Format(LOCTEXT("Clues", "Clues {0} / {1}"), FText::AsNumber(GM->GetCluesFound()), FText::AsNumber(GM->GetCluesTotal())));
		}
		if (CaseText)
		{
			CaseText->SetText(BuildCaseLine(GM->Case));
		}
	}

	const APawn* Pawn = GetOwningPlayerPawn();
	const UNoirCardComponent* Cards = Pawn ? Pawn->FindComponentByClass<UNoirCardComponent>() : nullptr;
	const UNoirCardData* Card = Cards ? Cards->GetActiveCard() : nullptr;
	const bool bArmed = Card && Card->AmmoPerAttack > 0;
	if (CardText)
	{
		CardText->SetText(bArmed ? Card->CardName : FText::GetEmpty());
	}
	if (AmmoText)
	{
		AmmoText->SetText(bArmed ? FText::AsNumber(Cards->GetActiveAmmo()) : FText::GetEmpty());
		AmmoText->SetColorAndOpacity(FSlateColor(Cards && Cards->IsBurning() ? NoirRed : FLinearColor::White));
	}
}

FText UNoirHUDWidget::BuildCaseLine(const UNoirCaseComponent* Case)
{
	if (!Case || !Case->HasCase())
	{
		return FText::GetEmpty();
	}
	switch (Case->GetOutcome())
	{
	case ENoirCaseOutcome::Closed:
		return LOCTEXT("HudClosed", "CASE CLOSED");
	case ENoirCaseOutcome::Cold:
		return LOCTEXT("HudCold", "CASE COLD");
	case ENoirCaseOutcome::Open:
		break;
	default:
		return FText::GetEmpty();
	}
	if (Case->IsCulpritExposed())
	{
		return FText::Format(LOCTEXT("HudExposed", "THE KILLER: {0}"), Case->GetCulpritName());
	}
	const TArray<FText> Known = Case->GetRevealedTraitLabels();
	if (Known.Num() == 0)
	{
		return FText::Format(LOCTEXT("HudSuspects", "Suspects {0}. Find clues."), FText::AsNumber(Case->GetSuspectsLeft()));
	}
	TArray<FString> Words;
	for (const FText& T : Known)
	{
		Words.Add(T.ToString());
	}
	return FText::Format(LOCTEXT("HudKiller", "Suspects {0}. Killer: {1}"), FText::AsNumber(Case->GetSuspectsLeft()),
		FText::FromString(FString::Join(Words, TEXT(", "))));
}

// ---------- Start prompt ----------

void UNoirStartWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();
	UVerticalBox* Column = MakeCentredColumn(Root, 0.6f);
	LevelNameText = MakeText(FText::GetEmpty(), 48);
	PromptText = MakeText(LOCTEXT("PressAnyKey", "Press any key to start"), 26, NoirGrey);
	CaseText = MakeText(FText::GetEmpty(), 24);
	CaseText->SetAutoWrapText(true);
	CaseText->SetWrapTextAt(900.f);
	AddToColumn(Column, LevelNameText, 16.f);
	AddToColumn(Column, CaseText, 24.f);
	AddToColumn(Column, PromptText);
}

void UNoirStartWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (LevelNameText)
	{
		if (const UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
		{
			LevelNameText->SetText(Progress->GetCurrentLevelName(this));
		}
	}
	if (CaseText)
	{
		const ANoirGameMode* GM = GetNoirGameMode();
		const UNoirCaseData* Data = GM && GM->Case && GM->Case->HasCase() ? GM->Case->GetCase() : nullptr;
		CaseText->SetText(Data ? FText::Format(LOCTEXT("StartCase", "{0}\n{1}\n\nKill the killer. Only the killer."), Data->CaseTitle, Data->Brief)
			: FText::GetEmpty());
		CaseText->SetVisibility(Data ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

// ---------- Level complete ----------

void UNoirLevelCompleteWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();
	auto* Dim = WidgetTree->ConstructWidget<UBorder>();
	Dim->SetBrushColor(FLinearColor(0, 0, 0, 0.85f));
	auto* DimSlot = Root->AddChildToCanvas(Dim);
	DimSlot->SetAnchors(FAnchors(0, 0, 1, 1));
	DimSlot->SetOffsets(FMargin(0));

	auto* Fit = WidgetTree->ConstructWidget<UScaleBox>();
	Fit->SetStretch(EStretch::ScaleToFit);
	auto* FitSlot = Root->AddChildToCanvas(Fit);
	FitSlot->SetAnchors(FAnchors(0.06f, 0.08f, 0.94f, 0.92f));
	FitSlot->SetOffsets(FMargin(0));
	auto* Sheet = WidgetTree->ConstructWidget<USizeBox>();
	Sheet->SetWidthOverride(1040);
	Sheet->SetHeightOverride(480);
	Fit->AddChild(Sheet);
	auto* Page = WidgetTree->ConstructWidget<UCanvasPanel>();
	Sheet->AddChild(Page);

	auto Place = [Page](UWidget* Child, float X, float Y, float W, float H)
	{
		auto* Slot = Page->AddChildToCanvas(Child);
		Slot->SetPosition(FVector2D(X, Y));
		Slot->SetSize(FVector2D(W, H));
	};
	auto Rule = [this, &Place](float X, float Y, float W, float H, FLinearColor Color)
	{
		auto* Bar = WidgetTree->ConstructWidget<UBorder>();
		Bar->SetBrushColor(Color);
		Place(Bar, X, Y, W, H);
	};
	Rule(0, 0, 1040, 480, FLinearColor::Black);
	Rule(0, 0, 1040, 4, FLinearColor::White);
	Rule(0, 0, 190, 4, NoirRed);
	Rule(590, 36, 2, 344, NoirGrey);
	Rule(30, 396, 980, 2, NoirGrey);

	LevelNameText = MakeText(FText::GetEmpty(), 23);
	LevelNameText->SetJustification(ETextJustify::Left);
	Place(LevelNameText, 36, 26, 530, 42);
	auto* Seal = WidgetTree->ConstructWidget<UBorder>();
	const FLinearColor StampInk = FLinearColor::FromSRGBColor(FColor(0xC8, 0x10, 0x1E));
	Seal->SetBrushColor(StampInk);
	Seal->SetPadding(FMargin(5));
	Seal->SetRenderTransformAngle(-6);
	Stamp = Seal;
	auto* Ink = WidgetTree->ConstructWidget<UBorder>();
	Ink->SetBrushColor(FLinearColor::Black);
	Ink->SetPadding(FMargin(3));
	Seal->AddChild(Ink);
	auto* Face = WidgetTree->ConstructWidget<UBorder>();
	Face->SetBrushColor(StampInk);
	Face->SetVerticalAlignment(VAlign_Center);
	Ink->AddChild(Face);
	TitleText = MakeText(FText::GetEmpty(), 44, FLinearColor::Black);
	TitleText->SetShadowColorAndOpacity(FLinearColor::Transparent);
	auto Font = TitleText->GetFont();
	Font.TypefaceFontName = TEXT("Bold");
	Font.LetterSpacing = 50;
	TitleText->SetFont(Font);
	Face->AddChild(TitleText);
	if (auto* Texture = UNoirGameSettings::Get()->MenuHoverSplatter.LoadSynchronous())
	{
		auto* Splash = WidgetTree->ConstructWidget<UImage>();
		Splash->SetBrushFromTexture(Texture, false);
		Splash->SetRenderTransformAngle(-6);
		Place(Splash, 262, 70, 345, 100);
	}
	Place(Seal, 42, 85, 438, 96);
	CulpritText = MakeText(FText::GetEmpty(), 29);
	CulpritText->SetJustification(ETextJustify::Left);
	Place(CulpritText, 36, 207, 528, 46);
	CaseText = MakeText(FText::GetEmpty(), 18, NoirGrey);
	CaseText->SetJustification(ETextJustify::Left);
	CaseText->SetWrapTextAt(520);
	auto* StoryFit = WidgetTree->ConstructWidget<UScaleBox>();
	StoryFit->SetStretch(EStretch::ScaleToFit);
	StoryFit->SetStretchDirection(EStretchDirection::DownOnly);
	auto* StorySlot = CastChecked<UScaleBoxSlot>(StoryFit->AddChild(CaseText));
	StorySlot->SetHorizontalAlignment(HAlign_Left);
	StorySlot->SetVerticalAlignment(VAlign_Top);
	Place(StoryFit, 36, 254, 526, 132);

	TimeText = MakeText(FText::GetEmpty(), 55);
	Place(TimeText, 610, 44, 410, 90);
	RankText = MakeText(FText::GetEmpty(), 52);
	Place(RankText, 610, 126, 410, 80);
	BestText = MakeText(FText::GetEmpty(), 24);
	Place(BestText, 610, 215, 410, 42);
	TargetText = MakeText(FText::GetEmpty(), 18, NoirGrey);
	TargetText->SetWrapTextAt(390);
	Place(TargetText, 610, 267, 410, 44);
	CluesText = MakeText(FText::GetEmpty(), 21);
	Place(CluesText, 610, 324, 410, 44);
	NextButton = MakeButton(LOCTEXT("Next", "Next case"), nullptr);
	RestartButton = MakeButton(LOCTEXT("Retry", "Run it again (R)"), nullptr);
	MenuButton = MakeButton(LOCTEXT("Menu", "Main menu"), nullptr);
	Place(NextButton, 30, 414, 300, 48);
	Place(RestartButton, 370, 414, 300, 48);
	Place(MenuButton, 710, 414, 300, 48);
}

void UNoirLevelCompleteWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds);
	if (Stamp && StampTime < 0.35f)
	{
		StampTime += DeltaSeconds;
		const float Impact = FMath::Clamp(StampTime / 0.19f, 0.f, 1.f);
		const float Rebound = FMath::Clamp((StampTime - 0.19f) / 0.16f, 0.f, 1.f);
		const float Scale = 1.f + 0.65f * FMath::Square(1.f - Impact) - 0.055f * FMath::Sin(PI * Rebound);
		Stamp->SetRenderScale(FVector2D(Scale, Scale));
		Stamp->SetRenderOpacity(Impact);
	}
	for (UButton* Button : { NextButton.Get(), RestartButton.Get(), MenuButton.Get() })
	{
		if (Button)
		{
			Button->SetBackgroundColor(Button->IsHovered() || Button->HasKeyboardFocus()
				? NoirRed : FLinearColor(0.06f, 0.06f, 0.06f));
		}
	}
}

void UNoirLevelCompleteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (NextButton) NextButton->OnClicked.AddUniqueDynamic(this, &UNoirLevelCompleteWidget::HandleNext);
	if (RestartButton) RestartButton->OnClicked.AddUniqueDynamic(this, &UNoirLevelCompleteWidget::HandleRestart);
	if (MenuButton) MenuButton->OnClicked.AddUniqueDynamic(this, &UNoirLevelCompleteWidget::HandleMenu);
}

void UNoirLevelCompleteWidget::SetResult(const FNoirLevelResult& InResult)
{
	Result = InResult;
	StampTime = 0.f;
	if (Stamp) Stamp->SetRenderOpacity(0.f);
	if (LevelNameText) LevelNameText->SetText(Result.LevelName);
	if (TimeText) TimeText->SetText(FText::FromString(NoirRun::FormatTime(Result.TimeSeconds)));
	if (BestText)
	{
		const auto* Board = UNoirLeaderboardSubsystem::Get(this);
		float Best = 0.f;
		const bool bHasBest = Board && Board->GetLocalBestTime(Result.LevelId, Best);
		BestText->SetVisibility(bHasBest ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bHasBest)
		{
			BestText->SetText(FText::Format(LOCTEXT("LocalBest", "BEST   {0}"),
				FText::FromString(NoirRun::FormatTime(Best))));
		}
	}
	if (RankText)
	{
		const FNoirRankResult Rank = UNoirRankLibrary::GetRankForLevel(Result.LevelId, static_cast<float>(Result.TimeSeconds));
		if (TargetText)
		{
			RankText->SetText(Rank.Rank == ENoirRank::None ? FText::GetEmpty()
				: FText::Format(LOCTEXT("RankOnly", "RANK {0}"), UNoirRankLibrary::RankToText(Rank.Rank)));
			TargetText->SetText(Rank.NextRank == ENoirRank::None ? FText::GetEmpty()
				: FText::Format(LOCTEXT("NextTarget", "{0} at {1}"), UNoirRankLibrary::RankToText(Rank.NextRank),
					FText::FromString(NoirRun::FormatTime(Rank.NextRankTime))));
		}
		else RankText->SetText(UNoirRankLibrary::DescribeRank(Rank));
		RankText->SetColorAndOpacity(FSlateColor(UNoirRankLibrary::RankColor(Rank.Rank)));
	}
	if (CluesText)
	{
		CluesText->SetText(Result.CluesTotal == 0 ? FText::GetEmpty()
			: FText::Format(LOCTEXT("CluesResult", "Clues {0} / {1}"), FText::AsNumber(Result.CluesFound), FText::AsNumber(Result.CluesTotal)));
	}
	const ANoirGameMode* GM = GetNoirGameMode();
	const UNoirCaseData* Data = GM && GM->Case ? GM->Case->GetCase() : nullptr;
	if (TitleText)
	{
		TitleText->SetText(Result.CaseOutcome == ENoirCaseOutcome::Cold ? LOCTEXT("TitleCold", "COLD CASE")
			: Result.CaseOutcome == ENoirCaseOutcome::Closed ? LOCTEXT("TitleClosed", "CASE CLOSED")
			: LOCTEXT("RoomClear", "ROOM CLEAR"));
	}
	if (CaseText)
	{
		FText Line;
		if (!CulpritText && Result.CaseOutcome == ENoirCaseOutcome::Closed)
		{
			Line = FText::Format(LOCTEXT("ResultClosed", "{0} did it.\n{1}"), Result.CulpritName, Data ? Data->ClosedLine : FText::GetEmpty());
		}
		else if (!CulpritText && Result.CaseOutcome == ENoirCaseOutcome::Cold)
		{
			Line = FText::Format(LOCTEXT("ResultCold", "It was {0}, and they walked. +{1} s\n{2}"), Result.CulpritName,
				FText::AsNumber(FMath::RoundToInt(Result.PenaltySeconds)), Data ? Data->ColdLine : FText::GetEmpty());
		}
		if (CulpritText)
		{
			const bool bCold = Result.CaseOutcome == ENoirCaseOutcome::Cold;
			CulpritText->SetText(bCold
				? FText::Format(LOCTEXT("Escaped", "{0} escaped   +{1} s"), Result.CulpritName,
					FText::AsNumber(FMath::RoundToInt(Result.PenaltySeconds)))
				: Result.CulpritName);
			Line = Data && Result.CaseOutcome != ENoirCaseOutcome::None
				? (bCold ? Data->ColdLine : Data->ClosedLine) : FText::GetEmpty();
		}
		CaseText->SetText(Line);
		CaseText->SetVisibility(Line.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	OnResultSet(Result);
}

void UNoirLevelCompleteWidget::HandleNext()
{
	if (ANoirPlayerController* PC = GetNoirController()) PC->GoToNextLevel();
}

FReply UNoirLevelCompleteWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	return Navigate(Event, {NextButton, RestartButton, MenuButton});
}

void UNoirLevelCompleteWidget::HandleRestart()
{
	if (ANoirPlayerController* PC = GetNoirController()) PC->RestartRun();
}

void UNoirLevelCompleteWidget::HandleMenu()
{
	if (ANoirPlayerController* PC = GetNoirController()) PC->GoToMainMenu();
}

// ---------- Pause ----------

void UNoirPauseWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();
	UVerticalBox* Column = MakeCentredColumn(Root, 0.6f);
	AddToColumn(Column, MakeText(LOCTEXT("Paused", "PAUSED"), 56), 24.f);
	ResumeButton = MakeButton(LOCTEXT("Resume", "Resume"), Column);
	SettingsButton = MakeButton(LOCTEXT("Settings", "Settings"), Column);
	RestartButton = MakeButton(LOCTEXT("Restart", "Restart level"), Column);
	MenuButton = MakeButton(LOCTEXT("PauseMenu", "Main menu"), Column);
	QuitButton = MakeButton(LOCTEXT("Quit", "Quit to desktop"), Column);
}

void UNoirPauseWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (ResumeButton) ResumeButton->OnClicked.AddUniqueDynamic(this, &UNoirPauseWidget::HandleResume);
	if (SettingsButton) SettingsButton->OnClicked.AddUniqueDynamic(this, &UNoirPauseWidget::HandleSettings);
	if (RestartButton) RestartButton->OnClicked.AddUniqueDynamic(this, &UNoirPauseWidget::HandleRestart);
	if (MenuButton) MenuButton->OnClicked.AddUniqueDynamic(this, &UNoirPauseWidget::HandleMenu);
	if (QuitButton) QuitButton->OnClicked.AddUniqueDynamic(this, &UNoirPauseWidget::HandleQuit);
}

FReply UNoirPauseWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const ANoirPlayerController* PC = GetNoirController();
	if (PC && (PC->PauseKeys.Contains(InKeyEvent.GetKey()) || InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right))
	{
		HandleResume();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UNoirPauseWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	return Navigate(Event, {ResumeButton, SettingsButton, RestartButton, MenuButton, QuitButton});
}

void UNoirPauseWidget::HandleResume()
{
	if (ANoirPlayerController* PC = GetNoirController()) PC->SetMenuPaused(false);
}

void UNoirPauseWidget::HandleSettings()
{
	UNoirSettingsWidget::Open(SettingsButton);
}

void UNoirPauseWidget::HandleRestart()
{
	if (ANoirPlayerController* PC = GetNoirController()) PC->RestartRun();
}

void UNoirPauseWidget::HandleMenu()
{
	if (ANoirPlayerController* PC = GetNoirController()) PC->GoToMainMenu();
}

void UNoirPauseWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

// ---------- Tutorial tip ----------

void UNoirTutorialWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();
	auto* Banner = WidgetTree->ConstructWidget<UBorder>();
	Banner->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.85f));
	Banner->SetPadding(FMargin(18.f, 8.f));
	auto* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Banner->AddChild(Column);
	AddAnchored(Root, Banner, FVector2D(0.5, 1), FVector2D(0, -84));
	TitleText = MakeText(FText::GetEmpty(), 21, NoirRed);
	Column->AddChildToVerticalBox(TitleText);
	BodyText = MakeText(FText::GetEmpty(), 18);
	BodyText->SetWrapTextAt(760.f);
	Column->AddChildToVerticalBox(BodyText);
}

void UNoirTutorialWidget::SetTip(const FText& Title, const FText& Body)
{
	if (ContinueButton) ContinueButton->SetVisibility(ESlateVisibility::Collapsed);
	if (TitleText)
	{
		TitleText->SetText(Title);
		TitleText->SetVisibility(Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (BodyText) BodyText->SetText(Body);
}


#undef LOCTEXT_NAMESPACE
