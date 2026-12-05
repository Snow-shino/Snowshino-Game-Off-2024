#include "NoirLeaderboardQueryAction.h"

#include "Engine/GameInstance.h"
#include "NoirLeaderboardSubsystem.h"

UNoirLeaderboardQueryAction* UNoirLeaderboardQueryAction::QueryNoirLeaderboard(const UObject* WorldContextObject, FName LevelId,
	ENoirLeaderboardScope Scope, int32 Count)
{
	UNoirLeaderboardQueryAction* Action = NewObject<UNoirLeaderboardQueryAction>();
	Action->WorldContext = WorldContextObject;
	Action->LevelId = LevelId;
	Action->Scope = Scope;
	Action->Count = Count;
	if (const UObject* Context = WorldContextObject)
	{
		if (UWorld* World = Context->GetWorld())
		{
			Action->RegisterWithGameInstance(World->GetGameInstance());
		}
	}
	return Action;
}

void UNoirLeaderboardQueryAction::Activate()
{
	UNoirLeaderboardSubsystem* Leaderboard = UNoirLeaderboardSubsystem::Get(WorldContext.Get());
	if (!Leaderboard)
	{
		OnLoaded.Broadcast({}, false);
		SetReadyToDestroy();
		return;
	}

	TWeakObjectPtr<UNoirLeaderboardQueryAction> WeakThis(this);
	Leaderboard->QueryLeaderboard(LevelId, Scope, Count, FNoirLeaderboardQueryDone::CreateLambda(
		[WeakThis](const TArray<FNoirLeaderboardEntry>& Entries, bool bOnline)
		{
			if (UNoirLeaderboardQueryAction* This = WeakThis.Get())
			{
				This->OnLoaded.Broadcast(Entries, bOnline);
				This->SetReadyToDestroy();
			}
		}));
}
