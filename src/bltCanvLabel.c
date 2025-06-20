/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltCanvLabel.c --
 *
 * This file implements a rotated label for canvas widgets.  It also
 * provides font scaling and truncation based on unrotated length.

 * Copyright 2017 George A. Howlett. All rights reserved.  
 *
 *   Redistribution and use in source and binary forms, with or without
 *   modification, are permitted provided that the following conditions are
 *   met:
 *
 *   1) Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *   2) Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the
 *      distribution.
 *   3) Neither the name of the authors nor the names of its contributors
 *      may be used to endorse or promote products derived from this
 *      software without specific prior written permission.
 *   4) Products derived from this software may not be called "BLT" nor may
 *      "BLT" appear in their names without specific prior written
 *      permission from the author.
 *
 *   THIS SOFTWARE IS PROVIDED ''AS IS'' AND ANY EXPRESS OR IMPLIED
 *   WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 *   MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 *   DISCLAIMED. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 *   LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 *   CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 *   SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 *   BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 *   WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 *   OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 *   IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

/*
 * To do:
 *
 * o PS gradients?
 * o -maxfontsize and -minfontsize to constrain font size changes.
 * o -scaletofit shrink/grow/both/none option to set initial font size.
 * o Update documentation.
 *  
 */

#define USE_OLD_CANVAS  1
#define DEBUG 0

#define BUILD_BLT_TK_PROCS 1
#include "bltInt.h"

#ifdef HAVE_CTYPE_H
  #include <ctype.h>
#endif /* HAVE_CTYPE_H */

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#include <X11/Xutil.h>

#include <bltAlloc.h>
#include "bltMath.h"
#include "bltChain.h"
#include "bltPaintBrush.h"
#include "bltPicture.h"
#include "bltPs.h"
#include "bltSvg.h"
#include "bltImage.h"
#include "bltPainter.h"

#define LABEL_THREAD_KEY "BLT Canvas Label Interface"

#define BOUND(x, lo, hi)         \
        (((x) > (hi)) ? (hi) : ((x) < (lo)) ? (lo) : (x))

#define LAYOUT_PENDING          (1<<0)
#define DISPLAY_TEXT            (1<<2)
#define ORTHOGONAL              (1<<3)
#define CLIP                    (1<<4)
#define GEOMETRY                (1<<15)

#define DEF_ACTIVE_DASHES               "0"
#define DEF_ACTIVE_DASH_OFFSET          "0"
#define DEF_ACTIVE_FILL_COLOR           (char *)NULL
#define DEF_ACTIVE_LINEWIDTH            "0"
#define DEF_ACTIVE_OUTLINE_COLOR        STD_ACTIVE_FOREGROUND
#define DEF_ANCHOR                      "center"
#define DEF_DISABLED_DASHES             "0"
#define DEF_DISABLED_DASH_OFFSET        "0"
#define DEF_DISABLED_FILL_COLOR         (char *)NULL
#define DEF_DISABLED_LINEWIDTH          "0"
#define DEF_DISABLED_OUTLINE_COLOR      STD_DISABLED_FOREGROUND
#define DEF_FONT                        STD_FONT_NORMAL
#define DEF_HEIGHT                      "0"
#define DEF_JUSTIFY                     "center"
#define DEF_MAXFONTSIZE                 "0"
#define DEF_MINFONTSIZE                 "1"
#define DEF_NORMAL_DASHES               "0"
#define DEF_NORMAL_DASH_OFFSET          "0"
#define DEF_NORMAL_FILL_COLOR           (char *)NULL
#define DEF_NORMAL_LINEWIDTH            "0"
#define DEF_NORMAL_OUTLINE_COLOR        STD_NORMAL_FOREGROUND
#define DEF_PADX                        "2"
#define DEF_PADY                        "2"
#define DEF_ROTATE                      "0"
#define DEF_SCALE_TO_FIT                "0"
#define DEF_STATE                       "normal"
#define DEF_TAGS                        (char *)NULL
#define DEF_TEXT                        (char *)NULL
#define DEF_TEXTANCHOR                  "center"
#define DEF_WIDTH                       "0"
#define DEF_XSCALE                      "1.0"
#define DEF_YSCALE                      "1.0"

typedef struct {
    Blt_HashTable fontTable;            /* Caches fonts for all labels. */
    Tcl_Interp *interp;
} InterpData;

typedef struct {
    Blt_Font font;
    int size;
} FontKey;

/* Key that uniquely describes the label's GC. */
typedef struct {
    Blt_Font font;
    int refCount;
    int size;
} CachedFont;


/* Key that uniquely describes the label's GC. */
typedef struct {
    Display *display;
    unsigned long pixel;
    int lineWidth;
    int dashes;
    int dashOffset;
} LabelGCKey;

typedef struct {
    int refCount;
    GC gc;
    Blt_HashEntry *hashPtr;
} LabelGC;

typedef  struct {
    int dashes;                         /* Dashes on/off pattern. If zero,
                                         * outline is drawn solid. */
    int dashOffset;                     /* Offset of dash pattern. This is
                                         * used to create the "marching
                                         * ants" effect. */
    int lineWidth;                      /* Line width of outline. If zero,
                                         * no outline is drawn. */
    XColor *outlineColor;               /* Outline and text color. */
    XColor *fillColor;                  /* Fill color. */
    Blt_PaintBrush brush;               /* Fill background color. */
    LabelGC *labelGC;                   /* Graphics context to draw text
                                         * and outline. */
}  StateAttributes;

/* Global table of label GCs, shared among all the label items. */
static Blt_HashTable gcTable;
static int initialized = 0;

/*
 * The structure below defines the record for each label item.
 */
typedef struct {
    Tk_Item header;                     /* Generic stuff that's the same for
                                         * all types.  MUST BE FIRST IN
                                         * STRUCTURE. */
    unsigned int flags;
    Display *display;
    Tcl_Interp *interp;
    Tk_Window tkwin;
    Tk_Canvas canvas;                   /* Canvas containing the label item. */


    int textWidth, textHeight;		/* Unrotated dimensions of item. */
    double width, height;               /* Unrotated dimensions of the item. 
                                         * Could be scaled. */

    /* User configurable fields */
    double reqWidth, reqHeight;         /* Requested dimension of label
                                         * item in canvas
                                         * coordinates. These are the
                                         * unrotated dimensions of the
                                         * item.  If non-zero, they
                                         * override the dimension computed
                                         * from the normal size of the
                                         * text. */
    Tk_Anchor anchor;                   /* Indicates how to anchor the the
                                         * label item according to its anchor
                                         * position */
    Point2d anchorPos;                  /* Anchor position of the label in
                                         * canvas (world) coordinates. This
                                         * and the anchor are used to
                                         * compute the position of the
                                         * upper-left corner of the
                                         * item.  */
    double angle;			/* Angle to rotate the label. */
    int justify;
    int textAnchor;                     /* Anchors the text within the
                                         * label background.  The default
                                         * is center. */
    Blt_Pad xPad, yPad;                 /* Horizonal and vertical padding
                                         * around the label's text (adds to
                                         * the width and height of the
                                         * background. */
    int state;                          /* State of item: TK_STATE_HIDDEN,
                                         * TK_STATE_NORMAL,
                                         * TK_STATE_ACTIVE, or
                                         * TK_STATE_DISABLED. Selects one
                                         * of the attributes structures
                                         * below. */
    int scaleToFit;
    StateAttributes normal, active, disabled;

    const char *text;			/* Text string to be displayed.
					 * The string may contain newlines,
					 * but not tabs. */
    int maxFontSize, minFontSize;
    Blt_Font baseFont;                  /* Base font for item.  This is the
                                         * unscaled font. */
    Blt_HashTable fontTable;            /* Caches fonts for all labels. */
    /* Computed values. */
    int numBytes;                       /* # of bytes in above string. */
    double ux1, uy1, ux2, uy2;          /* Canvas coordinates representing
                                         * the unrotated bounding box (size
                                         * determined by the user or text
                                         * layout).  */
    double x1, y1, x2, y2;              /* Bounding box of the label item
                                         * in canvas coordinates.  This is
                                         * computed from the anchor
                                         * position, anchor, and rotated
                                         * width/height of the label. */
    int textX, textY;                   /* Start of text inside of label
                                         * item in device coordinates. */
    int fontSize;
    Blt_Font scaledFont;                /* If non-NULL, this is the base
                                         * font at the current scale
                                         * factor. */
    TextLayout *layoutPtr;              /* If non-NULL, contains positions
                                         * of the text in label
                                         * coordinates. */
    XPoint points[5];                   /* Screen coordinates (drawable not
                                         * canvas) representing the rotated
                                         * polygon (outline) of the
                                         * bounding box.  Used both to clip
                                         * the label and draw the label
                                         * background. */
    Point2d outlinePts[5];              /* Label coordinates representing
                                         * the rotated polygon (outline) of
                                         * the item's bounding box in label
                                         * coordinates. Used in area and
                                         * points procedures. */
    double baseWidth, baseHeight;
    double baseTextWidth, baseTextHeight;
    double basePointSize;
} LabelItem;

/*
 * Information used for parsing configuration specs:
 */

static Tk_OptionParseProc StringToFont;
static Tk_OptionPrintProc FontToString;

static Tk_CustomOption fontOption = {
    StringToFont, FontToString, (ClientData)0
};

static Tk_OptionParseProc StringToActualFont;
static Tk_OptionPrintProc ActualFontToString;

static Tk_CustomOption actualFontOption = {
    StringToActualFont, ActualFontToString, (ClientData)0
};

static Tk_OptionParseProc StringToBrush;
static Tk_OptionPrintProc BrushToString;

static Tk_CustomOption brushOption = {
    StringToBrush, BrushToString, (ClientData)0
};

static Tk_OptionParseProc StringToState;
static Tk_OptionPrintProc StateToString;

static Tk_CustomOption stateOption = {
    StringToState, StateToString, (ClientData)0
};

static Tk_OptionParseProc StringToDistance;
static Tk_OptionPrintProc DistanceToString;

static Tk_CustomOption distanceOption =
{
    StringToDistance, DistanceToString, (ClientData)0
};

static Tk_CustomOption tagsOption;

BLT_EXTERN Tk_CustomOption bltPadOption;
BLT_EXTERN Tk_CustomOption bltDistanceOption;

