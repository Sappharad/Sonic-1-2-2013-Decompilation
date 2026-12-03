#include "RetroEngine.hpp"
#include "Userdata.hpp"

#if RETRO_USE_MOD_LOADER || !RETRO_USE_ORIGINAL_CODE
char savePath[0x100];
#endif

std::vector<std::string> playerNames;
int playerCount = 0;

#if RETRO_USE_MOD_LOADER
std::vector<ModInfo> modList;
int activeMod = -1;

char modsPath[0x100];

bool redirectSave = false;
bool modUseDiscordRPC = false;
std::string discordGameClientID;
bool modUseSteam = false;

char modTypeNames[OBJECT_COUNT][0x40];
char modScriptPaths[OBJECT_COUNT][0x40];
byte modScriptFlags[OBJECT_COUNT];
byte modObjCount      = 0;
byte modObjCountStore = 0;

#include <filesystem>
#include <locale>

void OpenModMenu()
{
    Engine.gameMode      = ENGINE_INITMODMENU;
    Engine.modMenuCalled = true;
}

#if RETRO_PLATFORM == RETRO_ANDROID
namespace fs = std::__fs::filesystem; // this is so we can avoid using c++17, which causes a ton of warnings w asio and looks ugly
#else
namespace fs = std::filesystem;
#endif

fs::path resolvePath(fs::path given)
{
	// This crashes and I don't know why
    // Maybe to do with pathconf somehow?
#if RETRO_PLATFORM != RETRO_SWITCH
    if (given.is_relative())
        given = fs::current_path() / given; // thanks for the weird syntax!
#endif
    for (auto &p : fs::directory_iterator{ given.parent_path() }) {
        char pbuf[0x100];
        char gbuf[0x100];
        auto pf   = p.path().filename();
        auto pstr = pf.string();
        StringLowerCase(pbuf, pstr.c_str());
        auto gf   = given.filename();
        auto gstr = gf.string();
        StringLowerCase(gbuf, gstr.c_str());
        if (StrComp(pbuf, gbuf)) {
            return p.path();
        }
    }
    return given; // might work might not!
}

