// Orbit kamera: nuqta atrofida aylanish, siljitish, yaqinlashtirish, binoga "uchib borish".
// Bo'sh turganda (90 s) o'zi sekin aylanadi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CampusPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

UCLASS()
class CAMPUSBRAIN_API ACampusPawn : public APawn
{
	GENERATED_BODY()

public:
	ACampusPawn();

	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float MinMasofa = 1500.f;
	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float MaxMasofa = 60000.f;
	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float MinBurchak = -85.f;
	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float MaxBurchak = -10.f;
	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float Silliqlik = 6.f;
	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float AvtoAylanish = 4.f;   // gradus/s
	UPROPERTY(EditAnywhere, Category = "Campus|Kamera") float BoshTurishSoniya = 90.f;

	void Aylantir(float DYaw, float DPitch);
	void Siljit(float OngGa, float OldinGa);        // ekran bo'yicha, masofaga moslab
	void Yaqinlashtir(float Qadam);                 // + yaqin, - uzoq
	void SetHome(const FBox& B);
	void FlyTo(const FBox& B);
	void ResetView();
	void SetBalandlik(float Z) { NuqtaN.Z = Z; Faollik(); }
	void AvtoAlmashtir() { bAvto = !bAvto; }
	bool Avto() const { return bAvto; }
	void Faollik() { BoshVaqt = 0.f; }

protected:
	virtual void Tick(float Dt) override;

private:
	UPROPERTY(VisibleAnywhere) USceneComponent* Ildiz;
	UPROPERTY(VisibleAnywhere) USpringArmComponent* Qol;
	UPROPERTY(VisibleAnywhere) UCameraComponent* Kamera;

	FVector Nuqta = FVector::ZeroVector, NuqtaN = FVector::ZeroVector;
	float Yaw = 35.f, YawN = 35.f;
	float Pitch = -40.f, PitchN = -40.f;
	float Masofa = 20000.f, MasofaN = 20000.f;

	FVector UyNuqta = FVector::ZeroVector;
	float UyMasofa = 20000.f;
	bool bAvto = false;
	float BoshVaqt = 0.f;
};
