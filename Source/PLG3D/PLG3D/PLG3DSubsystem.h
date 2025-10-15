// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PLGSubsystemMisc.h"
#include "Delaunay3D/Delaunay3D.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/Grid3D.h"
#include "Misc/Prim.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tile/Room.h"
#include "Tile/Stair.h"

#include "PLG3DSubsystem.generated.h"


class APLG3DGenerator;

UCLASS(Abstract, Blueprintable)
class UPLG3DSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPLG3DSubsystem();

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	void Generate();

	int32      GetSeed() const { return RandomStream.GetInitialSeed(); }
	FIntVector GetGridSize() const { return GridSize; }

	TArray<FRoom>      GetRooms() const { return Rooms; }
	TArray<FTransform> GetFloorPoints() const { return FloorPoints; }
	TArray<FTransform> GetStairPoints() const { return StairPoints; }
	TArray<FTransform> GetWallPoints() const { return WallPoints; }
	TArray<FTransform> GetCeilingPoints() const { return CeilingPoints; }
	TArray<FTransform> GetCornerPoints() const { return CornerPoints; }
	TArray<FTransform> GetTrimPoints() const { return TrimPoints; }

private:
	bool SelectRooms(int32 TotalRooms);
	bool Tetrahedralize();
	void CreateHallwaysWithMST();
	bool PathfindHallways();

	void    SpecifyMeshPoints();
	void    SpecifyFloorPoints(const FIntVector& Location);
	void    SpecifyCornerPoints(const FIntVector& Location);
	FStair* SpecifyStairWallPoints(const FIntVector& Location);

	void AddMeshPoint(TArray<FTransform>& OutMeshArray,
	                  const FIntVector&   Coordinate,
	                  const FVector&      Offset     = FVector::ZeroVector,
	                  const FRotator&     InRotation = FRotator::ZeroRotator);

	void ResetAll();
	void ResetGrid();

	bool HasWall(const FIntVector& Cell, const FIntVector& Dir) const;


	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TSubclassOf<APLG3DGenerator> PLGGeneratorClass;

	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TSoftObjectPtr<UWorld> TargetMapAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	bool bShowDebugLinesDelaunay = false;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	bool bShowDebugLinesMST = false;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	bool bShowDebugLinesPathfind = false;

	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	FIntVector GridSize;

	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	FIntVector2 RoomCountRange;
	UPROPERTY(EditDefaultsOnly, Category = "Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LargeRoomRatio;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	FRoomSize SmallRoomSize;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	FRoomSize LargeRoomSize;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	FIntVector RoomMargin;

	UPROPERTY(EditDefaultsOnly, Category = "Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ThinOutRemainingEdgesRatio;

	UPROPERTY(Transient)
	TObjectPtr<APLG3DGenerator> PLGGenerator;


	UPROPERTY()
	TArray<FTransform> FloorPoints;
	UPROPERTY()
	TArray<FTransform> StairPoints;
	UPROPERTY()
	TArray<FTransform> WallPoints;
	UPROPERTY()
	TArray<FTransform> CeilingPoints;
	UPROPERTY()
	TArray<FTransform> CornerPoints;
	UPROPERTY()
	TArray<FTransform> TrimPoints;


	FRandomStream RandomStream;
	int32         ResetCount = 0;

	TUniquePtr<TGrid3D<ECellType>> Grid;
	TUniquePtr<Delaunay3D>         Delaunay;
	TSet<Prim::FEdge>              SelectedEdges;

	TArray<FRoom>  Rooms;
	TArray<FStair> Stairs;


	FORCEINLINE FRoom* FindRoom(const FIntVector& Location)
	{
		return Rooms.FindByPredicate([Location](const FRoom& R)
		{
			return R.Contains(Location);
		});
	}

	FORCEINLINE FStair* FindStair(const FIntVector& Location)
	{
		return Stairs.FindByPredicate([Location](const FStair& S)
		{
			return S.Contains(Location);
		});
	}

	const FStair* FindStairExactly(const FIntVector& Location,
	                               const FIntVector& Direction = FIntVector::ZeroValue) const;
	bool HasDoorHere(const FVector& Location) const;

	FORCEINLINE FVector GetExactVector(const FIntVector& Coordinate) const
	{
		const FVector CenterOffset = FVector(0.5f, 0.5f, 0.f);
		return (FVector(Coordinate) + CenterOffset) * GlobalProp::CellSize;
	}

	FORCEINLINE static float Distance(const FIntVector& A, const FIntVector& B)
	{
		return FVector::Dist(FVector(A.X, A.Y, A.Z), FVector(B.X, B.Y, B.Z));
	}

	FORCEINLINE static FRotator Direction(const FIntVector& A, const FIntVector& B)
	{
		return UKismetMathLibrary::FindLookAtRotation(FVector(A), FVector(B));
	}
};
