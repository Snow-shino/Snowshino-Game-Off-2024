#include "NoirMenuWidgets.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NoirGameSettings.h"
#include "NoirPlaySettings.h"
#include "Components/ScaleBox.h"
#include "NoirProgressSubsystem.h"

#define LOCTEXT_NAMESPACE "NoirMenu"

DEFINE_LOG_CATEGORY_STATIC(LogNoirMenu, Log, All);

namespace NoirMenu
{
	// Palette: black, white, one red (the splatter's).
	const FLinearColor Black(0.f, 0.f, 0.f, 1.f);
	const FLinearColor White(1.f, 1.f, 1.f, 1.f);
	const FLinearColor Grey(0.42f, 0.42f, 0.42f, 1.f);
	const FLinearColor DarkGrey(0.12f, 0.12f, 0.12f, 1.f);
	const FLinearColor Red = FLinearColor::FromSRGBColor(FColor(0xC8, 0x10, 0x1E));

	float EaseOutCubic(float X) { X = FMath::Clamp(X, 0.f, 1.f); return 1.f - FMath::Pow(1.f - X, 3.f); }
	float EaseInOutCubic(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X < 0.5f ? 4.f * X * X * X : 1.f - FMath::Pow(-2.f * X + 2.f, 3.f) / 2.f;
	}

	/** Flat text, no shadow, Roboto typeface + letter spacing (1/1000 em). */
	UTextBlock* Text(UWidgetTree* Tree, const FText& InText, int32 Size, FName Typeface, int32 Spacing, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(InText);
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Font.TypefaceFontName = Typeface;
		Font.LetterSpacing = Spacing;
		Block->SetFont(Font);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetShadowColorAndOpacity(FLinearColor::Transparent);
		return Block;
	}

	UBorder* Solid(UWidgetTree* Tree, const FLinearColor& Color)
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrushColor(Color);
		Border->SetPadding(FMargin(0.f));
		return Border;
	}

	/** A fixed-size solid bar (accent lines, rules). */
	USizeBox* Bar(UWidgetTree* Tree, const FVector2D& Size, const FLinearColor& Color)
	{
		USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Size.X > 0.f) Box->SetWidthOverride(Size.X);
		Box->SetHeightOverride(Size.Y);
		Box->AddChild(Solid(Tree, Color));
		return Box;
	}

	UVerticalBoxSlot* AddRow(UVerticalBox* Column, UWidget* Child, float PadBottom, EHorizontalAlignment Align = HAlign_Left)
	{
		UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(Child);
		BoxSlot->SetHorizontalAlignment(Align);
		BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, PadBottom));
		return BoxSlot;
	}

	UTexture2D* LoadSplatter()
	{
		const TSoftObjectPtr<UTexture2D>& Soft = UNoirGameSettings::Get()->MenuHoverSplatter;
		if (Soft.IsNull())
		{
			return nullptr;
		}
		UTexture2D* Texture = Soft.LoadSynchronous();
		if (!Texture)
		{
			UE_LOG(LogNoirMenu, Warning, TEXT("Menu Hover Splatter '%s' did not load; buttons use a plain red block."), *Soft.ToString());
		}
		return Texture;
	}
}

using namespace NoirMenu;

// ---------- UNoirMenuButton ----------

bool UNoirMenuButton::bKeyboardNavigation = false;

