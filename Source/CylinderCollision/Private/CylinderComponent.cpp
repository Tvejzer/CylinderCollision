// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

#include "CylinderComponent.h"

#include "Chaos/Convex.h"
#include "Misc/EngineVersionComparison.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/ConvexElem.h"
#include "PrimitiveSceneProxy.h"
#include "SceneManagement.h"
#include "SceneView.h"
#include "UObject/UObjectArray.h"

#include <type_traits>

// These headers were split out of SceneManagement.h and SceneView.h in some engine versions.
#if __has_include("PrimitiveDrawingUtils.h")
#include "PrimitiveDrawingUtils.h"
#endif
#if __has_include("PrimitiveViewRelevance.h")
#include "PrimitiveViewRelevance.h"
#endif

namespace UE::CylinderCollision::Private
{
	// A zero-sized convex is invalid, so the physics shape never gets smaller than this.
	constexpr float MinSize = 0.1f;

	// Own constants, because the UE_ prefixed ones do not exist in every 5.x version.
	constexpr float Pi = 3.1415926535897932f;
	constexpr float Tolerance = 1.e-4f;

	// UE 5.4 replaced the shared pointer to the convex with a reference counted one.
#if UE_VERSION_OLDER_THAN(5, 4, 0)
	using FConvexRef = TSharedPtr<Chaos::FConvex, ESPMode::ThreadSafe>;
#else
	using FConvexRef = Chaos::FConvexPtr;
#endif

	void SetConvex(FKConvexElem& Elem, FConvexRef&& Convex)
	{
#if UE_VERSION_OLDER_THAN(5, 4, 0)
		Elem.SetChaosConvexMesh(MoveTemp(Convex));
#else
		Elem.SetConvexMeshObject(MoveTemp(Convex));
#endif
	}

	/** Uses the constructor that takes mass properties where the engine has it. Older ones estimate the mass from the bounding box. */
	template <typename InConvexType, typename InPlaneType, typename InVectorType, typename InRealType>
	InConvexType* NewConvex(TArray<InPlaneType>&& Planes, TArray<TArray<int32>>&& Faces, TArray<InVectorType>&& Vertices,
		const InVectorType& Max, const InRealType Volume, const InVectorType& Inertia)
	{
		if constexpr (std::is_constructible_v<InConvexType, TArray<InPlaneType>&&, TArray<TArray<int32>>&&, TArray<InVectorType>&&,
			const InVectorType&, const InVectorType&, InRealType, InVectorType, const Chaos::FRotation3&, bool>)
		{
			// Regular means that every corner touches exactly three faces.
			constexpr bool bIsRegular = true;
			return new InConvexType(MoveTemp(Planes), MoveTemp(Faces), MoveTemp(Vertices),
				-Max, Max, Volume, Inertia, Chaos::FRotation3::Identity, bIsRegular);
		}
		else
		{
			return new InConvexType(MoveTemp(Planes), MoveTemp(Faces), MoveTemp(Vertices));
		}
	}

