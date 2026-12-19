#include "CampusBinoModel.h"
#include "CampusBrain.h"
#include "CampusBuilding.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName RangParam(TEXT("Color"));   // BasicShapeMaterial'ning rang parametri

	// O'q variantlari: X ishorasi, Y ishorasi, X va Y almashadimi
	struct FOqVariant { ECampusOqlar Nom; int32 SX, SY; bool bAlmash; const TCHAR* Matn; };
	const FOqVariant Variantlar[] = {
		{ ECampusOqlar::X_Y, 1, 1, false, TEXT("X, Y") },
		{ ECampusOqlar::X_MinusY, 1, -1, false, TEXT("X, -Y") },
		{ ECampusOqlar::MinusX_Y, -1, 1, false, TEXT("-X, Y") },
		{ ECampusOqlar::MinusX_MinusY, -1, -1, false, TEXT("-X, -Y") },
		{ ECampusOqlar::Y_X, 1, 1, true, TEXT("Y, X") },
		{ ECampusOqlar::Y_MinusX, 1, -1, true, TEXT("Y, -X") },
		{ ECampusOqlar::MinusY_X, -1, 1, true, TEXT("-Y, X") },
		{ ECampusOqlar::MinusY_MinusX, -1, -1, true, TEXT("-Y, -X") },
	};

	bool Sondan(const TSharedPtr<FJsonObject>& O, const TCHAR* Nom, FVector& V)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(Nom, A) || !A || A->Num() < 3) return false;
		V = FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber());
		return true;
	}

	// {"fan": "...", "guruh": "...", "boshlanish": "10:00", "tugash": "11:20"} -> "Pedagogika, FM2 (10:00-11:20)"
	FString DarsMatni(const TSharedPtr<FJsonObject>& O, const TCHAR* Nom)
	{
		const TSharedPtr<FJsonObject>* D = nullptr;
		if (!O->TryGetObjectField(Nom, D) || !D || !D->IsValid()) return FString();
		FString Fan, Guruh, B, T;
		(*D)->TryGetStringField(TEXT("fan"), Fan);
		(*D)->TryGetStringField(TEXT("guruh"), Guruh);
		(*D)->TryGetStringField(TEXT("boshlanish"), B);
		(*D)->TryGetStringField(TEXT("tugash"), T);
		FString S = Fan;
		if (!Guruh.IsEmpty()) S += (S.IsEmpty() ? TEXT("") : TEXT(", ")) + Guruh;
		if (!B.IsEmpty()) S += FString::Printf(TEXT(" (%s-%s)"), *B, *T);
		return S;
	}
}

ACampusBinoModel::ACampusBinoModel()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kub(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Ildiz = CreateDefaultSubobject<USceneComponent>(TEXT("Ildiz"));
	RootComponent = Ildiz;

	EskizPlita = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("EskizPlita"));
	EskizPlita->SetupAttachment(Ildiz);
	EskizPlita->SetStaticMesh(Kub.Object);
	if (Material.Succeeded()) EskizPlita->SetMaterial(0, Material.Object);
	EskizPlita->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	EskizPlita->SetCollisionResponseToAllChannels(ECR_Block);

	const TCHAR* Nomlar[4] = { TEXT("Belgi0"), TEXT("Belgi1"), TEXT("Belgi2"), TEXT("Belgi3") };
	for (int32 i = 0; i < 4; ++i)
	{
		Belgi[i] = CreateDefaultSubobject<UStaticMeshComponent>(Nomlar[i]);
		Belgi[i]->SetupAttachment(Ildiz);
		Belgi[i]->SetStaticMesh(Kub.Object);
		if (Material.Succeeded()) Belgi[i]->SetMaterial(0, Material.Object);
		Belgi[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Belgi[i]->SetCastShadow(false);
		Belgi[i]->SetVisibility(false);
	}
	BelgiYozuv = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BelgiYozuv"));
	BelgiYozuv->SetupAttachment(Ildiz);
	BelgiYozuv->SetHorizontalAlignment(EHTA_Center);
	BelgiYozuv->SetVerticalAlignment(EVRTA_TextBottom);
	BelgiYozuv->SetWorldSize(160.f);
	BelgiYozuv->SetTextRenderColor(FColor(240, 90, 150));
	BelgiYozuv->SetVisibility(false);
}