void UNoirMenuButton::BuildDefaultLayout()
{
	USizeBox* Root = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	SizeRoot = Root;

	UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Stack"));
	Stack->SetClipping(EWidgetClipping::ClipToBounds);
	Root->AddChild(Stack);

	auto AddLayer = [Stack](UWidget* Child, EHorizontalAlignment H = HAlign_Fill)
	{
		UOverlaySlot* LayerSlot = Stack->AddChildToOverlay(Child);
		LayerSlot->SetHorizontalAlignment(H);
		LayerSlot->SetVerticalAlignment(VAlign_Fill);
		return LayerSlot;
	};

	// 1. White fill, wiping in just ahead of the splatter.
	FillClip = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("FillClip"));
	FillClip->SetClipping(EWidgetClipping::ClipToBounds);
	FillClip->SetWidthOverride(0.f);
	Fill = Solid(WidgetTree, White);
	FillClip->AddChild(Fill);
	AddLayer(FillClip, HAlign_Left);

	// 2. Splatter, drawn at full button size inside a clip whose width animates.
	SplatterClip = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SplatterClip"));
	SplatterClip->SetClipping(EWidgetClipping::ClipToBounds);
	SplatterClip->SetWidthOverride(0.f);
	UCanvasPanel* SplatterCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SplatterCanvas"));
	SplatterClip->AddChild(SplatterCanvas);
	SplatterImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("SplatterImage"));
	UTexture2D* Splatter = SplatterOverride ? SplatterOverride.Get() : LoadSplatter();
	if (Splatter)
	{
		SplatterImage->SetBrushFromTexture(Splatter, false);
	}
	else
	{
		SplatterImage->SetColorAndOpacity(Red);
	}
	bHasSplatterTexture = Splatter != nullptr;
	SplatterCanvas->AddChildToCanvas(SplatterImage)->SetPosition(FVector2D::ZeroVector);
	AddLayer(SplatterClip, HAlign_Left);

	// 3. Index, label, detail, arrow.
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	AddLayer(Row)->SetPadding(FMargin(20.f, 0.f, 20.f, 0.f));
	auto AddCell = [Row](UWidget* Child, bool bFill, const FMargin& Pad)
	{
		UHorizontalBoxSlot* Cell = Row->AddChildToHorizontalBox(Child);
		Cell->SetVerticalAlignment(VAlign_Center);
		Cell->SetPadding(Pad);
		Cell->SetSize(FSlateChildSize(bFill ? ESlateSizeRule::Fill : ESlateSizeRule::Automatic));
	};
	const int32 LabelSize = FMath::RoundToInt(FMath::Clamp(ButtonSize.Y * 0.32f, 14.f, 22.f));
	IndexText = Text(WidgetTree, FText::GetEmpty(), FMath::Max(10, LabelSize - 9), TEXT("Regular"), 200, Grey);
	LabelText = Text(WidgetTree, FText::GetEmpty(), LabelSize, TEXT("Bold"), 250, White);
	DetailText = Text(WidgetTree, FText::GetEmpty(), FMath::Max(10, LabelSize - 9), TEXT("Regular"), 300, Grey);
	ArrowText = Text(WidgetTree, FText::FromString(TEXT("→")), LabelSize, TEXT("Bold"), 0, Black);
	AddCell(IndexText, false, FMargin(0.f, 0.f, 16.f, 0.f));
	AddCell(LabelText, true, FMargin(0.f));
	AddCell(DetailText, false, FMargin(12.f, 0.f, 0.f, 0.f));
	AddCell(ArrowText, false, FMargin(12.f, 0.f, 0.f, 0.f));

	// 4. Thin outline on top, so the line stays crisp over the red.
	UImage* Outline = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Outline"));
	FSlateBrush OutlineBrush;
	OutlineBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	OutlineBrush.TintColor = FSlateColor(FLinearColor::Transparent);
	OutlineBrush.OutlineSettings.CornerRadii = FVector4(0.f, 0.f, 0.f, 0.f);
	OutlineBrush.OutlineSettings.Color = FSlateColor(White);
	OutlineBrush.OutlineSettings.Width = 1.f;
	OutlineBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Outline->SetBrush(OutlineBrush);
	Outline->SetVisibility(ESlateVisibility::HitTestInvisible);
	OutlineImage = Outline;
	AddLayer(Outline);

	// 5. Invisible hit area.
	HitButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("HitButton"));
	FSlateBrush NoBrush;
	NoBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	FButtonStyle Style;
	Style.SetNormal(NoBrush).SetHovered(NoBrush).SetPressed(NoBrush).SetDisabled(NoBrush);
	Style.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
	HitButton->SetStyle(Style);
	AddLayer(HitButton);

	SetButtonSize(ButtonSize);
}

void UNoirMenuButton::SetButtonSize(FVector2D InSize)
{
	ButtonSize = InSize;
	if (SizeRoot)
	{
		SizeRoot->SetWidthOverride(ButtonSize.X);
		SizeRoot->SetHeightOverride(ButtonSize.Y);
	}
	if (UCanvasPanelSlot* ImageSlot = SplatterImage ? Cast<UCanvasPanelSlot>(SplatterImage->Slot) : nullptr)
	{
		ImageSlot->SetSize(bHasSplatterTexture ? ButtonSize : FVector2D(ButtonSize.X * 0.58f, ButtonSize.Y));
	}
	const int32 LabelSize = FMath::RoundToInt(FMath::Clamp(ButtonSize.Y * 0.32f, 13.f, 20.f));
	auto Resize = [](UTextBlock* Block, int32 Size)
	{
		if (Block)
		{
			FSlateFontInfo Font = Block->GetFont();
			Font.Size = Size;
			Block->SetFont(Font);
		}
	};
	Resize(LabelText, LabelSize);
	Resize(ArrowText, LabelSize);
	Resize(IndexText, FMath::Max(10, LabelSize - 8));
	Resize(DetailText, FMath::Max(10, LabelSize - 9));
	ApplyReveal();
}

void UNoirMenuButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (HitButton)
	{
		HitButton->OnClicked.AddUniqueDynamic(this, &UNoirMenuButton::HandleClicked);
		HitButton->OnHovered.AddUniqueDynamic(this, &UNoirMenuButton::HandleHovered);
	}
}

void UNoirMenuButton::SetLabel(const FText& InLabel) { if (LabelText) LabelText->SetText(InLabel); }
void UNoirMenuButton::SetIndexLabel(const FText& InIndex) { if (IndexText) IndexText->SetText(InIndex); }
void UNoirMenuButton::SetDetail(const FText& InDetail) { if (DetailText) DetailText->SetText(InDetail); }

void UNoirMenuButton::SetLocked(bool bInLocked)
{
	bLocked = bInLocked;
	if (HitButton)
	{
		HitButton->SetIsEnabled(!bLocked);
	}
	ApplyReveal();
}

