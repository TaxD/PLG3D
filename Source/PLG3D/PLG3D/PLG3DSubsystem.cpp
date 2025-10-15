// Fill out your copyright notice in the Description page of Project Settings.


#include "PLG3DSubsystem.h"

#include "PLG3DGenerator.h"
#include "Pathfinder/Pathfinder3D.h"

UPLG3DSubsystem::UPLG3DSubsystem()
{
	GridSize                   = FIntVector(20, 20, 3);
	RoomCountRange             = FIntVector2(10, 16);
	LargeRoomRatio             = .3f;
	ThinOutRemainingEdgesRatio = .25f;
	SmallRoomSize              = FRoomSize(FIntVector2(2, 2), FIntVector2(3, 3));
	LargeRoomSize              = FRoomSize(FIntVector2(4, 4), FIntVector2(6, 6));
	RoomMargin                 = FIntVector3(2, 2, 0);
}

bool UPLG3DSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) return false;
	if (!this->GetClass()->IsInBlueprint()) return false;

	const UWorld* World = Cast<UWorld>(Outer);
	if (!World) return false;

	const FString CurrentMapName = FPackageName::GetShortName(
		UWorld::StripPIEPrefixFromPackageName(
			World->GetOutermost()->GetName(),
			World->StreamingLevelsPrefix
		)
	);
	const FString TargetName = TargetMapAsset.ToSoftObjectPath().GetAssetName();
	return CurrentMapName.Equals(TargetName, ESearchCase::IgnoreCase);
}

void UPLG3DSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!ensure(PLGGeneratorClass != nullptr)) return;

	const int32 InSeed = FDateTime::Now().GetTicks();
	RandomStream       = FRandomStream(InSeed);

	UE_LOG(LogTemp, Warning, TEXT("Seed: %d"), InSeed);

	PLGGenerator = GetWorld()->SpawnActor<APLG3DGenerator>(PLGGeneratorClass);

	Generate();
}

void UPLG3DSubsystem::Generate()
{
	ResetGrid();

	const int32 RoomCount = RandomStream.RandRange(RoomCountRange.X, RoomCountRange.Y);

	bool Success = false;
	while (!Success)
	{
		if (SelectRooms(RoomCount))
		{
			if (Tetrahedralize())
			{
				CreateHallwaysWithMST();
				Success = PathfindHallways();
			}
		}
		if (!Success && ResetCount > 20)
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to generate after multiple attempts."));
			return;
		}

		if (!Success) ResetAll();
	}

	SpecifyMeshPoints();

	if (PLGGenerator)
	{
		PLGGenerator->Generate();
	}
}

bool UPLG3DSubsystem::SelectRooms(const int32 TotalRooms)
{
	int32 Attempts = 0;
	while (Rooms.Num() < TotalRooms && Attempts < 500)
	{
		++Attempts;

		const int32 Floor        = RandomStream.RandRange(0, GridSize.Z - 1);
		const bool  bIsLargeRoom = RandomStream.GetFraction() < LargeRoomRatio;
		const auto  [Min, Max]   = bIsLargeRoom ? LargeRoomSize : SmallRoomSize;

		const int32 w = RandomStream.RandRange(Min.X, Max.X);
		const int32 h = RandomStream.RandRange(Min.Y, Max.Y);

		const int32 x = RandomStream.RandRange(0, GridSize.X - w);
		const int32 y = RandomStream.RandRange(0, GridSize.Y - h);

		// Check if it's within bounds.
		if (x < 0 || y < 0 || x + w >= GridSize.X || y + h >= GridSize.Y) continue;

		const FIntVector Location(x, y, Floor);
		const FIntVector RoomSize(w, h, 1);

		bool  bAdd = true;
		FRoom Buffer(-1, Location - RoomMargin, RoomSize + RoomMargin * 2);
		for (const FRoom& Room : Rooms)
		{
			if (FRoom::Intersect(Room, Buffer))
			{
				bAdd = false;
				break;
			}
		}

		if (!bAdd) continue;

		const int32 RoomID = Rooms.Num() + 1;

		const FRoom NewRoom(RoomID, Location, RoomSize);
		for (const FIntVector& Pos : NewRoom.GetAllPositionsWithin())
		{
			(*Grid)[Pos] = ECellType::Room;
		}

		Rooms.Add(NewRoom);
	}

	if (Attempts >= 500)
	{
		Rooms.Empty();
		return false;
	}

	return true;
}

