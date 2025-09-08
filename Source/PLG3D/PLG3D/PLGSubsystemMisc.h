#pragma once

#include "CoreMinimal.h"
#include "PLGSubsystemMisc.generated.h"

enum class ECellType : uint8_t
{
	None,
	Room,
	Hallway,
	Stairs
};

USTRUCT()
struct FRoomSize
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FIntVector2 Min = FIntVector2::ZeroValue;
	UPROPERTY(EditAnywhere)
	FIntVector2 Max = FIntVector2::ZeroValue;
};

namespace GlobalProp
{
	constexpr float CellSize = 500.f;
}
