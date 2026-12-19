#include "CampusBuilding.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor AsosiyRang(0.55f, 0.62f, 0.70f);
	const FLinearColor TanlanganRang(0.93f, 0.35f, 0.60f);
	const FLinearColor ArizaRang(1.00f, 0.70f, 0.15f);
	const FLinearColor OflaynRang(0.90f, 0.20f, 0.20f);
	// BasicShapeMaterial'ning rang parametri
	const FName RangParam(TEXT("Color"));
}

ACampusBuilding::ACampusBuilding()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kub(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shar(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Silindr(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Ildiz = CreateDefaultSubobject<USceneComponent>(TEXT("Ildiz"));
	RootComponent = Ildiz;

	auto Mesh = [&](const TCHAR* Nom, UStaticMesh* M, bool bTo_qnash) {
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nom);
		C->SetupAttachment(Ildiz);
		C->SetStaticMesh(M);
		if (Material.Succeeded()) C->SetMaterial(0, Material.Object);
		C->SetCollisionEnabled(bTo_qnash ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		C->SetCollisionResponseToAllChannels(bTo_qnash ? ECR_Block : ECR_Ignore);
		C->SetCastShadow(bTo_qnash);
		return C;
	};
	Korpus = Mesh(TEXT("Korpus"), Kub.Object, true);
	Halqa = Mesh(TEXT("Halqa"), Silindr.Object, false);
	ArizaShar = Mesh(TEXT("ArizaShar"), Shar.Object, false);
	KameraBelgi = Mesh(TEXT("KameraBelgi"), Kub.Object, false);

	Yorliq = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Yorliq"));
	Yorliq->SetupAttachment(Ildiz);
	Yorliq->SetHorizontalAlignment(EHTA_Center);
	Yorliq->SetVerticalAlignment(EVRTA_TextBottom);
	Yorliq->SetWorldSize(260.f);
	Yorliq->SetTextRenderColor(FColor::White);

	ArizaSon = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ArizaSon"));
	ArizaSon->SetupAttachment(Ildiz);
	ArizaSon->SetHorizontalAlignment(EHTA_Center);
	ArizaSon->SetVerticalAlignment(EVRTA_TextCenter);
	ArizaSon->SetWorldSize(220.f);
	ArizaSon->SetTextRenderColor(FColor(255, 190, 60));
}

UMaterialInstanceDynamic* ACampusBuilding::Mat(UStaticMeshComponent* C)
{
	return C->CreateAndSetMaterialInstanceDynamic(0);
}

void ACampusBuilding::SetData(const FCampusBino& D, const FVector& Markaz, const FVector& Yangi)
{
	Bino = D;
	Olcham = Yangi;
	SetActorLocation(FVector(Markaz.X, Markaz.Y, 0.f));

	// Quti 100 sm; o'lchamga cho'zamiz, pastki qismi yerda turadi.
	Korpus->SetRelativeScale3D(Olcham / 100.f);
	Korpus->SetRelativeLocation(FVector(0, 0, Olcham.Z * 0.5f));

	const float R = FMath::Max(Olcham.X, Olcham.Y) * 0.5f + 250.f;
	Halqa->SetRelativeScale3D(FVector(R / 50.f, R / 50.f, 0.06f));   // silindr: 100 sm diametr, 100 sm balandlik
	Halqa->SetRelativeLocation(FVector(0, 0, 4.f));

	const float Tepa = HaqiqiyModel() ? Chegara().Max.Z : Olcham.Z;
	Yorliq->SetText(FText::FromString(D.Qisqa.Get()));
	Yorliq->SetRelativeLocation(FVector(0, 0, Tepa + 250.f));

	ArizaShar->SetRelativeScale3D(FVector(2.2f));
	ArizaShar->SetRelativeLocation(FVector(Olcham.X * 0.5f, -Olcham.Y * 0.5f, Tepa + 150.f));
	ArizaSon->SetText(FText::AsNumber(D.Ariza));
	ArizaSon->SetRelativeLocation(ArizaShar->GetRelativeLocation() + FVector(0, 0, 230.f));

	KameraBelgi->SetRelativeScale3D(FVector(1.6f));
	KameraBelgi->SetRelativeLocation(FVector(-Olcham.X * 0.5f, Olcham.Y * 0.5f, Tepa + 120.f));

	Bo_ya();
}

void ACampusBuilding::SetHaqiqiyModel(AActor* M)
{
	Model = M;
	Korpus->SetVisibility(M == nullptr);
	Korpus->SetCollisionEnabled(M ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	if (M)
	{
		const FBox B = M->GetComponentsBoundingBox(true);
		Olcham = B.GetSize();
		SetActorLocation(FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z));
	}
	SetData(Bino, GetActorLocation(), Olcham);
}

void ACampusBuilding::SetTanlangan(bool b)
{
	bTanlangan = b;
	Bo_ya();
}

void ACampusBuilding::SetQatlamlar(bool bB, bool bK, bool bA)
{
	bBandlik = bB;
	bKamera = bK;
	bAriza = bA;
	Bo_ya();
}

FBox ACampusBuilding::Chegara() const
{
	if (AActor* M = Model.Get()) return M->GetComponentsBoundingBox(true);
	const FVector P = GetActorLocation();
	return FBox(P - FVector(Olcham.X * 0.5f, Olcham.Y * 0.5f, 0.f), P + FVector(Olcham.X * 0.5f, Olcham.Y * 0.5f, Olcham.Z));
}

FLinearColor ACampusBuilding::BandlikRangi() const
{
	if (Bino.Band < 0) return AsosiyRang;
	if (Bino.Band >= 85) return FLinearColor(0.90f, 0.25f, 0.25f);
	if (Bino.Band >= 70) return FLinearColor(0.95f, 0.65f, 0.15f);
	return FLinearColor(0.25f, 0.75f, 0.40f);
}

void ACampusBuilding::Bo_ya()
{
	if (!KorpusMat) KorpusMat = Mat(Korpus);
	if (!HalqaMat) HalqaMat = Mat(Halqa);
	const FLinearColor K = bTanlangan ? TanlanganRang : bBandlik ? BandlikRangi() : AsosiyRang;
	if (KorpusMat) KorpusMat->SetVectorParameterValue(RangParam, K);

	// Haqiqiy model bo'yalmaydi; uning o'rniga halqa tanlov yoki bandlikni ko'rsatadi.
	const bool bHalqa = bTanlangan || (bBandlik && HaqiqiyModel());
	Halqa->SetVisibility(bHalqa);
	if (HalqaMat) HalqaMat->SetVectorParameterValue(RangParam, bTanlangan ? TanlanganRang : BandlikRangi());

	const bool bArizaBor = bAriza && Bino.Ariza > 0;
	ArizaShar->SetVisibility(bArizaBor);
	ArizaSon->SetVisibility(bArizaBor);
	if (UMaterialInstanceDynamic* A = Mat(ArizaShar)) A->SetVectorParameterValue(RangParam, ArizaRang);

	KameraBelgi->SetVisibility(bKamera && Bino.KamOn < Bino.Kam);
	if (UMaterialInstanceDynamic* KB = Mat(KameraBelgi)) KB->SetVectorParameterValue(RangParam, OflaynRang);
}

void ACampusBuilding::Tick(float Dt)
{
	Super::Tick(Dt);
	// Yozuvlar doim kameraga qarab tursin (faqat gorizontal burilish).
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		FVector D = Cam->GetCameraLocation() - Yorliq->GetComponentLocation();
		D.Z = 0.f;
		if (!D.IsNearlyZero())
		{
			const FRotator R(0.f, D.Rotation().Yaw, 0.f);
			Yorliq->SetWorldRotation(R);
			ArizaSon->SetWorldRotation(R);
		}
	}
}