	/** Closed prism with corners on the circle. Built directly, so nothing is cooked in the editor or in a packaged game. */
	FConvexRef MakeConvex(const float Radius, const float HalfHeight, TArray<FVector>& OutVertices)
	{
		using FVec3Type = Chaos::FConvex::FVec3Type;
		using FPlaneType = Chaos::FConvex::FPlaneType;
		constexpr int32 NumSides = UCylinderComponent::NumSides;

		// Vertices 0..NumSides-1 are the bottom ring, NumSides..2*NumSides-1 the top ring.
		TArray<FVec3Type> Vertices;
		Vertices.SetNum(2 * NumSides);
		for (int32 Side = 0; Side < NumSides; ++Side)
		{
			float Sin;
			float Cos;
			FMath::SinCos(&Sin, &Cos, 2.f * Pi * Side / NumSides);
			Vertices[Side] = FVec3Type(Radius * Cos, Radius * Sin, -HalfHeight);
			Vertices[Side + NumSides] = FVec3Type(Radius * Cos, Radius * Sin, HalfHeight);
		}

		// Faces wind counter-clockwise around their outward normal.
		TArray<FPlaneType> Planes;
		TArray<TArray<int32>> Faces;
		Planes.Reserve(NumSides + 2);
		Faces.Reserve(NumSides + 2);

		TArray<int32>& Bottom = Faces.AddDefaulted_GetRef();
		for (int32 Side = NumSides - 1; Side >= 0; --Side)
		{
			Bottom.Add(Side);
		}
		Planes.Add(FPlaneType(Vertices[0], FVec3Type(0.f, 0.f, -1.f)));

		TArray<int32>& Top = Faces.AddDefaulted_GetRef();
		for (int32 Side = 0; Side < NumSides; ++Side)
		{
			Top.Add(Side + NumSides);
		}
		Planes.Add(FPlaneType(Vertices[NumSides], FVec3Type(0.f, 0.f, 1.f)));

		for (int32 Side = 0; Side < NumSides; ++Side)
		{
			const int32 Next = (Side + 1) % NumSides;
			Faces.Add({ Side, Next, Next + NumSides, Side + NumSides });

			float Sin;
			float Cos;
			FMath::SinCos(&Sin, &Cos, 2.f * Pi * (Side + 0.5f) / NumSides);
			Planes.Add(FPlaneType(Vertices[Side], FVec3Type(Cos, Sin, 0.f)));
		}

		OutVertices.Reset(Vertices.Num());
		for (const FVec3Type& Vertex : Vertices)
		{
			OutVertices.Add(FVector(Vertex[0], Vertex[1], Vertex[2]));
		}

		// Mass properties of the round cylinder, so simulated bodies roll and balance like one.
		const float Height = 2.f * HalfHeight;
		const float Volume = Pi * Radius * Radius * Height;
		const float InertiaXY = (3.f * Radius * Radius + Height * Height) / 12.f;
		const float InertiaZ = 0.5f * Radius * Radius;

		const FVec3Type Max(Radius, Radius, HalfHeight);
		return FConvexRef(NewConvex<Chaos::FConvex>(MoveTemp(Planes), MoveTemp(Faces), MoveTemp(Vertices),
			Max, Volume, FVec3Type(InertiaXY, InertiaXY, InertiaZ)));
	}

	/** Draws the same wireframe the other shape components draw. */
	class FCylinderSceneProxy final : public FPrimitiveSceneProxy
	{
	public:
		FCylinderSceneProxy(const UCylinderComponent* InComponent, const float InLineThickness)
			: FPrimitiveSceneProxy(InComponent)
			, Color(InComponent->ShapeColor)
			, Radius(InComponent->GetUnscaledCylinderRadius())
			, HalfHeight(InComponent->GetUnscaledCylinderHalfHeight())
			, LineThickness(InLineThickness)
			, bDrawOnlyIfSelected(InComponent->bDrawOnlyIfSelected)
		{
			bWillEverBeLit = false;
		}

		virtual SIZE_T GetTypeHash() const override
		{
			static size_t UniquePointer;
			return reinterpret_cast<size_t>(&UniquePointer);
		}

		virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& ViewFamily, uint32 VisibilityMap, FMeshElementCollector& Collector) const override
		{
			const FMatrix& Matrix = GetLocalToWorld();
			for (int32 ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
			{
				if (VisibilityMap & (1 << ViewIndex))
				{
					const FLinearColor DrawColor = GetViewSelectionColor(Color, *Views[ViewIndex], IsSelected(), IsHovered(), false, IsIndividuallySelected());
					// The axes carry the scale, so the wireframe follows non-uniform scale like the collision does.
					DrawWireCylinder(Collector.GetPDI(ViewIndex), Matrix.GetOrigin(),
						Matrix.GetScaledAxis(EAxis::X), Matrix.GetScaledAxis(EAxis::Y), Matrix.GetScaledAxis(EAxis::Z),
						DrawColor, Radius, HalfHeight, UCylinderComponent::NumSides, SDPG_World, LineThickness);
				}
			}
		}

		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
		{
			const bool bVisible = !bDrawOnlyIfSelected || IsSelected();
			const bool bShowForCollision = View->Family->EngineShowFlags.Collision && IsCollisionEnabled();

			FPrimitiveViewRelevance Result;
			Result.bDrawRelevance = (IsShown(View) && bVisible) || bShowForCollision;
			Result.bDynamicRelevance = true;
			Result.bShadowRelevance = IsShadowCast(View);
			Result.bEditorPrimitiveRelevance = UseEditorCompositing(View);
			return Result;
		}

		virtual uint32 GetMemoryFootprint() const override
		{
			return sizeof(*this) + GetAllocatedSize();
		}

	private:
		const FColor Color;
		const float Radius;
		const float HalfHeight;
		const float LineThickness;
		const bool bDrawOnlyIfSelected;
	};
}

