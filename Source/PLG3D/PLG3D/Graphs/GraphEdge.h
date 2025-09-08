#pragma once

#include "CoreMinimal.h"
#include "Vertex.h"

struct FGraphEdge
{
	FVertex U, V;

	FGraphEdge(const FVertex& InU, const FVertex& InV) : U(InU), V(InV)
	{
	}

	bool operator==(const FGraphEdge& Other) const
	{
		return (U == Other.U && V == Other.V) ||
		       (U == Other.V && V == Other.U);
	}

	bool operator!=(const FGraphEdge& Other) const
	{
		return !(*this == Other);
	}

	friend uint32 GetTypeHash(const FGraphEdge& Edge)
	{
		return GetTypeHash(Edge.U) ^ GetTypeHash(Edge.V);
	}
};
