/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltUnixFont.c --
 *
 * This module implements freetype (Xft) and Tk fonts for the BLT toolkit.
 * 
 * The Blt_Font is a wrapper around the existing Tk font structure, adding
 * Freetype fonts (via the XRender extension).  The original Tk font
 * procedures act as a fallback if a suitable Xft enabled server can't be
 * found.
 *
 * Copyright 2015 George A. Howlett. All rights reserved.  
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

#define BUILD_BLT_TK_PROCS 1
#include "bltInt.h"

#ifdef HAVE_CTYPE_H
  #include <ctype.h>
#endif /* HAVE_CTYPE_H */

#include <X11/Xutil.h>

#ifdef HAVE_LIBXFT
  #include <ft2build.h>
  #include FT_FREETYPE_H
  #ifndef TT_CONFIG_OPTION_SUBPIXEL_HINTING
    #define TT_CONFIG_OPTION_SUBPIXEL_HINTING 0
  #endif 
  #include <X11/Xft/Xft.h>
#endif  /* HAVE_LIBXFT */

#include "bltAlloc.h"
#include "bltMath.h"
#include "bltString.h"
#include <bltHash.h>
#include "tkDisplay.h"
#include "tkFont.h"
#include "bltFont.h"
#include "bltAfm.h"

#undef isspace

/*
 * This module provides antialiased fonts via Freetype as now does Tk 8.5.
 * This version also includes rotated fonts. Font face matching is done 
 * per character hopefully there won't be lots of faces rotated for each
 * font.  
 *
 * Font rotation is done via the freetype font matrix for outline fonts.
 * For bitmap fonts we fall back on drawing the text into a bitmap and
 * rotate the bitmap.  This requires depth-aware versions of Tk_DrawChars,
 * since Xft is drawing into a drawable of a different depth (depth is 1).
 * 
 * This also implements font scaling routines to be called by C code
 */
 
#define DEBUG_FONT_SELECTION    0
#define DEBUG_FONT_SELECTION2   0

typedef struct _Blt_Font _Blt_Font;

enum FontsetTypes { 
    FONTSET_UNKNOWN,                    /* Unknown font type. */
    FONTSET_TK,                         /* Normal Tk font. */
    FONTSET_FREETYPE                    /* Freetype font. */
};

#ifndef HAVE_LIBXFT
#define FC_WEIGHT_THIN              0
#define FC_WEIGHT_EXTRALIGHT        40
#define FC_WEIGHT_ULTRALIGHT        FC_WEIGHT_EXTRALIGHT
#define FC_WEIGHT_LIGHT             50
#define FC_WEIGHT_BOOK              75
#define FC_WEIGHT_REGULAR           80
#define FC_WEIGHT_NORMAL            FC_WEIGHT_REGULAR
#define FC_WEIGHT_MEDIUM            100
#define FC_WEIGHT_DEMIBOLD          180
#define FC_WEIGHT_SEMIBOLD          FC_WEIGHT_DEMIBOLD
#define FC_WEIGHT_BOLD              200
#define FC_WEIGHT_EXTRABOLD         205
#define FC_WEIGHT_ULTRABOLD         FC_WEIGHT_EXTRABOLD
#define FC_WEIGHT_BLACK             210
#define FC_WEIGHT_HEAVY             FC_WEIGHT_BLACK
#define FC_WEIGHT_EXTRABLACK        215
#define FC_WEIGHT_ULTRABLACK        FC_WEIGHT_EXTRABLACK

#define FC_SLANT_ROMAN              0
#define FC_SLANT_ITALIC             100
#define FC_SLANT_OBLIQUE            110

#define FC_WIDTH_ULTRACONDENSED     50
#define FC_WIDTH_EXTRACONDENSED     63
#define FC_WIDTH_CONDENSED          75
#define FC_WIDTH_SEMICONDENSED      87
#define FC_WIDTH_NORMAL             100
#define FC_WIDTH_SEMIEXPANDED       113
#define FC_WIDTH_EXPANDED           125
#define FC_WIDTH_EXTRAEXPANDED      150
#define FC_WIDTH_ULTRAEXPANDED      200

#define FC_PROPORTIONAL             0
#define FC_DUAL                     90
#define FC_MONO                     100
#define FC_CHARCELL                 110

#define FC_ANTIALIAS        "antialias"         /* Bool (depends) */
#define FC_AUTOHINT         "autohint"          /* Bool (false) */
#define FC_DECORATIVE       "decorative"        /* Bool  */
#define FC_EMBEDDED_BITMAP  "embeddedbitmap"    /* Bool  */
#define FC_EMBOLDEN         "embolden"          /* Bool */
#define FC_FAMILY           "family"            /* String */
#define FC_GLOBAL_ADVANCE   "globaladvance"     /* Bool (true) */
#define FC_HINTING          "hinting"           /* Bool (true) */
#define FC_MINSPACE         "minspace"          /* Bool */
#define FC_OUTLINE          "outline"           /* Bool */
#define FC_SCALABLE         "scalable"          /* Bool */
#define FC_SIZE             "size"              /* Double */
#define FC_SLANT            "slant"             /* Int */
#define FC_SPACING          "spacing"           /* Int */
#define FC_STYLE            "style"             /* String */
#define FC_VERTICAL_LAYOUT  "verticallayout"    /* Bool (false) */
#define FC_WEIGHT           "weight"            /* Int */
#define FC_WIDTH            "width"             /* Int */

#endif

#ifndef FC_WEIGHT_EXTRABLACK
#define FC_WEIGHT_EXTRABLACK        215
#define FC_WEIGHT_ULTRABLACK        FC_WEIGHT_EXTRABLACK
#endif

#define FONT_THREAD_KEY "BLT Font Command Interface"


typedef struct {
    const char *family;
    const char *weight;
    const char *slant;
    const char *width;
    const char *spacing;
    int size;                        /* If negative, pixels, else points */
} tkFontPattern;

typedef struct {
    const char *name;
    int minChars;
    int type;
    int value;
    const char *oldvalue;
} FontSpec;

enum specIds {
    FT_UNDERLINE,
    FT_HINT_STYLE,
    FT_OVERSTRIKE,
    FT_RGBA,
    FT_SLANT,
    FT_SPACING,
    FT_UNKNOWN,
    FT_WEIGHT,
    FT_WIDTH
};

static const char *specNames[] = {
    "unknown",
    FC_HINT_STYLE,
    "overstrike",
    FC_RGBA,
    FC_SLANT,
    FC_SPACING,
    "underline",
    FC_WEIGHT,
    FC_WIDTH
};

static FontSpec fontSpecs[] = {
    { "black",        2, FT_WEIGHT,  FC_WEIGHT_BLACK,     "*"},
    { "bold",         3, FT_WEIGHT,  FC_WEIGHT_BOLD,      "bold"},
    { "book",         3, FT_WEIGHT,  FC_WEIGHT_MEDIUM,    "medium"},
    { "charcell",     2, FT_SPACING, FC_CHARCELL,         "c"},
    { "condensed",    2, FT_WIDTH,   FC_WIDTH_CONDENSED,"condensed"},
    { "demi",         4, FT_WEIGHT,  FC_WEIGHT_BOLD,      "semi"},
    { "demibold",     5, FT_WEIGHT,  FC_WEIGHT_DEMIBOLD,"semibold"},
    { "dual",         2, FT_SPACING, FC_DUAL,             "*"},
    { "i",            1, FT_SLANT,   FC_SLANT_ITALIC,     "i"},
    { "italic",       2, FT_SLANT,   FC_SLANT_ITALIC,     "i"},
    { "light",        1, FT_WEIGHT,  FC_WEIGHT_LIGHT,     "light"},
    { "medium",       2, FT_WEIGHT,  FC_WEIGHT_MEDIUM,    "medium"},
    { "mono",         2, FT_SPACING, FC_MONO,             "m"},
    { "normal",       1, FT_WIDTH,   FC_WIDTH_NORMAL,     "normal"},
    { "o",            1, FT_SLANT,   FC_SLANT_OBLIQUE,    "o"},
    { "obilque",      2, FT_SLANT,   FC_SLANT_OBLIQUE,    "o"},
    { "overstrike",   2, FT_OVERSTRIKE, 0,                "*"},
    { "proportional", 1, FT_SPACING, FC_PROPORTIONAL,     "p"},
    { "r",            1, FT_SLANT,   FC_SLANT_ROMAN,      "r"},
    { "roman",        2, FT_SLANT,   FC_SLANT_ROMAN,      "r"},
    { "semibold",     5, FT_WEIGHT,  FC_WEIGHT_DEMIBOLD,  "semibold"},
    { "semicondensed",5, FT_WIDTH,   FC_WIDTH_SEMICONDENSED,  "semicondensed"},
    { "underline",    1, FT_UNDERLINE, 0,                   "*"},
};
static int numFontSpecs = sizeof(fontSpecs) / sizeof(FontSpec);

static FontSpec weightSpecs[] ={
    { "black",          2, FT_WEIGHT, FC_WEIGHT_BLACK,      "bold"},
    { "bold",           3, FT_WEIGHT, FC_WEIGHT_BOLD,       "bold"},
    { "book",           3, FT_WEIGHT, FC_WEIGHT_MEDIUM,     "*"},
    { "demi",           4, FT_WEIGHT, FC_WEIGHT_BOLD,       "*"},
    { "demibold",       5, FT_WEIGHT, FC_WEIGHT_DEMIBOLD,   "*"},
    { "extrablack",     6, FT_WEIGHT, FC_WEIGHT_EXTRABLACK, "*"},
    { "extralight",     6, FT_WEIGHT, FC_WEIGHT_EXTRALIGHT, "*"},
    { "heavy",          1, FT_WEIGHT, FC_WEIGHT_HEAVY,      "*"},
    { "light",          1, FT_WEIGHT, FC_WEIGHT_LIGHT,      "light"},
    { "medium",         1, FT_WEIGHT, FC_WEIGHT_MEDIUM,     "medium"},
    { "normal",         1, FT_WEIGHT, FC_WEIGHT_MEDIUM,     "normal"},
    { "regular",        1, FT_WEIGHT, FC_WEIGHT_REGULAR,    "medium"},
    { "semibold",       1, FT_WEIGHT, FC_WEIGHT_SEMIBOLD,   "semibold"},
    { "thin",           1, FT_WEIGHT, FC_WEIGHT_THIN,       "thin"},
    { "ultrablack",     7, FT_WEIGHT, FC_WEIGHT_ULTRABLACK, "*"},
    { "ultrabold",      7, FT_WEIGHT, FC_WEIGHT_ULTRABOLD,  "*"},
    { "ultralight",     6, FT_WEIGHT, FC_WEIGHT_ULTRALIGHT, "*"},
};
static int numWeightSpecs = sizeof(weightSpecs) / sizeof(FontSpec);

static FontSpec slantSpecs[] ={
    { "i",              1, FT_SLANT, FC_SLANT_ITALIC,   "i"},
    { "italic",         2, FT_SLANT, FC_SLANT_ITALIC,   "i"},
    { "o",              1, FT_SLANT, FC_SLANT_OBLIQUE,  "o"},
    { "obilque",        3, FT_SLANT, FC_SLANT_OBLIQUE,  "o"},
    { "r",              1, FT_SLANT, FC_SLANT_ROMAN,    "r"},
    { "roman",          2, FT_SLANT, FC_SLANT_ROMAN,    "r"},
};
static int numSlantSpecs = sizeof(slantSpecs) / sizeof(FontSpec);

static FontSpec widthSpecs[] ={
    { "condensed",      1, FT_WIDTH, FC_WIDTH_CONDENSED,      "condensed"},
    { "expanded",       3, FT_WIDTH, FC_WIDTH_EXPANDED,       "*"},
    { "extracondensed", 6, FT_WIDTH, FC_WIDTH_EXTRACONDENSED, "*"},
    { "extraexpanded",  6, FT_WIDTH, FC_WIDTH_EXTRAEXPANDED,  "*"},
    { "narrow",         2, FT_WIDTH, FC_WIDTH_CONDENSED,      "narrow"},
    { "normal",         2, FT_WIDTH, FC_WIDTH_NORMAL,         "normal"},
    { "semicondensed",  5, FT_WIDTH, FC_WIDTH_SEMICONDENSED,  "semicondensed"},
    { "semiexpanded",   5, FT_WIDTH, FC_WIDTH_SEMIEXPANDED,   "*"},
    { "ultracondensed", 6, FT_WIDTH, FC_WIDTH_ULTRACONDENSED, "*"},
    { "ultraexpanded",  6, FT_WIDTH, FC_WIDTH_ULTRAEXPANDED,  "*"},
};
static int numWidthSpecs = sizeof(widthSpecs) / sizeof(FontSpec);

static FontSpec spacingSpecs[] = {
    { "charcell",     2, FT_SPACING, FC_CHARCELL,         "c"},
    { "dual",         2, FT_SPACING, FC_DUAL,             "*"},
    { "mono",         2, FT_SPACING, FC_MONO,             "m"},
    { "proportional", 1, FT_SPACING, FC_PROPORTIONAL,     "p"},
};
static int numSpacingSpecs = sizeof(spacingSpecs) / sizeof(FontSpec);

#ifdef notdef
static FontSpec boolSpecs[] ={
    { "antialias",      1, FC_ANTIALIAS,        },
    { "decorative",     1, FC_DECORATIVE,       },
    { "embeddedbitmap", 4, FC_EMBEDDED_BITMAP,  },
    { "embolden",       4, FC_EMBOLDEN,         },
    { "globaladvance",  1, FC_GLOBAL_ADVANCE,   },
    { "hinting",        1, FC_HINTING,          },
    { "minspace",       1, FC_MINSPACE,         },
    { "outline",        1, FC_OUTLINE,          },
    { "scalable",       1, FC_SCALABLE,         },
    { "verticallayout", 1, FC_VERTICAL_LAYOUT,  },
};
static int numBoolSpecs = sizeof(boolSpecs) / sizeof(FontSpec);
#endif

enum XLFDFields { 
    XLFD_FOUNDRY, 
    XLFD_FAMILY, 
    XLFD_WEIGHT, 
    XLFD_SLANT, 
    XLFD_SETWIDTH, 
    XLFD_ADD_STYLE, 
    XLFD_PIXEL_SIZE,
    XLFD_POINT_SIZE, 
    XLFD_RESOLUTION_X, 
    XLFD_RESOLUTION_Y,
    XLFD_SPACING, 
    XLFD_AVERAGE_WIDTH, 
    XLFD_CHARSET,
    XLFD_NUMFIELDS
};

typedef struct {
    const char *name, *aliases[10];
} FontAlias;

static FontAlias xlfdFontAliases[] = {
    { "math",           { "arial", "courier" }},
    { "serif",          { "bitstream vera serif", "times" }},
    { "sans serif",     { "bitstream vera sans", "helvetica" }},
    { "monospace",      { "bitstream vera sans mono", "courier" }},
    { NULL }
};

static void TkFont_GetFamilies(Tk_Window tkwin, Blt_HashTable *tablePtr);

#ifdef HAVE_LIBXFT
static void FreeTypeFont_GetFamilies(Tk_Window tkwin, Blt_HashTable *tablePtr);

static FontAlias xftFontAliases[] = {
    { "math",       { "arial", "dejavu sans", "nimbus sans l", "courier"}},
    { "serif",      { "bitstream vera serif", "dejavu serif", "times new roman",
            "nimbus roman no9 l" "times" 
    }},
    { "sans serif", {
            "bitstream vera sans",
            "arial",
            "dejavu sans",
            "nimbus sans l",
            "helvetica" }},
    { "monospace",  {
            "bitstream vera sans mono",
            "dejavu sans mono",
            "courier new",
            "nimbus mono l",
            "liberation mono",
            "courier" }},
    { "symbol",     { "standard symbols l", "symbol" }},
    { NULL }
};