static Tk_ConfigSpec configSpecs[] = {
    {TK_CONFIG_SYNONYM, (char *)"-activebackground", "activeFill"},
    {TK_CONFIG_SYNONYM, (char *)"-activebg", "activeFill"},
    {TK_CONFIG_CUSTOM, (char *)"-activedashes", (char *)NULL, (char *)NULL,  
        DEF_ACTIVE_DASHES, Tk_Offset(LabelItem, active.dashes), 
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_CUSTOM, (char *)"-activedashoffset", (char *)NULL, (char *)NULL, 
        DEF_ACTIVE_DASH_OFFSET, Tk_Offset(LabelItem, active.dashOffset), 
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_SYNONYM, (char *)"-activefg", "activeOutline"},
    {TK_CONFIG_CUSTOM, (char *)"-activefill", "activeFill", (char *)NULL,
        DEF_ACTIVE_FILL_COLOR, Tk_Offset(LabelItem, active.brush), 
        TK_CONFIG_NULL_OK, &brushOption},
    {TK_CONFIG_SYNONYM, (char *)"-activeforeground", "activeOutline"},
    {TK_CONFIG_CUSTOM, (char *)"-activelinewidth", (char *)NULL, (char *)NULL,
        DEF_ACTIVE_LINEWIDTH, Tk_Offset(LabelItem, active.lineWidth),
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_COLOR, (char *)"-activeoutline", "activeOutline", (char *)NULL,
        DEF_ACTIVE_OUTLINE_COLOR, Tk_Offset(LabelItem, active.outlineColor)},
    {TK_CONFIG_CUSTOM, (char *)"-actualfont", (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0, &actualFontOption},
    {TK_CONFIG_ANCHOR, (char *)"-anchor", (char *)NULL, (char *)NULL,
        DEF_ANCHOR, Blt_Offset(LabelItem, anchor), TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_SYNONYM, (char *)"-bg", "fill"},
    {TK_CONFIG_SYNONYM, (char *)"-background", "fill"},
    {TK_CONFIG_CUSTOM, (char *)"-dashes", (char *)NULL, (char *)NULL,  
        DEF_NORMAL_DASHES, Blt_Offset(LabelItem, normal.dashes), 
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_CUSTOM, (char *)"-dashoffset", (char *)NULL, (char *)NULL,  
        DEF_NORMAL_DASH_OFFSET, Tk_Offset(LabelItem, normal.dashOffset), 
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_SYNONYM, (char *)"-disabledbg", "disabledFill"},
    {TK_CONFIG_SYNONYM, (char *)"-disabledbackground", "disabledFill"},
    {TK_CONFIG_CUSTOM, (char *)"-disableddashes", (char *)NULL, (char *)NULL,  
        DEF_DISABLED_DASHES, Tk_Offset(LabelItem, disabled.dashes), 
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_CUSTOM, (char *)"-disableddashoffset", (char *)NULL, 
        (char *)NULL,  DEF_ACTIVE_DASH_OFFSET, 
        Blt_Offset(LabelItem, disabled.dashOffset), TK_CONFIG_DONT_SET_DEFAULT, 
        &bltDistanceOption},
    {TK_CONFIG_SYNONYM, (char *)"-disabledfg", "disabledOutline"},
    {TK_CONFIG_CUSTOM, (char *)"-disabledfill", "disabledFill", (char *)NULL,
        DEF_DISABLED_FILL_COLOR, Tk_Offset(LabelItem, disabled.brush), 
        TK_CONFIG_NULL_OK, &brushOption},
    {TK_CONFIG_SYNONYM, (char *)"-disabledforeground", "disabledOutline"},
    {TK_CONFIG_CUSTOM, (char *)"-disabledlinewidth", (char *)NULL, (char *)NULL,
        DEF_DISABLED_LINEWIDTH, Tk_Offset(LabelItem, disabled.lineWidth),
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_COLOR, (char *)"-disabledoutline", "disabledOutline", 
        (char *)NULL, DEF_DISABLED_OUTLINE_COLOR, 
        Tk_Offset(LabelItem, disabled.outlineColor)},
    {TK_CONFIG_SYNONYM, (char *)"-fg", "fill"},
    {TK_CONFIG_CUSTOM, (char *)"-fill", "fill", (char *)NULL,
        DEF_NORMAL_FILL_COLOR, Tk_Offset(LabelItem, normal.brush), 
        TK_CONFIG_NULL_OK, &brushOption},
    {TK_CONFIG_CUSTOM, (char *)"-font", (char *)NULL, (char *)NULL,
        DEF_FONT, Tk_Offset(LabelItem, baseFont), 0, &fontOption},
    {TK_CONFIG_SYNONYM, (char *)"-foreground", "fill"},
    {TK_CONFIG_CUSTOM, (char *)"-height", (char *)NULL, (char *)NULL,
        DEF_HEIGHT, Tk_Offset(LabelItem, reqHeight),
     TK_CONFIG_DONT_SET_DEFAULT, &distanceOption},
    {TK_CONFIG_JUSTIFY, (char *)"-justify", (char *)NULL, (char *)NULL,
        DEF_JUSTIFY, Tk_Offset(LabelItem, justify),
        TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_CUSTOM, (char *)"-linewidth", (char *)NULL, (char *)NULL,
        DEF_NORMAL_LINEWIDTH, Tk_Offset(LabelItem, normal.lineWidth),
        TK_CONFIG_DONT_SET_DEFAULT, &bltDistanceOption},
    {TK_CONFIG_INT, (char *)"-maxfontsize", (char *)NULL, (char *)NULL,
        DEF_MAXFONTSIZE, Tk_Offset(LabelItem, maxFontSize), 
        TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_INT, (char *)"-minfontsize", (char *)NULL, (char *)NULL,
        DEF_MINFONTSIZE, Tk_Offset(LabelItem, minFontSize), 
        TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_COLOR, (char *)"-outline", "outline", (char *)NULL,
        DEF_NORMAL_OUTLINE_COLOR, Tk_Offset(LabelItem, normal.outlineColor)},
    {TK_CONFIG_CUSTOM, (char *)"-padx", (char *)NULL, (char *)NULL,
        DEF_PADX, Tk_Offset(LabelItem, xPad),
        TK_CONFIG_DONT_SET_DEFAULT, &bltPadOption},
    {TK_CONFIG_CUSTOM, (char *)"-pady", (char *)NULL, (char *)NULL,
        DEF_PADY, Tk_Offset(LabelItem, yPad),
        TK_CONFIG_DONT_SET_DEFAULT, &bltPadOption},
    {TK_CONFIG_DOUBLE, (char *)"-rotate", (char *)NULL, (char *)NULL,
        DEF_ROTATE, Tk_Offset(LabelItem, angle),
        TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_BOOLEAN, (char *)"-scaletofit", (char *)NULL, (char *)NULL,
        DEF_SCALE_TO_FIT, Tk_Offset(LabelItem, scaleToFit),
        TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_CUSTOM, (char *)"-state", (char *)NULL, (char *)NULL,
        DEF_STATE, Tk_Offset(LabelItem, state), TK_CONFIG_DONT_SET_DEFAULT, 
        &stateOption},
    {TK_CONFIG_CUSTOM, (char *)"-tags", (char *)NULL, (char *)NULL,
        DEF_TAGS, 0, TK_CONFIG_NULL_OK, &tagsOption},
    {TK_CONFIG_STRING, (char *)"-text", (char *)NULL, (char *)NULL,
        DEF_TEXT, Tk_Offset(LabelItem, text), TK_CONFIG_NULL_OK},
    {TK_CONFIG_ANCHOR, (char *)"-textanchor", (char *)NULL, (char *)NULL,
        DEF_TEXTANCHOR, Blt_Offset(LabelItem, textAnchor),
        TK_CONFIG_DONT_SET_DEFAULT},
    {TK_CONFIG_CUSTOM, (char *)"-width", (char *)NULL, (char *)NULL,
        DEF_WIDTH, Tk_Offset(LabelItem, reqWidth),
     TK_CONFIG_DONT_SET_DEFAULT, &distanceOption},
    {TK_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0}
};


INLINE static double
NearestFontSize(double size)
{
    if (size <= 0.0) {
        size = 1.0;
    }
    return size;
}
        
/*
 *---------------------------------------------------------------------------
 *
 * FreeFonts --
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
FreeFonts(LabelItem *labelPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;

    for (hPtr = Blt_FirstHashEntry(&labelPtr->fontTable, &iter); hPtr != NULL;
         hPtr = Blt_NextHashEntry(&iter)) {
        CachedFont *fontPtr;
        
        fontPtr = Blt_GetHashValue(hPtr);
        Blt_Font_Free(fontPtr->font);
        Blt_Free(fontPtr);
    }
    /* All table instances should already have been destroyed when their
     * respective TCL commands were deleted. */
    Blt_DeleteHashTable(&labelPtr->fontTable);
}

#ifdef notdef
static void
FreeFont(LabelItem *labelPtr, int size)
{
    FontKey key;
    Blt_HashEntry *hPtr;
    
    memset(&key, 0, sizeof(FontKey));
    key.font = labelPtr->baseFont;
    key.size = size;
    hPtr = Blt_FindHashEntry(&labelPtr->fontTable, (char *)&key);
    if (hPtr != NULL) {
        CachedFont *fontPtr;

        fontPtr = Blt_GetHashValue(hPtr);
        fontPtr->refCount--;
        if (fontPtr->refCount <= 0) {
            Blt_Font_Free(fontPtr->font);
            Blt_Free(fontPtr);
            Blt_DeleteHashEntry(&labelPtr->fontTable, hPtr);
        }
    }
}
#endif

static Blt_Font
GetFont(LabelItem *labelPtr, int newFontSize)
{
    FontKey key;
    Blt_Font font;
    Blt_HashEntry *hPtr;
    int isNew;
    
    memset(&key, 0, sizeof(FontKey));
    key.font = labelPtr->baseFont;
    key.size = newFontSize;
    hPtr = Blt_CreateHashEntry(&labelPtr->fontTable, (char *)&key, &isNew);
    if (!isNew) {
        CachedFont *fontPtr;

        fontPtr = Blt_GetHashValue(hPtr);
        fontPtr->refCount++;
        font = fontPtr->font;
    } else {
        CachedFont *fontPtr;

        font = Blt_Font_Duplicate(labelPtr->interp,
                                  labelPtr->tkwin, labelPtr->baseFont,
                                  (double)newFontSize);
        if (font == NULL) {
            return NULL;
        }
        fontPtr = Blt_AssertMalloc(sizeof(CachedFont));
        fontPtr->font = font;
        fontPtr->size = newFontSize;
        fontPtr->refCount = 1;
        Blt_SetHashValue(hPtr, fontPtr);
    }
    return font;
}
/*
 *---------------------------------------------------------------------------
 *
 * StringToFont --
 *
 *      Converts string to Blt_Font structure.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StringToFont(ClientData clientData,Tcl_Interp *interp, Tk_Window tkwin,
             const char *string,  char *widgRec, int offset)
{
    Blt_Font *fontPtr = (Blt_Font *)(widgRec + offset);
    Blt_Font font;

    font = Blt_GetFont(interp, tkwin, string);
    if (font == NULL) {
        return TCL_ERROR;
    }
    *fontPtr = font;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * FontToString --
 *
 *      Returns the name of the Blt_Font.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
#if (_TCL_VERSION >= _VERSION(8,6,0)) 
static const char *
#else
static char *
#endif
FontToString(ClientData clientData, Tk_Window tkwin, char *widgRec,
             int offset, Tcl_FreeProc **freeProcPtr)
{
    Blt_Font font = *(Blt_Font *)(widgRec + offset);
    const char *string;

    string = Blt_Font_Name(font);
    *freeProcPtr = (Tcl_FreeProc *)TCL_STATIC;
    return (char *)string;
}


/*
 *---------------------------------------------------------------------------
 *
 * StringToActualFont --
 *
 *      Converts string to Blt_Font structure.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StringToActualFont(ClientData clientData,Tcl_Interp *interp, Tk_Window tkwin,
             const char *string,  char *widgRec, int offset)
{
    /* Does nothing. */
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ActualFontToString --
 *
 *      Returns the actual information about the font.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
#if (_TCL_VERSION >= _VERSION(8,6,0)) 
static const char *
#else
static char *
#endif
ActualFontToString(ClientData clientData, Tk_Window tkwin, char *widgRec,
                   int offset, Tcl_FreeProc **freeProcPtr)
{
    Blt_Font font;
    LabelItem *labelPtr = (LabelItem *)(widgRec);
    Tcl_Obj *listObjPtr, *objPtr;
    char *string;
    const char *desc;
    int length;
    double size;
    
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    font = labelPtr->baseFont;
    /* Family */
    objPtr = Tcl_NewStringObj("-family", 7);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    objPtr = Tcl_NewStringObj(Blt_Font_Family(font), -1);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    /* Point size */
    if (labelPtr->scaledFont != NULL) {
        double size;

        objPtr = Tcl_NewStringObj("-size", 5);
        Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);

        size = Blt_Font_PointSize(labelPtr->scaledFont);
        if ((labelPtr->maxFontSize > 0) && (size > labelPtr->maxFontSize)) {
            size = labelPtr->maxFontSize;
        }
        objPtr = Tcl_NewDoubleObj(size);
        Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    }
    /* pixels */
    objPtr = Tcl_NewStringObj("-pixels", 7);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    size = Blt_Font_PixelSize(font);
    objPtr = Tcl_NewDoubleObj(size);
    /* pointsize */
    objPtr = Tcl_NewStringObj("-pointsize", 10);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    size = Blt_Font_PointSize(font);
    objPtr = Tcl_NewDoubleObj(size);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    /* Overstrike */
    objPtr = Tcl_NewStringObj("-overstrike", 11);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    objPtr = Tcl_NewIntObj(0);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    /* Slant */
    objPtr = Tcl_NewStringObj("-slant", 6);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    objPtr = Tcl_NewStringObj(Blt_Font_Slant(font), -1);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    /* Underline */
    objPtr = Tcl_NewStringObj("-underline", 10);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    objPtr = Tcl_NewIntObj(0);
    /* Weight */
    objPtr = Tcl_NewStringObj("-weight", 7);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);
    objPtr = Tcl_NewStringObj(Blt_Font_Weight(font), -1);
    Tcl_ListObjAppendElement(labelPtr->interp, listObjPtr, objPtr);

    desc = Tcl_GetStringFromObj(listObjPtr, &length);

    *freeProcPtr = (Tcl_FreeProc *)TCL_DYNAMIC;
    string = Tcl_Alloc(length + 1);
    strcpy(string, desc);
    Tcl_DecrRefCount(listObjPtr);
    return string;
}

