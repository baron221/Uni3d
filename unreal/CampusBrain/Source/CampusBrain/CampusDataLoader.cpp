#include "CampusDataLoader.h"
#include "CampusBrain.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"

static int32 Butun(const TSharedPtr<FJsonObject>& O, const TCHAR* K, int32 Std)
{
	double V;
	return O->TryGetNumberField(K, V) ? FMath::RoundToInt(V) : Std;
}

static float Son(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
{
	double V;
	return O->TryGetNumberField(K, V) ? (float)V : 0.f;
}

bool FCampusJavob::Oqi(const FString& Matn, FString& Xato)
{
	TSharedPtr<FJsonObject> Ildiz;
	const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Matn);
	if (!FJsonSerializer::Deserialize(R, Ildiz) || !Ildiz.IsValid())
	{
		Xato = TEXT("JSON o'qilmadi");
		return false;
	}

	Binolar.Reset();
	const TSharedPtr<FJsonObject>* Meta;
	if (Ildiz->TryGetObjectField(TEXT("meta"), Meta))
	{
		(*Meta)->TryGetStringField(TEXT("manba"), Manba);
		(*Meta)->TryGetStringField(TEXT("yangilangan"), Yangilangan);
	}
	Ildiz->TryGetStringField(TEXT("izoh"), Izoh);

	const TArray<TSharedPtr<FJsonValue>>* Ro;
	if (!Ildiz->TryGetArrayField(TEXT("binolar"), Ro))
	{
		Xato = TEXT("\"binolar\" ro'yxati yo'q");
		return false;
	}
	for (const TSharedPtr<FJsonValue>& V : *Ro)
	{
		if (!V.IsValid()) continue;
		const TSharedPtr<FJsonObject> O = V->AsObject();
		if (!O.IsValid()) continue;
		FCampusBino B;
		if (!O->TryGetStringField(TEXT("id"), B.Id) || B.Id.IsEmpty()) continue;
		const TSharedPtr<FJsonObject>* M;
		if (O->TryGetObjectField(TEXT("nomi"), M)) B.Nomi.Oqi(*M);
		if (O->TryGetObjectField(TEXT("qisqa"), M)) B.Qisqa.Oqi(*M);
		if (B.Qisqa.Uz.IsEmpty()) B.Qisqa = B.Nomi;
		B.X = Son(O, TEXT("x"));
		B.Y = Son(O, TEXT("y"));
		B.W = FMath::Max(1.f, Son(O, TEXT("w")));
		B.H = FMath::Max(1.f, Son(O, TEXT("h")));
		B.Qavat = FMath::Max(1, Butun(O, TEXT("qavat"), 1));
		B.Aud = Butun(O, TEXT("aud"), 0);
		B.Lab = Butun(O, TEXT("lab"), 0);
		B.Dars = Butun(O, TEXT("dars"), 0);
		B.Ariza = Butun(O, TEXT("ariza"), 0);
		B.Band = Butun(O, TEXT("band"), -1);
		B.Kam = Butun(O, TEXT("kam"), 0);
		B.KamOn = Butun(O, TEXT("kam_on"), B.Kam);
		Binolar.Add(B);
	}
	return true;
}

ACampusDataLoader::ACampusDataLoader()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Ildiz"));
}

void ACampusDataLoader::BeginPlay()
{
	Super::BeginPlay();
	Yukla();
	GetWorldTimerManager().SetTimer(Taymer, this, &ACampusDataLoader::Yukla, FMath::Max(10.f, YangilashSoniya), true);
}

void ACampusDataLoader::Yukla()
{
	if (Manba == ECampusManba::JsonFayl)
	{
		const FString Yol = FPaths::Combine(FPaths::ProjectContentDir(), JsonFayl);
		FString Matn;
		if (FFileHelper::LoadFileToString(Matn, *Yol)) Qabul(Matn, Yol);
		else Xato(FString::Printf(TEXT("fayl topilmadi: %s"), *Yol));
		return;
	}

	FString Url = ApiManzil;
	if (!Url.EndsWith(TEXT("/"))) Url += TEXT("/");
	Url += TEXT("binolar");
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(Url);
	Req->SetVerb(TEXT("GET"));
	Req->SetHeader(TEXT("Accept"), TEXT("application/json"));
	if (!Avtorizatsiya.IsEmpty()) Req->SetHeader(TEXT("Authorization"), Avtorizatsiya);
	Req->SetTimeout(20.f);
	Req->OnProcessRequestComplete().BindUObject(this, &ACampusDataLoader::HttpTayyor);
	Req->ProcessRequest();
}

void ACampusDataLoader::HttpTayyor(FHttpRequestPtr Req, FHttpResponsePtr Res, bool bUlandi)
{
	if (!bUlandi || !Res.IsValid())
	{
		Xato(TEXT("serverga ulanib bo'lmadi"));
		return;
	}
	if (Res->GetResponseCode() < 200 || Res->GetResponseCode() >= 300)
	{
		Xato(FString::Printf(TEXT("server javobi %d"), Res->GetResponseCode()));
		return;
	}
	Qabul(Res->GetContentAsString(), Req.IsValid() ? Req->GetURL() : FString());
}

void ACampusDataLoader::Qabul(const FString& Matn, const FString& Qayerdan)
{
	FCampusJavob J;
	FString Sabab;
	if (!J.Oqi(Matn, Sabab))
	{
		Xato(Sabab);
		return;
	}
	Oxirgi = MoveTemp(J);
	bBor = true;
	bEski = false;
	Vaqt = FDateTime::UtcNow();
	UE_LOG(LogCampus, Log, TEXT("Ma'lumot yuklandi: %d ta bino (%s)"), Oxirgi.Binolar.Num(), *Qayerdan);
	OnYangilandi.Broadcast(Oxirgi);
}

void ACampusDataLoader::Xato(const FString& Sabab)
{
	UE_LOG(LogCampus, Warning, TEXT("Ma'lumot yangilanmadi: %s"), *Sabab);
	bEski = bBor;   // oldingi ma'lumot bor bo'lsa, u endi eski
}
