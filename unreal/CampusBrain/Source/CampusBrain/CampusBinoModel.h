// Bosh bino rejimi: Blender'dan kelgan model (bino.glb), qavatlar va xonalar.
// Model aktyorlari level'ga import qilingan bo'lsa, ularni balandlik bo'yicha qavatlarga ajratadi.
// Xonalar Content/Data/xonalar.json'dan o'qiladi (Tools/blender_unreal_export.py yozadi).
// Model topilmasa, xonalarni oddiy plitalar bilan chizadi (eskiz), boshqaruvni sinash uchun.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusBinoModel.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UInstancedStaticMeshComponent;

// Blender koordinatasidan Unreal'ga o'tish: o'qlar ishorasi va almashishi.
UENUM()
enum class ECampusOqlar : uint8
{
	Avto,             // model chegarasiga qarab o'zi tanlaydi
	X_Y,
	X_MinusY,
	MinusX_Y,
	MinusX_MinusY,
	Y_X,
	Y_MinusX,
	MinusY_X,
	MinusY_MinusX,
};

struct FCampusXona
{
	FString Raqam, Nomi;
	int32 Qavat = 1;
	FBox Chegara = FBox(ForceInit);   // Unreal koordinatasi, sm
	float Maydon = 0.f;               // m2
	bool bTaxminiy = true;            // maydon chegaradan hisoblangan
	int32 Band = -1;                  // bandlik, %; -1 = noma'lum
};

UCLASS()
class CAMPUSBRAIN_API ACampusBinoModel : public AActor
{
	GENERATED_BODY()

public:
	ACampusBinoModel();

	// Content papkasiga nisbatan
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") FString XonalarFayli = TEXT("Data/xonalar.json");
	// Model aktyorlaridan birortasiga shu teg qo'yilsa, faqat shu tegdagilar model hisoblanadi
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") FName ModelTegi = TEXT("BinoModel");
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") ECampusOqlar Oqlar = ECampusOqlar::Avto;
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") FVector Surilish = FVector::ZeroVector;
	// sm; xonalar.json'da qavat_balandligi bo'lsa undan olinadi
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") float QavatBalandligi = 430.f;
	// Nomida shu so'zlar bo'lgan model qismlari tom hisoblanadi (T tugmasi)
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") TArray<FString> TomSozlari = { TEXT("roof"), TEXT("tom"), TEXT("parapet") };
	// Shu nomli aktyorlar model hisoblanmaydi (masalan, bo'sh level'dagi standart pol)
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") TArray<FString> ChetlashNomlar = { TEXT("Floor"), TEXT("SkySphere") };
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") bool bEskiz = true;
	UPROPERTY(EditAnywhere, Category = "Campus|Bino") float YorliqKattaligi = 90.f;

	bool IsTayyor() const { return bTayyor; }
	bool ModelBor() const { return Model.Num() > 0; }
	bool XonalarBor() const { return XonaRoyxat.Num() > 0; }
	bool Namuna() const { return bNamuna; }
	int32 ModelQismlari() const { return Model.Num(); }
	const FString& Holat() const { return HolatMatni; }
	FString OqlarMatni() const;

	int32 QavatlarSoni() const { return QavatSoni; }
	int32 KoringanQavat() const { return Korinish; }   // 0 = hammasi
	void QavatniKorsat(int32 Q);
	void KeyingiQavat(int32 Qadam);
	void TomAlmashtir();
	bool TomKorinadi() const { return bTom; }
	void YorliqlarAlmashtir();
	bool Yorliqlar() const { return bYorliq; }

	const TArray<FCampusXona>& Xonalar() const { return XonaRoyxat; }
	int32 XonaTop(const FString& Raqam) const;          // -1 = yo'q
	int32 XonaNuqtada(const FVector& P) const;          // -1 = yo'q
	void Tanla(int32 I);
	int32 Tanlangan() const { return Tanl; }
	const FCampusXona* TanlanganXona() const { return XonaRoyxat.IsValidIndex(Tanl) ? &XonaRoyxat[Tanl] : nullptr; }

	FBox Chegara() const;
	float QavatSathi(int32 Q) const { return PolSathi + (FMath::Max(Q, 1) - 1) * QavatBalandligi; }
	int32 SathdagiQavat(float Z) const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

private:
	struct FModelQism { TWeakObjectPtr<AActor> A; int32 Qavat = 1; bool bTom = false; };

	void XonalarniOqi();
	void ModelniYigish();
	void OqlarniTanla();
	void XonalarniJoylash();
	void Kor();
	void BelgiQoy();
	FVector Ogir(const FVector& Metr, int32 SX, int32 SY, bool bAlmash) const;
	FVector Ogir(const FVector& Metr) const { return Ogir(Metr, OqX, OqY, bOqAlmash); }
	bool QismKorinadi(int32 Q, bool bTomQism) const;

	UPROPERTY(VisibleAnywhere) USceneComponent* Ildiz;
	UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* EskizPlita;
	UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Belgi[4];
	UPROPERTY(VisibleAnywhere) UTextRenderComponent* BelgiYozuv;
	UPROPERTY() TArray<UTextRenderComponent*> YorliqRoyxat;

	TArray<FModelQism> Model;
	TArray<FCampusXona> XonaRoyxat;
	TArray<FBox> XomChegara;          // Blender, metr
	FBox SahnaXom = FBox(ForceInit);  // Blender, metr
	FBox ModelChegara = FBox(ForceInit);
	float PolSathi = 0.f;
	int32 QavatSoni = 1;
	int32 Korinish = 0;
	bool bTom = true;
	bool bYorliq = true;
	bool bNamuna = false;
	bool bTayyor = false;
	int32 Tanl = -1;
	int32 OqX = 1, OqY = -1;
	bool bOqAlmash = false;
	FString HolatMatni;
};
