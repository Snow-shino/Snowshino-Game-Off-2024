#include "NoirCaseComponent.h"

#include "HAL/IConsoleManager.h"
#include "NoirCaseData.h"
#include "NoirEnemy.h"
#include "NoirGameSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirCase, Log, All);

#define LOCTEXT_NAMESPACE "NoirCase"

static TAutoConsoleVariable<FString> CVarForcedCulprit(
	TEXT("noir.Case.Culprit"), TEXT(""),
	TEXT("Debug/tests: suspect id to force as the killer in the next run (empty = the case's own rule)."));

int32 NoirCase::PickHintTrait(const TArray<TArray<FName>>& SuspectTraits, int32 CulpritIndex,
	const TArray<bool>& Cleared, const TArray<FName>& Revealed, FRandomStream& Random, FName& OutTrait)
{
	OutTrait = NAME_None;
	if (!SuspectTraits.IsValidIndex(CulpritIndex))
	{
		return INDEX_NONE;
	}
	int32 BestCount = -1;
	TArray<FName> Best;
	for (const FName& Trait : SuspectTraits[CulpritIndex])
	{
		if (Revealed.Contains(Trait))
		{
			continue;
		}
		int32 Clears = 0;
		for (int32 i = 0; i < SuspectTraits.Num(); ++i)
		{
			if (i != CulpritIndex && !(Cleared.IsValidIndex(i) && Cleared[i]) && !SuspectTraits[i].Contains(Trait))
			{
				++Clears;
			}
		}
		if (Clears > BestCount)
		{
			BestCount = Clears;
			Best.Reset();
		}
		if (Clears == BestCount)
		{
			Best.Add(Trait);
		}
	}
	if (Best.Num() == 0)
	{
		return INDEX_NONE;
	}
	OutTrait = Best[Random.RandHelper(Best.Num())];
	return BestCount;
}

UNoirCaseComponent::UNoirCaseComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNoirCaseComponent::LoadCaseForLevel(FName LevelId)
{
	Case = nullptr;
	for (const TSoftObjectPtr<UNoirCaseData>& Entry : UNoirGameSettings::Get()->Cases)
	{
		UNoirCaseData* Data = Entry.LoadSynchronous();
		if (!Data)
		{
			UE_LOG(LogNoirCase, Error, TEXT("Case %s in Noir Runner settings did not load."), *Entry.ToString());
			continue;
		}
		if (Data->LevelId == LevelId)
		{
			Case = Data;
			break;
		}
	}
	Outcome = Case ? ENoirCaseOutcome::Open : ENoirCaseOutcome::None;
	if (Case)
	{
		UE_LOG(LogNoirCase, Log, TEXT("Case for %s: %s, %d suspects."), *LevelId.ToString(), *Case->GetName(), Case->Suspects.Num());
	}
}

bool UNoirCaseComponent::TryBindSuspect(ANoirEnemy* Enemy)
{
	if (!Case || !Enemy)
	{
		return false;
	}
	const FName ActorName = Enemy->GetFName();
	const int32 Index = Case->Suspects.IndexOfByPredicate([ActorName](const FNoirCaseSuspect& S) { return S.EnemyActorName == ActorName; });
	if (Index == INDEX_NONE || FindBound(Enemy))
	{
		return false;
	}
	const FNoirCaseSuspect& Suspect = Case->Suspects[Index];
	FBoundSuspect& B = Bound.AddDefaulted_GetRef();
	B.SuspectIndex = Index;
	B.Enemy = Enemy;

	TArray<FString> Labels;
	for (const FName& TraitId : Suspect.Traits)
	{
		if (const FNoirCaseTrait* Trait = Case->FindTrait(TraitId))
		{
			Labels.Add(Trait->Label.ToString());
		}
		else
		{
			UE_LOG(LogNoirCase, Error, TEXT("%s: suspect %s has unknown trait %s."), *Case->GetName(), *Suspect.Id.ToString(), *TraitId.ToString());
		}
	}
	Enemy->SetupAsSuspect(Suspect.DisplayName, FText::FromString(FString::Join(Labels, TEXT(" / "))), Suspect.Tint);
	OnCaseChanged.Broadcast();
	return true;
}

void UNoirCaseComponent::BeginCase()
{
	if (!Case)
	{
		return;
	}
	if (Bound.Num() == 0)
	{
		UE_LOG(LogNoirCase, Error, TEXT("%s: no suspect matched a placed enemy (check EnemyActorName); the case is off."), *Case->GetName());
		Outcome = ENoirCaseOutcome::None;
		return;
	}
	if (Bound.Num() < Case->Suspects.Num())
	{
		UE_LOG(LogNoirCase, Warning, TEXT("%s: %d of %d suspects found in the level."), *Case->GetName(), Bound.Num(), Case->Suspects.Num());
	}

	Random.Initialize(FPlatformTime::Cycles());
	FName Want = ForcedCulpritId;
	if (Want.IsNone() && !CVarForcedCulprit.GetValueOnGameThread().IsEmpty())
	{
		Want = FName(*CVarForcedCulprit.GetValueOnGameThread());
	}
	if (Want.IsNone() && !Case->bRandomCulprit)
	{
		Want = Case->FixedCulpritId;
	}
	Culprit = INDEX_NONE;
	if (!Want.IsNone())
	{
		Culprit = Bound.IndexOfByPredicate([this, Want](const FBoundSuspect& B) { return Case->Suspects[B.SuspectIndex].Id == Want; });
		if (Culprit == INDEX_NONE)
		{
			UE_LOG(LogNoirCase, Warning, TEXT("%s: killer %s is not a placed suspect; picking at random."), *Case->GetName(), *Want.ToString());
		}
	}
	if (Culprit == INDEX_NONE)
	{
		Culprit = Random.RandHelper(Bound.Num());
	}
	UE_LOG(LogNoirCase, Log, TEXT("%s: the killer this run is %s."), *Case->GetName(), *Case->Suspects[Bound[Culprit].SuspectIndex].Id.ToString());
	OnCaseChanged.Broadcast();
}