static int
IsXRenderAvailable(Tk_Window tkwin)
{
    static int isXRenderAvail = -1;

    if (isXRenderAvail < 0) {
        isXRenderAvail = FALSE;
#ifdef notdef
        {
            int event, error;

            if (!XRenderQueryExtension(Tk_Display(tkwin), &event, &error)) {
                return FALSE;
            }
            if (XRenderFindVisualFormat(Tk_Display(tkwin), Tk_Visual(tkwin)) 
                == 0) {
                return FALSE;
            }
        }
#endif
        isXRenderAvail = TRUE;
    }
    return isXRenderAvail;
}
#endif

static int
PointsToPixels(Tk_Window tkwin, double size)
{
    double d;

    if (size < 0) {
        return (int)(-size);
    }
    d = size * 25.4 / 72.0;
    d *= WidthOfScreen(Tk_Screen(tkwin));
    d /= WidthMMOfScreen(Tk_Screen(tkwin));
    return (int)d;
}

static double
PixelsToPoints(Tk_Window tkwin, int size)
{
    double d;

    if (size >= 0) {
        return size;
    }
    d = -size * 72.0 / 25.4;
    d *= WidthMMOfScreen(Tk_Screen(tkwin));
    d /= WidthOfScreen(Tk_Screen(tkwin));
    return d;
}

static void
ParseXLFD(const char *fontName, int *argcPtr, char ***argvPtr)
{
    char *p, *pend, *desc, *buf;
    size_t arrayLen, stringLen;
    int count;
    char **field;

    arrayLen = (sizeof(char *) * (XLFD_NUMFIELDS + 1));
    stringLen = strlen(fontName);
    buf = Blt_AssertCalloc(1, arrayLen + stringLen + 1);
    desc = buf + arrayLen;
    strcpy(desc, fontName);
    field = (char **)buf;

    count = 0;
    for (p = desc, pend = p + stringLen; p < pend; p++, count++) {
        char *word;

        field[count] = NULL;
        /* Get the next word, separated by dashes (-). */
        word = p;
        while ((*p != '\0') && (*p != '-')) {
            if (((*p & 0x80) == 0) && Tcl_UniCharIsUpper(UCHAR(*p))) {
                *p = (char)Tcl_UniCharToLower(UCHAR(*p));
            }
            p++;
        }
        if (*p != '\0') {
            *p = '\0';
        }
        if ((word[0] == '\0') || 
            (((word[0] == '*') || (word[0] == '?')) && (word[1] == '\0'))) {
            continue;           /* Field not specified. -- -*- -?- */
        }
        field[count] = word;
    }

    /*
     * An XLFD of the form -adobe-times-medium-r-*-12-*-* is pretty common,
     * but it is (strictly) malformed, because the first * is eliding both
     * the Setwidth and the Addstyle fields. If the Addstyle field is a
     * number, then assume the above incorrect form was used and shift all
     * the rest of the fields right by one, so the number gets interpreted
     * as a pixelsize.  This fix is so that we don't get a million reports
     * that "it works under X (as a native font name), but gives a syntax
     * error under Windows (as a parsed set of attributes)".
     */

    if ((count > XLFD_ADD_STYLE) && (field[XLFD_ADD_STYLE] != NULL)) {
        int dummy;

        if (Tcl_GetInt(NULL, field[XLFD_ADD_STYLE], &dummy) == TCL_OK) {
            int j;
            
            for (j = XLFD_NUMFIELDS - 1; j >= XLFD_ADD_STYLE; j--) {
                field[j + 1] = field[j];
            }
            field[XLFD_ADD_STYLE] = NULL;
            count++;
        }
    }
    *argcPtr = count;
    *argvPtr = field;

    field[XLFD_NUMFIELDS] = NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * SearchForFontSpec --
 *
 *      Performs a binary search on the array of font specification to find
 *      a partial, anchored match for the given option string.
 *
 * Results:
 *      If the string matches unambiguously the index of the specification
 *      in the array is returned.  If the string does not match, even as an
 *      abbreviation, any operation, -1 is returned.  If the string
 *      matches, but ambiguously -2 is returned.
 *
 *---------------------------------------------------------------------------
 */
static int
SearchForFontSpec(FontSpec *table, int numSpecs, const char *string, int length)
{
    char c;
    int high, low;

    low = 0;
    high = numSpecs - 1;
    c = tolower((unsigned char)string[0]);
    if (length < 0) {
        length = strlen(string);
    }
    while (low <= high) {
        FontSpec *sp;
        int compare;
        int median;
        
        median = (low + high) >> 1;
        sp = table + median;

        /* Test the first character */
        compare = c - sp->name[0];
        if (compare == 0) {
            /* Now test the entire string */
            compare = strncasecmp(string, sp->name, length);
            if (compare == 0) {
                if ((int)length < sp->minChars) {
                    return -2;          /* Ambiguous spec name */
                }
            }
        }
        if (compare < 0) {
            high = median - 1;
        } else if (compare > 0) {
            low = median + 1;
        } else {
            return median;              /* Spec found. */
        }
    }
    return -1;                          /* Can't find spec */
}

static FontSpec *
FindSpec(Tcl_Interp *interp, FontSpec *tablePtr, int numSpecs,
         const char *string, int length)
{
    int n;
    
    n = SearchForFontSpec(tablePtr, numSpecs, string, length);
    if (n < 0) {
        if (n == -1) {
            if (interp != NULL) {
                Tcl_AppendResult(interp, "unknown ",
                        specNames[tablePtr[0].type], " specification \"",
                        string, "\"", (char *)NULL); 
            }
        }
        if (n == -2) {
            if (interp != NULL) {
                Tcl_AppendResult(interp, "ambiguous ",
                        specNames[tablePtr[0].type], " specification \"",
                        string, "\"", (char *)NULL); 
            }
        }
        return NULL;
    }
    return tablePtr + n;
}


static void
MakeAliasTable(Blt_FontInterpData *dataPtr, Tk_Window tkwin)
{
    Blt_HashTable familyTable;
    FontAlias *fp;
    FontAlias *table;

    Blt_InitHashTable(&familyTable, BLT_STRING_KEYS);
#ifdef HAVE_LIBXFT
    if (IsXRenderAvailable(tkwin)) {
        FreeTypeFont_GetFamilies(tkwin, &familyTable);
    } else {
        TkFont_GetFamilies(tkwin, &familyTable);
    }
#else 
    TkFont_GetFamilies(tkwin, &familyTable);
#endif
    Blt_InitHashTable(&dataPtr->aliasTable, BLT_STRING_KEYS);
#ifdef HAVE_LIBXFT
    table = (IsXRenderAvailable(tkwin)) ? xftFontAliases : xlfdFontAliases;
#else 
    table = xlfdFontAliases;
#endif
    for (fp = table; fp->name != NULL; fp++) {
        const char **aliasPtr;
           
        for (aliasPtr = fp->aliases; *aliasPtr != NULL; aliasPtr++) {
            Blt_HashEntry *hPtr;
            const char *aliasName;

            aliasName = *aliasPtr;
            hPtr = Blt_FindHashEntry(&familyTable, aliasName);
            if (hPtr != NULL) {
                int isNew;
                
                hPtr = Blt_CreateHashEntry(&dataPtr->aliasTable, fp->name,
                        &isNew);
                Blt_SetHashValue(hPtr, aliasName);
                break;
            }
        }
    }
    Blt_DeleteHashTable(&familyTable);
}

/*
 *---------------------------------------------------------------------------
 *
 * FontInterpDeleteProc --
 *
 *      This is called when the interpreter registering the "afm" command
 *      is deleted.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Removes the hash table managing all font names.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
FontInterpDeleteProc(ClientData clientData, Tcl_Interp *interp)
{
    Blt_FontInterpData *dataPtr = clientData;

    /* All table instances should already have been destroyed when their
     * respective TCL commands were deleted. */
    Blt_DeleteHashTable(&dataPtr->fontSetTable);
    Blt_DeleteHashTable(&dataPtr->aliasTable);
    Tcl_DeleteAssocData(interp, FONT_THREAD_KEY);
    Blt_Free(dataPtr);
}

/*
 *
 * GetFontInterpData --
 *
 */
static Blt_FontInterpData *
GetFontInterpData(Tcl_Interp *interp)
{
    Blt_FontInterpData *dataPtr;
    Tcl_InterpDeleteProc *proc;

    dataPtr = (Blt_FontInterpData *)
        Tcl_GetAssocData(interp, FONT_THREAD_KEY, &proc);
    if (dataPtr == NULL) {
        dataPtr = Blt_AssertCalloc(1, sizeof(Blt_FontInterpData));
        dataPtr->interp = interp;
        Tcl_SetAssocData(interp, FONT_THREAD_KEY, FontInterpDeleteProc, 
                dataPtr);
        Blt_InitHashTable(&dataPtr->fontSetTable, BLT_STRING_KEYS);
        MakeAliasTable(dataPtr, Tk_MainWindow(interp));
    }
    return dataPtr;
}

static const char *
GetAlias(Tcl_Interp *interp, const char *family)
{
    Blt_HashEntry *hPtr;
    const char *lower;
    Blt_FontInterpData *dataPtr;
    
    dataPtr = GetFontInterpData(interp);
    lower = Blt_AssertStrdup(family);
    Blt_LowerCase((char *)lower);
    hPtr = Blt_FindHashEntry(&dataPtr->aliasTable, lower);
    Blt_Free(lower);
    if (hPtr != NULL) {
        return Blt_GetHashValue(hPtr);
    }
    return family;
}

static Blt_Font_CanRotateProc           TkFont_CanRotateProc;
static Blt_Font_DrawProc                TkFont_DrawProc;
static Blt_Font_DuplicateProc           TkFont_DupProc;
static Blt_Font_FamilyProc              TkFont_FamilyProc;
static Blt_Font_FreeProc                TkFont_FreeProc;
static Blt_Font_GetMetricsProc          TkFont_GetMetricsProc;
static Blt_Font_IdProc                  TkFont_IdProc;
static Blt_Font_MeasureProc             TkFont_MeasureProc;
static Blt_Font_NameProc                TkFont_NameProc;
static Blt_Font_PixelSizeProc           TkFont_PixelSizeProc;
static Blt_Font_PointSizeProc           TkFont_PointSizeProc;
static Blt_Font_PostscriptNameProc      TkFont_PostscriptNameProc;
static Blt_Font_SlantProc               TkFont_SlantProc;
static Blt_Font_TextWidthProc           TkFont_TextWidthProc;
static Blt_Font_UnderlineCharsProc      TkFont_UnderlineCharsProc;
static Blt_Font_WeightProc              TkFont_WeightProc;

static Blt_FontClass tkFontClass = {
    FONTSET_TK,
    "tkfont",
    TkFont_CanRotateProc,                    /* Blt_Font_CanRotateProc */
    TkFont_DrawProc,                         /* Blt_Font_DrawProc */
    TkFont_DupProc,                          /* Blt_Font_DuplicateProc */
    TkFont_FamilyProc,                       /* Blt_Font_FamilyProc */
    TkFont_FreeProc,                         /* Blt_Font_FreeProc */
    TkFont_GetMetricsProc,                   /* Blt_Font_GetMetricsProc */
    TkFont_IdProc,                           /* Blt_Font_IdProc */
    TkFont_MeasureProc,                      /* Blt_Font_MeasureProc */
    TkFont_NameProc,                         /* Blt_Font_NameProc */
    TkFont_PixelSizeProc,                    /* Blt_Font_PixelSizeProc */
    TkFont_PointSizeProc,                    /* Blt_Font_PointSizeProc */
    TkFont_PostscriptNameProc,               /* Blt_Font_PostscriptNameProc */
    TkFont_SlantProc,                        /* Blt_Font_SlantProc */
    TkFont_TextWidthProc,                    /* Blt_Font_TextWidthProc */
    TkFont_UnderlineCharsProc,               /* Blt_Font_UnderlineCharsProc */
    TkFont_WeightProc,                       /* Blt_Font_WeightProc */
};

static tkFontPattern *
TkFont_NewPattern(void)
{
    tkFontPattern *patternPtr;

    patternPtr = Blt_Calloc(1, sizeof(tkFontPattern));
    return patternPtr;
}

static void
TkFont_FreePattern(tkFontPattern *patternPtr)
{
    if (patternPtr->family != NULL) {
        Blt_Free((char *)patternPtr->family);
    }
    Blt_Free(patternPtr);
}


static void
TkFont_GetFamilies(Tk_Window tkwin, Blt_HashTable *tablePtr)
{
    char **list, **np, **nend;
    const char *pat;
    int n;
    
    pat = "-*-*-*-*-*-*-*-*-*-*-*-*-*-*";
    list = XListFonts(Tk_Display(tkwin), pat, 10000, &n);
    for (np = list, nend = np + n; np < nend; np++) {
        Blt_HashEntry *hPtr;
        int isNew;
        char *family, *dash;
        
        /* Parse out the family name. Assume the names are all lower case. */
        dash = strchr(*np+1, '-');
        if (dash == NULL) {
            continue;
        }
        family = dash+1;
        dash = strchr(family, '-');
        if (dash != NULL) {
            *dash = '\0';
        }
        hPtr = Blt_CreateHashEntry(tablePtr, family, &isNew);
        Blt_SetHashValue(hPtr, NULL);
    }
    XFreeFontNames(list);
}

/*
 *---------------------------------------------------------------------------
 *
 * TkFont_ParseTkDesc --
 *
 *      Parses an array of Tcl_Objs as a Tk style font description .  
 *      
 *            "family [size] [optionList]"
 *
 * Results:
 *      Returns a pattern structure, filling in with the necessary fields.
 *      Returns NULL if objv doesn't contain a  Tk font description.
 *
 * Side effects:
 *      Memory is allocated for the font pattern and the its strings.
 *
 *---------------------------------------------------------------------------
 */
static tkFontPattern *
TkFont_ParseTkDesc(Tcl_Interp *interp, int objc, Tcl_Obj **objv)
{
    tkFontPattern *patternPtr;
    Tcl_Obj **aobjv;
    int aobjc;
    int i;

    patternPtr = TkFont_NewPattern();

    /* Font family. */
    {
        const char *family;
        char *dash;

        family = Tcl_GetString(objv[0]);
        dash = strchr(family, '-');
        if (dash != NULL) {
            int size;
            
            if (Tcl_GetInt(NULL, dash + 1, &size) != TCL_OK) {
                goto error;
            }
            patternPtr->size = size;
        }
        if (dash != NULL) {
            *dash = '\0';
        }
        patternPtr->family = Blt_AssertStrdup(GetAlias(interp, family));
        if (dash != NULL) {
            *dash = '-';
        }
        objv++, objc--;
    }
    if (objc > 0) {
        int size;

        if (Tcl_GetIntFromObj(NULL, objv[0], &size) == TCL_OK) {
            patternPtr->size = size;
            objv++, objc--;
        }
    }
    aobjc = objc, aobjv = objv;
    if (objc > 0) {
        if (Tcl_ListObjGetElements(NULL, objv[0], &aobjc, &aobjv) != TCL_OK) {
            goto error;
        }
    }
    for (i = 0; i < aobjc; i++) {
        FontSpec *specPtr;
        const char *key;
        int length;

        key = Tcl_GetStringFromObj(aobjv[i], &length);
        specPtr = FindSpec(interp, fontSpecs, numFontSpecs, key, length);
        if (specPtr == NULL) {
            goto error;
        }
        switch (specPtr->type) {
        case FT_WEIGHT:
            patternPtr->weight = specPtr->oldvalue;     break;
        case FT_SLANT:
            patternPtr->slant = specPtr->oldvalue;      break;
        case FT_SPACING:
            patternPtr->spacing = specPtr->oldvalue;    break;
        case FT_WIDTH:
            patternPtr->width = specPtr->oldvalue;      break;
        }
    }
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "found TkDesc => Tk font \"%s\"\n", patternPtr->family);
#endif
    return patternPtr;
 error:
    TkFont_FreePattern(patternPtr);
    return NULL;
}       

