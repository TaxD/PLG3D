#pragma once

#include "CoreMinimal.h"
#include "PLG3D/PLG3D/Graphs/Vertex.h"

namespace Prim
{
	class FEdge
	{
	public:
		FVertex U, V;
		float   Distance;

		FEdge(const FVertex& InU, const FVertex& InV) : U(InU), V(InV)
		{
			Distance = FVector::Dist(InU.Position, InV.Position);
		}

		bool operator==(const FEdge& Other) const
		{
			return (U == Other.U && V == Other.V) || (U == Other.V && V == Other.U);
		}

		bool operator!=(const FEdge& Other) const
		{
			return !(*this == Other);
		}

		bool IsRelated(const FVector& Point) const
		{
			return U.Position.Equals(Point) || V.Position.Equals(Point);
		}

		friend uint32 GetTypeHash(const FEdge& Edge)
		{
			return GetTypeHash(Edge.U) ^ GetTypeHash(Edge.V);
		}
	};

	static TArray<FEdge> MinimumSpanningTree(const TArray<FEdge>& Edges, const FVertex& Start)
	{
		TSet<FVertex> OpenSet;
		TSet<FVertex> ClosedSet;

		for (const FEdge& Edge : Edges)
		{
			OpenSet.Add(Edge.U);
			OpenSet.Add(Edge.V);
		}

		ClosedSet.Add(Start);

		TArray<FEdge> Results;

		while (OpenSet.Num() > 0)
		{
			bool         bChosen    = false;
			const FEdge* ChosenEdge = nullptr;
			float        MinWeight  = FLT_MAX;

			for (const FEdge& Edge : Edges)
			{
				int32 ClosedVertices = 0;
				if (!ClosedSet.Contains(Edge.U)) ClosedVertices++;
				if (!ClosedSet.Contains(Edge.V)) ClosedVertices++;
				if (ClosedVertices != 1) continue;

				if (Edge.Distance < MinWeight)
				{
					ChosenEdge = &Edge;
					bChosen    = true;
					MinWeight  = Edge.Distance;
				}
			}

			if (!bChosen || !ChosenEdge) break;

			Results.Add(*ChosenEdge);
			OpenSet.Remove(ChosenEdge->U);
			OpenSet.Remove(ChosenEdge->V);
			ClosedSet.Add(ChosenEdge->U);
			ClosedSet.Add(ChosenEdge->V);
		}

		return Results;
	}
}
