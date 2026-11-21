#include "UI/WuxiaHUD.h"

#include "Characters/WuxiaCharacter.h"
#include "Characters/WuxiaSupportComponents.h"
#include "Combat/WuxiaAttributes.h"
#include "Core/WuxiaPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Market/WuxiaMarketErrand.h"
#include "Trial/WuxiaTrialDirector.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FLinearColor Ivory = FLinearColor(FColor(247,232,195));
const FLinearColor Reed = FLinearColor(FColor(208,193,155));
const FLinearColor Brass = FLinearColor(FColor(195,151,81));
const FLinearColor QuietBrass = FLinearColor(FColor(136,105,59));
const FLinearColor Cinnabar = FLinearColor(FColor(169,67,51));
const FLinearColor Celadon = FLinearColor(FColor(77,151,127));
const FLinearColor Ink = FLinearColor(FColor(47,35,24));
const FLinearColor SealInk = FLinearColor(FColor(125,45,33));
const FLinearColor PaleInk = FLinearColor(FColor(112,88,58));

FString FormatTrialTime(double ElapsedSeconds)
{
    const int32 Seconds = FMath::FloorToInt32(ElapsedSeconds);
    return FString::Printf(TEXT("%02d:%02d"), Seconds/60, Seconds%60);
}

FString LocationName(const AWuxiaTrialDirector* Trial, bool bMarket)
{
    if (bMarket) return TEXT("雨歇集市");
    if (!Trial || Trial->LocationTitle == TEXT("BAMBOO COURTYARD")) return TEXT("竹庭试剑");
    if (Trial->LocationTitle == TEXT("ANCIENT MARKET")) return TEXT("古代集市");
    return Trial->LocationTitle;
}
}

