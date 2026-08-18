
#include "upgrade.h"
#include "save.h"

void updateToLatestVersion(struct GameBoy* gameboy)
{
    while (gameboy->settings.version < GB_SETTINGS_CURRENT_VERSION) 
    {
        switch (gameboy->settings.version)
        {
            case 0:
                if (gameboy->memory.mbc->bankSwitch == handleMBC3Write)
                {
                    gameboy->memory.misc.ramRomSelect = gameboy->memory.misc.romBankUpper;
                    gameboy->memory.misc.romBankUpper = 0;
                }
                break;
            case 1:
                gameboy->settings.compressedSize = 0;
                gameboy->settings.storedType = getDeprecatedStoredInfoType(gameboy);
                break;
            case 2:
                switch (gameboy->settings.graphics.scaleSetting)
                {
                    case 0:
                        gameboy->settings.graphics.scaleSetting = ScreenScale2;
                        break;
                    case 1:
                        gameboy->settings.graphics.scaleSetting = ScreenScale2_5;
                        break;
                    default:
                        gameboy->settings.graphics.scaleSetting = ScreenScale3;
                        break;
                }
                break;
        }

        ++gameboy->settings.version;
    }
}