// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

#include "TriggerCylinder.h"

#include "Components/BillboardComponent.h"
#include "CylinderComponent.h"

ATriggerCylinder::ATriggerCylinder(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCylinderComponent>(TEXT("CollisionComp")))
{
	UCylinderComponent* CylinderCollisionComponent = CastChecked<UCylinderComponent>(GetCollisionComponent());

	// Same collision preset, color and size as the engine's trigger box.
	CylinderCollisionComponent->SetCollisionProfileName(TEXT("Trigger"));
	CylinderCollisionComponent->ShapeColor = FColor(100, 255, 100, 255);
	CylinderCollisionComponent->InitCylinderSize(40.f, 40.f);

#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* TriggerSpriteComponent = GetSpriteComponent())
	{
		TriggerSpriteComponent->SetupAttachment(CylinderCollisionComponent);
	}
#endif
}

#if WITH_EDITOR
void ATriggerCylinder::EditorApplyScale(const FVector& DeltaScale, const FVector* PivotLocation, bool bAltDown, bool bShiftDown, bool bCtrlDown)
{
	// Converts the scale gizmo's movement to world units.
	const float UnitsPerScale = AActor::bUsePercentageBasedScaling ? 500.f : 5.f;
	const FVector SizeChange = DeltaScale * UnitsPerScale;

	// The cylinder stays round, so the axis that was dragged further decides the radius.
	const double RadiusChange = FMath::Abs(SizeChange.X) > FMath::Abs(SizeChange.Y) ? SizeChange.X : SizeChange.Y;

	UCylinderComponent* CylinderCollisionComponent = CastChecked<UCylinderComponent>(GetCollisionComponent());
	CylinderCollisionComponent->SetCylinderSize(
		CylinderCollisionComponent->GetUnscaledCylinderRadius() + static_cast<float>(RadiusChange),
		CylinderCollisionComponent->GetUnscaledCylinderHalfHeight() + static_cast<float>(SizeChange.Z));
}
#endif
