#pragma once
#include "CoreMinimal.h"

namespace HG
{
    struct FCharge { int32 Capacity, Limit, Power, Rays; float Reload, Interval, Distance; };
    inline constexpr FCharge Tools[] = {{30, 200, 25, 1, 1.7f, .16f, 8000.f},
                                         {2, 24, 16, 8, 2.1f, .85f, 2300.f}};

    struct FInventory
    {
        int32 Total[3] = {45, 6, 0}, Loaded[3] = {30, 2, 0}, Slot = 0;
        bool Unlocked = false;
        double Next = 0, Ready = 0;
        bool Reload(double Now)
        {
            if (Slot == 2 || Ready || Total[Slot] <= Loaded[Slot] || Loaded[Slot] == Tools[Slot].Capacity) return false;
            Ready = Now + Tools[Slot].Reload;
            return true;
        }
        void Update(double Now)
        {
            if (Ready && Now >= Ready)
            {
                Loaded[Slot] = FMath::Min(Total[Slot], Tools[Slot].Capacity);
                Ready = 0;
            }
        }
        bool Select(int32 Id, double Now)
        {
            if (Id == Slot || Id < 0 || Id > 2 || (Id == 1 && !Unlocked)) return false;
            Slot = Id;
            Ready = 0;
            Next = Now + .22;
            return true;
        }
        bool Spend(double Now)
        {
            if (Slot == 2 || Ready || Now < Next || Loaded[Slot] <= 0) return false;
            --Total[Slot]; --Loaded[Slot];
            Next = Now + Tools[Slot].Interval;
            return true;
        }
        bool Add(int32 Id, int32 Count)
        {
            if (Id < 0 || Id > 1 || Count <= 0 || Total[Id] >= Tools[Id].Limit || (Id && !Unlocked)) return false;
            Total[Id] = FMath::Min(Total[Id] + Count, Tools[Id].Limit);
            return true;
        }
    };
}
