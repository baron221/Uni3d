#include "CampusGenerator.h"
#include "CampusBrain.h"
#include "CampusBuilding.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ACampusGenerator::ACampusGenerator()
{
	PrimaryActorTick.bCanEverTick = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Tekislik(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Ildiz = CreateDefaultSubobject<USceneComponent>(TEXT("Ildiz"));
	RootComponent = Ildiz;
	Yer = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Yer"));
	Yer->SetupAttachment(Ildiz);
	Yer->SetStaticMesh(Tekislik.Object);
	if (Material.Succeeded()) Yer->SetMaterial(0, Material.Object);
	Yer->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Yer->SetCollisionResponseToAllChannels(ECR_Block);
}

FString ACampusGenerator::Toza(FString S)
{
	// "b1", "B1 ", "b1.001", "b1_" -> "b1"
	S = S.TrimStartAndEnd().ToLower();
	int32 i = 0;
	while (i < S.Len() && (FChar::IsAlnum(S[i]))) ++i;
	return S.Left(i);
}

AActor* ACampusGenerator::ModelTop(const FString& Id) const
{
	if (!bHaqiqiyModel) return nullptr;
	const FString Kerak = Id.ToLower();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (A == this || A->IsA<ACampusBuilding>()) continue;

		// 1) Tags'da id yoki moslik jadvalidagi nom
		for (const FName& T : A->Tags)
		{
			const FString TS = T.ToString();
			if (Toza(TS) == Kerak) return A;
			if (const FString* M = NomMosliklari.Find(TS)) if (M->ToLower() == Kerak) return A;
		}

		// 2) Aktyor nomi (muharrirda ko'rinadigan nom yoki ichki nom)
		TArray<FString> Nomlar = { A->GetName() };
#if WITH_EDITOR
		Nomlar.Add(A->GetActorLabel());
#endif
		for (const FString& N : Nomlar)
		{
			if (Toza(N) == Kerak) return A;
			for (const TPair<FString, FString>& P : NomMosliklari)
				if (P.Value.ToLower() == Kerak && N.Equals(P.Key, ESearchCase::IgnoreCase)) return A;
		}
	}
	return nullptr;
}

void ACampusGenerator::Apply(const FCampusJavob& J)
{
	if (J.Binolar.Num() == 0) return;

	// Xarita markazi
	float MinX = FLT_MAX, MinY = FLT_MAX, MaxX = -FLT_MAX, MaxY = -FLT_MAX;
	for (const FCampusBino& B : J.Binolar)
	{
		MinX = FMath::Min(MinX, B.X);
		MinY = FMath::Min(MinY, B.Y);
		MaxX = FMath::Max(MaxX, B.X + B.W);
		MaxY = FMath::Max(MaxY, B.Y + B.H);
	}
	const float Cx = (MinX + MaxX) * 0.5f, Cy = (MinY + MaxY) * 0.5f;

	bool bTarkib = false, bModelBor = false;
	TSet<FString> Kelgan;
	for (const FCampusBino& B : J.Binolar)
	{
		Kelgan.Add(B.Id);
		ACampusBuilding* V = BinoById(B.Id);
		if (!V)
		{
			FActorSpawnParameters P;
			P.Owner = this;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			V = GetWorld()->SpawnActor<ACampusBuilding>(ACampusBuilding::StaticClass(), FTransform::Identity, P);
			if (!V) continue;
#if WITH_EDITOR
			V->SetActorLabel(FString::Printf(TEXT("Bino_%s"), *B.Id));
#endif
			Royxat.Add(V);
			bTarkib = true;
		}
		// Xarita: x o'ngga, y pastga. Unreal: X oldinga, Y o'ngga.
		const FVector Markaz((B.X + B.W * 0.5f - Cx) * SmBirlikka, (B.Y + B.H * 0.5f - Cy) * SmBirlikka, 0.f);
		const FVector Olcham(B.W * SmBirlikka, B.H * SmBirlikka, B.Qavat * QavatBalandligi);
		AActor* M = ModelTop(B.Id);
		if (M) bModelBor = true;
		V->SetData(B, Markaz, Olcham);
		if (M != V->HaqiqiyModel()) bTarkib = true;
		if (M || V->HaqiqiyModel()) V->SetHaqiqiyModel(M);
		V->SetQatlamlar(bBandlik, bKamera, bAriza);
	}
	for (int32 i = Royxat.Num() - 1; i >= 0; --i)
	{
		if (!Royxat[i] || !Kelgan.Contains(Royxat[i]->Data().Id))
		{
			if (Royxat[i]) Royxat[i]->Destroy();
			Royxat.RemoveAt(i);
			bTarkib = true;
		}
	}

	// Chegara va yer
	Chegara = FBox(ForceInit);
	for (ACampusBuilding* V : Royxat) Chegara += V->Chegara();
	const FVector S = Chegara.GetSize();
	const float Chet = 4000.f;
	Yer->SetWorldLocation(FVector(Chegara.GetCenter().X, Chegara.GetCenter().Y, -2.f));
	Yer->SetWorldScale3D(FVector((S.X + Chet * 2) / 100.f, (S.Y + Chet * 2) / 100.f, 1.f));
	if (UMaterialInstanceDynamic* YM = Yer->CreateAndSetMaterialInstanceDynamic(0))
		YM->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.11f, 0.14f, 0.17f));
	Yer->SetVisibility(!(bModelBor && bModelBorBolsaYerniYashir));

	UE_LOG(LogCampus, Log, TEXT("Kampus: %d ta bino, haqiqiy model %s"), Royxat.Num(), bModelBor ? TEXT("topildi") : TEXT("yo'q (qutilar)"));
	if (bTarkib) OnQurildi.Broadcast();
	OnYangilandi.Broadcast();
}

ACampusBuilding* ACampusGenerator::BinoTop(const AActor* A) const
{
	if (!A) return nullptr;
	for (ACampusBuilding* V : Royxat)
	{
		if (!V) continue;
		if (V == A || V->HaqiqiyModel() == A) return V;
		// Model ichidagi bola aktyor bosilgan bo'lishi mumkin
		for (const AActor* P = A->GetAttachParentActor(); P; P = P->GetAttachParentActor())
			if (P == V->HaqiqiyModel()) return V;
	}
	return nullptr;
}

ACampusBuilding* ACampusGenerator::BinoById(const FString& Id) const
{
	for (ACampusBuilding* V : Royxat) if (V && V->Data().Id == Id) return V;
	return nullptr;
}

void ACampusGenerator::SetQatlamlar(bool bB, bool bK, bool bA)
{
	bBandlik = bB;
	bKamera = bK;
	bAriza = bA;
	for (ACampusBuilding* V : Royxat) if (V) V->SetQatlamlar(bB, bK, bA);
}
