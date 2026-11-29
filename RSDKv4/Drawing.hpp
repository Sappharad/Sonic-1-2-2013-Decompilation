#ifndef DRAWING_H
#define DRAWING_H

#if RETRO_VANILLA_LIKE
#define SURFACE_COUNT (24)
#define GFXDATA_SIZE  (0x2000 * 0x2000)
#else
#define SURFACE_COUNT (64)
#define GFXDATA_SIZE  (0x4000 * 0x4000)
#endif

#if RETRO_REV03
#define DRAWLAYER_COUNT (8)
#else
#define DRAWLAYER_COUNT (7)
#endif

#define TINTTABLE_COUNT (4)

//changing DrawFXFlags so they can be merged with binary
#define FX_FLIP (1)
#define FX_ROTATE (2)
#define FX_HSCALE (4)
#define FX_VSCALE (8)
#define FX_SCALE (13) //scale applies hscale, vscale AND flip (but only horizontally? TODO perhaps?
#define FX_ROTOZOOM (15)
#define FX_INK (16)
#define FX_ALL (31) //ignore tint - it's unused
#define FX_TINT (32)

enum FlipFlags { FLIP_NONE, FLIP_X, FLIP_Y, FLIP_XY };
enum InkFlags { INK_NONE, INK_BLEND, INK_ALPHA, INK_ADD, INK_SUB };
//3D drawing still uses these but I changed the names
//apparently they can't have numbers in em though. so it says D instead of 3D
//I've had a stressful day
enum DrawFXFlags { D_SCALE, D_ROTATE, D_ROTOZOOM, D_INK, D_TINT, D_FLIP };

struct DrawListEntry {
    int entityRefs[ENTITY_COUNT];
    int listSize;
};

struct GFXSurface {
    char fileName[0x40];
    int height;
    int width;
#if RETRO_SOFTWARE_RENDER
    int widthShift;
#endif
    int depth;
    int dataPosition;
};

struct DisplaySettings {
    int offsetX;
    int width;
    int height;
    int unknown1;
    int maxWidth;
    byte unknown2;
};

extern ushort blendLookupTable[0x20 * 0x100];
extern ushort subtractLookupTable[0x20 * 0x100];
extern ushort tintLookupTable[TINTTABLE_COUNT][0x10000];
extern int currentTintTable;

extern int SCREEN_XSIZE_CONFIG;
extern int SCREEN_XSIZE;
extern int SCREEN_CENTERX;

extern int SCREEN_XSIZE_F;
extern int SCREEN_CENTERX_F;

extern int SCREEN_YSIZE_F;
extern int SCREEN_CENTERY_F;

extern int touchWidth;
extern int touchHeight;
extern float touchWidthF;
extern float touchHeightF;

extern DrawListEntry drawListEntries[DRAWLAYER_COUNT];

extern int gfxDataPosition;
extern GFXSurface gfxSurface[SURFACE_COUNT];
extern byte graphicData[GFXDATA_SIZE];

extern DisplaySettings displaySettings;
extern bool convertTo32Bit;
extern bool mixFiltersOnJekyll;

#if RETRO_USING_OPENGL
extern GLint defaultFramebuffer;
extern GLuint framebufferHiRes;
extern GLuint renderbufferHiRes;
extern GLuint videoBuffer;
#endif

int InitRenderDevice();
void FlipScreen();
void FlipScreenVideo();
void RenderFromRetroBuffer();
void ReleaseRenderDevice(bool refresh = false);

void GenerateBlendLookupTable();
void GenerateTintTable(short alpha, short a2, byte colourMode, byte startIndex, byte paletteCount, byte tintID, int paletteID);

void ClearGraphicsData();
void ClearScreen(byte index);
void SetScreenDimensions(int width, int height);
void SetScreenSize(int width, int lineSize);

#if RETRO_SOFTWARE_RENDER
void CopyFrameOverlay2x();
#endif

void SetupViewport();
void SetFullScreen(bool fs);
void ApplyWindowShake();

// Layer Drawing
void FlipFrameBuffer(byte direction);
void DrawObjectList(int layer);
void DrawStageGFX();
#if !RETRO_USE_ORIGINAL_CODE
void DrawDebugOverlays();
#endif

// TileLayer Drawing
void DrawHLineScrollLayer(int layerID);
void DrawVLineScrollLayer(int layerID);
void Draw3DFloorLayer(int layerID);
void Draw3DSkyLayer(int layerID);

