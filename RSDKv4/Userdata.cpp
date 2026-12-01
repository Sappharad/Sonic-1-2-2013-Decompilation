#include "RetroEngine.hpp"

// Your guess is as good as mine
#if RETRO_PLATFORM == RETRO_SWITCH
long pathconf (const char *__path, int __name) {
    return 0;
}
#endif

#if RETRO_PLATFORM == RETRO_OSX
#include "cocoaHelpers.hpp"
#endif

#if RETRO_CHECKUPDATE
#include <curl/curl.h>
#include <cstring>

struct MemoryStruct {
    char *memory;
    size_t size;
};
#endif

int globalVariablesCount;
int globalVariables[GLOBALVAR_COUNT];
#if RETRO_VANILLA_LIKE
char globalVariableNames[GLOBALVAR_COUNT][0x20];
#else
char globalVariableNames[GLOBALVAR_COUNT][0x200];
#endif

void *nativeFunction[NATIIVEFUNCTION_COUNT];
int nativeFunctionCount = 0;

#if RETRO_VANILLA_LIKE
char gamePath[0x100];
#else
char gamePath[0x200];
#endif
char username[0x100];
int saveRAM[SAVEDATA_SIZE];
Achievement achievements[ACHIEVEMENT_COUNT];
int achievementCount = 0;

LeaderboardEntry leaderboards[LEADERBOARD_COUNT];

MultiplayerData multiplayerDataIN  = MultiplayerData();
MultiplayerData multiplayerDataOUT = MultiplayerData();
#if RETRO_VANILLA_LIKE
int matchValueData[0x100];
#else
int matchValueData[0x200];
#endif
byte matchValueReadPos  = 0;
byte matchValueWritePos = 0;

int vsGameLength = 4;
int vsItemMode   = 1;
int vsPlayerID   = 0;
bool vsPlaying   = false;

int sendCounter = 0;

#if RETRO_PLATFORM == RETRO_OSX || RETRO_PLATFORM == RETRO_LINUX
#include <sys/stat.h>
#include <sys/types.h>
#endif

#if RETRO_PLATFORM == RETRO_WIN
#include <windows.h>
#include <wininet.h>
#pragma comment(lib, "wininet.lib")
#endif

#if !RETRO_USE_ORIGINAL_CODE
bool forceUseScripts         = false;
bool forceUseScripts_Config  = false;
bool skipStartMenu           = false;
bool skipStartMenu_Config    = false;
int disableFocusPause        = 3;
int disableFocusPause_Config = 3;
int CheckForthemUpdates      = true;
bool ControllerVibration[DEFAULT_INPUT_COUNT];
int VibrationIntensity[DEFAULT_INPUT_COUNT]; // 0 = Low, 1 = Medium, 2 = High
int forcePlatform            = -1;
int forceDeviceType          = -1;
bool useSteam                = false;
bool useSteam_Config         = false;
bool useDiscordRPC           = true;
bool useDiscordRPC_Config    = true;
bool DLCOverride             = false;

extern void SetControllerLEDColour(int controllerID, Uint8 r, Uint8 g, Uint8 b);

extern unsigned long long totalPlaytimeMs;

bool useSGame = false;

// Button Mappings (Keyboard)
int KEYBOARD_MAPPING_UP         = SDL_SCANCODE_UP;
int KEYBOARD_MAPPING_DOWN       = SDL_SCANCODE_DOWN;
int KEYBOARD_MAPPING_LEFT       = SDL_SCANCODE_LEFT;
int KEYBOARD_MAPPING_RIGHT      = SDL_SCANCODE_RIGHT;
int KEYBOARD_MAPPING_A          = SDL_SCANCODE_A;
int KEYBOARD_MAPPING_B          = SDL_SCANCODE_S;
int KEYBOARD_MAPPING_C          = SDL_SCANCODE_D;
int KEYBOARD_MAPPING_X          = SDL_SCANCODE_Q;
int KEYBOARD_MAPPING_Y          = SDL_SCANCODE_W;
int KEYBOARD_MAPPING_Z          = SDL_SCANCODE_E;
int KEYBOARD_MAPPING_L          = SDL_SCANCODE_R;
int KEYBOARD_MAPPING_R          = SDL_SCANCODE_T;
int KEYBOARD_MAPPING_START      = SDL_SCANCODE_RETURN;
int KEYBOARD_MAPPING_SELECT     = SDL_SCANCODE_TAB;
int KEYBOARD_MAPPING_UNKNOWN    = SDL_SCANCODE_UNKNOWN;

// Button Mappings (Controller)
int CONTROLLER_MAPPING_UP         = SDL_CONTROLLER_BUTTON_DPAD_UP;
int CONTROLLER_MAPPING_DOWN       = SDL_CONTROLLER_BUTTON_DPAD_DOWN;
int CONTROLLER_MAPPING_LEFT       = SDL_CONTROLLER_BUTTON_DPAD_LEFT;
int CONTROLLER_MAPPING_RIGHT      = SDL_CONTROLLER_BUTTON_DPAD_RIGHT;
int CONTROLLER_MAPPING_A          = SDL_CONTROLLER_BUTTON_A;
int CONTROLLER_MAPPING_B          = SDL_CONTROLLER_BUTTON_B;
int CONTROLLER_MAPPING_C          = SDL_CONTROLLER_BUTTON_X;
int CONTROLLER_MAPPING_X          = SDL_CONTROLLER_BUTTON_ZL;
int CONTROLLER_MAPPING_Y          = SDL_CONTROLLER_BUTTON_Y;
int CONTROLLER_MAPPING_Z          = SDL_CONTROLLER_BUTTON_ZR;
int CONTROLLER_MAPPING_L          = SDL_CONTROLLER_BUTTON_LEFTSHOULDER;
int CONTROLLER_MAPPING_R          = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;
int CONTROLLER_MAPPING_START      = SDL_CONTROLLER_BUTTON_START;
int CONTROLLER_MAPPING_SELECT     = SDL_CONTROLLER_BUTTON_BACK;
int CONTROLLER_MAPPING_UNKNOWN    = SDL_CONTROLLER_BUTTON_INVALID;

