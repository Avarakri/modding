#include "SaveTheTreesWorldModule.h"

#include "SaveTheTreesSettingsCarrier.h"

USaveTheTreesWorldModule::USaveTheTreesWorldModule()
{
    // The one flag SML looks for, and the one thing this module registers. SML spawns the listed subsystem classes
    // for the game world itself; the menu world is skipped by UGameWorldModule, which is what we want - there is no
    // session to carry settings for there.
    bRootModule = true;
    ModSubsystems.Add(ASaveTheTreesSettingsCarrier::StaticClass());
}