UCylinderComponent::UCylinderComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, CylinderRadius(32.f)
	, CylinderHalfHeight(32.f)
{
	bUseEditorCompositing = true;
}

void UCylinderComponent::SetCylinderSize(float InRadius, float InHalfHeight, bool bUpdateOverlaps)
{
	CylinderRadius = FMath::Max(0.f, InRadius);
	CylinderHalfHeight = FMath::Max(0.f, InHalfHeight);

	UpdateBounds();
	const UBodySetup* OldBodySetup = GetShapeBodySetup();
	UpdateBodySetup();
	MarkRenderStateDirty();

	if (bPhysicsStateCreated)
	{
		if (GetShapeBodySetup() == OldBodySetup)
		{
			// Swap the geometry in place, which keeps the velocity of a simulating body.
			BodyInstance.UpdateBodyScale(GetComponentTransform().GetScale3D(), true);
		}
		else
		{
			// First resize of a component that shared its archetype's shape.
			RecreatePhysicsState();
		}

		if (bUpdateOverlaps && IsCollisionEnabled() && GetOwner())
		{
			UpdateOverlaps();
		}
	}
}

void UCylinderComponent::SetCylinderRadius(float Radius, bool bUpdateOverlaps)
{
	SetCylinderSize(Radius, CylinderHalfHeight, bUpdateOverlaps);
}

void UCylinderComponent::SetCylinderHalfHeight(float HalfHeight, bool bUpdateOverlaps)
{
	SetCylinderSize(CylinderRadius, HalfHeight, bUpdateOverlaps);
}

float UCylinderComponent::GetScaledCylinderRadius() const
{
	const FVector Scale = GetComponentTransform().GetScale3D().GetAbs();
	return CylinderRadius * static_cast<float>(FMath::Min(Scale.X, Scale.Y));
}

float UCylinderComponent::GetScaledCylinderHalfHeight() const
{
	return CylinderHalfHeight * static_cast<float>(FMath::Abs(GetComponentTransform().GetScale3D().Z));
}

#if WITH_EDITOR
void UCylinderComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	CylinderRadius = FMath::Max(0.f, CylinderRadius);
	CylinderHalfHeight = FMath::Max(0.f, CylinderHalfHeight);

	if (!IsTemplate())
	{
		// Do this before reregistering, so the new size is used for collision.
		UpdateBodySetup();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

FBoxSphereBounds UCylinderComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	const FVector Scale = LocalToWorld.GetScale3D().GetAbs();
	const FVector X = LocalToWorld.GetUnitAxis(EAxis::X) * (Scale.X * CylinderRadius);
	const FVector Y = LocalToWorld.GetUnitAxis(EAxis::Y) * (Scale.Y * CylinderRadius);
	const FVector Z = LocalToWorld.GetUnitAxis(EAxis::Z) * (Scale.Z * CylinderHalfHeight);

	// Exact box around the (possibly elliptical) cylinder.
	const FVector Extent(
		FMath::Sqrt(X.X * X.X + Y.X * Y.X) + FMath::Abs(Z.X),
		FMath::Sqrt(X.Y * X.Y + Y.Y * Y.Y) + FMath::Abs(Z.Y),
		FMath::Sqrt(X.Z * X.Z + Y.Z * Y.Z) + FMath::Abs(Z.Z));
	const double SphereRadius = FMath::Sqrt(FMath::Max(X.SizeSquared(), Y.SizeSquared()) + Z.SizeSquared());

	return FBoxSphereBounds(LocalToWorld.GetLocation(), Extent, SphereRadius);
}

