#pragma once

#include "CoreMinimal.h"

struct FVertex
{
	FVector Position = FVector::ZeroVector;

	FVertex()
	{
	}

	FVertex(const FVector& InPosition) : Position(InPosition)
	{
	}

	bool AlmostEq(const FVertex& V2) const
	{
		return Position.Equals(V2.Position, 0.01f);
	}

	bool operator==(const FVertex& Other) const
	{
		return Position == Other.Position;
	}

	bool operator!=(const FVertex& Other) const
	{
		return !(*this == Other);
	}

	friend uint32 GetTypeHash(const FVertex& Vertex)
	{
		return GetTypeHash(Vertex.Position);
	}
};
