// Fill out your copyright notice in the Description page of Project Settings.


#include "GoapPlanner.h"

GoapPlanner::GoapPlanner()
{
}

GoapPlanner::~GoapPlanner()
{
}


bool GoapPlanner::Satisfies(uint16 State, uint16 Mask, uint16 Values)
{
	return (State & Mask) == Values;
}

uint16 GoapPlanner::Apply(uint16 State, const FGoapAction& Action)
{
	return (State & ~Action.EffMask) | Action.EffValues;
}

bool GoapPlanner::Plan(uint16 StartState, uint16 GoalMask, uint16 GoalValues, TArray<int32>& OutPlan, float& OutCost, uint16 BlockedActions) {
	NodesExpanded = 0;
	OutPlan.Empty();
	OutCost = 0.f;

	TArray<FGoapNode> Nodes;
	TArray<int32> Open;
	TMap<uint16, float> BestG;

	FGoapNode StartNode;
	StartNode.State = StartState;

	Nodes.Add(StartNode);
	Open.Add(0);
	BestG.Add(StartState, 0.f);

	while (Open.Num() > 0) {
		int32 BestPos = 0;
		for (int32 i = 1; i < Open.Num(); ++i) {
			if (Nodes[Open[i]].F < Nodes[Open[BestPos]].F) {
				BestPos = i;
			}
		}
		int32 Current = Open[BestPos];
		Open.RemoveAtSwap(BestPos);
		NodesExpanded++;

		if (Satisfies(Nodes[Current].State, GoalMask, GoalValues)) {
			OutCost = Nodes[Current].G;
			int32 Index = Current;
			while (Index != -1) {
				if (Nodes[Index].ActionIndex != -1) {
					OutPlan.Insert(Nodes[Index].ActionIndex, 0);
				}
				Index = Nodes[Index].ParentIndex;
			}
			return true;
		}

		const uint16 CurState = Nodes[Current].State;
		const float  CurG = Nodes[Current].G;

		for (int32 a = 0; a < UE_ARRAY_COUNT(GoapActions); ++a) {
			if (BlockedActions & (1 << a)) continue;
			const FGoapAction& Act = GoapActions[a];
			if (!Satisfies(CurState, Act.PreMask, Act.PreValues)) continue;

			const uint16 NewState = Apply(CurState, Act);
			const float  NewG = CurG + Act.Cost;

			const float* Best = BestG.Find(NewState);
			if (Best && *Best <= NewG) continue;
			BestG.Add(NewState, NewG);

			uint16 Wrong = (NewState & GoalMask) ^ GoalValues;

			FGoapNode N;
			N.State = NewState;
			N.G = NewG;
			N.F = NewG + ((bUseHeuristic && !Satisfies(NewState, GoalMask, GoalValues)) ? FMath::CountBits(Wrong) * 2.f : 0.f);
			N.ParentIndex = Current;
			N.ActionIndex = a;
			Open.Add(Nodes.Add(N));
		}
	}

	return false;
}