/*
 *---------------------------------------------------------------------------
 *
 * TkFont_ParseNameValuePairs --
 *
 *      Given Tcl_Obj list of name value pairs, parse the list saving in the
 *      values in a font pattern structure.
 *      
 *            "-family family -size size -weight weight"
 *
 * Results:
 *      Returns a pattern structure, filling in with the necessary fields.
 *      Returns NULL if objv doesn't contain a valid name-value list 
 *      describing a font.
 *
 * Side effects:
 *      Memory is allocated for the font pattern and the its strings.
 *
 *---------------------------------------------------------------------------
 */
static tkFontPattern *
TkFont_ParseNameValuePairs(Tcl_Interp *interp, Tcl_Obj *objPtr) 
{
    tkFontPattern *patternPtr;
    Tcl_Obj **objv;
    int objc;
    int i;

    if ((Tcl_ListObjGetElements(NULL, objPtr, &objc, &objv) != TCL_OK) ||
        (objc < 1)) {
        return NULL;                    /* Can't split list or list is
                                         * empty. */
    }
    if (objc & 0x1) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "odd number of elements, missing value",
                         (char *)NULL);
        }
        return NULL;                    /* Odd number of elements in list. */
    }
    patternPtr = TkFont_NewPattern();
    for (i = 0; i < objc; i += 2) {
        const char *key, *value;
        int length;

        key = Tcl_GetString(objv[i]);
        value = Tcl_GetStringFromObj(objv[i+1], &length);
        if (strcmp(key, "-family") == 0) {
            if (patternPtr->family != NULL) {
                Blt_Free(patternPtr->family);
            }
            patternPtr->family = Blt_AssertStrdup(GetAlias(interp, value));
        } else if (strcmp(key, "-size") == 0) {
            double size;

            if (Tcl_GetDoubleFromObj(interp, objv[i+1], &size) != TCL_OK) {
                goto error;
            }
            patternPtr->size = (int)size;
        } else if (strcmp(key, "-weight") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, weightSpecs, numWeightSpecs, value, 
                length);
            if (specPtr == NULL) {
                goto error;
            }
            patternPtr->weight = specPtr->oldvalue;
        } else if (strcmp(key, "-slant") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, slantSpecs, numSlantSpecs, value, 
                               length);
            if (specPtr == NULL) {
                goto error;
            }
            patternPtr->slant = specPtr->oldvalue;
        } else if (strcmp(key, "-spacing") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, spacingSpecs, numSpacingSpecs, value, 
                length);
            if (specPtr == NULL) {
                goto error;
            }
            patternPtr->spacing = specPtr->oldvalue;
        } else if (strcmp(key, "-hint") == 0) {
            /* Ignore */
        } else if (strcmp(key, "-rgba") == 0) {
            /* Ignore */
        } else if (strcmp(key, "-underline") == 0) {
            /* Ignore */
        } else if (strcmp(key, "-overstrike") == 0) {
            /* Ignore */
        } else {
            /* Ignore */
        }
    }
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "found TkAttrList => Tk font \"%s\"\n", 
            Tcl_GetString(objPtr));
#endif
    return patternPtr;
 error:
    TkFont_FreePattern(patternPtr);
    return NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * TkFont_ParseObj --
 *
 *      Given the name of a Tk font object, get its configuration values 
 *      save the data in a font pattern structure.
 *      
 *            "-family family -size size -weight weight"
 *
 * Results:
 *      Returns a pattern structure, filling in with the necessary fields.
 *      Returns NULL if objv doesn't contain a valid name-value list 
 *      describing a font.
 *
 * Side effects:
 *      Memory is allocated for the font pattern and the its strings.
 *
 *---------------------------------------------------------------------------
 */
static tkFontPattern *
TkFont_ParseObj(Tcl_Interp *interp, Tcl_Obj *objPtr) 
{
    tkFontPattern *patternPtr;
    Tcl_Obj *cmd[3];
    int result;

    patternPtr = NULL;
    cmd[0] = Tcl_NewStringObj("font", -1);
    cmd[1] = Tcl_NewStringObj("configure", -1);
    cmd[2] = objPtr;
    Tcl_IncrRefCount(cmd[0]);
    Tcl_IncrRefCount(cmd[1]);
    Tcl_IncrRefCount(cmd[2]);
    result = Tcl_EvalObjv(interp, 3, cmd, 0);
    Tcl_DecrRefCount(cmd[2]);
    Tcl_DecrRefCount(cmd[1]);
    Tcl_DecrRefCount(cmd[0]);
    if (result == TCL_OK) {
        patternPtr = TkFont_ParseNameValuePairs(interp,
                Tcl_GetObjResult(interp));
    }
    Tcl_ResetResult(interp);
#if DEBUG_FONT_SELECTION
    if (patternPtr != NULL) {
        fprintf(stderr, "found FontObject => Tk font \"%s\"\n", 
            Tcl_GetString(objPtr));
    }
#endif
    return patternPtr;
}

/* 
 *---------------------------------------------------------------------------
 *
 * TkFont_GetPattern --
 * 
 *      Parses the font description so that the font can rewritten with an
 *      aliased font name.  This allows us to use
 *
 *        "Sans Serif", "Serif", "Math", "Monospace"
 *
 *      font names that correspond to the proper font regardless if the
 *      standard X fonts or XFT fonts are being used.
 *
 *      Leave XLFD font descriptions alone.  Let users describe exactly the
 *      font they wish.
 *
 *---------------------------------------------------------------------------
 */
static tkFontPattern *
TkFont_GetPattern(Tcl_Interp *interp, Tcl_Obj *objPtr)
{
    tkFontPattern *patternPtr;
    const char *desc;

    desc = Tcl_GetString(objPtr);
    while (isspace(UCHAR(*desc))) {
        desc++;                         /* Skip leading blanks. */
    }
    if (*desc == '-') {
        /* 
         * Case 1: XLFD font description or Tk attribute list.   
         *
         *   If the font description starts with a '-', it could be either an
         *   old fashion XLFD font description or a Tk font attribute
         *   option-value list.
         */
        patternPtr = TkFont_ParseNameValuePairs(interp, objPtr);
        if (patternPtr == NULL) {
            return NULL;                /* XLFD font description */
        }
    } else if (*desc == '*') {
        return NULL;                    /* XLFD font description */
    } else if (strpbrk(desc, "::") != NULL) {
        patternPtr = TkFont_ParseObj(interp, objPtr);
    } else {
        int objc;
        Tcl_Obj **objv;
        /* 
         * Case 3: Tk-style description.   
         */
        if ((Tcl_ListObjGetElements(NULL, objPtr, &objc, &objv) != TCL_OK) || 
            (objc < 1)) {
            return NULL;                /* Can't split into a list or
                                         * list is empty. */
        }
        patternPtr = NULL;
        if (objc == 1) {
            /* 
             * Case 3a: Tk font object name.
             *
             *   Assuming that Tk font object names won't contain whitespace,
             *   see if its a font object.
             */
            patternPtr = TkFont_ParseObj(interp, objv[0]);
        } 
        if (patternPtr == NULL) {
            /* 
             * Case 3b: List of font attributes in the form "family size
             *          ?attrs?"
             */
            patternPtr = TkFont_ParseTkDesc(interp, objc, objv);
        }
    }   
    return patternPtr;
}

static void
TkFont_WriteXLFDDescription(Tk_Window tkwin, tkFontPattern *patternPtr, 
                           Tcl_DString *resultPtr)
{
    const char *string;
    int size;
    
    /* Rewrite the font description using the aliased family. */
    Tcl_DStringInit(resultPtr);

    /* Foundry */
    Tcl_DStringAppend(resultPtr, "-*-", 3);
    /* Family */
    string = (patternPtr->family != NULL) ? patternPtr->family : "*";
    Tcl_DStringAppend(resultPtr, string, -1);
    Tcl_DStringAppend(resultPtr, "-", 1);
    /* Weight */
    string = (patternPtr->weight == NULL) ? "*" : patternPtr->weight;
    Tcl_DStringAppend(resultPtr, string, -1);
    Tcl_DStringAppend(resultPtr, "-", 1);
    /* Slant */
    string = (patternPtr->slant == NULL) ? "*" : patternPtr->slant;
    Tcl_DStringAppend(resultPtr, string, -1);
    Tcl_DStringAppend(resultPtr, "-", 1);
    /* Width */
    string = (patternPtr->width == NULL) ? "*" : patternPtr->width;
    Tcl_DStringAppend(resultPtr, string, -1);
    /* Style */
    Tcl_DStringAppend(resultPtr, "-*-", 3);
    /* Pixel size */
    size = PointsToPixels(tkwin, patternPtr->size);
    string = (size == 0) ? "*" : Blt_Itoa(size);
    Tcl_DStringAppend(resultPtr, string, -1);
    /* Point size */
    Tcl_DStringAppend(resultPtr, "-", 1);
    size = PixelsToPoints(tkwin, patternPtr->size);
    string = (size == 0) ? "*" : Blt_Itoa(size);
    Tcl_DStringAppend(resultPtr, string, -1);
    
    /* resx, resy */
    Tcl_DStringAppend(resultPtr, "-*-*-", 5);
    /* Spacing */
    string = (patternPtr->spacing == NULL) ? "*" : patternPtr->spacing;
    Tcl_DStringAppend(resultPtr, string, -1);
    /* Average Width, Registry, Encoding */
    Tcl_DStringAppend(resultPtr, "-*-*-*-", 7);
}
    
static char *
TkFont_FindMatch(Tk_Window tkwin, tkFontPattern *patternPtr, int size, 
                Tcl_DString *resultPtr)
{
    char **list;
    const char *pattern;
#ifdef notdef
    int i;
#endif
    int numMatches;

    patternPtr->size = 0;
    Tcl_DStringInit(resultPtr);
    TkFont_WriteXLFDDescription(tkwin, patternPtr, resultPtr);
    pattern = Tcl_DStringValue(resultPtr);
    list = XListFonts(Tk_Display(tkwin), pattern, 10000, &numMatches);
#ifdef notdef
    for (i = 0; i < numMatches; i++) {
        char *name;

        name = list[i];
    }
    Tcl_DStringSetLength(resultPtr, 0);
    Tcl_DStringAppend(resultPtr, name, -1);
#endif
    XFreeFontNames(list);
    return Tcl_DStringValue(resultPtr);
}

/* 
 *---------------------------------------------------------------------------
 *
 * TkFont_GetFromObj --
 * 
 *      Opens a Tk font based on the description in the Tcl_Obj.  We first
 *      parse the description and if necessary rewrite it converting the
 *      font aliases
 *
 *        "Sans Serif", "Serif", "Math", "Monospace"
 *
 *      to their proper fonts regardless if the standard X fonts or XFT
 *      fonts are being used.
 *
 *      Leave XLFD font descriptions alone.  Let users describe exactly the
 *      font they wish.
 *
 *      Outside of reimplementing the Tk font mechanism, rewriting the font
 *      allows us to better handle programs that must work with X servers
 *      with or without the XRender extension.  It means that the widget's
 *      default font settings do not have to use XLFD fonts even if XRender
 *      is available.
 *      
 *---------------------------------------------------------------------------
 */
static Tk_Font
TkFont_GetFromObj(Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr)
{
    Tk_Font tkFont;
    tkFontPattern *patternPtr;

    patternPtr = TkFont_GetPattern(interp, objPtr);
    if (patternPtr == NULL) {
        tkFont = Tk_GetFont(interp, tkwin, Tcl_GetString(objPtr));
    } else {
        Tcl_DString ds;

        /* Rewrite the font description using the aliased family. */
        TkFont_WriteXLFDDescription(tkwin, patternPtr, &ds);
        tkFont = Tk_GetFont(interp, tkwin, Tcl_DStringValue(&ds));
        Tcl_DStringFree(&ds);
        TkFont_FreePattern(patternPtr);
    }
    return tkFont;
}

static const char *
TkFont_NameProc(_Blt_Font *fontPtr) 
{
    return Tk_NameOfFont(fontPtr->clientData);
}

static const char *
TkFont_FamilyProc(_Blt_Font *fontPtr) 
{
    return ((TkFont *)fontPtr->clientData)->fa.family;
}

static double
TkFont_PointSizeProc(_Blt_Font *fontPtr) 
{
    return ((TkFont *)fontPtr->clientData)->fa.size;
}

static double
TkFont_PixelSizeProc(_Blt_Font *fontPtr) 
{
    return ((TkFont *)fontPtr->clientData)->fa.size;
}

static const char *
TkFont_WeightProc(_Blt_Font *fontPtr) 
{
    int weight; 

    weight = ((TkFont *)fontPtr->clientData)->fa.weight;
    switch (weight) {
    case TK_FW_NORMAL:          return "normal";
    case TK_FW_BOLD:            return "bold";
    default:                    return "???";
    }
}

static const char *
TkFont_SlantProc(_Blt_Font *fontPtr) 
{
    int slant; 

    slant = ((TkFont *)fontPtr->clientData)->fa.slant;
    switch (slant) {
    case TK_FS_ROMAN:           return "roman";
    case TK_FS_ITALIC:          return "italic";
    default:                    return "???";
    }
}

/* 
 *  TkFont_DupProc --
 *
 *      This is the simpler of the two duplicate procedures since there's
 *      no fontset (no font rotation).  Using the name of the old font.
 *      create a new pattern and set the size.
 */
static Blt_Font
TkFont_DupProc(Tcl_Interp *interp, Tk_Window tkwin, _Blt_Font *fontPtr,
               double size) 
{
    Tcl_DString ds;
    Tcl_Obj *objPtr;
    Tk_Font tkFont;
    _Blt_Font *dupPtr; 
    tkFontPattern *patternPtr;
    const char *closestFontName;

    /* Get the pattern from the old font. */
    objPtr = Tcl_NewStringObj(Tk_NameOfFont(fontPtr->clientData), -1);
    patternPtr = TkFont_GetPattern(interp, objPtr);
    Tcl_DecrRefCount(objPtr);
    if (patternPtr == NULL) {
        /* Not rescalable. */
        return NULL;
    }
    closestFontName = TkFont_FindMatch(tkwin, patternPtr, size, &ds);
    TkFont_FreePattern(patternPtr);
    if (closestFontName == NULL) {
        return NULL;
    }
    /* Rewrite the font description using the aliased family. */
    tkFont = Tk_GetFont(interp, tkwin, closestFontName);
    Tcl_DStringFree(&ds);
    if (tkFont == NULL) {
        return NULL;
    }
    dupPtr = Blt_AssertCalloc(1, sizeof(_Blt_Font));
    dupPtr->classPtr = &tkFontClass;
    dupPtr->clientData = tkFont;
    dupPtr->dataPtr = GetFontInterpData(interp);
    dupPtr->display = fontPtr->display;
    return dupPtr;             
}

static Font
TkFont_IdProc(_Blt_Font *fontPtr) 
{
    return Tk_FontId(fontPtr->clientData);
}

static void
TkFont_GetMetricsProc(_Blt_Font *fontPtr, Blt_FontMetrics *fmPtr)
{
    TkFont *tkFontPtr = fontPtr->clientData;
    Tk_FontMetrics fm;

    Tk_GetFontMetrics(fontPtr->clientData, &fm);
    fmPtr->ascent = fm.ascent;
    fmPtr->descent = fm.descent;
    fmPtr->linespace = fm.linespace;
    fmPtr->tabWidth = tkFontPtr->tabWidth;
    fmPtr->underlinePos = tkFontPtr->underlinePos;
    fmPtr->underlineHeight = tkFontPtr->underlineHeight;
}

