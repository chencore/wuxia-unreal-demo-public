#include "Combat/WuxiaAttributes.h"
#include "Combat/WuxiaData.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWuxiaResourceTest,"Wuxia.Combat.AttributesAndDeath",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWuxiaResourceTest::RunTest(const FString& Parameters)
{
    auto* A=NewObject<UWuxiaAttributes>();
    A->Reset(120,80);
    TestEqual(TEXT("initial health"),A->Health(),120.f);
    TestEqual(TEXT("negative damage ignored"),A->Damage(-10),0.f);
    TestEqual(TEXT("damage clamped to remaining health"),A->Damage(500),120.f);
    TestFalse(TEXT("dead"),A->IsAlive());
    TestEqual(TEXT("dead actor receives no extra damage"),A->Damage(5),0.f);
    A->Reset();
    TestTrue(TEXT("reset revives"),A->IsAlive());
    FWuxiaStrike S; S.Cost=30; S.bMelee=false; S.Cooldown=4;
    A->Rules.Energy=10;
    TestFalse(TEXT("insufficient qi rejects"),A->Rules.BeginAttack(S.Rules(),0));
    TestEqual(TEXT("rejected request did not spend qi"),A->Energy(),10.f);
    return true;
}
#endif
