// Ma'lumot yuklovchi: Content/Data/binolar.json fayli yoki REST API (GET {ApiManzil}binolar).
// Har YangilashSoniya soniyada qayta yuklaydi. Xato bo'lsa oxirgi ma'lumot qoladi va "ESKI" belgilanadi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/IHttpRequest.h"
#include "CampusTypes.h"
#include "CampusDataLoader.generated.h"

UENUM()
enum class ECampusManba : uint8
{
	JsonFayl  UMETA(DisplayName = "JSON fayl (sinov)"),
	RestApi   UMETA(DisplayName = "REST API")
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCampusYangilandi, const FCampusJavob&);

UCLASS()
class CAMPUSBRAIN_API ACampusDataLoader : public AActor
{
	GENERATED_BODY()

public:
	ACampusDataLoader();

	UPROPERTY(EditAnywhere, Category = "Campus|Manba")
	ECampusManba Manba = ECampusManba::JsonFayl;

	// Content papkasiga nisbatan yo'l
	UPROPERTY(EditAnywhere, Category = "Campus|Manba")
	FString JsonFayl = TEXT("Data/binolar.json");

	UPROPERTY(EditAnywhere, Category = "Campus|Manba")
	FString ApiManzil = TEXT("http://localhost:8000/api/v1/");

	// Bo'sh bo'lmasa "Authorization" sarlavhasiga qo'yiladi (masalan: Bearer ...)
	UPROPERTY(EditAnywhere, Category = "Campus|Manba")
	FString Avtorizatsiya;

	UPROPERTY(EditAnywhere, Category = "Campus|Manba", meta = (ClampMin = "10"))
	float YangilashSoniya = 300.f;

	FOnCampusYangilandi OnYangilandi;

	bool HasMalumot() const { return bBor; }
	bool IsEski() const { return bEski; }
	const FCampusJavob& Malumot() const { return Oxirgi; }
	FDateTime OxirgiYuklash() const { return Vaqt; }

	UFUNCTION(CallInEditor, Category = "Campus|Manba")
	void Yukla();

protected:
	virtual void BeginPlay() override;

private:
	void Qabul(const FString& Matn, const FString& Qayerdan);
	void Xato(const FString& Sabab);
	void HttpTayyor(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bUlandi);

	FCampusJavob Oxirgi;
	bool bBor = false;
	bool bEski = false;
	FDateTime Vaqt;
	FTimerHandle Taymer;
};