void InitMods()
{
    modList.clear();
    forceUseScripts    = forceUseScripts_Config;
    skipStartMenu      = skipStartMenu_Config;
    disableFocusPause  = disableFocusPause_Config;
    redirectSave       = false;
    Engine.forceSonic1 = false;
    sprintf(savePath, "");

    char modBuf[0x100];
    sprintf(modBuf, "%s/mods", modsPath);

    fs::path modPath = resolvePath(modBuf);

    if (fs::exists(modPath) && fs::is_directory(modPath)) {
        std::string mod_config = modPath.string() + "/modconfig.ini";
        FileIO *configFile     = fOpen(mod_config.c_str(), "r");
        if (configFile) {
            fClose(configFile);
            IniParser modConfig(mod_config.c_str(), false);

            for (int m = 0; m < modConfig.items.size(); ++m) {
                bool active = false;
                ModInfo info;
                modConfig.GetBool("mods", modConfig.items[m].key, &active);
                if (LoadMod(&info, modPath.string(), modConfig.items[m].key, active))
                    modList.push_back(info);
            }
        }

        try {
            auto rdi = fs::directory_iterator(modPath);
            for (auto de : rdi) {
                if (de.is_directory()) {
                    fs::path modDirPath = de.path();

                    ModInfo info;

                    std::string modDir            = modDirPath.string().c_str();
                    const std::string mod_inifile = modDir + "/mod.ini";
                    std::string folder            = modDirPath.filename().string();

                    bool flag = true;
                    for (int m = 0; m < modList.size(); ++m) {
                        if (modList[m].folder == folder) {
                            flag = false;
                            break;
                        }
                    }

                    if (flag) {
                        if (LoadMod(&info, modPath.string(), modDirPath.filename().string(), false))
                            modList.push_back(info);
                    }
                }
            }
        } catch (fs::filesystem_error fe) {
            PrintLog("Mods Folder Scanning Error: ");
            PrintLog(fe.what());
        }
    }

    forceUseScripts    = forceUseScripts_Config;
    skipStartMenu      = skipStartMenu_Config;
    disableFocusPause  = disableFocusPause_Config;
    redirectSave       = false;
    Engine.forceSonic1 = false;
    sprintf(savePath, "");
    for (int m = 0; m < modList.size(); ++m) {
        if (!modList[m].active)
            continue;
        if (modList[m].useScripts)
            forceUseScripts = true;
        if (modList[m].skipStartMenu)
            skipStartMenu = true;
        if (modList[m].disableFocusPause)
            disableFocusPause |= modList[m].disableFocusPause;
        if (modList[m].redirectSave) {
            sprintf(savePath, "%s", modList[m].savePath.c_str());
            redirectSave = true;
        }
        if (modList[m].forceSonic1)
            Engine.forceSonic1 = true;
    }

    ReadSaveRAMData();
    ReadUserdata();

    API_Status_Check();
}
bool LoadMod(ModInfo *info, std::string modsPath, std::string folder, bool active)
{
    if (!info)
        return false;

    info->fileMap.clear();
    info->name                = "";
    info->desc                = "";
    info->author              = "";
    info->version             = "";
    info->folder              = "";
    info->discordGameClientID = "";
    info->active              = false;
    info->forcedGameType      = GAME_UNKNOWN;

    const std::string modDir = modsPath + "/" + folder;

    FileIO *f = fOpen((modDir + "/mod.ini").c_str(), "r");
    if (f) {
        fClose(f);
        IniParser modSettings((modDir + "/mod.ini").c_str(), false);

        info->name                = "Unnamed Mod";
        info->desc                = "Unknown Description";
        info->author              = "Unknown Author";
        info->version             = "1.0.0";
        info->folder              = folder;
        info->discordGameClientID = "";

        char infoBuf[0x100];
        // Name
        StrCopy(infoBuf, "");
        modSettings.GetString("", "Name", infoBuf);
        if (!StrComp(infoBuf, ""))
            info->name = infoBuf;

        // Desc
        StrCopy(infoBuf, "");
        modSettings.GetString("", "Description", infoBuf);
        if (!StrComp(infoBuf, ""))
            info->desc = infoBuf;

        // Author
        StrCopy(infoBuf, "");
        modSettings.GetString("", "Author", infoBuf);
        if (!StrComp(infoBuf, ""))
            info->author = infoBuf;

        // Author URL
        StrCopy(infoBuf, "");
        modSettings.GetString("", "AuthorURL", infoBuf);
        if (!StrComp(infoBuf, "")) {
            info->authorURL = infoBuf;
        }

        // Version
        StrCopy(infoBuf, "");
        modSettings.GetString("", "Version", infoBuf);
        if (!StrComp(infoBuf, ""))
            info->version = infoBuf;

        info->active = active;

        ScanModFolder(info);

        // Use the decompiled scripts instead
        info->useScripts = false;
        modSettings.GetBool("", "TxtScripts", &info->useScripts);
        if (info->useScripts && info->active)
            forceUseScripts = true;

        // Skip the HW menu and go straight to the SEGA screen
        info->skipStartMenu = false;
        modSettings.GetBool("", "SkipStartMenu", &info->skipStartMenu);
        if (info->skipStartMenu && info->active)
            skipStartMenu = true;

        // What happens when the window is out of focus
        info->disableFocusPause = false;
        modSettings.GetInteger("", "DisableFocusPause", &info->disableFocusPause);
        if (info->disableFocusPause && info->active)
            disableFocusPause |= info->disableFocusPause;

        // Save your data and progression in the mod folder
        info->redirectSave = false;
        modSettings.GetBool("", "RedirectSaveRAM", &info->redirectSave);
        if (info->redirectSave) {
            char path[0x100];
            sprintf(path, "mods/%s/", folder.c_str());
            info->savePath = path;
        }

        // Force Sonic 1 Game Type
        info->forceSonic1 = false;
        modSettings.GetBool("", "ForceSonic1", &info->forceSonic1);
        if (info->forceSonic1 && info->active)
            Engine.forceSonic1 = true;

        // Force specific Game Type
        info->forcedGameType = GAME_UNKNOWN;
        StrCopy(infoBuf, "");
        modSettings.GetString("", "ForceGameType", infoBuf);
        if (!StrComp(infoBuf, "")) {
            char typeBuf[0x40];
            StringLowerCase(typeBuf, infoBuf);
            
            if (StrComp(typeBuf, "sonic1") || StrComp(typeBuf, "s1"))
                info->forcedGameType = GAME_SONIC1;
            else if (StrComp(typeBuf, "sonic2") || StrComp(typeBuf, "s2"))
                info->forcedGameType = GAME_SONIC2;
            else if (StrComp(typeBuf, "sonic3") || StrComp(typeBuf, "s3") || StrComp(typeBuf, "sk") || StrComp(typeBuf, "s&k") || StrComp(typeBuf, "s3k") || StrComp(typeBuf, "s3&k"))
                info->forcedGameType = GAME_SONIC3;
            else if (StrComp(typeBuf, "soniccd") || StrComp(typeBuf, "scd") || StrComp(typeBuf, "cd"))
                info->forcedGameType = GAME_SONICCD;
            else if (StrComp(typeBuf, "sonicnexus") || StrComp(typeBuf, "nexus"))
                info->forcedGameType = GAME_SONICNEXUS;
            else if (StrComp(typeBuf, "sonicdueloffates") || StrComp(typeBuf, "dueloffates") || StrComp(typeBuf, "dof"))
                info->forcedGameType = GAME_SONICDUELOFFATES;
            else if (StrComp(typeBuf, "sonicessence") || StrComp(typeBuf, "essence"))
                info->forcedGameType = GAME_SONICESSENCE;
            else if (StrComp(typeBuf, "sonic1forever") || StrComp(typeBuf, "forever") || StrComp(typeBuf, "s1f"))
                info->forcedGameType = GAME_SONIC1FOREVER;
            else if (StrComp(typeBuf, "sonic2absolute") || StrComp(typeBuf, "absolute") || StrComp(typeBuf, "s2a"))
                info->forcedGameType = GAME_SONIC2ABSOLUTE;
            else if (StrComp(typeBuf, "soniccdinfinite") || StrComp(typeBuf, "infinite") || StrComp(typeBuf, "scdi"))
                info->forcedGameType = GAME_SONICCDINFINITE;
            else if (StrComp(typeBuf, "projectsap") || StrComp(typeBuf, "sap"))
                info->forcedGameType = GAME_PROJECT_SAP;
            else if (StrComp(typeBuf, "anatc") || StrComp(typeBuf, "anightatthecasino"))
                info->forcedGameType = GAME_ANATC;
            else if (StrComp(typeBuf, "fnatf") || StrComp(typeBuf, "fivenightsatteamforever"))
                info->forcedGameType = GAME_FNATF;
        }

        // Force Discord RPC
        info->modUseDiscordRPC = false;
        info->modUseDiscordRPCSpecified = modSettings.GetBool("", "UseDiscordRPC", &info->modUseDiscordRPC);

        // Force Steam
        // Note: When you turn on a mod that uses this, then turn it off then 
        // Steam will still say Origins is running. Idk what to do to fix this 
        // if it's even possible, but just a small note.
        info->modUseSteam = false;
        info->modUseSteamSpecified = modSettings.GetBool("", "UseSteam", &info->modUseSteam);

        // Discord GameAPI App ID
        StrCopy(infoBuf, "");
        modSettings.GetString("", "DiscordGameClientID", infoBuf);
        if (!StrComp(infoBuf, "")) {
            discordGameClientID = infoBuf;
            info->discordGameClientID = infoBuf;
        }
        return true;
    }
    return false;
}

