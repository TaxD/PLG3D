/*
Adapted from https://github.com/vazgriz/DungeonGenerator
  Copyright (c) 2019 Ryan Vazquez


Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:


The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.


THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.*/

#pragma once

#include "CoreMinimal.h"
#include "PLG3D/PLG3D/Misc/Grid3D.h"
#include "PLG3D/PLG3D/Misc/PriorityQueue.h"
#include "PLG3D/PLG3D/Tile/Stair.h"


struct FPathCost
{
	bool    bTraversable   = false;
	float   Cost           = 0.0f;
	bool    bIsStairs      = false;
	FStair* ExistingStairs = nullptr;
};

class FPathfinder3D
{
public:
	class FNode
	{
	public:
		FIntVector       Position;
		FNode*           Previous;
		TSet<FIntVector> PreviousSet;
		float            Cost;

		FNode(const FIntVector& InPosition)
			: Position(InPosition)
			, Previous(nullptr)
			, Cost(0.0f)
		{
		}

		friend int32 GetTypeHash(const FNode& Node)
		{
			return GetTypeHash(Node.Position);
		}
	};

	struct FNodeHash
	{
		size_t operator()(const FNode* Node) const noexcept
		{
			if (!Node) return 0;
			return GetTypeHash(Node->Position);
		}
	};

	FPathfinder3D(const FIntVector& Size);
	~FPathfinder3D();

	TArray<FIntVector> FindPath(
		const FIntVector&                           Start,
		const FIntVector&                           End,
		const TFunction<FPathCost(FNode*, FNode*)>& CostFunction);

private:
	void               ResetNodes();
	TArray<FIntVector> ReconstructPath(const FNode* Node);

	static const FIntVector Neighbors[12];

	TGrid3D<FNode*>                          Grid;
	TPriorityQueue<FNode*, float, FNodeHash> Queue;
	TSet<FNode*>                             Closed;
};