FString ACampusBinoModel::OqlarMatni() const
{
	for (const FOqVariant& V : Variantlar)
		if (V.SX == OqX && V.SY == OqY && V.bAlmash == bOqAlmash) return V.Matn;
	return TEXT("?");
}

FVector ACampusBinoModel::Ogir(const FVector& M, int32 SX, int32 SY, bool bAlmash) const
{
	// Blender metr -> Unreal sm
	const double A = bAlmash ? M.Y : M.X;
	const double B = bAlmash ? M.X : M.Y;
	return FVector(A * 100.0 * SX, B * 100.0 * SY, M.Z * 100.0) + Surilish;
}

void ACampusBinoModel::BeginPlay()
{
	Super::BeginPlay();
	XonalarniOqi();
	ModelniYigish();
	OqlarniTanla();
	XonalarniJoylash();

	// Qavatlar soni: xonalar va model qismlaridan eng kattasi
	QavatSoni = 1;
	for (const FCampusXona& X : XonaRoyxat) QavatSoni = FMath::Max(QavatSoni, X.Qavat);
	for (const FModelQism& Q : Model) if (!Q.bTom) QavatSoni = FMath::Max(QavatSoni, Q.Qavat);
	QavatSoni = FMath::Min(QavatSoni, 9);

	// Xona yozuvlari: har xona uchun bittadan, faqat bitta qavat ko'rsatilganda chiqadi
	for (const FCampusXona& X : XonaRoyxat)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(Ildiz);
		T->RegisterComponent();
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(YorliqKattaligi);
		T->SetTextRenderColor(FColor(30, 40, 55));
		T->SetText(FText::FromString(X.Raqam));
		T->SetWorldLocation(FVector(X.Chegara.GetCenter().X, X.Chegara.GetCenter().Y, X.Chegara.Min.Z + 40.f));
		T->SetVisibility(false);
		YorliqRoyxat.Add(T);
	}

	Kor();
	bTayyor = true;

	HolatMatni = FString::Printf(TEXT("%d xona, %d qavat"), XonaRoyxat.Num(), QavatSoni);
	if (ModelBor()) HolatMatni += FString::Printf(TEXT("  |  model: %d qism, o'qlar %s"), Model.Num(), *OqlarMatni());
	else HolatMatni += TEXT("  |  model topilmadi: eskiz");
	UE_LOG(LogCampus, Log, TEXT("Bino: %s"), *HolatMatni);

	if (bApidanOqish && XonalarBor())
	{
		HolatniYukla();
		GetWorldTimerManager().SetTimer(ApiTaymer, this, &ACampusBinoModel::HolatniYukla, FMath::Max(10.f, ApiYangilashSoniya), true);
	}
}

void ACampusBinoModel::HolatniYukla()
{
	FString Url = ApiManzil;
	if (!Url.EndsWith(TEXT("/"))) Url += TEXT("/");
	Url += TEXT("xonalar");
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(Url);
	Req->SetVerb(TEXT("GET"));
	Req->SetHeader(TEXT("Accept"), TEXT("application/json"));
	if (!Avtorizatsiya.IsEmpty()) Req->SetHeader(TEXT("Authorization"), Avtorizatsiya);
	Req->SetTimeout(20.f);
	Req->OnProcessRequestComplete().BindUObject(this, &ACampusBinoModel::ApiTayyor);
	Req->ProcessRequest();
}

void ACampusBinoModel::ApiTayyor(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bUlandi)
{
	if (!bUlandi || !Res.IsValid()) { ApiXato(TEXT("serverga ulanib bo'lmadi")); return; }
	const int32 Kod = Res->GetResponseCode();
	if (Kod < 200 || Kod >= 300) { ApiXato(FString::Printf(TEXT("server javobi %d"), Kod)); return; }
	FString Sabab;
	if (!ApiJavobiniOqi(Res->GetContentAsString(), Sabab)) { ApiXato(Sabab); return; }
	bApiBor = true;
	bApiEski = false;
	ApiVaqt = FDateTime::Now();   // kompyuterning mahalliy vaqti
}

