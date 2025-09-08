#include "Room.h"


TArray<FIntVector> FRoom::GetAllPositionsWithin() const
{
	TArray<FIntVector> Positions;
	for (int32 Z = Position.Z; Z < Position.Z + Size.Z; ++Z)
	{
		for (int32 Y = Position.Y; Y < Position.Y + Size.Y; ++Y)
		{
			for (int32 X = Position.X; X < Position.X + Size.X; ++X)
			{
				Positions.Add(FIntVector(X, Y, Z));
			}
		}
	}
	return Positions;
}


TArray<FTransform> FRoom::GetInstallableWallPositions() const
{
	TArray<FTransform> Positions;

	auto HasDoorHere = [&](const FVector& Loc) -> bool
	{
		constexpr float DoorTolerance = 10.f;
		constexpr float ToleranceSqr  = FMath::Square(DoorTolerance);

		for (const FTransform& Point : DoorPoints)
		{
			if (FVector::DistSquared(Point.GetLocation(), Loc) <= ToleranceSqr) return true;
		}

		return false;
	};


	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			const FVector TileCenter = FVector(Position.X + X + 0.5f,
			                                   Position.Y + Y + 0.5f,
			                                   Position.Z) * GlobalProp::CellSize;


			if (X == 0 || X == Size.X - 1 || Y == 0 || Y == Size.Y - 1)
			{
				if (X == 0) // West.
				{
					FVector  Loc = TileCenter + FVector(-GlobalProp::CellSize * 0.5f, 0.f, 0.f);
					FRotator Rot = FRotator(0.f, -90.f, 0.f);

					if (!HasDoorHere(Loc)) Positions.Add(FTransform(Rot, Loc));
				}
				if (X == Size.X - 1) // East.
				{
					FVector  Loc = TileCenter + FVector(GlobalProp::CellSize * 0.5f, 0.f, 0.f);
					FRotator Rot = FRotator(0.f, 90.f, 0.f);

					if (!HasDoorHere(Loc)) Positions.Add(FTransform(Rot, Loc));
				}
				if (Y == 0) // South.
				{
					FVector  Loc = TileCenter + FVector(0.f, -GlobalProp::CellSize * 0.5f, 0.f);
					FRotator Rot = FRotator::ZeroRotator;

					if (!HasDoorHere(Loc)) Positions.Add(FTransform(Rot, Loc));
				}
				if (Y == Size.Y - 1) // North.
				{
					FVector  Loc = TileCenter + FVector(0.f, GlobalProp::CellSize * 0.5f, 0.f);
					FRotator Rot = FRotator(0.f, 180.f, 0.f);

					if (!HasDoorHere(Loc)) Positions.Add(FTransform(Rot, Loc));
				}
			}
		}
	}
	return Positions;
}
