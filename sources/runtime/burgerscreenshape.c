// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
// LINK: after burgertextbuf; data EVNOVA 0x0057ca90
/* BurgerLib SSScreenShape */

#include "burgertypes.h"
#include "burger.h"
#include "burgergl.h"
#include "burgerfp.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kTwoStateRenders          0x20808 /* D3DINSTRUCTION: D3DOP_STATERENDER (8), eight bytes a state, two states */
#define kTwoStateBytes            (sizeof(Word32) + 2 * 8)
#define D3DRENDERSTATE_TEXTUREMAG 17
#define D3DRENDERSTATE_TEXTUREMIN 18
#define D3DFILTER_NEAREST         1
#define D3DFILTER_LINEAR          2

Word ScreenAPI;
Word ScreenTranslucencyMode;
FilteringMode_e ScreenFilteringMode;
Word ScreenShadingMode;
Word ScreenDepthTestMode;
Word ScreenDepthWriteMode;
Word ScreenPerspectiveMode;
Word ScreenWireFrameMode;
Word ScreenBlendMode;
Word ScreenUsing2DCoords;
Word32 ScreenCurrentTexture;
void *ScreenInit;
void *ScreenSolidRect;

#ifdef __cplusplus
extern "C++" {
#endif
static Word ScreenShapeBytesPerPixel;
static Word8 *ScreenITable;
#ifdef __cplusplus
}
#endif

Word8 *Direct3DExecInstPtr;

#define FloatReciprocal(x) ((x) < FLOATRECIPTABLESIZE ? FloatRecipTable[x] : 1.0f / (x))

void ScreenForceFilteringMode(FilteringMode_e NewMode)
{
    Word32 *Ptr;

    ScreenFilteringMode = NewMode;
    switch (ScreenAPI) {
    case VIDEOAPIDIRECT3D:
        Direct3DCheckExecBuffer(kTwoStateBytes, 0);
        Ptr = (Word32 *)Direct3DExecInstPtr;
        *Ptr++ = kTwoStateRenders;
        switch (NewMode) {
        case FILTERINGMODE_OFF:
            Ptr[0] = D3DRENDERSTATE_TEXTUREMAG;
            Ptr[1] = D3DFILTER_NEAREST;
            Ptr[2] = D3DRENDERSTATE_TEXTUREMIN;
            Ptr[3] = D3DFILTER_NEAREST;
            Ptr += 4;
            break;
        case FILTERINGMODE_BILINEAR:
            Ptr[0] = D3DRENDERSTATE_TEXTUREMAG;
            Ptr[1] = D3DFILTER_LINEAR;
            Ptr[2] = D3DRENDERSTATE_TEXTUREMIN;
            Ptr[3] = D3DFILTER_LINEAR;
            Ptr += 4;
            break;
        }
        Direct3DExecInstPtr = (Word8 *)Ptr;
        /* BUG: falls into the OpenGL arm */
    case VIDEOAPIOPENGL:
        switch (NewMode) {
        case FILTERINGMODE_OFF:
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            break;
        case FILTERINGMODE_BILINEAR:
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            break;
        }
    }
}

void ScreenForceUse2DCoords(Word use2d)
{
    switch (ScreenAPI) {
    case VIDEOAPIOPENGL:
        if (use2d) {
            if (!ScreenUsing2DCoords) {
                glMatrixMode(GL_PROJECTION);
                glPushMatrix();
                glLoadIdentity();
                glOrtho(0.0, ScreenWidth, ScreenHeight, 0.0, -1.0, 1.0);
                glMatrixMode(GL_MODELVIEW);
                glPushMatrix();
                glLoadIdentity();
            }
        } else {
            if (ScreenUsing2DCoords) {
                glMatrixMode(GL_PROJECTION);
                glPopMatrix();
                glMatrixMode(GL_MODELVIEW);
                glPopMatrix();
            }
        }
    }
    ScreenUsing2DCoords = use2d;
}

void ScreenShapeDrawScaledSubRect(ScreenShape_t *Input, const LBRect *DestRect, const LBRect *SrcRect)
{
    float UV[4];
    float XScale, YScale;
    void **Handle;
    char *SrcPtr;
    Word Bpp;
    Word Stride;
    Word Width;
    Word Height;
    Word Skip;

    if (ScreenShapeLoad(Input))
        return;
    switch (Input->Flags & SCREENSHAPEFLAGMODEMASK) {
    case SCREENSHAPEMODESOFTWARE:
        Handle = (void **)Input->Data1;
        LockVideoPage();
        Bpp = (VideoColorDepth + 7) >> 3;
        Stride = Input->Width * Bpp;
        SrcPtr = (char *)*Handle + Bpp * SrcRect->left + Stride * SrcRect->top;
        Width = SrcRect->right - SrcRect->left;
        Height = SrcRect->bottom - SrcRect->top;
        Skip = Stride - Width * Bpp;
        if (Input->Flags & SCREENSHAPEFLAGMASK) {
            if (VideoColorDepth == 8)
                DrawMShapeLowLevelScaledClipped(DestRect, Width, Height, Skip, SrcPtr);
            else
                DrawMShapeLowLevelScaledClipped16(DestRect, Width, Height, Skip, SrcPtr);
        } else {
            if (VideoColorDepth == 8)
                DrawShapeLowLevelScaledClipped(DestRect, Width, Height, Skip, SrcPtr);
            else
                DrawShapeLowLevelScaledClipped16(DestRect, Width, Height, Skip, SrcPtr);
        }
        if (Input->Flags & SCREENSHAPEFLAGPURGEABLE)
            SetHandlePurgeFlag(Handle, 1);
        break;
    case SCREENSHAPEMODEDIRECT3D:
        XScale = FloatReciprocal(Input->Width);
        YScale = FloatReciprocal(Input->Height);
        UV[0] = SrcRect->left * XScale;
        UV[2] = SrcRect->right * XScale;
        UV[1] = SrcRect->top * YScale;
        UV[3] = SrcRect->bottom * YScale;
        Direct3DTextureDraw2DSubRect((struct Direct3DTexture_t *)Input, DestRect->left, DestRect->top,
                                     DestRect->right - DestRect->left, DestRect->bottom - DestRect->top,
                                     UV);
        break;
    case SCREENSHAPEMODEOPENGL:
        XScale = FloatReciprocal(Input->Width);
        YScale = FloatReciprocal(Input->Height);
        UV[0] = SrcRect->left * XScale;
        UV[2] = SrcRect->right * XScale;
        UV[1] = SrcRect->top * YScale;
        UV[3] = SrcRect->bottom * YScale;
        OpenGLTextureDraw2DSubRect((Word)Input->Data1, DestRect->left, DestRect->top,
                                   DestRect->right - DestRect->left, DestRect->bottom - DestRect->top,
                                   UV);
        break;
    }
}

#ifdef __cplusplus
}
#endif

#if NOVA_VER <= 10006 /* a global no code reads */
void *ScreenPixel;
#endif
