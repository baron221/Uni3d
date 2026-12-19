// Kampus quruvchi: binolar.json'dagi joylashuv bo'yicha binolarni qo'yadi, yerni yaratadi.
// Haqiqiy (Blender) model sahnada bo'lsa, binolar unga ulanadi: aktyor Tags'ida bino id'si (b1, b2 ...)
// yoki NomMosliklari jadvali orqali. Shunda quti o'rniga model ko'rinadi, ma'lumot o'sha binoga ulanadi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusTypes.h"
#include "CampusGenerator.generated.h"

class ACampusBuilding;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE(FOnCampusQurildi);

UCLASS()
class CAMPUSBRAIN_API ACampusGenerator : public AActor
{
	GENERATED_BODY()

public:
	ACampusGenerator();

	// Xaritadagi 1 birlik necha sm bo'ladi (veb MVP xaritasi: 1 px = 0.25 m)
	UPROPERTY(EditAnywhere, Category = "Campus|Joylashuv")
	float SmBirlikka = 25.f;

	UPROPERTY(EditAnywhere, Category = "Campus|Joylashuv")
	float QavatBalandligi = 360.f;

	// Haqiqiy modeldan foydalanish. O'chirilsa, faqat qutilar.
	UPROPERTY(EditAnywhere, Category = "Campus|Haqiqiy model")
	bool bHaqiqiyModel = true;

	// Model obyekti nomi (yoki teg) -> bino id. Masalan: "Korpus_A" -> "b1".
	UPROPERTY(EditAnywhere, Category = "Campus|Haqiqiy model")
	TMap<FString, FString> NomMosliklari;

	// Haqiqiy model topilsa, yer va qutilar o'rniga faqat model ishlatiladi
	UPROPERTY(EditAnywhere, Category = "Campus|Haqiqiy model")
	bool bModelBorBolsaYerniYashir = true;

	void Apply(const FCampusJavob& J);

	const TArray<ACampusBuilding*>& Binolar() const { return Royxat; }
	ACampusBuilding* BinoTop(const AActor* A) const;
	ACampusBuilding* BinoById(const FString& Id) const;
	FBox KampusChegarasi() const { return Chegara; }

	void SetQatlamlar(bool bBandlik, bool bKamera, bool bAriza);
	bool Bandlik() const { return bBandlik; }
	bool Kamera() const { return bKamera; }
	bool Ariza() const { return bAriza; }

	FOnCampusQurildi OnQurildi;     // binolar ro'yxati o'zgardi (qo'shildi/o'chirildi)
	FOnCampusQurildi OnYangilandi;  // faqat raqamlar yangilandi

private:
	AActor* ModelTop(const FString& Id) const;
	static FString Toza(FString S);

	UPROPERTY(VisibleAnywhere) USceneComponent* Ildiz;
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Yer;
	UPROPERTY() TArray<ACampusBuilding*> Royxat;

	FBox Chegara = FBox(FVector(-5000), FVector(5000));
	bool bBandlik = false, bKamera = true, bAriza = true;
};
