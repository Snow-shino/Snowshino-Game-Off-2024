// Leaderboard widget (level-complete screen, level select).
// Works as-is: CreateWidget(UNoirLeaderboardPanel) builds a default layout in C++ (title, Global /
// Around You / Friends tabs, status line, rows). For a styled version make a WBP child with a
// VerticalBox named "EntryList" (and optionally a TextBlock "StatusText"); the C++ layout is then
// skipped. Override ShowEntries in the WBP for custom rows.
// Presentation only: it reads from UNoirLeaderboardSubsystem and owns no times.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NoirLeaderboardTypes.h"
#include "NoirLeaderboardPanel.generated.h"

class UVerticalBox;
class UTextBlock;

UCLASS(Blueprintable)
class GAMEOFF24_API UNoirLeaderboardPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Level to show. None = the level that is loaded now. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Leaderboard", meta = (ExposeOnSpawn = "true"))
	FName LevelId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Leaderboard", meta = (ExposeOnSpawn = "true"))
	ENoirLeaderboardScope Scope = ENoirLeaderboardScope::Global;

	/** Global: top N. AroundPlayer: N above/below you. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Leaderboard", meta = (ClampMin = "1", ClampMax = "100"))
	int32 Count = 10;

	/** Colour of your own row in the default list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Leaderboard")
	FSlateColor LocalPlayerColor = FSlateColor(FLinearColor(1.f, 0.85f, 0.3f));

	/** Re-read rows (also happens on construct and when your upload finishes). */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard")
	void Refresh();

	/** Switch tab (Global / Around Player / Friends) and refresh. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard")
	void SetScope(ENoirLeaderboardScope NewScope);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Draw the rows. Default: one TextBlock per row in EntryList, plus a status line. */
	UFUNCTION(BlueprintNativeEvent, Category = "Noir|Leaderboard")
	void ShowEntries(const TArray<FNoirLeaderboardEntry>& Entries, bool bOnline);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> EntryList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	/** Only in the C++ default layout. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

private:
	/** Builds the default layout when no WBP layout exists. */
	void BuildDefaultLayout();
	void UpdateTitle();

	UFUNCTION()
	void OnGlobalTab() { SetScope(ENoirLeaderboardScope::Global); }

	UFUNCTION()
	void OnAroundTab() { SetScope(ENoirLeaderboardScope::AroundPlayer); }

	UFUNCTION()
	void OnFriendsTab() { SetScope(ENoirLeaderboardScope::Friends); }

	UFUNCTION()
	void HandleUploadFinished(FName UploadedLevel, bool bSuccess, int32 GlobalRank);

	FName ResolvedLevelId() const;

	/** Ignore replies from older requests after a scope switch. */
	int32 RequestSerial = 0;
};