AWuxiaHUD::AWuxiaHUD()
{
    static ConstructorHelpers::FObjectFinderOptional<UFont> FontAsset(TEXT("/Game/Wuxia/UI/F_JianghuSong_Font.F_JianghuSong_Font"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> LacquerAsset(TEXT("/Game/Wuxia/UI/T_JianghuLacquer.T_JianghuLacquer"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> PaperAsset(TEXT("/Game/Wuxia/UI/T_JianghuPaper.T_JianghuPaper"));
    SongFont = FontAsset.Get();
    Lacquer = LacquerAsset.Get();
    Paper = PaperAsset.Get();
}

float AWuxiaHUD::Measure(const FString& Text, float Size) const
{
    float W = 0.f, H = 0.f;
    GetTextSize(Text, W, H, SongFont ? SongFont.Get() : GEngine->GetMediumFont(), Size);
    return W;
}

void AWuxiaHUD::Label(const FString& Text, float X, float Y, float Size, FLinearColor Color, Align Alignment)
{
    if (Text.IsEmpty()) return;
    if (Alignment != Align::Left)
        X -= Measure(Text,Size) * (Alignment == Align::Center ? .5f : 1.f);
    DrawText(Text, Color, X*Unit, Y*Unit, SongFont ? SongFont.Get() : GEngine->GetMediumFont(), Size*Unit, false);
}

void AWuxiaHUD::TextLines(const FString& Text, float X, float Y, float MaxWidth, float Size, float Leading, FLinearColor Color)
{
    FString Line;
    for (TCHAR Ch : Text)
    {
        if (Ch == TCHAR('\n'))
        {
            Label(Line,X,Y,Size,Color);
            Y += Leading;
            Line.Reset();
            continue;
        }
        FString Next = Line;
        Next.AppendChar(Ch);
        if (!Line.IsEmpty() && Measure(Next,Size) > MaxWidth)
        {
            Label(Line,X,Y,Size,Color);
            Y += Leading;
            Line.Reset();
        }
        Line.AppendChar(Ch);
    }
    Label(Line,X,Y,Size,Color);
}

void AWuxiaHUD::Fill(float X, float Y, float W, float H, FLinearColor Color)
{
    DrawRect(Color,X*Unit,Y*Unit,W*Unit,H*Unit);
}

void AWuxiaHUD::Rule(float X, float Y, float EndX, float EndY, FLinearColor Color, float Thickness)
{
    DrawLine(X*Unit,Y*Unit,EndX*Unit,EndY*Unit,Color,FMath::Max(1.f,Thickness*Unit));
}

void AWuxiaHUD::Panel(float X, float Y, float W, float H, bool bPaper)
{
    UTexture2D* Texture = bPaper ? Paper.Get() : Lacquer.Get();
    Fill(X,Y,W,H,bPaper ? FLinearColor(.73f,.62f,.40f,.99f) : FLinearColor(.011f,.017f,.015f,.91f));
    if (Texture)
        DrawTexture(Texture,X*Unit,Y*Unit,W*Unit,H*Unit,0,0,1,1,FLinearColor(1,1,1,bPaper ? .98f : .92f));
    const FLinearColor Frame = bPaper ? PaleInk : QuietBrass;
    const FLinearColor Corner = bPaper ? SealInk : Brass;
    Rule(X,Y,X+W,Y,Frame); Rule(X,Y+H,X+W,Y+H,Frame);
    Rule(X,Y,X,Y+H,Frame); Rule(X+W,Y,X+W,Y+H,Frame);
    // Small stepped corners echo the frames of a wooden lattice window.
    for (float XS : {-1.f,1.f})
    for (float YS : {-1.f,1.f})
    {
        const float A = X+(XS>0 ? 5.f : W-5.f);
        const float B = Y+(YS>0 ? 5.f : H-5.f);
        Rule(A,B,A+XS*13.f,B,Corner);
        Rule(A,B,A,B+YS*13.f,Corner);
        Rule(A+XS*5.f,B+YS*5.f,A+XS*10.f,B+YS*5.f,Corner);
    }
}

void AWuxiaHUD::Bar(float X, float Y, float W, float H, float Fraction, FLinearColor Color)
{
    Fill(X,Y,W,H,FLinearColor(.009f,.011f,.010f,1.f));
    const float Length = (W-4)*FMath::Clamp(Fraction,0.f,1.f);
    if (Length>0) {
        Fill(X+2,Y+2,Length,H-4,Color);
        Rule(X+2,Y+2,X+2+Length,Y+2,FLinearColor::LerpUsingHSV(Color,Ivory,.28f));
    }
    Rule(X,Y+H,X+W,Y+H,QuietBrass);
}

void AWuxiaHUD::Plaque(const FString& Text, float CenterX, float Y, float Size, FLinearColor TextColor)
{
    const float W = Measure(Text,Size)+30;
    const float X = CenterX-W*.5f;
    Fill(X,Y,W,31,FLinearColor(.017f,.023f,.020f,.94f));
    Rule(X,Y+31,X+W,Y+31,QuietBrass);
    Label(Text,CenterX,Y+5,Size,TextColor,Align::Center);
}

void AWuxiaHUD::DrawVitals(const AWuxiaCharacter& Hero, const AWuxiaTrialDirector* Trial, bool bMarket)
{
    constexpr float X = 28, Y = 25, W = 336;
    Panel(X,Y,W,123);
    Fill(X+15,Y+14,39,39,SealInk);
    Rule(X+19,Y+18,X+50,Y+18,Brass);
    Rule(X+19,Y+49,X+50,Y+49,Brass);
    Label(TEXT("侠"),X+34.5f,Y+18,1.07f,Ivory,Align::Center);
    const FString Location = LocationName(Trial,bMarket);
    Label(Location,X+68,Y+16,FMath::Min(1.17f,1.17f*244.f/FMath::Max(Measure(Location,1.17f),1.f)),Ivory);
    Rule(X+68,Y+52,X+317,Y+52,QuietBrass);

    Label(TEXT("气血"),X+17,Y+64,.67f,Ivory);
    Bar(X+68,Y+70,203,12,Hero.Attributes->HealthFraction(),Cinnabar);
    Label(FString::Printf(TEXT("%.0f"),Hero.Attributes->Health()),X+316,Y+63,.72f,Ivory,Align::Right);
    Label(TEXT("内力"),X+17,Y+90,.67f,Ivory);
    const float Energy = Hero.Attributes->Energy();
    Bar(X+68,Y+95,203,12,Energy/float(Hero.Attributes->Rules.MaxEnergy),Celadon);
    Label(FString::Printf(TEXT("%.0f"),Energy),X+316,Y+89,.72f,Ivory,Align::Right);
}

void AWuxiaHUD::DrawJournal(const AWuxiaTrialDirector* Trial, const AWuxiaMarketErrand* Errand)
{
    constexpr float W = 322;
    const float X = Width-W-28;
    if (Trial)
    {
        Panel(X,25,W,75);
        Label(TEXT("试剑"),X+19,37,.93f,Ivory);
        const bool bRunning = Trial->State.Phase == wuxia::TrialPhase::Running;
        Rule(X+77,51,X+W-(bRunning ? 91 : 19),51,QuietBrass);
        if (bRunning)
            Label(FormatTrialTime(Trial->GetElapsedSeconds()),X+W-19,42,.72f,Reed,Align::Right);
        TextLines(Trial->Objective(),X+19,66,W-38,.69f,22,Reed);
    }
    if (Errand)
    {
        const float Y = Trial ? 112 : 25;
        Panel(X,Y,W,74);
        const bool bDone = Errand->Stage == EMarketErrandStage::Complete;
        Label(bDone ? TEXT("茶包已归还") : TEXT("遗失的茶包"),X+19,Y+12,.91f,Ivory);
        TextLines(Errand->Objective(),X+19,Y+43,W-37,.69f,20,Reed);
    }
}

void AWuxiaHUD::DrawWorldHints(AWuxiaPlayerController& PC, const AWuxiaCharacter& Hero, const AWuxiaMarketErrand* Errand)
{
    auto Project = [&](const FVector& Point, FVector2D& Screen) {
        if (!PC.ProjectWorldLocationToScreen(Point,Screen)) return false;
        Screen /= Unit;
        return Screen.X>90 && Screen.X<Width-90 && Screen.Y>130 && Screen.Y<Height-185;
    };
    FVector2D Screen;
    if (const auto* Waypoint = Errand ? Errand->Waypoint() : nullptr)
    {
        if (Project(Waypoint->GetActorLocation()+FVector(0,0,148),Screen))
        {
            const float Distance = FVector::Dist2D(Hero.GetActorLocation(),Waypoint->GetActorLocation());
            const FString Marker = FString::Printf(TEXT("%s  %.0f 米"),
                Waypoint==Errand ? TEXT("茶摊掌柜") : TEXT("茶包"),Distance*.01f);
            Plaque(Marker,Screen.X,Screen.Y-11,.69f,Ivory);
        }
    }
    for (TActorIterator<AWuxiaCharacter> It(GetWorld()); It; ++It)
    {
        const float Charge = It->HeavyWindupProgress();
        if (Charge<0 || FVector::DistSquared2D(It->GetActorLocation(),Hero.GetActorLocation())>FMath::Square(1000.f)) continue;
        if (Project(It->GetActorLocation()+FVector(0,0,159),Screen))
        {
            Plaque(TEXT("重斩蓄势"),Screen.X,Screen.Y-47,.75f,Ivory);
            Bar(Screen.X-55,Screen.Y-18,110,8,Charge,Cinnabar);
        }
    }
    if (const auto* Target = Hero.Targeting->Target.Get())
    {
        if (Project(Target->GetActorLocation()+FVector(0,0,120),Screen))
        {
            Bar(Screen.X-55,Screen.Y,110,9,Target->Attributes->HealthFraction(),Cinnabar);
            Label(TEXT("锁定"),Screen.X,Screen.Y+12,.58f,Reed,Align::Center);
        }
    }
}

void AWuxiaHUD::DrawControls(const AWuxiaCharacter& Hero, const AWuxiaMarketErrand* Errand)
{
    const float Y = Height-75;
    Panel(28,Y,555,50);
    Label(TEXT("WASD 行走   Shift 奔跑   鼠标 转视角   滚轮 远近"),44,Y+4,.70f,Reed);
    Label(TEXT("左键 出剑   右键 格挡   空格 闪避   Tab 锁定   E 交互   Esc 暂停"),44,Y+25,.70f,Reed);

    const float X = Width-174;
    Panel(X,Y,146,50);
    const float Cooldown = float(Hero.Attributes->Rules.SpecialCooldown);
    Label(TEXT("剑气  Q"),X+16,Y+6,.82f,Ivory);
    Label(Cooldown>0.f ? FString::Printf(TEXT("%.1f 秒"),Cooldown) : TEXT("可施展"),X+130,Y+27,.64f,Reed,Align::Right);
    if (Errand && Errand->bHasTea)
    {
        Panel(X-143,Y,133,50);
        Label(TEXT("药茶  F"),X-127,Y+6,.82f,Ivory);
        Label(TEXT("一份"),X-26,Y+27,.64f,Reed,Align::Right);
    }
}

void AWuxiaHUD::DrawDialogue(const AWuxiaMarketErrand& Errand, const FString& Dialogue)
{
    const float W = FMath::Min(820.f,Width-120);
    const float X = (Width-W)*.5f;
    const float Y = Height-245;
    Panel(X,Y,W,147,true);
    Fill(X+27,Y+21,5,24,SealInk);
    Label(Errand.DialogueSpeaker(),X+46,Y+18,1.02f,SealInk);
    Rule(X+27,Y+51,X+W-27,Y+51,PaleInk);
    TextLines(Dialogue,X+30,Y+66,W-60,.91f,29,Ink);
    if (Errand.HasConversation())
        Label(TEXT("E  收起"),X+W-30,Y+121,.64f,SealInk,Align::Right);
}

FBox2D AWuxiaHUD::Button(const FString& Text, float X, float Y, float W, float H, bool bPrimary)
{
    const FBox2D Box(FVector2D(X*Unit,Y*Unit),FVector2D((X+W)*Unit,(Y+H)*Unit));
    float MouseX=0,MouseY=0;
    const bool bHover=PlayerOwner && PlayerOwner->GetMousePosition(MouseX,MouseY) && Box.IsInside(FVector2D(MouseX,MouseY));
    const FLinearColor Color = bPrimary ? SealInk : FLinearColor(FColor(88,71,53));
    Fill(X,Y,W,H,bHover ? FLinearColor::LerpUsingHSV(Color,Brass,.28f) : Color);
    Rule(X+5,Y+4,X+W-5,Y+4,Brass);
    Rule(X+5,Y+H-5,X+W-5,Y+H-5,Brass);
    Label(Text,X+W*.5f,Y+(H-22)*.5f,.84f,Ivory,Align::Center);
    return Box;
}

void AWuxiaHUD::DrawMenu(const AWuxiaPlayerController& PC, const AWuxiaTrialDirector* Trial)
{
    const auto Phase = Trial ? Trial->State.Phase : wuxia::TrialPhase::Ready;
    const bool bTerminal = Trial && !Trial->State.AcceptsGameplay();
    bMenu=PC.IsPaused() || bTerminal;
    bCanResume=PC.IsPaused() && !bTerminal;
    if (!bMenu) return;

    Fill(0,0,Width,Height,FLinearColor(.011f,.014f,.013f,.73f));
    constexpr float W=490, H=280;
    const float X=(Width-W)*.5f, Y=(Height-H)*.5f;
    Panel(X,Y,W,H,true);
    const TCHAR* Title = bCanResume ? TEXT("暂歇") :
        Phase==wuxia::TrialPhase::Won ? TEXT("试剑得胜") :
        Phase==wuxia::TrialPhase::Error ? TEXT("试剑未成") : TEXT("胜败寻常");
    Label(Title,Width*.5f,Y+26,1.76f,Ink,Align::Center);
    Rule(X+52,Y+82,X+W-52,Y+82,PaleInk);
    const TCHAR* Caption = bCanResume ? TEXT("可继续行走，或回到起点重开试剑。") :
        Phase==wuxia::TrialPhase::Won ? TEXT("诸阵皆破，试剑告捷。") : TEXT("回到起点，可再赴试剑。");
    Label(Caption,Width*.5f,Y+101,.84f,Ink,Align::Center);
    if (bCanResume)
        ResumeBox=Button(TEXT("继续行走   Esc"),X+61,Y+143,W-122,46,true);
    else if (Trial->State.WaveCount > 0)
    {
        const FString Summary = FString::Printf(TEXT("用时 %s   ·   击败 %d 名   ·   通过 %d / %d 阵"),
            *FormatTrialTime(Trial->GetElapsedSeconds()),Trial->GetDefeatedCount(),Trial->State.Wave,Trial->State.WaveCount);
        Label(Summary,Width*.5f,Y+152,.76f,SealInk,Align::Center);
    }
    RestartBox=Button(TEXT("重开试剑   Enter"),X+61,Y+204,W-122,46,!bCanResume);
}

void AWuxiaHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    auto* PC = Cast<AWuxiaPlayerController>(PlayerOwner);
    auto* Hero = PC ? Cast<AWuxiaCharacter>(PC->GetPawn()) : nullptr;
    if (!Hero) return;

    Unit = FMath::Clamp(FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/900.f),.30f,2.5f);
    Width = Canvas->SizeX/Unit;
    Height = Canvas->SizeY/Unit;
    const auto* Trial = AWuxiaTrialDirector::Find(GetWorld());
    const auto* Errand = AWuxiaMarketErrand::Find(GetWorld());
    DrawVitals(*Hero,Trial,Errand!=nullptr);
    DrawJournal(Trial,Errand);
    DrawWorldHints(*PC,*Hero,Errand);
    DrawControls(*Hero,Errand);

    const FString Dialogue = Errand ? Errand->Dialogue() : FString();
    if (!Dialogue.IsEmpty())
        DrawDialogue(*Errand,Dialogue);
    else if (auto* Object = Hero->Interaction->Find())
        Plaque(IWuxiaInteractable::Execute_InteractionText(Object).ToString(),Width*.5f,Height-149,.82f,Ivory);

    const FString Defense = Hero->DefenseCue();
    if (!Defense.IsEmpty()) Plaque(Defense,Width*.5f,Height-105,.79f,Ivory);
    DrawMenu(*PC,Trial);
}

void AWuxiaHUD::Click(FVector2D Position)
{
    auto* PC = Cast<AWuxiaPlayerController>(PlayerOwner);
    if (!PC || !bMenu) return;
    if (bCanResume && ResumeBox.IsInside(Position)) PC->PauseToggle();
    else if (RestartBox.IsInside(Position)) PC->RestartTrial();
}
