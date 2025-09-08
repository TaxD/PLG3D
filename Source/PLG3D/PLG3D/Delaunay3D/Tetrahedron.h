#pragma once

#include "PLG3D/PLG3D/Graphs/Vertex.h"

struct FTetrahedron
{
	FVertex A, B, C, D;
	bool    IsBad = false;

	FVector Circumcenter;
	float   CircumradiusSquared;

	FTetrahedron(const FVertex& InA, const FVertex& InB,
	             const FVertex& InC, const FVertex& InD)
		: A(InA), B(InB), C(InC), D(InD)
	{
		CalculateCircumsphere();
	}

	void CalculateCircumsphere();

	bool ContainsVertex(const FVertex& V) const
	{
		return V.AlmostEq(A) || V.AlmostEq(B) ||
		       V.AlmostEq(C) || V.AlmostEq(D);
	}

	bool CircumsphereContains(const FVector& Point) const
	{
		return FVector::DistSquared(Point, Circumcenter) <= CircumradiusSquared;
	}

	bool operator==(const FTetrahedron& Other) const
	{
		return (A.AlmostEq(Other.A) || A.AlmostEq(Other.B) || A.AlmostEq(Other.C) || A.AlmostEq(Other.D)) &&
		       (B.AlmostEq(Other.A) || B.AlmostEq(Other.B) || B.AlmostEq(Other.C) || B.AlmostEq(Other.D)) &&
		       (C.AlmostEq(Other.A) || C.AlmostEq(Other.B) || C.AlmostEq(Other.C) || C.AlmostEq(Other.D)) &&
		       (D.AlmostEq(Other.A) || D.AlmostEq(Other.B) || D.AlmostEq(Other.C) || D.AlmostEq(Other.D));
	}

	bool operator!=(const FTetrahedron& Other) const
	{
		return !(*this == Other);
	}

	friend uint32 GetTypeHash(const FTetrahedron& T)
	{
		return GetTypeHash(T.A) ^ GetTypeHash(T.B) ^ GetTypeHash(T.C) ^ GetTypeHash(T.D);
	}
};
