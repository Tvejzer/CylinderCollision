// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

#include "ActorFactories/ActorFactoryClass.h"
#include "AssetRegistry/AssetData.h"
#include "Brushes/SlateImageBrush.h"
#include "Editor.h"
#include "IPlacementModeModule.h"
#include "Interfaces/IPluginManager.h"
#include "Modules/ModuleManager.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "TriggerCylinder.h"

/** Registers the plugin's icons, and adds Trigger Cylinder to the Place Actors panel next to the engine's triggers. */
class FCylinderCollisionEditorModule final : public IModuleInterface
{
public:
	//~ Begin IModuleInterface Interface
	virtual void StartupModule() override
	{
		RegisterIcons();
		RegisterPlaceableActor();
	}

	virtual void ShutdownModule() override
	{
		if (PlaceableActorID.IsSet() && IPlacementModeModule::IsAvailable())
		{
			IPlacementModeModule::Get().UnregisterPlaceableItem(PlaceableActorID.GetValue());
		}
		PlaceableActorID.Reset();

		if (StyleSet.IsValid())
		{
			FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
			StyleSet.Reset();
		}
	}
	//~ End IModuleInterface Interface

private:
	void RegisterIcons()
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("CylinderCollision"));
		if (!Plugin.IsValid())
		{
			return;
		}

		StyleSet = MakeShared<FSlateStyleSet>(TEXT("CylinderCollisionStyle"));
		StyleSet->SetContentRoot(Plugin->GetBaseDir() / TEXT("Resources"));

		// The editor finds these by name: ClassIcon or ClassThumbnail plus the class name without its U or A prefix.
		SetIcon("ClassIcon.CylinderComponent", TEXT("CylinderCollision_16"), 16.0);
		SetIcon("ClassIcon.TriggerCylinder", TEXT("TriggerCylinder_16"), 16.0);
		SetIcon("ClassThumbnail.TriggerCylinder", TEXT("TriggerCylinder_64"), 64.0);

		FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
	}

	void SetIcon(const FName PropertyName, const TCHAR* FileName, const double Size)
	{
		StyleSet->Set(PropertyName, new FSlateVectorImageBrush(StyleSet->RootToContentDir(FileName, TEXT(".svg")), FVector2D(Size, Size)));
	}

	void RegisterPlaceableActor()
	{
		if (!GEditor || IsRunningCommandlet())
		{
			return;
		}

		const TSharedRef<FPlaceableItem> Item = MakeShared<FPlaceableItem>(*UActorFactoryClass::StaticClass(), FAssetData(ATriggerCylinder::StaticClass()));
		// Trigger Sphere, the last of the engine's triggers in this list, has 70.
		Item->SortOrder = 75;
		PlaceableActorID = IPlacementModeModule::Get().RegisterPlaceableItem(FBuiltInPlacementCategories::Basic(), Item);
	}

	TSharedPtr<FSlateStyleSet> StyleSet;
	TOptional<FPlacementModeID> PlaceableActorID;
};

IMPLEMENT_MODULE(FCylinderCollisionEditorModule, CylinderCollisionEditor)
