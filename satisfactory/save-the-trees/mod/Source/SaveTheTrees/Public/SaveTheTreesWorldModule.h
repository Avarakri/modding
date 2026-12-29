// "Save the Trees" - root Game World Module. Its only job is to name the save carrier, so SML spawns it for the
// world during the construction phase; there is no content asset to register it in, and none is needed - SML
// discovers a native root module the same way it found the game instance module one type up (PluginModuleLoader
// collects classes whose CDO sets bRootModule), and one root module per module *type* is allowed, so this can sit
// beside USaveTheTreesGameInstanceModule.
//
// Construction phase matters: the save system fills world actors from the save file after the world's own objects
// exist, which is the position a native subsystem occupies and the reason the carrier is registered here rather than
// spawned later from a timer. See design F1.
//
// Everything the mod actually does lives in the game instance module; this class stays that way.
#pragma once

#include "CoreMinimal.h"
#include "Module/GameWorldModule.h"
#include "SaveTheTreesWorldModule.generated.h"

UCLASS()
class USaveTheTreesWorldModule : public UGameWorldModule
{
    GENERATED_BODY()

public:
    USaveTheTreesWorldModule();
};