bool ACampusBinoModel::ApiJavobiniOqi(const FString& Matn, FString& Sabab)
{
	TSharedPtr<FJsonObject> O;
	const TSharedRef<TJsonReader<TCHAR>> R = TJsonReaderFactory<TCHAR>::Create(Matn);
	if (!FJsonSerializer::Deserialize(R, O) || !O.IsValid()) { Sabab = TEXT("JSON o'qilmadi"); return false; }
	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (!O->TryGetArrayField(TEXT("xonalar"), Arr) || !Arr) { Sabab = TEXT("\"xonalar\" ro'yxati yo'q"); return false; }

	int32 Mos = 0;
	for (const TSharedPtr<FJsonValue>& V : *Arr)
	{
		const TSharedPtr<FJsonObject> X = V.IsValid() ? V->AsObject() : nullptr;
		if (!X.IsValid()) continue;
		FString Raqam;
		if (!X->TryGetStringField(TEXT("raqam"), Raqam)) continue;
		const int32 I = XonaTop(Raqam);
		if (I < 0) continue;   // modelda yo'q xona
		FCampusXona& Xn = XonaRoyxat[I];
		double D = 0.0;
		if (X->TryGetNumberField(TEXT("band"), D)) Xn.Band = (int32)D;
		X->TryGetBoolField(TEXT("hozir_band"), Xn.bHozirBand);
		Xn.JoriyDars = DarsMatni(X, TEXT("joriy_dars"));
		Xn.KeyingiDars = DarsMatni(X, TEXT("keyingi_dars"));
		Xn.bApiHolat = true;
		++Mos;
	}
	UE_LOG(LogCampus, Log, TEXT("Xonalar holati API'dan: %d/%d xona"), Mos, XonaRoyxat.Num());
	return true;
}

void ACampusBinoModel::ApiXato(const FString& Sabab)
{
	UE_LOG(LogCampus, Warning, TEXT("Xonalar holati yangilanmadi: %s"), *Sabab);
	bApiEski = bApiBor;   // oldingi ma'lumot qoladi, lekin endi eski
}

void ACampusBinoModel::XonalarniOqi()
{
	XonaRoyxat.Reset();
	XomChegara.Reset();
	const FString Yol = FPaths::Combine(FPaths::ProjectContentDir(), XonalarFayli);
	FString Matn;
	if (!FFileHelper::LoadFileToString(Matn, *Yol))
	{
		UE_LOG(LogCampus, Warning, TEXT("%s topilmadi"), *Yol);
		return;
	}
	TSharedPtr<FJsonObject> O;
	const TSharedRef<TJsonReader<TCHAR>> R = TJsonReaderFactory<TCHAR>::Create(Matn);
	if (!FJsonSerializer::Deserialize(R, O) || !O.IsValid())
	{
		UE_LOG(LogCampus, Warning, TEXT("%s: JSON xato"), *Yol);
		return;
	}

	double H = 0.0;
	if (O->TryGetNumberField(TEXT("qavat_balandligi"), H) && H > 0.5) QavatBalandligi = (float)(H * 100.0);
	O->TryGetBoolField(TEXT("namuna"), bNamuna);
	FVector Mn, Mx;
	if (Sondan(O, TEXT("sahna_min"), Mn) && Sondan(O, TEXT("sahna_max"), Mx)) SahnaXom = FBox(Mn, Mx);

	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (!O->TryGetArrayField(TEXT("xonalar"), Arr) || !Arr) return;
	for (const TSharedPtr<FJsonValue>& V : *Arr)
	{
		const TSharedPtr<FJsonObject> X = V->AsObject();
		if (!X.IsValid()) continue;
		FCampusXona Xn;
		if (!X->TryGetStringField(TEXT("raqam"), Xn.Raqam) || Xn.Raqam.IsEmpty()) continue;
		if (!Sondan(X, TEXT("min"), Mn) || !Sondan(X, TEXT("max"), Mx)) continue;
		X->TryGetStringField(TEXT("nomi"), Xn.Nomi);
		double D = 0.0;
		if (X->TryGetNumberField(TEXT("qavat"), D)) Xn.Qavat = FMath::Max(1, (int32)D);
		if (X->TryGetNumberField(TEXT("maydon"), D)) Xn.Maydon = (float)D;
		X->TryGetBoolField(TEXT("maydon_taxminiy"), Xn.bTaxminiy);
		if (X->TryGetNumberField(TEXT("band"), D)) Xn.Band = (int32)D;
		XonaRoyxat.Add(Xn);
		XomChegara.Add(FBox(Mn, Mx));
	}
	if (!SahnaXom.IsValid)
		for (const FBox& B : XomChegara) SahnaXom += B;
}

