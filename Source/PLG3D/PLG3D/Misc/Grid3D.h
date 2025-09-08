#pragma once

#include "CoreMinimal.h"

template <typename T>
class TGrid3D
{
public:
	FIntVector Size;
	TArray<T>  Data;

	TGrid3D(const FIntVector& InSize) : Size(InSize)
	{
		Data.SetNum(Size.X * Size.Y * Size.Z);
	}

	// 조정된 위치에 따른 선형 인덱스 계산
	FORCEINLINE int32 GetIndex(const FIntVector& Pos) const
	{
		return Pos.X +
		       Pos.Y * Size.X +
		       Pos.Z * Size.X * Size.Y;
	}

	FORCEINLINE bool InBounds(const FIntVector& Pos) const
	{
		return Pos.X >= 0 && Pos.X < Size.X &&
		       Pos.Y >= 0 && Pos.Y < Size.Y &&
		       Pos.Z >= 0 && Pos.Z < Size.Z;
	}

	FORCEINLINE T& operator()(const int32 X, const int32 Y, const int32 Z)
	{
		return this[FIntVector(X, Y, Z)];
	}

	FORCEINLINE const T& operator()(const int32 X, const int32 Y, const int32 Z) const
	{
		return this[FIntVector(X, Y, Z)];
	}

	FORCEINLINE T& operator[](const FIntVector& Pos)
	{
		return Data[GetIndex(Pos)];
	}

	FORCEINLINE const T& operator[](const FIntVector& Pos) const
	{
		return Data[GetIndex(Pos)];
	}
};