static int
TkFont_MeasureProc(_Blt_Font *fontPtr, const char *text, int numBytes, int max, 
              int flags, int *lengthPtr)
{
    return Tk_MeasureChars(fontPtr->clientData, text, numBytes, max, flags, 
        lengthPtr);
}

static int
TkFont_TextWidthProc(_Blt_Font *fontPtr, const char *string, int numBytes)
{
    return Tk_TextWidth(fontPtr->clientData, string, numBytes);
}    

static void
TkFont_DrawProc(
    Display *display,           /* Display on which to draw. */
    Drawable drawable,          /* Window or pixmap in which to draw. */
    GC gc,                      /* Graphics context for drawing
                                   characters. */
    _Blt_Font *fontPtr,         /* Font in which characters will be drawn;
                                 * must be the same as font used in GC. */
    int depth,                  /* Not used. */
    float angle,                /* Not used. */
    const char *text,           /* UTF-8 string to be displayed.  Need not
                                 * be '\0' terminated.  All Tk
                                 * meta-characters (tabs, control
                                 * characters, and newlines) should be
                                 * stripped out of the string that is
                                 * passed to this function.  If they are
                                 * not stripped out, they will be displayed
                                 * as regular printing characters. */
    int numBytes,                /* # of bytes in string. */
    int x, int y)                /* Coordinates at which to place origin of
                                  * string when drawing. */
{
    if (fontPtr->rgn != NULL) {
        Blt_PushClipRegion(display, gc, fontPtr->rgn, INTERSECT_REGIONS);
        Tk_DrawChars(display, drawable, gc, fontPtr->clientData, text, 
                numBytes, x, y);
        Blt_PopClipRegion(display, gc);
    } else {
        Tk_DrawChars(display, drawable, gc, fontPtr->clientData, text, numBytes,
                x, y);
    }
}

static int
TkFont_PostscriptNameProc(_Blt_Font *fontPtr, Tcl_DString *resultPtr) 
{
    TkFont *tkFontPtr;
    unsigned int flags;

    tkFontPtr = (TkFont *)fontPtr->clientData;
    flags = 0;
    if (tkFontPtr->fa.slant != TK_FS_ROMAN) {
        flags |= FONT_ITALIC;
    }
    if (tkFontPtr->fa.weight != TK_FW_NORMAL) {
        flags |= FONT_BOLD;
    }
    Blt_Afm_GetPostscriptName(tkFontPtr->fa.family, flags, resultPtr);
    return tkFontPtr->fa.size;
}

static int
TkFont_CanRotateProc(_Blt_Font *fontPtr, float angle) 
{
    return FALSE;
}

static void
TkFont_FreeProc(_Blt_Font *fontPtr) 
{
    Tk_FreeFont(fontPtr->clientData);
    Blt_Free(fontPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * TkFont_UnderlineCharsProc --
 *
 *      This procedure draws an underline for a given range of characters
 *      in a given string.  It doesn't draw the characters (which are
 *      assumed to have been displayed previously); it just draws the
 *      underline.  This procedure would mainly be used to quickly
 *      underline a few characters without having to construct an
 *      underlined font.  To produce properly underlined text, the
 *      appropriate underlined font should be constructed and used.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Information gets displayed in "drawable".
 *
 *---------------------------------------------------------------------------
 */
static void
TkFont_UnderlineCharsProc(
    Display *display,                   /* Display on which to draw. */
    Drawable drawable,                  /* Window or pixmap in which to
                                         * draw. */
    GC gc,                              /* Graphics context for actually
                                         * drawing line. */
    _Blt_Font *fontPtr,                 /* Font used in GC; must have been
                                         * allocated by Tk_GetFont().  Used
                                         * for character dimensions,
                                         * etc. */
    const char *text,                   /* String containing characters to
                                         * be underlined or overstruck. */
    int textLen,                        /* Unused. */
    int x, int y,                       /* Coordinates at which first
                                         * character of string is drawn. */
    int first,                          /* Byte offset of the first
                                         * character. */
    int last,                           /* Byte offset after the last
                                         * character. */
    int xMax)
{
    Tk_UnderlineChars(display, drawable, gc, fontPtr->clientData, text, x, y, 
        first, last);
}


#ifdef HAVE_LIBXFT

#include <ft2build.h>
#include FT_FREETYPE_H
#ifndef TT_CONFIG_OPTION_SUBPIXEL_HINTING
  #define TT_CONFIG_OPTION_SUBPIXEL_HINTING 0
#endif 
#include <X11/Xft/Xft.h>

static Blt_Font_CanRotateProc           FreeTypeFont_CanRotateProc;
static Blt_Font_DrawProc                FreeTypeFont_DrawProc;
static Blt_Font_DuplicateProc           FreeTypeFont_DupProc;
static Blt_Font_FamilyProc              FreeTypeFont_FamilyProc;
static Blt_Font_FreeProc                FreeTypeFont_FreeProc;
static Blt_Font_GetMetricsProc          FreeTypeFont_GetMetricsProc;
static Blt_Font_IdProc                  FreeTypeFont_IdProc;
static Blt_Font_MeasureProc             FreeTypeFont_MeasureProc;
static Blt_Font_NameProc                FreeTypeFont_NameProc;
static Blt_Font_PixelSizeProc           FreeTypeFont_PixelSizeProc;
static Blt_Font_PointSizeProc           FreeTypeFont_PointSizeProc;
static Blt_Font_PostscriptNameProc      FreeTypeFont_PostscriptNameProc;
static Blt_Font_SlantProc               FreeTypeFont_SlantProc;
static Blt_Font_TextWidthProc           FreeTypeFont_TextWidthProc;
static Blt_Font_UnderlineCharsProc      FreeTypeFont_UnderlineCharsProc;
static Blt_Font_WeightProc              FreeTypeFont_WeightProc;

static Blt_FontClass freeTypeFontClass = {
    FONTSET_FREETYPE,
    "freetype",
    FreeTypeFont_CanRotateProc,              /* Blt_Font_CanRotateProc */
    FreeTypeFont_DrawProc,                   /* Blt_Font_DrawProc */
    FreeTypeFont_DupProc,                    /* Blt_Font_DuplicateProc */
    FreeTypeFont_FamilyProc,                 /* Blt_Font_FamilyProc */
    FreeTypeFont_FreeProc,                   /* Blt_Font_FreeProc */
    FreeTypeFont_GetMetricsProc,             /* Blt_Font_GetMetricsProc */
    FreeTypeFont_IdProc,                     /* Blt_Font_IdProc */
    FreeTypeFont_MeasureProc,                /* Blt_Font_MeasureProc */
    FreeTypeFont_NameProc,                   /* Blt_Font_NameProc */
    FreeTypeFont_PixelSizeProc,              /* Blt_Font_PixelSizeProc */
    FreeTypeFont_PointSizeProc,              /* Blt_Font_PixelSizeProc */
    FreeTypeFont_PostscriptNameProc,         /* Blt_Font_PostscriptNameProc */
    FreeTypeFont_SlantProc,                  /* Blt_Font_SlantProc */
    FreeTypeFont_TextWidthProc,              /* Blt_Font_TextWidthProc */
    FreeTypeFont_UnderlineCharsProc,         /* Blt_Font_UnderlineCharsProc */
    FreeTypeFont_WeightProc,                 /* Blt_Font_WeightProc */
};

typedef struct {
    XftFont *xftFontPtr;                /* Font associated with face. */
    FcPattern *source;
    FcCharSet *charset;
} FreeTypeFace;

/* 
 * Freetype font container.
 */
typedef struct {
    const char *name;                   /* Name of the font (malloc-ed). */
    int refCount;                       /* Reference count for this
                                         * structure.  When refCount
                                         * reaches zero, it means to free
                                         * the resources associated with
                                         * this structure. */
    Blt_HashEntry *hashPtr;             /* Pointer to this entry in global
                                         * font hash table. Used to remove
                                         * the entry * from the table. */
    Font fid;                           /* Font id used to fake out
                                         * Tk_FontId. */
    FcPattern *pattern;                 /* Pattern matching the current
                                         * non-rotated font. Used to create
                                         * rotated fonts by duplicating the
                                         * pattern and adding a rotation
                                         * matrix. */

    Blt_HashTable fontTable;            /* Hash table containing an Xft
                                         * font for each angle it's used
                                         * at. Keyed by face and
                                         * angle. Will always contain a 0
                                         * degree entry. */

    /* Information specific to the display/drawable being used. The
     * drawables are changed as the drawable changes for each drawing
     * request.  Typically this will change for each pixmap. */

    Drawable drawable;                  /* Drawable associated with
                                           draw. */
    XftDraw *draw;                      /* Current Xft drawable. */
    int drawDepth;                      /* Depth of current drawable. */

    XftColor color;                     /* Color to be displayed.  We don't
                                         * actually allocate this color,
                                         * since we assume it's been
                                         * already allocated by the
                                         * standard Tk procedures. */

    /* Saved Information from the Tk_Window used to created the initial
     * font. */
    Display *display;           
    Visual *visual;
    int screenNum;
    Colormap colormap;

    int underlineHeight;                /* Thickness of underline
                                         * rectangle. */
    int underlinePos;                   /* Offset of underline. */
    int tabWidth;

    FreeTypeFace *faces;
    int numFaces;
    FcFontSet *setPtr;
} FreeTypeFont;

/* Key for hash table caching fonts. */
typedef struct {
    FreeTypeFace *facePtr;              /* Specific face. */
    long angle10;                       /* Angle of rotation. */
} FontKey;

static FontSpec rgbaSpecs[] = {
    { "bgr",     1, FT_RGBA, FC_RGBA_BGR,     },
    { "none",    1, FT_RGBA, FC_RGBA_NONE,    },
    { "rgb",     1, FT_RGBA, FC_RGBA_RGB,     },
    { "unknown", 1, FT_RGBA, FC_RGBA_UNKNOWN, },
    { "vbgr",    2, FT_RGBA, FC_RGBA_VBGR,    },
    { "vrgb",    2, FT_RGBA, FC_RGBA_VRGB,    },
};
static int numRgbaSpecs = sizeof(rgbaSpecs) / sizeof(FontSpec);

static FontSpec hintSpecs[] = {
    { "full",    1, FT_HINT_STYLE, FC_HINT_FULL,    },
    { "medium",  1, FT_HINT_STYLE, FC_HINT_MEDIUM,  },
    { "none",    1, FT_HINT_STYLE, FC_HINT_NONE,    },
    { "slight",  1, FT_HINT_STYLE, FC_HINT_SLIGHT,  },
};
static int numHintSpecs = sizeof(hintSpecs) / sizeof(FontSpec);

static void FreeTypeFont_SetParams(FreeTypeFont *fontPtr, XftFont *xftFontPtr);
static int FreeTypeFont_Measure(FreeTypeFont *fontPtr, const char *source,
        int numBytes, int maxLength, int flags, int *lengthPtr);

static void
FreeTypeFont_GetFamilies(Tk_Window tkwin, Blt_HashTable *tablePtr)
{
    XftFontSet *fsPtr;
    int i;
    
    fsPtr = XftListFonts(Tk_Display(tkwin), 
                         Tk_ScreenNumber(tkwin), 
                         (char*)NULL,   /* pattern elements */
                         XFT_FAMILY, (char*)NULL); /* fields */
    for (i = 0; i < fsPtr->nfont; i++) {
        FcResult result;
        FcChar8 *family;
        
        result = FcPatternGetString(fsPtr->fonts[i], FC_FAMILY, 0, &family);
        if (result == FcResultMatch) {
            int isNew;
            const char *name;

            /* Family names must be all lower case in the hash table. */
            name = Blt_AssertStrdup((const char *)family);
            Blt_LowerCase((char *)name);
            Blt_CreateHashEntry(tablePtr, name, &isNew);
            Blt_Free(name);
        }
    }
    XftFontSetDestroy(fsPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_ParseTkDesc --
 *
 *      Try to open a Xft font from an Tk style font description.
 *
 * Results:
 *      Return value is TCL_ERROR if string was not a fully specified XLFD.
 *      Otherwise, fills font attribute buffer with the values parsed from
 *      the XLFD and returns TCL_OK.
 *
 * Side effects:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static FcPattern *
FreeTypeFont_ParseTkDesc(Tcl_Interp *interp, Tk_Window tkwin, int objc, 
              Tcl_Obj **objv)
{
    FcPattern *pattern;
    int i;
    const char *family;
    int weight, slant;
    
    pattern = FcPatternCreate();
    FcPatternAddBool(pattern, FC_ANTIALIAS, FcTrue);

    /* Font family. */
    family = GetAlias(interp, Tcl_GetString(objv[0]));
    FcPatternAddString(pattern, FC_FAMILY, (const FcChar8 *)family);

    /* Size */
    if (objc > 1) {
        double size;

        if (Tcl_GetDoubleFromObj(NULL, objv[1], &size) != TCL_OK) {
            goto error;
        }
        /* If size is negative, it's pixels, otherwise points. */
        if (size < 0) {
            FcPatternAddDouble(pattern, FC_SIZE, PixelsToPoints(tkwin, size));
            FcPatternAddDouble(pattern, FC_PIXEL_SIZE, size);
        } else {
            FcPatternAddDouble(pattern, FC_SIZE, size);
            FcPatternAddDouble(pattern, FC_PIXEL_SIZE, 
                               PointsToPixels(tkwin, size));
        }
    }
    i = 2;
    if (objc == 3) {
        if (Tcl_ListObjGetElements(interp, objv[2], &objc, &objv) != TCL_OK) {
            goto error;
        }
        i = 0;
    }
    weight = FC_WEIGHT_MEDIUM;
    slant = FC_SLANT_ROMAN;
    for (/*empty*/; i < objc; i++) {
        FontSpec *specPtr;
        int length;
        const char *value;

        value = Tcl_GetStringFromObj(objv[i], &length);
        specPtr = FindSpec(interp, fontSpecs, numFontSpecs, value, length);
        if (specPtr == NULL) {
            goto error;
        }
        switch (specPtr->type) {
        case FT_SLANT:
            slant = specPtr->value;     break;
        case FT_WEIGHT:
            weight = specPtr->value;    break;
        case FT_SPACING:
        case FT_WIDTH:
            FcPatternAddInteger(pattern, specNames[specPtr->type],
                                specPtr->value);
            break;
        }
    }
    FcPatternAddInteger(pattern, FC_WEIGHT, weight);
    FcPatternAddInteger(pattern, FC_SLANT, slant);
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "parsed TkDesc-XFT font \"%s\"\n", Tcl_GetString(objv[0]));
#endif
    return pattern;
 error:
    if (pattern != NULL) {
        FcPatternDestroy(pattern);
    }
    return NULL;
}       

static FcPattern *
FreeTypeFont_ParseTkFontAttributeList(Tcl_Interp *interp, Tk_Window tkwin,
                                      Tcl_Obj *objPtr)
{
    FcPattern *pattern;
    Tcl_Obj **objv;
    int objc;
    int i;

    if ((Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) ||
        (objc < 1)) {
        return NULL;                    /* Can't split list or list is
                                         * empty. */
    }
    if (objc & 0x1) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "odd number of elements, missing value",
                         (char *)NULL);
        }
        return NULL;                    /* Odd number of elements in list. */
    }
    pattern = FcPatternCreate();
    FcPatternAddBool(pattern, FC_ANTIALIAS, FcTrue);
    for (i = 0; i < objc; i += 2) {
        char *key, *value;
        int length;

        key = Tcl_GetString(objv[i]);
        value = Tcl_GetStringFromObj(objv[i+1], &length);
        if (strcmp(key, "-family") == 0) {
            const char *family;

            family = GetAlias(interp, value);
            FcPatternAddString(pattern, FC_FAMILY, (const FcChar8 *)family);
        } else if (strcmp(key, "-size") == 0) {
            double size;

            /* If negative, the size in is pixels instead of points.  */
            if (Tcl_GetDoubleFromObj(interp, objv[i+1], &size) != TCL_OK) {
                goto error;
            }
            if (size < 0) {
                FcPatternAddDouble(pattern, FC_SIZE, 
                                   PixelsToPoints(tkwin, size));
                FcPatternAddDouble(pattern, FC_PIXEL_SIZE, size);
            } else {
                FcPatternAddDouble(pattern, FC_SIZE, size);
                FcPatternAddDouble(pattern, FC_PIXEL_SIZE, 
                                   PointsToPixels(tkwin, size));
            }
        } else if (strcmp(key, "-weight") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, weightSpecs, numWeightSpecs, value, 
                length);
            if (specPtr == NULL) {
                goto error;
            }
            FcPatternAddInteger(pattern, FC_WEIGHT, specPtr->value);
        } else if (strcmp(key, "-slant") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, slantSpecs, numSlantSpecs, value, length);
            if (specPtr == NULL) {
                goto error;
            }
            FcPatternAddInteger(pattern, FC_SLANT, specPtr->value);
        } else if (strcmp(key, "-hint") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, hintSpecs, numHintSpecs, value, length);
            if (specPtr == NULL) {
                goto error;
            }
            FcPatternAddInteger(pattern, FC_HINT_STYLE, specPtr->value);
        } else if (strcmp(key, "-rgba") == 0) {
            FontSpec *specPtr;

            specPtr = FindSpec(interp, rgbaSpecs, numRgbaSpecs, value, length);
            if (specPtr == NULL) {
                goto error;
            }
            FcPatternAddInteger(pattern, FC_RGBA, specPtr->value);
        } else if (strcmp(key, "-dpi") == 0) {
            int dpi;

            if (Tcl_GetIntFromObj(interp, objv[i+1], &dpi) != TCL_OK) {
                goto error;
            }
            FcPatternDel (pattern, FC_DPI);
            FcPatternAddInteger(pattern, FC_DPI, dpi);
        } else if (strcmp(key, "-underline") == 0) {
            /* Ignore */
        } else if (strcmp(key, "-overstrike") == 0) {
            /* Ignore */
        } else {
            if (interp != NULL) {
                Tcl_AppendResult(interp, "unknown switch \"", key, 
                             "\" in font description", (char *)NULL);
            }
            goto error;
        }
    }
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "parsed TkAttrList-XFT font \"%s\"\n", 
            Tcl_GetString(objPtr));