bool UPLG3DSubsystem::Tetrahedralize()
{
	TArray<FVertex> Vertices;
	for (const FRoom& Room : Rooms)
	{
		Vertices.Add(FVertex(Room.GetCenter()));
	}

	Delaunay3D D = Delaunay3D::Tetrahedralize(Vertices);
	Delaunay     = MakeUnique<Delaunay3D>(D);

	if (bShowDebugLinesDelaunay)
	{
		for (const FDelaunayEdge& Edge : Delaunay->GetEdges())
		{
			const FVector PrevCenter(Edge.U.Position * GlobalProp::CellSize);
			const FVector CurrentCenter(Edge.V.Position * GlobalProp::CellSize);
			DrawDebugLine(GetWorld(), PrevCenter, CurrentCenter, FColor::Blue, true, -1.f, 0, 5.0f);
		}
	}

	return Delaunay && Delaunay->GetEdges().Num() > 0;
}

void UPLG3DSubsystem::CreateHallwaysWithMST()
{
	TArray<Prim::FEdge> Edges;
	for (const FDelaunayEdge& Edge : Delaunay->GetEdges())
	{
		Edges.Add(Prim::FEdge(Edge.U, Edge.V));
	}

	if (!ensure(Edges.Num() > 0)) return;

	TArray<Prim::FEdge> MST = MinimumSpanningTree(Edges, Edges[0].U);

	SelectedEdges       = TSet(MST);
	auto RemainingEdges = Edges.FilterByPredicate([this](const Prim::FEdge& Edge)
	{
		return !SelectedEdges.Contains(Edge);
	});


	for (const Prim::FEdge& Edge : RemainingEdges)
	{
		if (RandomStream.FRand() < ThinOutRemainingEdgesRatio)
		{
			SelectedEdges.Add(Edge);
		}
	}

	if (bShowDebugLinesMST)
	{
		for (Prim::FEdge Edge : SelectedEdges)
		{
			const FVector PrevCenter(Edge.U.Position * GlobalProp::CellSize);
			const FVector CurrentCenter(Edge.V.Position * GlobalProp::CellSize);
			DrawDebugLine(GetWorld(), PrevCenter, CurrentCenter, FColor::Green, true, -1.f, 0, 6.0f);
		}
	}
}