void ACampusBinoModel::ModelniYigish()
{
	Model.Reset();
	ModelChegara = FBox(ForceInit);

	// Tegli aktyorlar bo'lsa, faqat ular
	bool bTegli = false;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		if (It->Tags.Contains(ModelTegi)) { bTegli = true; break; }

	TArray<AActor*> Topilgan;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (A == this || A->IsA<APawn>() || A->IsA<ACampusBuilding>() || A->IsA<AGameModeBase>()) continue;
		if (bTegli && !A->Tags.Contains(ModelTegi)) continue;
		if (!bTegli)
		{
			FString Yorliq = A->GetName();
#if WITH_EDITOR
			Yorliq = A->GetActorLabel();
#endif
			bool bChetla = false;
			for (const FString& C : ChetlashNomlar) if (Yorliq.Equals(C, ESearchCase::IgnoreCase)) { bChetla = true; break; }
			if (bChetla) continue;
		}
		// Ko'rinadigan statik mesh bo'lsa, model qismi
		TArray<UStaticMeshComponent*> M;
		A->GetComponents<UStaticMeshComponent>(M);
		bool bMesh = false;
		for (UStaticMeshComponent* C : M) if (C && C->GetStaticMesh()) { bMesh = true; break; }
		if (!bMesh) continue;
		Topilgan.Add(A);
		ModelChegara += A->GetComponentsBoundingBox(true);
	}
	if (Topilgan.Num() == 0) return;

	for (AActor* A : Topilgan)
	{
		FModelQism Q;
		Q.A = A;
		FString Nom = A->GetName().ToLower();
#if WITH_EDITOR
		Nom += TEXT(" ") + A->GetActorLabel().ToLower();
#endif
		for (const FName& T : A->Tags) Nom += TEXT(" ") + T.ToString().ToLower();
		for (const FString& S : TomSozlari) if (Nom.Contains(S.ToLower())) { Q.bTom = true; break; }
		Model.Add(Q);
	}
}

void ACampusBinoModel::OqlarniTanla()
{
	OqX = 1; OqY = -1; bOqAlmash = false;   // model bo'lmasa: Blender'dan glTF orqali odatiy holat
	if (Oqlar != ECampusOqlar::Avto)
	{
		for (const FOqVariant& V : Variantlar)
			if (V.Nom == Oqlar) { OqX = V.SX; OqY = V.SY; bOqAlmash = V.bAlmash; }
		return;
	}
	if (!ModelBor() || !SahnaXom.IsValid || !ModelChegara.IsValid) return;

	// Blender sahnasi chegarasini har variantda Unreal'ga o'tkazib, model chegarasiga eng yaqinini olamiz
	double Eng = 1e30;
	for (const FOqVariant& V : Variantlar)
	{
		FBox B(ForceInit);
		B += Ogir(SahnaXom.Min, V.SX, V.SY, V.bAlmash);
		B += Ogir(SahnaXom.Max, V.SX, V.SY, V.bAlmash);
		const double Farq = (B.GetCenter() - ModelChegara.GetCenter()).Size() + (B.GetSize() - ModelChegara.GetSize()).Size();
		if (Farq < Eng) { Eng = Farq; OqX = V.SX; OqY = V.SY; bOqAlmash = V.bAlmash; }
	}
	if (Eng > 2000.0)
		UE_LOG(LogCampus, Warning, TEXT("Model va xonalar.json bir-biriga mos kelmayapti (farq %.0f sm). Surilish yoki Oqlar'ni tekshiring."), Eng);
}

