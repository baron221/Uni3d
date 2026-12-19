// Sichqoncha va klaviatura: kamera boshqaruvi; bino rejimida qavatlar, xonani tanlash va qidirish,
// kampus rejimida binoni tanlash va qatlamlar.
// Input Mapping fayllari kerak emas: tugmalar to'g'ridan-to'g'ri o'qiladi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CampusPlayerController.generated.h"

class ACampusBuilding;
class ACampusGameMode;
class ACampusPawn;

UCLASS()
class CAMPUSBRAIN_API ACampusPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACampusPlayerController();

	UPROPERTY(EditAnywhere, Category = "Campus|Boshqaruv") float AylanishSezgirligi = 0.25f;
	UPROPERTY(EditAnywhere, Category = "Campus|Boshqaruv") float SiljishSezgirligi = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Campus|Boshqaruv") float KlaviaturaTezligi = 900.f;

	ACampusBuilding* Tanlangan() const { return Bino.Get(); }
	void Tanla(ACampusBuilding* B, bool bUchish);

	// Bino rejimi
	void XonaTanla(int32 I, bool bUchish);
	void QavatTanla(int32 Q);                 // 0 = hammasi
	bool Qidiryapti() const { return bQidiruv; }
	const FString& QidiruvMatni() const { return Qidiruv; }
	const FString& Xabar() const { return XabarMatni; }
	bool XabarBor() const { return XabarVaqt > 0.f; }
	void HudBosildi() { bHudBosildi = true; }   // HUD tugmasi bosilganda sahnani bosish hisoblanmasin

protected:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float Dt) override;

private:
	ACampusGameMode* GM() const;
	ACampusPawn* Kamera() const;
	bool Bosilgan(const FKey& K) const { return WasInputKeyJustPressed(K); }
	bool Ushlangan(const FKey& K) const { return IsInputKeyDown(K); }

	void KampusBoshqaruv(ACampusPawn* K, bool bBosish);
	void BinoBoshqaruv(ACampusPawn* K, bool bBosish, float Dt);
	void QidiruvKlaviatura();
	void XabarBer(const FString& S) { XabarMatni = S; XabarVaqt = 3.f; }

	TWeakObjectPtr<ACampusBuilding> Bino;
	bool bQidiruv = false;
	FString Qidiruv;
	FString XabarMatni;
	float XabarVaqt = 0.f;
	bool bHudBosildi = false;
	FVector2D OldingiJoy = FVector2D::ZeroVector;
	FVector2D BosishJoyi = FVector2D::ZeroVector;
	float Yurilgan = 0.f;
	bool bJoyBor = false;
};