bool UPLG3DSubsystem::PathfindHallways()
{
	FPathfinder3D AStar(GridSize);

	int32  DebugLineIndex = 0;
	FColor DebugLineColor = FColor::Black;

	for (const Prim::FEdge& Edge : SelectedEdges)
	{
		const FVector StartVector = Edge.U.Position;
		const FVector EndVector   = Edge.V.Position;

		const FIntVector StartPos(static_cast<int>(StartVector.X),
		                          static_cast<int>(StartVector.Y),
		                          static_cast<int>(StartVector.Z));
		const FIntVector EndPos(static_cast<int>(EndVector.X),
		                        static_cast<int>(EndVector.Y),
		                        static_cast<int>(EndVector.Z));

		// AStar.FindPath: Calculate path cost using a lambda callback.
		TArray<FIntVector> Path = AStar.FindPath(
			StartPos,
			EndPos,
			[this, &EndPos](const FPathfinder3D::FNode* A, const FPathfinder3D::FNode* B) -> FPathCost
			{
				FPathCost PathCost;

				const FIntVector Delta = B->Position - A->Position;

				const ECellType CellTypeA = (*Grid)[A->Position];
				const ECellType CellTypeB = (*Grid)[B->Position];


				if (Delta.Z == 0) // If it's a flat hallway
				{
					// When using existing stairs.
					const FIntVector RemainDelta = EndPos - A->Position;
					if (RemainDelta.Z != 0 && CellTypeB == ECellType::Stairs)
					{
						if (FStair* Stair = FindStair(B->Position))
						{
							const FIntVector StairDir = Stair->GetDirectionXY();
							const FVector    DeltaDir = FVector(Delta).GetSafeNormal();
							if (B->Position == Stair->Position && RemainDelta.Z > 0)
							{
								if (DeltaDir.Equals(FVector(StairDir)))
								{
									PathCost.bTraversable   = true;
									PathCost.ExistingStairs = Stair;
									PathCost.Cost           = Distance(Stair->EndPosition, EndPos);
									return PathCost;
								}
							}
							else if (B->Position == Stair->EndPosition && RemainDelta.Z < 0)
							{
								if (DeltaDir.Equals(-FVector(StairDir)))
								{
									PathCost.bTraversable   = true;
									PathCost.ExistingStairs = Stair;
									PathCost.Cost           = Distance(Stair->Position, EndPos);
									return PathCost;
								}
							}
						}
					}

					// Heuristic: distance between B.Position and EndPos.
					PathCost.Cost = Distance(B->Position, EndPos);

					// Receive a cost benefit when using an existing door.
					if ((CellTypeA == ECellType::Room && CellTypeB == ECellType::Hallway) ||
					    (CellTypeA == ECellType::Hallway && CellTypeB == ECellType::Room))
					{
						const FVector Dir = FVector(Delta) * 0.5f;
						const FVector Loc = (FVector(A->Position) + Dir) * GlobalProp::CellSize;
						if (HasDoorHere(Loc)) PathCost.Cost -= 15;
					}

					// Flat hallways do not use stairs.
					if (CellTypeB == ECellType::Stairs) return PathCost;

					if (CellTypeB == ECellType::Room)
					{
						PathCost.Cost += 20;
					}
					else if (CellTypeB == ECellType::None)
					{
						PathCost.Cost += 1;
					}

					// Straight paths receive a cost benefit.
					FIntVector LinearPrev = A->Position - Delta;
					for (int i = 0; i < GridSize.X; ++i)
					{
						if (!Grid->InBounds(LinearPrev)) break;
						if (!A->PreviousSet.Contains(LinearPrev)) break;
						PathCost.Cost -= .00001f;
						LinearPrev -= Delta;
					}

					PathCost.bTraversable = true;
				}
				else // If it's stairs
				{
					if ((CellTypeA != ECellType::None && CellTypeA != ECellType::Hallway) ||
					    (CellTypeB != ECellType::None && CellTypeB != ECellType::Hallway))
					{
						return PathCost;
					}

					PathCost.Cost = 5 + Distance(B->Position, EndPos);

					const int        XDir = FMath::Clamp(Delta.X, -1, 1);
					const int        YDir = FMath::Clamp(Delta.Y, -1, 1);
					const FIntVector VerticalOffset(0, 0, Delta.Z);
					const FIntVector HorizontalOffset(XDir, YDir, 0);

					if (!Grid->InBounds(A->Position + HorizontalOffset) ||
					    !Grid->InBounds(A->Position + HorizontalOffset * 2) ||
					    !Grid->InBounds(A->Position + VerticalOffset + HorizontalOffset) ||
					    !Grid->InBounds(A->Position + VerticalOffset + HorizontalOffset * 2))
					{
						return PathCost;
					}

					if ((*Grid)[A->Position + HorizontalOffset] != ECellType::None ||
					    (*Grid)[A->Position + HorizontalOffset * 2] != ECellType::None ||
					    (*Grid)[A->Position + VerticalOffset + HorizontalOffset] != ECellType::None ||
					    (*Grid)[A->Position + VerticalOffset + HorizontalOffset * 2] != ECellType::None)
					{
						return PathCost;
					}

					PathCost.bTraversable = true;
					PathCost.bIsStairs    = true;
				}
				return PathCost;
			}
		);

		if (Path.Num() < 2) return false;

		// If a path exists, process each point on the path.
		for (int32 i = 0; i < Path.Num(); ++i)
		{
			const FIntVector Current = Path[i];

			if ((*Grid)[Current] == ECellType::None)
			{
				(*Grid)[Current] = ECellType::Hallway;
			}

			if (i > 0)
			{
				const FIntVector Prev  = Path[i - 1];
				const FIntVector Delta = Current - Prev;

				if (Delta.Z != 0)
				{
					const int        XDir = FMath::Clamp(Delta.X, -1, 1);
					const int        YDir = FMath::Clamp(Delta.Y, -1, 1);
					const FIntVector VerticalOffset(0, 0, Delta.Z);
					const FIntVector HorizontalOffset(XDir, YDir, 0);

					FIntVector StairPos    = Prev + HorizontalOffset;
					FIntVector StairEndPos = Prev + VerticalOffset + HorizontalOffset * 2;
					FVector    StairOffset = FVector(HorizontalOffset);

					// Check if existing stairs are present.
					if (!FindStair(StartPos) && !FindStair(EndPos))
					{
						(*Grid)[Prev + HorizontalOffset]                      = ECellType::Stairs;
						(*Grid)[Prev + HorizontalOffset * 2]                  = ECellType::Stairs;
						(*Grid)[Prev + VerticalOffset + HorizontalOffset]     = ECellType::Stairs;
						(*Grid)[Prev + VerticalOffset + HorizontalOffset * 2] = ECellType::Stairs;

						// The lower floor is the start.
						if (StairPos.Z > StairEndPos.Z)
						{
							StairPos    = Prev + VerticalOffset + HorizontalOffset * 2;
							StairEndPos = Prev + HorizontalOffset;
							StairOffset = -StairOffset;
						}

						FVector Offset = StairOffset * GlobalProp::CellSize * 0.5f;

						FStair   Stair(StairPos, StairEndPos);
						FRotator InRotation = Stair.GetRotation();
						InRotation.Pitch    = 0;
						Stairs.Add(Stair);
						AddMeshPoint(StairPoints, StairPos, Offset, InRotation);

						FIntVector CeilingCoord1 = StairPos + FIntVector(0, 0, 2);
						FIntVector CeilingCoord2 = CeilingCoord1 + FIntVector(StairOffset);
						AddMeshPoint(CeilingPoints, CeilingCoord1);
						AddMeshPoint(CeilingPoints, CeilingCoord2);
					}
				}

				if ((*Grid)[Prev] == ECellType::Hallway && (*Grid)[Current] == ECellType::Room)
				{
					if (FRoom* Room = FindRoom(Current))
					{
						const FVector  Dir(Prev - Current);
						const FVector  Location = GetExactVector(Current) + Dir * 0.5f * GlobalProp::CellSize;
						const FRotator Rotation = Dir.Rotation() + FRotator(0, 90, 0);

						const FTransform DoorTransform(Rotation, Location);
						if (!Room->ContainsDoorPoint(DoorTransform)) Room->DoorPoints.Add(DoorTransform);
					}
				}
				if ((*Grid)[Current] == ECellType::Hallway && (*Grid)[Prev] == ECellType::Room)
				{
					if (FRoom* Room = FindRoom(Prev))
					{
						const FVector  Dir(Current - Prev);
						const FVector  Location = GetExactVector(Prev) + Dir * 0.5f * GlobalProp::CellSize;
						const FRotator Rotation = Dir.Rotation() + FRotator(0, 90, 0);

						const FTransform DoorTransform(Rotation, Location);
						if (!Room->ContainsDoorPoint(DoorTransform)) Room->DoorPoints.Add(DoorTransform);
					}
				}


				if (bShowDebugLinesPathfind)
				{
					FVector PrevCenter(FVector(Prev * GlobalProp::CellSize) + (GlobalProp::CellSize * 0.5f));
					FVector CurrentCenter(FVector(Current * GlobalProp::CellSize) + (GlobalProp::CellSize * 0.5f));
					PrevCenter.Z -= DebugLineIndex * 5;
					CurrentCenter.Z -= DebugLineIndex * 5;
					DrawDebugLine(GetWorld(), PrevCenter, CurrentCenter, DebugLineColor, true, -1.f, 0, 2.5f);
				}
			}
		}

		if (bShowDebugLinesPathfind)
		{
			DebugLineIndex++;
			DebugLineColor = FColor::MakeRandomColor();
		}
	}
	return true;
}


