// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBase.h"
#include "TriggerCylinder.generated.h"

/** A cylinder shaped trigger, used to generate overlap events in the level. Works like Trigger Box, Sphere and Capsule. */
UCLASS()
class CYLINDERCOLLISION_API ATriggerCylinder : public ATriggerBase
{
	GENERATED_BODY()

public:
	ATriggerCylinder(const FObjectInitializer& ObjectInitializer);

#if WITH_EDITOR
	//~ Begin AActor Interface
	/** Changes the cylinder size instead of the actor scale: X or Y changes the radius, Z changes the half height. */
	virtual void EditorApplyScale(const FVector& DeltaScale, const FVector* PivotLocation, bool bAltDown, bool bShiftDown, bool bCtrlDown) override;
	//~ End AActor Interface
#endif
};
