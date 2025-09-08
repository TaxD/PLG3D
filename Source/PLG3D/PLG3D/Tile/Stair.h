#pragma once

struct FStair
{
	FIntVector Position;
	FIntVector EndPosition;

	FStair(const FIntVector& InPosition, const FIntVector& InEndPosition)
		: Position(InPosition), EndPosition(InEndPosition)
	{
	}

	FRotator GetRotation() const
	{
		FVector Direction = FVector(EndPosition - Position);
		return Direction.Rotation();
	}

	FIntVector GetDirectionXY() const
	{
		FIntVector Dir = EndPosition - Position;
		Dir.Z          = 0;
		return Dir;
	}

	FIntVector GetRightDirectionXY() const
	{
		const FVector RightVector = FRotationMatrix(GetRotation()).GetUnitAxis(EAxis::Y);

		const int32 X = FMath::RoundToInt(RightVector.X);
		const int32 Y = FMath::RoundToInt(RightVector.Y);

		return FIntVector(X, Y, 0);
	}

	FIntVector GetEntrance() const
	{
		const FIntVector Dir = GetDirectionXY();
		return Position - Dir;
	}

	FIntVector GetExit() const
	{
		const FIntVector Dir = GetDirectionXY();
		return EndPosition + Dir;
	}

	TSet<FIntVector> GetAllPositionsWithin() const
	{
		const FIntVector HorizontalDelta = FIntVector(EndPosition.X - Position.X, EndPosition.Y - Position.Y, 0);
		const FIntVector VerticalDelta   = FIntVector(0, 0, EndPosition.Z - Position.Z);
		return {
			Position,
			Position + HorizontalDelta,
			Position + VerticalDelta,
			Position + VerticalDelta + HorizontalDelta,
		};
	}

	bool Contains(const FIntVector& InPosition) const
	{
		for (const FIntVector& Tile : GetAllPositionsWithin())
		{
			if (Tile == InPosition) return true;
		}
		return false;
	}

	bool operator==(const FStair& Other) const
	{
		return Position == Other.Position && EndPosition == Other.EndPosition;
	}
};
