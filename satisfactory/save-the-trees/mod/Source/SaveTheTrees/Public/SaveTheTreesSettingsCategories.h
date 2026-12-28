// The groups the mod's session settings appear under on the game's settings page.
//
// Native classes on purpose. A settings row points at its category through TSubclassOf<UFGUserSettingCategory>, and
// UFGCategory reads its name and order from the class defaults (FGCategory.h: mDisplayName, mMenuPriority), so a
// native subclass needs no asset - the same reason the game's own header insists ManagerTypeAvailability "must point
// to a native class to avoid loading assets unnecessarily".
#pragma once

#include "CoreMinimal.h"
#include "Settings/FGUserSettingCategory.h"
#include "SaveTheTreesSettingsCategories.generated.h"

UCLASS()
class USaveTheTreesCategoryRoot : public UFGUserSettingCategory
{
    GENERATED_BODY()
public:
    USaveTheTreesCategoryRoot() { mDisplayName = INVTEXT("Save the Trees"); mMenuPriority = 1000.0f; }
};

UCLASS()
class USaveTheTreesCategoryExplosions : public UFGUserSettingCategory
{
    GENERATED_BODY()
public:
    USaveTheTreesCategoryExplosions() { mDisplayName = INVTEXT("Explosions"); mMenuPriority = 10.0f; }
};

UCLASS()
class USaveTheTreesCategoryVehicles : public UFGUserSettingCategory
{
    GENERATED_BODY()
public:
    USaveTheTreesCategoryVehicles() { mDisplayName = INVTEXT("Vehicles"); mMenuPriority = 20.0f; }
};