bool UNoirMenuButton::IsLit() const
{
	if (bLocked)
	{
		return false;
	}
	if (bForceHover)
	{
		return true;
	}
	return HitButton && (HitButton->IsHovered() || (bKeyboardNavigation && HitButton->HasKeyboardFocus()));
}

FText UNoirMenuButton::GetLabel() const
{
	return LabelText ? LabelText->GetText() : FText::GetEmpty();
}

void UNoirMenuButton::HandleClicked()
{
	Reveal = 1.f;
	ApplyReveal();
	OnClicked.Broadcast();
}

void UNoirMenuButton::HandleHovered()
{
	// Mouse over a button moves keyboard focus there, so arrows continue from what the mouse picked.
	if (HitButton && !HitButton->HasKeyboardFocus())
	{
		HitButton->SetKeyboardFocus();
	}
}

void UNoirMenuButton::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const float Old = Reveal;
	Reveal = IsLit()
		? FMath::Min(1.f, Reveal + InDeltaTime / FMath::Max(RevealTime, 0.01f))
		: FMath::Max(0.f, Reveal - InDeltaTime / FMath::Max(HideTime, 0.01f));
	const bool bPressed = HitButton && HitButton->IsPressed();
	if (Reveal != Old || bPressed != bWasPressed)
	{
		bWasPressed = bPressed;
		ApplyReveal();
	}
}

void UNoirMenuButton::ApplyReveal()
{
	const float E = EaseOutCubic(Reveal);
	const float FillE = EaseOutCubic(FMath::Min(1.f, Reveal * 1.35f));
	if (FillClip) FillClip->SetWidthOverride(ButtonSize.X * FillE);
	if (SplatterClip) SplatterClip->SetWidthOverride(ButtonSize.X * E);

	const float TextE = FMath::SmoothStep(0.1f, 0.55f, E);
	const FLinearColor LabelIdle = bLocked ? DarkGrey * 2.5f : White;
	if (LabelText)
	{
		LabelText->SetColorAndOpacity(FSlateColor(FMath::Lerp(LabelIdle, Black, TextE)));
		LabelText->SetRenderTranslation(FVector2D(10.f * E, 0.f));
	}
	if (IndexText)
	{
		IndexText->SetColorAndOpacity(FSlateColor(FMath::Lerp(bLocked ? DarkGrey * 2.f : Grey, Black, TextE)));
		IndexText->SetRenderTranslation(FVector2D(6.f * E, 0.f));
	}
	if (DetailText) DetailText->SetColorAndOpacity(FSlateColor(FMath::Lerp(bLocked ? DarkGrey * 2.f : Grey, DarkGrey, TextE)));
	if (ArrowText)
	{
		ArrowText->SetRenderOpacity(E);
		ArrowText->SetRenderTranslation(FVector2D(-12.f * (1.f - E), 0.f));
	}
	if (OutlineImage) OutlineImage->SetRenderOpacity(bLocked ? 0.15f : FMath::Lerp(0.35f, 1.f, E));
	SetRenderScale(FVector2D(bWasPressed ? 0.985f : 1.f));
}

// ---------- Level entry ----------

void UNoirLevelEntryWidget::BuildDefaultLayout()
{
	MenuButton = WidgetTree->ConstructWidget<UNoirMenuButton>(UNoirMenuButton::StaticClass(), TEXT("MenuButton"));
	WidgetTree->RootWidget = MenuButton;
}

void UNoirLevelEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (MenuButton)
	{
		MenuButton->Initialize();
		EntryButton = MenuButton->GetButton();
		NameText = MenuButton->LabelText;
		StatusText = MenuButton->DetailText;
	}
	if (EntryButton) EntryButton->OnClicked.AddUniqueDynamic(this, &UNoirLevelEntryWidget::HandleClicked);
}

void UNoirLevelEntryWidget::SetLevel(int32 InLevelIndex)
{
	LevelIndex = InLevelIndex;
	const UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this);
	if (!Progress || !Progress->GetLevels().IsValidIndex(LevelIndex))
	{
		return;
	}
	const FNoirLevelInfo& Info = Progress->GetLevels()[LevelIndex];
	const bool bUnlocked = Progress->IsLevelUnlocked(LevelIndex);
	FString Number = Info.GetLevelId().ToString();
	Number.RemoveFromStart(TEXT("L_"));
	if (MenuButton)
	{
		MenuButton->SetIndexLabel(FText::FromString(Number));
	}
	if (NameText)
	{
		NameText->SetText(Info.DisplayName.IsEmpty()
			? FText::Format(LOCTEXT("CaseN", "CASE {0}"), FText::FromString(Number))
			: Info.DisplayName.ToUpper());
	}
	if (StatusText)
	{
		StatusText->SetText(!bUnlocked ? LOCTEXT("Locked", "LOCKED")
			: Progress->IsLevelCompleted(Info.GetLevelId()) ? LOCTEXT("Solved", "SOLVED") : LOCTEXT("Open", "OPEN"));
	}
	if (MenuButton)
	{
		MenuButton->SetLocked(!bUnlocked);
	}
	else if (EntryButton)
	{
		EntryButton->SetIsEnabled(bUnlocked);
	}
}

