// Fill out your copyright notice in the Description page of Project Settings.


#include "PLG3DGenerator.h"
#include "PLG3DSubsystem.h"


void APLG3DGenerator::Generate()
{
	const UPLG3DSubsystem* PLGSubsystem = GetWorld()->GetSubsystem<UPLG3DSubsystem>();
	if (!ensure(PLGSubsystem != nullptr)) return;

	PlaceRooms(PLGSubsystem->GetRooms());

	PlaceMesh(FloorMesh, PLGSubsystem->GetFloorPoints());
	PlaceMesh(WallMesh, PLGSubsystem->GetWallPoints());
	PlaceMesh(CeilingMesh, PLGSubsystem->GetCeilingPoints());
	PlaceMesh(CornerMesh, PLGSubsystem->GetCornerPoints());
	PlaceMesh(TrimMesh, PLGSubsystem->GetTrimPoints());
	PlaceMesh(StairMesh, PLGSubsystem->GetStairPoints());
}


void APLG3DGenerator::PlaceRooms(const TArray<FRoom>& Rooms)
{
	TArray<FTransform> RoomPoints;
	for (const FRoom& Room : Rooms)
	{
		PlaceMesh(WallMesh, Room.GetInstallableWallPositions());
		PlaceMesh(DoorMesh, Room.DoorPoints);

		FTransform Transform;
		Transform.SetLocation(Room.GetExactCenter());
		Transform.SetScale3D(FVector(Room.Size));
		RoomPoints.Add(Transform);
	}
	PlaceMesh(FloorMesh, RoomPoints);
}

void APLG3DGenerator::PlaceMesh(UStaticMesh* Mesh, const TArray<FTransform>& MeshPoints)
{
	if (UInstancedStaticMeshComponent* ISMC = GetISMC(Mesh))
	{
		ISMC->AddInstances(MeshPoints, false);
	}
}

UInstancedStaticMeshComponent* APLG3DGenerator::GetISMC(UStaticMesh* Mesh)
{
	if (!Mesh) return nullptr;

	TObjectPtr<UInstancedStaticMeshComponent>& ISMCRef = ISMCMap.FindOrAdd(Mesh);

	if (!ISMCRef)
	{
		ISMCRef = NewObject<UInstancedStaticMeshComponent>(this);
		ISMCRef->SetStaticMesh(Mesh);
		ISMCRef->SetCollisionProfileName(TEXT("BlockAll"));
		ISMCRef->SetupAttachment(GetRootComponent());
		ISMCRef->RegisterComponent();
	}
	return ISMCRef.Get();
}
