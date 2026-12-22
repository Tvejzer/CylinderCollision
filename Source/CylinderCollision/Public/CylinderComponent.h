// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ShapeComponent.h"
#include "CylinderComponent.generated.h"

/**
 * A cylinder generally used for simple collision. Works like Box, Sphere and Capsule Collision.
 * The cylinder stands along the local Z axis.
 *
 * Unreal physics has no cylinder primitive, so the collision is a convex prism with NumSides sides
 * whose corners lie on the circle. The wireframe shows exactly the shape that collides.
 * A different X and Y scale gives an elliptical cylinder.
 */
UCLASS(ClassGroup = "Collision", editinlinenew, hidecategories = (Object, LOD, Lighting, TextureStreaming), meta = (DisplayName = "Cylinder Collision", BlueprintSpawnableComponent))
class CYLINDERCOLLISION_API UCylinderComponent : public UShapeComponent
{
	GENERATED_BODY()

public:
	/** Sides of the collision prism. 24 keeps it within 0.9% of a true circle. */
	static constexpr int32 NumSides = 24;

	UCylinderComponent(const FObjectInitializer& ObjectInitializer);

	/**
	 * Change the cylinder size. This is the unscaled size, before component scale is applied.
	 * @param	InRadius: radius of the cylinder.
	 * @param	InHalfHeight: distance from the center to the top or bottom cap.
	 * @param	bUpdateOverlaps: if true and this shape is registered and collides, updates touching array for owner actor.
	 */
	UFUNCTION(BlueprintCallable, Category = "Components|Cylinder")
	void SetCylinderSize(float InRadius, float InHalfHeight, bool bUpdateOverlaps = true);

	/** Set the unscaled radius. */
	UFUNCTION(BlueprintCallable, Category = "Components|Cylinder")
	void SetCylinderRadius(float Radius, bool bUpdateOverlaps = true);

	/** Set the unscaled half height. */
	UFUNCTION(BlueprintCallable, Category = "Components|Cylinder")
	void SetCylinderHalfHeight(float HalfHeight, bool bUpdateOverlaps = true);

	/** Radius with component scale applied. With a different X and Y scale this is the smaller radius. */
	UFUNCTION(BlueprintPure, Category = "Components|Cylinder")
	float GetScaledCylinderRadius() const;

	/** Half height with component scale applied. */
	UFUNCTION(BlueprintPure, Category = "Components|Cylinder")
	float GetScaledCylinderHalfHeight() const;

	/** Radius, ignoring component scale. */
	UFUNCTION(BlueprintPure, Category = "Components|Cylinder")
	float GetUnscaledCylinderRadius() const
	{
		return CylinderRadius;
	}

	/** Half height, ignoring component scale. */
	UFUNCTION(BlueprintPure, Category = "Components|Cylinder")
	float GetUnscaledCylinderHalfHeight() const
	{
		return CylinderHalfHeight;
	}

	/** Sets the size without a render or physics update. Use this in a C++ constructor. */
	void InitCylinderSize(float InRadius, float InHalfHeight)
	{
		CylinderRadius = FMath::Max(0.f, InRadius);
		CylinderHalfHeight = FMath::Max(0.f, InHalfHeight);
	}

	//~ Begin UObject Interface
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	//~ End UObject Interface

	//~ Begin USceneComponent Interface
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
	virtual void CalcBoundingCylinder(float& OutRadius, float& OutHalfHeight) const override;
	//~ End USceneComponent Interface

	//~ Begin UPrimitiveComponent Interface
	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	virtual bool IsZeroExtent() const override;
	virtual bool AreSymmetricRotations(const FQuat& A, const FQuat& B, const FVector& Scale3D) const override;
	//~ End UPrimitiveComponent Interface

	//~ Begin UShapeComponent Interface
	virtual void UpdateBodySetup() override;
	//~ End UShapeComponent Interface

protected:
	/** Radius of the cylinder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Shape, meta = (ClampMin = "0", UIMin = "0"))
	float CylinderRadius;

	/** Half height, from the center to the top or bottom cap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Shape, meta = (ClampMin = "0", UIMin = "0"))
	float CylinderHalfHeight;

private:
	/** Reads UShapeComponent::LineThickness where the engine version has it, otherwise returns 0 (thin lines). */
	template <typename InComponentType>
	static auto FindLineThickness(const InComponentType* Component, int) -> decltype(static_cast<float>(Component->LineThickness))
	{
		return Component->LineThickness;
	}
	template <typename InComponentType>
	static float FindLineThickness(const InComponentType*, long)
	{
		return 0.f;
	}

	UBodySetup* GetShapeBodySetup() const;
	bool BodySetupMatchesSize(const UBodySetup* Setup) const;
	void BuildCollisionShape(UBodySetup* Setup) const;
};