/*
 *---------------------------------------------------------------------------
 *
 * StringToBrush --
 *
 *      Converts string to Blt_PaintBrush structure.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StringToBrush(ClientData clientData,Tcl_Interp *interp, Tk_Window tkwin,
              const char *string,  char *widgRec, int offset)
{
    Blt_PaintBrush *brushPtr = (Blt_PaintBrush *)(widgRec + offset);

    return Blt_GetPaintBrush(interp, string, brushPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * BrushToString --
 *
 *      Returns the name of the Blt_PaintBrush.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
#if (_TCL_VERSION >= _VERSION(8,6,0)) 
static const char *
#else
static char *
#endif
BrushToString(ClientData clientData, Tk_Window tkwin, char *widgRec,
              int offset, Tcl_FreeProc **freeProcPtr)
{
    Blt_PaintBrush brush = *(Blt_PaintBrush *)(widgRec + offset);
    const char *string;

    string = (brush != NULL) ? Blt_GetBrushName(brush) : "";
    *freeProcPtr = (Tcl_FreeProc *)TCL_STATIC;
    return (char *)string;
}

/*
 *---------------------------------------------------------------------------
 *
 * StringToState --
 *
 *      Converts string to state flags.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StringToState(ClientData clientData,Tcl_Interp *interp, Tk_Window tkwin,
              const char *string,  char *widgRec, int offset)
{
    int  *statePtr = (int *)(widgRec + offset);
    char c;
    int length;

    c = string[0];
    length = strlen(string);
    if ((c == 'd') && (strncmp(string, "disabled", length) == 0)) {
        *statePtr = TK_STATE_DISABLED;
    } else if ((c == 'a') && (strncmp(string, "active", length) == 0)) {
        *statePtr = TK_STATE_ACTIVE;
    } else if ((c == 'n') && (strncmp(string, "normal", length) == 0)) {
        *statePtr = TK_STATE_NORMAL;
    } else if ((c == 'h') && (strncmp(string, "hidden", length) == 0)) {
        *statePtr = TK_STATE_HIDDEN;
    } else {
        Tcl_AppendResult(interp, "unknown state \"", string, 
             "\": should be active, disabled, hidden or normal", (char *)NULL);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StateToString --
 *
 *      Returns the name of the state flags.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
#if (_TCL_VERSION >= _VERSION(8,6,0)) 
static const char *
#else
static char *
#endif
StateToString(ClientData clientData, Tk_Window tkwin, char *widgRec,
              int offset, Tcl_FreeProc **freeProcPtr)
{
    unsigned int state = *(unsigned int *)(widgRec + offset);
    const char *string;

    switch (state) {
    case TK_STATE_DISABLED:
        string = "disabled";          break;
    case TK_STATE_HIDDEN:
        string = "hidden";            break;
    case TK_STATE_NORMAL:
        string = "normal";            break;
    case TK_STATE_ACTIVE:
        string = "active";            break;
    default:
        string = "???";               break;
    } 
    *freeProcPtr = (Tcl_FreeProc *)TCL_STATIC;
    return (char *)string;
}

/*
 *---------------------------------------------------------------------------
 *
 * StringToDistance --
 *
 *      Like TK_CONFIG_PIXELS, but adds an extra check for negative
 *      values.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StringToDistance(
    ClientData clientData,      /* Indicated how to check distance */
    Tcl_Interp *interp,         /* Interpreter to send results back to */
    Tk_Window tkwin,            /* Window */
    const char *string,         /* Pixel value string */
    char *widgRec,              /* Widget record */
    int offset)                 /* Offset of pixel size in record */
{
    double *valuePtr = (double *)(widgRec + offset);
    double value;
    int length;

    if (Tcl_GetDouble(NULL, string, &value) == TCL_OK) {
        if (value < 0.0) {
            Tcl_AppendResult(interp, "bad distance \"", string, "\": ",
                "can't be negative", (char *)NULL);
            return TCL_ERROR;
        }
        *valuePtr = value;
    } else if (Tk_GetPixels(NULL, tkwin, string, &length) == TCL_OK) {
        if (length < 0) {
            Tcl_AppendResult(interp, "bad distance \"", string, "\": ",
                "can't be negative", (char *)NULL);
            return TCL_ERROR;
        }
        *valuePtr = (double)length;
    } else {
        Tcl_AppendResult(interp, "bad distance \"", string, "\": ",
                         "must be number", (char *)NULL);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DistanceToString --
 *
 *      Returns the string representing the positive pixel size.
 *
 * Results:
 *      The pixel size string is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
#if (_TCL_VERSION >= _VERSION(8,6,0)) 
static const char *
#else
static char *
#endif
DistanceToString(
    ClientData clientData,      /* Not used. */
    Tk_Window tkwin,            /* Not used. */
    char *widgRec,              /* Widget structure record */
    int offset,                 /* Offset in widget record */
    Tcl_FreeProc **freeProcPtr) /* Not used. */
{
    double value = *(double *)(widgRec + offset);
    char mesg[200];
    const char *result;

    sprintf(mesg, "%g", value);
    result = Blt_AssertStrdup(mesg);
    *freeProcPtr = (Tcl_FreeProc *)Blt_Free;
#if (_TCL_VERSION >= _VERSION(8,6,0)) 
    return result;
#else
    return (char *)result;
#endif
}

/*
 *---------------------------------------------------------------------------
 *
 * GetStateAttributes --
 *
 *      Returns label's attributes based upon the current state of
 *      the label: disabled, active, or normal.
 *
 * Results:
 *      A pointer to state attribute structure is returned.
 *
 *---------------------------------------------------------------------------
 */
static StateAttributes *
GetStateAttributes(LabelItem *labelPtr)
{
    switch (labelPtr->state) {
    case TK_STATE_DISABLED:
        return &labelPtr->disabled;
    case TK_STATE_ACTIVE:
        return &labelPtr->active;
    case TK_STATE_HIDDEN:
    case TK_STATE_NORMAL:
        return &labelPtr->normal;
    default:
        return NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * GetLabelGC --
 *
 *      Returns the GC associated with the label. There may be a GC for
 *      each of the label's states.  GCs are stored in a global hash table
 *      and are uniquely defined by their foreground color, display,
 *      linewidth, dashes, dash offset of the outline.
 *
 * Results:
 *      A pointer to the LabelGC (key) structure is returned.
 *
 *---------------------------------------------------------------------------
 */
static LabelGC *
GetLabelGC(Tk_Window tkwin, StateAttributes *attrPtr)
{
    LabelGCKey key;
    LabelGC *gcPtr;
    Blt_HashEntry *hPtr;
    int isNew;
    
    memset(&key, 0, sizeof(key));
    key.pixel = attrPtr->outlineColor->pixel;
    key.display = Tk_Display(tkwin);
    key.lineWidth = attrPtr->lineWidth;
    key.dashes = attrPtr->dashes;
    key.dashOffset = attrPtr->dashOffset;
    hPtr = Blt_CreateHashEntry(&gcTable, (char *)&key, &isNew);
    if (isNew) {
        unsigned int gcMask;
        XGCValues gcValues;
        GC newGC;
        
        gcMask = GCForeground | GCLineWidth;
        gcValues.foreground = attrPtr->outlineColor->pixel;
         gcValues.line_width = attrPtr->lineWidth;
        if (attrPtr->dashes > 0) {
            gcMask |= (GCLineStyle | GCDashList | GCDashOffset);
            gcValues.line_style = LineOnOffDash;
            gcValues.dashes = attrPtr->dashes;
            gcValues.dash_offset = attrPtr->dashOffset;
        }
        /* Why are GCs private?  Because the font is set in the GC before
         * drawing the text.  Can't do that with shared GCs. */
        newGC = Blt_GetPrivateGC(tkwin, gcMask, &gcValues);
        gcPtr = Blt_AssertMalloc(sizeof(LabelGC));
        gcPtr->gc = newGC;
        gcPtr->refCount = 1;
        gcPtr->hashPtr = hPtr;
        Blt_SetHashValue(hPtr, gcPtr);
    } else {
        gcPtr = Blt_GetHashValue(hPtr);
        gcPtr->refCount++;
    }
    return gcPtr;
}

static void
FreeLabelGC(Display *display, LabelGC *gcPtr)
{
    gcPtr->refCount--;
    if (gcPtr->refCount <= 0) {
        if (gcPtr->gc != NULL) {
            Blt_FreePrivateGC(display, gcPtr->gc);
        }
        Blt_DeleteHashEntry(&gcTable, gcPtr->hashPtr);
        Blt_Free(gcPtr);
    }
}

static Blt_Font
ScaleFont(LabelItem *labelPtr)
{
    int newFontSize, start;
    Blt_Font font;
    double w, h, tw, th, sx, sy, size;
    StateAttributes *attrPtr;
    
    /* Compute unrotated width and height of the possibly scaled label. */
    w = labelPtr->ux2 - labelPtr->ux1;
    h = labelPtr->uy2 - labelPtr->uy1;
#ifdef notdef
    fprintf(stderr, "w=%g h=%g lw=%g lh=%g\n",
            w, h, labelPtr->baseWidth, labelPtr->baseHeight);
#endif
    attrPtr = GetStateAttributes(labelPtr);
    /* Compute the unrotated text width and height. Subtract off the
     * padding and outline line width. */
    tw = w - PADDING(labelPtr->xPad) - attrPtr->lineWidth;
    th = h - PADDING(labelPtr->yPad) - attrPtr->lineWidth;

    sx = tw / labelPtr->baseTextWidth;
    sy = th / labelPtr->baseTextHeight;
    
    /* The required font size is the base font times the minimum of the
     * scale factors. */
    
    size = MIN(sx,sy) * labelPtr->basePointSize;
    newFontSize = (int)(size);
#ifdef notdef
    fprintf(stderr, "sx=%g sy=%g basePointSize=%g newFontSize=%d\n",
            sx, sy, labelPtr->basePointSize, newFontSize);
#endif
    /* Bound the new font size by the min and max font size. */
    labelPtr->flags |= DISPLAY_TEXT;
    if ((labelPtr->maxFontSize > 0) &&
        (newFontSize > labelPtr->maxFontSize)) {
        newFontSize = labelPtr->maxFontSize;
    } 
    /* The relationship between the font size and text width/height isn't
     * quite linear.  So verify that the text size (using the new font)
     * fits into the alotted space. If not, decrement the font size and try
     * again. */
    font = NULL;
    labelPtr->flags &= ~DISPLAY_TEXT;
    start = newFontSize;
    for (/*empty*/; newFontSize >= 1; newFontSize--) {
        TextStyle ts;
        TextLayout *layoutPtr;

        if ((labelPtr->minFontSize > 0) && (newFontSize<labelPtr->minFontSize)){
            newFontSize = labelPtr->minFontSize;
            font = NULL;
            break;
        }
        font = GetFont(labelPtr,  (double)newFontSize);
        if (font == NULL) {
            fprintf(stderr, "can't resize font\n");
            break;
        }

        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, font);
        layoutPtr = Blt_Ts_CreateLayout(labelPtr->text, labelPtr->numBytes, &ts);
        if ((tw < layoutPtr->width) || (th < labelPtr->height)) {
#ifdef notdef
            FreeFont(labelPtr, newFontSize);
#endif
            Blt_Free(layoutPtr);
            font = NULL;
            continue;
        }
        Blt_Free(layoutPtr);
        labelPtr->flags |= DISPLAY_TEXT;
        break;
    }
#ifndef notdef
    if ((start - newFontSize) > 10) {
        fprintf(stderr, "label=%s start=%d newFontSize=%d\n",
                labelPtr->text, start, newFontSize);
    }
#endif
    /* Replace the current scaled font (if one exists) with the one. */
    if (labelPtr->scaledFont != NULL) {
#ifdef notdef
        FreeFont(labelPtr, labelPtr->fontSize);
#endif
    }
    labelPtr->scaledFont = font; 
    labelPtr->fontSize = newFontSize;
    return font;
}

/*
 *---------------------------------------------------------------------------
 *
 * ComputeInitialSizes --
 *
 *      Computes the unrotated and unscaled sizes for both the label item
 *      and its text.  This is used as a base line for scaling.
 *      
 *---------------------------------------------------------------------------
 */
static void
ComputeInitialSizes(LabelItem *labelPtr)
{
    TextStyle ts;
    TextLayout *layoutPtr;
    StateAttributes *attrPtr;
    double w, h;
    
    /* Get initial layout of text. */
    Blt_Ts_InitStyle(ts);
    Blt_Ts_SetFont(ts, labelPtr->baseFont);
    layoutPtr = Blt_Ts_CreateLayout(labelPtr->text, labelPtr->numBytes, &ts);
    labelPtr->baseTextWidth = layoutPtr->width;
    labelPtr->baseTextHeight = layoutPtr->height;
    labelPtr->basePointSize = Blt_Font_PointSize(labelPtr->baseFont);
    Blt_Free(layoutPtr);
    
    attrPtr = GetStateAttributes(labelPtr);
    /* Let the requested width and height override the computed size. */
    if (labelPtr->reqWidth > 0.0) {
        w = labelPtr->reqWidth;
    } else {
        w = labelPtr->baseTextWidth + PADDING(labelPtr->xPad) + attrPtr->lineWidth;
    }
    if (labelPtr->reqHeight > 0.0) {
        h = labelPtr->reqHeight;
    } else {
        h = labelPtr->baseTextHeight + PADDING(labelPtr->yPad) + attrPtr->lineWidth;
    }
    labelPtr->baseWidth = w;
    labelPtr->baseHeight = h;
    /* What happens? */
    labelPtr->ux2 = labelPtr->ux1 + labelPtr->baseWidth;
    labelPtr->uy2 = labelPtr->uy1 + labelPtr->baseHeight;
}


#ifdef notdef
static void
GetTextOffsets(double cw, double ch, double tw, double th,
               Tk_Anchor anchor, double *xOffsetPtr, double *yOffsetPtr)
{
    double xOffset, yOffset;

    xOffset = yOffset = 0.0;
    if (cw > tw) {
        switch (anchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_W:
        case TK_ANCHOR_SW:
            xOffset = 0.0;
            break;
        case TK_ANCHOR_N:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_S:
            xOffset = (cw - tw) * 0.5;
            break;
        case TK_ANCHOR_NE:
        case TK_ANCHOR_E:
        case TK_ANCHOR_SE:
            xOffset = cw - tw;
            break;
        }
    }
    if (ch > th) {
        switch (anchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_N:
        case TK_ANCHOR_NE:
            yOffset = 0.0;
            break;
        case TK_ANCHOR_W:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_E:
            yOffset = (ch - th) * 0.5;
            break;
        case TK_ANCHOR_SW:
        case TK_ANCHOR_S:
        case TK_ANCHOR_SE:
            yOffset = ch - th;
            break;
        }
    }
    *xOffsetPtr = xOffset;
    *yOffsetPtr = yOffset;
}
#endif

static void
GetTextOffsets(double cw, double ch, double tw, double th,
                  LabelItem *labelPtr, double *xOffsetPtr,
                  double *yOffsetPtr)
{
    double xOffset, yOffset;
    StateAttributes *attrPtr;
    double lw2;

    attrPtr = GetStateAttributes(labelPtr);
    lw2 = attrPtr->lineWidth * 0.5;
    xOffset = yOffset = 0.0;
    if (cw > tw) {
        switch (labelPtr->textAnchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_W:
        case TK_ANCHOR_SW:
            xOffset = labelPtr->xPad.side1 + lw2;
            break;
        case TK_ANCHOR_N:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_S:
            xOffset = (cw - tw) * 0.5;
            break;
        case TK_ANCHOR_NE:
        case TK_ANCHOR_E:
        case TK_ANCHOR_SE:
            xOffset = cw - tw - labelPtr->xPad.side2 - lw2;
            break;
        }
    }
    if (ch > th) {
        switch (labelPtr->textAnchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_N:
        case TK_ANCHOR_NE:
            yOffset = labelPtr->yPad.side1 + lw2;
            break;
        case TK_ANCHOR_W:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_E:
            yOffset = (ch - th) * 0.5;
            break;
        case TK_ANCHOR_SW:
        case TK_ANCHOR_S:
        case TK_ANCHOR_SE:
            yOffset = ch - th - labelPtr->yPad.side2 - lw2;
            break;
        }
    }
    *xOffsetPtr = xOffset;
    *yOffsetPtr = yOffset;
}


/*
 *---------------------------------------------------------------------------
 *
 * ComputeGeometry --
 *
 *      Computes the geometry of the possibly rotated label.  
 *      
 *      |lw|pad|text|pad|lw|
 *---------------------------------------------------------------------------
 */
static void
ComputeGeometry(LabelItem *labelPtr)
{
    Blt_Font font;
    StateAttributes *attrPtr;
    TextLayout *layoutPtr;
    TextStyle ts;
    Point2d p;
    double w, h, rw, rh;
    double iw, ih, tw, th;
    double xOffset, yOffset;
    int i;
    
    labelPtr->flags &= ~GEOMETRY;
    if (labelPtr->scaleToFit) {
        ScaleFont(labelPtr);
    }
    font = (labelPtr->scaledFont != NULL) ?
        labelPtr->scaledFont : labelPtr->baseFont;
#if DEBUG
    fprintf(stderr, "Enter ComputeGeometry label=%s reqw=%g reqh=%g\n",
            labelPtr->text, labelPtr->reqWidth, labelPtr->reqHeight);
#endif
    labelPtr->flags &= ~CLIP;
    if (labelPtr->numBytes == 0) {
        w = h = 0;
        if (labelPtr->layoutPtr != NULL) {
            Blt_Free(labelPtr->layoutPtr);
            labelPtr->layoutPtr = NULL;
        }
        return;
    } 
    attrPtr = GetStateAttributes(labelPtr);

    /* Compute the text layout with the current font scale. */
    Blt_Ts_InitStyle(ts);
    Blt_Ts_SetFont(ts, font);
    Blt_Ts_SetJustify(ts, labelPtr->justify);
    layoutPtr = Blt_Ts_CreateLayout(labelPtr->text, labelPtr->numBytes, &ts);
    if (labelPtr->layoutPtr != NULL) {
        Blt_Free(labelPtr->layoutPtr);
    }
    labelPtr->layoutPtr = layoutPtr;

    tw = layoutPtr->width;
    th = layoutPtr->height;

    /* The cavity is the current unrotated size. May be scaled. */
    iw  = w = labelPtr->ux2 - labelPtr->ux1;
    ih = h = labelPtr->uy2 - labelPtr->uy1;

    /* If the text is bigger than the available space, clip. */
    if ((iw < (tw + PADDING(labelPtr->xPad) + attrPtr->lineWidth)) ||
        (ih < (th + PADDING(labelPtr->yPad) + attrPtr->lineWidth))) {
        labelPtr->flags |= CLIP;    /* Turn on clipping of text. */
    }
    /* Compute the outline polygon for the label item. The center of the
     * outline polygon is 0,0. */
    Blt_GetBoundingBox(iw, ih, -labelPtr->angle, &rw, &rh,
                       labelPtr->outlinePts);

    GetTextOffsets(iw, ih, tw, th, labelPtr, &xOffset, &yOffset);
    {
        Point2d off1, off2;
        double radians, sinTheta, cosTheta;
        
        /* If the cavity is bigger than the text, get the offsets according
         * to the text anchor.. */
        
        /* Offset to center of unrotated box. */
        off1.x = (w * 0.5);
        off1.y = (h * 0.5);

        /* Offset to center of rotated box. */
        off2.x = (rw * 0.5);
        off2.y = (rh * 0.5);

        radians = -labelPtr->angle * DEG2RAD;
        sinTheta = sin(radians), cosTheta = cos(radians);

        /* Rotate starting positions of the text. */
        for (i = 0; i < layoutPtr->numFragments; i++) {
            Point2d p, q;
            TextFragment *fragPtr;
            
            fragPtr = layoutPtr->fragments + i;

            /* Translate the start of the fragment to the center of box. */
            p.x = fragPtr->x + xOffset - off1.x;
            p.y = fragPtr->y + yOffset - off1.y;

            /* Rotate the point. */
            q.x = (p.x * cosTheta) - (p.y * sinTheta);
            q.y = (p.x * sinTheta) + (p.y * cosTheta);

            /* Translate the point back toward the upper-left corner of the
             * rotated bounding box. */
            q.x += off2.x;
            q.y += off2.y;

            fragPtr->rx = q.x;
            fragPtr->ry = q.y;
        }
    }

    /* Outline origin is upper-left corner. */
    for (i = 0; i < 4; i++) {
        labelPtr->outlinePts[i].x += (rw * 0.5);
        labelPtr->outlinePts[i].y += (rh * 0.5);
    }
    labelPtr->outlinePts[4] = labelPtr->outlinePts[0];

    /* 
     * The label's anchor position is in canvas coordinates. This and the
     * anchor tell us the actual position of the label, which is the
     * upper-left corner.
     */
    p = Blt_AnchorPoint(labelPtr->ux1, labelPtr->uy1, rw, rh, labelPtr->anchor);

    /* Save the bounding box of the label. */
    labelPtr->x1 = p.x;
    labelPtr->y1 = p.y;
    labelPtr->x2 = p.x + rw;
    labelPtr->y2 = p.y + rh;
    
    /* Extend the bounding box to the current state's line width.  */
    labelPtr->header.x1 = ROUND(p.x) - attrPtr->lineWidth;
    labelPtr->header.x2 = ROUND(p.x + rw) + attrPtr->lineWidth;
    labelPtr->header.y1 = ROUND(p.y) - attrPtr->lineWidth;
    labelPtr->header.y2 = ROUND(p.y + rh) + attrPtr->lineWidth;
}

static int 
OptionMatches(int argc, char **argv, ...)
{
    va_list args;
    char *option;

    va_start(args, argv);
    while ((option = va_arg(args, char *)) != NULL) {
        int i;

        for (i = 0; i < argc; i++) {
            if (Tcl_StringMatch(argv[i], option)) {
                va_end(args);
                return 1;
            }
        }
    }
    va_end(args);
    return 0;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetClipRegion --
 *
 *      For right-angle rotations, generate the clip region from the extents
 *      of the label item.
 *
 *      For other rotations, generate the clip region from the translated
 *      (to drawable coordinates) outline polygon.
 *
 *---------------------------------------------------------------------------
 */
static TkRegion
GetClipRegion(Tk_Canvas canvas, LabelItem *labelPtr)
{
    TkRegion clipRegion;

    if ((labelPtr->flags & CLIP) == 0) {
        return None;
    }
    if (labelPtr->flags & ORTHOGONAL) {
        XRectangle r;
        short int x1, y1, x2, y2;

        /* Clip against the rectangled (orthogonal). */
        Tk_CanvasDrawableCoords(canvas, labelPtr->x1, labelPtr->y1, &x1, &y1);
        Tk_CanvasDrawableCoords(canvas, labelPtr->x2, labelPtr->y2, &x2, &y2);
        r.x = x1;
        r.y = y1;
        r.width  = x2 - x1;
        r.height = y2 - y1;
        /* Text clip routines don't like negative clip coordinates. */
        if (x1 < 0) {
            r.x = 0;
            r.width += x1;
        }
        if (y1 < 0) {
            r.y = 0;
            r.height += y1;
        }
        if ((r.width <= 0) || (r.height <= 0)) {
            return None;
        }
#if DEBUG
        fprintf(stderr, "rectangular clip region x=%d y=%d w=%d h=%d\n",
                r.x, r.y, r.width, r.height);
#endif
        clipRegion = TkCreateRegion();
        TkUnionRectWithRegion(&r, clipRegion, clipRegion);
    } else {
        XPoint points[5];
        int i;
            
        /* Clip against the outline polygon (isolateral). */
        /* Text clip routines don't like negative clip coordinates. */
        for (i = 0; i < 5; i++) {
            points[i].x = labelPtr->points[i].x;
            points[i].y = labelPtr->points[i].y;
            if (points[i].x < 0) {
                points[i].x = 0;
            }
            if (points[i].y < 0) {
                points[i].y = 0;
           }
        }
        clipRegion = (TkRegion)XPolygonRegion(points, 5, EvenOddRule);
    }
    return clipRegion;
}

static void
MapLabel(Tk_Canvas canvas, LabelItem *labelPtr)
{
    int i;
    short int x, y;
    
    Tk_CanvasDrawableCoords(canvas,
        labelPtr->x1, labelPtr->y1, &x, &y);
    labelPtr->textX = x;
    labelPtr->textY = y;

    /* Map the outline relative to the screen anchor point. */
    for (i = 0; i < 5; i++) {
        Tk_CanvasDrawableCoords(canvas, 
                labelPtr->x1 + labelPtr->outlinePts[i].x, 
                labelPtr->y1 + labelPtr->outlinePts[i].y, &x, &y);
        labelPtr->points[i].x = x;
        labelPtr->points[i].y = y;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * FillBackground --
 *
 *      For opaque backgrounds, use the normal X drawing routine to draw
 *      either background rectangle or isolateral.
 *
 *      For special paintbrushes (semi-transparent or gradients, etc) draw
 *      the polygon into a picture and then composite the picture into the
 *      canvas. This means taking a snapshot of the canvas drawable. 
 *
 *---------------------------------------------------------------------------
 */
static void
FillBackground(Tk_Canvas canvas, Drawable drawable, LabelItem *labelPtr,
               StateAttributes *attrPtr)
{
    Tk_Window tkwin;
    short int x1, y1, x2, y2;
    int w, h;

    Tk_CanvasDrawableCoords(labelPtr->canvas, labelPtr->x1, labelPtr->y1,
                            &x1, &y1);
    Tk_CanvasDrawableCoords(labelPtr->canvas, labelPtr->x2, labelPtr->y2,
                            &x2, &y2);
    w = x2 - x1;                        /* Rotated width */
    h = y2 - y1;                        /* Rotated height */
    if ((w < 1) || (h < 1)) {
        return;
    }
    tkwin = Tk_CanvasTkwin(canvas);
    if ((labelPtr->flags & ORTHOGONAL) && 
        /* FIXME: clip rectangle before drawing. */
        (Blt_GetBrushAlpha(attrPtr->brush) == 0xFF)) {
        /* Rectangular opaque background. Either use the XFillRectangle
         * routine or the paint routines depending upon the type of
         * brush. */
        if (Blt_GetBrushType(attrPtr->brush) == BLT_PAINTBRUSH_COLOR) {
            GC gc;

            gc = Tk_GCForColor(attrPtr->fillColor, drawable);
            XFillRectangle(Tk_Display(tkwin), drawable, gc, x1, y1, w, h);
        } else {
            Blt_Painter painter;
            Blt_Picture picture;

            picture = Blt_CreatePicture(w, h);
            Blt_SetBrushArea(attrPtr->brush, 0, 0, w, h);
            Blt_PaintRectangle(picture, 0, 0, w, h, 0, 0, attrPtr->brush, 0);
            painter = Blt_GetPainter(tkwin, 1.0);
            Blt_PaintPicture(painter, drawable, picture, 0, 0, w, h, x1, y1);
            Blt_FreePicture(picture);
        }
    } else if ((Blt_GetBrushAlpha(attrPtr->brush) == 0xFF) && 
               (Blt_GetBrushType(attrPtr->brush) == BLT_PAINTBRUSH_COLOR)) {
        GC gc;

        /* Polygon opaque, solid color background.  Use XFillPolygon. */
        gc = Tk_GCForColor(attrPtr->fillColor, drawable);
        XFillPolygon(Tk_Display(tkwin), drawable, gc, labelPtr->points, 5, 
                     Convex, CoordModeOrigin);
    } else {
        Blt_Painter painter;
        Blt_Picture picture;

        /* FIXME: clip rectangle or polygon before drawing. */
        /* Non-opaque, or special brush background.  Use
         * paint routines after snapping the background. */
        picture = Blt_CreatePicture(w, h);
        if (picture == NULL) {
            return;                         /* Can't allocate picture. */
        }
        Blt_BlankPicture(picture, 0x0);
        painter = Blt_GetPainter(tkwin, 1.0);
        Blt_SetBrushArea(attrPtr->brush, 0, 0, w, h);
        if (labelPtr->flags & ORTHOGONAL) {
            Blt_PaintRectangle(picture, 0, 0, w, h, 0, 0, attrPtr->brush, 0);
            Blt_Picture_SetCompositeFlag(picture);
        } else {
            Point2d vertices[5];
            int i;

            for (i = 0; i < 5; i++) {
                vertices[i].x = labelPtr->outlinePts[i].x;
                vertices[i].y = labelPtr->outlinePts[i].y;
                if (x1 < 0) {
                    vertices[i].x += x1;
                }
                if (y1 < 0) {
                    vertices[i].y += y1;
                }
            }
            Blt_PaintPolygon(picture, 5, vertices, attrPtr->brush);
            painter = Blt_GetPainter(tkwin, 1.0);
            if (x1 < 0) {
                x1 = 0;
            }
            if (y1 < 0) {
                y1 = 0;
            }
        }
        Blt_PaintPicture(painter, drawable, picture, 0, 0, w, h, x1, y1);
        Blt_FreePicture(picture);
    }
}    

static void
GetSvgTextOffsets(double cw, double ch, double tw, double th,
                  LabelItem *labelPtr, double *xOffsetPtr,
                  double *yOffsetPtr)
{
    double xOffset, yOffset;
    StateAttributes *attrPtr;
    double lw2;

    attrPtr = GetStateAttributes(labelPtr);
    lw2 = attrPtr->lineWidth * 0.5;
    xOffset = yOffset = 0.0;
    if (cw > tw) {
        switch (labelPtr->textAnchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_W:
        case TK_ANCHOR_SW:
            xOffset = labelPtr->xPad.side1 + lw2;
            break;
        case TK_ANCHOR_N:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_S:
            xOffset = (cw - tw) * 0.5;
            break;
        case TK_ANCHOR_NE:
        case TK_ANCHOR_E:
        case TK_ANCHOR_SE:
            xOffset = cw - tw - labelPtr->xPad.side2 - lw2;
            break;
        }
    }
    if (ch > th) {
        switch (labelPtr->textAnchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_N:
        case TK_ANCHOR_NE:
            yOffset = labelPtr->yPad.side1 + lw2;
            break;
        case TK_ANCHOR_W:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_E:
            yOffset = (ch - th) * 0.5;
            break;
        case TK_ANCHOR_SW:
        case TK_ANCHOR_S:
        case TK_ANCHOR_SE:
            yOffset = ch - th - labelPtr->yPad.side2 - lw2;
            break;
        }
    }
    *xOffsetPtr = xOffset;
    *yOffsetPtr = yOffset;
}

static void
TextLayoutToSvg(Blt_Svg svg, TextLayout *layoutPtr, double x, double y)
{
    int i;
    
    Blt_Svg_Format(svg,
                   "<text \n"
                   "  x=\"%g\" y=\"%g\"\n"
                   "%s>\n",
                   x, y,
                   Blt_Svg_GetAttributes(svg));
    for (i = 0; i < layoutPtr->numFragments; i++) {
        TextFragment *fragPtr;
        
        fragPtr = layoutPtr->fragments + i;
        if (fragPtr->numBytes > 0) {
            Blt_Svg_Format(svg, "<tspan x=\"%g\" y=\"%g\" textWidth=\"%d\">",
                           fragPtr->x, fragPtr->y, fragPtr->w);
            Blt_Svg_AppendBytes(svg, fragPtr->text, fragPtr->numBytes);
            Blt_Svg_Format(svg, "</tspan>\n");
        }
    }
    Blt_Svg_Format(svg, "</text>\n");
}  

/*
 *---------------------------------------------------------------------------
 *
 * LabelToSvg --
 *
 *      This procedure is called to generate SVG for label items.
 *
 * Results:
 *      A TCL allocated string containing the SVG of the label.
 *
 *---------------------------------------------------------------------------
 */
static void
LabelToSvg(Tcl_Interp *interp, LabelItem *labelPtr)
{
    Blt_Svg svg;
    Point2d center, p;
    SvgPage page;
    StateAttributes *attrPtr;
    TextLayout *layoutPtr;
    double xOffset, yOffset;
    double rw, rh, tw, th, iw, ih, xs, ys, fs;
    
#ifdef notdef
    fprintf(stderr, "Enter LabelToSvg label=%s\n", labelPtr->text);
#endif
    if ((labelPtr->state == TK_STATE_DISABLED) ||
        (labelPtr->state == TK_STATE_HIDDEN)) {
        return;
    }
    memset(&page, 0, sizeof(page));

    /* Current size of item (unrotated). */
    iw = labelPtr->ux2 - labelPtr->ux1;
    ih = labelPtr->uy2 - labelPtr->uy1;

    svg = Blt_Svg_Create(interp, &page);
    attrPtr = GetStateAttributes(labelPtr);

    /* Recompute the text layout (unscaled and unrotated) with AFM */
    if (labelPtr->numBytes == 0) {
        tw = labelPtr->reqWidth - (PADDING(labelPtr->xPad)+attrPtr->lineWidth);
        th = labelPtr->reqHeight - (PADDING(labelPtr->yPad)+attrPtr->lineWidth);
        layoutPtr = NULL;
    } else {
        TextStyle ts;

        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, labelPtr->baseFont);
        Blt_Ts_SetJustify(ts, labelPtr->justify);
        layoutPtr = Blt_Ts_CreateLayout(labelPtr->text, labelPtr->numBytes,
                                        &ts);
        tw = layoutPtr->width;
        th = layoutPtr->height;
    }
    xs = (iw - (PADDING(labelPtr->xPad) + attrPtr->lineWidth)) / tw;
    ys = (ih - (PADDING(labelPtr->yPad) + attrPtr->lineWidth)) / th;

    if (labelPtr->scaleToFit) {
        /* This is the scaling of the font. */
        fs = MIN(xs,ys);
        if (labelPtr->maxFontSize > 0) {
            double newFontSize;

            newFontSize = labelPtr->basePointSize * fs;
            if (newFontSize > labelPtr->maxFontSize) {
                fs = (double)labelPtr->maxFontSize /
                    (double)labelPtr->basePointSize;
            }
        }
    } else {
        fs = 1.0;
    }

    Blt_GetBoundingBox(iw, ih, labelPtr->angle, &rw, &rh, NULL);
    p = Blt_AnchorPoint(labelPtr->ux1, labelPtr->uy1, rw, rh, labelPtr->anchor);

    /* Get the offset of the text from upper-left corner of the label. */
    GetSvgTextOffsets(iw, ih, tw * fs, th * fs, labelPtr, &xOffset, &yOffset);
    if (labelPtr->angle == 0.0) {
        Blt_Svg_Format(svg,
                       "<g transform=\"translate(%g,%g)\">\n",
                       p.x, p.y);
    } else {
        /* Get center of the rotated label. */
        center.x = p.x + (rw * 0.5);
        center.y = p.y + (rh * 0.5);
        
        Blt_Svg_Format(svg,
                       "<g\n"
                       "  transform=\"translate(%g,%g) rotate(%g) "
                       "translate(%g,%g)\">\n",
                       center.x, center.y,
                       -labelPtr->angle,
                       -iw*0.5, -ih*0.5);
    }
    if ((iw < layoutPtr->width) || (ih < layoutPtr->height)) {
        Blt_Svg_ClipRectangle(svg, "label", 0.0, 0.0, iw/fs, ih/fs);
    }
    if (attrPtr->fillColor != NULL) {
        Blt_Svg_XSetForeground(svg, NULL);
        Blt_Svg_XSetBackground(svg, attrPtr->fillColor);
        Blt_Svg_Rectangle(svg, 0.0, 0.0, iw, ih);
    }
    if ((attrPtr->lineWidth > 0) && (attrPtr->outlineColor != NULL)) {
        Blt_Svg_XSetBackground(svg, NULL);
        Blt_Svg_XSetForeground(svg, attrPtr->outlineColor);
        Blt_Svg_SetLineWidth(svg, attrPtr->lineWidth);
        Blt_Svg_SetDashes(svg, attrPtr->dashes);
        Blt_Svg_Rectangle(svg, 0.0, 0.0, iw, ih);
    }
    if (layoutPtr != NULL) {
        if (labelPtr->flags & DISPLAY_TEXT) {
#ifdef notdef
            Blt_Svg_Format(svg, "<!-- fs=%g iw=%g ih=%g tw=%g th=%g -->\n",
                           fs, iw, ih, tw, th);
#endif
            /* Scale to the font size. */
            Blt_Svg_Format(svg,
                           "<g transform=\"translate(%g,%g) scale(%g,%g)\">\n",
                           xOffset, yOffset,
                           fs, fs);
#ifdef notdef
        Blt_Svg_XSetBackground(svg, NULL);
        Blt_Svg_XSetForeground(svg, attrPtr->outlineColor);
        Blt_Svg_SetLineWidth(svg, 1);
        Blt_Svg_Rectangle(svg, 0, 0, layoutPtr->width, layoutPtr->height);
#endif
    if ((iw < layoutPtr->width) || (ih < layoutPtr->height)) {
        Blt_Svg_FormatAttribute(svg, "  clip-path=\"url(#label)\"\n");
    }
            Blt_Svg_XSetFont(svg, labelPtr->baseFont);
            Blt_Svg_SetFillColor(svg, attrPtr->outlineColor);
            TextLayoutToSvg(svg, layoutPtr, 0, 0);
            Blt_Svg_Format(svg,
                           "</g>\n");
        }
        Blt_Free(layoutPtr);
    }
    Blt_Svg_Format(svg,
                   "</g>\n");
    Blt_Svg_SetInterpResult(svg, interp);
    Blt_Svg_Destroy(svg);
}

/*
 *---------------------------------------------------------------------------
 *
 * DeleteProc --
 *
 *      This procedure is called to clean up the data structure associated
 *      with a label item.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Resources associated with labelPtr are released.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
DeleteProc( 
    Tk_Canvas canvas,                   /* Info about overall canvas
                                         * widget. */
    Tk_Item *itemPtr,                   /* Item that is being deleted. */
    Display *display)                   /* Display containing window for
                                         * canvas. */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;

    Tk_FreeOptions(configSpecs, (char *)labelPtr, display, 0);

    if (labelPtr->baseFont != NULL) {
        Blt_Font_Free(labelPtr->baseFont);
    }
    FreeFonts(labelPtr);
    if (labelPtr->normal.labelGC != NULL) {
        FreeLabelGC(labelPtr->display, labelPtr->normal.labelGC);
    }
    if (labelPtr->disabled.labelGC != NULL) {
        FreeLabelGC(labelPtr->display, labelPtr->disabled.labelGC);
    }
    if (labelPtr->active.labelGC != NULL) {
        FreeLabelGC(labelPtr->display, labelPtr->active.labelGC);
    }
    if (labelPtr->normal.brush != NULL) {
        Blt_FreeBrush(labelPtr->normal.brush);
    }
    if (labelPtr->active.brush != NULL) {
        Blt_FreeBrush(labelPtr->active.brush);
    }
    if (labelPtr->disabled.brush != NULL) {
        Blt_FreeBrush(labelPtr->disabled.brush);
    }
    if (labelPtr->normal.fillColor != NULL) {
        Tk_FreeColor(labelPtr->normal.fillColor);
    }
    if (labelPtr->active.fillColor != NULL) {
        Tk_FreeColor(labelPtr->active.fillColor);
    }
    if (labelPtr->disabled.fillColor != NULL) {
        Tk_FreeColor(labelPtr->disabled.fillColor);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * ConfigureProc --
 *
 *      This procedure is invoked to configure various aspects of an label
 *      item, such as its background color.
 *
 * Results:
 *      A standard TCL result code.  If an error occurs, then an error message
 *      is left in interp->result.
 *
 * Side effects:
 *      Configuration information may be set for labelPtr.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureProc(
    Tcl_Interp *interp,                 /* Used for error reporting. */
    Tk_Canvas canvas,                   /* Canvas containing labelPtr. */
    Tk_Item *itemPtr,                   /* Label item to reconfigure. */
    int argc,                           /* # of elements in argv.  */
    char **argv,                        /* Arguments describing things to
                                         * configure. */
    int flags)                          /* Flags to pass to
                                         * Tk_ConfigureWidget. */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    Tk_Window tkwin;
    LabelGC *newLabelGC;
    XColor *colorPtr;
    StateAttributes *attrPtr;
    Blt_Font oldFont;
    const char *oldText;
    
    tkwin = Tk_CanvasTkwin(canvas);
    oldFont = labelPtr->baseFont;
    oldText = labelPtr->text;
    if (Tk_ConfigureWidget(interp, tkwin, configSpecs, argc, (const char**)argv,
                (char *)labelPtr, flags) != TCL_OK) {
        return TCL_ERROR;
    }
    labelPtr->angle = FMOD(labelPtr->angle, 360.0);
    if (labelPtr->angle < 0.0) {
        labelPtr->angle += 360.0;
    }
    if ((labelPtr->angle != 0.0) &&
        (!Blt_Font_CanRotate(labelPtr->baseFont, labelPtr->angle))) {
        Tcl_AppendResult(interp, "can't rotate font \"",
                         Blt_Font_Name(labelPtr->baseFont), "\". "
                         "Must be truetype font", (char *)NULL);
        return TCL_ERROR;
    }

    /* Check if the label is a right-angle rotation.  */
    if (FMOD(labelPtr->angle, 90.0) == 0.0) {
        labelPtr->flags |= ORTHOGONAL;
    } else {
        labelPtr->flags &= ~ORTHOGONAL;
    }
    if (labelPtr->text == NULL) {
        labelPtr->numBytes = 0;
    } else {
        labelPtr->numBytes = strlen(labelPtr->text);
    }

    if ((oldFont != labelPtr->baseFont) || (oldText != labelPtr->text)) {
        /* The user has changed the font or the text itself.  This means we
         * can't rely on the current sizes or font scale. */
        ComputeInitialSizes(labelPtr);
    }
    if (OptionMatches(argc, argv, "-rotate", "-*font*", 
                              "-pad*", "-width", "-text", 
                              "-height", "-anchor", "-linewidth", 
                              (char *)NULL)) { 
#ifdef notdef
        ComputeInitialSizes(labelPtr);
#endif
        ComputeGeometry(labelPtr);
    }

    /* Update only the GC for the specified-state. */
    attrPtr = GetStateAttributes(labelPtr);
    newLabelGC = GetLabelGC(tkwin, attrPtr);
    if (attrPtr->labelGC != NULL) {
        FreeLabelGC(labelPtr->display, attrPtr->labelGC);
    }
    attrPtr->labelGC = newLabelGC;
    if (attrPtr->brush != NULL) {
        colorPtr = Blt_GetXColorFromBrush(tkwin, attrPtr->brush);
    } else {
        colorPtr = NULL;
    }
    if (attrPtr->fillColor != NULL) {
        Tk_FreeColor(attrPtr->fillColor);
    }
    attrPtr->fillColor = colorPtr;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateProc --
 *
 *      This procedure is invoked to create a new label item.
 *
 * Results:
 *      A standard TCL return value.  If an error occurred in creating the
 *      item, then an error message is left in interp->result; in this case
 *      labelPtr is left uninitialized, so it can be safely freed by the
 *      caller.
 *
 * Side effects:
 *      A new label item is created.
 *
 *      pathName create label x y ?option value...?
 *
 *---------------------------------------------------------------------------
 */
static int
CreateProc(
    Tcl_Interp *interp,                 /* Interpreter for error reporting. */
    Tk_Canvas canvas,                   /* Canvas to hold new item. */
    Tk_Item *itemPtr,                   /* Pointer to the structure of the
                                         * new item; header has been
                                         * previously initialized by the
                                         * caller. */
    int argc,                           /* # of arguments in argv. */
    char **argv)                        /* Arguments describing item. */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    Tk_Window tkwin;
    double x, y;

    if (!initialized) {
        Blt_InitHashTable(&gcTable, sizeof(LabelGCKey) / sizeof(int));
        initialized = TRUE;
    }
    tkwin = Tk_CanvasTkwin(canvas);
    if (argc < 2) {
        Tcl_AppendResult(interp, "wrong # args: should be \"",
            Tk_PathName(tkwin), " create ", itemPtr->typePtr->name,
            " x y ?option value...?\"", (char *)NULL);
        return TCL_ERROR;
    }
    /* Get the anchor point of the label on the canvas. */
    if ((Tk_CanvasGetCoord(interp, canvas, argv[0], &x) != TCL_OK) ||
        (Tk_CanvasGetCoord(interp, canvas, argv[1], &y) != TCL_OK)) {
        return TCL_ERROR;
    }
    /* Initialize the rest of label item structure, below the header. */
    memset((char *)labelPtr + sizeof(Tk_Item), 0, 
           sizeof(LabelItem) - sizeof(Tk_Item));

    labelPtr->anchor = TK_ANCHOR_CENTER;
    labelPtr->canvas = canvas;
    labelPtr->display = Tk_Display(tkwin);
    labelPtr->flags = DISPLAY_TEXT;
    labelPtr->interp = interp;
    labelPtr->state = TK_STATE_NORMAL;
    labelPtr->textAnchor = TK_ANCHOR_CENTER;
    labelPtr->tkwin  = tkwin;
    labelPtr->justify = TK_JUSTIFY_CENTER;
    labelPtr->ux1 = x;
    labelPtr->uy1 = y;
    labelPtr->xPad.side1 = labelPtr->xPad.side2 = 2;
    labelPtr->yPad.side1 = labelPtr->yPad.side2 = 2;
    labelPtr->minFontSize = 1;
    labelPtr->maxFontSize = 100;
    Blt_InitHashTable(&labelPtr->fontTable, sizeof(FontKey)/sizeof(int));
    if (ConfigureProc(interp, canvas, itemPtr, argc - 2, argv + 2, 0) 
        != TCL_OK) {
        DeleteProc(canvas, itemPtr, Tk_Display(tkwin));
        return TCL_ERROR;
    }
    ComputeInitialSizes(labelPtr);
    ComputeGeometry(labelPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CoordsProc --
 *
 *      This procedure is invoked to process the "coords" widget command on
 *      label items.  See the user documentation for details on what it
 *      does.
 *
 * Results:
 *      Returns TCL_OK or TCL_ERROR, and sets interp->result.
 *
 * Side effects:
 *      The coordinates for the given item may be changed.
 *
 *      canvasName coord id 
 *      canvasName coord id ?switch?
 *      canvasName coord id x y
 *      canvasName coord id {x y}
 *
 *---------------------------------------------------------------------------
 */
static int
CoordsProc(
    Tcl_Interp *interp,                 /* Used for error reporting. */
    Tk_Canvas canvas,                   /* Canvas containing item. */
    Tk_Item *itemPtr,                   /* Item whose coordinates are to be
                                         * read or modified. */
    int argc,                           /* Number of coordinates supplied in
                                         * argv. */
    char **argv)                        /* Array of coordinates: x1, y1,
                                         * x2, y2, ... */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    const char **argList;

    if (argc == 0) {
        Tcl_AppendElement(interp, Blt_Dtoa(interp, labelPtr->ux1));
        Tcl_AppendElement(interp, Blt_Dtoa(interp, labelPtr->uy1));
        return TCL_OK;
    }
    argList = NULL;
    if (argc == 4) {
        if (Tcl_SplitList(interp, argv[3], &argc, &argList) != TCL_OK) {
            goto error;
        }
        argv = (char **)argList;
    }
    if ((argc == 1) && (*argv[0] == '-')) {
        int length;
        char c;

        length = strlen(argv[0]);
        c = argv[0][1];
        if ((c == 's') && (strncmp(argv[0], "-svg", length) == 0)) {
            LabelToSvg(interp, labelPtr);
            goto done;
        }
    }
    if (argc == 2) {
        double x, y;                    /* Don't overwrite old coordinates
                                         * on errors */
        if ((Tk_CanvasGetCoord(interp, canvas, argv[0], &x) != TCL_OK) ||
            (Tk_CanvasGetCoord(interp, canvas, argv[1], &y) != TCL_OK)) {
            goto error;
        }
        labelPtr->anchorPos.x = x;
        labelPtr->anchorPos.y = y;
        ComputeInitialSizes(labelPtr);
        ComputeGeometry(labelPtr);
        goto done;
    } 
    Tcl_AppendResult(interp, "wrong # coordinates: expected 0 or 2, got ",
                     Blt_Itoa(argc), (char *)NULL);
 error:
    if (argList != NULL) {
        Tcl_Free((char *)argList);
    }
    return TCL_ERROR;
 done:
    if (argList != NULL) {
        Tcl_Free((char *)argList);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PointProc --
 *
 *      Computes the distance from a given sample point to a label item.
 *
 * Results:
 *      Returns 0 if the sample point is inside the (possibly rotated)
 *      label item.  Otherwise returns the minimum distance of the
 *      projection from the point to the sides of the bounding box.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static double
PointProc(
    Tk_Canvas canvas,                   /* Canvas containing item. */
    Tk_Item *itemPtr,                   /* Label item to check. */
    double *pts)                        /* Array of 2 values representing
                                         * the x,y world coordinate of the
                                         * sample point on the canvas. */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    double minDist;
    Point2d sample, p, q;
    int i;

    /* Translate the test point from world coordinates to label
     * coordinates, where the origin is the label's upper-left corner. */
    sample.x = pts[0] - labelPtr->x1;
    sample.y = pts[1] - labelPtr->y1;

    if ((labelPtr->state == TK_STATE_DISABLED) ||
        (labelPtr->state == TK_STATE_HIDDEN)) {
        return FLT_MAX;
    }
    /* Test the sample point to see if it is inside the polygon. */
    if (Blt_PointInPolygon(&sample, labelPtr->outlinePts, 4)) {
        return 0.0;
    }
    /* Otherwise return the distance to the nearest segment of the
     * polygon. */
    minDist = 1e36;
    for (i = 0; i < 4; i++) {
        Point2d t;
        double x1, x2, y1, y2;
        double dist;
        
        p = labelPtr->outlinePts[i];
        q = labelPtr->outlinePts[i+1];
        t = Blt_GetProjection(sample.x, sample.y, &p, &q);
        if (p.x > q.x) {
            x2 = p.x, x1 = q.x;
        } else {
            x2 = q.x, x1 = p.x;
        }
        if (p.y > q.y) {
            y2 = p.y, y1 = q.y;
        } else {
            y2 = q.y, y1 = p.y;
        }
        p.x = BOUND(t.x, x1, x2);
        p.y = BOUND(t.y, y1, y2);
        dist = hypot(p.x - sample.x, p.y - sample.y);
        if (dist < minDist) {
            minDist = dist;
        }
    }
    return minDist;
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaProc --
 *
 *      This procedure is called to determine whether a label item lies
 *      entirely inside, entirely outside, or overlapping a given
 *      rectangle.
 *
 * Results:
 *      Returns -1 if the item is entirely outside the region given, 0 if
 *      it overlaps, and 1 if the item is entirely inside the given region.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
AreaProc(
    Tk_Canvas canvas,                   /* Canvas containing the item. */
    Tk_Item *itemPtr,                   /* Label item to check. */
    double area[])                       /* Array of 4 values representing
                                         * the opposite two corners in
                                         * canvas coordinates (x1, y1, x2,
                                         * y2) of the area to test.  */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;

    if ((labelPtr->state == TK_STATE_DISABLED) ||
        (labelPtr->state == TK_STATE_HIDDEN)) {
        return -1;
    }
    /* Min-max test of two rectangles. */
    if ((area[2] < labelPtr->x1) || (area[0] >= (labelPtr->x2)) ||
        (area[3] < labelPtr->y1) || (area[1] >= (labelPtr->y2))) {
        /* Boxes do not overlap. */
        return -1;                      /* Completely outside. */
    }

    /* If the label is rotated (and it's not orthogonal), see if the point
     * is in the isolateral representing the area of the label. */
    if (labelPtr->angle != 0.0 && labelPtr->angle != 180.0 &&
        labelPtr->angle != 90.0 && labelPtr->angle != 270.0) {
        Region2d region;

        /* Translate the test area to label's bounding box. */
        region.left =   area[0] - labelPtr->x1;
        region.top =    area[1] - labelPtr->y1;
        region.right =  area[2] - labelPtr->x1;
        region.bottom = area[3] - labelPtr->y1;

        /*  
         * First check if the polygon (outline of the label) overlaps the
         * region.  If it doesn't, that means the label is completely
         * outside of the region.
         */
        if (!Blt_PolygonInRegion(labelPtr->outlinePts, 5, &region, TRUE)) {
            return -1;                   /* Outside. */
        }
        /* Test again checking if the polygon is completely enclosed in the
         * region. */
        return Blt_PolygonInRegion(labelPtr->outlinePts, 5, &region, FALSE);
    } 
    /* Simpler test of unrotated label. */
    if ((labelPtr->x1 >= area[0]) && ((labelPtr->x2) < area[2]) && 
        (labelPtr->y1 >= area[1]) && ((labelPtr->y2) < area[3])) {
        return 1;                       /* Completely inside. */
    }
    return 0;                           /* Overlaps. */
}

INLINE static int
ScaleToInteger(int coord, double origin, double scale)
{
    double scaledCoord;

    scaledCoord = origin + scale * (coord - origin);
    return ROUND(scaledCoord);
}
    
INLINE static double 
ScaleToDouble(double coord, double origin, double scale)
{
    return (origin + scale * (coord - origin));
}

/*
 *---------------------------------------------------------------------------
 *
 * ScaleProc --
 *
 *      This procedure is invoked to rescale a label item.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      The item referred to by labelPtr is rescaled so that the
 *      following transformation is applied to all point coordinates:
 *              x' = x0 + xs*(x-x0)
 *              y' = y0 + ys*(y-y0)
 *
 *---------------------------------------------------------------------------
 */
static void
ScaleProc(
    Tk_Canvas canvas,                   /* Canvas containing rectangle. */
    Tk_Item *itemPtr,                   /* Label item to be scaled. */
    double xOrigin, double yOrigin,     /* Origin wrt scale rect. */
    double xScale, double yScale)
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    double scale;
    
    scale = xScale;
    if (xScale != yScale) {
        Blt_Warn("Canvas label can't be scaled asymetrically. Picking smaller scale\n:");
        scale = MIN(xScale, yScale);
    }

    /* Bounding box of the rotated label. */
    labelPtr->x1 = ScaleToDouble(labelPtr->x1, xOrigin, scale);
    labelPtr->y1 = ScaleToDouble(labelPtr->y1, yOrigin, scale);
    labelPtr->x2 = ScaleToDouble(labelPtr->x2, xOrigin, scale);
    labelPtr->y2 = ScaleToDouble(labelPtr->y2, yOrigin, scale);

    /* Unrotated area of the label. Used to calculate scale of font. */
    labelPtr->ux1 = ScaleToDouble(labelPtr->ux1, xOrigin, scale);
    labelPtr->uy1 = ScaleToDouble(labelPtr->uy1, yOrigin, scale);
    labelPtr->ux2 = ScaleToDouble(labelPtr->ux2, xOrigin, scale);
    labelPtr->uy2 = ScaleToDouble(labelPtr->uy2, yOrigin, scale);

    /* Visable area of the label item. */
    labelPtr->header.x1=ScaleToInteger(labelPtr->header.x1, xOrigin, scale)-1;
    labelPtr->header.y1=ScaleToInteger(labelPtr->header.y1, yOrigin, scale)-1;
    labelPtr->header.x2=ScaleToInteger(labelPtr->header.x2, xOrigin, scale)+1;
    labelPtr->header.y2=ScaleToInteger(labelPtr->header.y2, yOrigin, scale)+1;

    labelPtr->flags |= GEOMETRY;
}

/*
 *---------------------------------------------------------------------------
 *
 * TranslateProc --
 *
 *      This procedure is called to move an item by a given amount.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      The position of the item is offset by (dx, dy), and the bounding box
 *      is updated in the generic part of the item structure.
 *
 *---------------------------------------------------------------------------
 */
static void
TranslateProc(
    Tk_Canvas canvas,                   /* Canvas containing item. */
    Tk_Item *itemPtr,                   /* Item that is being moved. */
    double dx, double dy)               /* Amount by which item is to be
                                         * moved. */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    
    /* Move the item by adjusting the translated anchor. */
    labelPtr->x1 += dx;
    labelPtr->y1 += dy;
    labelPtr->x2 += dx;
    labelPtr->y2 += dy;

    labelPtr->ux1 += dx;
    labelPtr->uy1 += dy;
    labelPtr->ux2 += dx;
    labelPtr->uy2 += dy;

    /* Translate from world coordinates to drawable coordinates. */
    labelPtr->header.x1 += dx;
    labelPtr->header.x2 += dx;
    labelPtr->header.y1 += dy;
    labelPtr->header.y2 += dy;
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawProc --
 *
 *      This procedure is invoked to draw the label item in a given
 *      drawable.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      ItemPtr is drawn in drawable using the transformation information in
 *      canvas.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawProc(
    Tk_Canvas canvas,                   /* Canvas that contains item. */
    Tk_Item *itemPtr,                   /* Item to be displayed. */
    Display *display,                   /* Display on which to draw item. */
    Drawable drawable,                  /* Pixmap or window in which to
                                         * draw item. */
    int rx, int ry, 
    int rw, int rh)                     /* Describes region of canvas that
                                         * must be redisplayed. */
{
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    Tk_Window tkwin;
    short int x, y;
    StateAttributes *attrPtr;

#if DEBUG
    fprintf(stderr, "Enter DrawProc region x=%d, y=%d, w=%d h=%d\n",
            rx, ry, rw, rh);
#endif
    if (labelPtr->state == TK_STATE_HIDDEN) {
#if DEBUG
        fprintf(stderr, "item is hidden\n");
#endif
        return;                         /* Item is hidden. */
    }
    if (labelPtr->flags & GEOMETRY) {
        ComputeGeometry(labelPtr);
    }
    /* Convert anchor from world coordinates to screen. */
    Tk_CanvasDrawableCoords(canvas, labelPtr->x1, labelPtr->y1, &x, &y);
    MapLabel(canvas, labelPtr);

    tkwin = Tk_CanvasTkwin(canvas);

    attrPtr = GetStateAttributes(labelPtr);
    assert(attrPtr != NULL);    
    if (attrPtr->brush != NULL) {       /* Filled rectangle or isolateral. */
        FillBackground(canvas, drawable, labelPtr, attrPtr);
    }
    if (attrPtr->lineWidth > 0) {      /* Outline */
        if (labelPtr->flags & ORTHOGONAL) {
            short int x2, y2;

            Tk_CanvasDrawableCoords(canvas, labelPtr->x2, labelPtr->y2,
                                    &x2, &y2);
            XDrawRectangle(display, drawable, attrPtr->labelGC->gc, x, y, 
                           x2 - x, y2 - y);
        } else {
            XDrawLines(display, drawable, attrPtr->labelGC->gc,
                        labelPtr->points, 5, CoordModeOrigin);
        }
    }
    /* Text itself */
    if ((labelPtr->layoutPtr != NULL) && (labelPtr->flags & DISPLAY_TEXT)) {
        Blt_Font font;
        TkRegion clipRegion;

        font = (labelPtr->scaledFont) ?
            labelPtr->scaledFont : labelPtr->baseFont;
        clipRegion = GetClipRegion(canvas, labelPtr);
        if (clipRegion != None) {
            Blt_Font_SetClipRegion(font, clipRegion);
        }
        XSetFont(display, attrPtr->labelGC->gc, Blt_Font_Id(font));
        Blt_DrawLayout(tkwin, drawable, attrPtr->labelGC->gc, font,
                       Tk_Depth(tkwin), labelPtr->angle,
                       labelPtr->textX, labelPtr->textY,
                       labelPtr->layoutPtr, -1);
        if (clipRegion != None) {
            Blt_Font_SetClipRegion(font, None);
            TkDestroyRegion(clipRegion);
        }
    }
}

static void
GetPostScriptTextOffsets(double cw, double ch, double tw, double th,
                         LabelItem *labelPtr, double *xOffsetPtr,
                         double *yOffsetPtr)
{
    double xOffset, yOffset;
    StateAttributes *attrPtr;
    double lw2;

    attrPtr = GetStateAttributes(labelPtr);
    lw2 = attrPtr->lineWidth * 0.5;
    xOffset = yOffset = 0.0;
    if (cw > tw) {
        switch (labelPtr->textAnchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_W:
        case TK_ANCHOR_SW:
            xOffset = labelPtr->xPad.side1 + lw2;
            break;
        case TK_ANCHOR_N:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_S:
            xOffset = (cw - tw) * 0.5;
            break;
        case TK_ANCHOR_NE:
        case TK_ANCHOR_E:
        case TK_ANCHOR_SE:
            xOffset = cw - tw - labelPtr->xPad.side2 - lw2;
            break;
        }
    }
    if (ch > th) {
        switch (labelPtr->textAnchor) {
        case TK_ANCHOR_NW:
        case TK_ANCHOR_N:
        case TK_ANCHOR_NE:
            yOffset = ch - th - labelPtr->yPad.side2 - lw2;
            break;
        case TK_ANCHOR_W:
        case TK_ANCHOR_CENTER:
        case TK_ANCHOR_E:
            yOffset = (ch - th) * 0.5;
            break;
        case TK_ANCHOR_SW:
        case TK_ANCHOR_S:
        case TK_ANCHOR_SE:
            yOffset = labelPtr->yPad.side1 + lw2;
            break;
        }
    }
    *xOffsetPtr = xOffset;
    *yOffsetPtr = yOffset;
}

static void
SetPostScriptFont(Blt_Ps ps, Blt_Font font)
{
    const char *family;
    
    family = Blt_Afm_GetPostscriptFamily(Blt_Font_Family(font));
    if (family != NULL) {
        Tcl_DString ds;
        double pointSize;
        
        Tcl_DStringInit(&ds);
        pointSize = (double)Blt_Font_PostscriptName(font, &ds);
        pointSize = Blt_Font_PixelSize(font);
        Blt_Ps_Format(ps, "/%s findfont %g scalefont ISOEncode setfont\n",
                      Tcl_DStringValue(&ds), pointSize);
        Tcl_DStringFree(&ds);
    } else {
        Blt_Ps_Format(ps,
                      "/Helvetica findfont %g scalefont ISOEncode setfont\n",
                      Blt_Font_PixelSize(font));
    }
}

static void
TextLayoutToPostScript(Blt_Ps ps, TextLayout *layoutPtr, double fs)
{
    int i;

    Blt_Ps_Format(ps, "%g %g scale\n", fs, fs);
#ifdef notdef
    Blt_Ps_Rectangle(ps, 0, 0, layoutPtr->width, layoutPtr->height);
    Blt_Ps_Format(ps, "0 setlinewidth\n");
    Blt_Ps_Format(ps, "stroke\n");
#endif
   for (i = 0; i < layoutPtr->numFragments; i++) {
        TextFragment *fragPtr;
        
        fragPtr = layoutPtr->fragments + i;
        if (fragPtr->numBytes > 0) {
            Blt_Ps_Format(ps,
                          "%g %g moveto\n",
                          fragPtr->x, layoutPtr->height-fragPtr->y);
            Blt_Ps_TextString(ps, fragPtr->text, fragPtr->numBytes);
            Blt_Ps_Append(ps, " show\n");
        }
    }
}  

/*
 *---------------------------------------------------------------------------
 *
 * PrintProc --
 *
 *      This procedure is called to generate PostScript for label items.
 *
 * Results:
 *      The return value is a standard TCL result.  If an error occurs in
 *      generating PostScript then an error message is left in interp->result,
 *      replacing whatever used to be there.  If no errors occur, then
 *      PostScript output for the item is appended to the interpreter result.
 *
 * Notes:
 *      The size of text item and and canvas label won't match in
 *      PostScript output (although they will match on the screen). This is
 *      because the text item uses the point size of the X11 font rather
 *      than the pixel size. Unless you happen to be on a 72 dpi display,
 *      the scale of text item won't match other canvas items. There's no
 *      point in replicating the text item scaling here.
 *
 *---------------------------------------------------------------------------
 */

static int
PrintProc(
    Tcl_Interp *interp,                 /* Interpreter to hold generated
                                         * PostScript or reports errors back
                                         * to. */
    Tk_Canvas canvas,                   /* Information about overall
                                         * canvas. */
    Tk_Item *itemPtr,                   /* Label item. */
    int prepass)                        /* If 1, this is a prepass to collect
                                         * font information; 0 means final *
                                         * PostScript is being created. */
{
    Blt_Ps ps;
    Blt_DBuffer dbuffer;
    LabelItem *labelPtr = (LabelItem *)itemPtr;
    Point2d center, p;
    Page page;
    StateAttributes *attrPtr;
    TextLayout *layoutPtr;
    double xOffset, yOffset;
    double rw, rh, tw, th, iw, ih, xs, ys, fs;
    
#ifdef notdef
    fprintf(stderr, "Enter PrintProc label=%s prepass=%d\n",  
            labelPtr->text, prepass);
#endif
    if ((labelPtr->state == TK_STATE_DISABLED) ||
        (labelPtr->state == TK_STATE_HIDDEN)) {
        return TCL_OK;
    }
    attrPtr = GetStateAttributes(labelPtr);
    memset(&page, 0, sizeof(page));
    dbuffer = Blt_DBuffer_Create();
    ps = Blt_Ps_Create(interp, &page, dbuffer);

    /* Current size of item on screen. */
    iw = labelPtr->ux2 - labelPtr->ux1;
    ih = labelPtr->uy2 - labelPtr->uy1;

    tw = iw - PADDING(labelPtr->xPad) - attrPtr->lineWidth;
    th = ih - PADDING(labelPtr->yPad) - attrPtr->lineWidth;

    /* This is the current scale of the label. */
    xs = tw / (double)labelPtr->baseTextWidth;
    ys = th / (double)labelPtr->baseTextHeight;

    if (labelPtr->scaleToFit) {
        fs = MIN(xs,ys);
        if (labelPtr->maxFontSize > 0) {
            double newFontSize;

            newFontSize = labelPtr->basePointSize * fs;
            if (newFontSize > labelPtr->maxFontSize) {
                fs = (double)labelPtr->maxFontSize /
                    (double)labelPtr->basePointSize;
            }
        }
    } else {
        fs = 1.0;
    }

    /* Get center of the label on the PostScript page. */
    Blt_GetBoundingBox(iw, ih, labelPtr->angle, &rw, &rh, NULL);
    p = Blt_AnchorPoint(labelPtr->ux1, labelPtr->uy1, rw, rh, labelPtr->anchor);
    center.x = p.x + (rw * 0.5);
    center.y = p.y + (rh * 0.5);
    center.y = Tk_CanvasPsY(labelPtr->canvas, center.y);

    /* Recompute the text layout (unscaled and unrotated) using AFM */
    if (labelPtr->numBytes == 0) {
        tw = labelPtr->reqWidth;
        th = labelPtr->reqHeight;
        layoutPtr = NULL;
    } else {
        TextStyle ts;
        int xdpi, ydpi;
        Blt_FontMetrics fm;
        
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, labelPtr->baseFont);
        Blt_Ts_SetJustify(ts, labelPtr->justify);
        Blt_Ps_SetPrinting(ps, TRUE);
        Blt_ScreenDPI(Tk_CanvasTkwin(labelPtr->canvas), &xdpi, &ydpi);
        Blt_Afm_SetDotsPerInch(interp, xdpi);
        Blt_Afm_GetMetrics(labelPtr->baseFont, &fm);
        layoutPtr = Blt_Ts_CreateLayout(labelPtr->text, labelPtr->numBytes,
                                        &ts);
        Blt_Ps_SetPrinting(ps, FALSE);
        Blt_Afm_SetDotsPerInch(interp, 300);
        
        tw = layoutPtr->width;
        th = layoutPtr->height;
    }

    tw = layoutPtr->width * fs;
    th = layoutPtr->height * fs;

    GetPostScriptTextOffsets(iw, ih, tw, th, labelPtr, &xOffset, &yOffset);

#ifdef notdef
    SetCenterAnchor(layoutPtr);
#endif
    
    Blt_Ps_Format(ps,
                  "%% Label item\n"
                  "%g %g translate\n"
                  "%g rotate\n"
                  "%g %g translate\n",
                  center.x, center.y,
                  labelPtr->angle,
                  -iw*0.5, -ih*0.5);

    Blt_Ps_Rectangle(ps, 0, 0, iw, ih);
    Blt_Ps_Append(ps, "clip\n");

    if (attrPtr->fillColor != NULL) {
        Blt_Ps_XSetBackground(ps, attrPtr->fillColor);
        Blt_Ps_Append(ps, 
                      "gsave fill grestore\n");
    }
    if (attrPtr->lineWidth > 0) {
        Blt_Ps_XSetForeground(ps, attrPtr->outlineColor);
        Blt_Ps_XSetLineWidth(ps, attrPtr->lineWidth);
        if (attrPtr->dashes > 0) {
            /* Dashes only allows 1 value. why? */
            Blt_Ps_Format(ps,
                          "  [%d] 0 setdash\n",
                          attrPtr->dashes);
        }
        Blt_Ps_Append(ps, 
                      "gsave stroke grestore\n");
    }
    if (layoutPtr != NULL) {
        if (labelPtr->flags & DISPLAY_TEXT) {
            Blt_Ps_XSetForeground(ps, attrPtr->outlineColor);
            SetPostScriptFont(ps, labelPtr->baseFont);
            Blt_Ps_Format(ps,
 "%% fs=%g tw=%g th=%g iw=%g ih=%g xoff=%g yoff=%g rw=%g rh=%g tw0=%g th0=%g\n",
                          fs, tw, th, iw, ih, xOffset, yOffset, rw, rh,
                           layoutPtr->width, layoutPtr->height);
            Blt_Ps_Format(ps,
                          "%% Label text\n"
                          "%g %g translate\n",
                          xOffset, yOffset);
            TextLayoutToPostScript(ps, layoutPtr, fs);
        }
        Blt_Free(layoutPtr);

    }
    Tcl_AppendResult(interp, Blt_Ps_GetString(ps), (char *)NULL);
    Blt_DBuffer_Destroy(dbuffer);
    Blt_Ps_Free(ps);
    return TCL_OK;
}


/*
 * The structures below defines the label item type in terms of procedures
 * that can be invoked by generic item code.
 */
static Tk_ItemType itemType = {
    (char *)"label",                    /* name */
    sizeof(LabelItem),                  /* itemSize */
    CreateProc,         
    configSpecs,                        /* configSpecs */
    ConfigureProc,      
    CoordsProc,
    DeleteProc,
    DrawProc,
    0,                                  /* alwaysRedraw */
    PointProc,
    AreaProc,
    PrintProc,
    ScaleProc,
    TranslateProc,
    (Tk_ItemIndexProc *)NULL,           /* Chararcter index proc */
    (Tk_ItemCursorProc *)NULL,          /* Set text cursor */
    (Tk_ItemSelectionProc *)NULL,       /* Get selection */
    (Tk_ItemInsertProc *)NULL,          /* Insert text. */
    (Tk_ItemDCharsProc *)NULL,          /* Delete characters */
    (Tk_ItemType *)NULL                 /* nextPtr */
};

/*ARGSUSED*/
void
Blt_RegisterCanvasLabelItem(void)
{
    Tk_CreateItemType(&itemType);
    /* Initialize custom canvas option routines. */
    tagsOption.parseProc = Tk_CanvasTagsParseProc;
    tagsOption.printProc = Tk_CanvasTagsPrintProc;
}