void ScanModFolder(ModInfo *info)
{
    if (!info)
        return;

    char modBuf[0x100];
    sprintf(modBuf, "%s/mods", modsPath);

    fs::path modPath = resolvePath(modBuf);

    const std::string modDir = modPath.string() + "/" + info->folder;

    info->fileMap.clear();

    // Check for Data/ replacements
    fs::path dataPath = resolvePath(modDir + "/Data");

    if (fs::exists(dataPath) && fs::is_directory(dataPath)) {
        try {
            auto data_rdi = fs::recursive_directory_iterator(dataPath);
            for (auto &data_de : data_rdi) {
                if (data_de.is_regular_file()) {
                    char modBuf[0x100];
                    StrCopy(modBuf, data_de.path().string().c_str());
                    char folderTest[4][0x10] = {
                        "Data/",
                        "Data\\",
                        "data/",
                        "data\\",
                    };
                    int tokenPos = -1;
                    for (int i = 0; i < 4; ++i) {
                        tokenPos = FindLastStringToken(modBuf, folderTest[i]);
                        if (tokenPos >= 0)
                            break;
                    }

                    if (tokenPos >= 0) {
                        char buffer[0x80];
                        for (int i = StrLength(modBuf); i >= tokenPos; --i) {
                            buffer[i - tokenPos] = modBuf[i] == '\\' ? '/' : modBuf[i];
                        }

                        // PrintLog(modBuf);
                        std::string path(buffer);
                        std::string modPath(modBuf);
                        char pathLower[0x100];
                        memset(pathLower, 0, sizeof(char) * 0x100);
                        for (int c = 0; c < path.size(); ++c) {
                            pathLower[c] = tolower(path.c_str()[c]);
                        }

                        info->fileMap.insert(std::pair<std::string, std::string>(pathLower, modBuf));
                    }
                }
            }
        } catch (fs::filesystem_error fe) {
            PrintLog("Data Folder Scanning Error: ");
            PrintLog(fe.what());
        }
    }

    // Check for Scripts/ replacements
    fs::path scriptsPath = resolvePath(modDir + "/Scripts");

    if (fs::exists(scriptsPath) && fs::is_directory(scriptsPath)) {
        try {
            auto data_rdi = fs::recursive_directory_iterator(scriptsPath);
            for (auto &data_de : data_rdi) {
                if (data_de.is_regular_file()) {
                    char modBuf[0x100];
                    StrCopy(modBuf, data_de.path().string().c_str());
                    char folderTest[4][0x10] = {
                        "Scripts/",
                        "Scripts\\",
                        "Scripts/",
                        "Scripts\\",
                    };
                    int tokenPos = -1;
                    for (int i = 0; i < 4; ++i) {
                        tokenPos = FindLastStringToken(modBuf, folderTest[i]);
                        if (tokenPos >= 0)
                            break;
                    }

                    if (tokenPos >= 0) {
                        char buffer[0x80];
                        for (int i = StrLength(modBuf); i >= tokenPos; --i) {
                            buffer[i - tokenPos] = modBuf[i] == '\\' ? '/' : modBuf[i];
                        }

                        // PrintLog(modBuf);
                        std::string path(buffer);
                        std::string modPath(modBuf);
                        char pathLower[0x100];
                        memset(pathLower, 0, sizeof(char) * 0x100);
                        for (int c = 0; c < path.size(); ++c) {
                            pathLower[c] = tolower(path.c_str()[c]);
                        }

                        info->fileMap.insert(std::pair<std::string, std::string>(pathLower, modBuf));
                    }
                }
            }
        } catch (fs::filesystem_error fe) {
            PrintLog("Scripts Folder Scanning Error: ");
            PrintLog(fe.what());
        }
    }

    // Check for Bytecode/ replacements
    fs::path bytecodePath = resolvePath(modDir + "/Bytecode");

    if (fs::exists(bytecodePath) && fs::is_directory(bytecodePath)) {
        try {
            auto data_rdi = fs::recursive_directory_iterator(bytecodePath);
            for (auto &data_de : data_rdi) {
                if (data_de.is_regular_file()) {
                    char modBuf[0x100];
                    StrCopy(modBuf, data_de.path().string().c_str());
                    char folderTest[4][0x10] = {
                        "Bytecode/",
                        "Bytecode\\",
                        "bytecode/",
                        "bytecode\\",
                    };
                    int tokenPos = -1;
                    for (int i = 0; i < 4; ++i) {
                        tokenPos = FindLastStringToken(modBuf, folderTest[i]);
                        if (tokenPos >= 0)
                            break;
                    }

                    if (tokenPos >= 0) {
                        char buffer[0x80];
                        for (int i = StrLength(modBuf); i >= tokenPos; --i) {
                            buffer[i - tokenPos] = modBuf[i] == '\\' ? '/' : modBuf[i];
                        }

                        // PrintLog(modBuf);
                        std::string path(buffer);
                        std::string modPath(modBuf);
                        char pathLower[0x100];
                        memset(pathLower, 0, sizeof(char) * 0x100);
                        for (int c = 0; c < path.size(); ++c) {
                            pathLower[c] = tolower(path.c_str()[c]);
                        }

                        info->fileMap.insert(std::pair<std::string, std::string>(pathLower, modBuf));
                    }
                }
            }
        } catch (fs::filesystem_error fe) {
            PrintLog("Bytecode Folder Scanning Error: ");
            PrintLog(fe.what());
        }
    }
}

