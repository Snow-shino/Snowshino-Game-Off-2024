#include "NoirBossBarWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "NoirBoss.h"
#include "NoirGameMode.h"

#define LOCTEXT_NAMESPACE "NoirBossBar"

void UNoirBossBarWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BarColumn"));
	UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column);
	ColumnSlot->SetAnchors(FAnchors(0.5f, 1.f));
	ColumnSlot->SetAlignment(FVector2D(0.5f, 1.f));
	ColumnSlot->SetPosition(FVector2D(0.f, -28.f));
	ColumnSlot->SetAutoSize(true);

	auto Add = [Column](UWidget* Child, float PadBottom)
	{
		UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(Child);
		BoxSlot->SetHorizontalAlignment(HAlign_Center);
		BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, PadBottom));
	};

	TitleText = MakeText(FText::GetEmpty(), 16, FLinearColor(0.65f, 0.65f, 0.65f, 1.f));
	NameText = MakeText(FText::GetEmpty(), 30);
	PhaseText = MakeText(FText::GetEmpty(), 16, FLinearColor(0.8f, 0.8f, 0.8f, 1.f));
	ShieldText = MakeText(FText::GetEmpty(), 18, ShieldColor);

	// Bar: a dark frame holding one segment per hit.
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("BarSize"));
	BarSize->SetWidthOverride(BarWidth);
	BarSize->SetHeightOverride(BarHeight);
	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BarFrame"));
	Frame->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Frame->SetPadding(FMargin(3.f));
	Segments = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Segments"));
	Frame->SetContent(Segments);
	BarSize->SetContent(Frame);

	Add(TitleText, 0.f);
	Add(NameText, 6.f);
	Add(BarSize, 6.f);
	Add(PhaseText, 2.f);
	Add(ShieldText, 0.f);
}

void UNoirBossBarWidget::SetBoss(ANoirBoss* InBoss)
{
	Boss = InBoss;
	ShownHits = -1;
	FadeLeft = -1.f;
	SetRenderOpacity(1.f);
	SetVisibility(ESlateVisibility::HitTestInvisible); // never takes the mouse
	if (!InBoss || !InBoss->BossData)
	{
		return;
	}
	if (TitleText)
	{
		TitleText->SetText(InBoss->BossData->Title);
		TitleText->SetVisibility(InBoss->BossData->Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (NameText)
	{
		NameText->SetText(InBoss->BossData->BossName);
	}
	RebuildSegments(InBoss->GetHitsTotal());
}

void UNoirBossBarWidget::RebuildSegments(int32 Total)
{
	SegmentBorders.Reset();
	if (!Segments)
	{
		return;
	}
	Segments->ClearChildren();
	for (int32 i = 0; i < Total; ++i)
	{
		UBorder* Segment = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Segment->SetBrushColor(FullColor);
		UHorizontalBoxSlot* SegSlot = Segments->AddChildToHorizontalBox(Segment);
		SegSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SegSlot->SetPadding(FMargin(i == 0 ? 0.f : 2.f, 0.f, 0.f, 0.f));
		SegSlot->SetVerticalAlignment(VAlign_Fill);
		SegmentBorders.Add(Segment);
	}
}

void UNoirBossBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ANoirBoss* B = Boss.Get();
	if (!B)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// Out of the way of the pause menu and the complete screen. Opacity, not Collapsed: collapsed widgets stop ticking.
	const ANoirGameMode* GM = GetNoirGameMode();
	const bool bHide = UGameplayStatics::IsGamePaused(this) || (GM && GM->GetPhase() == ENoirRunPhase::Completed);

	const int32 Hits = B->GetHitsLeft();
	if (Hits != ShownHits)
	{
		if (ShownHits > Hits)
		{
			LostIndex = Hits; // the segment just lost (bar empties right to left)
			LostFlashLeft = LostFlashTime;
		}
		ShownHits = Hits;
	}
	if (LostFlashLeft > 0.f)
	{
		LostFlashLeft -= InDeltaTime;
	}

	const bool bShielded = B->IsShielded();
	for (int32 i = 0; i < SegmentBorders.Num(); ++i)
	{
		FLinearColor Color = i < ShownHits ? (bShielded ? ShieldColor : FullColor) : EmptyColor;
		if (i == LostIndex && LostFlashLeft > 0.f)
		{
			Color = FLinearColor::White;
		}
		SegmentBorders[i]->SetBrushColor(Color);
	}

	if (PhaseText)
	{
		PhaseText->SetText(B->GetPhaseName());
	}
	if (ShieldText)
	{
		if (bShielded)
		{
			ShieldText->SetText(FText::Format(LOCTEXT("Shield", "SHIELDED  -  {0} left standing"), FText::AsNumber(B->GetMinionsAlive())));
			ShieldText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			ShieldText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	float Opacity = 1.f;
	if (B->IsDefeated())
	{
		if (FadeLeft < 0.f)
		{
			FadeLeft = FadeOutTime;
		}
		FadeLeft -= InDeltaTime;
		Opacity = FMath::Clamp(FadeLeft / FMath::Max(0.01f, FadeOutTime), 0.f, 1.f);
	}
	SetRenderOpacity(bHide ? 0.f : Opacity);
}

#undef LOCTEXT_NAMESPACE