#endif
    return pattern;
 error:
    FcPatternDestroy(pattern);
    return NULL;
}

static const char *
FreeTypeFont_NameOfSlant(int slant)
{
    switch (slant) {
    case FC_SLANT_ROMAN:        return "roman";
    case FC_SLANT_ITALIC:       return "italic";
    case FC_SLANT_OBLIQUE:      return "oblique";
    default:                    return "???";
    }
}

static const char *
FreeTypeFont_NameOfWeight(int weight)
{
    switch (weight) {
    case FC_WEIGHT_BLACK:       return "black";      
    case FC_WEIGHT_BOLD:        return "bold";       
    case FC_WEIGHT_BOOK:        return "book";       
    case FC_WEIGHT_DEMIBOLD:    return "demibold";   
    case FC_WEIGHT_EXTRABLACK:  return "extrablack"; 
    case FC_WEIGHT_EXTRABOLD:   return "extrabold";  
    case FC_WEIGHT_EXTRALIGHT:  return "extralight"; 
    case FC_WEIGHT_LIGHT:       return "light";      
    case FC_WEIGHT_MEDIUM:      return "medium";     
    case FC_WEIGHT_REGULAR:     return "regular";    
    case FC_WEIGHT_THIN:        return "thin";       
    default:                    return "???";        
    }
}

static FcPattern *
FreeTypeFont_GetAttributesFromObj(Tk_Window tkwin, Tcl_Interp *interp,
                                  Tcl_Obj *fontObjPtr) 
{
    FcPattern *pattern;
    int result;
    Tcl_Obj *cmdObjPtr, *objPtr;

    cmdObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    objPtr = Tcl_NewStringObj("font", 4);
    Tcl_ListObjAppendElement(interp, cmdObjPtr, objPtr);
    objPtr = Tcl_NewStringObj("configure", 9);
    Tcl_ListObjAppendElement(interp, cmdObjPtr, objPtr);
    Tcl_ListObjAppendElement(interp, cmdObjPtr, fontObjPtr);
    Tcl_IncrRefCount(cmdObjPtr);
    result = Tcl_EvalObjEx(interp, cmdObjPtr, TCL_EVAL_GLOBAL);
    Tcl_DecrRefCount(cmdObjPtr);
    if (result == TCL_OK) {
        pattern = FreeTypeFont_ParseTkFontAttributeList(interp, tkwin, 
                Tcl_GetObjResult(interp));
    } else {
        pattern = NULL;
    }
    Tcl_ResetResult(interp);
#if DEBUG_FONT_SELECTION
    if (pattern != NULL) {
        fprintf(stderr, "found FontObject => XFT font \"%s\"\n", 
            Tcl_GetString(objPtr));
    }
#endif
    return pattern;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_ParseXLFD --
 *
 *      Try to open a Xft font from an XLFD description.
 *
 * Results:
 *      Return value is TCL_ERROR if string was not a fully specified XLFD.
 *      Otherwise, fills font attribute buffer with the values parsed from
 *      the XLFD and returns TCL_OK.
 *
 * Side effects:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static FcPattern *
FreeTypeFont_ParseXLFD(Tcl_Interp *interp, Tk_Window tkwin, char *fontName)
{
    FcPattern *pattern;
    FontSpec *specPtr;
    int argc;
    char **argv;
    double numPoints;

    if (fontName[0] == '-') {
        fontName++;
    }
    ParseXLFD(fontName, &argc, &argv);

    pattern = FcPatternCreate();
    FcPatternAddBool(pattern, FC_ANTIALIAS, FcTrue);

    if (argv[XLFD_FOUNDRY] != NULL) {
        FcPatternAddString(pattern, FC_FOUNDRY, 
                (const FcChar8 *)argv[XLFD_FOUNDRY]);
    }
    if (argv[XLFD_FAMILY] != NULL) {
        FcPatternAddString(pattern, FC_FAMILY, 
                (const FcChar8 *)argv[XLFD_FAMILY]);
    }
    if (argv[XLFD_WEIGHT] != NULL) {
        specPtr = FindSpec(interp, weightSpecs, numWeightSpecs, 
                           argv[XLFD_WEIGHT], -1);
        if (specPtr == NULL) {
            goto error;
        }
        FcPatternAddInteger(pattern, FC_WEIGHT, specPtr->value);
    }
    if (argv[XLFD_SLANT] != NULL) {
        specPtr = FindSpec(interp, slantSpecs, numSlantSpecs, argv[XLFD_SLANT], 
                -1);
        if (specPtr == NULL) {
            goto error;
        }
        FcPatternAddInteger(pattern, FC_SLANT, specPtr->value);
    }
    if (argv[XLFD_SETWIDTH] != NULL) {
        specPtr = FindSpec(interp, widthSpecs, numWidthSpecs, 
                           argv[XLFD_SETWIDTH], -1);
        if (specPtr == NULL) {
            goto error;
        }
        FcPatternAddInteger(pattern, FC_WIDTH, specPtr->value);
    }
    if (argv[XLFD_ADD_STYLE] != NULL) {
        FcPatternAddString(pattern, FC_STYLE, 
                (const FcChar8 *)argv[XLFD_ADD_STYLE]);
    }
    numPoints = 12.0;
    if (argv[XLFD_PIXEL_SIZE] != NULL) {
        int value;
        if (argv[XLFD_PIXEL_SIZE][0] == '[') {
            /*
             * Some X fonts have the point size specified as follows:
             *
             *      [ N1 N2 N3 N4 ]
             *
             * where N1 is the point size (in points, not decipoints!), and
             * N2, N3, and N4 are some additional numbers that I don't know
             * the purpose of, so I ignore them.
             */
            value = atoi(argv[XLFD_PIXEL_SIZE]+1);
        } else if (Tcl_GetInt(NULL, argv[XLFD_PIXEL_SIZE], &value) == TCL_OK) {
            /* empty */
        } else {
            goto error;
        }
        numPoints = PixelsToPoints(tkwin, -value);
    }
#ifndef notdef
    if (argv[XLFD_POINT_SIZE] != NULL) {
        int value;
        if (argv[XLFD_POINT_SIZE][0] == '[') {
            /*
             * Some X fonts have the point size specified as follows:
             *
             *      [ N1 N2 N3 N4 ]
             *
             * where N1 is the point size (in points, not decipoints!), and
             * N2, N3, and N4 are some additional numbers that I don't know
             * the purpose of, so I ignore them.
             */
            value = atoi(argv[XLFD_POINT_SIZE]+1);
        } else if (Tcl_GetInt(NULL, argv[XLFD_POINT_SIZE], &value) == TCL_OK) {
            /* empty */
        } else {
            goto error;
        }
        numPoints = PixelsToPoints(tkwin, -value) * 0.1;
    }
#endif
    FcPatternAddDouble(pattern, FC_SIZE, numPoints);
    FcPatternAddDouble(pattern, FC_PIXEL_SIZE, PointsToPixels(tkwin,numPoints));

    if (argv[XLFD_SPACING] != NULL) {
        specPtr = FindSpec(interp, spacingSpecs, numSpacingSpecs, 
                           argv[XLFD_SPACING], -1);
        if (specPtr == NULL) {
            goto error;
        }
        FcPatternAddInteger(pattern, FC_SPACING, specPtr->value);
    }
#ifdef notdef
    if (argv[XLFD_CHARSET] != NULL) {
        FcPatternAddString(pattern, FC_CHARSET, 
                (const FcChar8 *)argv[XLFD_CHARSET]);
    } else {
        FcPatternAddString(pattern, FC_CHARSET, (const FcChar8 *)"iso8859-1");
    }
#endif
    Blt_Free((char *)argv);
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "parsed Xlfd-XFT font \"%s\"\n", fontName);
#endif
    return pattern;
 error:
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "can't open font \"%s\" as XLFD\n", fontName);
#endif
    Blt_Free((char *)argv);
    FcPatternDestroy(pattern);
    return NULL;
}

static void
FreeTypeFont_PatternToDString(Tcl_Interp *interp, FcPattern *pattern,
                              double size, Tcl_DString *resultPtr)
{
    FcChar8 *family;
    FcResult result;
    int weight, slant; 

    Tcl_DStringInit(resultPtr);
    /* Family */
    result = FcPatternGetString(pattern, FC_FAMILY, 0, &family);
    if (result == FcResultMatch) {
        Tcl_DStringAppendElement(resultPtr, "-family");
        Tcl_DStringAppendElement(resultPtr, (char *)family);
    }

    /* Weight */
    result = FcPatternGetInteger(pattern, FC_WEIGHT, 0, &weight);
    if (result != FcResultMatch) {
        weight = FC_WEIGHT_MEDIUM;
    }
    Tcl_DStringAppendElement(resultPtr, "-weight");
    Tcl_DStringAppendElement(resultPtr, FreeTypeFont_NameOfWeight(weight));

    /* Slant */
    result = FcPatternGetInteger(pattern, FC_SLANT, 0, &slant);
    if (result != FcResultMatch) {
        slant = FC_SLANT_ROMAN;
    }
    Tcl_DStringAppendElement(resultPtr, "-slant");
    Tcl_DStringAppendElement(resultPtr, FreeTypeFont_NameOfSlant(slant));

    Tcl_DStringAppendElement(resultPtr, "-size");
    Tcl_DStringAppendElement(resultPtr, Blt_Dtoa(interp, size));
}


/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_MakeRotatedFace --
 *
 *      Creates a rotated instance of the freetype font and stores it in a
 *      hash table for the font. We assue this will be called only for 
 *      non-zero rotation fonts.
 *
 * Results:
 *      Returns a pointer to the rotated XftFont.  Returns NULL if the
 *      rotated font can not be created.
 *
 *---------------------------------------------------------------------------
 */
