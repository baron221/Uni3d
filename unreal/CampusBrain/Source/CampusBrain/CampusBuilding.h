// Bitta bino: oddiy quti (yoki haqiqiy model), nom yozuvi, ariza va kamera belgilari, tanlash halqasi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusTypes.h"
#include "CampusBuilding.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

UCLASS()
class CAMPUSBRAIN_API ACampusBuilding : public AActor
{
	GENERATED_BODY()

public:
	ACampusBuilding();

	// Ma'lumot va o'lchamlar. Markaz va O'lcham santimetrda (Unreal birligi).
	void SetData(const FCampusBino& D, const FVector& Markaz, const FVector& Olcham);
	const FCampusBino& Data() const { return Bino; }

	// Haqiqiy model (Blender'dan). Berilsa, quti yashiriladi.
	void SetHaqiqiyModel(AActor* Model);
	AActor* HaqiqiyModel() const { return Model.Get(); }

	void SetTanlangan(bool b);
	void SetQatlamlar(bool bBandlik, bool bKamera, bool bAriza);

	// Yerdagi chegarasi (tanlash, kamera va yo'laklar uchun)
	FBox Chegara() const;

protected:
	virtual void Tick(float Dt) override;

private:
	void Bo_ya();
	FLinearColor BandlikRangi() const;
	UMaterialInstanceDynamic* Mat(UStaticMeshComponent* C);

	UPROPERTY(VisibleAnywhere) USceneComponent* Ildiz;
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Korpus;
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Halqa;
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* ArizaShar;
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* KameraBelgi;
	UPROPERTY(VisibleAnywhere) UTextRenderComponent* Yorliq;
	UPROPERTY(VisibleAnywhere) UTextRenderComponent* ArizaSon;

	UPROPERTY() UMaterialInstanceDynamic* KorpusMat = nullptr;
	UPROPERTY() UMaterialInstanceDynamic* HalqaMat = nullptr;

	TWeakObjectPtr<AActor> Model;
	FCampusBino Bino;
	FVector Olcham = FVector(1000, 1000, 1000);
	bool bTanlangan = false, bBandlik = false, bKamera = true, bAriza = true;
};
