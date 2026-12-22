// Copyright (c) 2026 Tvejzer. Licensed under the MIT License.

#include "Brushes/SlateImageBrush.h"
#include "Interfaces/IPluginManager.h"
#include "Modules/ModuleManager.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"

/** Registers the icon that the editor shows for the Cylinder Collision component. */
class FCylinderCollisionEditorModule final : public IModuleInterface
{
public:
	//~ Begin IModuleInterface Interface
	virtual void StartupModule() override
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("CylinderCollision"));
		if (!Plugin.IsValid())
		{
			return;
		}

		StyleSet = MakeShared<FSlateStyleSet>(TEXT("CylinderCollisionStyle"));
		StyleSet->SetContentRoot(Plugin->GetBaseDir() / TEXT("Resources"));

		// The editor finds a class icon by this name: ClassIcon plus the class name without its U prefix.
		const FVector2D IconSize(16.0, 16.0);
		StyleSet->Set("ClassIcon.CylinderComponent", new FSlateVectorImageBrush(StyleSet->RootToContentDir(TEXT("CylinderCollision_16"), TEXT(".svg")), IconSize));

		FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
	}

	virtual void ShutdownModule() override
	{
		if (StyleSet.IsValid())
		{
			FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
			StyleSet.Reset();
		}
	}
	//~ End IModuleInterface Interface

private:
	TSharedPtr<FSlateStyleSet> StyleSet;
};

IMPLEMENT_MODULE(FCylinderCollisionEditorModule, CylinderCollisionEditor)