void UCylinderComponent::CalcBoundingCylinder(float& OutRadius, float& OutHalfHeight) const
{
	const FTransform& Transform = GetComponentTransform();
	if (FMath::Abs(Transform.GetUnitAxis(EAxis::Z).Z) > 1.0 - UE::CylinderCollision::Private::Tolerance)
	{
		const FVector Scale = Transform.GetScale3D().GetAbs();
		OutRadius = CylinderRadius * static_cast<float>(FMath::Max(Scale.X, Scale.Y));
		OutHalfHeight = CylinderHalfHeight * static_cast<float>(Scale.Z);
	}
	else
	{
		Super::CalcBoundingCylinder(OutRadius, OutHalfHeight);
	}
}

FPrimitiveSceneProxy* UCylinderComponent::CreateSceneProxy()
{
	return new UE::CylinderCollision::Private::FCylinderSceneProxy(this, FindLineThickness(this, 0));
}

bool UCylinderComponent::IsZeroExtent() const
{
	return CylinderRadius == 0.f || CylinderHalfHeight == 0.f;
}

bool UCylinderComponent::AreSymmetricRotations(const FQuat& A, const FQuat& B, const FVector& Scale3D) const
{
	// Spinning around its own axis changes nothing, unless the scale makes it elliptical.
	return FMath::IsNearlyEqual(FMath::Abs(Scale3D.X), FMath::Abs(Scale3D.Y))
		? A.GetAxisZ().Equals(B.GetAxisZ())
		: A.Equals(B);
}

UBodySetup* UCylinderComponent::GetShapeBodySetup() const
{
	return ShapeBodySetup;
}

bool UCylinderComponent::BodySetupMatchesSize(const UBodySetup* Setup) const
{
	if (!Setup || Setup->AggGeom.ConvexElems.Num() != 1 || !Setup->AggGeom.ConvexElems[0].GetChaosConvexMesh())
	{
		return false;
	}
	const FVector Max = Setup->AggGeom.ConvexElems[0].ElemBox.Max;
	return FMath::IsNearlyEqual(Max.X, FMath::Max(CylinderRadius, UE::CylinderCollision::Private::MinSize), UE::CylinderCollision::Private::Tolerance * FMath::Max(1.0, Max.X))
		&& FMath::IsNearlyEqual(Max.Z, FMath::Max(CylinderHalfHeight, UE::CylinderCollision::Private::MinSize), UE::CylinderCollision::Private::Tolerance * FMath::Max(1.0, Max.Z));
}

void UCylinderComponent::BuildCollisionShape(UBodySetup* Setup) const
{
	// Reuse the element: live physics shapes keep a pointer to it.
	TArray<FKConvexElem>& Elems = Setup->AggGeom.ConvexElems;
	FKConvexElem& Elem = Elems.Num() > 0 ? Elems[0] : Elems.AddDefaulted_GetRef();

	UE::CylinderCollision::Private::FConvexRef Convex = UE::CylinderCollision::Private::MakeConvex(
		FMath::Max(CylinderRadius, UE::CylinderCollision::Private::MinSize),
		FMath::Max(CylinderHalfHeight, UE::CylinderCollision::Private::MinSize),
		Elem.VertexData);
	Elem.UpdateElemBox();
	UE::CylinderCollision::Private::SetConvex(Elem, MoveTemp(Convex));
	Setup->bCreatedPhysicsMeshes = true;
}

void UCylinderComponent::UpdateBodySetup()
{
	// Same-sized components share one body setup through their archetype, like the engine shapes do.
	if (PrepareSharedBodySetup<UCylinderComponent>() && !BodySetupMatchesSize(GetShapeBodySetup()))
	{
		ShapeBodySetup = nullptr;
		bUseArchetypeBodySetup = false;
	}

	if (!IsValid(ShapeBodySetup))
	{
		ShapeBodySetup = NewObject<UBodySetup>(this, NAME_None, RF_Transient);
		if (GUObjectArray.IsDisregardForGC(this))
		{
			ShapeBodySetup->AddToRoot();
		}
		ShapeBodySetup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
		ShapeBodySetup->bNeverNeedsCookedCollisionData = true;
		bUseArchetypeBodySetup = false;
		BodyInstance.BodySetup = GetShapeBodySetup();
	}

	if (!bUseArchetypeBodySetup && !BodySetupMatchesSize(GetShapeBodySetup()))
	{
		BuildCollisionShape(GetShapeBodySetup());
	}
}
