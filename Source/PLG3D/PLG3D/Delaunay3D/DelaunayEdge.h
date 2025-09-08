#pragma once

#include "PLG3D/PLG3D/Graphs/Vertex.h"

struct FDelaunayEdge
{
	FVertex U;
	FVertex V;
	bool    IsBad = false;

	FDelaunayEdge(const FVertex& InU, const FVertex& InV) : U(InU), V(InV)
	{
	}

	bool operator==(const FDelaunayEdge& Other) const
	{
		return (U.AlmostEq(Other.U) || U.AlmostEq(Other.V)) &&
		       (V.AlmostEq(Other.U) || V.AlmostEq(Other.V));
	}

	bool operator!=(const FDelaunayEdge& Other) const
	{
		return !(*this == Other);
	}

	friend uint32 GetTypeHash(const FDelaunayEdge& Edge)
	{
		return GetTypeHash(Edge.U) ^ GetTypeHash(Edge.V);
	}
};