bool ReadSaveRAMData()
{
    useSGame = false;
    char buffer[0x180];
#if RETRO_USE_MOD_LOADER
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/%sSData.bin", redirectSave ? modsPath : getResourcesPath(), savePath);
    else
        sprintf(buffer, "%s%sSData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/%sSData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
    sprintf(buffer, "%s/%sSData.bin", redirectSave ? modsPath : getDocumentsPath(), savePath);
#else
    sprintf(buffer, "%s%sSData.bin", redirectSave ? modsPath : gamePath, savePath);
#endif
#else
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/%sSData.bin", getResourcesPath(), savePath);
    else
        sprintf(buffer, "%s%sSData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/%sSData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
    sprintf(buffer, "%s/%sSData.bin", getDocumentsPath(), savePath);
#else
    sprintf(buffer, "%s%sSData.bin", gamePath, savePath);
#endif
#endif

    FileIO *saveFile = fOpen(buffer, "rb");
    if (!saveFile) {
#if RETRO_USE_MOD_LOADER
#if RETRO_PLATFORM == RETRO_UWP
        if (!usingCWD)
            sprintf(buffer, "%s/%sSGame.bin", redirectSave ? modsPath : getResourcesPath(), savePath);
        else
            sprintf(buffer, "%s%sSGame.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
        sprintf(buffer, "%s/%sSGame.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
        sprintf(buffer, "%s/%sSGame.bin", redirectSave ? modsPath : getDocumentsPath(), savePath);
#else
        sprintf(buffer, "%s%sSGame.bin", redirectSave ? modsPath : gamePath, savePath);
#endif
#else
#if RETRO_PLATFORM == RETRO_UWP
        if (!usingCWD)
            sprintf(buffer, "%s/%sSGame.bin", getResourcesPath(), savePath);
        else
            sprintf(buffer, "%s%sSGame.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
        sprintf(buffer, "%s/%sSGame.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
        sprintf(buffer, "%s/%sSGame.bin", getDocumentsPath(), savePath);
#else
        sprintf(buffer, "%s%sSGame.bin", gamePath, savePath);
#endif
#endif

        saveFile = fOpen(buffer, "rb");
        if (!saveFile)
            return false;
        useSGame = true;
    }
    fRead(saveRAM, sizeof(int), SAVEDATA_SIZE, saveFile);
    fClose(saveFile);
    return true;
}

bool WriteSaveRAMData()
{
    char buffer[0x180];

    if (!useSGame) {
#if RETRO_USE_MOD_LOADER
#if RETRO_PLATFORM == RETRO_UWP
        if (!usingCWD)
            sprintf(buffer, "%s/%sSData.bin", redirectSave ? modsPath : getResourcesPath(), savePath);
        else
            sprintf(buffer, "%s%sSData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
        sprintf(buffer, "%s/%sSData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
        sprintf(buffer, "%s/%sSData.bin", redirectSave ? modsPath : getDocumentsPath(), savePath);
#else
        sprintf(buffer, "%s%sSData.bin", redirectSave ? modsPath : gamePath, savePath);
#endif
#else
#if RETRO_PLATFORM == RETRO_UWP
        if (!usingCWD)
            sprintf(buffer, "%s/%sSData.bin", getResourcesPath(), savePath);
        else
            sprintf(buffer, "%s%sSData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
        sprintf(buffer, "%s/%sSData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
        sprintf(buffer, "%s/%sSData.bin", getDocumentsPath(), savePath);
#else
        sprintf(buffer, "%s%sSData.bin", gamePath, savePath);
#endif
#endif
    }
    else {
#if RETRO_USE_MOD_LOADER
#if RETRO_PLATFORM == RETRO_UWP
        if (!usingCWD)
            sprintf(buffer, "%s/%sSGame.bin", redirectSave ? modsPath : getResourcesPath(), savePath);
        else
            sprintf(buffer, "%s%sSGame.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
        sprintf(buffer, "%s/%sSGame.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
        sprintf(buffer, "%s/%sSGame.bin", redirectSave ? modsPath : getDocumentsPath(), savePath);
#else
        sprintf(buffer, "%s%sSGame.bin", redirectSave ? modsPath : gamePath, savePath);
#endif
#else
#if RETRO_PLATFORM == RETRO_UWP
        if (!usingCWD)
            sprintf(buffer, "%s/%sSGame.bin", getResourcesPath(), savePath);
        else
            sprintf(buffer, "%s%sSGame.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
        sprintf(buffer, "%s/%sSGame.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
        sprintf(buffer, "%s/%sSGame.bin", getDocumentsPath(), savePath);
#else
        sprintf(buffer, "%s%sSGame.bin", gamePath, savePath);
#endif
#endif
    }

    FileIO *saveFile = fOpen(buffer, "wb");
    if (!saveFile)
        return false;
    fWrite(saveRAM, sizeof(int), SAVEDATA_SIZE, saveFile);
    fClose(saveFile);
    return true;
}

void InitUserdata()
{
	// Initialize array values
	for (int c = 0; c < DEFAULT_INPUT_COUNT; c++) {VibrationIntensity[c]  = 1;}

    // userdata files are loaded from this directory
    sprintf(gamePath, "%s", BASE_PATH);
#if RETRO_USE_MOD_LOADER
    sprintf(modsPath, "%s", BASE_PATH);
#endif

#if RETRO_PLATFORM == RETRO_OSX
    char macBuffer[0x400];
    getResourcesPath(macBuffer, sizeof(macBuffer));
    snprintf(gamePath, sizeof(macBuffer), "%s", macBuffer);
    snprintf(modsPath, sizeof(macBuffer), "%s", macBuffer);
    
    mkdir(gamePath, 0777);
#elif RETRO_PLATFORM == RETRO_ANDROID
    {
        char buffer[0x200];

        JNIEnv *env      = (JNIEnv *)SDL_AndroidGetJNIEnv();
        jobject activity = (jobject)SDL_AndroidGetActivity();
        jclass cls(env->GetObjectClass(activity));
        jmethodID method = env->GetMethodID(cls, "getBasePath", "()Ljava/lang/String;");
        auto ret         = env->CallObjectMethod(activity, method);

        strcpy(buffer, env->GetStringUTFChars((jstring)ret, NULL));

        sprintf(gamePath, "%s", buffer);
#if RETRO_USE_MOD_LOADER
        sprintf(modsPath, "%s", buffer);
#endif

        env->DeleteLocalRef(activity);
        env->DeleteLocalRef(cls);
    }
#endif

    char buffer[0x100];
    char inputBuffer[0x20];
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/settings.ini", getResourcesPath());
    else
        sprintf(buffer, "%ssettings.ini", gamePath);
#elif RETRO_PLATFORM == RETRO_OSX || RETRO_PLATFORM == RETRO_ANDROID
    sprintf(buffer, "%s/settings.ini", gamePath);
#else
    sprintf(buffer, BASE_PATH "settings.ini");
#endif

    // if on android make a ".nomedia" file to prevent media scanning
#if RETRO_PLATFORM == RETRO_ANDROID
	char androidBuffer[0x100];
    sprintf(androidBuffer, "%s/.nomedia", gamePath);
#endif
	
    FileIO *file = fOpen(buffer, "rb");
    if (!file) { //no file found, set some defaults
        IniParser ini;

        ini.SetBool("Dev", "DevMenu", Engine.devMenu = false);
        ini.SetBool("Dev", "EngineDebugMode", engineDebugMode = false);
        ini.SetBool("Dev", "FrameProcessTime", Engine.frameProcessTime = false);
        ini.SetBool("Dev", "TxtScripts", forceUseScripts = true);
        forceUseScripts_Config = forceUseScripts;
        ini.SetInteger("Dev", "StartingCategory", Engine.startList = 255);
        ini.SetInteger("Dev", "StartingScene", Engine.startStage = 255);
        ini.SetInteger("Dev", "StartingPlayer", Engine.startPlayer = 255);
        ini.SetInteger("Dev", "StartingSaveFile", Engine.startSave = 255);
        ini.SetInteger("Dev", "FastForwardSpeed", Engine.fastForwardSpeed = 8);
        Engine.startList_Game  = Engine.startList;
        Engine.startStage_Game = Engine.startStage;

        ini.SetBool("Dev", "UseHQModes", Engine.useHQModes = true);
        ini.SetString("Dev", "DataFile", (char *)"Data.rsdk");

        StrCopy(Engine.dataFile[0], "Data.rsdk");
        if (!StrComp(Engine.dataFile[1], "")) {
            ini.SetString("Dev", "DataFile2", (char *)"Data2.rsdk");
            StrCopy(Engine.dataFile[1], "Data2.rsdk");
        }
        if (!StrComp(Engine.dataFile[2], "")) {
            ini.SetString("Dev", "DataFile3", (char *)"Data3.rsdk");
            StrCopy(Engine.dataFile[2], "Data3.rsdk");
        }
        if (!StrComp(Engine.dataFile[3], "")) {
            ini.SetString("Dev", "DataFile4", (char *)"Data4.rsdk");
            StrCopy(Engine.dataFile[3], "Data4.rsdk");
        }

        ini.SetInteger("Game", "Language", Engine.language = RETRO_EN);
        ini.SetInteger("Game", "GameType", Engine.gameTypeID = 0);
        ini.SetBool("Game", "SkipStartMenu", skipStartMenu = true);
        skipStartMenu_Config = skipStartMenu;
        ini.SetInteger("Game", "DisableFocusPause", disableFocusPause = 3);
        disableFocusPause_Config = disableFocusPause;
        ini.SetInteger("Game", "CheckForUpdates", CheckForthemUpdates = true);
        ini.SetInteger("Game", "ForcePlatform", forcePlatform = -1);
        ini.SetInteger("Game", "ForceDeviceType", forceDeviceType = -1);
        ini.SetString("Game", "Username", (char *)"IntegerGeorge802");
        StrCopy(username, "IntegerGeorge802");

#if RETRO_USE_STEAMWORKS
        ini.SetBool("Game", "UseSteam", useSteam = false);
#endif
#if RETRO_USE_DISCORD_SDK
        ini.SetBool("Game", "UseDiscordRPC", useDiscordRPC = true);
#endif
		ini.SetBool("Game", "DLCOverride", DLCOverride = false);
#if RETRO_USE_NETWORKING
        ini.SetString("Network", "Host", (char *)"127.0.0.1");
        StrCopy(networkHost, "127.0.0.1");
        ini.SetInteger("Network", "Port", networkPort = 50);
#endif

        ini.SetBool("Window", "FullScreen", Engine.startFullScreen = DEFAULT_FULLSCREEN);
        ini.SetBool("Window", "Borderless", Engine.borderless = false);
        ini.SetBool("Window", "VSync", Engine.vsync = true);
        ini.SetInteger("Window", "ScalingMode", Engine.scalingMode = 0);
        ini.SetInteger("Window", "WindowScale", Engine.windowScale = 2);
        ini.SetInteger("Window", "ScreenWidth", SCREEN_XSIZE_CONFIG = DEFAULT_SCREEN_XSIZE);
        SCREEN_XSIZE = SCREEN_XSIZE_CONFIG;
        ini.SetInteger("Window", "RefreshRate", Engine.refreshRate = 60);
	    if (Engine.refreshRate > 60)
	        Engine.refreshRate = 60;
        ini.SetInteger("Window", "DimLimit", Engine.dimLimit = 300);
        Engine.dimLimit *= Engine.refreshRate;

        ini.SetFloat("Audio", "BGMVolume", bgmVolume / (float)MAX_VOLUME);
        ini.SetFloat("Audio", "SFXVolume", sfxVolume / (float)MAX_VOLUME);
        ini.SetFloat("Audio", "VoiceVolume", voiceVolume / (float)MAX_VOLUME);

#if RETRO_USING_SDL2
		ini.SetInteger("Keyboard 1", "Up", inputDevice[0][INPUT_UP].keyMappings = KEYBOARD_MAPPING_UP);
		ini.SetInteger("Keyboard 1", "Down", inputDevice[0][INPUT_DOWN].keyMappings = KEYBOARD_MAPPING_DOWN);
		ini.SetInteger("Keyboard 1", "Left", inputDevice[0][INPUT_LEFT].keyMappings = KEYBOARD_MAPPING_LEFT);
		ini.SetInteger("Keyboard 1", "Right", inputDevice[0][INPUT_RIGHT].keyMappings = KEYBOARD_MAPPING_RIGHT);
		ini.SetInteger("Keyboard 1", "A", inputDevice[0][INPUT_BUTTONA].keyMappings = KEYBOARD_MAPPING_A);
		ini.SetInteger("Keyboard 1", "B", inputDevice[0][INPUT_BUTTONB].keyMappings = KEYBOARD_MAPPING_B);
		ini.SetInteger("Keyboard 1", "C", inputDevice[0][INPUT_BUTTONC].keyMappings = KEYBOARD_MAPPING_C);
		ini.SetInteger("Keyboard 1", "X", inputDevice[0][INPUT_BUTTONX].keyMappings = KEYBOARD_MAPPING_X);
		ini.SetInteger("Keyboard 1", "Y", inputDevice[0][INPUT_BUTTONY].keyMappings = KEYBOARD_MAPPING_Y);
		ini.SetInteger("Keyboard 1", "Z", inputDevice[0][INPUT_BUTTONZ].keyMappings = KEYBOARD_MAPPING_Z);
		ini.SetInteger("Keyboard 1", "L", inputDevice[0][INPUT_BUTTONL].keyMappings = KEYBOARD_MAPPING_L);
		ini.SetInteger("Keyboard 1", "R", inputDevice[0][INPUT_BUTTONR].keyMappings = KEYBOARD_MAPPING_R);
		ini.SetInteger("Keyboard 1", "Start", inputDevice[0][INPUT_START].keyMappings = KEYBOARD_MAPPING_START);
		ini.SetInteger("Keyboard 1", "Select", inputDevice[0][INPUT_SELECT].keyMappings = KEYBOARD_MAPPING_SELECT);
		
		for (int i = 1; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Keyboard %d", i + 1);
			
			ini.SetInteger(inputBuffer, "Up", inputDevice[i][INPUT_UP].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Down", inputDevice[i][INPUT_DOWN].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Left", inputDevice[i][INPUT_LEFT].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Right", inputDevice[i][INPUT_RIGHT].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "A", inputDevice[i][INPUT_BUTTONA].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "B", inputDevice[i][INPUT_BUTTONB].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "C", inputDevice[i][INPUT_BUTTONC].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "X", inputDevice[i][INPUT_BUTTONX].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Y", inputDevice[i][INPUT_BUTTONY].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Z", inputDevice[i][INPUT_BUTTONZ].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "L", inputDevice[i][INPUT_BUTTONL].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "R", inputDevice[i][INPUT_BUTTONR].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Start", inputDevice[i][INPUT_START].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
			ini.SetInteger(inputBuffer, "Select", inputDevice[i][INPUT_SELECT].keyMappings = KEYBOARD_MAPPING_UNKNOWN);
		}

		for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Controller %d", i + 1);
			
			ini.SetInteger(inputBuffer, "Up", inputDevice[i][INPUT_UP].contMappings = CONTROLLER_MAPPING_UP);
			ini.SetInteger(inputBuffer, "Down", inputDevice[i][INPUT_DOWN].contMappings = CONTROLLER_MAPPING_DOWN);
			ini.SetInteger(inputBuffer, "Left", inputDevice[i][INPUT_LEFT].contMappings = CONTROLLER_MAPPING_LEFT);
			ini.SetInteger(inputBuffer, "Right", inputDevice[i][INPUT_RIGHT].contMappings = CONTROLLER_MAPPING_RIGHT);
			ini.SetInteger(inputBuffer, "A", inputDevice[i][INPUT_BUTTONA].contMappings = CONTROLLER_MAPPING_A);
			ini.SetInteger(inputBuffer, "B", inputDevice[i][INPUT_BUTTONB].contMappings = CONTROLLER_MAPPING_B);
			ini.SetInteger(inputBuffer, "C", inputDevice[i][INPUT_BUTTONC].contMappings = CONTROLLER_MAPPING_C);
			ini.SetInteger(inputBuffer, "X", inputDevice[i][INPUT_BUTTONX].contMappings = CONTROLLER_MAPPING_X);
			ini.SetInteger(inputBuffer, "Y", inputDevice[i][INPUT_BUTTONY].contMappings = CONTROLLER_MAPPING_Y);
			ini.SetInteger(inputBuffer, "Z", inputDevice[i][INPUT_BUTTONZ].contMappings = CONTROLLER_MAPPING_Z);
			ini.SetInteger(inputBuffer, "L", inputDevice[i][INPUT_BUTTONL].contMappings = CONTROLLER_MAPPING_L);
			ini.SetInteger(inputBuffer, "R", inputDevice[i][INPUT_BUTTONR].contMappings = CONTROLLER_MAPPING_R);
			ini.SetInteger(inputBuffer, "Start", inputDevice[i][INPUT_START].contMappings = CONTROLLER_MAPPING_START);
			ini.SetInteger(inputBuffer, "Select", inputDevice[i][INPUT_SELECT].contMappings = CONTROLLER_MAPPING_SELECT);
			
			ini.SetFloat(inputBuffer, "LStickDeadzone", LSTICK_DEADZONE[i] = 0.3);
			ini.SetFloat(inputBuffer, "RStickDeadzone", RSTICK_DEADZONE[i] = 0.3);
			ini.SetFloat(inputBuffer, "LTriggerDeadzone", LTRIGGER_DEADZONE[i] = 0.3);
			ini.SetFloat(inputBuffer, "RTriggerDeadzone", RTRIGGER_DEADZONE[i] = 0.3);
			
			ini.SetBool(inputBuffer, "ControllerVibration", ControllerVibration[i] = true);
		}
#endif

#if RETRO_USING_SDL1
		ini.SetInteger("Keyboard 1", "Up", inputDevice[0][INPUT_UP].keyMappings = SDLK_UP);
		ini.SetInteger("Keyboard 1", "Down", inputDevice[0][INPUT_DOWN].keyMappings = SDLK_DOWN);
		ini.SetInteger("Keyboard 1", "Left", inputDevice[0][INPUT_LEFT].keyMappings = SDLK_LEFT);
		ini.SetInteger("Keyboard 1", "Right", inputDevice[0][INPUT_RIGHT].keyMappings = SDLK_RIGHT);
		ini.SetInteger("Keyboard 1", "A", inputDevice[0][INPUT_BUTTONA].keyMappings = SDLK_z);
		ini.SetInteger("Keyboard 1", "B", inputDevice[0][INPUT_BUTTONB].keyMappings = SDLK_x);
		ini.SetInteger("Keyboard 1", "C", inputDevice[0][INPUT_BUTTONC].keyMappings = SDLK_c);
		ini.SetInteger("Keyboard 1", "X", inputDevice[0][INPUT_BUTTONX].keyMappings = SDLK_a);
		ini.SetInteger("Keyboard 1", "Y", inputDevice[0][INPUT_BUTTONY].keyMappings = SDLK_s);
		ini.SetInteger("Keyboard 1", "Z", inputDevice[0][INPUT_BUTTONZ].keyMappings = SDLK_d);
		ini.SetInteger("Keyboard 1", "L", inputDevice[0][INPUT_BUTTONL].keyMappings = SDLK_q);
		ini.SetInteger("Keyboard 1", "R", inputDevice[0][INPUT_BUTTONR].keyMappings = SDLK_e);
		ini.SetInteger("Keyboard 1", "Start", inputDevice[0][INPUT_START].keyMappings = SDLK_RETURN);
		ini.SetInteger("Keyboard 1", "Select", inputDevice[0][INPUT_SELECT].keyMappings = SDLK_TAB);
		
		for (int i = 1; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Keyboard %d", i + 1);
			
			ini.SetInteger(inputBuffer, "Up", inputDevice[i][INPUT_UP].keyMappings = 0); //idk what the null value is
			ini.SetInteger(inputBuffer, "Down", inputDevice[i][INPUT_DOWN].keyMappings = 0);
			ini.SetInteger(inputBuffer, "Left", inputDevice[i][INPUT_LEFT].keyMappings = 0);
			ini.SetInteger(inputBuffer, "Right", inputDevice[i][INPUT_RIGHT].keyMappings = 0);
			ini.SetInteger(inputBuffer, "A", inputDevice[i][INPUT_BUTTONA].keyMappings = 0);
			ini.SetInteger(inputBuffer, "B", inputDevice[i][INPUT_BUTTONB].keyMappings = 0);
			ini.SetInteger(inputBuffer, "C", inputDevice[i][INPUT_BUTTONC].keyMappings = 0);
			ini.SetInteger(inputBuffer, "X", inputDevice[i][INPUT_BUTTONX].keyMappings = 0);
			ini.SetInteger(inputBuffer, "Y", inputDevice[i][INPUT_BUTTONY].keyMappings = 0);
			ini.SetInteger(inputBuffer, "Z", inputDevice[i][INPUT_BUTTONZ].keyMappings = 0);
			ini.SetInteger(inputBuffer, "L", inputDevice[i][INPUT_BUTTONL].keyMappings = 0);
			ini.SetInteger(inputBuffer, "R", inputDevice[i][INPUT_BUTTONR].keyMappings = 0);
			ini.SetInteger(inputBuffer, "Start", inputDevice[i][INPUT_START].keyMappings = 0);
			ini.SetInteger(inputBuffer, "Select", inputDevice[i][INPUT_SELECT].keyMappings = 0);
		}

		for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Controller %d", i + 1);
			
			ini.SetInteger(inputBuffer, "Up", inputDevice[i][INPUT_UP].contMappings = 1);
			ini.SetInteger(inputBuffer, "Down", inputDevice[i][INPUT_DOWN].contMappings = 2);
			ini.SetInteger(inputBuffer, "Left", inputDevice[i][INPUT_LEFT].contMappings = 3);
			ini.SetInteger(inputBuffer, "Right", inputDevice[i][INPUT_RIGHT].contMappings = 4);
			ini.SetInteger(inputBuffer, "A", inputDevice[i][INPUT_BUTTONA].contMappings = 5);
			ini.SetInteger(inputBuffer, "B", inputDevice[i][INPUT_BUTTONB].contMappings = 6);
			ini.SetInteger(inputBuffer, "C", inputDevice[i][INPUT_BUTTONC].contMappings = 7);
			ini.SetInteger(inputBuffer, "X", inputDevice[i][INPUT_BUTTONX].contMappings = 10);
			ini.SetInteger(inputBuffer, "Y", inputDevice[i][INPUT_BUTTONY].contMappings = 9);
			ini.SetInteger(inputBuffer, "Z", inputDevice[i][INPUT_BUTTONZ].contMappings = 11);
			ini.SetInteger(inputBuffer, "L", inputDevice[i][INPUT_BUTTONL].contMappings = 12);
			ini.SetInteger(inputBuffer, "R", inputDevice[i][INPUT_BUTTONR].contMappings = 13);
			ini.SetInteger(inputBuffer, "Start", inputDevice[i][INPUT_START].contMappings = 8);
			ini.SetInteger(inputBuffer, "Select", inputDevice[i][INPUT_SELECT].contMappings = 14);
			
			ini.SetFloat(inputBuffer, "LStickDeadzone", LSTICK_DEADZONE[i] = 0.3);
			ini.SetFloat(inputBuffer, "RStickDeadzone", RSTICK_DEADZONE[i] = 0.3);
			ini.SetFloat(inputBuffer, "LTriggerDeadzone", LTRIGGER_DEADZONE[i] = 0.3);
			ini.SetFloat(inputBuffer, "RTriggerDeadzone", RTRIGGER_DEADZONE[i] = 0.3);
			
			ini.SetBool(inputBuffer, "ControllerVibration", ControllerVibration[i] = true);
		}
#endif
		for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Controller%d", i + 1);
			ini.SetInteger("Controller ID Mappings", inputBuffer, controllerIDMap[i] = i + 1);
			controllerIDMap[i] -= 1;
		}

        ini.Write(buffer);
    }
    else { //file loaded, read options and fill in defaults for missing values
        fClose(file);
        IniParser ini(buffer, false);

        if (!ini.GetBool("Dev", "DevMenu", &Engine.devMenu))
            Engine.devMenu = false;
        if (!ini.GetBool("Dev", "EngineDebugMode", &engineDebugMode))
            engineDebugMode = false;
        if (!ini.GetBool("Dev", "FrameProcessTime", &Engine.frameProcessTime))
            Engine.frameProcessTime = false;
        if (!ini.GetBool("Dev", "TxtScripts", &forceUseScripts))
            forceUseScripts = true;
        forceUseScripts_Config = forceUseScripts;
        if (!ini.GetInteger("Dev", "StartingCategory", &Engine.startList))
            Engine.startList = 255;
        if (!ini.GetInteger("Dev", "StartingScene", &Engine.startStage))
            Engine.startStage = 255;
        if (!ini.GetInteger("Dev", "StartingPlayer", &Engine.startPlayer))
            Engine.startPlayer = 255;
        if (!ini.GetInteger("Dev", "StartingSaveFile", &Engine.startSave))
            Engine.startSave = 255;
        if (!ini.GetInteger("Dev", "FastForwardSpeed", &Engine.fastForwardSpeed))
            Engine.fastForwardSpeed = 8;
        if (!ini.GetBool("Dev", "UseHQModes", &Engine.useHQModes))
            Engine.useHQModes = true;

        Engine.startList_Game  = Engine.startList;
        Engine.startStage_Game = Engine.startStage;

        if (!ini.GetString("Dev", "DataFile", Engine.dataFile[0]))
            StrCopy(Engine.dataFile[0], "Data.rsdk");
        if (!StrComp(Engine.dataFile[1], "")) {
            if (!ini.GetString("Dev", "DataFile2", Engine.dataFile[1]))
                StrCopy(Engine.dataFile[1], "");
        }
        if (!StrComp(Engine.dataFile[2], "")) {
            if (!ini.GetString("Dev", "DataFile3", Engine.dataFile[2]))
                StrCopy(Engine.dataFile[2], "");
        }
        if (!StrComp(Engine.dataFile[3], "")) {
            if (!ini.GetString("Dev", "DataFile4", Engine.dataFile[3]))
                StrCopy(Engine.dataFile[3], "");
        }

        if (!ini.GetInteger("Game", "Language", &Engine.language))
            Engine.language = RETRO_EN;
        if (!ini.GetInteger("Game", "GameType", &Engine.gameTypeID))
            Engine.gameTypeID = 0;
        Engine.releaseType = Engine.gameTypeID ? "USE_ORIGINS" : "USE_STANDALONE";

        if (!ini.GetBool("Game", "SkipStartMenu", &skipStartMenu))
            skipStartMenu = true;
        skipStartMenu_Config = skipStartMenu;
        if (!ini.GetInteger("Game", "DisableFocusPause", &disableFocusPause))
            disableFocusPause = 3;
        disableFocusPause_Config = disableFocusPause;
        if (!ini.GetInteger("Game", "CheckForUpdates", &CheckForthemUpdates))
            CheckForthemUpdates = true;
        if (!ini.GetInteger("Game", "ForcePlatform", &forcePlatform))
            forcePlatform = -1;
        Engine.gamePlatformID = forcePlatform == -1 ? Engine.gamePlatformID : forcePlatform;

        if (!ini.GetInteger("Game", "ForceDeviceType", &forceDeviceType))
            forceDeviceType = -1;
        Engine.gamePlatform = forceDeviceType == -1 ? Engine.gamePlatform : (forceDeviceType ? "MOBILE" : "STANDARD");
        Engine.gameDeviceType = forceDeviceType == -1 ? Engine.gameDeviceType : (forceDeviceType ? RETRO_MOBILE : RETRO_STANDARD);
        PrintLog("forceDeviceType == %d", forceDeviceType);
        PrintLog("Engine.gameDeviceType == %d", Engine.gameDeviceType);
        if (!ini.GetString("Game", "Username", username))
            StrCopy(username, "IntegerGeorge802");

#if RETRO_USE_STEAMWORKS
        if (!ini.GetBool("Game", "UseSteam", &useSteam))
            useSteam = false;
        useSteam_Config = useSteam;
#endif
#if RETRO_USE_DISCORD_SDK
        if (!ini.GetBool("Game", "UseDiscordRPC", &useDiscordRPC))
            useDiscordRPC = true;
        useDiscordRPC_Config = useDiscordRPC;
#endif

        if (!ini.GetBool("Game", "DLCOverride", &DLCOverride))
            DLCOverride = false;
#if RETRO_USE_NETWORKING
        if (!ini.GetString("Network", "Host", networkHost))
            StrCopy(networkHost, "127.0.0.1");
        if (!ini.GetInteger("Network", "Port", &networkPort))
            networkPort = 50;
#endif

        if (!ini.GetBool("Window", "FullScreen", &Engine.startFullScreen))
            Engine.startFullScreen = DEFAULT_FULLSCREEN;
        if (!ini.GetBool("Window", "Borderless", &Engine.borderless))
            Engine.borderless = false;
        if (!ini.GetBool("Window", "VSync", &Engine.vsync))
            Engine.vsync = true;
        if (!ini.GetInteger("Window", "ScalingMode", &Engine.scalingMode))
            Engine.scalingMode = 0;
        if (!ini.GetInteger("Window", "WindowScale", &Engine.windowScale))
            Engine.windowScale = 2;
        if (!ini.GetInteger("Window", "ScreenWidth", &SCREEN_XSIZE_CONFIG))
            SCREEN_XSIZE_CONFIG = DEFAULT_SCREEN_XSIZE;
        SCREEN_XSIZE = SCREEN_XSIZE_CONFIG;
        if (!ini.GetInteger("Window", "RefreshRate", &Engine.refreshRate))
            Engine.refreshRate = 60;		
        if (Engine.refreshRate > 60)
            Engine.refreshRate = 60;
        if (!ini.GetInteger("Window", "DimLimit", &Engine.dimLimit))
            Engine.dimLimit = 300; // 5 mins
        if (Engine.dimLimit >= 0)
            Engine.dimLimit *= Engine.refreshRate;

        float bv = 0, sv = 0, vv = 0;
        if (!ini.GetFloat("Audio", "BGMVolume", &bv))
            bv = 1.0f;
        if (!ini.GetFloat("Audio", "SFXVolume", &sv))
            sv = 1.0f;
        if (!ini.GetFloat("Audio", "VoiceVolume", &vv))
            vv = 1.0f;

        bgmVolume = bv * MAX_VOLUME;
        sfxVolume = sv * MAX_VOLUME;
        voiceVolume = vv * MAX_VOLUME;

        if (bgmVolume > MAX_VOLUME)
            bgmVolume = MAX_VOLUME;
        if (bgmVolume < 0)
            bgmVolume = 0;

        if (sfxVolume > MAX_VOLUME)
            sfxVolume = MAX_VOLUME;
        if (sfxVolume < 0)
            sfxVolume = 0;

        if (voiceVolume > MAX_VOLUME)
            voiceVolume = MAX_VOLUME;
        if (voiceVolume < 0)
            voiceVolume = 0;

#if RETRO_USING_SDL2
		if (!ini.GetInteger("Keyboard 1", "Up", &inputDevice[0][INPUT_UP].keyMappings))
			inputDevice[0][INPUT_UP].keyMappings = KEYBOARD_MAPPING_UP;
		if (!ini.GetInteger("Keyboard 1", "Down", &inputDevice[0][INPUT_DOWN].keyMappings))
			inputDevice[0][INPUT_DOWN].keyMappings = KEYBOARD_MAPPING_DOWN;
		if (!ini.GetInteger("Keyboard 1", "Left", &inputDevice[0][INPUT_LEFT].keyMappings))
			inputDevice[0][INPUT_LEFT].keyMappings = KEYBOARD_MAPPING_LEFT;
		if (!ini.GetInteger("Keyboard 1", "Right", &inputDevice[0][INPUT_RIGHT].keyMappings))
			inputDevice[0][INPUT_RIGHT].keyMappings = KEYBOARD_MAPPING_RIGHT;
		if (!ini.GetInteger("Keyboard 1", "A", &inputDevice[0][INPUT_BUTTONA].keyMappings))
			inputDevice[0][INPUT_BUTTONA].keyMappings = KEYBOARD_MAPPING_A;
		if (!ini.GetInteger("Keyboard 1", "B", &inputDevice[0][INPUT_BUTTONB].keyMappings))
			inputDevice[0][INPUT_BUTTONB].keyMappings = KEYBOARD_MAPPING_B;
		if (!ini.GetInteger("Keyboard 1", "C", &inputDevice[0][INPUT_BUTTONC].keyMappings))
			inputDevice[0][INPUT_BUTTONC].keyMappings = KEYBOARD_MAPPING_C;
		if (!ini.GetInteger("Keyboard 1", "X", &inputDevice[0][INPUT_BUTTONX].keyMappings))
			inputDevice[0][INPUT_BUTTONX].keyMappings = KEYBOARD_MAPPING_X;
		if (!ini.GetInteger("Keyboard 1", "Y", &inputDevice[0][INPUT_BUTTONY].keyMappings))
			inputDevice[0][INPUT_BUTTONY].keyMappings = KEYBOARD_MAPPING_Y;
		if (!ini.GetInteger("Keyboard 1", "Z", &inputDevice[0][INPUT_BUTTONZ].keyMappings))
			inputDevice[0][INPUT_BUTTONZ].keyMappings = KEYBOARD_MAPPING_Z;
		if (!ini.GetInteger("Keyboard 1", "L", &inputDevice[0][INPUT_BUTTONL].keyMappings))
			inputDevice[0][INPUT_BUTTONL].keyMappings = KEYBOARD_MAPPING_L;
		if (!ini.GetInteger("Keyboard 1", "R", &inputDevice[0][INPUT_BUTTONR].keyMappings))
			inputDevice[0][INPUT_BUTTONR].keyMappings = KEYBOARD_MAPPING_R;
		if (!ini.GetInteger("Keyboard 1", "Start", &inputDevice[0][INPUT_START].keyMappings))
			inputDevice[0][INPUT_START].keyMappings = KEYBOARD_MAPPING_START;
		if (!ini.GetInteger("Keyboard 1", "Select", &inputDevice[0][INPUT_SELECT].keyMappings))
			inputDevice[0][INPUT_SELECT].keyMappings = KEYBOARD_MAPPING_SELECT;

		for (int i = 1; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Keyboard %d", i + 1);
			
			if (!ini.GetInteger(inputBuffer, "Up", &inputDevice[i][INPUT_UP].keyMappings))
				inputDevice[i][INPUT_UP].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Down", &inputDevice[i][INPUT_DOWN].keyMappings))
				inputDevice[i][INPUT_DOWN].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Left", &inputDevice[i][INPUT_LEFT].keyMappings))
				inputDevice[i][INPUT_LEFT].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Right", &inputDevice[i][INPUT_RIGHT].keyMappings))
				inputDevice[i][INPUT_RIGHT].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "A", &inputDevice[i][INPUT_BUTTONA].keyMappings))
				inputDevice[i][INPUT_BUTTONA].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "B", &inputDevice[i][INPUT_BUTTONB].keyMappings))
				inputDevice[i][INPUT_BUTTONB].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "C", &inputDevice[i][INPUT_BUTTONC].keyMappings))
				inputDevice[i][INPUT_BUTTONC].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "X", &inputDevice[i][INPUT_BUTTONX].keyMappings))
				inputDevice[i][INPUT_BUTTONX].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Y", &inputDevice[i][INPUT_BUTTONY].keyMappings))
				inputDevice[i][INPUT_BUTTONY].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Z", &inputDevice[i][INPUT_BUTTONZ].keyMappings))
				inputDevice[i][INPUT_BUTTONZ].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "L", &inputDevice[i][INPUT_BUTTONL].keyMappings))
				inputDevice[i][INPUT_BUTTONL].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "R", &inputDevice[i][INPUT_BUTTONR].keyMappings))
				inputDevice[i][INPUT_BUTTONR].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Start", &inputDevice[i][INPUT_START].keyMappings))
				inputDevice[i][INPUT_START].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
			if (!ini.GetInteger(inputBuffer, "Select", &inputDevice[i][INPUT_SELECT].keyMappings))
				inputDevice[i][INPUT_SELECT].keyMappings = KEYBOARD_MAPPING_UNKNOWN;
		}
		
		for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Controller %d", i + 1);
			
			if (!ini.GetInteger(inputBuffer, "Up", &inputDevice[i][INPUT_UP].contMappings))
				inputDevice[i][INPUT_UP].contMappings = CONTROLLER_MAPPING_UP;
			if (!ini.GetInteger(inputBuffer, "Down", &inputDevice[i][INPUT_DOWN].contMappings))
				inputDevice[i][INPUT_DOWN].contMappings = CONTROLLER_MAPPING_DOWN;
			if (!ini.GetInteger(inputBuffer, "Left", &inputDevice[i][INPUT_LEFT].contMappings))
				inputDevice[i][INPUT_LEFT].contMappings = CONTROLLER_MAPPING_LEFT;
			if (!ini.GetInteger(inputBuffer, "Right", &inputDevice[i][INPUT_RIGHT].contMappings))
				inputDevice[i][INPUT_RIGHT].contMappings = CONTROLLER_MAPPING_RIGHT;
			if (!ini.GetInteger(inputBuffer, "A", &inputDevice[i][INPUT_BUTTONA].contMappings))
				inputDevice[i][INPUT_BUTTONA].contMappings = CONTROLLER_MAPPING_A;
			if (!ini.GetInteger(inputBuffer, "B", &inputDevice[i][INPUT_BUTTONB].contMappings))
				inputDevice[i][INPUT_BUTTONB].contMappings = CONTROLLER_MAPPING_B;
			if (!ini.GetInteger(inputBuffer, "C", &inputDevice[i][INPUT_BUTTONC].contMappings))
				inputDevice[i][INPUT_BUTTONC].contMappings = CONTROLLER_MAPPING_C;
			if (!ini.GetInteger(inputBuffer, "X", &inputDevice[i][INPUT_BUTTONX].contMappings))
				inputDevice[i][INPUT_BUTTONX].contMappings = CONTROLLER_MAPPING_X;
			if (!ini.GetInteger(inputBuffer, "Y", &inputDevice[i][INPUT_BUTTONY].contMappings))
				inputDevice[i][INPUT_BUTTONY].contMappings = CONTROLLER_MAPPING_Y;
			if (!ini.GetInteger(inputBuffer, "Z", &inputDevice[i][INPUT_BUTTONZ].contMappings))
				inputDevice[i][INPUT_BUTTONZ].contMappings = CONTROLLER_MAPPING_Z;
			if (!ini.GetInteger(inputBuffer, "L", &inputDevice[i][INPUT_BUTTONL].contMappings))
				inputDevice[i][INPUT_BUTTONL].contMappings = CONTROLLER_MAPPING_L;
			if (!ini.GetInteger(inputBuffer, "R", &inputDevice[i][INPUT_BUTTONR].contMappings))
				inputDevice[i][INPUT_BUTTONR].contMappings = CONTROLLER_MAPPING_R;
			if (!ini.GetInteger(inputBuffer, "Start", &inputDevice[i][INPUT_START].contMappings))
				inputDevice[i][INPUT_START].contMappings = CONTROLLER_MAPPING_START;
			if (!ini.GetInteger(inputBuffer, "Select", &inputDevice[i][INPUT_SELECT].contMappings))
				inputDevice[i][INPUT_SELECT].contMappings = CONTROLLER_MAPPING_SELECT;
			
			if (!ini.GetFloat(inputBuffer, "LStickDeadzone", &LSTICK_DEADZONE[i]))
				LSTICK_DEADZONE[i] = 0.3;
			if (!ini.GetFloat(inputBuffer, "RStickDeadzone", &RSTICK_DEADZONE[i]))
				RSTICK_DEADZONE[i] = 0.3;
			if (!ini.GetFloat(inputBuffer, "LTriggerDeadzone", &LTRIGGER_DEADZONE[i]))
				LTRIGGER_DEADZONE[i] = 0.3;
			if (!ini.GetFloat(inputBuffer, "RTriggerDeadzone", &RTRIGGER_DEADZONE[i]))
				RTRIGGER_DEADZONE[i] = 0.3;
			
			if (!ini.GetBool(inputBuffer, "ControllerVibration", &ControllerVibration[i]))
				ControllerVibration[i] = true;
		}
#endif
	
#if RETRO_USING_SDL1
		if (!ini.GetInteger("Keyboard 1", "Up", &inputDevice[0][INPUT_UP].keyMappings))
			inputDevice[0][INPUT_UP].keyMappings = SDLK_UP;
		if (!ini.GetInteger("Keyboard 1", "Down", &inputDevice[0][INPUT_DOWN].keyMappings))
			inputDevice[0][INPUT_DOWN].keyMappings = SDLK_DOWN;
		if (!ini.GetInteger("Keyboard 1", "Left", &inputDevice[0][INPUT_LEFT].keyMappings))
			inputDevice[0][INPUT_LEFT].keyMappings = SDLK_LEFT;
		if (!ini.GetInteger("Keyboard 1", "Right", &inputDevice[0][INPUT_RIGHT].keyMappings))
			inputDevice[0][INPUT_RIGHT].keyMappings = SDLK_RIGHT;
		if (!ini.GetInteger("Keyboard 1", "A", &inputDevice[0][INPUT_BUTTONA].keyMappings))
			inputDevice[0][INPUT_BUTTONA].keyMappings = SDLK_z;
		if (!ini.GetInteger("Keyboard 1", "B", &inputDevice[0][INPUT_BUTTONB].keyMappings))
			inputDevice[0][INPUT_BUTTONB].keyMappings = SDLK_x;
		if (!ini.GetInteger("Keyboard 1", "C", &inputDevice[0][INPUT_BUTTONC].keyMappings))
			inputDevice[0][INPUT_BUTTONC].keyMappings = SDLK_c;
		if (!ini.GetInteger("Controller 1", "X", &inputDevice[0][INPUT_BUTTONX].contMappings))
			inputDevice[0][INPUT_BUTTONX].contMappings = SDLK_a;
		if (!ini.GetInteger("Controller 1", "Y", &inputDevice[0][INPUT_BUTTONY].contMappings))
			inputDevice[0][INPUT_BUTTONY].contMappings = SDLK_s;
		if (!ini.GetInteger("Controller 1", "Z", &inputDevice[0][INPUT_BUTTONZ].contMappings))
			inputDevice[0][INPUT_BUTTONZ].contMappings = SDLK_d;
		if (!ini.GetInteger("Controller 1", "L", &inputDevice[0][INPUT_BUTTONL].contMappings))
			inputDevice[0][INPUT_BUTTONL].contMappings = SDLK_q;
		if (!ini.GetInteger("Controller 1", "R", &inputDevice[0][INPUT_BUTTONR].contMappings))
			inputDevice[0][INPUT_BUTTONR].contMappings = SDLK_e;
		if (!ini.GetInteger("Keyboard 1", "Start", &inputDevice[0][INPUT_START].keyMappings))
			inputDevice[0][INPUT_START].keyMappings = SDLK_RETURN;
		if (!ini.GetInteger("Keyboard 1", "Select", &inputDevice[0][INPUT_SELECT].keyMappings))
			inputDevice[0][INPUT_SELECT].keyMappings = SDLK_TAB;
		
		for (int i = 1; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Keyboard %d", i + 1);
			
			if (!ini.GetInteger(inputBuffer, "Up", &inputDevice[i][INPUT_UP].keyMappings))
				inputDevice[i][INPUT_UP].keyMappings = SDLK_UP;
			if (!ini.GetInteger(inputBuffer, "Down", &inputDevice[i][INPUT_DOWN].keyMappings))
				inputDevice[i][INPUT_DOWN].keyMappings = SDLK_DOWN;
			if (!ini.GetInteger(inputBuffer, "Left", &inputDevice[i][INPUT_LEFT].keyMappings))
				inputDevice[i][INPUT_LEFT].keyMappings = SDLK_LEFT;
			if (!ini.GetInteger(inputBuffer, "Right", &inputDevice[i][INPUT_RIGHT].keyMappings))
				inputDevice[i][INPUT_RIGHT].keyMappings = SDLK_RIGHT;
			if (!ini.GetInteger(inputBuffer, "A", &inputDevice[i][INPUT_BUTTONA].keyMappings))
				inputDevice[i][INPUT_BUTTONA].keyMappings = SDLK_z;
			if (!ini.GetInteger(inputBuffer, "B", &inputDevice[i][INPUT_BUTTONB].keyMappings))
				inputDevice[i][INPUT_BUTTONB].keyMappings = SDLK_x;
			if (!ini.GetInteger(inputBuffer, "C", &inputDevice[i][INPUT_BUTTONC].keyMappings))
				inputDevice[i][INPUT_BUTTONC].keyMappings = SDLK_c;
			if (!ini.GetInteger(inputBuffer, "X", &inputDevice[i][INPUT_BUTTONX].contMappings))
				inputDevice[i][INPUT_BUTTONX].contMappings = SDLK_a;
			if (!ini.GetInteger(inputBuffer, "Y", &inputDevice[i][INPUT_BUTTONY].contMappings))
				inputDevice[i][INPUT_BUTTONY].contMappings = SDLK_s;
			if (!ini.GetInteger(inputBuffer, "Z", &inputDevice[i][INPUT_BUTTONZ].contMappings))
				inputDevice[i][INPUT_BUTTONZ].contMappings = SDLK_d;
			if (!ini.GetInteger(inputBuffer, "L", &inputDevice[i][INPUT_BUTTONL].contMappings))
				inputDevice[i][INPUT_BUTTONL].contMappings = SDLK_q;
			if (!ini.GetInteger(inputBuffer, "R", &inputDevice[i][INPUT_BUTTONR].contMappings))
				inputDevice[i][INPUT_BUTTONR].contMappings = SDLK_e;
			if (!ini.GetInteger(inputBuffer, "Start", &inputDevice[i][INPUT_START].keyMappings))
				inputDevice[i][INPUT_START].keyMappings = SDLK_RETURN;
			if (!ini.GetInteger(inputBuffer, "Select", &inputDevice[i][INPUT_SELECT].keyMappings))
				inputDevice[i][INPUT_SELECT].keyMappings = SDLK_TAB;
		}
		
		for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Controller %d", i + 1);
			
			if (!ini.GetInteger(inputBuffer, "Up", &inputDevice[i][INPUT_UP].contMappings))
				inputDevice[i][INPUT_UP].contMappings = 1;
			if (!ini.GetInteger(inputBuffer, "Down", &inputDevice[i][INPUT_DOWN].contMappings))
				inputDevice[i][INPUT_DOWN].contMappings = 2;
			if (!ini.GetInteger(inputBuffer, "Left", &inputDevice[i][INPUT_LEFT].contMappings))
				inputDevice[i][INPUT_LEFT].contMappings = 3;
			if (!ini.GetInteger(inputBuffer, "Right", &inputDevice[i][INPUT_RIGHT].contMappings))
				inputDevice[i][INPUT_RIGHT].contMappings = 4;
			if (!ini.GetInteger(inputBuffer, "A", &inputDevice[i][INPUT_BUTTONA].contMappings))
				inputDevice[i][INPUT_BUTTONA].contMappings = 5;
			if (!ini.GetInteger(inputBuffer, "B", &inputDevice[i][INPUT_BUTTONB].contMappings))
				inputDevice[i][INPUT_BUTTONB].contMappings = 6;
			if (!ini.GetInteger(inputBuffer, "C", &inputDevice[i][INPUT_BUTTONC].contMappings))
				inputDevice[i][INPUT_BUTTONC].contMappings = 7;
			if (!ini.GetInteger(inputBuffer, "X", &inputDevice[i][INPUT_BUTTONX].contMappings))
				inputDevice[i][INPUT_BUTTONX].contMappings = 9;
			if (!ini.GetInteger(inputBuffer, "Y", &inputDevice[i][INPUT_BUTTONY].contMappings))
				inputDevice[i][INPUT_BUTTONY].contMappings = 10;
			if (!ini.GetInteger(inputBuffer, "Z", &inputDevice[i][INPUT_BUTTONZ].contMappings))
				inputDevice[i][INPUT_BUTTONZ].contMappings = 11;
			if (!ini.GetInteger(inputBuffer, "L", &inputDevice[i][INPUT_BUTTONL].contMappings))
				inputDevice[i][INPUT_BUTTONL].contMappings = 12;
			if (!ini.GetInteger(inputBuffer, "R", &inputDevice[i][INPUT_BUTTONR].contMappings))
				inputDevice[i][INPUT_BUTTONR].contMappings = 13;
			if (!ini.GetInteger(inputBuffer, "Start", &inputDevice[i][INPUT_START].contMappings))
				inputDevice[i][INPUT_START].contMappings = 8;
			if (!ini.GetInteger(inputBuffer, "Select", &inputDevice[i][INPUT_SELECT].contMappings))
				inputDevice[i][INPUT_SELECT].contMappings = 14;
            
			if (!ini.GetFloat(inputBuffer, "LStickDeadzone", &LSTICK_DEADZONE[i]))
				LSTICK_DEADZONE[i] = 0.3;
			if (!ini.GetFloat(inputBuffer, "RStickDeadzone", &RSTICK_DEADZONE[i]))
				RSTICK_DEADZONE[i] = 0.3;
			if (!ini.GetFloat(inputBuffer, "LTriggerDeadzone", &LTRIGGER_DEADZONE[i]))
				LTRIGGER_DEADZONE[i] = 0.3;
			if (!ini.GetFloat(inputBuffer, "RTriggerDeadzone", &RTRIGGER_DEADZONE[i]))
				RTRIGGER_DEADZONE[i] = 0.3;
			
			if (!ini.GetBool(inputBuffer, "ControllerVibration", &ControllerVibration[i]))
				ControllerVibration[i] = true;
		}
