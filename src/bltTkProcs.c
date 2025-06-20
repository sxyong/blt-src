/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
#define BUILD_BLT_TK_PROCS 1
#include <bltInt.h>

extern BltTkIntProcs bltTkIntProcs;

/* !BEGIN!: Do not edit below this line. */

static BltTkStubHooks bltTkStubHooks = {
    &bltTkIntProcs
};

BltTkProcs bltTkProcs = {
    TCL_STUB_MAGIC,
    &bltTkStubHooks,
    NULL, /* 0 */
    Blt_ApplyPictureToPicture, /* 1 */
    Blt_ApplyScalarToPicture, /* 2 */
    Blt_ApplyPictureToPictureWithMask, /* 3 */
    Blt_ApplyScalarToPictureWithMask, /* 4 */
    Blt_MaskPicture, /* 5 */
    Blt_BlankPicture, /* 6 */
    Blt_BlankArea, /* 7 */
    Blt_BlurPicture, /* 8 */
    Blt_ResizePicture, /* 9 */
    Blt_AdjustPictureSize, /* 10 */
    Blt_ClonePicture, /* 11 */
    Blt_ConvolvePicture, /* 12 */
    Blt_CreatePicture, /* 13 */
    Blt_DitherPicture, /* 14 */
    Blt_FlipPicture, /* 15 */
    Blt_FreePicture, /* 16 */
    Blt_GreyscalePicture, /* 17 */
    Blt_QuantizePicture, /* 18 */
    Blt_ResamplePicture, /* 19 */
    Blt_ResamplePicture2, /* 20 */
    Blt_ScalePicture, /* 21 */
    Blt_ScalePictureArea, /* 22 */
    Blt_ReflectPicture, /* 23 */
    Blt_RotatePictureByShear, /* 24 */
    Blt_RotatePicture, /* 25 */
    Blt_ProjectPicture, /* 26 */
    Blt_TilePicture, /* 27 */
    Blt_PictureToPsData, /* 28 */
    Blt_SelectPixels, /* 29 */
    Blt_GetPicture, /* 30 */
    Blt_GetPictureFromObj, /* 31 */
    Blt_GetResampleFilterFromObj, /* 32 */
    Blt_NameOfResampleFilter, /* 33 */
    Blt_PremultiplyColor, /* 34 */
    Blt_UnmultiplyColor, /* 35 */
    Blt_PremultiplyColors, /* 36 */
    Blt_UnmultiplyColors, /* 37 */
    Blt_MultiplyPixels, /* 38 */
    Blt_GetAreaFromObjv, /* 39 */
    Blt_AdjustAreaToPicture, /* 40 */
    Blt_GetPixelFromObj, /* 41 */
    Blt_GetPixel, /* 42 */
    Blt_GetShadows, /* 43 */
    Blt_NameOfPixel, /* 44 */
    Blt_NotifyImageChanged, /* 45 */
    Blt_QueryColors, /* 46 */
    Blt_ClassifyPicture, /* 47 */
    Blt_TentHorizontally, /* 48 */
    Blt_TentVertically, /* 49 */
    Blt_ZoomHorizontally, /* 50 */
    Blt_ZoomVertically, /* 51 */
    Blt_CompositeArea, /* 52 */
    Blt_CompositePictures, /* 53 */
    Blt_ColorBlendPictures, /* 54 */
    Blt_FadePicture, /* 55 */
    Blt_CopyArea, /* 56 */
    Blt_CopyPictureBits, /* 57 */
    Blt_GammaCorrectPicture, /* 58 */
    Blt_SharpenPicture, /* 59 */
    Blt_ApplyColorToPicture, /* 60 */
    Blt_SizeOfPicture, /* 61 */
    Blt_PictureToDBuffer, /* 62 */
    Blt_ResetPicture, /* 63 */
    Blt_MapColors, /* 64 */
    Blt_GetColorLookupTable, /* 65 */
    Blt_FadePictureWithGradient, /* 66 */
    Blt_ReflectPicture2, /* 67 */
    Blt_SubtractColor, /* 68 */
    Blt_PhotoToPicture, /* 69 */
    Blt_PhotoAreaToPicture, /* 70 */
    Blt_DrawableToPicture, /* 71 */
    Blt_WindowToPicture, /* 72 */
    Blt_PictureToPhoto, /* 73 */
    Blt_SnapPhoto, /* 74 */
    Blt_SnapPicture, /* 75 */
    Blt_XColorToPixel, /* 76 */
    Blt_PixelToXColor, /* 77 */
    Blt_IsPicture, /* 78 */
    Blt_GetPicturesFromPictureImage, /* 79 */
    Blt_GetPictureFromTkImage, /* 80 */
    Blt_GetPictureFromPicture, /* 81 */
    Blt_GetPictureFromPhoto, /* 82 */
    Blt_GetPictureFromBitmap, /* 83 */
    Blt_CanvasToPicture, /* 84 */
    Blt_GraphToPicture, /* 85 */
    Blt_BitmapToPicture, /* 86 */
    Blt_ChangeBitmapColors, /* 87 */
    Blt_ChangeBitmapColors2, /* 88 */
    Blt_PictureRegisterProc, /* 89 */
    Blt_Shadow_Set, /* 90 */
    Blt_EmbossPicture, /* 91 */
    Blt_FadeColor, /* 92 */
    Blt_Dissolve2, /* 93 */
    Blt_CrossFadePictures, /* 94 */
    Blt_FadeFromColor, /* 95 */
    Blt_FadeToColor, /* 96 */
    Blt_WipePictures, /* 97 */
    Blt_PictureFlags, /* 98 */
    Blt_PictureRegisterFormat, /* 99 */
    Blt_GetNthPicture, /* 100 */
    Blt_SetPictureInfo, /* 101 */
    Blt_UnsetPictureInfo, /* 102 */
    Blt_FindPictureFormat, /* 103 */
    Blt_PictureToFormat, /* 104 */
};

/* !END!: Do not edit above this line. */
