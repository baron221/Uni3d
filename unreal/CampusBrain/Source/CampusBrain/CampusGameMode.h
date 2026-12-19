// O'yin rejimi: kamera, boshqaruv va interfeysni ulaydi.
// Bino rejimi (odatiy): bosh bino modeli, qavatlar va xonalar (ACampusBinoModel).
// Kampus rejimi: 12 binoli kampus sxemasi, yuklovchi, quruvchi va odamlar oqimi.
// Kerakli aktyorlar sahnada bo'lmasa, o'zi yaratadi, shuning uchun istalgan level'da ishlaydi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CampusGameMode.generated.h"

UENUM()
enum class ECampusRejim : uint8
{
	Bino,     // bosh bino: qavatlar va xonalar
	Kampus,   // kampus sxemasi: binolar, bandlik, odamlar oqimi
};

class ACampusBinoModel;
class ACampusDataLoader;
class ACampusGenerator;
class ACampusPeopleFlow;

// Rejimni Config/DefaultGame.ini'da o'zgartirish mumkin:
// [/Script/CampusBrain.CampusGameMode]
// Rejim=Kampus
UCLASS(Config = Game)
class CAMPUSBRAIN_API ACampusGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACampusGameMode();

	UPROPERTY(EditAnywhere, Config, Category = "Campus") ECampusRejim Rejim = ECampusRejim::Bino;
	bool BinoRejimi() const { return Rejim == ECampusRejim::Bino; }

	ACampusBinoModel* Bino() const { return BinoA; }
	ACampusDataLoader* Loader() const { return LoaderA; }
	ACampusGenerator* Generator() const { return GeneratorA; }
	ACampusPeopleFlow* Odamlar() const { return OdamlarA; }

	// Sahnada yorug'lik bo'lmasa, quyosh va osmon yorug'ligini qo'shish
	UPROPERTY(EditAnywhere, Category = "Campus") bool bYoruglikQoshish = true;

protected:
	virtual void StartPlay() override;

private:
	template <class T> T* TopYokiYarat();
	void Qurildi();
	void BinoTayyor();

	UPROPERTY() ACampusBinoModel* BinoA = nullptr;
	UPROPERTY() ACampusDataLoader* LoaderA = nullptr;
	UPROPERTY() ACampusGenerator* GeneratorA = nullptr;
	UPROPERTY() ACampusPeopleFlow* OdamlarA = nullptr;
	bool bBirinchi = true;
};