void ACampusBinoModel::XonalarniJoylash()
{
	FBox Hammasi(ForceInit);
	float EngPast = 1e30f;
	for (int32 i = 0; i < XonaRoyxat.Num(); ++i)
	{
		FBox B(ForceInit);
		B += Ogir(XomChegara[i].Min);
		B += Ogir(XomChegara[i].Max);
		XonaRoyxat[i].Chegara = B;
		Hammasi += B;
		if (XonaRoyxat[i].Qavat == 1) EngPast = FMath::Min(EngPast, (float)B.Min.Z);
	}
	if (EngPast < 1e29f) PolSathi = EngPast;
	else if (Hammasi.IsValid) PolSathi = (float)Hammasi.Min.Z;
	else if (ModelChegara.IsValid) PolSathi = (float)ModelChegara.Min.Z;

	// Model qismlarini qavatlarga ajratish: pastki cheti + chorak qavat.
	// Shunda yuqori qavat poli (va pastki qavat shifti) yuqori qavatga tushadi, qavat ochilganda xonalar ko'rinadi.
	for (FModelQism& Q : Model)
		if (AActor* A = Q.A.Get())
		{
			const FBox B = A->GetComponentsBoundingBox(true);
			Q.Qavat = FMath::Max(1, SathdagiQavat((float)B.Min.Z + QavatBalandligi * 0.25f));
		}
}

int32 ACampusBinoModel::SathdagiQavat(float Z) const
{
	return FMath::FloorToInt((Z - PolSathi) / FMath::Max(QavatBalandligi, 1.f)) + 1;
}

bool ACampusBinoModel::QismKorinadi(int32 Q, bool bTomQism) const
{
	if (Korinish == 0) return !bTomQism || bTom;
	return !bTomQism && Q <= Korinish;
}

void ACampusBinoModel::Kor()
{
	for (const FModelQism& Q : Model)
		if (AActor* A = Q.A.Get())
		{
			const bool bK = QismKorinadi(Q.Qavat, Q.bTom);
			A->SetActorHiddenInGame(!bK);
			A->SetActorEnableCollision(bK);
		}

	// Eskiz: model yo'q bo'lsa, xonalar plita bo'lib chiziladi
	EskizPlita->ClearInstances();
	if (!ModelBor() && bEskiz)
		for (const FCampusXona& X : XonaRoyxat)
		{
			if (!QismKorinadi(X.Qavat, false)) continue;
			const FVector C = X.Chegara.GetCenter(), S = X.Chegara.GetSize();
			EskizPlita->AddInstance(FTransform(FRotator::ZeroRotator,
				FVector(C.X, C.Y, X.Chegara.Min.Z + 5.f),
				FVector(FMath::Max(S.X - 30.0, 20.0) / 100.0, FMath::Max(S.Y - 30.0, 20.0) / 100.0, 0.1)));
		}

	for (int32 i = 0; i < YorliqRoyxat.Num(); ++i)
		if (UTextRenderComponent* T = YorliqRoyxat[i])
			T->SetVisibility(bYorliq && Korinish > 0 && XonaRoyxat[i].Qavat == Korinish);

	BelgiQoy();
}

void ACampusBinoModel::QavatniKorsat(int32 Q)
{
	Korinish = FMath::Clamp(Q, 0, QavatSoni);
	Kor();
}

void ACampusBinoModel::KeyingiQavat(int32 Qadam)
{
	int32 Q = Korinish == 0 ? (Qadam > 0 ? 0 : QavatSoni + 1) : Korinish;
	Q += Qadam;
	if (Q < 1 || Q > QavatSoni) Q = 0;   // chetdan o'tsa: hamma qavat
	QavatniKorsat(Q);
}

void ACampusBinoModel::TomAlmashtir()
{
	bTom = !bTom;
	Kor();
}

void ACampusBinoModel::YorliqlarAlmashtir()
{
	bYorliq = !bYorliq;
	Kor();
}

int32 ACampusBinoModel::XonaTop(const FString& Raqam) const
{
	const FString K = Raqam.TrimStartAndEnd();
	for (int32 i = 0; i < XonaRoyxat.Num(); ++i)
		if (XonaRoyxat[i].Raqam.Equals(K, ESearchCase::IgnoreCase)) return i;
	return -1;
}

