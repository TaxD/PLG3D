// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Tile/Room.h"
#include "PLG3DGenerator.generated.h"

UCLASS()
class APLG3DGenerator : public AActor
{
	GENERATED_BODY()

public:
	void Generate();

private:
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> FloorMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> WallMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> DoorMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> StairMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> CeilingMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> CornerMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	TObjectPtr<UStaticMesh> TrimMesh;


	void PlaceRooms(const TArray<FRoom>& Rooms);
	void PlaceMesh(UStaticMesh* Mesh, const TArray<FTransform>& MeshPoints);


	UInstancedStaticMeshComponent* GetISMC(UStaticMesh* Mesh);

	UPROPERTY(Transient)
	TMap<TObjectPtr<UStaticMesh>, TObjectPtr<UInstancedStaticMeshComponent>> ISMCMap;
};
