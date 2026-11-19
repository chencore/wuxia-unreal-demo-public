#include "Market/WuxiaMarketErrand.h"

#include "Characters/WuxiaCharacter.h"
#include "Combat/WuxiaAttributes.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

namespace
{
constexpr float TeaRecovery = 35.f;

bool IsNearbyHero(const AActor* User, const AActor* Target)
{
    const auto* Hero = Cast<AWuxiaCharacter>(User);
    return Hero && Target && Hero->Team == 0 && Hero->IsPlayerControlled() && Hero->Attributes->IsAlive()
        && FVector::DistSquared2D(Hero->GetActorLocation(), Target->GetActorLocation()) < FMath::Square(220.f)
        && FMath::Abs(Hero->GetActorLocation().Z - Target->GetActorLocation().Z) < 170.f;
}
}

AWuxiaMarketErrand::AWuxiaMarketErrand()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Contact"));
}

AWuxiaMarketErrand* AWuxiaMarketErrand::Find(UWorld* World)
{
    TActorIterator<AWuxiaMarketErrand> It(World);
    return It ? *It : nullptr;
}

void AWuxiaMarketErrand::Speak(const TCHAR* Name, const TCHAR* Text, bool bIsConversation)
{
    Speaker = Name;
    Line = Text;
    bConversation = bIsConversation;
    DialogueUntil = GetWorld()->GetTimeSeconds() + (bConversation ? 12.0 : 4.5);
}

bool AWuxiaMarketErrand::HasConversation() const
{
    if (!bConversation || GetWorld()->GetTimeSeconds() >= DialogueUntil) return false;
    const APawn* Hero = UGameplayStatics::GetPlayerPawn(this,0);
    return Hero && FVector::DistSquared2D(Hero->GetActorLocation(),GetActorLocation()) < FMath::Square(315.f);
}

bool AWuxiaMarketErrand::DismissConversation()
{
    if (!HasConversation()) return false;
    DialogueUntil = 0;
    return true;
}

FString AWuxiaMarketErrand::Dialogue() const
{
    if (bConversation) return HasConversation() ? Line : FString();
    return GetWorld()->GetTimeSeconds() < DialogueUntil ? Line : FString();
}

FText AWuxiaMarketErrand::InteractionText_Implementation() const
{
    if (Stage == EMarketErrandStage::Returning)
        return FText::FromString(TEXT("E  交还茶包"));
    return FText::FromString(TEXT("E  与掌柜交谈"));
}

void AWuxiaMarketErrand::Interact_Implementation(AActor* User)
{
    if (!IsNearbyHero(User, this) || !IsValid(Bundle)) return;
    switch (Stage)
    {
    case EMarketErrandStage::Available:
        Stage = EMarketErrandStage::Looking;
        Speak(TEXT("茶摊掌柜"),TEXT("少侠，方才一阵急雨，我把茶包落在北边摊子了。能劳烦你帮我取回来么？"));
        break;
    case EMarketErrandStage::Looking:
        Speak(TEXT("茶摊掌柜"),TEXT("沿青石街往北走，到了试剑场，往边上的摊子找找。"));
        break;
    case EMarketErrandStage::Returning:
        Stage = EMarketErrandStage::Complete;
        bHasTea = true;
        Speak(TEXT("茶摊掌柜"),TEXT("多谢少侠。这盏药茶你且收下，试剑若受了伤，饮下可回些气血。"));
        break;
    case EMarketErrandStage::Complete:
        Speak(TEXT("茶摊掌柜"),TEXT("心定，剑才稳。祝少侠此去旗开得胜。"));
        break;
    }
}

void AWuxiaMarketErrand::CollectBundle(AActor* User)
{
    if (Stage != EMarketErrandStage::Looking || !IsNearbyHero(User, Bundle)) return;
    Stage = EMarketErrandStage::Returning;
    Bundle->SetActorHiddenInGame(true);
    Speak(TEXT("拾得茶包"),TEXT("茶包还干着。拿回街口交给掌柜吧。"),false);
}

float AWuxiaMarketErrand::DrinkTea(AWuxiaCharacter* Hero)
{
    if (!bHasTea || !Hero || Hero->Team != 0 || !Hero->IsPlayerControlled()) return 0.f;
    const float Healed = Hero->Attributes->Heal(TeaRecovery);
    if (Healed > 0.f)
    {
        bHasTea = false;
        Speak(TEXT("气血回复"),TEXT("温茶入腹，气血渐复。"),false);
    }
    return Healed;
}

FString AWuxiaMarketErrand::Objective() const
{
    switch (Stage)
    {
    case EMarketErrandStage::Available: return TEXT("到街口拜访茶摊掌柜");
    case EMarketErrandStage::Looking: return TEXT("去试剑场边寻回茶包");
    case EMarketErrandStage::Returning: return TEXT("把茶包交还掌柜");
    case EMarketErrandStage::Complete: return bHasTea ? TEXT("F 药茶 · 回复至多 35 气血") : TEXT("茶包已归，可赴石碑试剑");
    }
    return {};
}

const AActor* AWuxiaMarketErrand::Waypoint() const
{
    if (Stage == EMarketErrandStage::Looking) return Bundle.Get();
    return Stage == EMarketErrandStage::Complete ? nullptr : this;
}

AWuxiaTeaBundle::AWuxiaTeaBundle()
{
    Parcel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Parcel"));
    RootComponent = Parcel;
    Parcel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Parcel->SetCanEverAffectNavigation(false);
}

FText AWuxiaTeaBundle::InteractionText_Implementation() const
{
    return Errand && Errand->Stage == EMarketErrandStage::Looking
        ? FText::FromString(TEXT("E  拾起茶包")) : FText::GetEmpty();
}

void AWuxiaTeaBundle::Interact_Implementation(AActor* User)
{
    if (Errand) Errand->CollectBundle(User);
}