#endif
		
		for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
			sprintf(inputBuffer, "Controller%d", i + 1);
			
			if (!ini.GetInteger("Controller ID Mappings", inputBuffer, &controllerIDMap[i]))
				controllerIDMap[i] = i;
			else
				controllerIDMap[i] -= 1;
		}
	}
	
#if RETRO_USING_SDL2
    // Support for extra controller types SDL doesn't recognise
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/controllerdb.txt", getResourcesPath());
    else
        sprintf(buffer, "%scontrollerdb.txt", gamePath);
#elif RETRO_PLATFORM == RETRO_OSX || RETRO_PLATFORM == RETRO_ANDROID
    sprintf(buffer, "%s/controllerdb.txt", gamePath);
#else
    sprintf(buffer, BASE_PATH "controllerdb.txt");
#endif
    file = fOpen(buffer, "rb");
    if (file) {
        fClose(file);

        int nummaps = SDL_GameControllerAddMappingsFromFile(buffer);
        if (nummaps >= 0)
            PrintLog("Loaded %d controller mappings from '%s'", nummaps, buffer);
    }
#endif

#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/UData.bin", getResourcesPath());
    else
        sprintf(buffer, "%sUData.bin", gamePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/UData.bin", gamePath);
#else
    sprintf(buffer, "%sUData.bin", gamePath);
#endif
    file = fOpen(buffer, "rb");
    if (file) {
        fClose(file);
        ReadUserdata();
    }
    else {
        WriteUserdata();
    }
}