void UNoirLevelEntryWidget::HandleClicked()
{
	UNoirScreenWipeWidget::WipeToLevel(this, LevelIndex);
}

// ---------- Main menu ----------

UNoirMainMenuWidget::UNoirMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	LevelEntryClass = UNoirLevelEntryWidget::StaticClass();
	SetIsFocusable(true);
	TitleFont = TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Game/Mats/font/Noir_medium_Font.Noir_medium_Font")));
}

UNoirMenuButton* UNoirMainMenuWidget::AddMenuButton(UVerticalBox* Column, const FText& Index, const FText& Label, FVector2D Size, float PadBottom)
{
	UNoirMenuButton* Button = CreateWidget<UNoirMenuButton>(this, UNoirMenuButton::StaticClass());
	Button->SetButtonSize(Size);
	Button->SetIndexLabel(Index);
	Button->SetLabel(Label);
	AddRow(Column, Button, PadBottom);
	return Button;
}

void UNoirMainMenuWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();

	UBorder* Background = Solid(WidgetTree, Black);
	UCanvasPanelSlot* BgSlot = Root->AddChildToCanvas(Background);
	BgSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BgSlot->SetOffsets(FMargin(0.f));

	// Footer: a hairline and two small captions.
	UCanvasPanelSlot* RuleSlot = Root->AddChildToCanvas(Solid(WidgetTree, FLinearColor(1.f, 1.f, 1.f, 0.18f)));
	RuleSlot->SetAnchors(FAnchors(0.f, 1.f, 1.f, 1.f));
	RuleSlot->SetOffsets(FMargin(120.f, -72.f, 120.f, 1.f));
	UTextBlock* FooterLeft = Text(WidgetTree, LOCTEXT("FooterLeft", "SNOWSHINO  /  GAME OFF 2024"), 10, TEXT("Regular"), 400, Grey);
	UCanvasPanelSlot* FLSlot = Root->AddChildToCanvas(FooterLeft);
	FLSlot->SetAnchors(FAnchors(0.f, 1.f));
	FLSlot->SetAlignment(FVector2D(0.f, 0.f));
	FLSlot->SetPosition(FVector2D(120.f, -56.f));
	FLSlot->SetAutoSize(true);
	HintText = Text(WidgetTree, FText::GetEmpty(), 10, TEXT("Regular"), 400, Grey);
	UCanvasPanelSlot* FRSlot = Root->AddChildToCanvas(HintText);
	FRSlot->SetAnchors(FAnchors(1.f, 1.f));
	FRSlot->SetAlignment(FVector2D(1.f, 0.f));
	FRSlot->SetPosition(FVector2D(-120.f, -56.f));
	FRSlot->SetAutoSize(true);

	auto AddPanel = [this, Root](const TCHAR* Name)
	{
		UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), Name);
		UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
		PanelSlot->SetAnchors(FAnchors(0.f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.f, 0.5f));
		PanelSlot->SetPosition(FVector2D(120.f, -24.f));
		PanelSlot->SetAutoSize(true);
		return Panel;
	};

	// Main panel.
	UVerticalBox* Main = AddPanel(TEXT("MainPanel"));
	MainPanel = Main;
	AddRow(Main, Text(WidgetTree, LOCTEXT("Kicker", "DETECTIVE  —  DECEASED"), 12, TEXT("Regular"), 600, Grey), 6.f);
	TitleText = Text(WidgetTree, LOCTEXT("Title", "NOIR RUNNER"), 84, TEXT("Bold"), 60, White);
	if (UObject* FontObject = TitleFont.LoadSynchronous())
	{
		FSlateFontInfo Font = TitleText->GetFont();
		Font.FontObject = FontObject;
		Font.TypefaceFontName = NAME_None;
		TitleText->SetFont(Font);
	}
	AddRow(Main, TitleText, 10.f);
	AddRow(Main, Bar(WidgetTree, FVector2D(72.f, 4.f), Red), 48.f);
	const FVector2D MainSize(440.f, 62.f);
	UNoirMenuButton* Play = AddMenuButton(Main, LOCTEXT("01", "01"), LOCTEXT("Play", "PLAY"), MainSize, 12.f);
	ContinueMenuButton = AddMenuButton(Main, LOCTEXT("02", "02"), LOCTEXT("Continue", "CONTINUE"), MainSize, 12.f);
	SettingsMenuButton = AddMenuButton(Main, LOCTEXT("03", "03"), LOCTEXT("Settings", "SETTINGS"), MainSize, 12.f);
	SettingsButton = SettingsMenuButton->GetButton();
	UNoirMenuButton* Quit = AddMenuButton(Main, LOCTEXT("04", "04"), LOCTEXT("Quit", "QUIT"), MainSize, 0.f);
	QuitMenuButton = Quit;
	PlayButton = Play->GetButton();
	ContinueButton = ContinueMenuButton->GetButton();
	QuitButton = Quit->GetButton();

	// Case files panel.
	UVerticalBox* Cases = AddPanel(TEXT("LevelPanel"));
	LevelPanel = Cases;
	UNoirMenuButton* Back = AddMenuButton(Cases, LOCTEXT("Esc", "ESC"), LOCTEXT("Back", "BACK"), FVector2D(200.f, 40.f), 28.f);
	BackButton = Back->GetButton();
	AddRow(Cases, Text(WidgetTree, LOCTEXT("CasesKicker", "SELECT A CASE"), 12, TEXT("Regular"), 600, Grey), 6.f);
	AddRow(Cases, Text(WidgetTree, LOCTEXT("CasesTitle", "CASE FILES"), 56, TEXT("Bold"), 80, White), 10.f);
	AddRow(Cases, Bar(WidgetTree, FVector2D(72.f, 4.f), Red), 32.f);
	UHorizontalBox* Chapters = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("LevelList"));
	// Seven chapters must fit even at the smallest supported window size.
	auto* Fit = WidgetTree->ConstructWidget<UScaleBox>();
	Fit->SetStretch(EStretch::ScaleToFit);
	Fit->SetStretchDirection(EStretchDirection::DownOnly);
	Fit->AddChild(Chapters);
	auto* Bounds = WidgetTree->ConstructWidget<USizeBox>();
	Bounds->SetWidthOverride(1030.f);
	Bounds->SetHeightOverride(345.f);
	Bounds->AddChild(Fit);
	AddRow(Cases, Bounds, 0.f);
	LevelList = Chapters;
}

void UNoirMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (PlayButton) PlayButton->OnClicked.AddUniqueDynamic(this, &UNoirMainMenuWidget::HandlePlay);
	if (LevelSelectButton) LevelSelectButton->OnClicked.AddUniqueDynamic(this, &UNoirMainMenuWidget::HandlePlay);
	if (ContinueButton) ContinueButton->OnClicked.AddUniqueDynamic(this, &UNoirMainMenuWidget::HandleContinue);
	if (QuitButton) QuitButton->OnClicked.AddUniqueDynamic(this, &UNoirMainMenuWidget::HandleQuit);
	if (SettingsButton) SettingsButton->OnClicked.AddUniqueDynamic(this, &UNoirMainMenuWidget::HandleSettings);
	if (BackButton) BackButton->OnClicked.AddUniqueDynamic(this, &UNoirMainMenuWidget::HandleBack);
}

void UNoirMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bLevelSelect = false;
	PanelT = 0.f;
	IntroT = 0.f;

	// Continue only once something is solved; it shows which case is next.
	if (ContinueMenuButton)
	{
		const UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this);
		bool bAnySolved = false;
		if (Progress)
		{
			for (const FNoirLevelInfo& Info : Progress->GetLevels())
			{
				bAnySolved |= Progress->IsLevelCompleted(Info.GetLevelId());
			}
		}
		ContinueMenuButton->SetVisibility(bAnySolved ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (SettingsMenuButton) SettingsMenuButton->SetIndexLabel(bAnySolved ? LOCTEXT("03", "03") : LOCTEXT("02", "02"));
		if (QuitMenuButton)
		{
			QuitMenuButton->SetIndexLabel(bAnySolved ? LOCTEXT("04", "04") : LOCTEXT("03", "03"));
		}
		if (bAnySolved && Progress->GetLevels().IsValidIndex(Progress->GetContinueLevelIndex()))
		{
			FString Number = Progress->GetLevels()[Progress->GetContinueLevelIndex()].GetLevelId().ToString();
			Number.RemoveFromStart(TEXT("L_"));
			ContinueMenuButton->SetDetail(FText::FromString(FString::Printf(TEXT("CASE %s"), *Number)));
		}
	}
	FillLevelList();
	if (FSlateApplication::IsInitialized())
	{
		LastCursor = FSlateApplication::Get().GetCursorPos();
	}
	ApplyPanels();
}

void UNoirMainMenuWidget::FillLevelList()
{
	if (!LevelList)
	{
		return;
	}
	LevelList->ClearChildren();
	Entries.Reset();
	const UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this);
	if (!Progress || !LevelEntryClass)
	{
		return;
	}
	UHorizontalBox* Columns = Cast<UHorizontalBox>(LevelList);
	UVerticalBox* Column = nullptr;
	FText ColumnChapter;
	const TArray<FNoirLevelInfo>& Levels = Progress->GetLevels();
	for (int32 i = 0; i < Levels.Num(); ++i)
	{
		// Keep Intake and the two jam chapters together. The five single-case chapters share the last column.
		const FString Id = Levels[i].GetLevelId().ToString();
		const bool bPurgatory = Id.Len() > 2 && Id.StartsWith(TEXT("L_")) && Id[2] >= '2' && Id[2] <= '9';
		const FText Chapter = bPurgatory ? LOCTEXT("Purgatory", "Purgatory") : Levels[i].Chapter;
		if (Columns && (!Column || !Chapter.EqualTo(ColumnChapter)))
		{
			ColumnChapter = Chapter;
			Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			UHorizontalBoxSlot* ColumnSlot = Columns->AddChildToHorizontalBox(Column);
			ColumnSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
			ColumnSlot->SetVerticalAlignment(VAlign_Top);
			const FText Header = ColumnChapter.IsEmpty() ? LOCTEXT("Cases", "CASES") : ColumnChapter.ToUpper();
			AddRow(Column, Text(WidgetTree, Header, 11, TEXT("Regular"), 500, Grey), 8.f);
			AddRow(Column, Bar(WidgetTree, FVector2D(244.f, 1.f), FLinearColor(1.f, 1.f, 1.f, 0.18f)), 14.f);
		}
		UNoirLevelEntryWidget* Entry = CreateWidget<UNoirLevelEntryWidget>(GetOwningPlayer(), LevelEntryClass);
		if (!Entry)
		{
			continue;
		}
		if (Entry->MenuButton)
		{
			Entry->MenuButton->SetButtonSize(FVector2D(244.f, 46.f));
		}
		Entry->SetLevel(i);
		if (Column)
		{
			AddRow(Column, Entry, 8.f);
		}
		else
		{
			LevelList->AddChild(Entry);
		}
		Entries.Add(Entry);
	}
}

