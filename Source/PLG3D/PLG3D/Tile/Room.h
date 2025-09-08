#pragma once

#include "CoreMinimal.h"
#include "PLG3D/PLG3D/PLGSubsystemMisc.h"
#include "Room.generated.h"

USTRUCT(BlueprintType)
struct FRoom
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 RoomID = -1;

	UPROPERTY(BlueprintReadOnly)
	FIntVector Position = FIntVector::ZeroValue;
	UPROPERTY(BlueprintReadOnly)
	FIntVector Size = FIntVector::ZeroValue;

	UPROPERTY(BlueprintReadOnly)
	TArray<FTransform> DoorPoints;

	static bool Intersect(const FRoom& A, const FRoom& B)
	{
		if (A.Position.X >= B.Position.X + B.Size.X ||
		    B.Position.X >= A.Position.X + A.Size.X ||
		    A.Position.Y >= B.Position.Y + B.Size.Y ||
		    B.Position.Y >= A.Position.Y + A.Size.Y ||
		    A.Position.Z >= B.Position.Z + B.Size.Z ||
		    B.Position.Z >= A.Position.Z + A.Size.Z)
		{
			return false;
		}
		return true;
	}

	FVector GetCenter() const
	{
		return FVector(Position) + FVector(Size) * 0.5f;
	}

	FVector GetExactCenter() const
	{
		const FVector CenterOffset = FVector(Size.X, Size.Y, 0.f) * 0.5f;
		return (FVector(Position) + CenterOffset) * GlobalProp::CellSize;
	}

	TArray<FIntVector> GetAllPositionsWithin() const;
	TArray<FTransform> GetInstallableWallPositions() const;

	bool Contains(const FIntVector& InPosition) const
	{
		for (const FIntVector& Tile : GetAllPositionsWithin())
		{
			if (Tile == InPosition) return true;
		}
		return false;
	}

	bool ContainsDoorPoint(const FTransform& Point) const
	{
		return DoorPoints.ContainsByPredicate([Point](const FTransform& DoorPoint)
		{
			return DoorPoint.GetLocation().Equals(Point.GetLocation(), 0.01f);
		});
	}

	bool operator==(const FRoom& Other) const
	{
		return RoomID == Other.RoomID;
	}
};