void UPLG3DSubsystem::SpecifyMeshPoints()
{
	auto Processed = TSet<FIntVector>();

	for (int z = 0; z < GridSize.Z; ++z)
	{
		for (int y = 0; y < GridSize.Y; ++y)
		{
			for (int x = 0; x < GridSize.X; ++x)
			{
				FIntVector Location(x, y, z);
				if (Processed.Contains(Location)) continue;

				const ECellType Tile = (*Grid)[Location];

				if (Tile == ECellType::Hallway)
				{
					SpecifyFloorPoints(Location);
					SpecifyCornerPoints(Location);
				}
				else if (Tile == ECellType::Stairs)
				{
					if (const FStair* Stair = SpecifyStairWallPoints(Location))
					{
						Processed.Append(Stair->GetAllPositionsWithin());
					}
				}

				Processed.Add(Location);
			}
		}
	}
}

void UPLG3DSubsystem::SpecifyFloorPoints(const FIntVector& Location)
{
	AddMeshPoint(FloorPoints, Location);
	AddMeshPoint(CeilingPoints, Location, FVector(0, 0, GlobalProp::CellSize));

	const FIntVector Neighbors[] = {
		FIntVector(1, 0, 0),
		FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0),
		FIntVector(0, -1, 0),
	};

	for (FIntVector N : Neighbors)
	{
		FIntVector Neighbor     = Location + N;
		FVector    WallOffset   = FVector(Neighbor - Location) * GlobalProp::CellSize * 0.5f;
		FRotator   WallRotation = Direction(Location, Neighbor) + FRotator(0, 90, 0);


		if (!Grid->InBounds(Neighbor))
		{
			AddMeshPoint(WallPoints, Location, WallOffset, WallRotation);
			continue;
		}


		const ECellType NTile = (*Grid)[Neighbor];

		// Walls with Rooms are generated by the Room.
		if (NTile == ECellType::Room) continue;
		if (NTile == ECellType::Hallway) continue;

		// In low cases, if stairs are side-by-side, do not build a wall.
		if (NTile == ECellType::Stairs)
		{
			const FStair* Stair = FindStairExactly(Neighbor, N);
			if (Stair != nullptr) continue;
		}

		AddMeshPoint(WallPoints, Location, WallOffset, WallRotation);
	}
}