void WriteSettings()
{   // write file, with current values
    IniParser ini;

    ini.SetComment("Dev", "DevMenuComment", "Enable this flag to activate dev menu via the ESC key");
    ini.SetBool("Dev", "DevMenu", Engine.devMenu);
    ini.SetComment("Dev", "DebugModeComment",
                   "Enable this flag to activate features used for debugging the engine (may result in slightly slower game speed)");
    ini.SetBool("Dev", "EngineDebugMode", engineDebugMode);
    ini.SetComment("Dev", "ProcessTimeComment", "Enable this flag to show how long it took to process the last frame in milliseconds");
    ini.SetBool("Dev", "FrameProcessTime", Engine.frameProcessTime);
    ini.SetComment("Dev", "ScriptsComment", "Enable this flag to force the engine to load from the scripts folder instead of from bytecode");
    ini.SetBool("Dev", "TxtScripts", forceUseScripts_Config);
    ini.SetComment("Dev", "SCComment", "Sets the starting category ID");
    ini.SetInteger("Dev", "StartingCategory", Engine.startList);
    ini.SetComment("Dev", "SSComment", "Sets the starting scene ID");
    ini.SetInteger("Dev", "StartingScene", Engine.startStage);
    ini.SetComment("Dev", "SPComment", "Sets the starting player ID");
    ini.SetInteger("Dev", "StartingPlayer", Engine.startPlayer);
    ini.SetComment("Dev", "SSaveComment", "Sets the starting save file ID");
    ini.SetInteger("Dev", "StartingSaveFile", Engine.startSave);
    ini.SetComment("Dev", "FFComment", "Determines how fast the game will be when fastforwarding is active");
    ini.SetInteger("Dev", "FastForwardSpeed", Engine.fastForwardSpeed);
    ini.SetComment(
        "Dev", "UseHQComment",
        "Determines if applicable rendering modes (such as 3D floor from special stages) will render in \"High Quality\" mode or standard mode");
    ini.SetBool("Dev", "UseHQModes", Engine.useHQModes);

    ini.SetComment("Dev", "DataFileComment", "Determines where the first RSDK file will be loaded from");
    ini.SetString("Dev", "DataFile", Engine.dataFile[0]);
    if (!StrComp(Engine.dataFile[1], "")) {
        ini.SetComment("Dev", "DataFileComment2", "Determines where the second RSDK file will be loaded from");
        ini.SetString("Dev", "DataFile2", Engine.dataFile[1]);
    }
    if (!StrComp(Engine.dataFile[2], "")) {
        ini.SetComment("Dev", "DataFileComment3", "Determines where the third RSDK file will be loaded from (normally unused)");
        ini.SetString("Dev", "DataFile3", Engine.dataFile[2]);
    }
    if (!StrComp(Engine.dataFile[3], "")) {
        ini.SetComment("Dev", "DataFileComment4", "Determines where the fourth RSDK file will be loaded from (normally unused)");
        ini.SetString("Dev", "DataFile4", Engine.dataFile[3]);
    }

    ini.SetComment("Game", "LangComment",
                   "Sets the game language (0 = EN, 1 = FR, 2 = IT, 3 = DE, 4 = ES, 5 = JP, 6 = PT, 7 = RU, 8 = KO, 9 = ZH, 10 = ZS)");
    ini.SetInteger("Game", "Language", Engine.language);
    ini.SetComment("Game", "GameTypeComment", "Determines game type in scripts (0 = Standalone/Original releases, 1 = Origins release)");
    ini.SetInteger("Game", "GameType", Engine.gameTypeID);
    ini.SetComment("Game", "SSMenuComment", "If set to true, disables the start menu");
    ini.SetBool("Game", "SkipStartMenu", skipStartMenu_Config);
    ini.SetComment("Game", "DFPMenuComment",
                   "Handles pausing behaviour when focus is lost\n; 0 = Game focus enabled, engine focus enabled\n; 1 = Game focus disabled, "
                   "engine focus enabled\n; 2 = Game focus enabled, engine focus disabled\n; 3 = Game focus disabled, engine focus disabled");
    ini.SetInteger("Game", "DisableFocusPause", disableFocusPause_Config);
    ini.SetComment("Game", "UpdatesComment", "When enabled, the game will check for updates on startup");
    ini.SetInteger("Game", "CheckForUpdates", CheckForthemUpdates);
    ini.SetComment("Game", "ForcePlatformComment",
                   "Forces the platform used in scripts (-1 = use the current platform).\n; "
                   "Check the Platform list for more info: "
                   "https://prodnw.github.io/RSDK-Modding-Wiki-v4-Plus/RSDKv4/Decompilation/SettingsINI/#platforms");
    ini.SetInteger("Game", "ForcePlatform", forcePlatform);
    ini.SetComment("Game", "ForceDeviceTypeComment", "Forces the device type used in scripts.\n; "
                   "(-1 = use the current device type, 0 = Standalone, 1 = Mobile).\n; "
                   "Check the Device Type list for more info: "
                   "https://prodnw.github.io/RSDK-Modding-Wiki-v4-Plus/RSDKv4/Decompilation/SettingsINI/#device-types");
    ini.SetInteger("Game", "ForceDeviceType", forceDeviceType);
    ini.SetComment("Game", "UsernameComment", "The username stored locally for the game");
    ini.SetString("Game", "Username", username);
#if RETRO_USE_STEAMWORKS
    ini.SetComment("Game", "UseSteamComment", "Enable this flag to enable Steam, giving you access to Plus content if you own it");
    ini.SetBool("Game", "UseSteam", useSteam_Config);
#endif
#if RETRO_USE_DISCORD_SDK
    ini.SetComment("Game", "UseDiscordRPCComment", "Enable this flag to enable the use of Discord Rich Presence");
    ini.SetBool("Game", "UseDiscordRPC", useDiscordRPC_Config);
#endif
    ini.SetComment("Game", "DLCOverrideComment", "Enable this flag to override DLC checks");
    ini.SetBool("Game", "DLCOverride", DLCOverride);

#if RETRO_USE_NETWORKING
    ini.SetComment("Network", "HostComment", "The host (IP address or \"URL\") that the game will try to connect to");
    ini.SetString("Network", "Host", networkHost);
    ini.SetComment("Network", "PortComment", "The port the game will try to connect to");
    ini.SetInteger("Network", "Port", networkPort);
#endif

    ini.SetComment("Window", "FSComment", "Determines if the window will be fullscreen or not");
    ini.SetBool("Window", "FullScreen", Engine.startFullScreen);
    ini.SetComment("Window", "BLComment", "Determines if the window will be borderless or not");
    ini.SetBool("Window", "Borderless", Engine.borderless);
    ini.SetComment("Window", "VSComment",
                   "Determines if VSync will be active or not (not recommended as the engine is built around running at 60 FPS)");
    ini.SetBool("Window", "VSync", Engine.vsync);
    ini.SetComment("Window", "SMComment", "Determines what scaling is used. 0=nearest, 1=integer, 2=sharp bilinear, 3=regular bilinear");
    ini.SetInteger("Window", "ScalingMode", Engine.scalingMode);
    ini.SetComment("Window", "WSComment", "How big the window will be");
    ini.SetInteger("Window", "WindowScale", Engine.windowScale);
    ini.SetComment("Window", "SWComment", "How wide the base screen will be in pixels");
    ini.SetInteger("Window", "ScreenWidth", SCREEN_XSIZE_CONFIG);
    ini.SetComment("Window", "RRComment", "Determines the target FPS");
    ini.SetInteger("Window", "RefreshRate", Engine.refreshRate);
    ini.SetComment("Window", "DLComment", "Determines the dim timer in seconds, set to -1 to disable dimming");
    ini.SetInteger("Window", "DimLimit", Engine.dimLimit >= 0 ? Engine.dimLimit / Engine.refreshRate : -1);

    ini.SetFloat("Audio", "BGMVolume", bgmVolume / (float)MAX_VOLUME);
    ini.SetFloat("Audio", "SFXVolume", sfxVolume / (float)MAX_VOLUME);
    ini.SetFloat("Audio", "VoiceVolume", voiceVolume / (float)MAX_VOLUME);

	char buf[3][0x100];
	for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
		sprintf(buf[0], "Keyboard %d", i + 1);
		sprintf(buf[1], "IK%dComment", i + 1);
#if RETRO_USING_SDL2
		sprintf(buf[2], "Keyboard Mappings for P%d (Based on: https://wiki.libsdl.org/SDL2/SDL_Scancode)", i + 1);
#elif RETRO_USING_SDL1
		sprintf(buf[2], "Keyboard Mappings for P%d (Based on: https://www.libsdl.org/release/SDL-1.2.15/docs/html/sdlkey.html)", i + 1);
#else
		sprintf(buf[2], "Keyboard Mappings for P%d", i + 1);
#endif
		ini.SetComment(buf[0], buf[1], buf[2]);
		
		ini.SetInteger(buf[0], "Up", inputDevice[i][INPUT_UP].keyMappings);
		ini.SetInteger(buf[0], "Down", inputDevice[i][INPUT_DOWN].keyMappings);
		ini.SetInteger(buf[0], "Left", inputDevice[i][INPUT_LEFT].keyMappings);
		ini.SetInteger(buf[0], "Right", inputDevice[i][INPUT_RIGHT].keyMappings);
		ini.SetInteger(buf[0], "A", inputDevice[i][INPUT_BUTTONA].keyMappings);
		ini.SetInteger(buf[0], "B", inputDevice[i][INPUT_BUTTONB].keyMappings);
		ini.SetInteger(buf[0], "C", inputDevice[i][INPUT_BUTTONC].keyMappings);
		ini.SetInteger(buf[0], "X", inputDevice[i][INPUT_BUTTONX].keyMappings);
		ini.SetInteger(buf[0], "Y", inputDevice[i][INPUT_BUTTONY].keyMappings);
		ini.SetInteger(buf[0], "Z", inputDevice[i][INPUT_BUTTONZ].keyMappings);
		ini.SetInteger(buf[0], "L", inputDevice[i][INPUT_BUTTONL].keyMappings);
		ini.SetInteger(buf[0], "R", inputDevice[i][INPUT_BUTTONR].keyMappings);
		ini.SetInteger(buf[0], "Start", inputDevice[i][INPUT_START].keyMappings);
		ini.SetInteger(buf[0], "Select", inputDevice[i][INPUT_SELECT].keyMappings);
	}

	for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
		sprintf(buf[0], "Controller %d", i + 1);
		sprintf(buf[1], "IC%dComment", i + 1);