void UNoirMainMenuWidget::ShowLevelSelect()
{
	if (bLevelSelect)
	{
		return;
	}
	bLevelSelect = true;
	FillLevelList();
	if (UNoirMenuButton::bKeyboardNavigation)
	{
		FocusFirstButton();
	}
}

void UNoirMainMenuWidget::ShowMainPanel()
{
	if (!bLevelSelect)
	{
		return;
	}
	bLevelSelect = false;
	if (UNoirMenuButton::bKeyboardNavigation)
	{
		FocusFirstButton();
	}
}

void UNoirMainMenuWidget::HandlePlay() { ShowLevelSelect(); }
void UNoirMainMenuWidget::HandleSettings() { UNoirSettingsWidget::Open(SettingsButton); }
void UNoirMainMenuWidget::HandleBack() { ShowMainPanel(); }

void UNoirMainMenuWidget::HandleContinue()
{
	if (const UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		UNoirScreenWipeWidget::WipeToLevel(this, Progress->GetContinueLevelIndex());
	}
}

void UNoirMainMenuWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

bool UNoirMainMenuWidget::FocusFirstButton()
{
	if (bLevelSelect)
	{
		for (UNoirLevelEntryWidget* Entry : Entries)
		{
			if (Entry && Entry->EntryButton && Entry->EntryButton->GetIsEnabled())
			{
				Entry->EntryButton->SetKeyboardFocus();
				return true;
			}
		}
		return false;
	}
	if (PlayButton)
	{
		PlayButton->SetKeyboardFocus();
		return true;
	}
	return false;
}

FReply UNoirMainMenuWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key.IsGamepadKey())
	{
		UNoirMenuButton::bKeyboardNavigation = true;
		TArray<UButton*> Buttons;
		if (bLevelSelect)
		{
			for (auto* Entry : ObjectPtrDecay(Entries)) Buttons.Add(Entry->EntryButton);
			Buttons.Add(BackButton);
		}
		else
		{
			Buttons.Add(PlayButton);
			if (ContinueMenuButton && ContinueMenuButton->IsVisible()) Buttons.Add(ContinueButton);
			Buttons.Add(SettingsButton);
			Buttons.Add(QuitButton);
		}
		const FReply Reply = Navigate(InKeyEvent, Buttons);
		if (Reply.IsEventHandled()) return Reply;
	}
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right)
	{
		if (bLevelSelect)
		{
			ShowMainPanel();
			return FReply::Handled();
		}
	}
	const bool bNav = Key == EKeys::Up || Key == EKeys::Down || Key == EKeys::Left || Key == EKeys::Right || Key == EKeys::Tab
		|| Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_DPad_Right
		|| Key == EKeys::Gamepad_LeftStick_Up || Key == EKeys::Gamepad_LeftStick_Down;
	if (bNav)
	{
		const bool bWasKeyboard = UNoirMenuButton::bKeyboardNavigation;
		UNoirMenuButton::bKeyboardNavigation = true;
		bool bAnyFocused = PlayButton && PlayButton->HasKeyboardFocus();
		for (UButton* Button : { ContinueButton.Get(), SettingsButton.Get(), QuitButton.Get(), BackButton.Get() })
		{
			bAnyFocused |= Button && Button->HasKeyboardFocus();
		}
		for (const UNoirLevelEntryWidget* Entry : Entries)
		{
			bAnyFocused |= Entry && Entry->EntryButton && Entry->EntryButton->HasKeyboardFocus();
		}
		// First press only lights the current / first button; later presses move as usual.
		if (!bAnyFocused || !bWasKeyboard)
		{
			if (!bAnyFocused)
			{
				FocusFirstButton();
			}
			return FReply::Handled();
		}
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UNoirMainMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (FSlateApplication::IsInitialized())
	{
		const FVector2D CursorPos = FSlateApplication::Get().GetCursorPos();
		if (FVector2D::DistSquared(CursorPos, LastCursor) > 4.f)
		{
			UNoirMenuButton::bKeyboardNavigation = false;
		}
		LastCursor = CursorPos;
	}
	// Slate can return focus to the viewport during startup. Wait until the first
	// layout is ready, then establish the initial controller selection once.
	if (IntroT < 1.f && IntroT + InDeltaTime / 0.6f >= 1.f && !HasAnyUserFocus() && !HasFocusedDescendants())
	{
		SetUserFocus(GetOwningPlayer());
		FocusFirstButton();
	}
	IntroT = FMath::Min(1.f, IntroT + InDeltaTime / 0.6f);
	const float Target = bLevelSelect ? 1.f : 0.f;
	PanelT = FMath::FInterpConstantTo(PanelT, Target, InDeltaTime, 1.f / FMath::Max(PanelSlideTime, 0.01f));
	ApplyPanels();
}