void UPLG3DSubsystem::SpecifyCornerPoints(const FIntVector& Location)
{
	const FIntVector FBArray[] = {FIntVector(1, 0, 0), FIntVector(-1, 0, 0)}; // Front-Back
	const FIntVector LRArray[] = {FIntVector(0, -1, 0), FIntVector(0, 1, 0)}; // Left-Right

	auto IsValidNeighborForCorner = [this](const FIntVector& InLocation, const FIntVector& Dir, bool& IsStair) -> bool
	{
		IsStair                   = false;
		const FIntVector Neighbor = InLocation + Dir;
		if (!Grid->InBounds(Neighbor)) return false;

		const ECellType TileType = (*Grid)[Neighbor];
		if (TileType == ECellType::Hallway) return true;

		if (TileType == ECellType::Stairs)
		{
			IsStair             = true;
			const FStair* Stair = FindStairExactly(Neighbor, Dir);
			return Stair != nullptr;
		}

		return false;
	};

	for (const FIntVector& FB : FBArray)
	{
		for (const FIntVector& LR : LRArray)
		{
			bool FBIsStair = false;
			if (!IsValidNeighborForCorner(Location, FB, FBIsStair)) continue;

			bool LRIsStair = false;
			if (!IsValidNeighborForCorner(Location, LR, LRIsStair)) continue;

			FIntVector      Diagonal     = Location + FB + LR;
			const ECellType DiagonalTile = (*Grid)[Diagonal];
			if (DiagonalTile == ECellType::Hallway) continue;
			if (DiagonalTile == ECellType::Stairs)
			{
				// Handling for double stairs.
				if (FBIsStair && FindStairExactly(Diagonal, FB) != nullptr) continue;
				if (LRIsStair && FindStairExactly(Diagonal, LR) != nullptr) continue;

				// If it's a stair entrance, don't place a corner.
				if (FindStairExactly(Diagonal) != nullptr) continue;
			}

			FVector  Offset   = FVector(Diagonal - Location) * GlobalProp::CellSize * 0.495f;
			FRotator Rotation = Direction(Location, Diagonal) - FRotator(0, 45, 0);
			AddMeshPoint(CornerPoints, Location, Offset, Rotation);
		}
	}
}