void SaveMods()
{
    char modBuf[0x100];
    sprintf(modBuf, "%s/mods", modsPath);
    fs::path modPath = resolvePath(modBuf);

    if (fs::exists(modPath) && fs::is_directory(modPath)) {
        std::string mod_config = modPath.string() + "/modconfig.ini";
        IniParser modConfig;

        for (int m = 0; m < modList.size(); ++m) {
            ModInfo *info = &modList[m];

            modConfig.SetBool("mods", info->folder.c_str(), info->active);
        }

        modConfig.Write(mod_config.c_str(), false);
    }
}

void RefreshEngine()
{
    // Reload entire engine
    Engine.LoadGameConfig("Data/Game/GameConfig.bin");
#if RETRO_USING_SDL2
    if (Engine.window) {
        char gameTitle[0x40];
        sprintf(gameTitle, "%s%s", Engine.gameWindowText, Engine.usingDataFile_Config ? "" : "");
        SDL_SetWindowTitle(Engine.window, gameTitle);
    }
#elif RETRO_USING_SDL1
    char gameTitle[0x40];
    sprintf(gameTitle, "%s%s", Engine.gameWindowText, Engine.usingDataFile_Config ? "" : "");
    SDL_WM_SetCaption(gameTitle, NULL);
#endif

    ClearMeshData();
    ClearTextures(true);

    nativeEntityCountBackup = 0;
    memset(backupEntityList, 0, sizeof(backupEntityList));
    memset(objectEntityBackup, 0, sizeof(objectEntityBackup));

    nativeEntityCountBackupS = 0;
    memset(backupEntityListS, 0, sizeof(backupEntityListS));
    memset(objectEntityBackupS, 0, sizeof(objectEntityBackupS));

    for (int i = 0; i < FONTLIST_COUNT; ++i) {
        fontList[i].count = 2;
    }

    ReleaseStageSfx();
    ReleaseGlobalSfx();
    LoadGlobalSfx();
    InitLocalizedStrings();

    for (nativeEntityPos = 0; nativeEntityPos < nativeEntityCount; ++nativeEntityPos) {
        NativeEntity *entity = &objectEntityBank[activeEntityList[nativeEntityPos]];
        entity->eventCreate(entity);
    }

    forceUseScripts    = forceUseScripts_Config;
    skipStartMenu      = skipStartMenu_Config;
    disableFocusPause  = disableFocusPause_Config;
    redirectSave       = false;
    Engine.forceSonic1 = false;
    int forcedGameType = GAME_UNKNOWN;
    sprintf(savePath, "");
    for (int m = 0; m < modList.size(); ++m) {
        if (!modList[m].active)
            continue;
        if (modList[m].useScripts)
            forceUseScripts = true;
        if (modList[m].skipStartMenu)
            skipStartMenu = true;
        if (modList[m].disableFocusPause)
            disableFocusPause |= modList[m].disableFocusPause;
        if (modList[m].redirectSave) {
            sprintf(savePath, "%s", modList[m].savePath.c_str());
            redirectSave = true;
        }
        if (modList[m].forceSonic1)
            Engine.forceSonic1 = true;
        if (modList[m].forcedGameType != GAME_UNKNOWN)
            forcedGameType = modList[m].forcedGameType;
    }

    Engine.gameType = GAME_UNKNOWN;
    if (strstr(Engine.gameWindowText, "Sonic 1") || Engine.forceSonic1) {
        Engine.gameType = GAME_SONIC1;
    }

    if (strstr(Engine.gameWindowText, "Sonic 2")) {
        Engine.gameType = GAME_SONIC2;
    }

    if (strstr(Engine.gameWindowText, "Sonic 3")) {
        Engine.gameType = GAME_SONIC3;
    }

    if (strstr(Engine.gameWindowText, "Sonic & Knuckles")) {
        Engine.gameType = GAME_SONIC3;
    }

    if (strstr(Engine.gameWindowText, "Sonic 3 & Knuckles")) {
        Engine.gameType = GAME_SONIC3;
    }

    if (strstr(Engine.gameWindowText, "Sonic CD")) {
        Engine.gameType = GAME_SONICCD;
    }

    if (strstr(Engine.gameWindowText, "Sonic Nexus")) {
        Engine.gameType = GAME_SONICNEXUS;
    }

    if (strstr(Engine.gameWindowText, "Sonic and the Duel of Fates")) {
        Engine.gameType = GAME_SONICDUELOFFATES;
    }

    if (strstr(Engine.gameWindowText, "Sonic Essence")) {
        Engine.gameType = GAME_SONICESSENCE;
    }

    if (strstr(Engine.gameWindowText, "Sonic Forever")) {
        Engine.gameType = GAME_SONIC1FOREVER;
    }

    if (strstr(Engine.gameWindowText, "Sonic 2 Absolute")) {
        Engine.gameType = GAME_SONIC2ABSOLUTE;
    }

    if (strstr(Engine.gameWindowText, "Sonic CD Infinite")) {
        Engine.gameType = GAME_SONICCDINFINITE;
    }

    if (strstr(Engine.gameWindowText, "Sonic CD Timeless")) {
        Engine.gameType = GAME_SONICCDINFINITE;
    }

    if (strstr(Engine.gameWindowText, "Project SAP")) {
        Engine.gameType = GAME_PROJECT_SAP;
    }

    if (strstr(Engine.gameWindowText, "A Night at the Casino")) {
        Engine.gameType = GAME_ANATC;
    }

    if (strstr(Engine.gameWindowText, "Five Nights At Team Forever")) {
        Engine.gameType = GAME_FNATF;
    }

    // Feel free to insert your own games!

    // Override with forced game type from mods if specified
    if (forcedGameType != GAME_UNKNOWN) {
        Engine.gameType = forcedGameType;
    }

    achievementCount = 0;
    if (Engine.gameType == GAME_SONIC1 || Engine.gameType == GAME_SONIC1FOREVER) {
        AddAchievement("Ramp Ring Acrobatics",
                       "Without touching the ground,\rcollect all the rings in a\rtrapezoid formation in Green\rHill Zone Act 1");
        AddAchievement("Blast Processing", "Clear Green Hill Zone Act 1\rin under 30 seconds");
        AddAchievement("Secret of Marble Zone", "Travel though a secret\rroom in Marble Zone Act 3");
        AddAchievement("Block Buster", "Break 16 blocks in a row\rwithout stopping");
        AddAchievement("Ring King", "Collect 200 Rings");
        AddAchievement("Secret of Labyrinth Zone", "Activate and ride the\rhidden platform in\rLabyrinth Zone Act 1");
        AddAchievement("Flawless Pursuit", "Clear the boss in Labyrinth\rZone without getting hurt");
        AddAchievement("Bombs Away", "Defeat the boss in Starlight Zone\rusing only the see-saw bombs");
        AddAchievement("Hidden Transporter", "Collect 50 Rings and take the hidden transporter path\rin Scrap Brain Act 2");
        AddAchievement("Chaos Connoisseur", "Collect all the chaos\remeralds");
        AddAchievement("One For the Road", "As a parting gift, land a\rfinal hit on Dr. Eggman's\rescaping Egg Mobile");
        AddAchievement("Beat The Clock", "Clear the Time Attack\rmode in less than 45\rminutes");
    }
    else if (Engine.gameType == GAME_SONIC2 || Engine.gameType == GAME_SONIC2ABSOLUTE) {
        AddAchievement("Quick Run", "Complete Emerald Hill\rZone Act 1 in under 35\rseconds");
        AddAchievement("100% Chemical Free", "Complete Chemical Plant\rwithout going underwater");
        AddAchievement("Early Bird Special", "Collect all the Chaos\rEmeralds before Chemical\rPlant");
        AddAchievement("Superstar", "Complete any Act as\rSuper Sonic");
        AddAchievement("Hit it Big", "Get a jackpot on the Casino Night slot machines");
        AddAchievement("Bop Non-stop", "Defeat any boss in 8\rconsecutive hits without\rtouching he ground");
        AddAchievement("Perfectionist", "Get a Perfect Bonus by\rcollecting every Ring in an\rAct");
        AddAchievement("A Secret Revealed", "Find and complete\rHidden Palace Zone");
        AddAchievement("Head 2 Head", "Win a 2P Versus race\ragainst a friend");
        AddAchievement("Metropolis Master", "Complete Any Metropolis\rZone Act without getting\rhurt");
        AddAchievement("Scrambled Egg", "Defeat Dr. Eggman's Boss\rAttack mode in under 7\rminutes");
        AddAchievement("Beat the Clock", "Complete the Time Attack\rmode in less than 45\rminutes");
    }

    SaveMods();

    ReadSaveRAMData();
    ReadUserdata();

    API_Status_Check();
    API_Init();
}