static XftFont *
FreeTypeFont_MakeRotatedFace(FreeTypeFont *fontPtr, FreeTypeFace *facePtr,
                             double angle) 
{
    FcPattern *matchingPattern;
    FcPattern *pattern;
    FcResult result;
    XftMatrix matrix;
    double cosTheta, sinTheta, theta;

#ifdef notdef
    int boolean;
    /* 
     * I don't know if this is correct.  Some PCF fonts don't rotate
     * properly.  The chararcter positions are rotated but the glyph itself
     * is drawn with no rotation.  The standard Adobe Helvetica font is a
     * good example of this.  So I need to bail on those fonts.  I check if
     * scalable=True in the Xft font pattern to determine if the font will
     * rotate properly.
     */
    result = FcPatternGetBool(facePtr->source, FC_SCALABLE, 0, &boolean);
    if ((result == FcResultMatch) && (!boolean)) {
        return NULL;
    }
#endif
    theta = angle * DEG2RAD;
    sinTheta = sin(theta);
    cosTheta = cos(theta);
    
    XftMatrixInit(&matrix);
    XftMatrixRotate(&matrix, cosTheta, sinTheta);
    pattern = FcPatternDuplicate(fontPtr->pattern);
    FcPatternAddMatrix(pattern, FC_MATRIX, &matrix);

    /* 
     * XftFontMatch only sets *result* on complete match failures.  So
     * initialize it here for a successful match. We'll accept partial
     * matches.
     */
    result = FcResultMatch; 
    matchingPattern = XftFontMatch(fontPtr->display, fontPtr->screenNum,
                                   pattern, &result);
    if ((matchingPattern != NULL) && (result == FcResultMatch)) {
        XftFont *xftFontPtr;
        
        pattern = FcFontRenderPrepare(0, pattern, facePtr->source);
        xftFontPtr = XftFontOpenPattern(fontPtr->display, pattern);
        /* Add the new rotated font to the hash table. */
        if (xftFontPtr == NULL) {
            fprintf(stderr, "can't get rotated font\n");
        }
        if (xftFontPtr != NULL) {
            return xftFontPtr;
        }
    }
    FcPatternDestroy(matchingPattern);
    return NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_GetFontForFace --
 *
 *      Retrieves a rotated Xft font. The rotated font may already exists
 *      (was previously created by FreeTypeFont_CanRotateProc) or it is
 *      built on the fly.
 *
 * Results:
 *      Returns a pointer to the rotated XftFont.  Returns NULL if the
 *      fontset can not be rotated.
 *
 *---------------------------------------------------------------------------
 */
static XftFont *
FreeTypeFont_GetFontForFace(FreeTypeFont *fontPtr, FreeTypeFace *facePtr,
                            double angle) 
{
    Blt_HashEntry *hPtr;
    XftFont *xftFontPtr;
    long angle10;
    FontKey fontKey;
    int isNew;
    
    angle10 = (long)((double)angle * 10.0);
    fontKey.facePtr = facePtr;
    fontKey.angle10 = angle10;
    hPtr = Blt_CreateHashEntry(&fontPtr->fontTable, (char *)&fontKey, &isNew);
    if (isNew) {
        xftFontPtr = FreeTypeFont_MakeRotatedFace(fontPtr, facePtr, angle);
        if (xftFontPtr == NULL) {
            Blt_DeleteHashEntry(&fontPtr->fontTable, hPtr);
            return NULL;
        }
        Blt_SetHashValue(hPtr, xftFontPtr);
    } else {
        xftFontPtr = Blt_GetHashValue(hPtr);
    }
    return xftFontPtr;
}


static void
FreeTypeFont_SetParams(FreeTypeFont *fontPtr, XftFont *xftFontPtr)
{
    FT_UInt glyph;
    XGlyphInfo metrics;
    double numPixels;
    FcResult result;

    /*
     * Get information used for drawing underlines from the 0 angle font.
     */
    glyph = XftCharIndex(fontPtr->display, xftFontPtr, '0');
    XftGlyphExtents(fontPtr->display, xftFontPtr, &glyph, 1, &metrics);
    
    /* Added -1 to underline position to move up to coincide with underbar
     * character in text. */
    fontPtr->underlinePos = xftFontPtr->descent / 2 - 1; 
    result = FcPatternGetDouble(xftFontPtr->pattern, FC_PIXEL_SIZE, 0, 
                                &numPixels);
    if (result != FcResultMatch) {
        numPixels = 12.0;
    }
    fontPtr->underlineHeight = (int)(numPixels/10.0 + 0.5);
    if (fontPtr->underlineHeight == 0) {
        fontPtr->underlineHeight = 1;
    }
    if ((fontPtr->underlinePos+fontPtr->underlineHeight) > xftFontPtr->descent) {
        /*
         * If this set of values would cause the bottom of the underline
         * bar to stick below the descent of the font, jack the underline
         * up a bit higher.
         */
        fontPtr->underlineHeight = xftFontPtr->descent - fontPtr->underlinePos;
        if (fontPtr->underlineHeight == 0) {
            fontPtr->underlinePos--;
            fontPtr->underlineHeight = 1;
        }
    }
    FreeTypeFont_Measure(fontPtr, "0", 1, -1, 0, &fontPtr->tabWidth);
    if (fontPtr->tabWidth == 0) {
        fontPtr->tabWidth = xftFontPtr->max_advance_width;
    }
    fontPtr->tabWidth *= 8;
    /*
     * Make sure the tab width isn't zero (some fonts may not have enough
     * information to set a reasonable tab width).
     */
    if (fontPtr->tabWidth == 0) {
        fontPtr->tabWidth = 1;
    }
}


static void
FreeTypeFont_DeleteFont(Blt_FontInterpData *dataPtr, FreeTypeFont *fontPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch cursor;

    for (hPtr = Blt_FirstHashEntry(&fontPtr->fontTable, &cursor); 
         hPtr != NULL; hPtr = Blt_NextHashEntry(&cursor)) {
        XftFont *xftFontPtr;
        
        xftFontPtr = Blt_GetHashValue(hPtr);
        XftFontClose(fontPtr->display, xftFontPtr);
    }
    Blt_DeleteHashTable(&fontPtr->fontTable);
    if (fontPtr->pattern != NULL) {
        FcPatternDestroy(fontPtr->pattern);
    }
    if (fontPtr->faces != NULL) {
        Blt_Free(fontPtr->faces);
    }
    if (fontPtr->draw != NULL) {
        XftDrawDestroy(fontPtr->draw);
    }
    if (fontPtr->fid) {
        XUnloadFont(fontPtr->display, fontPtr->fid);
    }
    Blt_DeleteHashEntry(&dataPtr->fontSetTable, fontPtr->hashPtr);
    Blt_Free(fontPtr);
}

static FreeTypeFace *
FreeTypeFont_FindFaceForChar(FreeTypeFont *fontPtr, FcChar32 c)
{
    if (c != 0) {
        FreeTypeFace *facePtr, *endPtr;
        
        for (facePtr = fontPtr->faces, endPtr = facePtr + fontPtr->numFaces;
             facePtr < endPtr; facePtr++) {
            if (facePtr->charset == NULL) {
                continue;
            }
            if (FcCharSetHasChar(facePtr->charset, c)) {
                return facePtr;
            }
        }
    }
    /* Default to the first face. */
    return fontPtr->faces;
}

static XftFont *
FreeTypeFont_GetFontForChar(FreeTypeFont *fontPtr, FcChar32 c, double angle)
{
    FreeTypeFace *facePtr;
    XftFont *xftFontPtr;
    
    facePtr = FreeTypeFont_FindFaceForChar(fontPtr, c);
    if (facePtr->xftFontPtr == NULL) {
	FcPattern *pattern;
        
        pattern = FcFontRenderPrepare(0, fontPtr->pattern, facePtr->source);
	xftFontPtr = XftFontOpenPattern(fontPtr->display, pattern);
	if (xftFontPtr == NULL) {
	    /*
	     * The previous call to XftFontOpenPattern() should not fail,
	     * but sometimes does anyway. Usual cause appears to be
	     * a misconfigured fontconfig installation; see [Bug 1090382].
	     * Try a fallback:
	     */
#ifdef notdef
	    xftFontPtr = XftFontOpen(fontPtr->display, fontPtr->screen,
                                     FC_FAMILY, FcTypeString, "sans",
                                     FC_SIZE, FcTypeDouble, 12.0, (void *)NULL);
#endif
	}
	facePtr->xftFontPtr = xftFontPtr;
	if (xftFontPtr == NULL) {
	    /*
	     * The previous call should definitely not fail.
	     * Impossible to proceed at this point.
	     */
	    Tcl_Panic("Cannot find a usable font.");
	}
    } else {
        xftFontPtr = facePtr->xftFontPtr;
    }
    if (angle != 0.0) {
        xftFontPtr = FreeTypeFont_GetFontForFace(fontPtr, facePtr, angle);
    }
    return xftFontPtr;
}

static INLINE int
IsWhitespace(int c)
{
    return ((c < 256) && (isspace(c)));
}

static int
FreeTypeFont_Measure(FreeTypeFont *fontPtr, const char *source, int numBytes, 
                     int maxPixels, int flags, int *numPixelsPtr)
{
    int curX;
    int curByte;

    if (numBytes == 0) {
        curX = 0;
        curByte = 0;
    } else if (maxPixels < 0) {
        const char *p, *pend;

        /* Measure the entire string. */
        curX = 0;
        for (p = source, pend = source + numBytes; p < pend; /*empty*/) {
            Tcl_UniChar uniChar;
            int numCharBytes;
            XftFont *xftFontPtr;
            FcChar32 c;
            XGlyphInfo extents;
            
            numCharBytes = Tcl_UtfToUniChar(p, &uniChar);
            c = (FcChar32)uniChar;
            if (numCharBytes <= 0) {
                /* This can't happen (but see #1185640) */
                *numPixelsPtr = curX;
                return numBytes;
            }
            xftFontPtr = FreeTypeFont_GetFontForChar(fontPtr, uniChar, 0.0f);
            XftTextExtents32(fontPtr->display, xftFontPtr, &c, 1, &extents);
            curX += extents.xOff;
            p += numCharBytes;
        }
        curByte = numBytes;
    } else {
        const char *p, *pend, *next, *term;
        int newX, termX;
        int sawNonSpace;
        Tcl_UniChar ch;
        
        newX = curX = termX = 0;
        term = source;
        next = source + Tcl_UtfToUniChar(source, &ch);
        sawNonSpace = !IsWhitespace(ch);

        /* Measure the string until we hit the limit. */
        for (p = source, pend = source + numBytes; p < pend; /*empty*/) {
            XftFont *xftFontPtr;
            XGlyphInfo extents;
            FcChar32 c;

            c = (FcChar32)ch;
            xftFontPtr = FreeTypeFont_GetFontForChar(fontPtr, ch, 0.0f);
            XftTextExtents32(fontPtr->display, xftFontPtr, &c, 1, &extents);
            newX = curX + extents.xOff;
            if (newX > maxPixels) {
                break;
            }
            curX = newX;
            p = next;
            if (p >= pend) {
                term = pend;
                termX = curX;
                break;
            }
            next += Tcl_UtfToUniChar(p, &ch);
            if (IsWhitespace(ch)) {
                if (sawNonSpace) {
                    term = p;
                    termX = curX;
                    sawNonSpace = FALSE;
                }
            } else {
                sawNonSpace = TRUE;
            }
        }
        if ((flags & TK_PARTIAL_OK) && (p < pend) && (curX < maxPixels)) {
            /*
             * Include the first character that didn't quite fit in the
             * desired span. The width returned will include the width of that
             * extra character.
             */
            curX = newX;
            p += Tcl_UtfToUniChar(term, &ch);
        }
        if ((flags & TK_AT_LEAST_ONE) && (term == source) && (p < pend)) {
            term = p;
            termX = curX;
            if (term == source) {
                term += Tcl_UtfToUniChar(term, &ch);
                termX = newX;
            }
        } else if ((p >= pend) || !(flags & TK_WHOLE_WORDS)) {
            term = p;
            termX = curX;
        }
        
        curX = termX;
        curByte = term - source;
    }
    *numPixelsPtr = curX;
    return curByte;
}

static void
FreeTypeFont_MakeFaces(FreeTypeFont *fontPtr, Tk_Window tkwin,
                       FcPattern *pattern)
{
    FcFontSet *setPtr;
    FcResult result;
    FreeTypeFace *facePtr, *faces;
    int i;
    
    FcConfigSubstitute(0, pattern, FcMatchPattern);
    XftDefaultSubstitute(Tk_Display(tkwin), Tk_ScreenNumber(tkwin), pattern);

    setPtr = FcFontSort(0, pattern, FcTrue, NULL, &result);
    assert(setPtr != NULL);
    fontPtr->setPtr = setPtr;
    fontPtr->numFaces = setPtr->nfont;
    fontPtr->pattern = pattern;
    faces = Blt_AssertCalloc(fontPtr->numFaces, sizeof(FreeTypeFace));
    for (facePtr = faces, i = 0; i < fontPtr->numFaces; i++, facePtr++) {
        FcCharSet *charset;
        FcResult result;
        
        facePtr->xftFontPtr = NULL;
	facePtr->source = setPtr->fonts[i];
        facePtr->charset = NULL;
        result = FcPatternGetCharSet(setPtr->fonts[i], FC_CHARSET, 0, &charset);
        if (result == FcResultMatch) {
	    facePtr->charset = FcCharSetCopy(charset);
	}
    }
    fontPtr->faces = faces;
}


/*
 * FreeTypeFont_NewPattern --
 *
 *      Generates an pattern based upon the font description provided.  The
 *      description is parsed base upon Tk's font selection rules (listed
 *      below).
 *
 *      Tk's Font Selection Rules:
 *
 *      When font description font is used, the system attempts to parse
 *      the description according to each of the above five rules, in the
 *      order specified.  Cases [1] and [2] must match the name of an
 *      existing named font or of a system font.  Cases [3], [4], and [5]
 *      are accepted on all platforms and the closest available font will
 *      be used.  In some situations it may not be possible to find any
 *      close font (e.g., the font family was a garbage value); in that
 *      case, some system-dependant default font is chosen.  If the font
 *      description does not match any of the above patterns, an error is
 *      generated.
 *
 * [1] fontname
 *      The name of a named font, created using the font create command.
 *      When a widget uses a named font, it is guaranteed that this will
 *      never cause an error, as long as the named font exists, no mat- ter
 *      what potentially invalid or meaningless set of attributes the named
 *      font has.  If the named font cannot be displayed with exactly the
 *      specified attributes, some other close font will be substituted
 *      automatically.
 *      
 *      [Query the named font (using "font configure") and generate an Xft
 *      font with the same attributes.  It's assumed that these names don't
 *      start with a '*' or '-'.]
 *
 * [2] systemfont
 *      The platform-specific name of a font, interpreted by the graphics
 *      server.  This also includes, under X, an XLFD (see [4]) for which a
 *      single ``*'' character was used to elide more than one field in the
 *      middle of the name.  See PLATFORM-SPECIFIC issues for a list of the
 *      system fonts.
 *
 *      [Same as above. Query the named font (using "font configure") and
 *      generate an Xft font with the same attributes.]
 *
 * [3] family ?size? ?style? ?style ...? 
 *      A properly formed list whose first element is the desired font
 *      family and whose optional second element is the desired size.  The
 *      interpretation of the size attribute follows the same rules
 *      described for -size in FONT OPTIONS below.  Any additional optional
 *      arguments following the size are font styles.  Possible values for
 *      the style arguments are as follows:
 *
 *         normal, bold, roman, italic, underline, overstrike 
 *
 *      [Parse the list of attributes and generate a corresponding Xft font.]
 *
 * [4] X-font names (XLFD)
 *      A Unix-centric font name of the form -foundry-family-weight
 *      slant-setwidth-addstyle-pixel-point-resx-resy-spacing-width
 *      charset-encoding.  The ``*'' character may be used to skip indi
 *      vidual fields that the user does not care about.  There must be
 *      exactly one ``*'' for each field skipped, except that a ``*'' at
 *      the end of the XLFD skips any remaining fields; the shortest valid
 *      XLFD is simply ``*'', signifying all fields as defaults.  Any
 *      fields that were skipped are given default values.  For
 *      compatibility, an XLFD always chooses a font of the specified pixel
 *      size (not point size); although this interpretation is not strictly
 *      correct, all existing applications using XLFDs assumed that one
 *      ``point'' was in fact one pixel and would display incorrectly
 *      (generally larger) if the correct size font were actually used.
 *
 *      [Parse the font description and generate a corresponding Xft font.]
 *
 * [5] option value ?option value ...?
 *      A properly formed list of option-value pairs that specify the
 *      desired attributes of the font, in the same format used when
 *      defining a named font.
 *
 *      [Parse the option-value list and generate a corresponding Xft font.]
 *
 *  Extra:
 * [6] Xft font description.
 *
 *      [Handle the newer Xft font descriptions.]
 */

static FcPattern *
FreeTypeFont_NewPattern(Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr)
{
    FcPattern *pattern;
    char *desc;

    desc = Tcl_GetString(objPtr);
    while (isspace(*desc)) {
        desc++;                 /* Skip leading blanks. */
    }
    if (*desc == '-') {
        /* 
         * Case 1: XLFD font description or Tk attribute list.   
         *
         *   If the font description starts with a '-', it could be either
         *   an old fashion XLFD font description or a Tk font attribute
         *   option-value list.
         */
        pattern = FreeTypeFont_ParseTkFontAttributeList(NULL, tkwin, objPtr);
        if (pattern == NULL) {
            /* Try parsing it as an XLFD font description. */
            pattern = FreeTypeFont_ParseXLFD(interp, tkwin, desc);
        }
    } else if (*desc == '*') {
        pattern = FreeTypeFont_ParseXLFD(interp, tkwin, desc);
    } else if (strpbrk(desc, ":,=") != NULL) {
        /* 
         * Case 2: XFT font description.   
         *
         *   If the font description contains a ':', '=', or ',' in it, we
         *   assume it's a new XFT font description. We want to allow these
         *   font descriptions too.
         */
        pattern = NULL;
        if (strstr(desc, "::") != NULL) {
            pattern = FreeTypeFont_GetAttributesFromObj(tkwin, interp, objPtr);
        } 
        if (pattern == NULL) {
            pattern = FcNameParse((const FcChar8 *)desc);
        }
#if DEBUG_FONT_SELECTION
        if (pattern != NULL) {
            fprintf(stderr, "found XFT => XFT font \"%s\"\n", desc);
        }
#endif
    } else {
        int objc;
        Tcl_Obj **objv;
        /* 
         * Case 3: Tk-style description.   
         */
        if ((Tcl_ListObjGetElements(NULL, objPtr, &objc, &objv) != TCL_OK) || 
            (objc < 1)) {
            return NULL;                /* Can't split into a list or list
                                         * is empty. */
        }
        if (objc == 1) {
            /* 
             * Case 3a: Tk font object name.
             *
             *   Assuming that Tk font object names won't contain
             *   whitespace, see if it's a font object.
             */

            pattern = FreeTypeFont_GetAttributesFromObj(tkwin, interp, objv[0]);
            if (pattern == NULL) {
                pattern = FcNameParse((const FcChar8 *)desc);
#if DEBUG_FONT_SELECTION
                if (pattern != NULL) {
                    fprintf(stderr, "found XFT => XFT font \"%s\"\n", desc);
                }
#endif
            }
        } else {
            /* 
             * Case 3b: List of font attributes in the form "family size
             *          ?attrs?"
             */
#ifdef notdef
            pattern = XftXlfdParse(Tcl_GetString(objPtr), FcFalse, FcFalse);
#endif
            pattern = FreeTypeFont_ParseTkDesc(interp, tkwin, objc, objv);
        }
    }   
    return pattern;
}


static FcPattern *
FreeTypeFont_GetPattern(Tcl_Interp *interp, Tk_Window tkwin, Tcl_Obj *objPtr)
{
    FcPattern *pattern;

    pattern = FreeTypeFont_NewPattern(interp, tkwin, objPtr);
    if (pattern != NULL) {
        FcPattern *matchingPattern;
        FcResult result;

        /* 
         * XftFontMatch only sets *result* on complete match failures.  So
         * initialize it here for a successful match. We'll accept partial
         * matches.
         */
        result = FcResultMatch; 
        matchingPattern = XftFontMatch(Tk_Display(tkwin),
                Tk_ScreenNumber(tkwin), pattern, &result);
#if DEBUG_FONT_SELECTION
        if (matchingPattern != NULL) {
            FcChar8 *name;
            
            name = FcNameUnparse(pattern);
            fprintf(stderr, "\nfont=%s\n", Tcl_GetString(objPtr));
            fprintf(stderr, "original spec was %s\n", name);
            free(name);
            name = FcNameUnparse(matchingPattern);
            fprintf(stderr, "matching spec is %s\n", name);
            free(name);
        }
#endif
        if ((matchingPattern != NULL) && (result == FcResultMatch)) {
            return pattern;
        }
    }
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "can't open font pattern \"%s\"\n", Tcl_GetString(objPtr));
#endif
    return NULL;
}


