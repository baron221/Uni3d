// Ma'lumot tuzilmalari. binolar.json formati veb MVP (mvp/data/binolar.json) bilan bir xil.
#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

struct FCampusMatn
{
	FString Uz, Ru, En;

	FString Get(const FString& Til = TEXT("uz")) const
	{
		const FString& V = Til == TEXT("ru") ? Ru : Til == TEXT("en") ? En : Uz;
		return V.IsEmpty() ? Uz : V;
	}
	void Oqi(const TSharedPtr<FJsonObject>& O)
	{
		if (!O.IsValid()) return;
		O->TryGetStringField(TEXT("uz"), Uz);
		O->TryGetStringField(TEXT("ru"), Ru);
		O->TryGetStringField(TEXT("en"), En);
	}
};

struct FCampusBino
{
	FString Id;
	FCampusMatn Nomi, Qisqa;
	float X = 0, Y = 0, W = 0, H = 0;     // bosh reja (xarita) koordinatalari
	int32 Qavat = 1, Aud = 0, Lab = 0, Dars = 0, Ariza = 0;
	int32 Band = -1;                       // bandlik, %; -1 = noma'lum
	int32 Kam = 0, KamOn = 0;              // kameralar: jami va ishlayotgani
};

struct FCampusJavob
{
	FString Manba, Yangilangan, Izoh;
	TArray<FCampusBino> Binolar;

	// JSON matnini o'qiydi. Xato bo'lsa false.
	bool Oqi(const FString& Matn, FString& Xato);
};