void GetModCount() { scriptEng.checkResult = (int)modList.size(); }
void GetModName(int *textMenu, int *highlight, uint *id, int *unused)
{
    if (*id >= modList.size())
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = *highlight;
    AddTextMenuEntry(menu, modList[*id].name.c_str());
}

void GetModDescription(int *textMenu, int *highlight, uint *id, int *unused)
{
    if (*id >= modList.size())
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = *highlight;
    AddTextMenuEntry(menu, modList[*id].desc.c_str());
}

void GetModAuthor(int *textMenu, int *highlight, uint *id, int *unused)
{
    if (*id >= modList.size())
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = *highlight;
    AddTextMenuEntry(menu, modList[*id].author.c_str());
}

void GetModVersion(int *textMenu, int *highlight, uint *id, int *unused)
{
    if (*id >= modList.size())
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = *highlight;
    AddTextMenuEntry(menu, modList[*id].version.c_str());
}

void GetModID(int *unused, const char *modFolder)
{
    for (int n = 0; n < (int)modList.size(); ++n) {
        if (modList[n].folder == modFolder) {
            scriptEng.checkResult = n;
            return;
        }
    }

    scriptEng.checkResult = -1;
}

void GetModActive(uint *id, int *unused)
{
    scriptEng.checkResult = false;
    if (*id >= modList.size())
        return;

    scriptEng.checkResult = modList[*id].active;
}

