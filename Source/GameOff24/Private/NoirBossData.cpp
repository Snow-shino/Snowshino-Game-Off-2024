#include "NoirBossData.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "NoirBoss"

int32 UNoirBossData::PhaseIndexFor(const TArray<FNoirBossPhase>& InPhases, int32 HitsLeft, int32 HitsTotal)
{
	if (InPhases.Num() == 0)
	{
		return INDEX_NONE;
	}
	const float Fraction = HitsTotal > 0 ? float(FMath::Max(0, HitsLeft)) / float(HitsTotal) : 0.f;
	int32 Found = 0;
	for (int32 i = 0; i < InPhases.Num(); ++i)
	{
		// Small tolerance so 6/9 counts as "at 0.66".
		if (Fraction <= InPhases[i].StartsAtHealthFraction + 0.01f)
		{
			Found = i;
		}
	}
	return Found;
}

int32 UNoirBossData::GetPhaseIndexForHits(int32 HitsLeft) const
{
	return PhaseIndexFor(Phases, HitsLeft, HitsToKill);
}

#if WITH_EDITOR
EDataValidationResult UNoirBossData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	if (Phases.Num() == 0)
	{
		Context.AddError(LOCTEXT("NoPhases", "A boss needs at least one phase."));
		Result = EDataValidationResult::Invalid;
	}
	for (int32 i = 0; i < Phases.Num(); ++i)
	{
		if (Phases[i].Attacks.Num() == 0)
		{
			Context.AddError(FText::Format(LOCTEXT("NoAttacks", "Phase {0} has no attacks."), FText::AsNumber(i)));
			Result = EDataValidationResult::Invalid;
		}
		if (i > 0 && Phases[i].StartsAtHealthFraction > Phases[i - 1].StartsAtHealthFraction)
		{
			Context.AddError(FText::Format(LOCTEXT("PhaseOrder", "Phase {0} starts above the phase before it; order phases highest first."), FText::AsNumber(i)));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