void UNoirMainMenuWidget::ApplyPanels()
{
	const float E = EaseInOutCubic(PanelT);
	const float Intro = EaseOutCubic(IntroT);
	if (MainPanel)
	{
		const float Opacity = (1.f - E) * Intro;
		MainPanel->SetRenderTranslation(FVector2D(-PanelSlideDistance * E - 48.f * (1.f - Intro), 0.f));
		MainPanel->SetRenderOpacity(Opacity);
		MainPanel->SetVisibility(Opacity <= 0.01f ? ESlateVisibility::Collapsed
			: (!bLevelSelect && PanelT <= 0.f) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::HitTestInvisible);
	}
	if (LevelPanel)
	{
		LevelPanel->SetRenderTranslation(FVector2D(PanelSlideDistance * (1.f - E), 0.f));
		LevelPanel->SetRenderOpacity(E);
		LevelPanel->SetVisibility(E <= 0.01f ? ESlateVisibility::Collapsed
			: (bLevelSelect && PanelT >= 1.f) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::HitTestInvisible);
	}
	// Case rows follow the panel with a small stagger when it opens.
	// Every row must reach its rest position when the panel does (PanelT == 1), so the
	// per-row delay is capped to fit the slide time: otherwise late rows stay offset.
	const float Elapsed = PanelT * PanelSlideTime;
	const float RowSpan = PanelSlideTime * 0.7f;
	const float MaxDelay = PanelSlideTime - RowSpan;
	const int32 LastRow = FMath::Max(Entries.Num() - 1, 1);
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		if (!Entries[i])
		{
			continue;
		}
		const float Delay = FMath::Min(0.03f * i, MaxDelay * i / LastRow);
		const float RowT = bLevelSelect ? FMath::Clamp((Elapsed - Delay) / FMath::Max(RowSpan, 0.01f), 0.f, 1.f) : PanelT;
		const float RowE = EaseOutCubic(RowT);
		Entries[i]->SetRenderTranslation(FVector2D(60.f * (1.f - RowE), 0.f));
		Entries[i]->SetRenderOpacity(RowE);
	}
	if (HintText)
	{
		HintText->SetText(bLevelSelect ? LOCTEXT("HintCases", "D-PAD / ARROWS  SELECT     A / ENTER  OPEN     B / ESC  BACK")
			: LOCTEXT("HintMain", "D-PAD / ARROWS  SELECT     A / ENTER  CONFIRM"));
	}
}

// ---------- Screen wipe ----------

bool UNoirScreenWipeWidget::bRevealPending = false;
bool UNoirScreenWipeWidget::bCoverInProgress = false;

void UNoirScreenWipeWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = MakeRootCanvas();
	UHorizontalBox* Strip = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Band"));
	auto AddStripe = [this, Strip](const FLinearColor& Color, float Width)
	{
		UWidget* Stripe = Width > 0.f ? static_cast<UWidget*>(Bar(WidgetTree, FVector2D(Width, 0.f), Color)) : Solid(WidgetTree, Color);
		if (USizeBox* Box = Cast<USizeBox>(Stripe))
		{
			Box->ClearHeightOverride();
		}
		UHorizontalBoxSlot* StripeSlot = Strip->AddChildToHorizontalBox(Stripe);
		StripeSlot->SetSize(FSlateChildSize(Width > 0.f ? ESlateSizeRule::Automatic : ESlateSizeRule::Fill));
		StripeSlot->SetVerticalAlignment(VAlign_Fill);
	};
	AddStripe(Black, 0.f);   // the band
	AddStripe(Red, 10.f);    // then red
	AddStripe(FLinearColor::Transparent, 6.f);
	AddStripe(White, 22.f);  // leading edge
	UCanvasPanelSlot* BandSlot = Root->AddChildToCanvas(Strip);
	BandSlot->SetAnchors(FAnchors(0.f, 0.f));
	// Until the first tick knows the screen size: cover everything when revealing, nothing when covering.
	BandSlot->SetPosition(FVector2D(-200.f, -200.f));
	BandSlot->SetSize(FVector2D(10000.f, 10000.f));
	Band = Strip;
	Strip->SetRenderTransform(FWidgetTransform(FVector2D::ZeroVector, FVector2D(1.f, 1.f), FVector2D(-EdgeLean, 0.f), 0.f));
}

