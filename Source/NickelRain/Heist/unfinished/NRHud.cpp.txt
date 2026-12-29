#include "Heist/NRHud.h"
#include "Core/NRHeist.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Heist/NRHeistDirector.h"

namespace
{
	const FLinearColor Paper(.86f, .83f, .74f), Amber(1.f, .42f, .08f), Red(1.f, .10f, .12f), Moon(.35f, .50f, .85f), Shade(0.f, 0.f, 0.f, .55f);
	const TCHAR* const GadgetNames[] = {TEXT("Tripwire"), TEXT("Noisemaker"), TEXT("Smoke"), TEXT("Decoy"), TEXT("Magnet"), TEXT("Fuse jumper"), TEXT("Sleeping gas"), TEXT("Spring trap")};
	static_assert(UE_ARRAY_COUNT(GadgetNames) == int(nr::EGadget::Count), "One name for every gadget");
}

void ANRHud::Line(const FString& Text, float X, float Y, float Size, const FLinearColor& Colour, int32 Align)
{
	if (Text.IsEmpty() || !GEngine) return;
	UFont* Font = GEngine->GetLargeFont();
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, Font, 1.f);
	const float Scale = H > 0.f ? Size / H : 1.f;
	X -= W * Scale * (Align == 0 ? 0.f : Align == 1 ? .5f : 1.f);
	DrawText(Text, FLinearColor(0.f, 0.f, 0.f, .85f), X + 2.f, Y + 2.f, Font, Scale);
	DrawText(Text, Colour, X, Y, Font, Scale);
}

void ANRHud::DrawHUD()
{
	Super::DrawHUD();
	const ANRHeistDirector* D = ANRHeistDirector::Get(GetWorld());
	const nr::Heist* G = D ? D->Rules() : nullptr;
	if (!G || !Canvas) return;
	const float W = Canvas->ClipX, H = Canvas->ClipY, U = H / 720.f, T = 20.f * U * TextScale, M = 24.f * U;

	if (D->IsOver()) DrawRect(FLinearColor(0.f, 0.f, 0.f, FMath::Clamp(D->OverFor() / 1.2f, 0.f, .92f)), 0.f, 0.f, W, H);
	Line(D->Goal(), D->IsOver() ? W * .5f : M, D->IsOver() ? H * .45f : M, T, Amber, D->IsOver() ? 1 : 0);
	if (D->IsOver()) return;
	if (D->MessageLeft > 0.f) Line(D->Message, W - M, M, T, D->bMessageUrgent ? Red : Paper, 2);
	else if (G->bPoliceCalled && G->PoliceIn > 0.f) Line(FString::Printf(TEXT("Police in %d s"), FMath::CeilToInt(G->PoliceIn)), W - M, M, T, Red, 2);

	// Health, breath and how well lit the thief is
	for (int32 K = 0; K < G->T.ThiefHealth; ++K) DrawRect(K < G->Wren.Health ? Paper : Shade, M + K * 24.f * U, H - M - 62.f * U, 18.f * U, 18.f * U);
	DrawRect(Shade, M, H - M - 36.f * U, 124.f * U, 4.f * U);
	DrawRect(Moon, M, H - M - 36.f * U, 124.f * U * G->Wren.Stamina, 4.f * U);
	if (G->Stage == nr::EStage::Inside)
	{
		const float L = G->LightOnThief();
		Line(G->Hidden() ? TEXT("Hidden") : L > .5f ? TEXT("In the light") : L > .3f ? TEXT("Half in shadow") : TEXT("In the dark"), M, H - M - 24.f * U, T, L > .5f && !G->Hidden() ? Amber : Moon);
	}
	if (G->Wren.Cash > 0) Line(FString::Printf(TEXT("$%d"), G->Wren.Cash), W - M, H - M - 90.f * U, T * 1.3f, Amber, 2);
	for (int32 K = 0; K < int32(G->Wren.Bag.size()); ++K)
		Line(GadgetNames[int32(G->Wren.Bag[size_t(K)])], W - M, H - M - (int32(G->Wren.Bag.size()) - K) * T * 1.15f, T * .9f, K == D->Slot ? Amber : Paper, 2);

	if (D->IsDialling())
	{
		const float BW = 360.f * U, X = (W - BW) * .5f, Y = H - 150.f * U;
		DrawRect(Shade, X - 14.f * U, Y - 14.f * U, BW + 28.f * U, 128.f * U);
		DrawRect(Shade, X, Y, BW, 8.f * U);
		DrawRect(Amber, X, Y, BW * G->Whisper(), 8.f * U);
		Line(FString::Printf(TEXT("%d"), G->Safe.At()), W * .5f, Y + 14.f * U, T * 1.6f, Paper, 1);
		Line(TEXT("Left and right turn. The bar rises near a number. Turn back on the clunk."), W * .5f, Y + 54.f * U, T * .72f, Paper, 1);
		Line(TEXT("Use pulls the handle after the third. Back steps away."), W * .5f, Y + 76.f * U, T * .72f, Paper, 1);
		for (int32 K = 0; K < 3; ++K) DrawRect(K < G->Safe.Progress() ? Amber : Shade, W * .5f + (K - 1) * 24.f * U - 6.f * U, Y + 98.f * U, 12.f * U, 12.f * U);
	}
	else
	{
		DrawRect(Paper, W * .5f - 1.5f * U, H * .5f - 1.5f * U, 3.f * U, 3.f * U);
		const FString P = D->Prompt();
		if (!P.IsEmpty()) Line(TEXT("[E]  ") + P, W * .5f, H * .6f, T, Paper, 1);
		if (G->Wren.Busy != nr::EAct::None)
		{
			const float Done = 1.f - G->Wren.BusyLeft / FMath::Max(.01f, G->Wren.BusyTotal);
			DrawRect(Shade, W * .5f - 80.f * U, H * .6f + T * 1.4f, 160.f * U, 5.f * U);
			DrawRect(Amber, W * .5f - 80.f * U, H * .6f + T * 1.4f, 160.f * U * Done, 5.f * U);
		}
	}
}