FStair* UPLG3DSubsystem::SpecifyStairWallPoints(const FIntVector& Location)
{
	FStair* Stair = FindStair(Location);
	if (Stair == nullptr) return nullptr;

	const FIntVector Diagonal = Stair->Position + FIntVector(0, 0, 1);
	const FRotator   R        = (-FVector(Stair->GetDirectionXY())).Rotation();
	const FRotator   Rotation = R + FRotator(0, 90, 0);

	const FVector DiagonalWallOffset = -FVector(Stair->GetDirectionXY()) * GlobalProp::CellSize * 0.5f;
	AddMeshPoint(WallPoints, Diagonal, DiagonalWallOffset, Rotation);

	const FVector TrimOffset = -FVector(Stair->GetDirectionXY()) * GlobalProp::CellSize * 0.495f;
	AddMeshPoint(TrimPoints, Diagonal, TrimOffset, Rotation);

	const FIntVector RDir = Stair->GetRightDirectionXY();

	for (FIntVector StairPos : Stair->GetAllPositionsWithin())
	{
		const FIntVector RNeighbor = StairPos + RDir;
		const FIntVector LNeighbor = StairPos - RDir;

		for (FIntVector Neighbor : {RNeighbor, LNeighbor})
		{
			FVector  WallOffset   = FVector(Neighbor - StairPos) * GlobalProp::CellSize * 0.5f;
			FRotator WallRotation = Direction(StairPos, Neighbor) + FRotator(0, 90, 0);

			if (!Grid->InBounds(Neighbor))
			{
				AddMeshPoint(WallPoints, StairPos, WallOffset, WallRotation);
				if (StairPos.Z == Stair->EndPosition.Z)
				{
					AddMeshPoint(TrimPoints, StairPos, WallOffset, WallRotation);
				}

				continue;
			}

			const ECellType Tile = (*Grid)[Neighbor];

			if (StairPos.Z == Stair->EndPosition.Z)
			{
				if (Tile != ECellType::Stairs)
				{
					AddMeshPoint(TrimPoints, StairPos, WallOffset, WallRotation);
				}
				else
				{
					if (const FStair* NeighborStair = FindStair(Neighbor))
					{
						if (Stair->Position.Z != NeighborStair->Position.Z &&
						    Distance(Stair->Position, NeighborStair->Position) != 1.f &&
						    Stair->GetRotation() != NeighborStair->GetRotation())
						{
							AddMeshPoint(TrimPoints, StairPos, WallOffset, WallRotation);
						}
					}
				}
			}

			if (Tile == ECellType::Room) continue;
			if (Tile == ECellType::Stairs)
			{
				if (const FStair* NeighborStair = FindStair(Neighbor))
				{
					if (Stair->Position.Z == NeighborStair->Position.Z)
					{
						if (Distance(Stair->Position, NeighborStair->Position) == 1.f)
						{
							if (Stair->GetRotation() == NeighborStair->GetRotation()) continue;
						}
					}
				}
			}

			AddMeshPoint(WallPoints, StairPos, WallOffset, WallRotation);
		}
	}

	return Stair;
}

