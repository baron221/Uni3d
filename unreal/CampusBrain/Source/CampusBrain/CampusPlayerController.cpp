#include "CampusPlayerController.h"
#include "CampusBinoModel.h"
#include "CampusBuilding.h"
#include "CampusGameMode.h"
#include "CampusGenerator.h"
#include "CampusPawn.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

ACampusPlayerController::ACampusPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;       // HUD'dagi "Yopish" tugmasi uchun
	DefaultMouseCursor = EMouseCursor::Default;
}

void ACampusPlayerController::BeginPlay()
{
	Super::BeginPlay();
	FInputModeGameAndUI M;
	M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	M.SetHideCursorDuringCapture(false);
	SetInputMode(M);
}

ACampusGameMode* ACampusPlayerController::GM() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<ACampusGameMode>() : nullptr;
}

ACampusPawn* ACampusPlayerController::Kamera() const
{
	return Cast<ACampusPawn>(GetPawn());
}

void ACampusPlayerController::Tanla(ACampusBuilding* B, bool bUchish)
{
	if (ACampusBuilding* Eski = Bino.Get()) Eski->SetTanlangan(false);
	Bino = B;
	if (B)
	{
		B->SetTanlangan(true);
		if (bUchish) if (ACampusPawn* K = Kamera()) K->FlyTo(B->Chegara());
	}
}

void ACampusPlayerController::XonaTanla(int32 I, bool bUchish)
{
	ACampusGameMode* G = GM();
	ACampusBinoModel* B = G ? G->Bino() : nullptr;
	if (!B) return;
	B->Tanla(I);
	const FCampusXona* X = B->TanlanganXona();
	if (!X) return;
	// Xona yuqori qavatlar ostida qolmasin: o'sha qavatni ochamiz
	if (B->KoringanQavat() != 0 && B->KoringanQavat() < X->Qavat) QavatTanla(X->Qavat);
	if (bUchish) if (ACampusPawn* K = Kamera()) K->FlyTo(X->Chegara);
}

void ACampusPlayerController::QavatTanla(int32 Q)
{
	ACampusGameMode* G = GM();
	ACampusBinoModel* B = G ? G->Bino() : nullptr;
	if (!B) return;
	B->QavatniKorsat(Q);
	B->Tanla(B->Tanlangan());   // belgini yangilash
	if (ACampusPawn* K = Kamera()) K->SetBalandlik(B->KoringanQavat() > 0 ? B->QavatSathi(B->KoringanQavat()) : B->Chegara().Min.Z);
}

void ACampusPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	ACampusPawn* K = Kamera();
	if (!K) return;
	if (XabarVaqt > 0.f) XabarVaqt -= Dt;

	// Sichqoncha
	float Mx = 0.f, My = 0.f;
	const bool bJoy = GetMousePosition(Mx, My);
	const FVector2D Joy(Mx, My);
	const FVector2D D = (bJoy && bJoyBor) ? Joy - OldingiJoy : FVector2D::ZeroVector;
	if (bJoy) { OldingiJoy = Joy; }
	bJoyBor = bJoy;

	const bool bShift = Ushlangan(EKeys::LeftShift) || Ushlangan(EKeys::RightShift);
	const bool bChap = Ushlangan(EKeys::LeftMouseButton);
	const bool bOng = Ushlangan(EKeys::RightMouseButton) || Ushlangan(EKeys::MiddleMouseButton);

	if (Bosilgan(EKeys::LeftMouseButton)) { BosishJoyi = Joy; Yurilgan = 0.f; }
	if (bChap || bOng) Yurilgan += D.Size();

	if (bChap && !bShift) K->Aylantir(D.X * AylanishSezgirligi, -D.Y * AylanishSezgirligi);
	else if (bOng || (bChap && bShift)) K->Siljit(-D.X * SiljishSezgirligi, D.Y * SiljishSezgirligi);

	if (Bosilgan(EKeys::MouseScrollUp)) K->Yaqinlashtir(1.f);
	if (Bosilgan(EKeys::MouseScrollDown)) K->Yaqinlashtir(-1.f);

	// Bosish: 6 pikseldan kam surilgan va HUD tugmasiga tegmagan bo'lsa
	bool bBosish = false;
	if (WasInputKeyJustReleased(EKeys::LeftMouseButton))
	{
		bBosish = Yurilgan < 6.f && !bShift && !bHudBosildi;
		bHudBosildi = false;
	}

	// Klaviatura: kamera
	const float Q = KlaviaturaTezligi * Dt * (bShift ? 3.f : 1.f) / 100.f;
	float Ong = 0.f, Old = 0.f;
	if (Ushlangan(EKeys::D) || Ushlangan(EKeys::Right)) Ong += 1.f;
	if (Ushlangan(EKeys::A) || Ushlangan(EKeys::Left)) Ong -= 1.f;
	if (Ushlangan(EKeys::W) || Ushlangan(EKeys::Up)) Old += 1.f;
	if (Ushlangan(EKeys::S) || Ushlangan(EKeys::Down)) Old -= 1.f;
	if (Ong != 0.f || Old != 0.f) K->Siljit(Ong * Q * 10.f, Old * Q * 10.f);
	if (Ushlangan(EKeys::Q)) K->Aylantir(-60.f * Dt, 0.f);
	if (Ushlangan(EKeys::E)) K->Aylantir(60.f * Dt, 0.f);
	if (Bosilgan(EKeys::R)) K->ResetView();
	if (Bosilgan(EKeys::SpaceBar)) K->AvtoAlmashtir();

	ACampusGameMode* G = GM();
	if (G && G->BinoRejimi()) BinoBoshqaruv(K, bBosish, Dt);
	else KampusBoshqaruv(K, bBosish);
}