// Shape Drawing
void DrawRectangle(int XPos, int YPos, int width, int height, int R, int G, int B, int A);
void DrawRectangleInk(int XPos, int YPos, int width, int height, int R, int G, int B, int A, int ink);
void DrawClassicFadeOut(int XPos, int YPos, int width, int height, int R, int G, int B, int A);
void DrawClassicFadeIn(int XPos, int YPos, int width, int height, int R, int G, int B, int A);
void SetFadeHQ(int R, int G, int B, int A);
void DrawTintRectangle(int XPos, int YPos, int width, int height);
void DrawScaledTintMask(int direction, int XPos, int YPos, int pivotX, int pivotY, int scaleX, int scaleY, int width, int height, int sprX, int sprY,
                        int sheetID);

// Sprite Drawing
void DrawSprite(int XPos, int YPos, int width, int height, int sprX, int sprY, int sheetID);
#if RETRO_REV00
void DrawSpriteClipped(int XPos, int YPos, int width, int height, int sprX, int sprY, int sheetID, int clipY);
#endif
void DrawSpriteFlipped(int XPos, int YPos, int width, int height, int sprX, int sprY, int direction, int sheetID);
void DrawSpriteScaled(int direction, int XPos, int YPos, int pivotX, int pivotY, int scaleX, int scaleY, int width, int height, int sprX, int sprY,
                      int sheetID);
#if !RETRO_REV02
void DrawScaledChar(int direction, int XPos, int YPos, int pivotX, int pivotY, int scaleX, int scaleY, int width, int height, int sprX, int sprY,
                    int sheetID);
#endif
void DrawSpriteRotated(int direction, int XPos, int YPos, int pivotX, int pivotY, int sprX, int sprY, int width, int height, int rotation,
                       int sheetID);
void DrawSpriteRotozoom(int direction, int XPos, int YPos, int pivotX, int pivotY, int sprX, int sprY, int width, int height, int rotation, int scaleX, int scaleY,
                        int sheetID);
void DrawSpriteAllFX(int direction, int XPos, int YPos, int pivotX, int pivotY, int sprX, int sprY, int width, int height, int rotation, int scaleX, int scaleY,
                    int sheetID, int alpha, int ink, int flags);

void DrawBlendedSprite(int XPos, int YPos, int width, int height, int sprX, int sprY, int sheetID);
void DrawAlphaBlendedSprite(int XPos, int YPos, int width, int height, int sprX, int sprY, int alpha, int sheetID);
void DrawAdditiveBlendedSprite(int XPos, int YPos, int width, int height, int sprX, int sprY, int alpha, int sheetID);
void DrawSubtractiveBlendedSprite(int XPos, int YPos, int width, int height, int sprX, int sprY, int alpha, int sheetID);

//these two are now unused - objects with animations use DrawSpriteAllFX and values are checked there
void DrawAlphaBlendedSpriteRotated(int direction, int XPos, int YPos, int pivotX, int pivotY, int sprX, int sprY, int width, int height, int rotation, int alpha,
                       int sheetID);
void DrawAlphaBlendedSpriteFlipped(int XPos, int YPos, int width, int height, int sprX, int sprY, int direction, int alpha, int sheetID);
//end unused

void DrawObjectAnimation(void *objScr, void *ent, int XPos, int YPos);

void DrawFace(void *v, uint color);
void DrawFadedFace(void *v, uint color, uint fogColor, int alpha);
void DrawTexturedFace(void *v, byte sheetID);
void DrawTexturedFaceBlended(void *v, byte sheetID);

#if !RETRO_REV02
void DrawBitmapText(void *menu, int XPos, int YPos, int scale, int spacing, int rowStart, int rowCount);
#endif

void DrawTextMenu(void *menu, int XPos, int YPos);
void DrawTextMenuFX(void *menu, int XPos, int YPos, int direction, int scaleX, int scaleY, int rotation, int alpha, int effect);
void DrawTextMenuEntry(void *menu, int rowID, int XPos, int YPos, int textHighlight);
void DrawTextMenuEntryFX(void *menu, int rowID, int XPos, int YPos, int textHighlight, int direction, int scaleX, int scaleY, int rotation, int alpha, int effect);
void DrawStageTextEntry(void *menu, int rowID, int XPos, int YPos, int textHighlight);
void DrawStageTextEntryFX(void *menu, int rowID, int XPos, int YPos, int textHighlight, int direction, int scaleX, int scaleY, int rotation, int alpha, int effect);
void DrawBlendedTextMenuEntry(void *menu, int rowID, int XPos, int YPos, int textHighlight);

#endif // !DRAWING_H
