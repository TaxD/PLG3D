#pragma once

#include "CoreMinimal.h"
#include "PriorityQueue.h"
#include "PLG3D/PLG3D/Graphs/Vertex.h"

namespace Prim
{
	class FEdge
	{
	public:
		FVertex U, V;

		bool operator==(const FEdge& Other) const
		{
			return (U == Other.U && V == Other.V) || (U == Other.V && V == Other.U);
		}

		bool operator!=(const FEdge& Other) const
		{
			return !(*this == Other);
		}

		size_t operator()(const FEdge& E) const noexcept
		{
			return GetTypeHash(E);
		}

		friend uint32 GetTypeHash(const FEdge& Edge)
		{
			return GetTypeHash(Edge.U) ^ GetTypeHash(Edge.V);
		}
	};

	static TArray<FEdge> MinimumSpanningTree(const TArray<FEdge>& Edges, const FVertex& Start)
	{
		if (Edges.IsEmpty()) return {};

		TMap<FVertex, TArray<const FEdge*>> Adj;
		Adj.Reserve(Edges.Num() * 2);
		for (const FEdge& E : Edges)
		{
			Adj.FindOrAdd(E.U).Add(&E);
			Adj.FindOrAdd(E.V).Add(&E);
		}

		TSet<FVertex> Visited;
		Visited.Reserve(Edges.Num());
		Visited.Add(Start);

		TPriorityQueue<FEdge, float, FEdge> PQ;

		for (const FEdge* E : Adj[Start])
		{
			PQ.Enqueue(*E, FVector::Dist(E->U.Position, E->V.Position));
		}

		TArray<FEdge> Results;
		while (!PQ.IsEmpty())
		{
			const FEdge Edge = PQ.Dequeue();

			const bool HasU = Visited.Contains(Edge.U);
			const bool HasV = Visited.Contains(Edge.V);

			if (HasU == HasV) continue;

			const FVertex& NewVertex = HasU ? Edge.V : Edge.U;

			Results.Add(Edge);
			Visited.Add(NewVertex);

			for (const FEdge* E : Adj[NewVertex])
			{
				if (Visited.Contains(E->U) && Visited.Contains(E->V)) continue;

				PQ.Enqueue(*E, FVector::Dist(E->U.Position, E->V.Position));
			}
		}

		return Results;
	}
}
