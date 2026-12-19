// O'zbekcha interfeys (Canvas bilan chiziladi, UMG fayli kerak emas):
// yuqori panel (nom, Toshkent vaqti, sana, ma'lumot holati), o'ngda bino paneli, pastda yordam qatori.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CampusHUD.generated.h"

class UFont;

UCLASS()
class CAMPUSBRAIN_API ACampusHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;

private:
	void BinoHUD(class ACampusGameMode* G, float TepaH);
	void Matn(const FString& S, float X, float Y, const FLinearColor& Rang, float Kattalik = 1.f, UFont* Shrift = nullptr);
	void Panel(float X, float Y, float W, float H, const FLinearColor& Rang);
	float K = 1.f;   // ekran o'lchamiga moslash
};