#if RETRO_USING_SDL2
		sprintf(buf[2], "Controller Mappings for P%d (Based on: https://rsdkmodding.com/RSDKv4/Decompilation/SettingsINI/#controller-buttons)", i + 1);
#else
		sprintf(buf[2], "Controller Mappings for P%d", i + 1);
#endif
		ini.SetComment(buf[0], buf[1], buf[2]);
		
		ini.SetInteger(buf[0], "Up", inputDevice[i][INPUT_UP].contMappings);
		ini.SetInteger(buf[0], "Down", inputDevice[i][INPUT_DOWN].contMappings);
		ini.SetInteger(buf[0], "Left", inputDevice[i][INPUT_LEFT].contMappings);
		ini.SetInteger(buf[0], "Right", inputDevice[i][INPUT_RIGHT].contMappings);
		ini.SetInteger(buf[0], "A", inputDevice[i][INPUT_BUTTONA].contMappings);
		ini.SetInteger(buf[0], "B", inputDevice[i][INPUT_BUTTONB].contMappings);
		ini.SetInteger(buf[0], "C", inputDevice[i][INPUT_BUTTONC].contMappings);
		ini.SetInteger(buf[0], "X", inputDevice[i][INPUT_BUTTONX].contMappings);
		ini.SetInteger(buf[0], "Y", inputDevice[i][INPUT_BUTTONY].contMappings);
		ini.SetInteger(buf[0], "Z", inputDevice[i][INPUT_BUTTONZ].contMappings);
		ini.SetInteger(buf[0], "L", inputDevice[i][INPUT_BUTTONL].contMappings);
		ini.SetInteger(buf[0], "R", inputDevice[i][INPUT_BUTTONR].contMappings);
		ini.SetInteger(buf[0], "Start", inputDevice[i][INPUT_START].contMappings);
		ini.SetInteger(buf[0], "Select", inputDevice[i][INPUT_SELECT].contMappings);
		
		ini.SetComment(buf[0], "DeadZoneComment", "Deadzones, 0.0-1.0");
		ini.SetFloat(buf[0], "LStickDeadzone", LSTICK_DEADZONE[i]);
		ini.SetFloat(buf[0], "RStickDeadzone", RSTICK_DEADZONE[i]);
		ini.SetFloat(buf[0], "LTriggerDeadzone", LTRIGGER_DEADZONE[i]);
		ini.SetFloat(buf[0], "RTriggerDeadzone", RTRIGGER_DEADZONE[i]);
		
		ini.SetComment(buf[0], "VibrationComment", "When enabled, your controller will vibrate when applicable");
		ini.SetBool(buf[0], "ControllerVibration", ControllerVibration[i]);
	}
	
	ini.SetComment("Controller ID Mappings", "ICMappingsComment",
					"Controller to Input ID mappings, in the format of\n; "
					"Gamepad number = Player number");
	for (int i = 0; i < DEFAULT_INPUT_COUNT; i++) {
		sprintf(buf[0], "Controller%d", i + 1);
		ini.SetInteger("Controller ID Mappings", buf[0], controllerIDMap[i] + 1);
	}

    char buffer[0x100];