static FreeTypeFont *
FreeTypeFont_NewFont(Blt_FontInterpData *dataPtr, Tk_Window tkwin,
                     FcPattern *pattern, Blt_HashEntry *hPtr)
{
    FreeTypeFont *fontPtr;

    fontPtr = Blt_AssertCalloc(1, sizeof(FreeTypeFont));
    fontPtr->name = Blt_GetHashKey(&dataPtr->fontSetTable, hPtr);
    fontPtr->visual = Tk_Visual(tkwin);
    fontPtr->colormap = Tk_Colormap(tkwin);
    fontPtr->display = Tk_Display(tkwin);
    fontPtr->fid = XLoadFont(Tk_Display(tkwin), "fixed");
    fontPtr->color.pixel = 0xFFFFFFFF;
    fontPtr->pattern = pattern;
    Blt_InitHashTable(&fontPtr->fontTable, sizeof(FontKey)/ sizeof(int));
    fontPtr->refCount = 1;
    fontPtr->hashPtr = hPtr;
    Blt_SetHashValue(hPtr, fontPtr);
    FreeTypeFont_MakeFaces(fontPtr, tkwin, pattern);

    return fontPtr;
}

static FreeTypeFont *
FreeTypeFont_GetFontFromObj(Tcl_Interp *interp, Tk_Window tkwin,
                            Tcl_Obj *objPtr)
{
    Blt_HashEntry *hPtr;
    char *desc;
    int isNew;
    Blt_FontInterpData *dataPtr;

    dataPtr = GetFontInterpData(interp);
    for (desc = Tcl_GetString(objPtr); isspace(*desc); desc++) {
        /* Skip leading blanks. */
    }
    /* Is the font already in the cache? */
    hPtr = Blt_CreateHashEntry(&dataPtr->fontSetTable, desc, &isNew);
    if (isNew) {
        FcPattern *pattern;
        
        pattern = FreeTypeFont_GetPattern(dataPtr->interp, tkwin, objPtr);
        if (pattern == NULL) {
            if (interp != NULL) {
                Tcl_AppendResult(interp, "can't find font \"",
                                 Tcl_GetString(objPtr), "\"", (char *)NULL);
            }
            return NULL;
        }
        return FreeTypeFont_NewFont(dataPtr, tkwin, pattern, hPtr);
    } else {
        FreeTypeFont *fontPtr;

        fontPtr = Blt_GetHashValue(hPtr);
        fontPtr->refCount++;
        return fontPtr;
    } 
    return NULL;
}


/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_GetRotatedFont --
 *
 *      Retrieves a rotated Xft font. The rotated font may already exists
 *      (was previously created by FreeTypeFont_CanRotateProc) or it is
 *      built on the fly.
 *
 * Results:
 *      Returns a pointer to the rotated XftFont.  Returns NULL if the
 *      fontset can not be rotated.
 *
 *---------------------------------------------------------------------------
 */
static XftFont *
FreeTypeFont_GetRotatedFont(_Blt_Font *bltFontPtr, float angle) 
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;

    return FreeTypeFont_GetFontForFace(fontPtr, fontPtr->faces, (double)angle);
}


/* Freetype Font Class Procedures.  */

static const char *
FreeTypeFont_NameProc(_Blt_Font *bltFontPtr) 
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;

    return fontPtr->name;
}

static const char *
FreeTypeFont_FamilyProc(_Blt_Font *bltFontPtr) 
{
    FcChar8 *string; 
    FcResult result;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    
    result = FcPatternGetString(fontPtr->pattern, FC_FAMILY, 0, &string);
    if (result == FcResultMatch) {
        return (const char *)string;
    }
    return NULL;
}

static double
FreeTypeFont_PointSizeProc(_Blt_Font *bltFontPtr) 
{
    FcResult result;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    double numPoints; 

    result = FcPatternGetDouble(fontPtr->pattern, FC_SIZE, 0, &numPoints);
    if (result != FcResultMatch) {
        fprintf(stderr, "can't get size of font\n");
        numPoints = 12.0;
    }
    return numPoints;
}

static double
FreeTypeFont_PixelSizeProc(_Blt_Font *bltFontPtr) 
{
    FcResult result;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    double numPixels; 

    result = FcPatternGetDouble(fontPtr->pattern, FC_PIXEL_SIZE, 0, &numPixels);
    if (result != FcResultMatch) {
        fprintf(stderr, "can't get pixel size of font\n");
        numPixels = 12.0;
    }
    return numPixels;
}

static const char *
FreeTypeFont_WeightProc(_Blt_Font *bltFontPtr) 
{
    FcResult result;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    int weight; 

    result = FcPatternGetInteger(fontPtr->pattern, FC_WEIGHT, 0, &weight);
    if (result != FcResultMatch) {
        weight = FC_WEIGHT_MEDIUM;
    }
    return FreeTypeFont_NameOfWeight(weight);
}

static const char *
FreeTypeFont_SlantProc(_Blt_Font *bltFontPtr) 
{
    FcResult result;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    int slant; 

    result = FcPatternGetInteger(fontPtr->pattern, FC_SLANT, 0, &slant);
    if (result != FcResultMatch) {
        slant = FC_SLANT_ROMAN;
    }
    return FreeTypeFont_NameOfSlant(slant);
}

static Blt_Font
FreeTypeFont_DupProc(Tcl_Interp *interp, Tk_Window tkwin, _Blt_Font *bltFontPtr,
                     double size) 
{
    Blt_HashEntry *hPtr;
    FreeTypeFont *newPtr;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    Tcl_DString ds;
    _Blt_Font *dupPtr; 
    const char *name;
    int isNew;
    Blt_FontInterpData *dataPtr;

    dataPtr = GetFontInterpData(interp);
    Tcl_DStringInit(&ds);
    FreeTypeFont_PatternToDString(interp, fontPtr->pattern, size, &ds);
    name = Tcl_DStringValue(&ds);

    /* Check if we already have this font. */
    hPtr = Blt_CreateHashEntry(&dataPtr->fontSetTable, (char *)name, &isNew);
    Tcl_DStringFree(&ds);

    if (!isNew) {
        newPtr = Blt_GetHashValue(hPtr);
        newPtr->refCount++;
    } else {
        FcChar8 *family;
        FcPattern *pattern, *matchingPattern;
        FcResult result;
        int width, slant, weight;
        
        pattern = FcPatternCreate();
        FcPatternAddBool(pattern, FC_ANTIALIAS, FcTrue);
        FcPatternAddBool(pattern, FC_SCALABLE, FcTrue);
        /* Family */
        result = FcPatternGetString(fontPtr->pattern, FC_FAMILY, 0, &family);
        if (result != FcResultMatch) {
            family = (FcChar8 *)"fixed";
        }
        FcPatternAddString(pattern, FC_FAMILY, family);
        /* Weight */
        result = FcPatternGetInteger(fontPtr->pattern, FC_WEIGHT, 0, &weight);
        if (result != FcResultMatch) {
            weight = FC_WEIGHT_MEDIUM;
        }
        FcPatternAddInteger(pattern, FC_WEIGHT, weight);
        /* Slant */
        result = FcPatternGetInteger(fontPtr->pattern, FC_SLANT, 0, &slant);
        if (result != FcResultMatch) {
            slant = FC_SLANT_ROMAN;
        }
        FcPatternAddInteger(pattern, FC_SLANT, slant);
        /* Width */
        result = FcPatternGetInteger(fontPtr->pattern, FC_WIDTH, 0, &width);
        if (result != FcResultMatch) {
            width = FC_WEIGHT_MEDIUM;
        }
        FcPatternAddInteger(pattern, FC_WIDTH, width);
        /* Size */ 
        FcPatternAddDouble(pattern, FC_SIZE, size);
        FcPatternAddDouble(pattern, FC_PIXEL_SIZE, PointsToPixels(tkwin, size));
        
        /* 
         * XftFontMatch only sets *result* on complete match failures.  So
         * initialize it here for a successful match. We'll accept partial
         * matches.
         */
        result = FcResultMatch; 
        matchingPattern = XftFontMatch(Tk_Display(tkwin),
                                       Tk_ScreenNumber(tkwin),
                                       pattern, &result);
        if (matchingPattern == NULL) {
            fprintf(stderr, "doesn't match family=%s\n", family);
            Blt_DeleteHashEntry(&dataPtr->fontSetTable, hPtr);
            return NULL;
        }
#ifdef notdef
        {
            FcChar8 *name;
            
            name = FcNameUnparse(pattern);
            fprintf(stderr, "\noriginal=\n%s\n", name);
            free(name);
            name = FcNameUnparse(matchingPattern);
            fprintf(stderr, "\nmatching=\n%s\n", name);
            free(name);
        }
#endif
        FcPatternDestroy(matchingPattern);
        newPtr = FreeTypeFont_NewFont(dataPtr, tkwin, pattern, hPtr);
    }
    dupPtr = Blt_AssertCalloc(1, sizeof(_Blt_Font));
    dupPtr->classPtr = &freeTypeFontClass;
    dupPtr->clientData = newPtr;
    dupPtr->dataPtr = GetFontInterpData(interp);
    dupPtr->display = bltFontPtr->display;
    return dupPtr;
}

static Font
FreeTypeFont_IdProc(_Blt_Font *bltFontPtr)
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;

    return fontPtr->fid;
}

static void
FreeTypeFont_GetMetricsProc(_Blt_Font *bltFontPtr, Blt_FontMetrics *fmPtr)
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    FT_UInt glyph;
    XGlyphInfo metrics;
    XftFont *xftFontPtr;

    /* Take font metrics from the first non-rotated face. */
    xftFontPtr = FreeTypeFont_GetFontForFace(fontPtr, fontPtr->faces, 0.0);
    FreeTypeFont_SetParams(fontPtr, xftFontPtr);
    glyph = XftCharIndex(fontPtr->display, xftFontPtr, '0');
    XftGlyphExtents(fontPtr->display, xftFontPtr, &glyph, 1, &metrics);
    fmPtr->ascent = xftFontPtr->ascent;
    fmPtr->descent = xftFontPtr->descent;
    fmPtr->linespace = fmPtr->ascent + fmPtr->descent;
    fmPtr->tabWidth = fontPtr->tabWidth;
    fmPtr->underlinePos = fontPtr->underlinePos;
    fmPtr->underlineHeight = fontPtr->underlineHeight;
}

static int
FreeTypeFont_MeasureProc(_Blt_Font *bltFontPtr, const char *source,
                         int numBytes, int maxPixels, int flags,
                         int *numPixelsPtr)
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;

    return FreeTypeFont_Measure(fontPtr, source, numBytes, maxPixels, flags,
                                numPixelsPtr);
}

static int
FreeTypeFont_TextWidthProc(Blt_Font font, const char *string, int numBytes)
{
    int width;

    width = 0;                          /* Suppress compiler warning. */
    FreeTypeFont_MeasureProc(font, string, numBytes, -1, 0, &width);
    return width;
}    

/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_PostscriptNameProc --
 *
 *      Given a Xft font, return the name of the corresponding Postscript
 *      font.
 *
 * Results:
 *      The return value is the pointsize of the given Xft font.  The name of
 *      the Postscript font is appended to dsPtr.
 *
 * Side effects:
 *      If the font does not exist on the printer, the print job will fail
 *      at print time.  Given a "reasonable" Postscript printer, the
 *      following Tk_Font font families should print correctly:
 *
 *          Avant Garde, Arial, Bookman, Courier, Courier New, Geneva,
 *          Helvetica, Monaco, New Century Schoolbook, New York, Palatino,
 *          Symbol, Times, Times New Roman, Zapf Chancery, and Zapf
 *          Dingbats.
 *
 *      Any other Xft font families may not print correctly because the
 *      computed Postscript font name may be incorrect.
 *
 *---------------------------------------------------------------------------
 */

static int
FreeTypeFont_PostscriptNameProc(_Blt_Font *bltFontPtr, Tcl_DString *resultPtr)  
{
    FcChar8 *string;
    FcResult result;
    Tk_Window tkwin;
    const char *family, *familyName;
    double numPixels;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    int flags;
    int weight, slant;

    result = FcPatternGetString(fontPtr->pattern, FC_FAMILY, 0, &string);
    family = (result == FcResultMatch) ? (const char *)string : "Unknown";
    family = GetAlias(bltFontPtr->dataPtr->interp, family);
    familyName = Blt_Afm_GetPostscriptFamily(family);
    if (familyName != NULL) {
        family = familyName;
    }
    result = FcPatternGetInteger(fontPtr->pattern, FC_WEIGHT, 0, &weight);
    if (result != FcResultMatch) {
        weight = FC_WEIGHT_MEDIUM;
    }
    result = FcPatternGetInteger(fontPtr->pattern, FC_SLANT, 0, &slant);
    if (result != FcResultMatch) {
        slant = FC_SLANT_ROMAN;
    }
    flags = 0;
    if (weight > FC_WEIGHT_MEDIUM) {
        flags |= FONT_BOLD;
    } 
    if (slant > FC_SLANT_ROMAN) {
        flags |= FONT_ITALIC;
    }
    Blt_Afm_GetPostscriptName(family, flags, resultPtr);
    result = FcPatternGetDouble(fontPtr->pattern, FC_PIXEL_SIZE, 0, &numPixels);
    if (result != FcResultMatch) {
        numPixels = 12.0;
    }
    tkwin = Tk_MainWindow(bltFontPtr->dataPtr->interp);
    return (int)PixelsToPoints(tkwin, numPixels);
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTypeFont_UnderlineCharsProc --
 *
 *      This procedure draws an underline for a given range of characters
 *      in a given string.  It doesn't draw the characters (which are
 *      assumed to have been displayed previously); it just draws the
 *      underline.  This procedure would mainly be used to quickly
 *      underline a few characters without having to construct an
 *      underlined font.  To produce properly underlined text, the
 *      appropriate underlined font should be constructed and used.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Information gets displayed in "drawable".
 *
 *---------------------------------------------------------------------------
 */