void UNoirScreenWipeWidget::Layout(float Progress, const FVector2D& Size)
{
	if (!Band || Size.X <= 0.f)
	{
		return;
	}
	const float Lean = Size.Y * 1.5f * FMath::Tan(FMath::DegreesToRadians(FMath::Abs(EdgeLean)));
	const float BandWidth = Size.X + Lean * 2.f + 120.f;
	// Progress 0 → 1 covers (leading edge enters at the left, stops past the right); 1 → 2 reveals (band leaves right).
	const float StartRight = -Lean;
	const float CoveredRight = Size.X + Lean + 60.f;
	const float Right = Progress <= 1.f
		? FMath::Lerp(StartRight, CoveredRight, Progress)
		: FMath::Lerp(CoveredRight, CoveredRight + BandWidth + Lean, Progress - 1.f);
	if (UCanvasPanelSlot* BandSlot = Cast<UCanvasPanelSlot>(Band->Slot))
	{
		BandSlot->SetPosition(FVector2D(Right - BandWidth, -Size.Y * 0.25f));
		BandSlot->SetSize(FVector2D(BandWidth, Size.Y * 1.5f));
	}
}

void UNoirScreenWipeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const FVector2D Size = MyGeometry.GetLocalSize();
	if (bRevealing)
	{
		// Hold the cover for two frames so the new level has rendered once.
		if (FramesWaited < 2)
		{
			++FramesWaited;
			Layout(1.f, Size);
			return;
		}
		T = FMath::Min(1.f, T + InDeltaTime / FMath::Max(RevealTime, 0.01f));
		Layout(1.f + EaseInOutCubic(T), Size);
		if (T >= 1.f)
		{
			RemoveFromParent();
		}
		return;
	}
	T = FMath::Min(1.f, T + InDeltaTime / FMath::Max(CoverTime, 0.01f));
	Layout(EaseInOutCubic(T), Size);
	if (T >= 1.f && !bDone)
	{
		// One more frame so the full cover is on screen before the load hitch.
		if (FramesWaited++ < 1)
		{
			return;
		}
		bDone = true;
		if (OnCoveredCallback)
		{
			TFunction<void()> Callback = MoveTemp(OnCoveredCallback);
			Callback();
		}
		bCoverInProgress = false;
		if (!bRevealPending)
		{
			// Nothing loaded (bad level index): uncover this screen again.
			bRevealing = true;
			T = 0.f;
			FramesWaited = 0;
		}
	}
}

UNoirScreenWipeWidget* UNoirScreenWipeWidget::Cover(APlayerController* Controller, TFunction<void()> OnCovered)
{
	UNoirScreenWipeWidget* Wipe = Controller ? CreateWidget<UNoirScreenWipeWidget>(Controller, UNoirScreenWipeWidget::StaticClass()) : nullptr;
	if (!Wipe)
	{
		if (OnCovered) OnCovered();
		return nullptr;
	}
	Wipe->OnCoveredCallback = MoveTemp(OnCovered);
	bCoverInProgress = true;
	if (UCanvasPanelSlot* BandSlot = Wipe->Band ? Cast<UCanvasPanelSlot>(Wipe->Band->Slot) : nullptr)
	{
		BandSlot->SetPosition(FVector2D(-12000.f, -200.f));  // off screen until the first tick
	}
	Wipe->AddToViewport(10000);
	return Wipe;
}

void UNoirScreenWipeWidget::WipeToLevel(const UObject* WorldContext, int32 LevelIndex)
{
	UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(WorldContext);
	if (!Progress || bCoverInProgress)
	{
		return;  // no progress subsystem, or already swiping (double click)
	}
	APlayerController* Controller = nullptr;
	if (const UUserWidget* Widget = Cast<UUserWidget>(WorldContext))
	{
		Controller = Widget->GetOwningPlayer();
	}
	if (!Controller && WorldContext && WorldContext->GetWorld())
	{
		Controller = WorldContext->GetWorld()->GetFirstPlayerController();
	}
	TWeakObjectPtr<APlayerController> WeakController(Controller);
	TWeakObjectPtr<UNoirProgressSubsystem> WeakProgress(Progress);
	Cover(Controller, [WeakController, WeakProgress, LevelIndex]()
	{
		if (WeakProgress.IsValid() && WeakController.IsValid())
		{
			bRevealPending = WeakProgress->OpenLevelByIndex(WeakController.Get(), LevelIndex);
		}
	});
}

void UNoirScreenWipeWidget::PlayRevealIfPending(APlayerController* Controller)
{
	bCoverInProgress = false;  // a new map: any earlier cover is gone
	if (!bRevealPending || !Controller || !Controller->IsLocalController())
	{
		return;
	}
	bRevealPending = false;
	if (UNoirScreenWipeWidget* Wipe = CreateWidget<UNoirScreenWipeWidget>(Controller, UNoirScreenWipeWidget::StaticClass()))
	{
		Wipe->bRevealing = true;
		Wipe->SetVisibility(ESlateVisibility::HitTestInvisible);
		Wipe->AddToViewport(10000);
	}
}

#undef LOCTEXT_NAMESPACE
