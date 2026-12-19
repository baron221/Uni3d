#include "CampusPeopleFlow.h"
#include "CampusBuilding.h"
#include "CampusGenerator.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace { constexpr float YoQ = -1.0e30f; }   // "topilmadi" belgisi

// Diqqat: Unity versiyasidagi "Z" bu yerda Unreal "Y" o'qi (xaritadagi y yo'nalishi).

ACampusPeopleFlow::ACampusPeopleFlow()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Silindr(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kub(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Ildiz = CreateDefaultSubobject<USceneComponent>(TEXT("Ildiz"));
	RootComponent = Ildiz;

	auto Ism = [&](const TCHAR* Nom, UStaticMesh* M) {
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nom);
		C->SetupAttachment(Ildiz);
		C->SetStaticMesh(M);
		if (Material.Succeeded()) C->SetMaterial(0, Material.Object);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // bosishga xalaqit bermasin
		C->SetCastShadow(false);
		return C;
	};
	Odamlar = Ism(TEXT("Odamlar"), Silindr.Object);
	Yolaklar = Ism(TEXT("Yolaklar"), Kub.Object);
	Tasodif.Initialize(20261218);
}

void ACampusPeopleFlow::Rebuild(ACampusGenerator* G)
{
	Odamlar->ClearInstances();
	Yolaklar->ClearInstances();
	Kirishlar.Reset();
	Agentlar.Reset();
	if (!G) return;

	if (UMaterialInstanceDynamic* M = Odamlar->CreateAndSetMaterialInstanceDynamic(0))
		M->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 0.85f, 0.80f));
	if (UMaterialInstanceDynamic* M = Yolaklar->CreateAndSetMaterialInstanceDynamic(0))
		M->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.20f, 0.29f, 0.30f));

	TArray<ACampusBuilding*> Binolar;
	for (ACampusBuilding* B : G->Binolar()) if (B) Binolar.Add(B);
	if (Binolar.Num() < 2) return;

	TArray<FBox2D> Rs;
	for (ACampusBuilding* B : Binolar)
	{
		const FBox W = B->Chegara();
		Rs.Add(FBox2D(FVector2D(W.Min.X, W.Min.Y), FVector2D(W.Max.X, W.Max.Y)));
	}
	KochaY = KochaTop(Rs, G->KampusChegarasi());

	for (int32 i = 0; i < Binolar.Num(); ++i)
	{
		const FBox2D& R = Rs[i];
		const bool bOldin = R.GetCenter().Y < KochaY;      // bino ko'chaning bir tomonida
		const float EshikY = bOldin ? R.Max.Y : R.Min.Y;   // ko'chaga qaragan tomon
		const float Tashqari = EshikY + (bOldin ? 50.f : -50.f);
		FKirish K;
		K.Bino = Binolar[i];
		K.Vazn = 0.2f + FMath::Max(0, Binolar[i]->Data().Band) / 100.f;

		const float X = YolakX(R, EshikY, Rs, i);
		if (X != YoQ)
		{
			K.Yol.Add(FVector(X, Tashqari, 0));
			K.Yol.Add(FVector(X, KochaY, 0));
		}
		else
		{
			// Oldida boshqa bino turibdi: avval yonga chiqib, keyin ko'chaga.
			const float YY = Tashqari + (bOldin ? 1.f : -1.f) * YolakEni;
			const float YX = YonYolakX(R, YY, Rs, i);
			K.Yol.Add(FVector(R.GetCenter().X, Tashqari, 0));
			K.Yol.Add(FVector(R.GetCenter().X, YY, 0));
			K.Yol.Add(FVector(YX, YY, 0));
			K.Yol.Add(FVector(YX, KochaY, 0));
		}
		Kirishlar.Add(K);
	}

	if (bYolaklarniChizish)
	{
		float MinX = FLT_MAX, MaxX = -FLT_MAX;
		for (const FKirish& K : Kirishlar)
		{
			MinX = FMath::Min(MinX, (float)K.Yol.Last().X);
			MaxX = FMath::Max(MaxX, (float)K.Yol.Last().X);
			for (int32 j = 0; j + 1 < K.Yol.Num(); ++j) Segment(K.Yol[j], K.Yol[j + 1], YolakEni);
		}
		Segment(FVector(MinX - YolakEni, KochaY, 0), FVector(MaxX + YolakEni, KochaY, 0),
			FMath::Clamp(KochaJoyi * 2.f - 40.f, 150.f, YolakEni * 2.f));
	}

	for (int32 n = 0; n < Soni; ++n)
	{
		FAgent A;
		A.Tezlik = YurishTezligi * Tasodif.FRandRange(0.8f, 1.2f);
		A.Siljish = FVector(Tasodif.FRandRange(-1.f, 1.f), Tasodif.FRandRange(-1.f, 1.f), 0.f) * (YolakEni * 0.35f);
		A.Qayerda = Tanla(-1);
		YangiSafar(A);
		// Boshida hamma bir joyda turmasin
		A.I = Tasodif.RandRange(0, A.Yol.Num() - 2);
		A.Joy = FMath::Lerp(A.Yol[A.I], A.Yol[A.I + 1], Tasodif.FRand()) + A.Siljish;
		Odamlar->AddInstance(FTransform::Identity);
		Agentlar.Add(A);
		Qoy(n, A, true);
	}
	Odamlar->MarkRenderStateDirty();
}

