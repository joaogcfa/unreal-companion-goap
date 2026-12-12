// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

namespace GoapKey
{
    constexpr uint16 GruntVisible = 1 << 0;
    constexpr uint16 ArmouredVisible = 1 << 1;
    constexpr uint16 HasFlankAngle = 1 << 2;
    constexpr uint16 AtRequestedPosition = 1 << 3;
    constexpr uint16 WithPlayer = 1 << 4;
    constexpr uint16 CoverAvailable = 1 << 5;
    constexpr uint16 GruntDead = 1 << 6;
    constexpr uint16 ArmouredDead = 1 << 7;
    constexpr uint16 InCover = 1 << 8;
}

struct FGoapAction
{
    const TCHAR* Name;
    uint16 PreMask;   
    uint16 PreValues; 
    uint16 EffMask;   
    uint16 EffValues; 
    float Cost;
};

struct FGoapNode
{
    uint16 State = 0;
    float G = 0.f;
    float F = 0.f;
    int32 ParentIndex = -1;
    int32 ActionIndex = -1;
 };


inline const FGoapAction GoapActions[] =
{
    { TEXT("ShootGrunt"),
      GoapKey::GruntVisible, GoapKey::GruntVisible,
      GoapKey::GruntDead,    GoapKey::GruntDead,
      2.f },

      { TEXT("Flank"),
        GoapKey::ArmouredVisible | GoapKey::HasFlankAngle, GoapKey::ArmouredVisible,
        GoapKey::HasFlankAngle | GoapKey::InCover | GoapKey::WithPlayer, GoapKey::HasFlankAngle,
        3.f },
      
    { TEXT("ShootArmoured"),
        GoapKey::ArmouredVisible | GoapKey::HasFlankAngle, GoapKey::ArmouredVisible | GoapKey::HasFlankAngle,
        GoapKey::ArmouredDead, GoapKey::ArmouredDead,
        2.f },
    
    { TEXT("MoveToRequestedPlace"),
        GoapKey::AtRequestedPosition , 0 ,
        GoapKey::WithPlayer | GoapKey::AtRequestedPosition | GoapKey::HasFlankAngle | GoapKey::InCover, GoapKey::AtRequestedPosition,
        3.f },
    
    { TEXT("RegroupToPlayer"),
        GoapKey::WithPlayer , 0 ,
        GoapKey::WithPlayer | GoapKey::HasFlankAngle | GoapKey::InCover, GoapKey::WithPlayer,
        2.f },
    { TEXT("TakeCover"),
        GoapKey::CoverAvailable , GoapKey::CoverAvailable ,
        GoapKey::InCover | GoapKey::HasFlankAngle, GoapKey::InCover,
        4.f },

};

namespace GoapActionId
{
    enum : int32
    {
        ShootGrunt,            
        Flank,                 
        ShootArmoured,         
        MoveToRequestedPlace,  
        RegroupToPlayer,       
        TakeCover,             
        Count
    };
}

static_assert(GoapActionId::Count == UE_ARRAY_COUNT(GoapActions), "GoapActionId and GoapActions are out of sync");
static_assert(GoapActionId::Count <= 16, "BlockedActions is a uint16, max 16 actions");


/**
 * 
 */
class SHOOTERSAM_API GoapPlanner
{
public:
	GoapPlanner();
	~GoapPlanner();

    int32 NodesExpanded = 0;
    bool  bUseHeuristic = true;

    static bool   Satisfies(uint16 State, uint16 Mask, uint16 Values);
    static uint16 Apply(uint16 State, const FGoapAction& Action);
    bool Plan(uint16 StartState, uint16 GoalMask, uint16 GoalValues,
        TArray<int32>& OutPlan, float& OutCost, uint16 BlockedActions = 0);
};
