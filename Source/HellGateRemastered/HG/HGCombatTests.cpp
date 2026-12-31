#include "HGRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHGInventoryTest, "HG.Combat.Inventory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHGInventoryTest::RunTest(const FString&)
{
    HG::FInventory Kit;
    TestFalse(TEXT("locked"), Kit.Select(1, 0));
    TestTrue(TEXT("spend"), Kit.Spend(0));
    TestFalse(TEXT("cadence"), Kit.Spend(.05));
    TestTrue(TEXT("reload"), Kit.Reload(1));
    Kit.Update(1);
    TestEqual(TEXT("reload not instant"), Kit.Loaded[0], 29);
    Kit.Update(2.8);
    TestEqual(TEXT("reload completed"), Kit.Loaded[0], 30);
    Kit.Unlocked = true;
    TestTrue(TEXT("switch"), Kit.Select(1, 3));
    TestFalse(TEXT("transition"), Kit.Spend(3.1));
    TestTrue(TEXT("first shell"), Kit.Spend(3.3));
    TestTrue(TEXT("second shell"), Kit.Spend(4.2));
    TestFalse(TEXT("empty"), Kit.Spend(5.2));
    TestTrue(TEXT("reload second weapon"), Kit.Reload(5.2));
    Kit.Update(7.4);
    TestEqual(TEXT("reserve preserved"), Kit.Total[1], 4);
    TestEqual(TEXT("loaded second weapon"), Kit.Loaded[1], 2);
    return true;
}
#endif