#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/settings.ini", getResourcesPath());
    else
        sprintf(buffer, "%ssettings.ini", gamePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/settings.ini", gamePath);
#else
    sprintf(buffer, "%ssettings.ini", gamePath);
#endif

    ini.Write(buffer, false);
}

void ReadUserdata()
{
    char buffer[0x100];
#if RETRO_USE_MOD_LOADER
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/%sUData.bin", redirecunusedtSave ? modsPath : getResourcesPath(), savePath);
    else
        sprintf(buffer, "%s%sUData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/%sUData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
    sprintf(buffer, "%s/%sUData.bin", redirectSave ? modsPath : getDocumentsPath(), savePath);
#else
    sprintf(buffer, "%s%sUData.bin", redirectSave ? modsPath : gamePath, savePath);
#endif
#else
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/%sUData.bin", getResourcesPath(), savePath);
    else
        sprintf(buffer, "%s%sUData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/%sUData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
    sprintf(buffer, "%s/%sUData.bin", getDocumentsPath(), savePath);
#else
    sprintf(buffer, "%s%sUData.bin", gamePath, savePath);
#endif
#endif
    FileIO *userFile = fOpen(buffer, "rb");
    if (!userFile)
        return;

    int buf = 0;
    for (int a = 0; a < ACHIEVEMENT_COUNT; ++a) {
        fRead(&buf, 4, 1, userFile);
        achievements[a].status = buf;
    }
    for (int l = 0; l < LEADERBOARD_COUNT; ++l) {
        fRead(&buf, 4, 1, userFile);
        leaderboards[l].score = buf;
        if (!leaderboards[l].score)
            leaderboards[l].score = 0x7FFFFFF;
    }

    unsigned long long filePlaytime = 0;
    if (fRead(&filePlaytime, sizeof(filePlaytime), 1, userFile) == 1) {
        totalPlaytimeMs = filePlaytime;
    }

    fClose(userFile);

    if (Engine.onlineActive) {
        // Load from online
    }
}

void WriteUserdata()
{
    char buffer[0x100];
#if RETRO_USE_MOD_LOADER
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/%sUData.bin", redirectSave ? modsPath : getResourcesPath(), savePath);
    else
        sprintf(buffer, "%s%sUData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/%sUData.bin", redirectSave ? modsPath : gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
    sprintf(buffer, "%s/%sUData.bin", redirectSave ? modsPath : getDocumentsPath(), savePath);
#else
    sprintf(buffer, "%s%sUData.bin", redirectSave ? modsPath : gamePath, savePath);
#endif
#else
#if RETRO_PLATFORM == RETRO_UWP
    if (!usingCWD)
        sprintf(buffer, "%s/%sUData.bin", getResourcesPath(), savePath);
    else
        sprintf(buffer, "%s%sUData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_OSX
    sprintf(buffer, "%s/%sUData.bin", gamePath, savePath);
#elif RETRO_PLATFORM == RETRO_iOS
    sprintf(buffer, "%s/%sUData.bin", getDocumentsPath(), savePath);
#else
    sprintf(buffer, "%s%sUData.bin", gamePath, savePath);
#endif
#endif

    FileIO *userFile = fOpen(buffer, "wb");
    if (!userFile)
        return;

    for (int a = 0; a < ACHIEVEMENT_COUNT; ++a) fWrite(&achievements[a].status, 4, 1, userFile);
    for (int l = 0; l < LEADERBOARD_COUNT; ++l) fWrite(&leaderboards[l].score, 4, 1, userFile);

    fWrite(&totalPlaytimeMs, sizeof(totalPlaytimeMs), 1, userFile);

    fClose(userFile);

    if (Engine.onlineActive) {
        // Load from online
    }
}
#endif

void AwardAchievement(int id, int status)
{
    if (id < 0 || id >= ACHIEVEMENT_COUNT)
        return;

    if (status == 100 && status != achievements[id].status)
        PrintLog("Achieved achievement: %s (%d)!", achievements[id].name, status);

    achievements[id].status = status;

    if (Engine.onlineActive) {
        // Set Achievement online
    }
#if !RETRO_USE_ORIGINAL_CODE
    WriteUserdata();
#endif
}

void SetAchievement(int *achievementID, int *status)
{
    if (!Engine.trialMode && !debugMode) {
        AwardAchievement(*achievementID, *status);
    }
}
#if RETRO_USE_MOD_LOADER
void AddGameAchievement(int *unused, const char *name) { StrCopy(achievements[achievementCount++].name, name); }
void SetAchievementDescription(uint *id, const char *desc)
{
    if (*id >= achievementCount)
        return;

    StrCopy(achievements[*id].desc, desc);
}
void ClearAchievements() { achievementCount = 0; }
void GetAchievementCount() { scriptEng.checkResult = achievementCount; }
void GetAchievementName(uint *id, int *textMenu)
{
    if (*id >= achievementCount)
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = false;
    AddTextMenuEntry(menu, achievements[*id].name);
}
void GetAchievementDescription(uint *id, int *textMenu)
{
    if (*id >= achievementCount)
        return;

    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = false;
    AddTextMenuEntry(menu, achievements[*id].desc);
}
void GetAchievement(uint *id, void *unused)
{
    if (*id >= achievementCount)
        return;
    scriptEng.checkResult = achievements[*id].status;
}
#endif

void GetUsername(int *textMenu)
{
    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = false;
    
    // Convert username to a string
    ushort usernameWide[0x100];
    int pos = 0;
    for (int i = 0; username[i] && pos < 0xFF; i++, pos++) {
        usernameWide[pos] = (ushort)username[i];
    }
    usernameWide[pos] = 0;
    
    AddTextMenuEntryW(menu, usernameWide);
}

// Literally just GetUsername but it stores your steam name and even sets it to that, your welcome lmao
void GetSteamUsername(int *textMenu)
{
#if RETRO_USE_STEAMWORKS
    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = false;

    PrintLog("Getting Steam Username...");

    char steamName[0x100];

    if (API_Steam_GetDisplayName(steamName, sizeof(steamName))) {
        SetUsername(steamName);
        PrintLog("Steam username found! Now known as %s", steamName);
    }
    else {
        StrCopy(steamName, username);
    }

    ushort steamNameWide[0x100];
    int pos = 0;
    for (int i = 0; steamName[i] && pos < 0xFF; i++, pos++) {
        steamNameWide[pos] = (ushort)steamName[i];
    }
    steamNameWide[pos] = 0;
    
    AddTextMenuEntryW(menu, steamNameWide);
#else
    PrintLog("Steam isn't enabled!");
#endif
}

void SetUsername(const char *newUsername)
{
    if (newUsername && newUsername[0] != 0) {
        StrCopy(username, newUsername);
        WriteSettings();
    }
}

void ShowAchievementsScreen()
{
#if !RETRO_USE_ORIGINAL_CODE
    CREATE_ENTITY(AchievementsMenu);
#endif
}

int SetLeaderboard(int *leaderboardID, int *score)
{
    if (!Engine.trialMode && !debugMode) {
        // 0  = GHZ1/EHZ1
        // 1  = GHZ2/EHZ1
        // 2  = GHZ3/CPZ1
        // 3  = MZ1/CPZ1
        // 4  = MZ2/ARZ1
        // 5  = MZ3/ARZ1
        // 6  = SYZ1/CNZ1
        // 7  = SYZ2/CNZ1
        // 8  = SYZ3/HTZ1
        // 9  = LZ1/HTZ1
        // 10 = LZ2/MCZ1
        // 11 = LZ3/MCZ1
        // 12 = SLZ1/OOZ1
        // 13 = SLZ2/OOZ1
        // 14 = SLZ3/MPZ1
        // 15 = SBZ1/MPZ2
        // 15 = SBZ2/MPZ3
        // 16 = SBZ3/SCZ
        // 17 = ???/WFZ
        // 18 = ???/DEZ
        // 19 = TotalScore (S1)/???
        // 20 = ???
        // 21 = HPZ
        // 22 = TotalScore (S2)
#if !RETRO_USE_ORIGINAL_CODE
        if (*score < leaderboards[*leaderboardID].score) {
            PrintLog("Set leaderboard (%d) value to %d", *leaderboardID, score);
            leaderboards[*leaderboardID].score = *score;
            WriteUserdata();
        }
        else {
            PrintLog("Attempted to set leaderboard (%d) value to %d... but score was already %d!", *leaderboardID, *score,
                     leaderboards[*leaderboardID].score);
        }
#endif
        return 1;
    }
    return 0;
}
void ShowLeaderboardsScreen()
{
    /*TODO*/
    PrintLog("we're showing the leaderboards screen");
}

bool disableFocusPause_Store = false;
void Connect2PVS(int *gameLength, int *itemMode)
{
    PrintLog("Attempting to connect to 2P game (%d) (%d)", *gameLength, *itemMode);

    multiplayerDataIN.type = 0;
    matchValueData[0]      = 0;
    matchValueData[1]      = 0;
    matchValueReadPos      = 0;
    matchValueWritePos     = 0;
#if RETRO_USE_NETWORKING
    Engine.gameMode = ENGINE_CONNECT2PVS;
#endif
    // PauseSound();
    // actual connection code
    vsGameLength = *gameLength;
    vsItemMode   = *itemMode;
    if (Engine.onlineActive) {
#if RETRO_USE_NETWORKING
        disableFocusPause_Store = disableFocusPause;
        disableFocusPause       = 3;
        RunNetwork();
#endif
    }
}
void Disconnect2PVS()
{
    PrintLog("Attempting to disconnect from 2P game");

    if (Engine.onlineActive) {
#if RETRO_USE_NETWORKING
        disableFocusPause = disableFocusPause_Store;
        // Engine.devMenu    = vsPlayerID;
        vsPlaying = false;
        DisconnectNetwork();
        InitNetwork();
#endif
    }
}
void SendEntity(int *entityID, int *verify)
{
    if (!sendCounter) {
        multiplayerDataOUT.type = 1;
        memcpy(multiplayerDataOUT.data, &objectEntityList[*entityID], sizeof(Entity));
        if (Engine.onlineActive) {
#if RETRO_USE_NETWORKING
            SendData(*verify);
#endif
        }
    }
    sendCounter = (sendCounter + 1) % 2;
}
void SendValue(int *value, int *verify)
{
    // PrintLog("Attempting to send value (%d) (%d)", *dataSlot, *value);

    multiplayerDataOUT.type    = 0;
    multiplayerDataOUT.data[0] = *value;
    if (Engine.onlineActive) {
#if RETRO_USE_NETWORKING
        SendData(*verify);
#endif
    }
}
bool receiveReady = false;
void ReceiveEntity(int *entityID, int *incrementPos)
{
    // PrintLog("Attempting to receive entity (%d) (%d)", *clearOnReceive, *entityID);

    if (Engine.onlineActive && receiveReady) {
        // receiveReady = false;
        if (*incrementPos == 1) {
            if (multiplayerDataIN.type == 1) {
                memcpy(&objectEntityList[*entityID], multiplayerDataIN.data, sizeof(Entity));
            }
            multiplayerDataIN.type = 0;
        }
        else {
            memcpy(&objectEntityList[*entityID], multiplayerDataIN.data, sizeof(Entity));
        }
    }
}
void ReceiveValue(int *value, int *incrementPos)
{
    // PrintLog("Attempting to receive value (%d) (%d)", *incrementPos, *value);

    if (Engine.onlineActive && receiveReady) {
        // receiveReady = false;
        if (*incrementPos == 1) {
            if (matchValueReadPos != matchValueWritePos) {
                *value = matchValueData[matchValueReadPos];
                matchValueReadPos++;
            }
        }
        else {
            *value = matchValueData[matchValueReadPos];
        }
    }
}
void TransmitGlobal(int *globalValue, const char *globalName)
{
    PrintLog("Attempting to transmit global (%s) (%d)", globalName, *globalValue);

    multiplayerDataOUT.type    = 2;
    multiplayerDataOUT.data[0] = GetGlobalVariableID(globalName);
    multiplayerDataOUT.data[1] = *globalValue;
    if (Engine.onlineActive) {
#if RETRO_USE_NETWORKING
        SendData();
#endif
    }
}

void Receive2PVSData(MultiplayerData *data)
{
    receiveReady = true;
    switch (data->type) {
        case 0: matchValueData[matchValueWritePos++] = data->data[0]; break;
        case 1:
            multiplayerDataIN.type = 1;
            memcpy(multiplayerDataIN.data, data->data, sizeof(Entity));
            break;
        case 2: globalVariables[data->data[0]] = data->data[1]; break;
    }
}

void Receive2PVSMatchCode(int code)
{
    receiveReady = true;
    code &= 0x00000FF0;
    code |= 0x00001000 * vsPlayerID;
    matchValueData[matchValueWritePos++] = code;
    ResumeSound();
    vsPlayerID = Engine.devMenu;
    // Engine.devMenu  = false;
    Engine.gameMode = ENGINE_MAINGAME;
    vsPlaying       = true;
    ClearNativeObjects();
    CREATE_ENTITY(RetroGameLoop); // hack
    if (Engine.gameDeviceType == RETRO_MOBILE)
        CREATE_ENTITY(VirtualDPad);
#if RETRO_USE_NETWORKING
    CREATE_ENTITY(MultiplayerHandler);
#endif
}

void ShowPromoPopup(int *id, const char *popupName) { PrintLog("Attempting to show promo popup: \"%s\" (%d)", popupName, id ? *id : 0); }
void ShowSegaIDPopup()
{
    // nothing here, its just all to a java method of the same name
}
void ShowOnlineSignIn()
{
    // nothing here, its just all to a java method of the same name
}
void ShowWebsite(int websiteID)
{
    switch (websiteID) {
        default: PrintLog("Showing unknown website: (%d)", websiteID); break;
        case 0: PrintLog("Showing website: \"%s\" (%d)", "http://www.sega.com/mprivacy", websiteID); break;
        case 1: PrintLog("Showing website: \"%s\" (%d)", "http://www.sega.com/legal", websiteID); break;
    }
}

#if RETRO_REV03
enum NotifyCallbackIDs {
    NOTIFY_DEATH_EVENT         = 128,
    NOTIFY_TOUCH_SIGNPOST      = 129,
    NOTIFY_HUD_ENABLE          = 130,
    NOTIFY_ADD_COIN            = 131,
    NOTIFY_KILL_ENEMY          = 132,
    NOTIFY_SAVESLOT_SELECT     = 133,
    NOTIFY_FUTURE_PAST         = 134,
    NOTIFY_GOTO_FUTURE_PAST    = 135,
    NOTIFY_BOSS_END            = 136,
    NOTIFY_SPECIAL_END         = 137,
    NOTIFY_DEBUGPRINT          = 138,
    NOTIFY_KILL_BOSS           = 139,
    NOTIFY_TOUCH_EMERALD       = 140,
    NOTIFY_STATS_ENEMY         = 141,
    NOTIFY_STATS_CHARA_ACTION  = 142,
    NOTIFY_STATS_RING          = 143,
    NOTIFY_STATS_MOVIE         = 144,
    NOTIFY_STATS_PARAM_1       = 145,
    NOTIFY_STATS_PARAM_2       = 146,
    NOTIFY_CHARACTER_SELECT    = 147,
    NOTIFY_SPECIAL_RETRY       = 148,
    NOTIFY_TOUCH_CHECKPOINT    = 149,
    NOTIFY_ACT_FINISH          = 150,
    NOTIFY_1P_VS_SELECT        = 151,
    NOTIFY_CONTROLLER_SUPPORT  = 152,
    NOTIFY_STAGE_RETRY         = 153,
    NOTIFY_SOUND_TRACK         = 154,
    NOTIFY_GOOD_ENDING         = 155,
    NOTIFY_BACK_TO_MAINMENU    = 156,
    NOTIFY_LEVEL_SELECT_MENU   = 157,
    NOTIFY_PLAYER_SET          = 158,
    NOTIFY_EXTRAS_MODE         = 159,
    NOTIFY_SPIN_DASH_TYPE      = 160,
    NOTIFY_TIME_OVER           = 161,
    NOTIFY_TIMEATTACK_MODE     = 162,
    NOTIFY_STATS_BREAK_OBJECT  = 163,
    NOTIFY_STATS_SAVE_FUTURE   = 164,
    NOTIFY_STATS_CHARA_ACTION2 = 165,
};

void NotifyCallback(int *callback, int *param1, int *param2, int *param3)
{
    if (!callback || !param1)
        return;

    switch (*callback) {
        default: PrintLog("NOTIFY: Unknown Callback -> %d", *param1); break;
        case NOTIFY_DEATH_EVENT: PrintLog("NOTIFY: DeathEvent() -> %d", *param1); break;
        case NOTIFY_TOUCH_SIGNPOST: PrintLog("NOTIFY: TouchSignPost() -> %d", *param1); break;
        case NOTIFY_HUD_ENABLE: PrintLog("NOTIFY: HUDEnable() -> %d", *param1); break;
        case NOTIFY_ADD_COIN:
            PrintLog("NOTIFY: AddCoin() -> %d", *param1);
            SetGlobalVariableByName("game.coinCount", GetGlobalVariableByName("game.coinCount") + *param1);
            break;
        case NOTIFY_KILL_ENEMY: PrintLog("NOTIFY: KillEnemy() -> %d", *param1); break;
        case NOTIFY_SAVESLOT_SELECT: PrintLog("NOTIFY: SaveSlotSelect() -> %d", *param1); break;
        case NOTIFY_FUTURE_PAST: PrintLog("NOTIFY: FuturePast() -> %d", *param1); break;
        case NOTIFY_GOTO_FUTURE_PAST: PrintLog("NOTIFY: GotoFuturePast() -> %d", *param1); break;
        case NOTIFY_BOSS_END: PrintLog("NOTIFY: BossEnd() -> %d", *param1); break;
        case NOTIFY_SPECIAL_END: PrintLog("NOTIFY: SpecialEnd() -> %d", *param1); break;
        case NOTIFY_DEBUGPRINT:
            // Although there are instances of this being called from both CallNativeFunction2 and CallNativeFunction4 in Origins' scripts, there's no way we can tell which one was used here to handle possible errors
            // Due to this, we'll only print param1 regardless of the opcode used
            PrintLog("NOTIFY: DebugPrint() -> %d", *param1);
            break;
        case NOTIFY_KILL_BOSS: PrintLog("NOTIFY: KillBoss() -> %d", *param1); break;
        case NOTIFY_TOUCH_EMERALD: PrintLog("NOTIFY: TouchEmerald() -> %d", *param1); break;
        case NOTIFY_STATS_ENEMY: PrintLog("NOTIFY: StatsEnemy() -> %d, %d, %d", *param1, *param2, *param3); break;
        case NOTIFY_STATS_CHARA_ACTION: PrintLog("NOTIFY: StatsCharaAction() -> %d, %d, %d", *param1, *param2, *param3); break;
        case NOTIFY_STATS_RING: PrintLog("NOTIFY: StatsRing() -> %d", *param1); break;
        case NOTIFY_STATS_MOVIE:
            PrintLog("NOTIFY: StatsMovie() -> %d", *param1);
            ClearGraphicsData();
            ClearAnimationData();
            activeStageList   = 0;
            stageMode         = STAGEMODE_LOAD;
            Engine.gameMode   = ENGINE_MAINGAME;
            stageListPosition = 0;
            break;
        case NOTIFY_STATS_PARAM_1: PrintLog("NOTIFY: StatsParam1() -> %d, %d, %d", *param1, *param2, *param3); break;
        case NOTIFY_STATS_PARAM_2: PrintLog("NOTIFY: StatsParam2() -> %d", *param1); break;
        case NOTIFY_CHARACTER_SELECT:
            PrintLog("NOTIFY: CharacterSelect() -> %d", *param1);
            SetGlobalVariableByName("game.callbackResult", 1);
            SetGlobalVariableByName("game.continueFlag", 0);
            break;
        case NOTIFY_SPECIAL_RETRY:
            PrintLog("NOTIFY: SpecialRetry() -> %d, %d, %d", *param1, *param2, *param3);
            SetGlobalVariableByName("game.callbackResult", 1);
            break;
        case NOTIFY_TOUCH_CHECKPOINT: PrintLog("NOTIFY: TouchCheckpoint() -> %d", *param1); break;
        case NOTIFY_ACT_FINISH: PrintLog("NOTIFY: ActFinish() -> %d", *param1); break;
        case NOTIFY_1P_VS_SELECT: PrintLog("NOTIFY: 1PVSSelect() -> %d", *param1); break;
        case NOTIFY_CONTROLLER_SUPPORT:
            PrintLog("NOTIFY: ControllerSupport() -> %d", *param1);
            SetGlobalVariableByName("game.callbackResult", 1);
            break;
        case NOTIFY_STAGE_RETRY: PrintLog("NOTIFY: StageRetry() -> %d", *param1); break;
        case NOTIFY_SOUND_TRACK: PrintLog("NOTIFY: SoundTrack() -> %d", *param1); break;
        case NOTIFY_GOOD_ENDING: PrintLog("NOTIFY: GoodEnding() -> %d", *param1); break;
        case NOTIFY_BACK_TO_MAINMENU: PrintLog("NOTIFY: BackToMainMenu() -> %d", *param1); break;
        case NOTIFY_LEVEL_SELECT_MENU: PrintLog("NOTIFY: LevelSelectMenu() -> %d", *param1); break;
        case NOTIFY_PLAYER_SET: PrintLog("NOTIFY: PlayerSet() -> %d", *param1); break;
        case NOTIFY_EXTRAS_MODE: PrintLog("NOTIFY: ExtrasMode() -> %d", *param1); break;
        case NOTIFY_SPIN_DASH_TYPE: PrintLog("NOTIFY: SpindashType() -> %d", *param1); break;
        case NOTIFY_TIME_OVER: PrintLog("NOTIFY: TimeOver() -> %d", *param1); break;
        case NOTIFY_TIMEATTACK_MODE: PrintLog("NOTIFY: TimeAttackMode() -> %d", *param1); break;
        case NOTIFY_STATS_BREAK_OBJECT: PrintLog("NOTIFY: StatsBreakObject() -> %d, %d", *param1, *param2); break;
        case NOTIFY_STATS_SAVE_FUTURE: PrintLog("NOTIFY: StatsSaveFuture() -> %d", *param1); break;
        case NOTIFY_STATS_CHARA_ACTION2: PrintLog("NOTIFY: StatsCharaAction2() -> %d, %d, %d", *param1, *param2, *param3); break;
    }
}
#endif

void ExitGame() 
{
    WriteUserdata();
    SetControllerLEDColour(0, 0, 0, 255);
    SetControllerLEDColour(1, 255, 0, 0);
    Engine.running = false; 
}

void FileExists(int *unused, const char *filePath)
{
    FileInfo info;
    scriptEng.checkResult = false;
    if (LoadFile(filePath, &info)) {
        scriptEng.checkResult = true;
        CloseFile();
    }
}

void GetScreenWidth() { scriptEng.checkResult = SCREEN_XSIZE_CONFIG; }
void GetWindowScale() { scriptEng.checkResult = Engine.windowScale; }
void GetWindowScaleMode() { scriptEng.checkResult = Engine.scalingMode; }
void GetWindowFullScreen() { scriptEng.checkResult = Engine.isFullScreen; }
void GetWindowBorderless() { scriptEng.checkResult = Engine.borderless; }
void GetWindowVSync() { scriptEng.checkResult = Engine.vsync; }
void GetFrameRate() { scriptEng.checkResult = Engine.refreshRate; }
void GetWindowOpacity() 
{ 
#if RETRO_USING_SDL2
    float opacityValue = 0;
    if (SDL_GetWindowOpacity(Engine.window, &opacityValue) == 0)
        scriptEng.checkResult = (int)(opacityValue * 255.0f);
    else
        scriptEng.checkResult = 255;
#else
    PrintLog("Can't get the window opacity, you need SDL2!");
#endif
}

void GetWindowTitle(int *textMenu, int *highlight, int *unused1, int *unused2)
{
#if RETRO_USING_SDL2
    TextMenu *menu                       = &gameMenu[*textMenu];
    menu->entryHighlight[menu->rowCount] = *highlight;
    AddTextMenuEntry(menu, SDL_GetWindowTitle(Engine.window));
#endif
}

bool changedScreenWidth = false;
void SetScreenWidth(int *width, int *unused)
{
    if (!width)
        return;

    SCREEN_XSIZE_CONFIG = *width;
    changedScreenWidth  = SCREEN_XSIZE_CONFIG != SCREEN_XSIZE;
}

void SetWindowScale(int *scale, int *unused)
{
    if (!scale)
        return;

    Engine.windowScale = *scale;
}

void SetWindowScaleMode(int *mode, int *unused)
{
    if (!mode)
        return;

    Engine.scalingMode = *mode;
}

void SetWindowFullScreen(int *fullscreen, int *unused)
{
    if (!fullscreen)
        return;

    Engine.isFullScreen    = *fullscreen;
    Engine.startFullScreen = *fullscreen;
}

void SetWindowBorderless(int *borderless, int *unused)
{
    if (!borderless)
        return;

    Engine.borderless = *borderless;
}

void SetWindowVSync(int *enabled, int *unused)
{
    if (!enabled)
        return;

    Engine.vsync = *enabled;
}

void SetWindowOpacity(int *opacity, int *unused)
{
    if (!opacity)
        return;

    float opacityValue = (float)*opacity;

#if RETRO_USING_SDL2
    if (Engine.window) {
        if (opacityValue <= 0.0f) {
            opacityValue /= 0.0f;
        }
        else {
            opacityValue /= 255.0f;
        }
        SDL_SetWindowOpacity(Engine.window, opacityValue);
    }
#else
    opacityValue = 255.0f;
    PrintLog("Can't set the window opacity, you need SDL2!");
#endif
}

void SetWindowShake(int *intensity, int *duration, int *unused)
{
    if (!intensity || !duration)
        return;

    if (*intensity < 0)
        *intensity = 0;
    
    if (*intensity > 4)
        *intensity = 4;

    Engine.windowShakeStrength  = *intensity;
    Engine.windowShakeTimer     = *duration;
}

void SetWindowTitle(int *unused, const char *title)
{
#if RETRO_USING_SDL2
    if (Engine.window && title)
        SDL_SetWindowTitle(Engine.window, title);
#endif
}

void SetFrameRate(int *enabled, int *unused)
{
    if (!enabled)
        return;

    Engine.refreshRate = *enabled;
    if (Engine.refreshRate > 60)
        Engine.refreshRate = 60;
}

void ApplyWindowChanges()
{
#if RETRO_PLATFORM != RETRO_SWITCH
#if RETRO_USING_OPENGL
    for (int i = 0; i < TEXTURE_COUNT; ++i) {
        glDeleteTextures(1, &textureList[i].id);
    }
#endif

    for (int i = 0; i < MESH_COUNT; ++i) {
        MeshInfo *mesh = &meshList[i];
        if (StrLength(mesh->fileName)) {
            if (mesh->frameCount > 1)
                free(mesh->frames);
            if (mesh->indexCount)
                free(mesh->indices);
            if (mesh->vertexCount)
                free(mesh->vertices);

            mesh->frameCount  = 0;
            mesh->indexCount  = 0;
            mesh->vertexCount = 0;
        }
    }

    if (changedScreenWidth)
        SCREEN_XSIZE = SCREEN_XSIZE_CONFIG;
    changedScreenWidth = false;

    ReleaseRenderDevice(true);
    InitRenderDevice();

    for (int i = 1; i < TEXTURE_COUNT; ++i) {
        if (StrLength(textureList[i].fileName)) {
            char fileName[64];
            StrCopy(fileName, textureList[i].fileName);
            textureList[i].fileName[0] = 0;

            LoadTexture(fileName, textureList[i].format);
        }
    }

    for (int i = 0; i < MESH_COUNT; ++i) {
        if (StrLength(meshList[i].fileName)) {
            char fileName[64];
            StrCopy(fileName, meshList[i].fileName);
            meshList[i].fileName[0] = 0;

            LoadMesh(fileName, meshList[i].textureID);
        }
    }
#endif // RETRO_SWITCH
}

void MinimizeEngineWindow()
{
#if RETRO_USING_SDL2
    SDL_MinimizeWindow(Engine.window);
#endif
}

#if RETRO_CHECKUPDATE
static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, MemoryStruct *userp) {
    size_t realsize = size * nmemb;
    userp->memory = (char *)realloc(userp->memory, userp->size + realsize + 1);
    if (userp->memory == NULL) {
        // Out of memory
        PrintLog("CHECKUPDATE ERROR: Not enough memory (realloc returned NULL)");
        scriptEng.checkResult = -3;
        return 0;
    }
    memcpy(&(userp->memory[userp->size]), contents, realsize);
    userp->size += realsize;
    userp->memory[userp->size] = 0; // Null-terminate the charray (char-array)
    return realsize;
}
#endif

int CheckUpdates(char website[]) {
#if !RETRO_CHECKUPDATE
	scriptEng.checkResult = -1;
	PrintLog("CHECKUPDATE ERROR: CheckUpdates is disabled");
#else
	CURL *curl;
	CURLcode res;

	MemoryStruct chunk;
	chunk.memory = (char *)malloc(1);  // Initial allocation
	chunk.size = 0;

	curl_global_init(CURL_GLOBAL_DEFAULT);
	curl = curl_easy_init();
	if (curl) {
		curl_easy_setopt(curl, CURLOPT_URL, website);

		// Set the write callback function
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);

		// Perform the request
		res = curl_easy_perform(curl);

		// errorr check :P
		if (res != CURLE_OK) {
			PrintLog("CHECKUPDATE ERROR: curl_easy_perform() failed: %s", curl_easy_strerror(res));
			scriptEng.checkResult = -4;
		} else {
			if (atoi(chunk.memory)) {
				scriptEng.checkResult = atoi(chunk.memory);
				PrintLog("Grabbed version from \"%s\": %s (%d)", website, chunk.memory, scriptEng.checkResult);
			} else {PrintLog("CHECKUPDATE ERROR: Version was negative");} // make sure the version isnt negative (we using those for the errors)
		}

		// Cleanup
		curl_easy_cleanup(curl);
		free(chunk.memory);
	} else { PrintLog("CHECKUPDATE ERROR: Failed to initialise cURL"); scriptEng.checkResult = -2;
	}

	curl_global_cleanup();
#endif
	return scriptEng.checkResult;
}

// Remapping stuff

// Keyboard
void GetKeyboardMapping(int *deviceID, int *input, int *storeScanCode, int *unused)
{
    int device = *deviceID;
    int button = *input;
    *storeScanCode = inputDevice[device][button].keyMappings;
}

void SetKeyboardMapping(int *deviceID, int *input, int *scanCode, int *unused)
{
    int device = *deviceID;
    int button = *input;
    inputDevice[device][button].keyMappings = *scanCode;

    SaveInputMapping();
}

void CheckKeyboardPress(int *deviceID, int *buttonID, int *unused1, int *unused2)
{   

}

// Controller
void GetControllerMapping(int *deviceID, int *input, int *storeButton, int *unused)
{
    int device = *deviceID;
    int button = *input;
    *storeButton = inputDevice[device][button].contMappings;
}

void SetControllerMapping(int *deviceID, int *input, int *controllerButton, int *unused)
{
    int device = *deviceID;
    int button = *input;
    inputDevice[device][button].contMappings = *controllerButton;

    SaveInputMapping();
}

void CheckControllerPress(int *deviceID, int *buttonID, int *unused1, int *unused2)
{   

}

// Save everything
void SaveInputMapping()
{
    WriteSettings();
}
