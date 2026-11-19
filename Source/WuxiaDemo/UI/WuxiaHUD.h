#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "WuxiaHUD.generated.h"

class UFont;
class UTexture2D;
class AWuxiaPlayerController;
class AWuxiaCharacter;
class AWuxiaTrialDirector;
class AWuxiaMarketErrand;

UCLASS()
class WUXIADEMO_API AWuxiaHUD : public AHUD
{
    GENERATED_BODY()

public:
    AWuxiaHUD();
    virtual void DrawHUD() override;
    void Click(FVector2D Position);

private:
    enum class Align { Left, Center, Right };
    UPROPERTY() TObjectPtr<UFont> SongFont;
    UPROPERTY() TObjectPtr<UTexture2D> Lacquer;
    UPROPERTY() TObjectPtr<UTexture2D> Paper;

    FBox2D RestartBox, ResumeBox;
    bool bMenu = false, bCanResume = false;
    float Unit = 1.f, Width = 1440.f, Height = 900.f;

    void Label(const FString& Text, float X, float Y, float Size, FLinearColor Color, Align Alignment = Align::Left);
    float Measure(const FString& Text, float Size) const;
    void TextLines(const FString& Text, float X, float Y, float MaxWidth, float Size, float Leading, FLinearColor Color);
    void Fill(float X, float Y, float W, float H, FLinearColor Color);
    void Rule(float X, float Y, float EndX, float EndY, FLinearColor Color, float Thickness = 1.f);
    void Panel(float X, float Y, float W, float H, bool bPaper = false);
    void Bar(float X, float Y, float W, float H, float Fraction, FLinearColor Color);
    void Plaque(const FString& Text, float CenterX, float Y, float Size, FLinearColor TextColor);
    void DrawVitals(const AWuxiaCharacter& Hero, const AWuxiaTrialDirector* Trial, bool bMarket);
    void DrawJournal(const AWuxiaTrialDirector* Trial, const AWuxiaMarketErrand* Errand);
    void DrawWorldHints(AWuxiaPlayerController& PC, const AWuxiaCharacter& Hero, const AWuxiaMarketErrand* Errand);
    void DrawControls(const AWuxiaCharacter& Hero, const AWuxiaMarketErrand* Errand);
    void DrawDialogue(const AWuxiaMarketErrand& Errand, const FString& Dialogue);
    void DrawMenu(const AWuxiaPlayerController& PC, const AWuxiaTrialDirector* Trial);
    FBox2D Button(const FString& Text, float X, float Y, float W, float H, bool bPrimary);
};
