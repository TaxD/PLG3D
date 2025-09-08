#pragma once

#include "PLG3D/PLG3D/Graphs/Vertex.h"

struct FTriangle
{
	FVertex U, V, W;
	bool    IsBad = false;

	FTriangle(const FVertex& InU, const FVertex& InV, const FVertex& InW) : U(InU), V(InV), W(InW)
	{
	}

	bool operator==(const FTriangle& Other) const
	{
		return (U.AlmostEq(Other.U) || U.AlmostEq(Other.V) || U.AlmostEq(Other.W)) &&
		       (V.AlmostEq(Other.U) || V.AlmostEq(Other.V) || V.AlmostEq(Other.W)) &&
		       (W.AlmostEq(Other.U) || W.AlmostEq(Other.V) || W.AlmostEq(Other.W));
	}

	bool operator!=(const FTriangle& Other) const
	{
		return !(*this == Other);
	}

	friend int32 GetTypeHash(const FTriangle& Tri)
	{
		return GetTypeHash(Tri.U) ^ GetTypeHash(Tri.V) ^ GetTypeHash(Tri.W);
	}
};