void UPLG3DSubsystem::AddMeshPoint(TArray<FTransform>& OutMeshArray,
                                   const FIntVector&   Coordinate,
                                   const FVector&      Offset,
                                   const FRotator&     InRotation)
{
	const FVector Location = GetExactVector(Coordinate);
	OutMeshArray.Add(FTransform(InRotation, Location + Offset));
}

void UPLG3DSubsystem::ResetAll()
{
	FloorPoints.Empty();
	StairPoints.Empty();
	WallPoints.Empty();
	CeilingPoints.Empty();
	CornerPoints.Empty();
	TrimPoints.Empty();

	Rooms.Empty();
	Stairs.Empty();
	Delaunay.Reset();
	SelectedEdges.Empty();

	ResetGrid();

	if (bShowDebugLinesDelaunay || bShowDebugLinesMST || bShowDebugLinesPathfind)
	{
		FlushPersistentDebugLines(GetWorld());
	}

	const int32 InSeed = HashCombineFast(RandomStream.GetInitialSeed(), ++ResetCount);
	RandomStream       = FRandomStream(InSeed);

	UE_LOG(LogTemp, Warning, TEXT("Reset, New Seed: %d"), InSeed);
}

void UPLG3DSubsystem::ResetGrid()
{
	Grid.Reset();
	Grid = MakeUnique<TGrid3D<ECellType>>(GridSize);

	for (int32 z = 0; z < GridSize.Z; ++z)
	{
		for (int32 y = 0; y < GridSize.Y; ++y)
		{
			for (int32 x = 0; x < GridSize.X; ++x)
			{
				(*Grid)[FIntVector(x, y, z)] = ECellType::None;
			}
		}
	}
}

bool UPLG3DSubsystem::HasWall(const FIntVector& Cell, const FIntVector& Dir) const
{
	const FIntVector Adj = Cell + Dir;

	// If outside the map, it's definitely a wall.
	if (!Grid->InBounds(Adj)) return true;

	const ECellType Tile = (*Grid)[Adj];
	if (Tile == ECellType::Hallway) return false; // Hallway -> Not a wall

	if (Tile == ECellType::Stairs)
	{
		// If it's a stair entrance, there is no wall.
		if (FindStairExactly(Adj, Dir) != nullptr) return false;
	}

	// Room / None / (Stairs but not an entrance) -> Wall
	return true;
}

const FStair* UPLG3DSubsystem::FindStairExactly(const FIntVector& Location, const FIntVector& Direction) const
{
	return Stairs.FindByPredicate([Location, Direction](const FStair& S)
	{
		if (Direction == FIntVector::ZeroValue)
		{
			return Location == S.Position || Location == S.EndPosition;
		}

		const FIntVector SDir    = S.GetDirectionXY();
		const FIntVector SEndDir = FIntVector::ZeroValue - SDir;
		return (Location == S.Position && Direction == SDir) ||
		       (Location == S.EndPosition && Direction == SEndDir);
	});
}

bool UPLG3DSubsystem::HasDoorHere(const FVector& Location) const
{
	for (const FRoom& Room : Rooms)
	{
		const bool bContains = Room.DoorPoints.ContainsByPredicate([Location](const FTransform& Point)
		{
			return Point.GetLocation().Equals(Location);
		});

		if (bContains) return true;
	}
	return false;
}