int32 ACampusBinoModel::XonaNuqtada(const FVector& P) const
{
	const float Tol = 30.f;
	const int32 Q = SathdagiQavat((float)P.Z + 50.f);
	int32 Eng = -1;
	double EngMaydon = 1e30;
	for (int32 Pass = 0; Pass < 2 && Eng < 0; ++Pass)
		for (int32 i = 0; i < XonaRoyxat.Num(); ++i)
		{
			const FCampusXona& X = XonaRoyxat[i];
			const FBox& B = X.Chegara;
			if (Pass == 0 && X.Qavat != Q) continue;
			if (Pass == 1 && (P.Z < B.Min.Z - 60.0 || P.Z > B.Max.Z + 60.0)) continue;
			if (P.X < B.Min.X - Tol || P.X > B.Max.X + Tol || P.Y < B.Min.Y - Tol || P.Y > B.Max.Y + Tol) continue;
			const double M = B.GetSize().X * B.GetSize().Y;
			if (M < EngMaydon) { EngMaydon = M; Eng = i; }
		}
	return Eng;
}

void ACampusBinoModel::Tanla(int32 I)
{
	Tanl = XonaRoyxat.IsValidIndex(I) ? I : -1;
	BelgiQoy();
}

void ACampusBinoModel::BelgiQoy()
{
	const FCampusXona* X = TanlanganXona();
	const bool bK = X && QismKorinadi(X->Qavat, false);
	for (UStaticMeshComponent* C : Belgi) C->SetVisibility(bK);
	BelgiYozuv->SetVisibility(bK);
	if (!bK) return;

	// Xona atrofida to'rtta pushti chiziq va tepada raqami
	const FBox& B = X->Chegara;
	const double Z = B.Min.Z + 40.0, Q = 0.18, Bal = 0.4;
	const double Lx = B.GetSize().X, Ly = B.GetSize().Y;
	const FVector C = B.GetCenter();
	const FTransform T[4] = {
		FTransform(FRotator::ZeroRotator, FVector(C.X, B.Min.Y, Z), FVector(Lx / 100.0, Q, Bal)),
		FTransform(FRotator::ZeroRotator, FVector(C.X, B.Max.Y, Z), FVector(Lx / 100.0, Q, Bal)),
		FTransform(FRotator::ZeroRotator, FVector(B.Min.X, C.Y, Z), FVector(Q, Ly / 100.0, Bal)),
		FTransform(FRotator::ZeroRotator, FVector(B.Max.X, C.Y, Z), FVector(Q, Ly / 100.0, Bal)),
	};
	for (int32 i = 0; i < 4; ++i)
	{
		Belgi[i]->SetWorldTransform(T[i]);
		if (UMaterialInstanceDynamic* M = Belgi[i]->CreateDynamicMaterialInstance(0))
			M->SetVectorParameterValue(RangParam, FLinearColor(0.93f, 0.35f, 0.60f));
	}
	BelgiYozuv->SetText(FText::FromString(X->Raqam));
	BelgiYozuv->SetWorldLocation(FVector(C.X, C.Y, B.Min.Z + 260.0));
}

FBox ACampusBinoModel::Chegara() const
{
	if (ModelChegara.IsValid) return ModelChegara;
	FBox B(ForceInit);
	for (const FCampusXona& X : XonaRoyxat) B += X.Chegara;
	if (!B.IsValid) B = FBox(FVector(-2000, -2000, 0), FVector(2000, 2000, 500));
	return B;
}

void ACampusBinoModel::Tick(float Dt)
{
	Super::Tick(Dt);
	// Yozuvlar kameraga qarab turadi (faqat ko'rinayotganlari)
	APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const FRotator R(0.f, (float)Cam->GetCameraRotation().Yaw + 180.f, 0.f);
	if (BelgiYozuv->IsVisible()) BelgiYozuv->SetWorldRotation(R);
	if (!bYorliq || Korinish == 0) return;
	const FRotator Tekis(90.f, (float)Cam->GetCameraRotation().Yaw + 180.f, 0.f);   // polga yotqizilgan, o'qilishi oson
	for (UTextRenderComponent* T : YorliqRoyxat)
		if (T && T->IsVisible()) T->SetWorldRotation(Tekis);
}