float ACampusPeopleFlow::KochaTop(const TArray<FBox2D>& Rs, const FBox& C)
{
	float Yaxshi = YoQ, YaxshiMasofa = FLT_MAX;
	float Zaxira = C.GetCenter().Y, ZaxiraJoy = -1.f;
	const float Kerak = YolakEni * 0.5f;
	for (float Y = C.Min.Y; Y <= C.Max.Y; Y += 25.f)
	{
		float Joy = FLT_MAX;
		for (const FBox2D& R : Rs)
		{
			const float D = Y < R.Min.Y ? R.Min.Y - Y : Y > R.Max.Y ? Y - R.Max.Y : 0.f;
			Joy = FMath::Min(Joy, D);
		}
		const float M = FMath::Abs(Y - C.GetCenter().Y);
		if (Joy >= Kerak && M < YaxshiMasofa) { Yaxshi = Y; YaxshiMasofa = M; KochaJoyi = Joy; }
		if (Joy > ZaxiraJoy) { Zaxira = Y; ZaxiraJoy = Joy; }
	}
	if (Yaxshi == YoQ) { KochaJoyi = ZaxiraJoy; return Zaxira; }
	return Yaxshi;
}

float ACampusPeopleFlow::YolakX(const FBox2D& R, float EshikY, const TArray<FBox2D>& Rs, int32 Oz) const
{
	const float Y0 = FMath::Min(EshikY, KochaY), Y1 = FMath::Max(EshikY, KochaY);
	const float Chet = YolakEni * 0.5f + 50.f;
	const float Yarim = R.GetSize().X * 0.5f - Chet;
	for (float D = 0.f; D <= Yarim; D += 50.f)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const float X = R.GetCenter().X + (s == 0 ? D : -D);
			bool bBosh = true;
			for (int32 j = 0; j < Rs.Num() && bBosh; ++j)
			{
				if (j == Oz) continue;
				const FBox2D& Q = Rs[j];
				if (X > Q.Min.X - Chet && X < Q.Max.X + Chet && Y1 > Q.Min.Y && Y0 < Q.Max.Y) bBosh = false;
			}
			if (bBosh) return X;
		}
	}
	return YoQ;
}

float ACampusPeopleFlow::YonYolakX(const FBox2D& R, float YY, const TArray<FBox2D>& Rs, int32 Oz) const
{
	const float Y0 = FMath::Min(YY, KochaY), Y1 = FMath::Max(YY, KochaY);
	const float Chet = YolakEni * 0.5f + 50.f;
	for (float D = 0.f; D <= 12000.f; D += 50.f)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const float X = s == 0 ? R.Max.X + Chet + D : R.Min.X - Chet - D;
			const float Xa = FMath::Min(X, (float)R.GetCenter().X), Xb = FMath::Max(X, (float)R.GetCenter().X);
			bool bBosh = true;
			for (int32 j = 0; j < Rs.Num() && bBosh; ++j)
			{
				if (j == Oz) continue;
				const FBox2D& Q = Rs[j];
				if (X > Q.Min.X - Chet && X < Q.Max.X + Chet && Y1 > Q.Min.Y && Y0 < Q.Max.Y) bBosh = false;   // tik qism
				if (YY > Q.Min.Y - Chet && YY < Q.Max.Y + Chet && Xb > Q.Min.X && Xa < Q.Max.X) bBosh = false;  // yon qism
			}
			if (bBosh) return X;
		}
	}
	return R.GetCenter().X;
}

