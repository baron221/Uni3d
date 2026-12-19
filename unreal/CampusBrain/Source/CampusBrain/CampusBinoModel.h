// Bosh bino rejimi: Blender'dan kelgan model (bino.glb), qavatlar va xonalar.
// Model aktyorlari level'ga import qilingan bo'lsa, ularni balandlik bo'yicha qavatlarga ajratadi.
// Xonalar Content/Data/xonalar.json'dan o'qiladi (Tools/blender_unreal_export.py yozadi).
// Model topilmasa, xonalarni oddiy plitalar bilan chizadi (eskiz), boshqaruvni sinash uchun.
// Xonalarning holati (bandlik, joriy dars) dashboard API'sidan olinadi: GET {ApiManzil}xonalar,
// har ApiYangilashSoniya soniyada. API ishlamasa oxirgi ma'lumot qoladi va "eski" deb belgilanadi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/IHttpRequest.h"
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
	// API'dan (dashboard: GET /api/v1/xonalar)
	bool bApiHolat = false;           // shu xona uchun API javobi kelganmi
	bool bHozirBand = false;          // hozir dars bormi
	FString JoriyDars;                // "Pedagogika, FM2 (10:00-11:20)"; bo'sh = dars yo'q
	FString KeyingiDars;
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

	// Dashboard API'si: xonalar holati (bandlik, joriy dars). O'chirilsa faqat xonalar.json'dagi "band" ishlatiladi.
	UPROPERTY(EditAnywhere, Category = "Campus|API") bool bApidanOqish = true;
	UPROPERTY(EditAnywhere, Category = "Campus|API") FString ApiManzil = TEXT("http://localhost:8000/api/v1/");
	// Bo'sh bo'lmasa "Authorization" sarlavhasiga qo'yiladi (masalan: Bearer ...)
	UPROPERTY(EditAnywhere, Category = "Campus|API") FString Avtorizatsiya;
	UPROPERTY(EditAnywhere, Category = "Campus|API", meta = (ClampMin = "10")) float ApiYangilashSoniya = 60.f;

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

	// API holati: hali javob yo'q / yangi / eski (oxirgi so'rov xato bo'ldi)
	bool ApiYoqilgan() const { return bApidanOqish; }
	bool ApiMalumotBor() const { return bApiBor; }
	bool ApiEski() const { return bApiEski; }
	FDateTime ApiOxirgiYuklash() const { return ApiVaqt; }
	void HolatniYukla();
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
	void ApiTayyor(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bUlandi);
	bool ApiJavobiniOqi(const FString& Matn, FString& Sabab);
	void ApiXato(const FString& Sabab);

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
	bool bApiBor = false;
	bool bApiEski = false;
	FDateTime ApiVaqt;
	FTimerHandle ApiTaymer;
};
