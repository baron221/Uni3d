#include "CampusPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

ACampusPawn::ACampusPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Ildiz = CreateDefaultSubobject<USceneComponent>(TEXT("Ildiz"));
	RootComponent = Ildiz;
	Qol = CreateDefaultSubobject<USpringArmComponent>(TEXT("Qol"));
	Qol->SetupAttachment(Ildiz);
	Qol->bDoCollisionTest = false;
	Qol->bEnableCameraLag = false;
	Qol->bUsePawnControlRotation = false;
	Kamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Kamera->SetupAttachment(Qol, USpringArmComponent::SocketName);
	Kamera->SetFieldOfView(50.f);
}

void ACampusPawn::Aylantir(float DYaw, float DPitch)
{
	YawN += DYaw;
	PitchN = FMath::Clamp(PitchN + DPitch, MinBurchak, MaxBurchak);
	Faollik();
}

void ACampusPawn::Siljit(float OngGa, float OldinGa)
{
	const FRotator R(0.f, YawN, 0.f);
	const float K = MasofaN * 0.0015f;   // uzoqda tezroq
	NuqtaN += (R.RotateVector(FVector::RightVector) * OngGa + R.RotateVector(FVector::ForwardVector) * OldinGa) * K;
	Faollik();
}

void ACampusPawn::Yaqinlashtir(float Qadam)
{
	MasofaN = FMath::Clamp(MasofaN * FMath::Pow(0.88f, Qadam), MinMasofa, MaxMasofa);
	Faollik();
}

void ACampusPawn::SetHome(const FBox& B)
{
	UyNuqta = FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z);
	UyMasofa = FMath::Clamp((float)B.GetSize().Size2D() * 1.1f, MinMasofa, MaxMasofa);
	ResetView();
}

void ACampusPawn::FlyTo(const FBox& B)
{
	NuqtaN = FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z + B.GetSize().Z * 0.4f);
	MasofaN = FMath::Clamp((float)B.GetSize().Size() * 2.2f, MinMasofa, MaxMasofa);
	Faollik();
}

void ACampusPawn::ResetView()
{
	NuqtaN = UyNuqta;
	MasofaN = UyMasofa;
	YawN = 35.f;
	PitchN = -40.f;
	Faollik();
}

void ACampusPawn::Tick(float Dt)
{
	Super::Tick(Dt);
	BoshVaqt += Dt;
	if (bAvto || BoshVaqt > BoshTurishSoniya) YawN += AvtoAylanish * Dt;

	Nuqta = FMath::VInterpTo(Nuqta, NuqtaN, Dt, Silliqlik);
	Masofa = FMath::FInterpTo(Masofa, MasofaN, Dt, Silliqlik);
	Yaw = FMath::FInterpTo(Yaw, YawN, Dt, Silliqlik);
	Pitch = FMath::FInterpTo(Pitch, PitchN, Dt, Silliqlik);

	SetActorLocation(Nuqta);
	Qol->TargetArmLength = Masofa;
	Qol->SetWorldRotation(FRotator(Pitch, Yaw, 0.f));
}