void ACampusPeopleFlow::Segment(const FVector& A, const FVector& B, float En)
{
	const FVector D = B - A;
	const float L = D.Size();
	if (L < 1.f) return;
	const FTransform T(D.Rotation(), (A + B) * 0.5f + FVector(0, 0, 3.f), FVector((L + En) / 100.f, En / 100.f, 0.05f));
	Yolaklar->AddInstance(T);
}

int32 ACampusPeopleFlow::Tanla(int32 Istisno)
{
	float Jami = 0.f;
	for (int32 i = 0; i < Kirishlar.Num(); ++i) if (i != Istisno) Jami += Kirishlar[i].Vazn;
	float R = Tasodif.FRand() * Jami;
	for (int32 i = 0; i < Kirishlar.Num(); ++i)
	{
		if (i == Istisno) continue;
		R -= Kirishlar[i].Vazn;
		if (R <= 0.f) return i;
	}
	return Istisno == 0 ? 1 : 0;
}

void ACampusPeopleFlow::YangiSafar(FAgent& A)
{
	const int32 Dan = A.Qayerda, Ga = Tanla(Dan);
	const FKirish& KA = Kirishlar[Dan];
	const FKirish& KB = Kirishlar[Ga];
	A.Yol.Reset();
	A.Yol.Append(KA.Yol);                                           // binodan ko'chaga
	for (int32 i = KB.Yol.Num() - 1; i >= 0; --i) A.Yol.Add(KB.Yol[i]); // ko'chadan binoga
	A.I = 0;
	A.Qayerda = Ga;
	A.Joy = KA.Yol[0] + A.Siljish;
}

void ACampusPeopleFlow::Qoy(int32 i, const FAgent& A, bool bKorinadi)
{
	// Silindr 100x100x100 sm; odam ~50x50x180 sm. Yashirish uchun o'lchamni 0 qilamiz.
	const FVector S = bKorinadi ? FVector(0.5f, 0.5f, 1.8f) : FVector::ZeroVector;
	const FTransform T(A.Burilish, A.Joy + FVector(0, 0, 90.f), S);
	Odamlar->UpdateInstanceTransform(i, T, true, false, true);
}

void ACampusPeopleFlow::Tick(float Dt)
{
	Super::Tick(Dt);
	if (Agentlar.Num() == 0) return;
	const float D = Dt * Tezlashtirish;
	for (int32 n = 0; n < Agentlar.Num(); ++n)
	{
		FAgent& A = Agentlar[n];
		if (A.Kutish > 0.f)
		{
			A.Kutish -= D;
			if (A.Kutish > 0.f) continue;
			YangiSafar(A);
			Qoy(n, A, true);
			continue;
		}
		const FVector Nishon = A.Yol[A.I + 1] + A.Siljish;
		const FVector Yon = Nishon - A.Joy;
		if (!Yon.IsNearlyZero()) A.Burilish = FRotator(0.f, Yon.Rotation().Yaw, 0.f);
		A.Joy = FMath::VInterpConstantTo(A.Joy, Nishon, D, A.Tezlik);
		bool bKorinadi = true;
		if (FVector::DistSquared(A.Joy, Nishon) < 1.f)
		{
			if (++A.I >= A.Yol.Num() - 1)
			{
				// Binoga kirdi: biroz ichkarida turadi
				A.Kutish = Tasodif.FRandRange(IchkaridaSoniya.X, IchkaridaSoniya.Y);
				bKorinadi = false;
			}
		}
		Qoy(n, A, bKorinadi);
	}
	Odamlar->MarkRenderStateDirty();
}
