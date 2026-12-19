#include "CampusGameMode.h"
#include "CampusBinoModel.h"
#include "CampusDataLoader.h"
#include "CampusGenerator.h"
#include "CampusHUD.h"
#include "CampusPawn.h"
#include "CampusPeopleFlow.h"
#include "CampusPlayerController.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ACampusGameMode::ACampusGameMode()
{
	DefaultPawnClass = ACampusPawn::StaticClass();
	PlayerControllerClass = ACampusPlayerController::StaticClass();
	HUDClass = ACampusHUD::StaticClass();
}

template <class T>
T* ACampusGameMode::TopYokiYarat()
{
	for (TActorIterator<T> It(GetWorld()); It; ++It) return *It;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return GetWorld()->SpawnActor<T>(T::StaticClass(), FTransform::Identity, P);
}

void ACampusGameMode::StartPlay()
{
	// Super::StartPlay barcha aktyorlarda BeginPlay'ni ishga tushiradi; keyin yaratilganlar darhol boshlanadi.
	Super::StartPlay();

	if (bYoruglikQoshish)
	{
		bool bQuyosh = false, bOsmon = false;
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) bQuyosh = true;
		for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It) bOsmon = true;
		if (!bQuyosh)
			if (ADirectionalLight* Q = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-50.f, 40.f, 0.f)))
			{
				Q->GetLightComponent()->SetMobility(EComponentMobility::Movable);
				Q->GetLightComponent()->SetIntensity(6.f);
			}
		if (!bOsmon)
			if (ASkyLight* O = GetWorld()->SpawnActor<ASkyLight>())
			{
				O->GetLightComponent()->SetMobility(EComponentMobility::Movable);
				O->GetLightComponent()->SetIntensity(1.f);
				O->GetLightComponent()->RecaptureSky();
			}
	}

	if (BinoRejimi())
	{
		BinoA = TopYokiYarat<ACampusBinoModel>();
		BinoTayyor();
		return;
	}

	// Avval quruvchi va odamlar, keyin yuklovchi: birinchi ma'lumot kelganda hammasi tayyor bo'lsin.
	GeneratorA = TopYokiYarat<ACampusGenerator>();
	OdamlarA = TopYokiYarat<ACampusPeopleFlow>();
	GeneratorA->OnQurildi.AddUObject(this, &ACampusGameMode::Qurildi);

	LoaderA = TopYokiYarat<ACampusDataLoader>();
	LoaderA->OnYangilandi.AddUObject(GeneratorA, &ACampusGenerator::Apply);
	if (LoaderA->HasMalumot()) GeneratorA->Apply(LoaderA->Malumot());   // yuklovchi oldinroq ishlagan bo'lsa
}

void ACampusGameMode::Qurildi()
{
	if (OdamlarA) OdamlarA->Rebuild(GeneratorA);
	if (!bBirinchi) return;
	bBirinchi = false;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		if (APlayerController* PC = It->Get())
			if (ACampusPawn* K = Cast<ACampusPawn>(PC->GetPawn())) K->SetHome(GeneratorA->KampusChegarasi());
}

void ACampusGameMode::BinoTayyor()
{
	if (!BinoA) return;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		if (APlayerController* PC = It->Get())
			if (ACampusPawn* K = Cast<ACampusPawn>(PC->GetPawn()))
			{
				K->MinMasofa = 400.f;   // xona ichiga yaqin borish uchun
				K->SetHome(BinoA->Chegara());
			}
}
