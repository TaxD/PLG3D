#include "Pathfinder3D.h"

//  □□■
// ■▨▨
const FIntVector FPathfinder3D::Neighbors[12] = {
	// 1 cell in front, back, left, and right.
	FIntVector(1, 0, 0),
	FIntVector(-1, 0, 0),
	FIntVector(0, 1, 0),
	FIntVector(0, -1, 0),

	// 3 cells front/back/left/right, 1 cell up. For ascending stairs.
	FIntVector(3, 0, 1),
	FIntVector(-3, 0, 1),
	FIntVector(0, 3, 1),
	FIntVector(0, -3, 1),

	// 3 cells front/back/left/right, 1 cell down. For descending stairs.
	FIntVector(3, 0, -1),
	FIntVector(-3, 0, -1),
	FIntVector(0, 3, -1),
	FIntVector(0, -3, -1),
};

FPathfinder3D::FPathfinder3D(const FIntVector& Size) : Grid(Size)
{
	for (int32 X = 0; X < Size.X; X++)
	{
		for (int32 Y = 0; Y < Size.Y; Y++)
		{
			for (int32 Z = 0; Z < Size.Z; Z++)
			{
				FIntVector Position(X, Y, Z);
				Grid[Position] = new FNode(Position);
			}
		}
	}
}

FPathfinder3D::~FPathfinder3D()
{
	for (int32 X = 0; X < Grid.Size.X; X++)
	{
		for (int32 Y = 0; Y < Grid.Size.Y; Y++)
		{
			for (int32 Z = 0; Z < Grid.Size.Z; Z++)
			{
				delete Grid[FIntVector(X, Y, Z)];
			}
		}
	}
}


TArray<FIntVector> FPathfinder3D::FindPath(
	const FIntVector&                           Start,
	const FIntVector&                           End,
	const TFunction<FPathCost(FNode*, FNode*)>& CostFunction)
{
	ResetNodes();
	Queue.Clear();
	Closed.Empty();

	FNode* StartNode = Grid[Start];
	StartNode->Cost  = 0.0f;
	Queue.Enqueue(StartNode, 0.0f);

	while (Queue.Num() > 0)
	{
		FNode* Node = Queue.Dequeue();
		Closed.Add(Node);

		if (Node->Position == End) return ReconstructPath(Node);

		for (const FIntVector& Offset : Neighbors)
		{
			// Check if it's outside the Grid bounds.
			FIntVector NeighborPos = Node->Position + Offset;
			if (!Grid.InBounds(NeighborPos)) continue;

			// Check if it is a closed node.
			FNode* Neighbor = Grid[NeighborPos];
			if (Closed.Contains(Neighbor)) continue;

			// Check if it is included in the previous path.
			if (Node->PreviousSet.Contains(Neighbor->Position)) continue;

			const FPathCost PathCost = CostFunction(Node, Neighbor);
			if (!PathCost.bTraversable) continue;

			if (PathCost.bIsStairs)
			{
				const int32      XDir = FMath::Clamp(Offset.X, -1, 1);
				const int32      YDir = FMath::Clamp(Offset.Y, -1, 1);
				const FIntVector VerticalOffset(0, 0, Offset.Z);
				const FIntVector HorizontalOffset(XDir, YDir, 0);

				if (Node->PreviousSet.Contains(Node->Position + HorizontalOffset) ||
				    Node->PreviousSet.Contains(Node->Position + HorizontalOffset * 2) ||
				    Node->PreviousSet.Contains(Node->Position + VerticalOffset + HorizontalOffset) ||
				    Node->PreviousSet.Contains(Node->Position + VerticalOffset + HorizontalOffset * 2))
				{
					continue;
				}
			}

			if (PathCost.ExistingStairs)
			{
				const FStair* Stair     = PathCost.ExistingStairs;
				bool          bContains = false;
				for (FIntVector Prev : Node->PreviousSet)
				{
					if (Stair->Contains(Prev))
					{
						bContains = true;
						break;
					}
				}

				if (bContains) continue;

				FIntVector NewPos = NeighborPos == Stair->Position ? Stair->GetExit() : Stair->GetEntrance();

				// Check if it is a closed node.
				Neighbor = Grid[NewPos];
				if (Closed.Contains(Neighbor)) continue;

				// Check if it is included in the previous path.
				if (Node->PreviousSet.Contains(Neighbor->Position)) continue;
			}


			const float NewCost = Node->Cost + PathCost.Cost;

			if (NewCost < Neighbor->Cost)
			{
				Neighbor->Previous = Node;
				Neighbor->Cost     = NewCost;

				Queue.Contains(Neighbor)
					? Queue.UpdatePriority(Neighbor, NewCost)
					: Queue.Enqueue(Neighbor, Neighbor->Cost);

				Neighbor->PreviousSet.Empty();
				Neighbor->PreviousSet.Append(Node->PreviousSet);
				Neighbor->PreviousSet.Add(Node->Position);

				if (PathCost.bIsStairs)
				{
					const int32      XDir = FMath::Clamp(Offset.X, -1, 1);
					const int32      YDir = FMath::Clamp(Offset.Y, -1, 1);
					const FIntVector VerticalOffset(0, 0, Offset.Z);
					const FIntVector HorizontalOffset(XDir, YDir, 0);

					Neighbor->PreviousSet.Add(Node->Position + HorizontalOffset);
					Neighbor->PreviousSet.Add(Node->Position + HorizontalOffset * 2);
					Neighbor->PreviousSet.Add(Node->Position + VerticalOffset + HorizontalOffset);
					Neighbor->PreviousSet.Add(Node->Position + VerticalOffset + HorizontalOffset * 2);
				}

				if (PathCost.ExistingStairs)
				{
					Neighbor->PreviousSet.Append(PathCost.ExistingStairs->GetAllPositionsWithin());
				}
			}
		}
	}

	return TArray<FIntVector>();
}

void FPathfinder3D::ResetNodes()
{
	for (int32 X = 0; X < Grid.Size.X; X++)
	{
		for (int32 Y = 0; Y < Grid.Size.Y; Y++)
		{
			for (int32 Z = 0; Z < Grid.Size.Z; Z++)
			{
				FNode* Node    = Grid[FIntVector(X, Y, Z)];
				Node->Previous = nullptr;
				Node->Cost     = FLT_MAX;
				Node->PreviousSet.Empty();
			}
		}
	}
}

TArray<FIntVector> FPathfinder3D::ReconstructPath(const FNode* Node)
{
	TArray<FIntVector> Result;
	TArray<FIntVector> PathStack;

	// Push the path onto the stack in reverse order.
	while (Node != nullptr)
	{
		PathStack.Add(Node->Position);
		Node = Node->Previous;
	}

	// Pop from the stack and add to the result in the correct order.
	while (PathStack.Num() > 0)
	{
		Result.Add(PathStack.Pop());
	}

	return Result;
}