void SetModActive(uint *id, int *active)
{
    if (*id >= modList.size())
        return;

    modList[*id].active = *active;
}

void MoveMod(uint *id, int *up)
{
    if (!id || !up)
        return;

    int preOption = *id;
    int option    = preOption + (*up ? -1 : 1);
    if (option < 0 || preOption < 0)
        return;

    if (option >= (int)modList.size() || preOption >= (int)modList.size())
        return;

    ModInfo swap       = modList[preOption];
    modList[preOption] = modList[option];
    modList[option]    = swap;
}

void GetModAuthorURL(int *textMenu, int *highlight, uint *id, int *unused)
{
    if (*id >= modList.size())
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = *highlight;
    AddTextMenuEntry(menu, modList[*id].authorURL.c_str());
}

void CompareModPriority(int *id1, int *id2)
{
    scriptEng.checkResult = -1;

    if (*id1 < 0 || *id1 >= (int)modList.size() || *id2 < 0 || *id2 >= (int)modList.size()) {
        return;
    }

    // Return 1 if id2 has higher priority or 0 if lower priority
    scriptEng.checkResult = (*id2 < *id1) ? 1 : 0;
}

// Misc
void API_Status_Check()
{
#if RETRO_USE_STEAMWORKS
    for (int m = 0; m < modList.size(); ++m) {
        if (!modList[m].active)
            continue;
        if (modList[m].modUseSteamSpecified && modList[m].modUseSteam) {
            useSteam = true;
            modUseSteam = true;
        }
    }
#endif

#if RETRO_USE_DISCORD_SDK
    for (int m = 0; m < modList.size(); ++m) {
        if (!modList[m].active)
            continue;
        if (modList[m].modUseDiscordRPCSpecified && modList[m].modUseDiscordRPC) {
            useDiscordRPC = true;
            modUseDiscordRPC = true;
        }
    }
#endif
}
#endif

#if RETRO_USE_MOD_LOADER || !RETRO_USE_ORIGINAL_CODE
int GetSceneID(byte listID, const char *sceneName)
{
    if (listID >= 3)
        return -1;

    char scnName[0x40];
    int scnPos = 0;
    int pos    = 0;
    while (sceneName[scnPos]) {
        if (sceneName[scnPos] != ' ')
            scnName[pos++] = sceneName[scnPos];
        ++scnPos;
    }
    scnName[pos] = 0;

    for (int s = 0; s < stageListCount[listID]; ++s) {
        char nameBuffer[0x40];

        scnPos = 0;
        pos    = 0;
        while (stageList[listID][s].name[scnPos]) {
            if (stageList[listID][s].name[scnPos] != ' ')
                nameBuffer[pos++] = stageList[listID][s].name[scnPos];
            ++scnPos;
        }
        nameBuffer[pos] = 0;

        if (StrComp(scnName, nameBuffer)) {
            return s;
        }
    }
    return -1;
}
#endif
