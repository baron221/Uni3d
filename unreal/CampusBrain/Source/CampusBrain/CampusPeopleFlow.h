// "Odamlar oqimi" namoyishi (sinov): kichik figuralar binolar orasida yo'laklar bo'ylab yuradi.
// Yo'laklar avtomatik quriladi: binolarni kesib o'tmaydigan asosiy ko'cha va har bir binodan unga
// tushadigan yo'lak. NavMesh kerak emas. Figuralar bitta Instanced Static Mesh bilan chiziladi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusPeopleFlow.generated.h"

class ACampusGenerator;
class ACampusBuilding;
class UInstancedStaticMeshComponent;

UCLASS()
class CAMPUSBRAIN_API ACampusPeopleFlow : public AActor
{
	GENERATED_BODY()

public:
	ACampusPeopleFlow();

	UPROPERTY(EditAnywhere, Category = "Campus|Odamlar", meta = (ClampMin = "0", ClampMax = "2000"))
	int32 Soni = 90;

	UPROPERTY(EditAnywhere, Category = "Campus|Odamlar")
	float YurishTezligi = 140.f;      // sm/s

	UPROPERTY(EditAnywhere, Category = "Campus|Odamlar")
	float Tezlashtirish = 5.f;        // namoyish uchun

	UPROPERTY(EditAnywhere, Category = "Campus|Odamlar")
	FVector2D IchkaridaSoniya = FVector2D(2.f, 10.f);

	UPROPERTY(EditAnywhere, Category = "Campus|Odamlar")
	float YolakEni = 300.f;

	UPROPERTY(EditAnywhere, Category = "Campus|Odamlar")
	bool bYolaklarniChizish = true;

	void Rebuild(ACampusGenerator* G);

protected:
	virtual void Tick(float Dt) override;

private:
	struct FKirish
	{
		TWeakObjectPtr<ACampusBuilding> Bino;
		TArray<FVector> Yol;   // eshikdan asosiy ko'chagacha (Z = 0)
		float Vazn = 1.f;
	};
	struct FAgent
	{
		TArray<FVector> Yol;
		int32 I = 0;
		float Tezlik = 140.f;
		float Kutish = 0.f;
		int32 Qayerda = 0;
		FVector Siljish = FVector::ZeroVector;
		FVector Joy = FVector::ZeroVector;
		FRotator Burilish = FRotator::ZeroRotator;
	};

	float KochaTop(const TArray<FBox2D>& R, const FBox& C);
	float YolakX(const FBox2D& R, float EshikY, const TArray<FBox2D>& Rs, int32 Oz) const;
	float YonYolakX(const FBox2D& R, float YY, const TArray<FBox2D>& Rs, int32 Oz) const;
	void Segment(const FVector& A, const FVector& B, float En);
	int32 Tanla(int32 Istisno);
	void YangiSafar(FAgent& A);
	void Qoy(int32 i, const FAgent& A, bool bKorinadi);

	UPROPERTY(VisibleAnywhere) USceneComponent* Ildiz;
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Odamlar;
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* Yolaklar;

	TArray<FKirish> Kirishlar;
	TArray<FAgent> Agentlar;
	float KochaY = 0.f;
	float KochaJoyi = 0.f;
	FRandomStream Tasodif;
};