static void
FreeTypeFont_UnderlineCharsProc(
    Display *display,                   /* Display on which to draw. */
    Drawable drawable,                  /* Window or pixmap in which to
                                         * draw. */
    GC gc,                              /* Graphics context for actually
                                         * drawing line. */
    _Blt_Font *bltFontPtr,
    const char *text,                   /* String containing characters to be
                                         * underlined or overstruck. */
    int textLen,
    int x, int y,                       /* Coordinates at which first
                                         * character of string is drawn. */
    int first,                          /* Index of first byte of first
                                         * character. */
    int last,                           /* Index of first byte after the last
                                         * character. */
    int maxPixels)
{
    int elWidth;
    const char *s, *send;
    FreeTypeFont *fontPtr = bltFontPtr->clientData;
    int firstX, lastX, clipX;
    int numBytes;
    int accum, threshold, index, next;
    int clipped;

    /* Compute the width of an ellipsis and verify that we're not bigger
     * than it. */
    elWidth = Blt_TextWidth(bltFontPtr, "...", 3);
    if (maxPixels < 0) {
        maxPixels = threshold = 10000;
    } else {
        threshold = maxPixels - elWidth;
    }
#if !HAVE_UTF
    numBytes = 1;
#endif /* !HAVE_UTF */
    /* Compute the length of the string, stopping when we've surpassed our
     * threshold. Also save the first and last coordinates of the substring
     * to be underlined. */
    clipX = lastX = -1, firstX = 0;
    accum = next = 0;
    clipped = FALSE;
    for (index = 0, s = text, send = s + textLen; s < send; 
         s += numBytes, index++, accum += next) {
#if HAVE_UTF
        Tcl_UniChar ch;
#endif /* HAVE_UTF */
    
        if (index == first) {
            firstX = accum;
        }
        if (index == last) {
            lastX = accum;
            break;
        }
#if HAVE_UTF
        numBytes =  Tcl_UtfToUniChar(s, &ch);
#endif /* HAVE_UTF */
        next = Blt_TextWidth(bltFontPtr, s, numBytes);
        if ((next + accum) <= threshold) {
            clipX = accum + next;       /* Remember the last length where
                                         * text plus the ellipsis fit */
        }
        if ((next + accum) > maxPixels) {
            clipped = TRUE;
            break;
        }
    }
    if (lastX < 0) {
        lastX = accum;
    }
    if (clipped) {
        if ((s < send) && (accum < elWidth)) {
            return;                     /* Not enough room for "..." */
        }
        lastX = clipX + elWidth;
    }
    x += firstX;
    y += fontPtr->underlinePos + 1;
    XFillRectangle(display, drawable, gc, x, y, (unsigned int)(lastX - firstX),
            (unsigned int)fontPtr->underlineHeight);
}

static int
FreeTypeFont_CanRotateProc(_Blt_Font *bltFontPtr, float angle) 
{
    XftFont *xftFontPtr;

    xftFontPtr = FreeTypeFont_GetRotatedFont(bltFontPtr, (double)angle);
    return (xftFontPtr != NULL);
}


static void
FreeTypeFont_DrawProc(
    Display *display,                   /* Display on which to draw. */
    Drawable drawable,                  /* Window or pixmap in which to
                                         * draw. */
    GC gc,                              /* Used to set font color. */
    _Blt_Font *bltFontPtr,              /* Font in which characters will be
                                         * drawn. */
    int depth,
    float angle,
    const char *source,                 /* UTF-8 string to be displayed.
                                         * Need not be '\0' terminated.
                                         * All Tk meta-characters (tabs,
                                         * control characters, and
                                         * newlines) should be stripped out
                                         * of the string that is passed to
                                         * this function.  If they are not
                                         * stripped out, they will be
                                         * displayed as regular printing
                                         * characters. */
    int numBytes,                       /* # of bytes in string. */
    int x, int y)                       /* Coordinates at which to place
                                         * origin of string when
                                         * drawing. */
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;

    if ((fontPtr->draw == NULL) || (fontPtr->drawDepth != depth)) {
        XftDraw *draw;

        if (depth == 1) {
            draw = XftDrawCreateBitmap(display, drawable);
        } else {
            draw = XftDrawCreate(display, drawable, fontPtr->visual, 
                fontPtr->colormap);
        }
        if (fontPtr->draw != NULL) {
            XftDrawDestroy(fontPtr->draw);
        }
        fontPtr->drawDepth = depth;
        fontPtr->draw = draw;
        fontPtr->drawable = drawable;
    } else {
        Tk_ErrorHandler handler;
#if 0
        printf("Switch to drawable 0x%x\n", drawable);
#endif
        handler = Tk_CreateErrorHandler(display, -1, -1, -1, 
                (Tk_ErrorProc *)NULL, (ClientData) NULL);
        XftDrawChange(fontPtr->draw, drawable);
        fontPtr->drawable = drawable;
        Tk_DeleteErrorHandler(handler);
    }
    if (bltFontPtr->rgn != NULL) {
        XftDrawSetClip(fontPtr->draw, (Region)bltFontPtr->rgn);
    }
    {
        XGCValues values;

        XGetGCValues(display, gc, GCForeground, &values);
        if (values.foreground != fontPtr->color.pixel) {
            XColor xc;
            
            xc.pixel = values.foreground;
            XQueryColor(display, fontPtr->colormap, &xc);
            fontPtr->color.color.red = xc.red;
            fontPtr->color.color.green = xc.green;
            fontPtr->color.color.blue = xc.blue;
            fontPtr->color.color.alpha = 0xffff; /* Assume opaque. */
            fontPtr->color.pixel = values.foreground;
        }
    }

    {
#define NUM_SPEC    1024
        XftGlyphFontSpec *specPtr;
        XftGlyphFontSpec specs[NUM_SPEC+1];
        int numSpecs;
        const int maxCoord = 0x7FFF; /* Xft coordinates are 16 bit values */

        numSpecs = 0;
        specPtr = specs;
        while ((numBytes > 0) && (x <= maxCoord) && (y <= maxCoord)) {
            XftChar32 c;
            int charLen;
            XftFont *xftFontPtr;
           
            charLen = XftUtf8ToUcs4((XftChar8 *)source, &c, numBytes);
            if (charLen <= 0) {
                int i;

                /* This should not happen, but it can. */
                fprintf(stderr, "charLen=%d, numBytes=%d ", charLen, numBytes);
                for (i = 0; i < numBytes; i++) {
                    fprintf(stderr, "source[%d]=(%c) %x\n", i, source[i],
                            source[i]);
                }
                fprintf(stderr, "\n");
                abort();
                return;
            }
            source += charLen;
            numBytes -= charLen;
            
            xftFontPtr = FreeTypeFont_GetFontForChar(fontPtr, c, (double)angle);
            if (xftFontPtr != NULL) {
                XGlyphInfo metrics; 

                specPtr = specs + numSpecs;
                specPtr->font = xftFontPtr;
                specPtr->glyph = XftCharIndex(display, xftFontPtr, c);
                specPtr->x = x;
                specPtr->y = y;
                XftGlyphExtents(display, xftFontPtr, &specPtr->glyph, 1,
                                &metrics);
                x += metrics.xOff;
                y += metrics.yOff;
                numSpecs++, specPtr++;
                if (numSpecs == NUM_SPEC) {
                    XftDrawGlyphFontSpec(fontPtr->draw, &fontPtr->color, specs, 
                                         numSpecs);
                    numSpecs = 0;
                    specPtr = specs;
                }
            }
        }
        if (numSpecs > 0) {
            XftDrawGlyphFontSpec(fontPtr->draw, &fontPtr->color, specs,
                                 numSpecs);
        }
    }
    if (bltFontPtr->rgn != NULL) {
        XftDrawSetClip(fontPtr->draw, NULL);
    }
}

static void
FreeTypeFont_FreeProc(_Blt_Font *bltFontPtr)
{
    FreeTypeFont *fontPtr = bltFontPtr->clientData;

    assert(fontPtr != NULL);
    fontPtr->refCount--;
    if (fontPtr->refCount <= 0) {
        FreeTypeFont_DeleteFont(bltFontPtr->dataPtr, fontPtr);
        bltFontPtr->clientData = NULL;
    }
    Blt_Free(bltFontPtr);
}

Tcl_Obj *
Blt_Font_GetFile(Tcl_Interp *interp, Tcl_Obj *objPtr, double *sizePtr)
{
    Tk_Window tkwin;
    FcResult result;
    FcChar8 *fileName;
    FcPattern *pattern, *matchingPattern;
    double numPoints;
    Tcl_Obj *fileObjPtr;

    tkwin = Tk_MainWindow(interp);
    if (!IsXRenderAvailable(tkwin)) {
        Tcl_AppendResult(interp, "can't open Xft font: ",
                "X server doesn't support XRENDER extension",
                (char *)NULL);
        return NULL;
    }
    pattern = FreeTypeFont_GetPattern(interp, tkwin, objPtr);

    if (pattern == NULL) {
        Tcl_AppendResult(interp, "can't find font \"", Tcl_GetString(objPtr),
                         "\"", (char *)NULL);
        return NULL;
    }
    result = FcResultMatch; 
    matchingPattern = XftFontMatch(Tk_Display(tkwin), Tk_ScreenNumber(tkwin),
                                   pattern, &result);
    if ((matchingPattern == NULL) || (result != FcResultMatch)) {
        Tcl_AppendResult(interp, "can't find matching pattern for font \"",
                         Tcl_GetString(objPtr), "\"", (char *)NULL);
        return NULL;
    }
    result = FcPatternGetDouble(matchingPattern, FC_SIZE, 0, &numPoints);
    if (result != FcResultMatch) {
        numPoints = 12.0;
    }
    result = FcPatternGetString(matchingPattern, FC_FILE, 0, &fileName);
    fileObjPtr = Tcl_NewStringObj((const char *)fileName, -1);
    FcPatternDestroy(pattern);
    if (result != FcResultMatch) {
        Tcl_AppendResult(interp, "can't get file for font \"",
                         Tcl_GetString(objPtr), "\"", (char *)NULL);
    }
    FcPatternDestroy(matchingPattern);
    *sizePtr = numPoints;
    return fileObjPtr;
}
#endif  /* HAVE_LIBXFT */

/*
 *---------------------------------------------------------------------------
 *
 * Blt_GetFontFromObj -- 
 *
 *      Given a string description of a font, map the description to a
 *      corresponding Tk_Font that represents the font.
 *
 * Results:
 *      The return value is token for the font, or NULL if an error
 *      prevented the font from being created.  If NULL is returned, an
 *      error message will be left in the interp's result.
 *
 * Side effects:
 *      The font is added to an internal database with a reference count.
 *      For each call to this procedure, there should eventually be a call
 *      to Tk_FreeFont() or Tk_FreeFontFromObj() so that the database is
 *      cleaned up when fonts aren't in use anymore.
 *
 *---------------------------------------------------------------------------
 */
Blt_Font
Blt_GetFontFromObj(
    Tcl_Interp *interp,                 /* Interp for database and error
                                         * return. */
    Tk_Window tkwin,                    /* For display on which font will
                                         * be used. */
    Tcl_Obj *objPtr)                    /* String describing font, as:
                                         * named font, native format, or
                                         * parseable string. */
{
    _Blt_Font *bltFontPtr; 
    
    bltFontPtr = Blt_Calloc(1, sizeof(_Blt_Font));
    if (bltFontPtr == NULL) {
        return NULL;                    /* Out of memory. */
    }
#ifdef HAVE_LIBXFT
    if (IsXRenderAvailable(tkwin)) {
        FreeTypeFont *fontPtr;

        /* Check first if we open the specified font as an XFT font. */
        fontPtr = FreeTypeFont_GetFontFromObj(interp, tkwin, objPtr);
        if (fontPtr != NULL) {
            bltFontPtr->classPtr = &freeTypeFontClass;
            bltFontPtr->clientData = fontPtr;
            bltFontPtr->display = Tk_Display(tkwin);
            bltFontPtr->dataPtr = GetFontInterpData(interp);
#if DEBUG_FONT_SELECTION2
            fprintf(stderr, "SUCCESS: Found XFT font \"%s\"\n", 
                    Tcl_GetString(objPtr));
#endif
            return bltFontPtr;             /* Found Xft font.  */
        }
        /* Otherwise fall thru and try to open font as a normal Tk font. */
    }
#endif  /* HAVE_LIBXFT */
    bltFontPtr->clientData = TkFont_GetFromObj(interp, tkwin, objPtr);
    if (bltFontPtr->clientData == NULL) {
        Blt_Free(bltFontPtr);
#if DEBUG_FONT_SELECTION
        Blt_Warn("FAILED to find either Xft or Tk font \"%s\"\n", 
                 Tcl_GetString(objPtr));
#endif
        return NULL;                    /* Failed to find either Xft or Tk
                                         * fonts. */
    }
#if DEBUG_FONT_SELECTION
    fprintf(stderr, "SUCCESS: Found Tk font \"%s\"\n", Tcl_GetString(objPtr));
#endif
    bltFontPtr->classPtr = &tkFontClass;
    bltFontPtr->dataPtr = GetFontInterpData(interp);
    bltFontPtr->display = Tk_Display(tkwin);
    return bltFontPtr;                     /* Found Tk font. */
}


Blt_Font
Blt_AllocFontFromObj(
    Tcl_Interp *interp,                 /* Interp for database and error
                                         * return. */
    Tk_Window tkwin,                    /* For screen on which font will be
                                         * used. */
    Tcl_Obj *objPtr)                    /* Object describing font, as:
                                         * named font, native format, or
                                         * parseable string. */
{
    return Blt_GetFontFromObj(interp, tkwin, objPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_GetFont -- 
 *
 *      Given a string description of a font, map the description to a
 *      corresponding Tk_Font that represents the font.
 *
 * Results:
 *      The return value is token for the font, or NULL if an error
 *      prevented the font from being created.  If NULL is returned, an
 *      error message will be left in interp's result object.
 *
 * Side effects:
 *      The font is added to an internal database with a reference count.
 *      For each call to this procedure, there should eventually be a call
 *      to Blt_Font_Free so that the database is cleaned up when fonts
 *      aren't in use anymore.
 *
 *---------------------------------------------------------------------------
 */

Blt_Font
Blt_GetFont(
    Tcl_Interp *interp,                 /* Interp for database and error
                                         * return. */
    Tk_Window tkwin,                    /* For screen on which font will be
                                         * used. */
    const char *string)                 /* Object describing font, as:
                                         * named font, native format, or
                                         * parseable string. */
{
    Blt_Font bltFont;
    Tcl_Obj *objPtr;

    objPtr = Tcl_NewStringObj(string, strlen(string));
    Tcl_IncrRefCount(objPtr);
    bltFont = Blt_GetFontFromObj(interp, tkwin, objPtr);
    Tcl_DecrRefCount(objPtr);
    return bltFont;
}

Tcl_Interp *
Blt_Font_GetInterp(_Blt_Font *bltFontPtr) 
{
    return bltFontPtr->dataPtr->interp;
}

/* Routines to specially handle the differnce in X and PS font metrics. */
int
Blt_TextWidth(_Blt_Font *bltFontPtr, const char *string, int numBytes)
{
    if (Blt_Afm_IsPrinting(bltFontPtr->dataPtr->interp)) {
        int width;

        width = Blt_Afm_TextWidth(bltFontPtr, string, numBytes);
        if (width >= 0) {
            return width;
        }
    }
    return (*bltFontPtr->classPtr->textWidthProc)(bltFontPtr, string, numBytes);
}

void
Blt_Font_GetMetrics(_Blt_Font *bltFontPtr, Blt_FontMetrics *fmPtr)
{
    if (Blt_Afm_IsPrinting(bltFontPtr->dataPtr->interp)) {
        if (Blt_Afm_GetMetrics(bltFontPtr, fmPtr) == TCL_OK) {
            return;
        }
    }
    (*bltFontPtr->classPtr->getMetricsProc)(bltFontPtr, fmPtr);
}
