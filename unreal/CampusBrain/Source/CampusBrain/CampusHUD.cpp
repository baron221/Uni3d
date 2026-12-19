#include "CampusHUD.h"
#include "CampusBinoModel.h"
#include "CampusBuilding.h"
#include "CampusDataLoader.h"
#include "CampusGameMode.h"
#include "CampusGenerator.h"
#include "CampusPawn.h"
#include "CampusPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor Fon(0.04f, 0.06f, 0.08f, 0.82f);
	const FLinearColor Oq(0.93f, 0.95f, 0.97f);
	const FLinearColor Kul(0.60f, 0.66f, 0.72f);
	const FLinearColor Pushti(0.93f, 0.35f, 0.60f);
	const FLinearColor Sariq(1.00f, 0.72f, 0.20f);
	const FLinearColor Qizil(0.95f, 0.35f, 0.35f);
	const FLinearColor Yashil(0.35f, 0.85f, 0.50f);

	const TCHAR* Oylar[] = { TEXT("yanvar"), TEXT("fevral"), TEXT("mart"), TEXT("aprel"), TEXT("may"), TEXT("iyun"),
		TEXT("iyul"), TEXT("avgust"), TEXT("sentabr"), TEXT("oktabr"), TEXT("noyabr"), TEXT("dekabr") };
	// FDateTime::GetDayOfWeek: 0 = dushanba
	const TCHAR* Kunlar[] = { TEXT("dushanba"), TEXT("seshanba"), TEXT("chorshanba"), TEXT("payshanba"),
		TEXT("juma"), TEXT("shanba"), TEXT("yakshanba") };
}

void ACampusHUD::Matn(const FString& S, float X, float Y, const FLinearColor& Rang, float Kat, UFont* Sh)
{
	DrawText(S, Rang, X, Y, Sh ? Sh : GEngine->GetMediumFont(), Kat * K);
}

void ACampusHUD::Panel(float X, float Y, float W, float H, const FLinearColor& Rang)
{
	DrawRect(Rang, X, Y, W, H);
}

void ACampusHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	K = FMath::Clamp(Canvas->ClipY / 1080.f, 0.7f, 2.f);
	const float Ek = Canvas->ClipX, Eb = Canvas->ClipY;

	ACampusGameMode* G = GetWorld()->GetAuthGameMode<ACampusGameMode>();
	ACampusDataLoader* L = G ? G->Loader() : nullptr;
	ACampusGenerator* Gen = G ? G->Generator() : nullptr;
	ACampusPlayerController* PC = Cast<ACampusPlayerController>(GetOwningPlayerController());

	// Yuqori panel
	const float TepaH = 56.f * K;
	const bool bBino = G && G->BinoRejimi();
	Panel(0, 0, Ek, TepaH, Fon);
	Matn(bBino ? TEXT("NPUU Campus Brain  |  Bosh bino 3D") : TEXT("NPUU Campus Brain  |  3D kampus"), 20 * K, 14 * K, Oq, 1.2f, GEngine->GetMediumFont());

	const FDateTime T = FDateTime::UtcNow() + FTimespan::FromHours(5);   // Toshkent, UTC+5
	const FString Soat = FString::Printf(TEXT("%02d:%02d:%02d"), T.GetHour(), T.GetMinute(), T.GetSecond());
	const FString Sana = FString::Printf(TEXT("%d-%s, %s"), T.GetDay(), Oylar[T.GetMonth() - 1], Kunlar[(int32)T.GetDayOfWeek()]);
	Matn(Soat, Ek * 0.5f - 60 * K, 6 * K, Oq, 1.4f, GEngine->GetLargeFont());
	Matn(Sana, Ek * 0.5f - 60 * K, 34 * K, Kul, 0.9f);

	if (bBino)
	{
		BinoHUD(G, TepaH);
		return;
	}

	FString Holat = TEXT("Ma'lumot yuklanmoqda...");
	FLinearColor HolatRang = Kul;
	if (L && L->HasMalumot())
	{
		const FDateTime Y = L->OxirgiYuklash() + FTimespan::FromHours(5);
		Holat = FString::Printf(TEXT("%s  |  yangilandi %02d:%02d"), *L->Malumot().Manba, Y.GetHour(), Y.GetMinute());
		if (L->IsEski()) { Holat += TEXT("  |  ESKI: yangilab bo'lmadi"); HolatRang = Sariq; }
		else HolatRang = Yashil;
	}
	float W, H;
	GetTextSize(Holat, W, H, GEngine->GetMediumFont(), 0.9f * K);
	Matn(Holat, Ek - W - 20 * K, 20 * K, HolatRang, 0.9f);

	// Bino paneli
	if (ACampusBuilding* B = PC ? PC->Tanlangan() : nullptr)
	{
		const FCampusBino& D = B->Data();
		const float PW = 360 * K, PX = Ek - PW - 20 * K, PY = TepaH + 20 * K;
		const float Qator = 30 * K;
		const float PH = 110 * K + Qator * 7 + 50 * K;
		Panel(PX, PY, PW, PH, Fon);
		Panel(PX, PY, 4 * K, PH, Pushti);
		Matn(D.Nomi.Get(), PX + 18 * K, PY + 14 * K, Oq, 1.15f, GEngine->GetLargeFont());
		Matn(FString::Printf(TEXT("ID: %s"), *D.Id), PX + 18 * K, PY + 52 * K, Kul, 0.85f);

		// "Yopish" tugmasi
		const FVector2D TJ(PX + PW - 90 * K, PY + 14 * K), TO(74 * K, 26 * K);
		Panel(TJ.X, TJ.Y, TO.X, TO.Y, FLinearColor(1, 1, 1, 0.12f));
		Matn(TEXT("Yopish"), TJ.X + 12 * K, TJ.Y + 4 * K, Oq, 0.85f);
		AddHitBox(TJ, TO, TEXT("Yopish"), true);

		const FString Band = D.Band < 0 ? TEXT("noma'lum") : FString::Printf(TEXT("%d%%"), D.Band);
		const FLinearColor BandRang = D.Band >= 85 ? Qizil : D.Band >= 70 ? Sariq : D.Band >= 0 ? Yashil : Kul;
		const FString Kam = FString::Printf(TEXT("%d / %d ishlayapti"), D.KamOn, D.Kam);
		struct FQ { const TCHAR* Nom; FString Qiymat; FLinearColor Rang; };
		const FQ Qatorlar[] = {
			{ TEXT("Qavatlar"), FString::FromInt(D.Qavat), Oq },
			{ TEXT("Auditoriyalar"), FString::FromInt(D.Aud), Oq },
			{ TEXT("Laboratoriyalar"), FString::FromInt(D.Lab), Oq },
			{ TEXT("Bugungi darslar"), FString::FromInt(D.Dars), Oq },
			{ TEXT("Ochiq arizalar"), FString::FromInt(D.Ariza), D.Ariza > 0 ? Sariq : Oq },
			{ TEXT("Bandlik"), Band, BandRang },
			{ TEXT("Kameralar"), Kam, D.KamOn < D.Kam ? Qizil : Oq },
		};
		float Y0 = PY + 90 * K;
		for (const FQ& Q : Qatorlar)
		{
			Matn(Q.Nom, PX + 18 * K, Y0, Kul, 0.95f);
			GetTextSize(Q.Qiymat, W, H, GEngine->GetMediumFont(), 0.95f * K);
			Matn(Q.Qiymat, PX + PW - W - 18 * K, Y0, Q.Rang, 0.95f);
			Y0 += Qator;
		}
		FString Izoh = L ? FString::Printf(TEXT("Manba: %s"), *L->Malumot().Manba) : FString();
		if (L && L->IsEski()) Izoh += TEXT(" (ESKI)");
		Matn(Izoh, PX + 18 * K, Y0 + 12 * K, L && L->IsEski() ? Sariq : Kul, 0.8f);
	}

	// Yordam qatori
	const bool b1 = Gen && Gen->Bandlik(), b2 = Gen && Gen->Kamera(), b3 = Gen && Gen->Ariza();
	const ACampusPawn* Kam = PC ? Cast<ACampusPawn>(PC->GetPawn()) : nullptr;
	const FString Yordam = FString::Printf(
		TEXT("Chap tugma: aylantirish  |  O'ng / Shift: siljitish  |  G'ildirak: yaqinlashtirish  |  Bosish: bino  |  F: binoga  |  R: boshiga  |  Probel: avto%s  |  1 bandlik %s  2 kameralar %s  3 arizalar %s  |  Esc/X: yopish"),
		Kam && Kam->Avto() ? TEXT(" (yoqilgan)") : TEXT(""),
		b1 ? TEXT("[+]") : TEXT("[-]"), b2 ? TEXT("[+]") : TEXT("[-]"), b3 ? TEXT("[+]") : TEXT("[-]"));
	const float PastH = 34 * K;
	Panel(0, Eb - PastH, Ek, PastH, Fon);
	Matn(Yordam, 20 * K, Eb - PastH + 8 * K, Kul, 0.8f);
	Matn(TEXT("Sinov ma'lumotlari"), 20 * K, TepaH + 12 * K, Sariq, 0.85f);
}

