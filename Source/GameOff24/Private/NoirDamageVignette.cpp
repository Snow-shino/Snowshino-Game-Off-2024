#include "NoirDamageVignette.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Engine/Texture2D.h"
#include "NoirCharacter.h"
#include "NoirHealthComponent.h"
#include "Rendering/DrawElements.h"
#include "TextureResource.h"

namespace NoirVignette
{
	constexpr int32 TexW = 256;
	constexpr int32 TexH = 640;

	// Hand-inked wobble: a few sines at odd frequencies, different per band.
	static float Wobble(float V, float Seed, float Amp)
	{
		return Amp * (0.55f * FMath::Sin(V * 19.f + Seed * 1.7f)
			+ 0.30f * FMath::Sin(V * 47.f + Seed * 3.1f)
			+ 0.08f * FMath::Sin(V * 113.f + Seed * 5.3f));
	}
}

void UNoirDamageVignetteWidget::PaintInk(TArray<FColor>& Pixels, int32 Width, int32 Height, uint32 Seed)
{
	using namespace NoirVignette;
	Pixels.SetNumZeroed(Width * Height);
	const float S = static_cast<float>(Seed % 97);

	// Toon bands from the screen edge inward. Colours are kept bright and flat (the B&W pass doesn't touch UMG).
	const FColor Outer(110, 0, 6, 245);   // dried-blood edge
	const FColor Middle(200, 8, 16, 215); // main red
	const FColor Inner(255, 40, 40, 150); // hot inner rim
	const FColor InkLine(10, 0, 0, 235);  // black ink stroke on the inner edge

	const float DotCell = 14.f; // halftone grid in texture pixels

	for (int32 Y = 0; Y < Height; ++Y)
	{
		const float V = (static_cast<float>(Y) + 0.5f) / Height;
		const float C = 2.f * V - 1.f;
		// Depth of the ink at this height (fraction of the texture width): thin mid-screen, reaching in at the corners.
		const float Depth = 0.30f + 0.55f * FMath::Pow(FMath::Abs(C), 4.f);

		const float EdgeOuter = Depth * 0.40f + Wobble(V, S + 1.f, 0.035f);
		const float EdgeMiddle = Depth * 0.72f + Wobble(V, S + 2.f, 0.045f);
		const float EdgeInner = Depth + Wobble(V, S + 3.f, 0.055f);
		const float LineWidth = 0.018f + 0.008f * FMath::Sin(V * 31.f + S); // brush pressure

		for (int32 X = 0; X < Width; ++X)
		{
			const float U = (static_cast<float>(X) + 0.5f) / Width;
			FColor Out(0, 0, 0, 0);
			if (U < EdgeOuter)
			{
				Out = Outer;
			}
			else if (U < EdgeMiddle)
			{
				Out = Middle;
			}
			else if (U < EdgeInner - LineWidth)
			{
				Out = Inner;
			}
			else if (U < EdgeInner)
			{
				Out = InkLine;
			}
			else
			{
				// Halftone fringe: dots shrink with distance past the ink line.
				const float Past = (U - EdgeInner) / 0.16f;
				if (Past < 1.f)
				{
					const float Row = FMath::FloorToFloat(Y / DotCell);
					const float OffsetX = FMath::Fmod(Row, 2.f) * DotCell * 0.5f; // staggered grid
					const float CX = (FMath::FloorToFloat((X + OffsetX) / DotCell) + 0.5f) * DotCell - OffsetX;
					const float CY = (Row + 0.5f) * DotCell;
					const float Radius = DotCell * 0.5f * (1.f - Past) * 0.95f;
					if (FMath::Square(X - CX) + FMath::Square(Y - CY) < Radius * Radius)
					{
						Out = Middle;
						Out.A = 200;
					}
				}
			}
			Pixels[Y * Width + X] = Out;
		}
	}
}

UTexture2D* UNoirDamageVignetteWidget::MakeInkTexture(bool bMirror, uint32 Seed)
{
	using namespace NoirVignette;
	TArray<FColor> Pixels;
	PaintInk(Pixels, TexW, TexH, Seed);

	UTexture2D* Tex = UTexture2D::CreateTransient(TexW, TexH, PF_B8G8R8A8);
	if (!Tex || !Tex->GetPlatformData() || Tex->GetPlatformData()->Mips.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("NoirDamageVignette: could not create the ink texture"));
		return nullptr;
	}
	Tex->SRGB = true;
	Tex->Filter = TF_Bilinear;
	Tex->AddressX = TA_Clamp;
	Tex->AddressY = TA_Clamp;

	FTexture2DMipMap& Mip = Tex->GetPlatformData()->Mips[0];
	FColor* Dest = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
	for (int32 Y = 0; Y < TexH; ++Y)
	{
		for (int32 X = 0; X < TexW; ++X)
		{
			Dest[Y * TexW + X] = Pixels[Y * TexW + (bMirror ? TexW - 1 - X : X)];
		}
	}
	Mip.BulkData.Unlock();
	Tex->UpdateResource();
	return Tex;
}

void UNoirDamageVignetteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	// Empty root so the widget always has a full-screen geometry to paint into.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	}

	// Different seeds so the two sides don't look mirrored copies.
	LeftTexture = MakeInkTexture(false, 7);
	RightTexture = MakeInkTexture(true, 31);
	LeftBrush.SetResourceObject(LeftTexture);
	LeftBrush.ImageSize = FVector2D(NoirVignette::TexW, NoirVignette::TexH);
	LeftBrush.DrawAs = ESlateBrushDrawType::Image;
	RightBrush = LeftBrush;
	RightBrush.SetResourceObject(RightTexture);
}

void UNoirDamageVignetteWidget::BindToPawn()
{
	ANoirCharacter* Character = Cast<ANoirCharacter>(GetOwningPlayerPawn());
	if (Character == BoundCharacter.Get())
	{
		return;
	}
	if (ANoirCharacter* Old = BoundCharacter.Get())
	{
		if (Old->Health)
		{
			Old->Health->OnHealthChanged.RemoveDynamic(this, &UNoirDamageVignetteWidget::HandleHealthChanged);
		}
	}
	BoundCharacter = Character;
	Flash = 0.f;
	Wounded = 0.f;
	bLastHit = false;
	bDead = false;
	if (Character && Character->Health)
	{
		Character->Health->OnHealthChanged.AddDynamic(this, &UNoirDamageVignetteWidget::HandleHealthChanged);
	}
}

void UNoirDamageVignetteWidget::HandleHealthChanged(float NewHealth, float Delta)
{
	const UNoirHealthComponent* Health = BoundCharacter.IsValid() ? BoundCharacter->Health.Get() : nullptr;
	const float Max = Health ? FMath::Max(1.f, Health->GetMaxHealth()) : 1.f;
	bDead = NewHealth <= 0.f;
	bLastHit = !bDead && NewHealth <= 1.f && Max > 1.f;
	// 0 at full health, 1 with one hit left.
	Wounded = Max > 1.f ? FMath::Clamp((Max - NewHealth) / (Max - 1.f), 0.f, 1.f) : 0.f;
	if (Delta < 0.f)
	{
		PlayHit();
	}
}

void UNoirDamageVignetteWidget::PlayHit()
{
	Flash = 1.f;
}

void UNoirDamageVignetteWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	BindToPawn();
	Clock += InDeltaTime;
	if (!bDead)
	{
		Flash = FMath::Max(0.f, Flash - InDeltaTime / FMath::Max(0.05f, HitFlashTime));
	}

	// Hit throb: fast pulses that fade with the flash.
	const float HitWave = 0.5f + 0.5f * FMath::Cos(Clock * HitPulseRate * UE_TWO_PI);
	const float HitPart = Flash * (0.6f + 0.4f * HitWave);

	// Lasting ink as hits run out; a lub-dub heartbeat on the last one.
	float Beat = 0.f;
	if (bLastHit)
	{
		const float Phase = FMath::Fmod(Clock * LastHitHeartRate, 1.f);
		Beat = FMath::Max(FMath::Exp(-FMath::Square((Phase - 0.08f) / 0.06f)), 0.7f * FMath::Exp(-FMath::Square((Phase - 0.30f) / 0.06f)));
	}
	const float WoundPart = WoundedOpacity * Wounded * (bLastHit ? 0.55f + 0.45f * Beat : 0.7f);

	CurrentOpacity = bDead ? 1.f : FMath::Clamp(FMath::Max(HitPart, WoundPart), 0.f, 1.f);
	CurrentWidthScale = 1.f + ThrobScale * FMath::Max(Flash * HitWave, Beat);
}

int32 UNoirDamageVignetteWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (CurrentOpacity <= 0.001f || !LeftTexture || !RightTexture)
	{
		return LayerId;
	}

	const FVector2D Screen = AllottedGeometry.GetLocalSize();
	const float W = Screen.X * SideWidth * CurrentWidthScale;
	const FVector2D Size(W, Screen.Y);
	FLinearColor Color = Tint;
	Color.A *= CurrentOpacity;

	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
		AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2D(0.0, 0.0))),
		&LeftBrush, ESlateDrawEffect::None, Color);
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
		AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2D(Screen.X - W, 0.0))),
		&RightBrush, ESlateDrawEffect::None, Color);
	return LayerId + 1;
}