void ACampusPlayerController::KampusBoshqaruv(ACampusPawn* K, bool bBosish)
{
	if (bBosish)
	{
		FHitResult H;
		ACampusBuilding* B = nullptr;
		if (GetHitResultUnderCursor(ECC_Visibility, false, H))
			if (ACampusGameMode* G = GM()) if (G->Generator()) B = G->Generator()->BinoTop(H.GetActor());
		if (B || Bino.IsValid()) Tanla(B, B != nullptr);
	}
	if (Bosilgan(EKeys::F)) if (ACampusBuilding* B = Bino.Get()) K->FlyTo(B->Chegara());
	if (Bosilgan(EKeys::Escape) || Bosilgan(EKeys::X)) Tanla(nullptr, false);

	if (ACampusGameMode* G = GM())
	{
		if (ACampusGenerator* Gen = G->Generator())
		{
			bool b1 = Gen->Bandlik(), b2 = Gen->Kamera(), b3 = Gen->Ariza();
			if (Bosilgan(EKeys::One)) b1 = !b1;
			if (Bosilgan(EKeys::Two)) b2 = !b2;
			if (Bosilgan(EKeys::Three)) b3 = !b3;
			if (b1 != Gen->Bandlik() || b2 != Gen->Kamera() || b3 != Gen->Ariza())
			{
				Gen->SetQatlamlar(b1, b2, b3);
				if (ACampusBuilding* B = Bino.Get()) B->SetTanlangan(true);   // tanlov rangi ustun tursin
			}
		}
	}
}

void ACampusPlayerController::BinoBoshqaruv(ACampusPawn* K, bool bBosish, float Dt)
{
	ACampusGameMode* G = GM();
	ACampusBinoModel* B = G ? G->Bino() : nullptr;
	if (!B) return;

	if (bBosish)
	{
		// Avval modelga tegish nuqtasi; tegmasa (masalan, modelda kolliziya yo'q) - ko'rinayotgan qavat sathi
		int32 I = -1;
		FHitResult H;
		if (GetHitResultUnderCursor(ECC_Visibility, false, H) && H.bBlockingHit) I = B->XonaNuqtada(H.ImpactPoint);
		if (I < 0)
		{
			FVector Boshi, Yonalish;
			if (DeprojectMousePositionToWorld(Boshi, Yonalish) && FMath::Abs(Yonalish.Z) > 1e-3)
			{
				const int32 Qv = B->KoringanQavat() > 0 ? B->KoringanQavat() : 1;
				const double Z = B->QavatSathi(Qv) + 10.0;
				const double T = (Z - Boshi.Z) / Yonalish.Z;
				if (T > 0.0) I = B->XonaNuqtada(Boshi + Yonalish * T);
			}
		}
		if (I >= 0 || B->Tanlangan() >= 0) XonaTanla(I, false);
	}

	if (bQidiruv) { QidiruvKlaviatura(); return; }

	if (Bosilgan(EKeys::Enter) || Bosilgan(EKeys::Slash) || Bosilgan(EKeys::Divide))
	{
		bQidiruv = true;
		Qidiruv.Reset();
		return;
	}
	const FKey Raqamlar[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
		EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	for (int32 i = 0; i < 10; ++i)
		if (Bosilgan(Raqamlar[i]) && i <= B->QavatlarSoni())
			QavatTanla(i != 0 && i == B->KoringanQavat() ? 0 : i);   // o'sha qavat qayta bosilsa: hammasi
	if (Bosilgan(EKeys::PageUp)) { B->KeyingiQavat(1); QavatTanla(B->KoringanQavat()); }
	if (Bosilgan(EKeys::PageDown)) { B->KeyingiQavat(-1); QavatTanla(B->KoringanQavat()); }
	if (Bosilgan(EKeys::T)) B->TomAlmashtir();
	if (Bosilgan(EKeys::L)) B->YorliqlarAlmashtir();
	if (Bosilgan(EKeys::F)) if (const FCampusXona* X = B->TanlanganXona()) K->FlyTo(X->Chegara);
	if (Bosilgan(EKeys::Escape) || Bosilgan(EKeys::X)) XonaTanla(-1, false);
}

void ACampusPlayerController::QidiruvKlaviatura()
{
	const FKey Raqamlar[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
		EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	const FKey Num[] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour,
		EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
	for (int32 i = 0; i < 10; ++i)
		if ((Bosilgan(Raqamlar[i]) || Bosilgan(Num[i])) && Qidiruv.Len() < 6) Qidiruv += FString::FromInt(i);
	if (Bosilgan(EKeys::BackSpace))
	{
		if (Qidiruv.IsEmpty()) { bQidiruv = false; return; }   // bo'sh qatorda Backspace: bekor
		Qidiruv.LeftChopInline(1);
	}
	if (Bosilgan(EKeys::Escape)) { bQidiruv = false; return; }
	if (!Bosilgan(EKeys::Enter)) return;

	bQidiruv = false;
	if (Qidiruv.IsEmpty()) return;
	ACampusGameMode* G = GM();
	ACampusBinoModel* B = G ? G->Bino() : nullptr;
	const int32 I = B ? B->XonaTop(Qidiruv) : -1;
	if (I < 0) { XabarBer(FString::Printf(TEXT("%s xonasi topilmadi"), *Qidiruv)); return; }
	QavatTanla(B->Xonalar()[I].Qavat);
	XonaTanla(I, true);
}