void ACampusHUD::BinoHUD(ACampusGameMode* G, float TepaH)
{
	const float Ek = Canvas->ClipX, Eb = Canvas->ClipY;
	ACampusBinoModel* B = G->Bino();
	ACampusPlayerController* PC = Cast<ACampusPlayerController>(GetOwningPlayerController());
	float W, H;

	// O'ngda: model holati
	FString Holat = TEXT("Bino yuklanmoqda...");
	FLinearColor HolatRang = Kul;
	if (B && B->IsTayyor())
	{
		Holat = B->Holat();
		HolatRang = !B->XonalarBor() ? Sariq : B->ModelBor() ? Yashil : Sariq;
		if (!B->XonalarBor()) Holat = TEXT("xonalar.json topilmadi  |  ") + Holat;
	}
	GetTextSize(Holat, W, H, GEngine->GetMediumFont(), 0.85f * K);
	Matn(Holat, Ek - W - 20 * K, 20 * K, HolatRang, 0.85f);
	if (!B) return;

	// Chapda: qavat tugmalari
	float X = 20 * K;
	const float Y = TepaH + 12 * K, TH = 30 * K;
	for (int32 Q = 0; Q <= B->QavatlarSoni(); ++Q)
	{
		const FString Yozuv = Q == 0 ? TEXT("Hammasi") : FString::Printf(TEXT("%d-qavat"), Q);
		GetTextSize(Yozuv, W, H, GEngine->GetMediumFont(), 0.85f * K);
		const float TW = W + 24 * K;
		const bool bFaol = B->KoringanQavat() == Q;
		Panel(X, Y, TW, TH, bFaol ? FLinearColor(0.93f, 0.35f, 0.60f, 0.9f) : Fon);
		Matn(Yozuv, X + 12 * K, Y + 5 * K, Oq, 0.85f);
		AddHitBox(FVector2D(X, Y), FVector2D(TW, TH), FName(*FString::Printf(TEXT("Qavat%d"), Q)), true);
		X += TW + 6 * K;
	}
	{
		const FString Yozuv = B->TomKorinadi() ? TEXT("Tom: bor") : TEXT("Tom: yo'q");
		GetTextSize(Yozuv, W, H, GEngine->GetMediumFont(), 0.85f * K);
		const float TW = W + 24 * K;
		X += 12 * K;
		Panel(X, Y, TW, TH, Fon);
		Matn(Yozuv, X + 12 * K, Y + 5 * K, B->KoringanQavat() == 0 ? Oq : Kul, 0.85f);
		AddHitBox(FVector2D(X, Y), FVector2D(TW, TH), TEXT("Tom"), true);
	}
	if (B->Namuna()) Matn(TEXT("Namuna ma'lumot: haqiqiy xonalar Blender'dan eksport qilinganda almashadi"), 20 * K, Y + TH + 10 * K, Sariq, 0.8f);

	// Qidiruv qatori va xabar
	if (PC && (PC->Qidiryapti() || PC->XabarBor()))
	{
		const FString S = PC->Qidiryapti()
			? FString::Printf(TEXT("Xona raqami: %s_     Enter: topish  |  Backspace: o'chirish, bo'sh bo'lsa bekor"), *PC->QidiruvMatni())
			: PC->Xabar();
		GetTextSize(S, W, H, GEngine->GetMediumFont(), 1.0f * K);
		const float PW = W + 40 * K, PX = (Ek - PW) * 0.5f, PY = TepaH + 60 * K;
		Panel(PX, PY, PW, 44 * K, Fon);
		Panel(PX, PY + 42 * K, PW, 2 * K, PC->Qidiryapti() ? Pushti : Sariq);
		Matn(S, PX + 20 * K, PY + 10 * K, PC->Qidiryapti() ? Oq : Sariq, 1.0f);
	}

	// O'ngda: tanlangan xona
	if (const FCampusXona* Xn = B->TanlanganXona())
	{
		const bool bApi = B->ApiYoqilgan() && B->ApiMalumotBor();
		const float PW = (bApi ? 460 : 340) * K, PX = Ek - PW - 20 * K, PY = TepaH + 20 * K;   // dars nomi uchun kengroq
		const float Qator = 30 * K;
		const bool bBand = Xn->Band >= 0;
		const bool bDars = bApi && Xn->bApiHolat && Xn->Band >= 0;   // dars xonasi
		const int32 QatorSoni = 2 + (bBand ? 1 : 0) + (bDars ? 2 : 0) + (bApi && B->ApiEski() ? 1 : 0);
		const float PH = 96 * K + Qator * QatorSoni + 16 * K;
		Panel(PX, PY, PW, PH, Fon);
		Panel(PX, PY, 4 * K, PH, Pushti);
		Matn(FString::Printf(TEXT("Xona %s"), *Xn->Raqam), PX + 18 * K, PY + 14 * K, Oq, 1.15f, GEngine->GetLargeFont());
		Matn(Xn->Nomi.IsEmpty() ? FString(TEXT("Nomi kiritilmagan")) : Xn->Nomi, PX + 18 * K, PY + 52 * K, Kul, 0.85f);

		const FVector2D TJ(PX + PW - 90 * K, PY + 14 * K), TO(74 * K, 26 * K);
		Panel(TJ.X, TJ.Y, TO.X, TO.Y, FLinearColor(1, 1, 1, 0.12f));
		Matn(TEXT("Yopish"), TJ.X + 12 * K, TJ.Y + 4 * K, Oq, 0.85f);
		AddHitBox(TJ, TO, TEXT("Yopish"), true);

		struct FQ { const TCHAR* Nom; FString Qiymat; FLinearColor Rang; };
		TArray<FQ> Qatorlar;
		Qatorlar.Add({ TEXT("Qavat"), FString::FromInt(Xn->Qavat), Oq });
		Qatorlar.Add({ TEXT("Maydon"), FString::Printf(TEXT("%.1f m2%s"), Xn->Maydon, Xn->bTaxminiy ? TEXT(" (taxminiy)") : TEXT("")), Oq });
		if (bBand)
			Qatorlar.Add({ TEXT("Bandlik"), FString::Printf(TEXT("%d%%"), Xn->Band),
				Xn->Band >= 85 ? Qizil : Xn->Band >= 70 ? Sariq : Yashil });
		if (bDars)
		{
			Qatorlar.Add({ TEXT("Hozir"), Xn->bHozirBand && !Xn->JoriyDars.IsEmpty() ? Xn->JoriyDars : FString(TEXT("bo'sh")),
				Xn->bHozirBand ? Pushti : Yashil });
			Qatorlar.Add({ TEXT("Keyingi"), Xn->KeyingiDars.IsEmpty() ? FString(TEXT("bugun yo'q")) : Xn->KeyingiDars, Oq });
		}
		if (bApi && B->ApiEski())
			Qatorlar.Add({ TEXT("Ma'lumot"), FString::Printf(TEXT("eski, oxirgisi %s"), *B->ApiOxirgiYuklash().ToString(TEXT("%H:%M"))), Sariq });
		float Y0 = PY + 90 * K;
		for (const FQ& Q : Qatorlar)
		{
			Matn(Q.Nom, PX + 18 * K, Y0, Kul, 0.95f);
			GetTextSize(Q.Qiymat, W, H, GEngine->GetMediumFont(), 0.95f * K);
			Matn(Q.Qiymat, PX + PW - W - 18 * K, Y0, Q.Rang, 0.95f);
			Y0 += Qator;
		}
	}

	// Yordam qatori
	const ACampusPawn* Kam = PC ? Cast<ACampusPawn>(PC->GetPawn()) : nullptr;
	const FString Yordam = FString::Printf(
		TEXT("Chap tugma: aylantirish  |  O'ng / Shift: siljitish  |  G'ildirak: yaqinlashtirish  |  Bosish: xona  |  Enter: xona qidirish  |  1-%d: qavat, 0: hammasi, PgUp/PgDn  |  T: tom  |  L: raqamlar  |  F: xonaga  |  R: boshiga  |  Probel: avto%s  |  Esc: yopish"),
		B->QavatlarSoni(), Kam && Kam->Avto() ? TEXT(" (yoqilgan)") : TEXT(""));
	const float PastH = 34 * K;
	Panel(0, Eb - PastH, Ek, PastH, Fon);
	Matn(Yordam, 20 * K, Eb - PastH + 8 * K, Kul, 0.8f);
}

void ACampusHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);
	ACampusPlayerController* PC = Cast<ACampusPlayerController>(GetOwningPlayerController());
	if (!PC) return;
	PC->HudBosildi();
	const FString N = BoxName.ToString();
	ACampusGameMode* G = GetWorld()->GetAuthGameMode<ACampusGameMode>();
	if (N == TEXT("Yopish"))
	{
		if (G && G->BinoRejimi()) PC->XonaTanla(-1, false);
		else PC->Tanla(nullptr, false);
	}
	else if (N == TEXT("Tom"))
	{
		if (G && G->Bino()) G->Bino()->TomAlmashtir();
	}
	else if (N.StartsWith(TEXT("Qavat")))
	{
		PC->QavatTanla(FCString::Atoi(*N.RightChop(5)));
	}
}