FText UNoirCaseComponent::RevealHint()
{
	if (!HasCase() || !Bound.IsValidIndex(Culprit) || IsResolved())
	{
		return FText::GetEmpty();
	}
	TArray<TArray<FName>> Traits;
	TArray<bool> Cleared;
	for (const FBoundSuspect& B : Bound)
	{
		Traits.Add(Case->Suspects[B.SuspectIndex].Traits);
		Cleared.Add(B.bCleared || B.bDead);
	}
	FName TraitId;
	NoirCase::PickHintTrait(Traits, Culprit, Cleared, RevealedTraits, Random, TraitId);
	const FNoirCaseTrait* Trait = Case->FindTrait(TraitId);
	if (!Trait)
	{
		return LOCTEXT("NothingNew", "Nothing new here. You already know who it is.");
	}
	RevealedTraits.Add(TraitId);
	for (int32 i = 0; i < Bound.Num(); ++i)
	{
		if (i != Culprit && !Bound[i].bCleared && !Traits[i].Contains(TraitId))
		{
			ClearSuspect(Bound[i]);
		}
	}
	ExposeCulpritIfAlone();
	OnCaseChanged.Broadcast();
	return Trait->HintText;
}

void UNoirCaseComponent::ClearSuspect(FBoundSuspect& S)
{
	S.bCleared = true;
	if (ANoirEnemy* E = S.Enemy.Get(); E && !S.bDead)
	{
		E->SetSuspectState(ENoirSuspectState::Cleared);
	}
}

void UNoirCaseComponent::ExposeCulpritIfAlone()
{
	if (bExposed || GetSuspectsLeft() != 1 || !Bound.IsValidIndex(Culprit))
	{
		return;
	}
	bExposed = true;
	if (ANoirEnemy* E = Bound[Culprit].Enemy.Get())
	{
		E->SetSuspectState(ENoirSuspectState::Exposed, Case->bCulpritFightsWhenExposed);
	}
}

FText UNoirCaseComponent::NotifySuspectKilled(ANoirEnemy* Enemy)
{
	FBoundSuspect* S = FindBound(Enemy);
	if (!S || S->bDead)
	{
		return FText::GetEmpty();
	}
	S->bDead = true;
	const FText Name = Case->Suspects[S->SuspectIndex].DisplayName;
	FText Message;
	if (IsResolved())
	{
		// After the case is settled the rest are just damned souls; no further cost.
		Message = FText::GetEmpty();
	}
	else if (Bound.IsValidIndex(Culprit) && S == &Bound[Culprit])
	{
		Outcome = ENoirCaseOutcome::Closed;
		Message = FText::Format(LOCTEXT("Closed", "Case closed. {0} did it."), Name);
	}
	else
	{
		Outcome = ENoirCaseOutcome::Cold;
		CulpritFlees();
		Message = FText::Format(LOCTEXT("Cold", "{0} was innocent. The killer slipped away. The case is cold."), Name);
	}
	OnCaseChanged.Broadcast();
	return Message;
}

void UNoirCaseComponent::CulpritFlees()
{
	if (ANoirEnemy* E = Bound.IsValidIndex(Culprit) ? Bound[Culprit].Enemy.Get() : nullptr)
	{
		E->SetSuspectState(ENoirSuspectState::Fled);
	}
}

int32 UNoirCaseComponent::GetSuspectsLeft() const
{
	int32 Left = 0;
	for (const FBoundSuspect& B : Bound)
	{
		Left += B.bCleared ? 0 : 1;
	}
	return Left;
}

TArray<FText> UNoirCaseComponent::GetRevealedTraitLabels() const
{
	TArray<FText> Out;
	if (Case)
	{
		for (const FName& Id : RevealedTraits)
		{
			if (const FNoirCaseTrait* T = Case->FindTrait(Id))
			{
				Out.Add(T->Label);
			}
		}
	}
	return Out;
}

FText UNoirCaseComponent::GetCulpritName() const
{
	return Case && Bound.IsValidIndex(Culprit) ? Case->Suspects[Bound[Culprit].SuspectIndex].DisplayName : FText::GetEmpty();
}

ANoirEnemy* UNoirCaseComponent::GetCulpritEnemy() const
{
	return Bound.IsValidIndex(Culprit) ? Bound[Culprit].Enemy.Get() : nullptr;
}

float UNoirCaseComponent::GetPenaltySeconds() const
{
	return Case && Outcome == ENoirCaseOutcome::Cold && Case->ColdCasePolicy == ENoirColdCasePolicy::TimePenalty
		? Case->ColdCasePenaltySeconds : 0.f;
}

UNoirCaseComponent::FBoundSuspect* UNoirCaseComponent::FindBound(const ANoirEnemy* Enemy)
{
	return Bound.FindByPredicate([Enemy](const FBoundSuspect& B) { return B.Enemy.Get() == Enemy; });
}

#undef LOCTEXT_NAMESPACE
