/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltTreeViewStyle.c --
 *
 * This module implements styles for treeview widget cells.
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

#ifndef NO_TREEVIEW

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#include <X11/Xutil.h>
#include <X11/Xatom.h>

#include "bltAlloc.h"
#include "bltList.h"
#include "bltPicture.h"
#include "bltBg.h"
#include "bltPainter.h"
#include "bltTreeView.h"
#include "bltOp.h"

#define CELL_PADX               1
#define CELL_PADY               1
#define ARROW_WIDTH             13
#define FOCUS_PAD               3       /* 1 pixel either side of a 1 pixel
                                         * line */

#define GetData(entryPtr, key, objPtrPtr) \
        Blt_Tree_GetScalarVariableByUid((Tcl_Interp *)NULL, \
              (entryPtr)->viewPtr->tree, \
              (entryPtr)->node, key, objPtrPtr)

/* Styles describe how to draw a particular cell. The style for a cell is
 * determined from the most local style specified: cell, entry, column,
 * or widget (global).
 *
 * TextBox:     Draws text with an optional icon.
 * CheckBox:    Draws check box with optional icon and text.
 * ComboBox:    Draws text and button with optional icon.
 * ImageBox:    Draws an image with optional icon and text.
 *
 * Combobox styles are tricky because they specify a single combomenu that
 * works only with one specific cell at a time.  Even though many cells may
 * be using the same combobox style.  Only the active (posted) cell can be
 * changed through the combomenu.
 */

/* Style-specific flags. */
#define SHOW_VALUE                      (1<<10)
#define SHOW_TEXT                       (1<<11)
#define ACTIVE_COLORS                   (1<<12)
#define UNDERLINE_ACTIVE                (1<<13)
#define TEXT_VAR_TRACED                 (1<<16)
#define ICON_VAR_TRACED                 (1<<17)
#define RADIOBUTTON_VAR_TRACED          (1<<18)
#define TRACE_VAR_FLAGS                 (TCL_GLOBAL_ONLY|TCL_TRACE_WRITES|\
                                                TCL_TRACE_UNSETS)

#define DEF_ACTIVE_FG                   STD_ACTIVE_FOREGROUND
#define DEF_ALT_BG                      (char *)NULL
#define DEF_DISABLE_BG                  RGB_GREY97
#define DEF_DISABLE_FG                  RGB_GREY85
#define DEF_FOCUS_COLOR                 "black"
#define DEF_FOCUS_DASHES                "dot"
#define DEF_GAP                         "0.05i"
#define DEF_HIGHLIGHT_BG                STD_NORMAL_BACKGROUND
#define DEF_HIGHLIGHT_FG                STD_NORMAL_FOREGROUND
#define DEF_SELECT_BG                   (char *)NULL
#define DEF_SELECT_FG                   STD_SELECT_FOREGROUND
#define DEF_ICON                        (char *)NULL
#define DEF_JUSTIFY                     "center"
#define DEF_NORMAL_BG                   (char *)NULL
#define DEF_NORMAL_FG                   STD_NORMAL_FOREGROUND
#define DEF_ACTIVE_BG                   (char *)NULL
#define DEF_ON_ICON                     (char *)NULL
#define DEF_OFF_ICON                    (char *)NULL
#define DEF_ICON_MAP                    (char *)NULL
#define DEF_TEXT_MAP                    (char *)NULL

#ifdef WIN32
  #define DEF_CHECKBOX_CURSOR             "arrow"
  #define DEF_RADIOBUTTON_CURSOR          "arrow"
  #define DEF_TEXTBOX_CURSOR              "arrow"
#else
  #define DEF_CHECKBOX_CURSOR             "hand2"
  #define DEF_RADIOBUTTON_CURSOR          "hand2"
  #define DEF_TEXTBOX_CURSOR              "hand2"
#endif /*WIN32*/

#define DEF_CHECKBOX_ACTIVE_COLORS      "0"
#define DEF_CHECKBOX_ACTIVE_RELIEF      "raised"
#define DEF_CHECKBOX_BORDERWIDTH        "1"
#define DEF_CHECKBOX_BOX_COLOR          RGB_GREY50
#define DEF_CHECKBOX_CHECK_COLOR        "red"
#define DEF_CHECKBOX_COMMAND            (char *)NULL
#define DEF_CHECKBOX_EDITABLE           "1"
#define DEF_CHECKBOX_FILL_COLOR         RGB_WHITE
#define DEF_CHECKBOX_FONT               (char *)NULL
#define DEF_CHECKBOX_LINEWIDTH          "2"
#define DEF_CHECKBOX_OFFVALUE           "0"
#define DEF_CHECKBOX_ONVALUE            "1"
#define DEF_CHECKBOX_RELIEF             "flat"
#define DEF_CHECKBOX_SHOWVALUE          "yes"
#define DEF_CHECKBOX_SIZE               "0"
#define DEF_CHECKBOX_UNDERLINE_ACTIVE   "1"
#define DEF_COMBOBOX_ACTIVE_ARROW_BG    RGB_GREY95
#define DEF_COMBOBOX_ACTIVE_COLORS      "0"
#define DEF_COMBOBOX_ACTIVE_RELIEF      "flat"
#define DEF_COMBOBOX_ARROW_BG           STD_NORMAL_BACKGROUND
#define DEF_COMBOBOX_ARROW_BORDERWIDTH  "2"
#define DEF_COMBOBOX_ARROW_RELIEF       "raised"
#define DEF_COMBOBOX_BORDERWIDTH        "1"
#define DEF_COMBOBOX_CURSOR             (char *)NULL
#define DEF_COMBOBOX_EDITABLE           "1"
#define DEF_COMBOBOX_FONT               (char *)NULL
#define DEF_COMBOBOX_ICON_VARIABLE      (char *)NULL
#define DEF_COMBOBOX_MENU               (char *)NULL
#define DEF_COMBOBOX_POSTED_RELIEF      "sunken"
#define DEF_COMBOBOX_POST_CMD           (char *)NULL
#define DEF_COMBOBOX_RELIEF             "flat"
#define DEF_COMBOBOX_STATE              "normal"
#define DEF_COMBOBOX_TEXT               (char *)NULL
#define DEF_COMBOBOX_TEXT_VARIABLE      (char *)NULL
#define DEF_COMBOBOX_UNDERLINE_ACTIVE   "1"
#define DEF_IMAGEBOX_PADX               "2"
#define DEF_IMAGEBOX_PADY               "2"
#define DEF_IMAGEBOX_ACTIVE_COLORS      "0"
#define DEF_IMAGEBOX_ACTIVE_RELIEF      "flat"
#define DEF_IMAGEBOX_BORDERWIDTH        "1"
#define DEF_IMAGEBOX_COMMAND            (char *)NULL
#define DEF_IMAGEBOX_CURSOR             (char *)NULL
#define DEF_IMAGEBOX_EDITABLE           "0"
#define DEF_IMAGEBOX_FONT               (char *)NULL
#define DEF_IMAGEBOX_RELIEF             "flat"
#define DEF_IMAGEBOX_SHOW_TEXT          "1"
#define DEF_IMAGEBOX_SIDE               "left"
#define DEF_IMAGEBOX_UNDERLINE_ACTIVE   "1"
#define DEF_RADIOBUTTON_ACTIVE_COLORS   "0"
#define DEF_RADIOBUTTON_ACTIVE_COLORS   "0"
#define DEF_RADIOBUTTON_ACTIVE_RELIEF   "raised"
#define DEF_RADIOBUTTON_BORDERWIDTH     "1"
#define DEF_RADIOBUTTON_BOX_COLOR       (char *)NULL
#define DEF_RADIOBUTTON_COMMAND         (char *)NULL
#define DEF_RADIOBUTTON_EDITABLE        "1"
#define DEF_RADIOBUTTON_FILL_COLOR      "white"
#define DEF_RADIOBUTTON_FONT            (char *)NULL
#define DEF_RADIOBUTTON_INDICATOR_COLOR "red"
#define DEF_RADIOBUTTON_LINEWIDTH       "2"
#define DEF_RADIOBUTTON_VARIABLE        (char *)NULL
#define DEF_RADIOBUTTON_RELIEF          "flat"
#define DEF_RADIOBUTTON_SHOWVALUE       "yes"
#define DEF_RADIOBUTTON_SIZE            "15"
#define DEF_RADIOBUTTON_UNDERLINE_ACTIVE        "1"
#define DEF_TEXTBOX_ACTIVE_COLORS       "0"
#define DEF_TEXTBOX_ACTIVE_RELIEF       "flat"
#define DEF_TEXTBOX_BORDERWIDTH "1"
#define DEF_TEXTBOX_COMMAND             (char *)NULL
#define DEF_TEXTBOX_EDITABLE            "0"
#define DEF_TEXTBOX_EDITOR              (char *)NULL
#define DEF_TEXTBOX_FONT                (char *)NULL
#define DEF_TEXTBOX_RELIEF              "flat"
#define DEF_TEXTBOX_SIDE                "left"
#define DEF_TEXTBOX_UNDERLINE_ACTIVE    "1"

#define DEF_PUSHBUTTON_ACTIVE_RELIEF      "flat"
#define DEF_PUSHBUTTON_ACTIVE_BUTTON_BG   RGB_GREY85
#define DEF_PUSHBUTTON_BORDERWIDTH        "2"
#define DEF_PUSHBUTTON_BUTTON_BORDERWIDTH "2"
#define DEF_PUSHBUTTON_CHECK_COLOR        "red"
#define DEF_PUSHBUTTON_COMMAND            (char *)NULL
#define DEF_PUSHBUTTON_EDITABLE           "1"
#define DEF_PUSHBUTTON_FONT               (char *)NULL
#define DEF_PUSHBUTTON_LINEWIDTH          "2"
#define DEF_PUSHBUTTON_OFFVALUE           "0"
#define DEF_PUSHBUTTON_OFF_BUTTON_BG      (char *)NULL
#define DEF_PUSHBUTTON_OFF_RELIEF        "flat"
#define DEF_PUSHBUTTON_ONVALUE           "1"
#define DEF_PUSHBUTTON_ON_BUTTON_BG       RGB_WHITE
#define DEF_PUSHBUTTON_ON_RELIEF      "sunken"
#define DEF_PUSHBUTTON_ACTIVE_BUTTON_RELIEF "raised"
#define DEF_PUSHBUTTON_POSTED_BUTTON_RELIEF "sunken"
#define DEF_PUSHBUTTON_PADX               "2"
#define DEF_PUSHBUTTON_PADY               "2"
#define DEF_PUSHBUTTON_RELIEF             "flat"
#define DEF_PUSHBUTTON_SHOWVALUE          "yes"
#define DEF_PUSHBUTTON_SIZE               "0"
#define DEF_PUSHBUTTON_UNDERLINE_ACTIVE   "1"

static Blt_OptionParseProc ObjToRadioButtonVar;
static Blt_OptionPrintProc RadioButtonVarToObj;
static Blt_OptionFreeProc FreeRadioButtonVarProc;
static Blt_CustomOption radioButtonVarOption = {
    ObjToRadioButtonVar, RadioButtonVarToObj, FreeRadioButtonVarProc, NULL,
};

static Blt_OptionParseProc ObjToPushButtonImageProc;
static Blt_OptionPrintProc PushButtonImageToObjProc;
static Blt_OptionFreeProc FreePushButtonImageProc;
static Blt_CustomOption pushButtonImageOption = {
    ObjToPushButtonImageProc, PushButtonImageToObjProc,
    FreePushButtonImageProc, NULL,
};


static Blt_OptionParseProc ObjToIcon;
static Blt_OptionPrintProc IconToObj;
static Blt_OptionFreeProc FreeIconProc;
static Blt_CustomOption iconOption = {
    ObjToIcon, IconToObj, FreeIconProc, NULL,
};

#ifdef notdef
static Blt_OptionFreeProc FreeIconVarProc;
static Blt_OptionParseProc ObjToIconVar;
static Blt_OptionPrintProc IconVarToObj;
static Blt_CustomOption iconVarOption = {
    ObjToIconVar, IconVarToObj, FreeIconVarProc, (ClientData)0
};
#endif

static Blt_OptionParseProc ObjToState;
static Blt_OptionPrintProc StateToObj;
static Blt_CustomOption stateOption = {
    ObjToState, StateToObj, NULL, (ClientData)0
};
#ifdef notdef
static Blt_OptionFreeProc FreeTextVarProc;
static Blt_OptionParseProc ObjToTextVar;
static Blt_OptionPrintProc TextVarToObj;
static Blt_CustomOption textVarOption = {
    ObjToTextVar, TextVarToObj, FreeTextVarProc, (ClientData)0
};
#endif

static Blt_OptionFreeProc FreeTextProc;
static Blt_OptionParseProc ObjToText;
static Blt_OptionPrintProc TextToObj;
static Blt_CustomOption textOption = {
    ObjToText, TextToObj, FreeTextProc, (ClientData)0
};

extern Blt_CustomOption bltCellOption;

/* CheckBoxStyle */
typedef struct {
    int refCount;                       /* Usage reference count.  A
                                         * reference count of zero
                                         * indicates that the style may be
                                         * freed. */
    unsigned int flags;                 /* Bit field containing both the
                                         * style type and various flags. */
    const char *name;                   /* Instance name. */
    CellStyleClass *classPtr;           /* Contains class-specific
                                         * information such as
                                         * configuration specifications and
                                         * configure, draw, layout
                                         * etc. routines. */
    Blt_HashEntry *hashPtr;             /* If non-NULL, points to the hash
                                         * table entry for the style.  A
                                         * style that's been deleted, but
                                         * still in use (non-zero reference
                                         * count) will have no hash table
                                         * entry. */
    TreeView *viewPtr;                  
    Blt_ChainLink link;                 /* If non-NULL, pointer of the
                                         * style in a list of all newly
                                         * created styles. */
    /* General style fields. */
    Tk_Cursor cursor;                   /* X Cursor */
    Icon icon;                          /* If non-NULL, is a Tk_Image to be
                                         * drawn in the cell. */
    int gap;                            /* # pixels gap between icon and
                                         * text. */
    Blt_Font font;
    XColor *activeFg;                   /* Foreground color of cell when
                                         * active. */
    XColor *disabledFg;                 /* Foreground color of cell when
                                         * disabled. */
    XColor *highlightFg;                /* Foreground color of cell when
                                         * highlighted. */
    XColor *normalFg;                   /* Normal foreground color of
                                         * cell. */
    XColor *selectFg;                   /* Foreground color of a selected
                                         * cell. If non-NULL, overrides
                                         * default foreground color
                                         * specification. */
    Blt_Bg altBg;
    Blt_Bg activeBg;                    /* Background color of cell when
                                         * active. */
    Blt_Bg disabledBg;                  /* Background color of cell when
                                         * disabled. */
    Blt_Bg highlightBg;                 /* Background color of cell when
                                         * highlighted. */
    Blt_Bg normalBg;                    /* Normal background color of
                                         * cell. */
    Blt_Bg selectBg;                    /* Background color of a selected
                                         * cell.  If non-NULL, overrides
                                         * the default background * color
                                         * specification. */
    GC activeGC;
    GC disabledGC;
    GC highlightGC;
    GC normalGC;
    GC selectGC;
    Tk_Justify justify;                 /* Indicates how the text or icon
                                         * is justified within the
                                         * column. */
    int borderWidth;                    /* Width of outer border
                                         * surrounding the entire box. */
    int relief, activeRelief;           /* Relief of outer border. */
    Tcl_Obj *fmtCmdObjPtr;              /* If non-NULL, TCL procedure
                                         * called to format the style is
                                         * invoked.*/
    Tcl_Obj *cmdObjPtr;

    /* Checkbox specific fields. */
    int size;                           /* Size of the checkbox. */
    Tcl_Obj *onValueObjPtr;             /* Text string when on. */
    Tcl_Obj *offValueObjPtr;            /* Text string when off. */
    Icon offIcon, onIcon;
    int lineWidth;                      /* Linewidth of the surrounding
                                         * box. */
    XColor *boxColor;                   /* Rectangle (box) color (grey). */
    XColor *fillColor;                  /* Fill color (white) */
    XColor *checkColor;                 /* Check color (red). */

    TextLayout *onPtr, *offPtr;
    
    Blt_Painter painter;
    Blt_Picture selectBox;
    Blt_Picture normalBox;
    Blt_Picture disabledBox;
} CheckBoxStyle;

static Blt_ConfigSpec checkBoxStyleSpecs[] =
{
    {BLT_CONFIG_BACKGROUND, "-activebackground", "activeBackground", 
        "ActiveBackground", DEF_ACTIVE_BG, 
        Blt_Offset(CheckBoxStyle, activeBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-activebg", "activeBackground"}, 
    {BLT_CONFIG_BITMASK, "-activecolors", "activeColors", "ActiveColors", 
        DEF_CHECKBOX_ACTIVE_COLORS, Blt_Offset(CheckBoxStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ACTIVE_COLORS},
    {BLT_CONFIG_SYNONYM, "-activefg", "activeForeground"},
    {BLT_CONFIG_COLOR, "-activeforeground", "activeForeground", 
        "ActiveForeground", DEF_ACTIVE_FG, 
        Blt_Offset(CheckBoxStyle, activeFg), 0},
    {BLT_CONFIG_RELIEF, "-activerelief", "activeRelief", "ActiveRelief", 
        DEF_CHECKBOX_ACTIVE_RELIEF, Blt_Offset(CheckBoxStyle, activeRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-altbg", "alternateBackground"},
    {BLT_CONFIG_BACKGROUND, "-alternatebackground", "alternateBackground", 
        "Background", DEF_ALT_BG, Blt_Offset(CheckBoxStyle, altBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background",
        DEF_NORMAL_BG, Blt_Offset(CheckBoxStyle, normalBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bd", "borderWidth"},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_PIXELS_NNEG, "-borderwidth", "borderWidth", "BorderWidth",
        DEF_CHECKBOX_BORDERWIDTH, Blt_Offset(CheckBoxStyle, borderWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_COLOR, "-boxcolor", "boxColor", "BoxColor", 
        DEF_CHECKBOX_BOX_COLOR, Blt_Offset(CheckBoxStyle, boxColor), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_POS, "-boxsize", "boxSize", "BoxSize", DEF_CHECKBOX_SIZE,
        Blt_Offset(CheckBoxStyle, size), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_COLOR, "-checkcolor", "checkColor", "CheckColor", 
        DEF_CHECKBOX_CHECK_COLOR, Blt_Offset(CheckBoxStyle, checkColor), 0},
    {BLT_CONFIG_OBJ, "-command", "command", "Command", DEF_CHECKBOX_COMMAND, 
        Blt_Offset(CheckBoxStyle, cmdObjPtr), 0},
    {BLT_CONFIG_CURSOR, "-cursor", "cursor", "Cursor", DEF_CHECKBOX_CURSOR, 
        Blt_Offset(CheckBoxStyle, cursor), 0},
    {BLT_CONFIG_BACKGROUND, "-disabledbackground", "disabledBackground",
        "DisabledBackground", DEF_DISABLE_BG, 
        Blt_Offset(CheckBoxStyle, disabledBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledforeground", "disabledForeground", 
       "DisabledForeground", DEF_DISABLE_FG, 
        Blt_Offset(CheckBoxStyle, disabledFg), 0},
    {BLT_CONFIG_SYNONYM, "-disabledbg", "disabledBackground"},
    {BLT_CONFIG_SYNONYM, "-disabledfg", "disabledForeground"},
    {BLT_CONFIG_BITMASK, "-edit", "edit", "Edit", DEF_CHECKBOX_EDITABLE, 
        Blt_Offset(CheckBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)EDITABLE},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_COLOR, "-fillcolor", "fillColor", "FillColor", 
        DEF_CHECKBOX_FILL_COLOR, Blt_Offset(CheckBoxStyle, fillColor), 
        BLT_CONFIG_NULL_OK}, 
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_CHECKBOX_FONT, 
        Blt_Offset(CheckBoxStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground", 
        DEF_NORMAL_FG, Blt_Offset(CheckBoxStyle, normalFg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-gap", "gap", "Gap", DEF_GAP, 
        Blt_Offset(CheckBoxStyle, gap), 0},
    {BLT_CONFIG_BACKGROUND, "-highlightbackground", "highlightBackground",
        "HighlightBackground", DEF_HIGHLIGHT_BG, 
        Blt_Offset(CheckBoxStyle, highlightBg), BLT_CONFIG_COLOR_ONLY},
    {BLT_CONFIG_COLOR, "-highlightforeground", "highlightForeground", 
        "HighlightForeground", DEF_HIGHLIGHT_FG, 
         Blt_Offset(CheckBoxStyle, highlightFg), 0},
    {BLT_CONFIG_SYNONYM, "-highlightbg", "highlightBackground"},
    {BLT_CONFIG_SYNONYM, "-highlightfg", "highlightForeground"},
    {BLT_CONFIG_CUSTOM, "-icon", "icon", "Icon", (char *)NULL, 
        Blt_Offset(CheckBoxStyle, icon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify", DEF_JUSTIFY, 
        Blt_Offset(CheckBoxStyle, justify), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_CHECKBOX_LINEWIDTH, Blt_Offset(CheckBoxStyle, lineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-officon", "offIcon", "OffIcon", DEF_OFF_ICON,
        Blt_Offset(CheckBoxStyle, offIcon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_OBJ, "-offvalue", "offValue", "OffValue", 
        DEF_CHECKBOX_OFFVALUE, Blt_Offset(CheckBoxStyle, offValueObjPtr), 0},
    {BLT_CONFIG_CUSTOM, "-onicon", "onIcon", "OnIcon", DEF_ON_ICON,
        Blt_Offset(CheckBoxStyle, onIcon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_OBJ, "-onvalue", "onValue", "OnValue", 
        DEF_CHECKBOX_ONVALUE, Blt_Offset(CheckBoxStyle, onValueObjPtr), 0},
    {BLT_CONFIG_RELIEF, "-relief", "relief", "Relief", DEF_CHECKBOX_RELIEF, 
        Blt_Offset(CheckBoxStyle, relief), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-selectbackground", "selectBackground", 
        "Foreground", DEF_SELECT_BG, Blt_Offset(CheckBoxStyle, selectBg), 0},
    {BLT_CONFIG_COLOR, "-selectforeground", "selectForeground", "Background",
        DEF_SELECT_FG, Blt_Offset(CheckBoxStyle, selectFg), 0},
    {BLT_CONFIG_BITMASK, "-showvalue", "showValue", "ShowValue",
        DEF_CHECKBOX_SHOWVALUE, Blt_Offset(CheckBoxStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)SHOW_VALUE},    
    {BLT_CONFIG_BITMASK, "-underlineactive", "underlineActive", 
        "UnderlineActive", DEF_CHECKBOX_UNDERLINE_ACTIVE, 
        Blt_Offset(CheckBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)UNDERLINE_ACTIVE},
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0}
};

/* ComboBoxStyle */
typedef struct {
    int refCount;                       /* Usage reference count.  A
                                         * reference count of zero
                                         * indicates that the style may be
                                         * freed. */
    unsigned int flags;                 /* Bit field containing both the
                                         * style type and various flags. */
    const char *name;                   /* Instance name. */
    CellStyleClass *classPtr;           /* Contains class-specific
                                         * information such as
                                         * configuration specifications and
                                         * configure, draw, layout
                                         * etc. routines. */
    Blt_HashEntry *hashPtr;             /* If non-NULL, points to the hash
                                         * table entry for the style.  A
                                         * style that's been deleted, but
                                         * still in use (non-zero reference
                                         * count) will have no hash table
                                         * entry. */
    TreeView *viewPtr;                  
    Blt_ChainLink link;                 /* If non-NULL, pointer of the
                                         * style in a list of all newly
                                         * created styles. */
    /* General style fields. */
    Tk_Cursor cursor;                   /* X Cursor */
    Icon icon;                          /* If non-NULL, is a Tk_Image to be
                                         * drawn in the cell. */
    int gap;                            /* # pixels gap between icon and
                                         * text. */
    Blt_Font font;
    XColor *activeFg;                   /* Foreground color of cell when
                                         * active. */
    XColor *disabledFg;                  /* Foreground color of cell when
                                         * disabled. */
    XColor *highlightFg;                /* Foreground color of cell when
                                         * highlighted. */
    XColor *normalFg;                   /* Normal foreground color of
                                         * cell. */
    XColor *selectFg;                   /* Foreground color of a selected
                                         * cell. If non-NULL, overrides
                                         * default foreground color
                                         * specification. */
    Blt_Bg altBg;
    Blt_Bg activeBg;                    /* Background color of cell when
                                         * active. */
    Blt_Bg disabledBg;                  /* Background color of cell when
                                         * disabled. */
    Blt_Bg highlightBg;                 /* Background color of cell when
                                         * highlighted. */
    Blt_Bg normalBg;                    /* Normal background color of
                                         * cell. */
    Blt_Bg selectBg;                    /* Background color of a selected
                                         * cell.  If non-NULL, overrides
                                         * the default background * color
                                         * specification. */
    GC activeGC;
    GC disabledGC;
    GC highlightGC;
    GC normalGC;
    GC selectGC;
    Tk_Justify justify;                 /* Indicates how the text or icon is
                                         * justified within the column. */
    int borderWidth;                    /* Width of outer border surrounding
                                         * the entire box. */
    int relief, activeRelief;           /* Relief of outer border. */
    Tcl_Obj *fmtCmdObjPtr;              /* If non-NULL, TCL procedure
                                         * called to format the style is
                                         * invoked.*/
    Tcl_Obj *cmdObjPtr;

    /* ComboBox-specific fields */
    int arrowBorderWidth;
    int scrollWidth;
    /*  */
    int postedRelief;

    int textLen;
    /*
     * The combobox contains an optional icon and text string. 
     */
    Tcl_Obj *iconVarObjPtr;             /* Name of TCL variable.  If
                                         * non-NULL, this variable contains
                                         * the name of an image
                                         * representing the icon.  This
                                         * overrides the value of the above
                                         * field. */
    const char *text;                   /* Text string to be displayed in
                                         * the button if an image has no
                                         * been designated. Its value is
                                         * overridden by the -textvariable
                                         * option. */
    Tcl_Obj *textVarObjPtr;             /* Name of TCL variable.  If
                                         * non-NULL, this variable contains
                                         * the text string to be displayed
                                         * in the button. This overrides
                                         * the above field. */

    int prefWidth;                      /* Desired width of window,
                                         * measured in average
                                         * characters. */
    int inset;
    short int iw, ih;
    short int width, height;
    Tcl_Obj *menuObjPtr;                /* Name of the menu to be posted by
                                         * this style. */
    Tcl_Obj *postCmdObjPtr;             /* If non-NULL, command to be
                                         * executed when this menu is
                                         * posted. */

    short int arrowWidth, arrowHeight;
    /*  
     * Arrow (button) Information:
     *
     * The arrow is a button with an optional 3D border.
     */
    Cell *postPtr;
    int arrowPad;
    int arrowRelief;
    int reqArrowWidth;
    Blt_Bg arrowBg;
    Blt_Bg activeArrowBg;
    int arrow;
    Blt_Painter painter;
    Blt_Picture downArrow;
} ComboBoxStyle;

static Blt_ConfigSpec comboBoxStyleSpecs[] =
{
    {BLT_CONFIG_BACKGROUND, "-activearrowbackground", "activeArrowBackground", 
        "ActiveArrowBackground", DEF_COMBOBOX_ACTIVE_ARROW_BG, 
        Blt_Offset(ComboBoxStyle, activeArrowBg), 0},
    {BLT_CONFIG_BACKGROUND, "-activebackground", "activeBackground", 
        "ActiveBackground", DEF_ACTIVE_BG, 
        Blt_Offset(ComboBoxStyle, activeBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-activebg", "activeBackground"},
    {BLT_CONFIG_BITMASK, "-activecolors", "activeColors", "ActiveColors", 
        DEF_COMBOBOX_ACTIVE_COLORS, Blt_Offset(ComboBoxStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ACTIVE_COLORS},
    {BLT_CONFIG_SYNONYM, "-activefg", "activeForeground"},
    {BLT_CONFIG_COLOR, "-activeforeground", "activeForeground",
        "ActiveForeground", DEF_ACTIVE_FG, 
        Blt_Offset(ComboBoxStyle, activeFg), 0},
    {BLT_CONFIG_RELIEF, "-activerelief", "activeRelief", "ActiveRelief", 
        DEF_COMBOBOX_ACTIVE_RELIEF, Blt_Offset(ComboBoxStyle, activeRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-altbg", "alternateBackground"},
    {BLT_CONFIG_BACKGROUND, "-alternatebackground", "alternateBackground", 
        "Background", DEF_ALT_BG, Blt_Offset(ComboBoxStyle, altBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_RELIEF, "-arrowrelief", "arrowRelief", "ArrowRelief",
        DEF_COMBOBOX_ARROW_RELIEF, Blt_Offset(ComboBoxStyle, arrowRelief),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-arrowbackground", "arrowBackground", 
        "ArrowBackground", DEF_COMBOBOX_ARROW_BG, 
        Blt_Offset(ComboBoxStyle, arrowBg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-arrowborderwidth", "arrowBorderWidth", 
        "ArrowBorderWidth", DEF_COMBOBOX_ARROW_BORDERWIDTH, 
        Blt_Offset(ComboBoxStyle, arrowBorderWidth), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background",
        DEF_NORMAL_BG, Blt_Offset(ComboBoxStyle, normalBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bd", "borderWidth"},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_PIXELS_NNEG, "-borderwidth", "borderWidth", "BorderWidth",
        DEF_COMBOBOX_BORDERWIDTH, Blt_Offset(ComboBoxStyle, borderWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CURSOR, "-cursor", "cursor", "Cursor", DEF_COMBOBOX_CURSOR, 
        Blt_Offset(ComboBoxStyle, cursor), 0},
    {BLT_CONFIG_BACKGROUND, "-disabledbackground", "disabledBackground",
        "DisabledBackground", DEF_DISABLE_BG, 
        Blt_Offset(ComboBoxStyle, disabledBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledforeground", "disabledForeground", 
       "DisabledForeground", DEF_DISABLE_FG, 
        Blt_Offset(ComboBoxStyle, disabledFg), 0},
    {BLT_CONFIG_SYNONYM, "-disabledbg", "disabledBackground"},
    {BLT_CONFIG_SYNONYM, "-disabledfg", "disabledForeground"},
    {BLT_CONFIG_BITMASK, "-edit", "edit", "Edit", DEF_COMBOBOX_EDITABLE, 
        Blt_Offset(ComboBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)EDITABLE},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_COMBOBOX_FONT, 
        Blt_Offset(ComboBoxStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground",
        DEF_NORMAL_FG, Blt_Offset(ComboBoxStyle, normalFg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-gap", "gap", "Gap", DEF_GAP, 
        Blt_Offset(ComboBoxStyle, gap), 0},
    {BLT_CONFIG_BACKGROUND, "-highlightbackground", "highlightBackground",
        "HighlightBackground", DEF_HIGHLIGHT_BG, 
        Blt_Offset(ComboBoxStyle, highlightBg), BLT_CONFIG_COLOR_ONLY},
    {BLT_CONFIG_COLOR, "-highlightforeground", "highlightForeground", 
        "HighlightForeground", DEF_HIGHLIGHT_FG, 
         Blt_Offset(ComboBoxStyle, highlightFg), 0},
    {BLT_CONFIG_SYNONYM, "-highlightbg", "highlightBackground"},
    {BLT_CONFIG_SYNONYM, "-highlightfg", "highlightForeground"},
    {BLT_CONFIG_CUSTOM, "-icon", "icon", "Icon", (char *)NULL, 
        Blt_Offset(ComboBoxStyle, icon), BLT_CONFIG_NULL_OK, &iconOption},
#ifdef notdef
    {BLT_CONFIG_OBJ, "-iconvariable", "iconVariable", "IconVariable", 
        DEF_COMBOBOX_ICON_VARIABLE, Blt_Offset(ComboBoxStyle, iconVarObjPtr), 
        BLT_CONFIG_NULL_OK},
#endif
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify", DEF_JUSTIFY, 
        Blt_Offset(ComboBoxStyle, justify), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-menu", "menu", "Menu", DEF_COMBOBOX_MENU, 
        Blt_Offset(ComboBoxStyle, menuObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_OBJ, "-postcommand", "postCommand", "PostCommand", 
        DEF_COMBOBOX_POST_CMD, Blt_Offset(ComboBoxStyle, postCmdObjPtr), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_CUSTOM, "-postcell", "postCell", "PostCell", (char *)NULL, 
        Blt_Offset(ComboBoxStyle, postPtr), BLT_CONFIG_NULL_OK, &bltCellOption},
    {BLT_CONFIG_RELIEF, "-postedrelief", "postedRelief", "PostedRelief", 
        DEF_COMBOBOX_POSTED_RELIEF, Blt_Offset(ComboBoxStyle, postedRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_RELIEF, "-relief", "relief", "Relief", DEF_COMBOBOX_RELIEF, 
        Blt_Offset(ComboBoxStyle, relief), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-selectbackground", "selectBackground", 
        "Foreground", DEF_SELECT_BG, Blt_Offset(ComboBoxStyle, selectBg), 0},
    {BLT_CONFIG_COLOR, "-selectforeground", "selectForeground", "Background",
        DEF_SELECT_FG, Blt_Offset(ComboBoxStyle, selectFg), 0},
    {BLT_CONFIG_CUSTOM, "-state", "state", "State", DEF_COMBOBOX_STATE, 
        Blt_Offset(ComboBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        &stateOption},
    {BLT_CONFIG_CUSTOM, "-text", "text", "Text", DEF_COMBOBOX_TEXT, 
        Blt_Offset(ComboBoxStyle, text), 0, &textOption},
#ifdef notdef
    {BLT_CONFIG_OBJ, "-textvariable", "textVariable", "TextVariable", 
        DEF_COMBOBOX_TEXT_VARIABLE, Blt_Offset(ComboBoxStyle, textVarObjPtr), 
        BLT_CONFIG_NULL_OK},
#endif
    {BLT_CONFIG_BITMASK, "-underlineactive", "underlineActive", 
        "UnderlineActive", DEF_COMBOBOX_UNDERLINE_ACTIVE, 
        Blt_Offset(ComboBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)UNDERLINE_ACTIVE},
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0}
};

/* ImageBoxStyle */
typedef struct {
    int refCount;                       /* Usage reference count.  A
                                         * reference count of zero
                                         * indicates that the style may be
                                         * freed. */
    unsigned int flags;                 /* Bit field containing both the
                                         * style type and various flags. */
    const char *name;                   /* Instance name. */
    CellStyleClass *classPtr;           /* Contains class-specific
                                         * information such as
                                         * configuration specifications and
                                         * configure, draw, layout
                                         * etc. routines. */
    Blt_HashEntry *hashPtr;             /* If non-NULL, points to the hash
                                         * table entry for the style.  A
                                         * style that's been deleted, but
                                         * still in use (non-zero reference
                                         * count) will have no hash table
                                         * entry. */
    TreeView *viewPtr;                  
    Blt_ChainLink link;                 /* If non-NULL, pointer of the
                                         * style in a list of all newly
                                         * created styles. */
    /* General style fields. */
    Tk_Cursor cursor;                   /* X Cursor */
    Icon icon;                          /* If non-NULL, is a Tk_Image to be
                                         * drawn in the cell. */
    int gap;                            /* # pixels gap between icon and
                                         * text. */
    Blt_Font font;
    XColor *activeFg;                   /* Foreground color of cell when
                                         * active. */
    XColor *disabledFg;                  /* Foreground color of cell when
                                         * disabled. */
    XColor *highlightFg;                /* Foreground color of cell when
                                         * highlighted. */
    XColor *normalFg;                   /* Normal foreground color of
                                         * cell. */
    XColor *selectFg;                   /* Foreground color of a selected
                                         * cell. If non-NULL, overrides
                                         * default foreground color
                                         * specification. */
    Blt_Bg altBg;
    Blt_Bg activeBg;                    /* Background color of cell when
                                         * active. */
    Blt_Bg disabledBg;                  /* Background color of cell when
                                         * disabled. */
    Blt_Bg highlightBg;                 /* Background color of cell when
                                         * highlighted. */
    Blt_Bg normalBg;                    /* Normal background color of
                                         * cell. */
    Blt_Bg selectBg;                    /* Background color of a selected
                                         * cell.  If non-NULL, overrides
                                         * the default background * color
                                         * specification. */
    GC activeGC;
    GC disabledGC;
    GC highlightGC;
    GC normalGC;
    GC selectGC;
    int borderWidth;                    /* Width of outer border
                                         * surrounding the entire box. */
    Tk_Justify justify;                 /* Indicates how the text or icon
                                         * is justified within the
                                         * column. */
    int relief, activeRelief;           /* Relief of outer border. */
    Tcl_Obj *cmdObjPtr;

    /* ImageBox-specific fields */
    Tcl_Obj *iconMapObjPtr;
    Tcl_Obj *textMapObjPtr;
    Blt_Pad padX, padY;
} ImageBoxStyle;

static Blt_ConfigSpec imageBoxStyleSpecs[] =
{
    {BLT_CONFIG_BACKGROUND, "-activebackground", "activeBackground", 
        "ActiveBackground", DEF_ACTIVE_BG, 
        Blt_Offset(ImageBoxStyle, activeBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-activebg", "activeBackground"}, 
    {BLT_CONFIG_SYNONYM, "-activefg", "activeFackground"}, 
    {BLT_CONFIG_BITMASK, "-activecolors", "activeColors", "ActiveColors", 
        DEF_IMAGEBOX_ACTIVE_COLORS, Blt_Offset(ImageBoxStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ACTIVE_COLORS},
    {BLT_CONFIG_COLOR, "-activeforeground", "activeForeground", 
        "ActiveForeground", DEF_ACTIVE_FG, 
        Blt_Offset(ImageBoxStyle, activeFg), 0},
    {BLT_CONFIG_RELIEF, "-activerelief", "activeRelief", "ActiveRelief", 
        DEF_IMAGEBOX_ACTIVE_RELIEF, Blt_Offset(ImageBoxStyle, activeRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-altbg", "alternateBackground"},
    {BLT_CONFIG_BACKGROUND, "-alternatebackground", "alternateBackground", 
        "Background", DEF_ALT_BG, Blt_Offset(ImageBoxStyle, altBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background",
        DEF_NORMAL_BG, Blt_Offset(ImageBoxStyle, normalBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bd", "borderWidth"},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_PIXELS_NNEG, "-borderwidth", "borderWidth", "BorderWidth",
        DEF_IMAGEBOX_BORDERWIDTH, Blt_Offset(ImageBoxStyle, borderWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-command", "command", "Command", DEF_IMAGEBOX_COMMAND, 
        Blt_Offset(ImageBoxStyle, cmdObjPtr), 0},
    {BLT_CONFIG_CURSOR, "-cursor", "cursor", "Cursor", DEF_IMAGEBOX_CURSOR, 
        Blt_Offset(ImageBoxStyle, cursor), 0},
    {BLT_CONFIG_BACKGROUND, "-disabledbackground", "disabledBackground",
        "DisabledBackground", DEF_DISABLE_BG, 
        Blt_Offset(ImageBoxStyle, disabledBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledforeground", "disabledForeground", 
       "DisabledForeground", DEF_DISABLE_FG, 
        Blt_Offset(ImageBoxStyle, disabledFg), 0},
    {BLT_CONFIG_SYNONYM, "-disabledbg", "disabledBackground"},
    {BLT_CONFIG_SYNONYM, "-disabledfg", "disabledForeground"},
    {BLT_CONFIG_BITMASK, "-edit", "edit", "Edit", DEF_IMAGEBOX_EDITABLE, 
        Blt_Offset(ImageBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)EDITABLE},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_IMAGEBOX_FONT,
        Blt_Offset(ImageBoxStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground", 
        DEF_NORMAL_FG, Blt_Offset(ImageBoxStyle, normalFg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-gap", "gap", "Gap", DEF_GAP, 
        Blt_Offset(ImageBoxStyle, gap), 0},
    {BLT_CONFIG_BACKGROUND, "-highlightbackground", "highlightBackground", 
        "HighlightBackground", DEF_HIGHLIGHT_BG, 
        Blt_Offset(ImageBoxStyle, highlightBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-highlightbg", "highlightBackground"}, 
    {BLT_CONFIG_SYNONYM, "-highlightfg", "highlightForeground"}, 
    {BLT_CONFIG_COLOR, "-highlightforeground", "highlightForeground", 
        "HighlightForeground", DEF_HIGHLIGHT_FG, 
        Blt_Offset(ImageBoxStyle, highlightFg), 0},
    {BLT_CONFIG_CUSTOM, "-icon", "icon", "Icon", DEF_ICON, 
        Blt_Offset(ImageBoxStyle, icon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_OBJ, "-iconmap", "iconMap", "IconMap", DEF_ICON_MAP,
        Blt_Offset(ImageBoxStyle, iconMapObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify", DEF_JUSTIFY, 
        Blt_Offset(ImageBoxStyle, justify), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-padx", "padX", "PadX", DEF_IMAGEBOX_PADX, 
       Blt_Offset(ImageBoxStyle, padX), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-pady", "padY", "PadY", DEF_IMAGEBOX_PADY, 
       Blt_Offset(ImageBoxStyle, padY), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_RELIEF, "-relief", "relief", "Relief", DEF_IMAGEBOX_RELIEF, 
        Blt_Offset(ImageBoxStyle, relief), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-selectbackground", "selectBackground", 
        "Foreground", DEF_SELECT_BG, Blt_Offset(ImageBoxStyle, selectBg), 0},
    {BLT_CONFIG_COLOR, "-selectforeground", "selectForeground", "Background",
        DEF_SELECT_FG, Blt_Offset(ImageBoxStyle, selectFg), 0},
    {BLT_CONFIG_BITMASK, "-showvalue", "showValue", "ShowValue", 
        DEF_IMAGEBOX_SHOW_TEXT, Blt_Offset(ImageBoxStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)SHOW_VALUE},
    {BLT_CONFIG_OBJ, "-textmap", "textMap", "TextMap", DEF_TEXT_MAP,
        Blt_Offset(ImageBoxStyle, textMapObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-underlineactive", "underlineActive", 
        "UnderlineActive", DEF_IMAGEBOX_UNDERLINE_ACTIVE, 
        Blt_Offset(ImageBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)UNDERLINE_ACTIVE},
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, 
        0, 0}
};

/* 
 * PushButtonStyle --
 *
 *      Treats the cell as a toggle button.
 *
 *      Has 1 or 2 images representing on/off images. Set the tree variable
 *      associated with the cell to on/off value.  The on/off values may be
 *      specified, but default to 1/0.
 */
typedef struct {
    int refCount;                       /* Usage reference count.  A
                                         * reference count of zero
                                         * indicates that the style may be
                                         * freed. */
    unsigned int flags;                 /* Bit fields containing various
                                         * flags. */
    const char *name;                   /* Instance name. */
    CellStyleClass *classPtr;           /* Contains class-specific
                                         * information such as
                                         * configuration specifications and
                                         * routines how to configure, draw,
                                         * layout, etc the cell according
                                         * to the style. */
    Blt_HashEntry *hashPtr;             /* If non-NULL, points to the hash
                                         * table entry for the style.  A
                                         * style that's been deleted, but
                                         * still in use (non-zero reference
                                         * count) will have no hash table
                                         * entry. */
    TreeView *viewPtr;                  /* Widget using this style. */
    Blt_ChainLink link;                 /* If non-NULL, pointer of the
                                         * style in a list of all newly
                                         * created styles. */
    /* General style fields. */
    Tk_Cursor cursor;                   /* X Cursor */
    Icon icon;                          /* If non-NULL, is a Tk_Image to be
                                         * drawn in the cell. */
    int gap;                            /* # pixels gap between icon and
                                         * text. */
    Blt_Font font;
    XColor *activeFg;                   /* Color of the text when the cell
                                         * is active. */
    XColor *disabledFg;                  /* Color of the text when the cell
                                         * is disabled. */
    XColor *highlightFg;                /* Color of the text when the cell
                                         * is highlighted. */
    XColor *normalFg;                   /* Normal color of the text. */
    XColor *selectFg;                   /* Color of the text when the cell
                                         * is selected. */
    Blt_Bg altBg;                       /* Alternative normal
                                         * background. */
    Blt_Bg activeBg;                    /* Background color of the button
                                         * when the pointer is over it. */
    Blt_Bg disabledBg;                  /* Background color when the cell
                                         * is disabled. */
    Blt_Bg highlightBg;                 /* Background color when the cell
                                         * is highlighted. */
    Blt_Bg normalBg;                    /* Normal background color of
                                         * cell. */
    Blt_Bg selectBg;                    /* Background color when the cell
                                         * is selected. */
    GC activeGC;                        /* Graphics context of active
                                         * text. */
    GC disabledGC;                       /* Graphics context of disabled
                                         * text. */
    GC highlightGC;                     /* Graphics context of highlighted
                                         * text. */
    GC normalGC;                        /* Graphics context of normal
                                         * text. */
    GC selectGC;                        /* Graphics context of selected
                                         * text. */
    Tk_Justify justify;                 /* Indicates how the text or icon
                                         * is justified within the
                                         * column. */
    int borderWidth;                    /* Width of outer border
                                         * surrounding the entire box. */
    int relief, activeRelief;           /* Relief of outer border. */
    Tcl_Obj *fmtCmdObjPtr;              /* If non-NULL, TCL procedure
                                         * called to format the style is
                                         * invoked.*/
    Tcl_Obj *cmdObjPtr;                 /* If non-NULL, TCL procedure
                                         * called to format the style is
                                         * invoked.*/
    /* PushButton-specific fields. */
    Blt_Bg onButtonBg;                  /* Background color of the button
                                         * when the button is on. */
    Blt_Bg offButtonBg;                 /* Background color of the button
                                         * when the button is off. */
    Blt_Bg activeButtonBg;              /* Background color of the button
                                         * when the point is over the
                                         * button. */
    Tk_Image onImage, offImage;
    Icon onIcon, offIcon;
    
    Tcl_Obj *onTextObjPtr;             /* Text string when on. */
    Tcl_Obj *offTextObjPtr;            /* Text string when off. */
    Tcl_Obj *onValueObjPtr;             /* If non-NULL, the "on" value
                                         * that is set to corresponding 
                                         * tree variable. Defaults to 1.*/
    Tcl_Obj *offValueObjPtr;            /* If non-NULL, the "off" value
                                         * that is set to corresponding 
                                         * tree variable. Defaults to 0.*/
    Blt_Pad padX, padY;
    int onRelief, offRelief, activeButtonRelief, postedButtonRelief;
} PushButtonStyle;

static Blt_ConfigSpec pushButtonStyleSpecs[] =
{
    {BLT_CONFIG_BACKGROUND, "-activebackground", "activeBackground", 
        "ActiveBackground", DEF_ACTIVE_BG,
        Blt_Offset(PushButtonStyle, activeBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-activebg", "activeBackground"}, 
    {BLT_CONFIG_BITMASK, "-activecolors", "activeColors", "ActiveColors", 
        DEF_CHECKBOX_ACTIVE_COLORS, Blt_Offset(PushButtonStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ACTIVE_COLORS},
    {BLT_CONFIG_BACKGROUND, "-activebuttonbackground", "activeButtonBackground", 
        "ActiveButtonBackground", DEF_PUSHBUTTON_ACTIVE_BUTTON_BG,
        Blt_Offset(PushButtonStyle, activeButtonBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_RELIEF, "-activebuttonrelief", "activeButtonRelief",
        "ActiveButtonRelief", DEF_PUSHBUTTON_ACTIVE_BUTTON_RELIEF,
        Blt_Offset(PushButtonStyle, activeButtonRelief),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-activefg", "activeForeground"},
    {BLT_CONFIG_COLOR, "-activeforeground", "activeForeground", 
        "ActiveForeground", DEF_ACTIVE_FG, 
        Blt_Offset(PushButtonStyle, activeFg), 0},
    {BLT_CONFIG_RELIEF, "-activerelief", "activeRelief", "ActiveRelief", 
        DEF_PUSHBUTTON_ACTIVE_RELIEF, Blt_Offset(PushButtonStyle, activeRelief),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-altbg", "alternateBackground"},
    {BLT_CONFIG_BACKGROUND, "-alternatebackground", "alternateBackground", 
        "Background", DEF_ALT_BG, Blt_Offset(PushButtonStyle, altBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background",
        DEF_NORMAL_BG, Blt_Offset(PushButtonStyle, normalBg),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bd", "borderWidth"},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_PIXELS_NNEG, "-borderwidth", "borderWidth", "BorderWidth",
        DEF_CHECKBOX_BORDERWIDTH, Blt_Offset(PushButtonStyle, borderWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-command", "command", "Command", DEF_CHECKBOX_COMMAND, 
        Blt_Offset(PushButtonStyle, cmdObjPtr), 0},
    {BLT_CONFIG_CURSOR, "-cursor", "cursor", "Cursor", DEF_CHECKBOX_CURSOR, 
        Blt_Offset(PushButtonStyle, cursor), 0},
    {BLT_CONFIG_BACKGROUND, "-disabledbackground", "disabledBackground",
        "DisabledBackground", DEF_DISABLE_BG, 
        Blt_Offset(PushButtonStyle, disabledBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledforeground", "disabledForeground", 
       "DisabledForeground", DEF_DISABLE_FG, 
        Blt_Offset(PushButtonStyle, disabledFg), 0},
    {BLT_CONFIG_SYNONYM, "-disabledbg", "disabledBackground"},
    {BLT_CONFIG_SYNONYM, "-disabledfg", "disabledForeground"},
    {BLT_CONFIG_BITMASK, "-edit", "edit", "Edit", DEF_CHECKBOX_EDITABLE, 
        Blt_Offset(PushButtonStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)EDITABLE},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_CHECKBOX_FONT, 
        Blt_Offset(PushButtonStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground", 
        DEF_NORMAL_FG, Blt_Offset(PushButtonStyle, normalFg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-gap", "gap", "Gap", DEF_GAP, 
        Blt_Offset(PushButtonStyle, gap), 0},
    {BLT_CONFIG_BACKGROUND, "-highlightbackground", "highlightBackground",
        "HighlightBackground", DEF_HIGHLIGHT_BG, 
        Blt_Offset(PushButtonStyle, highlightBg), BLT_CONFIG_COLOR_ONLY},
    {BLT_CONFIG_COLOR, "-highlightforeground", "highlightForeground", 
        "HighlightForeground", DEF_HIGHLIGHT_FG, 
         Blt_Offset(PushButtonStyle, highlightFg), 0},
    {BLT_CONFIG_SYNONYM, "-highlightbg", "highlightBackground"},
    {BLT_CONFIG_SYNONYM, "-highlightfg", "highlightForeground"},
    {BLT_CONFIG_CUSTOM, "-icon", "icon", "Icon", (char *)NULL, 
        Blt_Offset(PushButtonStyle, icon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_CUSTOM, "-onicon", "onIcon", "OnIcon", DEF_ON_ICON,
        Blt_Offset(PushButtonStyle, onIcon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify", DEF_JUSTIFY, 
        Blt_Offset(PushButtonStyle, justify), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-offbackground", "offBackground", "OffBackground",
        DEF_PUSHBUTTON_OFF_BUTTON_BG, Blt_Offset(PushButtonStyle, offButtonBg),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_CUSTOM, "-officon", "offIcon", "OffIcon", DEF_OFF_ICON,
        Blt_Offset(PushButtonStyle, offIcon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_CUSTOM, "-offimage", "offImage", "OffImage", (char *)NULL, 
        Blt_Offset(PushButtonStyle, offImage), BLT_CONFIG_NULL_OK,
        &pushButtonImageOption},
    {BLT_CONFIG_RELIEF, "-offrelief", "offRelief", "OffRelief",
        DEF_PUSHBUTTON_ON_RELIEF, Blt_Offset(PushButtonStyle, offRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-offtext", "offText", "OffText", (char *)NULL, 
       Blt_Offset(PushButtonStyle, offTextObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_OBJ, "-offvalue", "offValue", "OffValue", (char *)NULL, 
       Blt_Offset(PushButtonStyle, offValueObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BACKGROUND, "-onbackground", "onBackground", "OnBackground",
        DEF_PUSHBUTTON_ON_BUTTON_BG, Blt_Offset(PushButtonStyle, onButtonBg), 0},
    {BLT_CONFIG_CUSTOM, "-onimage", "onImage", "OnImage", (char *)NULL, 
        Blt_Offset(PushButtonStyle, onImage), BLT_CONFIG_NULL_OK,
        &pushButtonImageOption},
    {BLT_CONFIG_RELIEF, "-onrelief", "onRelief", "OnRelief",
        DEF_PUSHBUTTON_ON_RELIEF, Blt_Offset(PushButtonStyle, onRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-ontext", "onText", "OnText", (char *)NULL, 
       Blt_Offset(PushButtonStyle, onTextObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_OBJ, "-onvalue", "onValue", "OnValue", (char *)NULL, 
       Blt_Offset(PushButtonStyle, onValueObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PAD, "-padx", "padX", "PadX", DEF_PUSHBUTTON_PADX, 
       Blt_Offset(PushButtonStyle, padX), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-pady", "padY", "PadY", DEF_PUSHBUTTON_PADY, 
       Blt_Offset(PushButtonStyle, padY), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_RELIEF, "-postedbuttondrelief", "postedButtonRelief",
        "PostedButtonRelief", DEF_PUSHBUTTON_POSTED_BUTTON_RELIEF,
        Blt_Offset(PushButtonStyle, postedButtonRelief),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_RELIEF, "-relief", "relief", "Relief", DEF_CHECKBOX_RELIEF, 
        Blt_Offset(PushButtonStyle, relief), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-selectbackground", "selectBackground", 
        "Foreground", DEF_SELECT_BG, Blt_Offset(PushButtonStyle, selectBg), 0},
    {BLT_CONFIG_COLOR, "-selectforeground", "selectForeground", "Background",
        DEF_SELECT_FG, Blt_Offset(PushButtonStyle, selectFg), 0},
    {BLT_CONFIG_BITMASK, "-showvalue", "showValue", "ShowValue",
        DEF_CHECKBOX_SHOWVALUE, Blt_Offset(PushButtonStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)SHOW_VALUE},    
    {BLT_CONFIG_BITMASK, "-underlineactive", "underlineActive", 
        "UnderlineActive", DEF_CHECKBOX_UNDERLINE_ACTIVE, 
        Blt_Offset(PushButtonStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)UNDERLINE_ACTIVE},
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0}
};

/* Radiobutton Style */
typedef struct {
    int refCount;                       /* Usage reference count.  A
                                         * reference count of zero
                                         * indicates that the style may be
                                         * freed. */
    unsigned int flags;                 /* Bit field containing both the
                                         * style type and various flags. */
    const char *name;                   /* Instance name. */
    CellStyleClass *classPtr;           /* Contains class-specific
                                         * information such as
                                         * configuration specifications and
                                         * configure, draw, layout
                                         * etc. routines. */
    Blt_HashEntry *hashPtr;             /* If non-NULL, points to the hash
                                         * table entry for the style.  A
                                         * style that's been deleted, but
                                         * still in use (non-zero reference
                                         * count) will have no hash table
                                         * entry. */
    TreeView *viewPtr;                  
    Blt_ChainLink link;                 /* If non-NULL, pointer of the
                                         * style in a list of all newly
                                         * created styles. */
    /* General style fields. */
    Tk_Cursor cursor;                   /* X Cursor */
    Icon icon;                          /* If non-NULL, is a Tk_Image to be
                                         * drawn in the cell. */
    int gap;                            /* # pixels gap between icon and
                                         * text. */
    Blt_Font font;
    XColor *activeFg;                   /* Foreground color of cell when
                                         * active. */
    XColor *disabledFg;                  /* Foreground color of cell when
                                         * disabled. */
    XColor *highlightFg;                /* Foreground color of cell when
                                         * highlighted. */
    XColor *normalFg;                   /* Normal foreground color of
                                         * cell. */
    XColor *selectFg;                   /* Foreground color of a selected
                                         * cell. If non-NULL, overrides
                                         * default foreground color
                                         * specification. */
    Blt_Bg altBg;
    Blt_Bg activeBg;                    /* Background color of cell when
                                         * active. */
    Blt_Bg disabledBg;                  /* Background color of cell when
                                         * disabled. */
    Blt_Bg highlightBg;                 /* Background color of cell when
                                         * highlighted. */
    Blt_Bg normalBg;                    /* Normal background color of
                                         * cell. */
    Blt_Bg selectBg;                    /* Background color of a selected
                                         * cell.  If non-NULL, overrides
                                         * the default background * color
                                         * specification. */
    GC activeGC;
    GC disabledGC;
    GC highlightGC;
    GC normalGC;
    GC selectGC;
    Tk_Justify justify;                 /* Indicates how the text or icon
                                         * is justified within the
                                         * column. */
    int borderWidth;                    /* Width of outer border
                                         * surrounding the entire box. */
    int relief, activeRelief;           /* Relief of outer border. */
    Tcl_Obj *fmtCmdObjPtr;              /* If non-NULL, TCL procedure
                                         * called to format the style is
                                         * invoked.*/
    Tcl_Obj *cmdObjPtr;

    /* Radiobutton specific fields. */
    Tcl_Obj *iconMapObjPtr;
    Tcl_Obj *textMapObjPtr;
    int size;                           /* Size of the radiobutton. */
    Tcl_Obj *varObjPtr;                 /* Name of a TCL variable containing
                                         * the on-string. */
    Tcl_Obj *onValueObjPtr;            /* Name of a TCL variable containing
                                         * the on-string. */
    int lineWidth;                      /* Linewidth of the surrounding
                                         * box. */
    XColor *boxColor;                   /* Rectangle (box) color (grey). */
    XColor *fillColor;                  /* Fill color (white) */
    XColor *checkColor;                 /* Check color (red). */

    int state;

    Blt_Painter painter;
} RadioButtonStyle;

static Blt_ConfigSpec radioButtonStyleSpecs[] =
{
    {BLT_CONFIG_BACKGROUND, "-activebackground", "activeBackground", 
        "ActiveBackground", DEF_ACTIVE_BG, 
        Blt_Offset(RadioButtonStyle, activeBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-activebg", "activeBackground"}, 
    {BLT_CONFIG_BITMASK, "-activecolors", "activeColors", "ActiveColors", 
        DEF_RADIOBUTTON_ACTIVE_COLORS, Blt_Offset(RadioButtonStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ACTIVE_COLORS},
    {BLT_CONFIG_SYNONYM, "-activefg", "activeForeground"},
    {BLT_CONFIG_COLOR, "-activeforeground", "activeForeground", 
        "ActiveForeground", DEF_ACTIVE_FG, 
        Blt_Offset(RadioButtonStyle, activeFg), 0},
    {BLT_CONFIG_RELIEF, "-activerelief", "activeRelief", "ActiveRelief", 
        DEF_RADIOBUTTON_ACTIVE_RELIEF, Blt_Offset(RadioButtonStyle, activeRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-altbg", "alternateBackground"},
    {BLT_CONFIG_BACKGROUND, "-alternatebackground", "alternateBackground", 
        "Background", DEF_ALT_BG, Blt_Offset(RadioButtonStyle, altBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background",
        DEF_NORMAL_BG, Blt_Offset(RadioButtonStyle, normalBg),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bd", "borderWidth"},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_PIXELS_NNEG, "-borderwidth", "borderWidth", "BorderWidth",
        DEF_RADIOBUTTON_BORDERWIDTH, Blt_Offset(RadioButtonStyle, borderWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_POS, "-boxsize", "boxSize", "BoxSize", 
        DEF_RADIOBUTTON_SIZE, Blt_Offset(RadioButtonStyle, size), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-command", "command", "Command", DEF_RADIOBUTTON_COMMAND, 
        Blt_Offset(RadioButtonStyle, cmdObjPtr), 0},
    {BLT_CONFIG_CURSOR, "-cursor", "cursor", "Cursor", DEF_RADIOBUTTON_CURSOR, 
        Blt_Offset(RadioButtonStyle, cursor), 0},
    {BLT_CONFIG_BACKGROUND, "-disabledbackground", "disabledBackground",
        "DisabledBackground", DEF_DISABLE_BG, 
        Blt_Offset(RadioButtonStyle, disabledBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledforeground", "disabledForeground", 
       "DisabledForeground", DEF_DISABLE_FG, 
        Blt_Offset(RadioButtonStyle, disabledFg), 0},
    {BLT_CONFIG_SYNONYM, "-disabledbg", "disabledBackground"},
    {BLT_CONFIG_SYNONYM, "-disabledfg", "disabledForeground"},
    {BLT_CONFIG_BITMASK, "-edit", "edit", "Edit", DEF_RADIOBUTTON_EDITABLE, 
        Blt_Offset(RadioButtonStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)EDITABLE},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_RADIOBUTTON_FONT, 
        Blt_Offset(RadioButtonStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground", 
        DEF_NORMAL_FG, Blt_Offset(RadioButtonStyle, normalFg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-gap", "gap", "Gap", DEF_GAP, 
        Blt_Offset(RadioButtonStyle, gap), 0},
    {BLT_CONFIG_BACKGROUND, "-highlightbackground", "highlightBackground",
        "HighlightBackground", DEF_HIGHLIGHT_BG, 
        Blt_Offset(RadioButtonStyle, highlightBg), BLT_CONFIG_COLOR_ONLY},
    {BLT_CONFIG_COLOR, "-highlightforeground", "highlightForeground", 
        "HighlightForeground", DEF_HIGHLIGHT_FG, 
         Blt_Offset(RadioButtonStyle, highlightFg), 0},
    {BLT_CONFIG_SYNONYM, "-highlightbg", "highlightBackground"},
    {BLT_CONFIG_SYNONYM, "-highlightfg", "highlightForeground"},
    {BLT_CONFIG_CUSTOM, "-icon", "icon", "Icon", (char *)NULL, 
        Blt_Offset(RadioButtonStyle, icon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_OBJ, "-iconmap", "iconMap", "IconMap", DEF_ICON_MAP,
        Blt_Offset(RadioButtonStyle, iconMapObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify", DEF_JUSTIFY, 
        Blt_Offset(RadioButtonStyle, justify), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_RADIOBUTTON_LINEWIDTH, Blt_Offset(RadioButtonStyle, lineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_COLOR, "-checkcolor", "checkColor", "CheckColor", 
        DEF_RADIOBUTTON_INDICATOR_COLOR, Blt_Offset(RadioButtonStyle, 
        checkColor), 0},
    {BLT_CONFIG_COLOR, "-boxcolor", "boxColor", "BoxColor", 
        DEF_RADIOBUTTON_BOX_COLOR, Blt_Offset(RadioButtonStyle, boxColor), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fillcolor", "fillColor", "FillColor", 
        DEF_RADIOBUTTON_FILL_COLOR, Blt_Offset(RadioButtonStyle, fillColor), 0},
    {BLT_CONFIG_CUSTOM, "-variable", "variable", "Variable", 
        DEF_RADIOBUTTON_VARIABLE, Blt_Offset(RadioButtonStyle, varObjPtr),
        BLT_CONFIG_NULL_OK, &radioButtonVarOption},
    {BLT_CONFIG_RELIEF, "-relief", "relief", "Relief", DEF_RADIOBUTTON_RELIEF, 
        Blt_Offset(RadioButtonStyle, relief), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-selectbackground", "selectBackground", 
        "Foreground", DEF_SELECT_BG, Blt_Offset(RadioButtonStyle, selectBg), 
        0},
    {BLT_CONFIG_COLOR, "-selectforeground", "selectForeground", "Background",
        DEF_SELECT_FG, Blt_Offset(RadioButtonStyle, selectFg), 0},
    {BLT_CONFIG_BITMASK, "-showvalue", "showValue", "ShowValue",
        DEF_RADIOBUTTON_SHOWVALUE, Blt_Offset(RadioButtonStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)SHOW_VALUE},    
    {BLT_CONFIG_OBJ, "-textmap", "textMap", "TextMap", DEF_TEXT_MAP,
        Blt_Offset(RadioButtonStyle, textMapObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-underlineactive", "underlineActive", 
        "UnderlineActive", DEF_RADIOBUTTON_UNDERLINE_ACTIVE, 
        Blt_Offset(RadioButtonStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)UNDERLINE_ACTIVE},
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0}
};

/* 
 * TextBoxStyle --
 *
 *      Treats the cell as a plain text box that can be edited (via a popup
 *      text editor widget).  The text box consists of an option icon, and
 *      a text string.  The icon may be to the left or right of the text.
 */
typedef struct {
    int refCount;                       /* Usage reference count.  A
                                         * reference count of zero
                                         * indicates that the style is no
                                         * longer used and may be freed. */
    unsigned int flags;                 /* Bit fields containing various
                                         * flags. */
    const char *name;                   /* Instance name. */
    CellStyleClass *classPtr;           /* Contains class-specific
                                         * information such as
                                         * configuration specifications and
                                         * routines how to configure, draw,
                                         * layout, etc the cell according
                                         * to the style. */
    Blt_HashEntry *hashPtr;             /* If non-NULL, points to the hash
                                         * table entry for the style.  A
                                         * style that's been deleted, but
                                         * still in use (non-zero reference
                                         * count) will have no hash table
                                         * entry. */
    TreeView *viewPtr;                  /* Treeview widget containing this 
                                         * style. */
    Blt_ChainLink link;                 /* If non-NULL, pointer of the
                                         * style in a list of all newly
                                         * created styles. */
    /* General style fields. */
    Tk_Cursor cursor;                   /* X Cursor */
    Icon icon;                          /* If non-NULL, is a Tk_Image to be
                                         * drawn in the cell. */
    int gap;                            /* # pixels gap between icon and
                                         * text. */
    Blt_Font font;
    XColor *activeFg;                   /* Foreground color of cell when
                                         * active. */
    XColor *disabledFg;                  /* Foreground color of cell when
                                         * disabled. */
    XColor *highlightFg;                /* Foreground color of cell when
                                         * highlighted. */
    XColor *normalFg;                   /* Normal foreground color of
                                         * cell. */
    XColor *selectFg;                   /* Foreground color of a selected
                                         * cell. If non-NULL, overrides
                                         * default foreground color
                                         * specification. */
    Blt_Bg altBg;                       /* Alternative normal
                                         * background. */
    Blt_Bg activeBg;                    /* Background color of cell when
                                         * active. */
    Blt_Bg disabledBg;                  /* Background color of cell when
                                         * disabled. */
    Blt_Bg highlightBg;                 /* Background color of cell when
                                         * highlighted. */
    Blt_Bg normalBg;                    /* Normal background color of
                                         * cell. */
    Blt_Bg selectBg;                    /* Background color of a selected
                                         * cell.  If non-NULL, overrides
                                         * the default background * color
                                         * specification. */
    GC activeGC;                        /* Graphics context of active
                                         * text. */
    GC disabledGC;                      /* Graphics context of disabled
                                         * text. */
    GC highlightGC;                     /* Graphics context of highlighted
                                         * text. */
    GC normalGC;                        /* Graphics context of normal
                                         * text. */
    GC selectGC;                        /* Graphics context of selected
                                         * text. */
    Tk_Justify justify;                 /* Indicates how the text or icon
                                         * is justified within the
                                         * column. */
    int borderWidth;                    /* Width of outer border
                                         * surrounding the entire box. */
    int relief, activeRelief;           /* Relief of outer border. */
    Tcl_Obj *fmtCmdObjPtr;              /* If non-NULL, TCL procedure
                                         * called to format the style is
                                         * invoked.*/
    Tcl_Obj *cmdObjPtr;

    /* TextBox-specific fields */
    Tcl_Obj *iconMapObjPtr;
    Tcl_Obj *textMapObjPtr;
    Tcl_Obj *editorObjPtr;             /* If non-NULL, TCL procedure
                                         * called to allow the user to edit
                                         * the text string. */
    int side;                           /* Position of the text in relation to
                                         * the icon.  */
} TextBoxStyle;

static Blt_ConfigSpec textBoxStyleSpecs[] =
{
    {BLT_CONFIG_BACKGROUND, "-activebackground", "activeBackground", 
        "ActiveBackground", DEF_ACTIVE_BG, 
        Blt_Offset(TextBoxStyle, activeBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-activebg", "activeBackground"},
    {BLT_CONFIG_BITMASK, "-activecolors", "activeColors", "ActiveColors", 
        DEF_TEXTBOX_ACTIVE_COLORS, Blt_Offset(TextBoxStyle, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ACTIVE_COLORS},
    {BLT_CONFIG_SYNONYM, "-activefg", "activeForeground"},
    {BLT_CONFIG_COLOR, "-activeforeground", "activeForeground", 
        "ActiveForeground", DEF_ACTIVE_FG,
        Blt_Offset(TextBoxStyle, activeFg), 0},
    {BLT_CONFIG_RELIEF, "-activerelief", "activeRelief", "ActiveRelief", 
        DEF_TEXTBOX_ACTIVE_RELIEF, Blt_Offset(TextBoxStyle, activeRelief), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-altbg", "alternateBackground"},
    {BLT_CONFIG_BACKGROUND, "-alternatebackground", "alternateBackground", 
        "Background", DEF_ALT_BG, Blt_Offset(TextBoxStyle, altBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background",
        DEF_NORMAL_BG, Blt_Offset(TextBoxStyle, normalBg), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bd", "borderWidth"},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_PIXELS_NNEG, "-borderwidth", "borderWidth", "BorderWidth",
        DEF_TEXTBOX_BORDERWIDTH, Blt_Offset(TextBoxStyle, borderWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-command", "command", "Command", DEF_TEXTBOX_COMMAND, 
        Blt_Offset(TextBoxStyle, fmtCmdObjPtr), 0},
    {BLT_CONFIG_CURSOR, "-cursor", "cursor", "Cursor", DEF_TEXTBOX_CURSOR, 
        Blt_Offset(TextBoxStyle, cursor), 0},
    {BLT_CONFIG_BACKGROUND, "-disabledbackground", "disabledBackground",
        "DisabledBackground", DEF_DISABLE_BG, 
        Blt_Offset(TextBoxStyle, disabledBg), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledforeground", "disabledForeground", 
       "DisabledForeground", DEF_DISABLE_FG, 
        Blt_Offset(TextBoxStyle, disabledFg), 0},
    {BLT_CONFIG_SYNONYM, "-disabledbg", "disabledBackground"},
    {BLT_CONFIG_SYNONYM, "-disabledfg", "disabledForeground"},
    {BLT_CONFIG_BITMASK, "-edit", "edit", "Edit", DEF_TEXTBOX_EDITABLE, 
        Blt_Offset(TextBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)EDITABLE},
    {BLT_CONFIG_OBJ, "-editor", "editor", "Editor", DEF_TEXTBOX_EDITOR, 
        Blt_Offset(TextBoxStyle, editorObjPtr), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_TEXTBOX_FONT, 
        Blt_Offset(TextBoxStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground", 
        DEF_NORMAL_FG, Blt_Offset(TextBoxStyle, normalFg), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-gap", "gap", "Gap", DEF_GAP, 
        Blt_Offset(TextBoxStyle, gap), 0},
    {BLT_CONFIG_BACKGROUND, "-highlightbackground", "highlightBackground",
        "HighlightBackground", DEF_HIGHLIGHT_BG, 
        Blt_Offset(TextBoxStyle, highlightBg), BLT_CONFIG_COLOR_ONLY},
    {BLT_CONFIG_SYNONYM, "-highlightbg", "highlightBackground"},
    {BLT_CONFIG_SYNONYM, "-highlightfg", "highlightForeground"},
    {BLT_CONFIG_COLOR, "-highlightforeground", "highlightForeground", 
        "HighlightForeground", DEF_HIGHLIGHT_FG, 
        Blt_Offset(TextBoxStyle, highlightFg), 0},
    {BLT_CONFIG_CUSTOM, "-icon", "icon", "Icon", (char *)NULL, 
        Blt_Offset(TextBoxStyle, icon), BLT_CONFIG_NULL_OK, &iconOption},
    {BLT_CONFIG_OBJ, "-iconmap", "iconMap", "IconMap", DEF_ICON_MAP,
        Blt_Offset(TextBoxStyle, iconMapObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify", DEF_JUSTIFY, 
        Blt_Offset(TextBoxStyle, justify), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_RELIEF, "-relief", "relief", "Relief", DEF_TEXTBOX_RELIEF, 
        Blt_Offset(TextBoxStyle, relief), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BACKGROUND, "-selectbackground", "selectBackground", 
        "Foreground", DEF_SELECT_BG, Blt_Offset(TextBoxStyle, selectBg), 0},
    {BLT_CONFIG_COLOR, "-selectforeground", "selectForeground", "Background",
        DEF_SELECT_FG, Blt_Offset(TextBoxStyle, selectFg), 0},
    {BLT_CONFIG_SIDE, "-side", "side", "side", DEF_TEXTBOX_SIDE, 
        Blt_Offset(TextBoxStyle, side), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-textmap", "textMap", "TextMap", DEF_TEXT_MAP,
        Blt_Offset(TextBoxStyle, textMapObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-underlineactive", "underlineActive", 
        "UnderlineActive", DEF_TEXTBOX_UNDERLINE_ACTIVE, 
        Blt_Offset(TextBoxStyle, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)UNDERLINE_ACTIVE},
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, 
        0, 0}
};

static CellStyleConfigureProc TextBoxStyleConfigureProc;
static CellStyleGeometryProc TextBoxStyleGeometryProc;
static CellStyleDrawProc TextBoxStyleDrawProc;
static CellStyleFreeProc TextBoxStyleFreeProc;

static CellStyleClass textBoxStyleClass = {
    "textbox",
    "TextBoxStyle",
    textBoxStyleSpecs,
    TextBoxStyleConfigureProc,
    TextBoxStyleGeometryProc,
    TextBoxStyleDrawProc,
    NULL,                               /* identProc */
    TextBoxStyleFreeProc,
};

static CellStyleConfigureProc CheckBoxStyleConfigureProc;
static CellStyleGeometryProc CheckBoxStyleGeometryProc;
static CellStyleDrawProc CheckBoxStyleDrawProc;
static CellStyleIdentifyProc CheckBoxStyleIdentifyProc;
static CellStyleFreeProc CheckBoxStyleFreeProc;

static CellStyleClass checkBoxStyleClass = {
    "checkbox",
    "CheckBoxStyle",
    checkBoxStyleSpecs,
    CheckBoxStyleConfigureProc,
    CheckBoxStyleGeometryProc,
    CheckBoxStyleDrawProc,
    CheckBoxStyleIdentifyProc,          
    CheckBoxStyleFreeProc,
};

static CellStyleConfigureProc ComboBoxStyleConfigureProc;
static CellStyleGeometryProc ComboBoxStyleGeometryProc;
static CellStyleDrawProc ComboBoxStyleDrawProc;
static CellStyleIdentifyProc ComboBoxStyleIdentifyProc;
static CellStyleFreeProc ComboBoxStyleFreeProc;

static CellStyleClass comboBoxClass = {
    "combobox", 
    "ComboBoxStyle", 
    comboBoxStyleSpecs,
    ComboBoxStyleConfigureProc,
    ComboBoxStyleGeometryProc,
    ComboBoxStyleDrawProc,
    ComboBoxStyleIdentifyProc,          
    ComboBoxStyleFreeProc,
};

static CellStyleConfigureProc ImageBoxStyleConfigureProc;
static CellStyleDrawProc ImageBoxStyleDrawProc;
static CellStyleGeometryProc ImageBoxStyleGeometryProc;
static CellStyleFreeProc ImageBoxStyleFreeProc;

static CellStyleClass imageBoxStyleClass = {
    "imagebox",
    "ImageBoxStyle",
    imageBoxStyleSpecs,
    ImageBoxStyleConfigureProc,
    ImageBoxStyleGeometryProc,
    ImageBoxStyleDrawProc,
    NULL,                               /* identProc */
    ImageBoxStyleFreeProc,
};

static CellStyleConfigureProc PushButtonStyleConfigureProc;
static CellStyleGeometryProc PushButtonStyleGeometryProc;
static CellStyleDrawProc PushButtonStyleDrawProc;
static CellStyleIdentifyProc PushButtonStyleIdentifyProc;
static CellStyleFreeProc PushButtonStyleFreeProc;

static CellStyleClass pushButtonStyleClass = {
    "pushbutton",
    "PushButtonStyle",
    pushButtonStyleSpecs,
    PushButtonStyleConfigureProc,
    PushButtonStyleGeometryProc,
    PushButtonStyleDrawProc,
    PushButtonStyleIdentifyProc,          
    PushButtonStyleFreeProc,
};

static CellStyleConfigureProc RadioButtonStyleConfigureProc;
static CellStyleGeometryProc RadioButtonStyleGeometryProc;
static CellStyleDrawProc RadioButtonStyleDrawProc;
static CellStyleIdentifyProc RadioButtonStyleIdentifyProc;
static CellStyleFreeProc RadioButtonStyleFreeProc;

static CellStyleClass radioButtonStyleClass = {
    "radiobutton",
    "RadioButtonStyle",
    radioButtonStyleSpecs,
    RadioButtonStyleConfigureProc,
    RadioButtonStyleGeometryProc,
    RadioButtonStyleDrawProc,
    RadioButtonStyleIdentifyProc,          
    RadioButtonStyleFreeProc,
};

static int
RowSelected(Entry *entryPtr)
{
    Blt_HashEntry *hPtr;
    TreeView *viewPtr;

    viewPtr = entryPtr->viewPtr;
    hPtr = Blt_FindHashEntry(&viewPtr->sel.table, (char *)entryPtr);
    return (hPtr != NULL);
}

INLINE static CellStyle *
GetCurrentStyle(TreeView *viewPtr, Column *colPtr, Cell *cellPtr)
{
    if ((cellPtr != NULL) && (cellPtr->stylePtr != NULL)) {
        return cellPtr->stylePtr;
    }
    if ((colPtr != NULL) && (colPtr->stylePtr != NULL)) {
        return colPtr->stylePtr;
    }
    return viewPtr->stylePtr;
}

/* 
 *---------------------------------------------------------------------------
 *
 * PropagateStyleChanges --
 *
 *      Mark the cells using this style so that their geometry will be
 *      recomputed.  When a style causes the cell to change its size
 *      (usually by changing the font), we need to tell the widget which
 *      cells to re-measure.  This routine check which cells are currently
 *      using this style and marks them.
 *
 *---------------------------------------------------------------------------
 */
static void
PropagateStyleChanges(CellStyle *cellStylePtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;
    TreeView *viewPtr;

    viewPtr = cellStylePtr->viewPtr;
    for (hPtr = Blt_FirstHashEntry(&viewPtr->entries.table, &iter); 
         hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
        Entry *entryPtr;
        Cell *cellPtr;

        entryPtr = Blt_GetHashValue(hPtr);
        for (cellPtr = entryPtr->cells; cellPtr != NULL; 
             cellPtr = cellPtr->nextPtr) {
            CellStyle *stylePtr;

            stylePtr = GetCurrentStyle(viewPtr, cellPtr->colPtr, cellPtr);
            if (stylePtr == cellStylePtr) {
                cellPtr->flags |= GEOMETRY;
                entryPtr->flags |= GEOMETRY;
                viewPtr->flags |= LAYOUT_PENDING;
            }
        }
    }
}
            
static void
FreeIcon(Icon icon)
{
    struct _Icon *iconPtr = icon;

    iconPtr->refCount--;
    if (iconPtr->refCount == 0) {
        TreeView *viewPtr;

        viewPtr = iconPtr->viewPtr;
        Blt_DeleteHashEntry(&viewPtr->iconTable, iconPtr->hashPtr);
        Tk_FreeImage(iconPtr->tkImage);
        Blt_Free(iconPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * IconChangedProc
 *
 *      Called when the image changes for the icon used in a cell style.
 *      Everything using style (cells, rows, and columns) are marked dirty.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
IconChangedProc(ClientData clientData, int x, int y, int width, int height,
                int imageWidth, int imageHeight)        
{
    CellStyle *stylePtr = clientData;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    viewPtr->flags |= GEOMETRY;
}

static Icon
GetIcon(CellStyle *stylePtr, const char *iconName)
{
    Blt_HashEntry *hPtr;
    int isNew;
    struct _Icon *iconPtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    hPtr = Blt_CreateHashEntry(&viewPtr->iconTable, iconName, &isNew);
    if (isNew) {
        Tk_Image tkImage;
        int w, h;

        tkImage = Tk_GetImage(viewPtr->interp, viewPtr->tkwin,(char *)iconName, 
                IconChangedProc, stylePtr);
        if (tkImage == NULL) {
            Blt_DeleteHashEntry(&viewPtr->iconTable, hPtr);
            return NULL;
        }
        Tk_SizeOfImage(tkImage, &w, &h);
        iconPtr = Blt_AssertMalloc(sizeof(struct _Icon));
        iconPtr->viewPtr  = viewPtr;
        iconPtr->tkImage  = tkImage;
        iconPtr->hashPtr  = hPtr;
        iconPtr->refCount = 1;
        iconPtr->width    = w;
        iconPtr->height   = h;
        Blt_SetHashValue(hPtr, iconPtr);
    } else {
        iconPtr = Blt_GetHashValue(hPtr);
        iconPtr->refCount++;
    }
    return iconPtr;
}

static Tcl_Obj *
FormatCell(CellStyle *stylePtr, Cell *cellPtr)
{
    Column *colPtr;
    Tcl_Obj *valueObjPtr, *fmtCmdObjPtr;
    Entry *rowPtr;

    if (cellPtr->textObjPtr != NULL) {
        Tcl_DecrRefCount(cellPtr->textObjPtr);
        cellPtr->textObjPtr = NULL;
    }
#ifdef notdef
    if (cellPtr->icon != NULL) {
        FreeIcon(cellPtr->icon);
        cellPtr->icon = NULL;
    }
#endif
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    if (GetData(rowPtr, colPtr->key, &valueObjPtr) != TCL_OK) {
        return NULL;                            /* No data ??? */
    }
    if (valueObjPtr == NULL) {
        return NULL;
    }
    if (stylePtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = stylePtr->fmtCmdObjPtr;
    } else if (colPtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = colPtr->fmtCmdObjPtr;
    } else {
        fmtCmdObjPtr = NULL;
    }
    if (fmtCmdObjPtr != NULL) {
        Tcl_Interp *interp = rowPtr->viewPtr->interp;
        Tcl_Obj *fmtCmdObjPtr, *objPtr;
        int result;
        
        fmtCmdObjPtr = Tcl_DuplicateObj(colPtr->fmtCmdObjPtr);
        objPtr = Tcl_NewLongObj(Blt_Tree_NodeId(rowPtr->node));
        /* Add the node Id */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, objPtr);
        /* And the cell value. */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, valueObjPtr);
        Tcl_IncrRefCount(fmtCmdObjPtr);
        result = Tcl_EvalObjEx(interp, fmtCmdObjPtr, TCL_EVAL_GLOBAL);
        Tcl_DecrRefCount(fmtCmdObjPtr);
        if (result != TCL_OK) {
            Tcl_BackgroundError(interp);
            return NULL;
        }
        objPtr = Tcl_GetObjResult(interp);
        /* Need to make a copy of the result. */
        Tcl_IncrRefCount(objPtr);
        cellPtr->textObjPtr = objPtr;
        return objPtr;
    } else {
        Tcl_IncrRefCount(valueObjPtr);
        cellPtr->textObjPtr = valueObjPtr;
        return valueObjPtr;
    }
    return NULL;
}


static Tcl_Obj *
FormatComboBoxStyleCell(CellStyle *cellStylePtr, Cell *cellPtr)
{
    Column *colPtr;
    Tcl_Obj *valueObjPtr, *fmtCmdObjPtr;
    Entry *rowPtr;
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)cellStylePtr;
    Tcl_Interp *interp;

    interp = stylePtr->viewPtr->interp;
    if (cellPtr->textObjPtr != NULL) {
        Tcl_DecrRefCount(cellPtr->textObjPtr);
        cellPtr->textObjPtr = NULL;
    }
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    /* Get the value of the tree variable. */
    if (GetData(rowPtr, colPtr->key, &valueObjPtr) != TCL_OK) {
        return NULL;                            /* No data ??? */
    }
    if (valueObjPtr == NULL) {
        return NULL;
    }
    if (stylePtr->menuObjPtr != NULL) {
        const char *iconName;
        const char *text;

        /* Process the value through the menu. */
        if (Blt_ComboMenu_FindItem(interp, stylePtr->menuObjPtr,
                valueObjPtr, &text, &iconName) != TCL_ERROR) {
            Tcl_Obj *textObjPtr;
            
            textObjPtr = Tcl_NewStringObj(text, -1);
            Tcl_IncrRefCount(textObjPtr);
            if (cellPtr->textObjPtr != NULL) {
                Tcl_DecrRefCount(cellPtr->textObjPtr);
            }
            cellPtr->textObjPtr = textObjPtr;
            if (iconName != NULL) {
                Icon icon;

                icon = GetIcon(cellStylePtr, iconName);
                if (icon != NULL) {
                    if (cellPtr->icon != NULL) {
                        FreeIcon(cellPtr->icon);
                    }
                    cellPtr->icon = icon;
                }
            }
            return valueObjPtr;
        }
    }
    if (stylePtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = stylePtr->fmtCmdObjPtr;
    } else if (colPtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = colPtr->fmtCmdObjPtr;
    } else {
        fmtCmdObjPtr = NULL;
    }
    if (fmtCmdObjPtr != NULL) {
        Tcl_Obj *fmtCmdObjPtr, *objPtr;
        int result;
        
        fmtCmdObjPtr = Tcl_DuplicateObj(colPtr->fmtCmdObjPtr);
        objPtr = Tcl_NewLongObj(Blt_Tree_NodeId(rowPtr->node));
        /* Add the node Id */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, objPtr);
        /* And the cell value. */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, valueObjPtr);
        Tcl_IncrRefCount(fmtCmdObjPtr);
        result = Tcl_EvalObjEx(interp, fmtCmdObjPtr, TCL_EVAL_GLOBAL);
        Tcl_DecrRefCount(fmtCmdObjPtr);
        if (result != TCL_OK) {
            Tcl_BackgroundError(interp);
            return NULL;
        }
        objPtr = Tcl_GetObjResult(interp);
        /* Need to make a copy of the result. */
        Tcl_IncrRefCount(objPtr);
        cellPtr->textObjPtr = objPtr;
        return objPtr;
    } else {
        Tcl_IncrRefCount(valueObjPtr);
        cellPtr->textObjPtr = valueObjPtr;
        return valueObjPtr;
    }
    return NULL;
}

static int
UpdateTextVariable(Tcl_Interp *interp, ComboBoxStyle *stylePtr) 
{
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    if (viewPtr->postPtr != NULL) {
        Tcl_Obj *resultObjPtr, *objPtr;

        objPtr = FormatCell((CellStyle *)stylePtr, viewPtr->postPtr);
        Tcl_IncrRefCount(objPtr);
        resultObjPtr = Tcl_ObjSetVar2(interp, stylePtr->textVarObjPtr, NULL, 
                objPtr, TCL_GLOBAL_ONLY | TCL_LEAVE_ERR_MSG);
        Tcl_DecrRefCount(objPtr);
        if (resultObjPtr == NULL) {
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

#ifdef notdef
static int
UpdateIconVariable(Tcl_Interp *interp, ComboBoxStyle *stylePtr) 
{
    Tcl_Obj *resultObjPtr, *objPtr;
    
    if (stylePtr->icon != NULL) {
        objPtr = Tcl_NewStringObj(IconName(stylePtr->icon), -1);
    } else {
        objPtr = Tcl_NewStringObj("", -1);
    }
    Tcl_IncrRefCount(objPtr);
    resultObjPtr = Tcl_ObjSetVar2(interp, stylePtr->iconVarObjPtr, NULL, 
        objPtr, TCL_GLOBAL_ONLY | TCL_LEAVE_ERR_MSG);
    Tcl_DecrRefCount(objPtr);
    if (resultObjPtr == NULL) {
        return TCL_ERROR;
    }
    return TCL_OK;
}
#endif

static void
SetTextFromObj(ComboBoxStyle *stylePtr, Tcl_Obj *objPtr) 
{
    Cell *cellPtr;
    Column *colPtr;
    Entry *rowPtr;
    TreeView *viewPtr = stylePtr->viewPtr;

    cellPtr = viewPtr->activeCellPtr;
    if (cellPtr == NULL) {
        return;                         /* No cell is active. */
    }
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;
    Blt_Tree_SetScalarVariableByUid(viewPtr->interp, viewPtr->tree, rowPtr->node,
        colPtr->key, objPtr);
    cellPtr->flags |= GEOMETRY;
    colPtr->flags  |= GEOMETRY;
    rowPtr->flags |= GEOMETRY;
    stylePtr->viewPtr->flags |= GEOMETRY;
    Blt_TreeView_EventuallyRedraw(viewPtr);
}

static char *
GetInterpResult(Tcl_Interp *interp)
{
#define MAX_ERR_MSG     1023
    static char mesg[MAX_ERR_MSG+1];

    strncpy(mesg, Tcl_GetStringResult(interp), MAX_ERR_MSG);
    mesg[MAX_ERR_MSG] = '\0';
    return mesg;
}

/*ARGSUSED*/
static void
FreeIconProc(ClientData clientData, Display *display, char *widgRec, int offset)
{
    Icon *iconPtr = (Icon *)(widgRec + offset);

    if (*iconPtr != NULL) {
        FreeIcon(*iconPtr);
        *iconPtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToIcon --
 *
 *      Convert the name of an icon into a Tk image.
 *
 * Results:
 *      If the string is successfully converted, TCL_OK is returned.
 *      Otherwise, TCL_ERROR is returned and an error message is left in
 *      interpreter's result field.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToIcon(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          Tcl_Obj *objPtr, char *widgRec, int offset, int flags)    
{
    Icon *iconPtr = (Icon *)(widgRec + offset);
    CellStyle *stylePtr = (CellStyle *)widgRec;
    Icon icon;
    int length;
    const char *string;

    string = Tcl_GetStringFromObj(objPtr, &length);
    icon = NULL;
    if (length > 0) {
        icon = GetIcon(stylePtr, string);
        if (icon == NULL) {
            return TCL_ERROR;
        }
    }
    if (*iconPtr != NULL) {
        FreeIcon(*iconPtr);
    }
    *iconPtr = icon;
#ifdef notdef
    if (strcmp(stylePtr->classPtr->className, "ComboBoxStyle") == 0) {
        ComboBoxStyle *comboPtr = (ComboBoxStyle *)stylePtr;

        if (comboPtr->iconVarObjPtr != NULL) {
            if (UpdateIconVariable(interp, comboPtr) != TCL_OK) {
                return TCL_ERROR;
            }
        }
    }
#endif
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * IconToObj --
 *
 *      Converts the icon into its string representation (its name).
 *
 * Results:
 *      The name of the icon is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
IconToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
          char *widgRec, int offset, int flags)     
{
    Icon icon = *(Icon *)(widgRec + offset);

    if (icon == NULL) {
        return Tcl_NewStringObj("", -1);
    }
    return Tcl_NewStringObj(Blt_Image_Name((icon)->tkImage), -1);
}
/*
 *---------------------------------------------------------------------------
 *
 * PushButtonImageChangedProc
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
PushButtonImageChangedProc(ClientData clientData, int x, int y, int width,
                           int height, int imageWidth, int imageHeight)   
{
    PushButtonStyle *stylePtr = clientData;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    viewPtr->flags |= GEOMETRY;
    Blt_TreeView_EventuallyRedraw(viewPtr);
}


/*ARGSUSED*/
static void
FreePushButtonImageProc(ClientData clientData, Display *display, char *widgRec,
                        int offset)
{
    Tk_Image *tkImagePtr = (Tk_Image *)(widgRec + offset);

    if (*tkImagePtr != NULL) {
        Tk_FreeImage(*tkImagePtr);
        *tkImagePtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToPushButtonImageProc --
 *
 *      Convert the name of an icon into a Tk image.
 *
 * Results:
 *      If the string is successfully converted, TCL_OK is returned.
 *      Otherwise, TCL_ERROR is returned and an error message is left in
 *      interpreter's result field.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPushButtonImageProc(ClientData clientData, Tcl_Interp *interp,
                         Tk_Window tkwin, Tcl_Obj *objPtr, char *widgRec,
                         int offset, int flags)    
{
    Tk_Image *tkImagePtr = (Tk_Image *)(widgRec + offset);
    PushButtonStyle *stylePtr = (PushButtonStyle *)widgRec;
    int length;
    const char *imageName;
    Tk_Image tkImage;

    if (objPtr == NULL) {
        if (*tkImagePtr != NULL) {
            Tk_FreeImage(*tkImagePtr);
        }
        tkImagePtr = NULL;
        return TCL_OK;
    }
    imageName = Tcl_GetStringFromObj(objPtr, &length);
    tkImage = Tk_GetImage(interp, tkwin, imageName, PushButtonImageChangedProc,
                          stylePtr);
    if (tkImage == NULL) {
        return TCL_ERROR;
    }
    if (*tkImagePtr != NULL) {
        Tk_FreeImage(*tkImagePtr);
    }
    *tkImagePtr = tkImage;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PushButtonImageToObjProc --
 *
 *      Converts the icon into its string representation (its name).
 *
 * Results:
 *      The name of the icon is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PushButtonImageToObjProc(ClientData clientData, Tcl_Interp *interp,
                         Tk_Window tkwin, char *widgRec, int offset, int flags) 
{
    Tk_Image tkImage = *(Tk_Image *)(widgRec + offset);

    if (tkImage == NULL) {
        return Tcl_NewStringObj("", -1);
    }
    return Tcl_NewStringObj(Blt_Image_Name(tkImage), -1);
}

/*
 *---------------------------------------------------------------------------
 * 
 * TextVarTraceProc --
 *
 *      This procedure is invoked when someone changes the text variable
 *      associated with a cell in the treeview.  
 *
 * Results:
 *      NULL is always returned.
 *
 *---------------------------------------------------------------------------
 */
static char *
TextVarTraceProc(
    ClientData clientData,              /* Information about the item. */
    Tcl_Interp *interp,                 /* Interpreter containing variable. */
    const char *name1,                  /* First part of variable's name. */
    const char *name2,                  /* Second part of variable's name. */
    int flags)                          /* Describes what just happened. */
{
    ComboBoxStyle *stylePtr = clientData;

    assert(stylePtr->textVarObjPtr != NULL);
    if (flags & TCL_INTERP_DESTROYED) {
        return NULL;                    /* Interpreter is going away. */

    }
    /*
     * If the variable is being unset, then re-establish the trace.
     */
    if (flags & TCL_TRACE_UNSETS) {
        if (flags & TCL_TRACE_DESTROYED) {
            Tcl_SetVar(interp, name1, stylePtr->text, TCL_GLOBAL_ONLY);
            Tcl_TraceVar(interp, name1, TRACE_VAR_FLAGS, TextVarTraceProc, 
                clientData);
            stylePtr->flags |= TEXT_VAR_TRACED;
        }
        Blt_TreeView_EventuallyRedraw(stylePtr->viewPtr);
        return NULL;
    }
    if (flags & TCL_TRACE_WRITES) {
        Tcl_Obj *valueObjPtr;

        /*
         * Update the combobutton's text with the value of the variable,
         * unless the widget already has that value.  This happens when the
         * variable changes the value because we changed it because someone
         * typed in the entry.
         */
        valueObjPtr = Tcl_ObjGetVar2(interp, stylePtr->textVarObjPtr, NULL, 
                TCL_GLOBAL_ONLY | TCL_LEAVE_ERR_MSG);
        if (valueObjPtr == NULL) {
            return GetInterpResult(interp);
        } else {
            SetTextFromObj(stylePtr, valueObjPtr);
        }
    }
    Blt_TreeView_EventuallyRedraw(stylePtr->viewPtr);
    return NULL;
}

#ifdef notdef
/*
 *---------------------------------------------------------------------------
 * 
 * IconVarTraceProc --
 *
 *      This procedure is invoked when someone changes the state
 *      variable associated with combobutton. 
 *
 * Results:
 *      NULL is always returned.
 *
 *---------------------------------------------------------------------------
 */
static char *
IconVarTraceProc(
    ClientData clientData,              /* Information about the item. */
    Tcl_Interp *interp,                 /* Interpreter containing variable. */
    const char *name1,                  /* First part of variable's name. */
    const char *name2,                  /* Second part of variable's name. */
    int flags)                          /* Describes what just happened. */
{
    ComboBoxStyle *stylePtr = clientData;

    assert(stylePtr->iconVarObjPtr != NULL);
    if (flags & TCL_INTERP_DESTROYED) {
        return NULL;                    /* Interpreter is going away. */

    }
    /*
     * If the variable is being unset, then re-establish the trace.
     */
    if (flags & TCL_TRACE_UNSETS) {
        if (flags & TCL_TRACE_DESTROYED) {
            Tcl_SetVar(interp, name1, IconName(stylePtr->icon),TCL_GLOBAL_ONLY);
            Tcl_TraceVar(interp, name1, TRACE_VAR_FLAGS, IconVarTraceProc, 
                clientData);
            stylePtr->flags |= ICON_VAR_TRACED;
        }
        return NULL;
    } 
   if (flags & TCL_TRACE_WRITES) {
        TreeView *viewPtr;
        Cell *cellPtr;
        
        viewPtr = stylePtr->viewPtr;
        cellPtr = stylePtr->postPtr;
        if (stylePtr->postPtr != NULL) {
            const char *iconName;
            int length;
            Icon icon;
            Tcl_Obj *valueObjPtr;
            
            /*
             * Update the cell icon.
             */
            valueObjPtr = Tcl_ObjGetVar2(interp, stylePtr->iconVarObjPtr, NULL, 
                TCL_GLOBAL_ONLY | TCL_LEAVE_ERR_MSG);
            if (valueObjPtr == NULL) {
                return GetInterpResult(interp);
            }
            iconName = Tcl_GetStringFromObj(valueObjPtr, &length); 
            if (length > 0) {
                icon = GetIcon((CellStyle *)stylePtr, iconName);
                if (icon == NULL) {
                    return GetInterpResult(interp);
                }
            } else {
                icon = NULL;
            }
            if (cellPtr->icon != NULL) {
                FreeIcon(cellPtr->icon);
            }
            cellPtr->icon = icon;
            viewPtr->flags |= GEOMETRY;
            Blt_TreeView_EventuallyRedraw(stylePtr->viewPtr);
        }
    }
    return NULL;
}

/*ARGSUSED*/
static void
FreeIconVarProc(
    ClientData clientData,
    Display *display,                   /* Not used. */
    char *widgRec,
    int offset)
{
    Tcl_Obj **objPtrPtr = (Tcl_Obj **)(widgRec + offset);

    if (*objPtrPtr != NULL) {
        ComboBoxStyle *stylePtr = (ComboBoxStyle *)widgRec;

        Tcl_UntraceVar(stylePtr->viewPtr->interp, Tcl_GetString(*objPtrPtr), 
                TRACE_VAR_FLAGS, IconVarTraceProc, stylePtr);
        Tcl_DecrRefCount(*objPtrPtr);
        *objPtrPtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToIconVar --
 *
 *      Convert the variable to a traced variable.
 *
 * Results:
 *      The return value is a standard TCL result.  The icon variable is
 *      written into the widget record.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToIconVar(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
             Tcl_Obj *objPtr, char *widgRec, int offset, int flags)    
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)(widgRec);
    Tcl_Obj **objPtrPtr = (Tcl_Obj **)(widgRec + offset);
    char *varName;
    Tcl_Obj *valueObjPtr;

    /* Remove the current trace on the variable. */
    if (*objPtrPtr != NULL) {
        Tcl_UntraceVar(interp, Tcl_GetString(*objPtrPtr), TRACE_VAR_FLAGS, 
                       IconVarTraceProc, stylePtr);
        Tcl_DecrRefCount(*objPtrPtr);
        *objPtrPtr = NULL;
    }
    varName = Tcl_GetString(objPtr);
    if ((varName[0] == '\0') && (flags & BLT_CONFIG_NULL_OK)) {
        return TCL_OK;
    }

    valueObjPtr = Tcl_ObjGetVar2(interp, objPtr, NULL, TCL_GLOBAL_ONLY);
    if (valueObjPtr != NULL) {
        Icon icon;

        icon = GetIcon((CellStyle *)stylePtr, Tcl_GetString(valueObjPtr));
        if (icon == NULL) {
            return TCL_ERROR;
        }
        if (stylePtr->icon != NULL) {
            FreeIcon(stylePtr->icon);
        }
        stylePtr->icon = icon;
    }
    *objPtrPtr = objPtr;
    Tcl_IncrRefCount(objPtr);
    Tcl_TraceVar(interp, varName, TRACE_VAR_FLAGS, IconVarTraceProc, stylePtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * IconVarToObj --
 *
 *      Return the name of the style.
 *
 * Results:
 *      The name representing the icon variable is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
IconVarToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
             char *widgRec, int offset, int flags)     
{
    Tcl_Obj *objPtr = *(Tcl_Obj **)(widgRec + offset);

    if (objPtr == NULL) {
        objPtr = Tcl_NewStringObj("", -1);
    } 
    return objPtr;
}
#endif

/*
 *---------------------------------------------------------------------------
 * 
 * RadioButtonVarTraceProc --
 *
 *      This procedure is invoked when someone changes the text variable
 *      associated with a cell in the treeview.  
 *
 * Results:
 *      NULL is always returned.
 *
 *---------------------------------------------------------------------------
 */
static char *
RadioButtonVarTraceProc(
    ClientData clientData,              /* Information about the item. */
    Tcl_Interp *interp,                 /* Interpreter containing variable. */
    const char *name1,                  /* First part of variable's name. */
    const char *name2,                  /* Second part of variable's name. */
    int flags)                          /* Describes what just happened. */
{
    RadioButtonStyle *stylePtr = clientData;

    assert(stylePtr->varObjPtr != NULL);
    if (flags & TCL_INTERP_DESTROYED) {
        return NULL;                    /* Interpreter is going away. */

    }
    /*
     * If the variable is being unset, then re-establish the trace.
     */
    if (flags & TCL_TRACE_UNSETS) {
        if (flags & TCL_TRACE_DESTROYED) {
            const char *string;
            
            if (stylePtr->onValueObjPtr == NULL) {
                string = "";
            } else {
                string = Tcl_GetString(stylePtr->onValueObjPtr);
            }
            Tcl_SetVar(interp, name1, string, TCL_GLOBAL_ONLY);
            Tcl_TraceVar(interp, name1, TRACE_VAR_FLAGS,
                         RadioButtonVarTraceProc, clientData);
            stylePtr->flags |= RADIOBUTTON_VAR_TRACED;
        }
        Blt_TreeView_EventuallyRedraw(stylePtr->viewPtr);
        return NULL;
    }
    if (flags & TCL_TRACE_WRITES) {
        Tcl_Obj *valueObjPtr;

        /*
         * Update the radiobutton's text with the value of the variable,
         * unless the widget already has that value.  
         */
        valueObjPtr = Tcl_ObjGetVar2(interp, stylePtr->varObjPtr, NULL, 
                TCL_GLOBAL_ONLY | TCL_LEAVE_ERR_MSG);
        if (valueObjPtr == NULL) {
            return GetInterpResult(interp);
        } else {
            Tcl_IncrRefCount(valueObjPtr);
            if (stylePtr->onValueObjPtr != NULL) {
                Tcl_DecrRefCount(stylePtr->onValueObjPtr);
            }
            stylePtr->onValueObjPtr = valueObjPtr;
        }
    }
    Blt_TreeView_EventuallyRedraw(stylePtr->viewPtr);
    return NULL;
}

/*ARGSUSED*/
static void
FreeRadioButtonVarProc(
    ClientData clientData,
    Display *display,                   /* Not used. */
    char *widgRec,
    int offset)
{
    Tcl_Obj **objPtrPtr = (Tcl_Obj **)(widgRec + offset);

    if (*objPtrPtr != NULL) {
        RadioButtonStyle *stylePtr = (RadioButtonStyle *)widgRec;

        Tcl_UntraceVar(stylePtr->viewPtr->interp, Tcl_GetString(*objPtrPtr), 
                TRACE_VAR_FLAGS, RadioButtonVarTraceProc, stylePtr);
        Tcl_DecrRefCount(*objPtrPtr);
        *objPtrPtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToRadioButtonVar --
 *
 *      Convert the radiobutton variable to a traced variable.
 *
 * Results:
 *      The return value is a standard TCL result.  The radiobutton
 *      variable is written into the widget record.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToRadioButtonVar(ClientData clientData, Tcl_Interp *interp,
                    Tk_Window tkwin, Tcl_Obj *objPtr, char *widgRec,
                    int offset, int flags)    
{
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)(widgRec);
    Tcl_Obj **objPtrPtr = (Tcl_Obj **)(widgRec + offset);
    char *varName;
    Tcl_Obj *valueObjPtr;

    /* Remove the current trace on the variable. */
    if (*objPtrPtr != NULL) {
        Tcl_UntraceVar(interp, Tcl_GetString(*objPtrPtr), TRACE_VAR_FLAGS, 
                       RadioButtonVarTraceProc, stylePtr);
        Tcl_DecrRefCount(*objPtrPtr);
        *objPtrPtr = NULL;
    }
    varName = Tcl_GetString(objPtr);
    if ((varName[0] == '\0') && (flags & BLT_CONFIG_NULL_OK)) {
        return TCL_OK;
    }
    valueObjPtr = Tcl_ObjGetVar2(interp, objPtr, NULL, TCL_GLOBAL_ONLY);
    if (valueObjPtr != NULL) {
        Tcl_IncrRefCount(valueObjPtr);
        if (stylePtr->onValueObjPtr != NULL) {
            Tcl_DecrRefCount(stylePtr->onValueObjPtr);
        }
        stylePtr->onValueObjPtr = valueObjPtr;
    }
    *objPtrPtr = objPtr;
    Tcl_IncrRefCount(objPtr);
    Tcl_TraceVar(interp, varName, TRACE_VAR_FLAGS, RadioButtonVarTraceProc,
                 stylePtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * RadioButtonVarToObj --
 *
 *      Returns the name of the radiobutton variable.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
RadioButtonVarToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
                    char *widgRec, int offset, int flags)     
{
    Tcl_Obj *objPtr = *(Tcl_Obj **)(widgRec + offset);

    if (objPtr == NULL) {
        objPtr = Tcl_NewStringObj("", -1);
    } 
    return objPtr;
}


/*
 *---------------------------------------------------------------------------
 *
 * ObjToState --
 *
 *      Converts the string representing a state into a bitflag.
 *
 * Results:
 *      The return value is a standard TCL result.  The state flags are
 *      updated.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToState(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
           Tcl_Obj *objPtr, char *widgRec, int offset, int flags)    
{
    unsigned int *flagsPtr = (unsigned int *)(widgRec + offset);
    const char *string;
    char c;
    int length;

    string = Tcl_GetStringFromObj(objPtr, &length);
    c = string[0];
    if ((c == 'n') && (strncmp(string, "normal", length) == 0)) {
        *flagsPtr &= ~DISABLED;
    } else if ((c == 'p') && (strncmp(string, "disabled", length) == 0)) {
        *flagsPtr |= DISABLED;
    } else {
        Tcl_AppendResult(interp, "unknown state \"", string, 
            "\": should be disabled or normal", (char *)NULL);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StateToObj --
 *
 *      Return the name of the style.
 *
 * Results:
 *      The name representing the style is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
StateToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
           char *widgRec, int offset, int flags)     
{
    unsigned int state = *(unsigned int *)(widgRec + offset);
    const char *string;

    if (state & DISABLED) {
        string = "disabled";
    } else {
        string = "normal";
    }
    return Tcl_NewStringObj(string, -1);
}

#ifdef no
/*ARGSUSED*/
static void
FreeTextVarProc(
    ClientData clientData,
    Display *display,                   /* Not used. */
    char *widgRec,
    int offset)
{
    Tcl_Obj **objPtrPtr = (Tcl_Obj **)(widgRec + offset);

    if (*objPtrPtr != NULL) {
        ComboBoxStyle *stylePtr = (ComboBoxStyle *)(widgRec);
        char *varName;

        varName = Tcl_GetString(*objPtrPtr);
        Tcl_UntraceVar(stylePtr->viewPtr->interp, varName, TRACE_VAR_FLAGS, 
                TextVarTraceProc, stylePtr);
        Tcl_DecrRefCount(*objPtrPtr);
        *objPtrPtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToTextVar --
 *
 *      Convert the variable to a traced variable.
 *
 * Results:
 *      The return value is a standard TCL result.  The text variable is
 *      written into the widget record.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToTextVar(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
             Tcl_Obj *objPtr, char *widgRec, int offset, int flags)    
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)(widgRec);
    Tcl_Obj **objPtrPtr = (Tcl_Obj **)(widgRec + offset);
    char *varName;
    Tcl_Obj *valueObjPtr;

    /* Remove the current trace on the variable. */
    if (*objPtrPtr != NULL) {
        varName = Tcl_GetString(*objPtrPtr);
        Tcl_UntraceVar(interp, varName, TRACE_VAR_FLAGS, TextVarTraceProc, 
                stylePtr);
        Tcl_DecrRefCount(*objPtrPtr);
        *objPtrPtr = NULL;
    }
    varName = Tcl_GetString(objPtr);
    if ((varName[0] == '\0') && (flags & BLT_CONFIG_NULL_OK)) {
        return TCL_OK;
    }

    valueObjPtr = Tcl_ObjGetVar2(interp, objPtr, NULL, TCL_GLOBAL_ONLY);
    if (valueObjPtr != NULL) {
        SetTextFromObj(stylePtr, valueObjPtr);
        if (stylePtr->textVarObjPtr != NULL) {
            if (UpdateTextVariable(interp, stylePtr) != TCL_OK) {
                return TCL_ERROR;
            }
        }
    }
    *objPtrPtr = objPtr;
    Tcl_IncrRefCount(objPtr);
    Tcl_TraceVar(interp, varName, TRACE_VAR_FLAGS, TextVarTraceProc, stylePtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TextVarToObj --
 *
 *      Return the name of the text variable.
 *
 * Results:
 *      The name representing the text variable is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
TextVarToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
             char *widgRec, int offset, int flags)     
{
    Tcl_Obj *objPtr = *(Tcl_Obj **)(widgRec + offset);

    if (objPtr == NULL) {
        objPtr = Tcl_NewStringObj("", -1);
    } 
    return objPtr;
}
#endif

/*ARGSUSED*/
static void
FreeTextProc(ClientData clientData, Display *display, char *widgRec, int offset)
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)(widgRec);

    if (stylePtr->text != NULL) {
        Blt_Free(stylePtr->text);
        stylePtr->text = NULL;
        stylePtr->textLen = 0;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToText --
 *
 *      Save the text and add the item to the text hashtable.
 *
 * Results:
 *      A standard TCL result. 
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToText(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          Tcl_Obj *objPtr, char *widgRec, int offset, int flags)    
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)(widgRec);

    if (stylePtr->text != NULL) {
        Blt_Free(stylePtr->text);
        stylePtr->text = NULL;
        stylePtr->textLen = 0;
    }
    SetTextFromObj(stylePtr, objPtr);
    if (stylePtr->textVarObjPtr != NULL) {
        if (UpdateTextVariable(interp, stylePtr) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TextToObj --
 *
 *      Return the text of the item.
 *
 * Results:
 *      The text is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
TextToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
          char *widgRec, int offset, int flags)     
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)(widgRec);

    if (stylePtr->text == NULL) {
        return Tcl_NewStringObj("", -1);
    }
    return Tcl_NewStringObj(stylePtr->text, stylePtr->textLen);
}


/*
 *---------------------------------------------------------------------------
 *
 * NewTextBoxStyle --
 *
 *      Creates a "textbox" style.
 *
 * Results:
 *      A pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static TextBoxStyle *
NewTextBoxStyle(TreeView *viewPtr, Blt_HashEntry *hPtr)
{
    TextBoxStyle *stylePtr;

    stylePtr = Blt_AssertCalloc(1, sizeof(TextBoxStyle));
    stylePtr->classPtr = &textBoxStyleClass;
    stylePtr->viewPtr = viewPtr;
    stylePtr->side = SIDE_LEFT;
    stylePtr->relief = stylePtr->activeRelief = TK_RELIEF_FLAT;
    stylePtr->name = Blt_GetHashKey(&viewPtr->styleTable, hPtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->flags = UNDERLINE_ACTIVE;
    stylePtr->refCount = 1;
    stylePtr->borderWidth = 1;
    stylePtr->link = NULL;
    Blt_SetHashValue(hPtr, stylePtr);
    return stylePtr;
}

static Tcl_Obj *
FormatTextBoxStyleCell(CellStyle *cellStylePtr, Cell *cellPtr)
{
    Column *colPtr;
    Tcl_Obj *valueObjPtr, *fmtCmdObjPtr;
    Entry *rowPtr;
    TextBoxStyle *stylePtr = (TextBoxStyle *)cellStylePtr;
    Tcl_Interp *interp;
    Tcl_Obj *textObjPtr;
    
    interp = stylePtr->viewPtr->interp;
    if (cellPtr->textObjPtr != NULL) {
        Tcl_DecrRefCount(cellPtr->textObjPtr);
        cellPtr->textObjPtr = NULL;
    }
    if (cellPtr->icon != NULL) {
        FreeIcon(cellPtr->icon);
        cellPtr->icon = NULL;
    }
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    if (GetData(rowPtr, colPtr->key, &valueObjPtr) != TCL_OK) {
        return NULL;                            /* No data ??? */
    }
    if (valueObjPtr == NULL) {
        return NULL;
    }
    if (stylePtr->iconMapObjPtr != NULL) {
        Tcl_Obj *iconObjPtr;
        
        iconObjPtr = Tcl_ObjGetVar2(interp, stylePtr->iconMapObjPtr,
                                    valueObjPtr, TCL_GLOBAL_ONLY);
        if (iconObjPtr != NULL) {
            const char *iconName;
            Icon icon;
            
            iconName = Tcl_GetString(iconObjPtr);
            icon = GetIcon(cellStylePtr, iconName);
            if (icon == NULL) {
                return NULL;
            }
            if (cellPtr->icon != NULL) {
                FreeIcon(cellPtr->icon);
            }
            cellPtr->icon = icon;
        }
    }
    if (stylePtr->textMapObjPtr != NULL) {
        textObjPtr = Tcl_ObjGetVar2(interp, stylePtr->textMapObjPtr,
                valueObjPtr, TCL_GLOBAL_ONLY);
    } else {
        textObjPtr = valueObjPtr;
    }
    if (stylePtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = stylePtr->fmtCmdObjPtr;
    } else if (colPtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = colPtr->fmtCmdObjPtr;
    } else {
        fmtCmdObjPtr = NULL;
    } 
    if (fmtCmdObjPtr != NULL) {
        Tcl_Interp *interp = rowPtr->viewPtr->interp;
        Tcl_Obj *fmtCmdObjPtr, *objPtr;
        int result;
        
        fmtCmdObjPtr = Tcl_DuplicateObj(colPtr->fmtCmdObjPtr);
        objPtr = Tcl_NewLongObj(Blt_Tree_NodeId(rowPtr->node));
        /* Add the node Id */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, objPtr);
        /* And the cell value. */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, valueObjPtr);
        Tcl_IncrRefCount(fmtCmdObjPtr);
        result = Tcl_EvalObjEx(interp, fmtCmdObjPtr, TCL_EVAL_GLOBAL);
        Tcl_DecrRefCount(fmtCmdObjPtr);
        if (result != TCL_OK) {
            Tcl_BackgroundError(interp);
            return NULL;
        }
        objPtr = Tcl_GetObjResult(interp);
        /* Need to make a copy of the result. */
        Tcl_IncrRefCount(objPtr);
        cellPtr->textObjPtr = objPtr;
        return objPtr;
    } else {
        Tcl_IncrRefCount(textObjPtr);
        cellPtr->textObjPtr = textObjPtr;
        return textObjPtr;
    }
    return NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * TextBoxStyleConfigureProc --
 *
 *      Configures a "textbox" style.  This routine performs generates the GCs
 *      required for a textbox style.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs are created for the style.
 *
 *---------------------------------------------------------------------------
 */
static void
TextBoxStyleConfigureProc(CellStyle *cellStylePtr)
{
    GC newGC;
    TextBoxStyle *stylePtr = (TextBoxStyle *)cellStylePtr;
    TreeView *viewPtr;
    XGCValues gcValues;
    unsigned long gcMask;

    viewPtr = stylePtr->viewPtr;

    gcMask = GCForeground | GCFont | GCDashList | GCLineWidth | GCLineStyle;
    gcValues.dashes = 1;
    gcValues.font = Blt_Font_Id(CHOOSE(viewPtr->font, stylePtr->font));
    gcValues.line_width = 0;
    gcValues.line_style = LineOnOffDash;

    /* Normal text. */
    gcValues.foreground = stylePtr->normalFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    stylePtr->normalGC = newGC;

    /* Disabled text. */
    gcValues.foreground = stylePtr->disabledFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    stylePtr->disabledGC = newGC;

    /* Selected text. */
    gcValues.foreground = stylePtr->selectFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    stylePtr->selectGC = newGC;

    /* Active text. */
    gcValues.foreground = stylePtr->activeFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    stylePtr->activeGC = newGC;

    /* Highlight GC  */
    gcValues.foreground = stylePtr->highlightFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    stylePtr->highlightGC = newGC;

    if (Blt_ConfigModified(stylePtr->classPtr->specs, "-font", (char *)NULL)) {
        /* Font sizes can change the size of the cell. */
        PropagateStyleChanges(cellStylePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * TextBoxStyleGeometryProc --
 *
 *      Determines the space requirements for the "textbox" given the cell
 *      to be displayed.  Depending upon whether an icon or text is
 *      displayed and their relative placements, this routine computes the
 *      space needed for the text entry.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The width and height fields of *cellPtr* are set with the computed
 *      dimensions.
 *
 *  -----------
 *  borderwidth          |bw|fp|
 *  focus pad
 *  cell pad y
 *  text height
 *  cell pad y
 *  focus pad
 *  borderwidth
 *  rule height
 * ------------
 *---------------------------------------------------------------------------
 */
static void
TextBoxStyleGeometryProc(Cell *cellPtr, CellStyle *cellStylePtr)
{
    TextBoxStyle *stylePtr = (TextBoxStyle *)cellStylePtr;
    TreeView *viewPtr;
    int gap;
    unsigned int iw, ih, tw, th;
    Entry *rowPtr;
    Column *colPtr;
    Icon icon;
            
    viewPtr = stylePtr->viewPtr;
    cellPtr->flags &= ~GEOMETRY;        /* Remove the geometry flag from
                                         * the cell. */
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    cellPtr->width  = 2 * (stylePtr->borderWidth + CELL_PADX + FOCUS_PAD);
    cellPtr->height = 2 * (stylePtr->borderWidth + CELL_PADY + FOCUS_PAD);
    cellPtr->width  += colPtr->ruleWidth + PADDING(colPtr->pad);
    cellPtr->height += rowPtr->ruleHeight;
    FormatTextBoxStyleCell(cellStylePtr, cellPtr);
    /* Now compute the geometry. */
    tw = th = iw = ih = 0;
    gap = 0;

    icon = (cellPtr->icon != NULL) ? cellPtr->icon : stylePtr->icon;
    if (icon != NULL) {
        iw = IconWidth(icon);
        ih = IconHeight(icon);
    } 
    if (cellPtr->textObjPtr != NULL) {        /* Text string defined. */
        TextStyle ts;
        const char *string;

        string = Tcl_GetString(cellPtr->textObjPtr);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_GetExtents(&ts, string, &tw, &th);
        if (icon != NULL) {
            gap = stylePtr->gap;
        }
    } 
    if (stylePtr->side & (SIDE_TOP | SIDE_BOTTOM)) {
        cellPtr->width  += ODD(MAX(tw, iw));
        cellPtr->height += ODD(ih + gap + th);
    } else {
        cellPtr->width  += ODD(iw + gap + tw);
        cellPtr->height += ODD(MAX(th, ih));
    }
    cellPtr->textWidth = tw;
    cellPtr->textHeight = th;
}

/*
 *---------------------------------------------------------------------------
 *
 * TextBoxStyleDrawProc --
 *
 *      Draws the "textbox" given the screen coordinates and the cell to be
 *      displayed.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The textbox cell is drawn.
 *
 * 1+3+1
 *---------------------------------------------------------------------------
 */
static void
TextBoxStyleDrawProc(Cell *cellPtr, Drawable drawable, CellStyle *cellStylePtr,
                     int x, int y)
{
    Blt_Bg bg;
    Column *colPtr;
    Entry *rowPtr;
    GC gc;
    TextBoxStyle *stylePtr = (TextBoxStyle *)cellStylePtr;
    TreeView *viewPtr;
    int gap, colWidth, rowHeight, cellWidth, cellHeight;
    int ix, iy, iw, ih;
    int relief;
    int tx, ty, tw, th;
    Icon icon;
    
    viewPtr = stylePtr->viewPtr;
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    relief = stylePtr->relief;
    rowHeight = rowPtr->height - rowPtr->ruleHeight;
    colWidth  = colPtr->width - colPtr->ruleWidth;
    if ((colWidth <= 0) || (rowHeight <= 0)) {
        return;
    }
    if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & DISABLED) {
        /* Disabled */
        bg = CHOOSE(viewPtr->disabledBg, stylePtr->disabledBg);
        gc = stylePtr->disabledGC;
    } else if ((stylePtr->flags & ACTIVE_COLORS) && 
               (viewPtr->activeCellPtr == cellPtr)) {
        /* Active */
        bg = CHOOSE(viewPtr->activeBg, stylePtr->activeBg);
        gc = stylePtr->activeGC;
        relief = stylePtr->activeRelief;
    } else if (RowSelected(rowPtr)) {
        /* Selected */
        bg = CHOOSE(viewPtr->selectBg, stylePtr->selectBg);
        gc = stylePtr->selectGC;
    } else if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & HIGHLIGHT) {
        /* Highlight */
        bg = stylePtr->highlightBg;
        gc = stylePtr->highlightGC;
    } else {
        /* Normal */
        if (rowPtr->flatIndex & 0x1) {
            bg = CHOOSE(viewPtr->altBg, stylePtr->altBg);
        } else {
            bg = CHOOSE(viewPtr->normalBg, stylePtr->normalBg);
        }            
        gc = stylePtr->normalGC;
    }

    /* Draw background. */
    Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, x, y, colWidth,
        rowHeight, stylePtr->borderWidth, relief);

    /* Draw Rule */
    if (rowPtr->ruleHeight > 0) {
        XFillRectangle(viewPtr->display, drawable, rowPtr->ruleGC, 
                x, y + rowHeight, colWidth, rowPtr->ruleHeight);
    }
    if (colPtr->ruleWidth > 0) {
        XFillRectangle(viewPtr->display, drawable, colPtr->ruleGC, 
                x + colWidth, y, colPtr->ruleWidth, rowHeight);
    }
    rowHeight -= 2 * stylePtr->borderWidth;
    colWidth  -= 2 * stylePtr->borderWidth - PADDING(colPtr->pad);

    x += stylePtr->borderWidth + colPtr->pad.side1;
    y += stylePtr->borderWidth;

#ifdef notdef
    /* Draw the focus ring if this cell has focus. */
    if ((viewPtr->flags & FOCUS) && (viewPtr->focusCellPtr == cellPtr)) {
        XDrawRectangle(viewPtr->display, drawable, gc, x+2, y+2, colWidth - 5, 
                       rowHeight - 4);
    }
#endif
    x += CELL_PADX + FOCUS_PAD;
    y += CELL_PADY + FOCUS_PAD;
    rowHeight -= 2 * (FOCUS_PAD + CELL_PADY);
    colWidth  -= 2 * (FOCUS_PAD + CELL_PADX);

    cellHeight = cellPtr->height - 
        2 * (stylePtr->borderWidth + CELL_PADY + FOCUS_PAD);
    cellWidth  = cellPtr->width  - PADDING(colPtr->pad) - 
        2 * (stylePtr->borderWidth + CELL_PADX + FOCUS_PAD);

    /* Justify (x) and center (y) the contents of the cell. */
    if (rowHeight > cellHeight) {
        y += (rowHeight - cellHeight) / 2;
        rowHeight = cellHeight;
    }
    if (colWidth > cellWidth) {
        switch (stylePtr->justify) {
        case TK_JUSTIFY_RIGHT:
            x += (colWidth - cellWidth);
            break;
        case TK_JUSTIFY_CENTER:
            x += (colWidth - cellWidth) / 2;
            break;
        case TK_JUSTIFY_LEFT:
            break;
        }
    }
    tw = th = iw = ih = 0;              /* Suppress compiler warning. */
    gap = 0;
    icon = (cellPtr->icon != NULL) ? cellPtr->icon : stylePtr->icon;
    if (icon != NULL) {
        iw = IconWidth(icon);
        ih = IconHeight(icon);
    }
    if (cellPtr->textObjPtr != NULL) {
#ifdef notdef
        tw = cellPtr->textWidth;
#endif
        th = cellPtr->textHeight;
        tw = cellWidth - iw;
        if (stylePtr->icon != NULL) {
            gap = stylePtr->gap;
        }
    }    
    ix = tx = x, iy = ty = y;
    switch (stylePtr->side) {
    case SIDE_RIGHT:
        tx = x;
        if (rowHeight > th) {
            ty += (rowHeight - th) / 2;
        }
        ix = tx + tw + gap;
        if (rowHeight > ih) {
            iy += (rowHeight - ih) / 2;
        }
        break;
    case SIDE_LEFT:
        ix = x;
        if (rowHeight > ih) {
            iy += (rowHeight - ih) / 2;
        }
        tx = ix + iw + gap;
        if (rowHeight > th) {
            ty += (rowHeight - th) / 2;
        }
        break;
    case SIDE_TOP:
        iy = y;
        if (colWidth > iw) {
            ix = x + (colWidth - iw) / 2;
        }
        ty = iy + ih + gap;
        if (colWidth > tw) {
            tx = x + (colWidth - tw) / 2;
        }
        break;
    case SIDE_BOTTOM:
        ty = y;
        if (colWidth > tw) {
            tx = x + (colWidth - tw) / 2;
        }
        iy = ty + th + gap;
        if (colWidth > iw) {
            ix = x + (colWidth - iw) / 2;
        }
        break;
    }
    if (icon != NULL) {
        Tk_RedrawImage(IconBits(icon), 0, 0, iw, ih, drawable, ix, iy);
    }
    if (cellPtr->textObjPtr != NULL) {
        TextStyle ts;
        int xMax;
        TextLayout *textPtr;
        const char *string;
        int length;

        string = Tcl_GetStringFromObj(cellPtr->textObjPtr, &length);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_SetGC(ts, gc);
        xMax = colWidth - iw - gap;
        Blt_Ts_SetMaxLength(ts, xMax);
        textPtr = Blt_Ts_CreateLayout(string, length, &ts);
        Blt_Ts_DrawLayout(viewPtr->tkwin, drawable, textPtr, &ts, tx, ty);
        if (((viewPtr->flags & FOCUS) && (viewPtr->focusCellPtr == cellPtr)) ||
            ((stylePtr->flags & UNDERLINE_ACTIVE) &&
             (viewPtr->activeCellPtr == cellPtr))) {
            Blt_Ts_UnderlineChars(viewPtr->tkwin, drawable, textPtr,
                &ts, tx, ty);
        }
        Blt_Free(textPtr);
    }
    stylePtr->flags &= ~STYLE_DIRTY;
}

/*
 *---------------------------------------------------------------------------
 *
 * TextBoxStyleFreeProc --
 *
 *      Releases resources allocated for the textbox. 
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs allocated for the textbox are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
TextBoxStyleFreeProc(CellStyle *cellStylePtr)
{
    TextBoxStyle *stylePtr = (TextBoxStyle *)cellStylePtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    iconOption.clientData = viewPtr;
    Blt_FreeOptions(stylePtr->classPtr->specs, (char *)stylePtr, 
                    viewPtr->display, 0);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&viewPtr->styleTable, stylePtr->hashPtr);
    } 
    if (stylePtr->link != NULL) {
        /* Only user-generated styles will be in the list. */
        Blt_Chain_DeleteLink(viewPtr->userStyles, stylePtr->link);
    }
    Blt_Free(stylePtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * NewCheckBoxStyle --
 *
 *      Creates a "checkbox" style.
 *
 * Results:
 *      A pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static CheckBoxStyle *
NewCheckBoxStyle(TreeView *viewPtr, Blt_HashEntry *hPtr)
{
    CheckBoxStyle *stylePtr;

    stylePtr = Blt_AssertCalloc(1, sizeof(CheckBoxStyle));
    stylePtr->classPtr = &checkBoxStyleClass;
    stylePtr->viewPtr = viewPtr;
    stylePtr->gap = 4;
    stylePtr->lineWidth = 2;
    stylePtr->name = Blt_GetHashKey(&viewPtr->styleTable, hPtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->flags = SHOW_VALUE | EDITABLE | UNDERLINE_ACTIVE;
    stylePtr->relief = TK_RELIEF_FLAT;
    stylePtr->activeRelief = TK_RELIEF_FLAT;
    stylePtr->borderWidth = 1;
    stylePtr->refCount = 1;
    Blt_SetHashValue(hPtr, stylePtr);
    return stylePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * CheckBoxStyleConfigureProc --
 *
 *      Configures a "checkbox" style.  This routine performs generates the
 *      GCs required for a checkbox style.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs are created for the style.
 *
 *---------------------------------------------------------------------------
 */
static void
CheckBoxStyleConfigureProc(CellStyle *cellStylePtr)
{
    CheckBoxStyle *stylePtr = (CheckBoxStyle *)cellStylePtr;
    GC newGC;
    TreeView *viewPtr;
    XGCValues gcValues;
    unsigned long gcMask;
    Blt_Font font;
    
    viewPtr = stylePtr->viewPtr;
    font = CHOOSE(viewPtr->font, stylePtr->font);
    gcMask = GCForeground | GCFont | GCDashList | GCLineWidth | GCLineStyle;
    gcValues.dashes = 1;
    gcValues.font = Blt_Font_Id(font);
    gcValues.line_width = 0;
    gcValues.line_style = LineOnOffDash;

    if (stylePtr->size <= 0) {
        Blt_FontMetrics fm;

        Blt_Font_GetMetrics(font, &fm);
        stylePtr->size = fm.linespace * 75 / 100;
    }
    
    /* Normal text. */
    gcValues.foreground = CHOOSE(viewPtr->normalFg, stylePtr->normalFg)->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    stylePtr->normalGC = newGC;

    /* Active text. */
    gcValues.foreground = stylePtr->activeFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    stylePtr->activeGC = newGC;

    /* Disabled text. */
    gcValues.foreground = stylePtr->disabledFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    stylePtr->disabledGC = newGC;

    /* Highlight text. */
    gcValues.foreground = stylePtr->highlightFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    stylePtr->highlightGC = newGC;

    /* Selected text. */
    gcValues.foreground = stylePtr->selectFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    stylePtr->selectGC = newGC;

    if (Blt_ConfigModified(stylePtr->classPtr->specs, "-boxsize", 
                (char *)NULL)) {
        if (stylePtr->selectBox != NULL) {
            Blt_FreePicture(stylePtr->selectBox);
            stylePtr->selectBox = NULL;
        }
        if (stylePtr->normalBox != NULL) {
            Blt_FreePicture(stylePtr->normalBox);
            stylePtr->normalBox = NULL;
        }
    }
    if (stylePtr->selectBox == NULL) {
        unsigned int bw, bh;

        bw = bh = stylePtr->size | 0x1;
        stylePtr->selectBox = Blt_PaintCheckbox(bw, bh, stylePtr->fillColor, 
                stylePtr->boxColor, stylePtr->checkColor, TRUE);
    } 
    if (stylePtr->normalBox == NULL) {
        unsigned int bw, bh;

        bw = bh = stylePtr->size | 0x1;
        stylePtr->normalBox = Blt_PaintCheckbox(bw, bh, stylePtr->fillColor,
                stylePtr->boxColor, stylePtr->checkColor, FALSE);
    } 
    if ((stylePtr->flags & SHOW_VALUE) && 
        (Blt_ConfigModified(stylePtr->classPtr->specs, "-font", (char *)NULL))){
        /* Font sizes can change the size of the cell. */
        PropagateStyleChanges(cellStylePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * CheckBoxStyleGeometryProc --
 *
 *      Determines the space requirements for the "checkbox" given the
 *      value to be displayed.  Depending upon whether an icon or text is
 *      displayed and their relative placements, this routine computes the
 *      space needed for the text entry.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The width and height fields of *valuePtr* are set with the computed
 *      dimensions.
 *
 *---------------------------------------------------------------------------
 */
static void
CheckBoxStyleGeometryProc(Cell *cellPtr, CellStyle *cellStylePtr)
{
    CheckBoxStyle *stylePtr = (CheckBoxStyle *)cellStylePtr;
    unsigned int bw, bh, iw, ih, tw, th, gap;
    TreeView *viewPtr;
    Entry *rowPtr;
    Column *colPtr;


    viewPtr = stylePtr->viewPtr;
    cellPtr->flags &= ~GEOMETRY;        /* Remove the geometry flag from
                                         * the cell. */
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    bw = bh = ODD(stylePtr->size);
    tw = th = iw = ih = 0;

    cellPtr->width = 2 * (stylePtr->borderWidth + FOCUS_PAD + CELL_PADX);
    cellPtr->height = 2 * (stylePtr->borderWidth + FOCUS_PAD + CELL_PADY);
    cellPtr->width += colPtr->ruleWidth + PADDING(colPtr->pad);
    cellPtr->height += rowPtr->ruleHeight;

    if (stylePtr->onIcon != NULL) {
        int w, h;
        
        w = IconWidth(stylePtr->onIcon);
        h = IconHeight(stylePtr->onIcon);
        if (h > ih) {
            ih = h;
        }
        if (w > iw) {
            iw = w;
        }
    }
    if (stylePtr->offIcon != NULL) {
        int w, h;
        
        w = IconWidth(stylePtr->offIcon);
        h = IconHeight(stylePtr->offIcon);
        if (h > ih) {
            ih = h;
        }
        if (w > iw) {
            iw = w;
        }
    }
    if (stylePtr->icon != NULL) {
        int w, h;
        
        w = IconWidth(stylePtr->icon);
        h = IconHeight(stylePtr->icon);
        if (h > ih) {
            ih = h;
        }
        if (w > iw) {
            iw = w;
        }
    } 
    if (stylePtr->onPtr != NULL) {
        Blt_Free(stylePtr->onPtr);
        stylePtr->onPtr = NULL;
    }
    if (stylePtr->offPtr != NULL) {
        Blt_Free(stylePtr->offPtr);
        stylePtr->offPtr = NULL;
    }
    FormatCell(cellStylePtr, cellPtr);
    gap = 0;
    cellPtr->textWidth = cellPtr->textHeight =  0;
    if (stylePtr->flags & SHOW_VALUE) {
        TextStyle ts;
        const char *string;

        FormatCell(cellStylePtr, cellPtr);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        string = Tcl_GetString(stylePtr->onValueObjPtr);
        stylePtr->onPtr = Blt_Ts_CreateLayout(string, -1, &ts);
        string = Tcl_GetString(stylePtr->offValueObjPtr);
        stylePtr->offPtr = Blt_Ts_CreateLayout(string, -1, &ts);
        tw = MAX(stylePtr->offPtr->width, stylePtr->onPtr->width);
        th = MAX(stylePtr->offPtr->height, stylePtr->onPtr->height);
        if (stylePtr->icon != NULL) {
            gap = stylePtr->gap;
        }
        cellPtr->textWidth = tw;
        cellPtr->textHeight = th;
    }
    cellPtr->width += stylePtr->gap + bw + iw + gap + tw;
    cellPtr->height += MAX3(bh, th, ih);
}

/*
 *---------------------------------------------------------------------------
 *
 * CheckBoxStyleDrawProc --
 *
 *      Draws the "checkbox" given the screen coordinates and the
 *      cell to be displayed.  
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The checkbox cell is drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
CheckBoxStyleDrawProc(Cell *cellPtr, Drawable drawable, CellStyle *cellStylePtr,
                      int x, int y)
{
    Blt_Bg bg;
    CheckBoxStyle *stylePtr = (CheckBoxStyle *)cellStylePtr;
    Column *colPtr;
    TextLayout *textPtr;
    TreeView *viewPtr;
    int bool;
    int relief;
    int gap, colWidth, rowHeight, cellHeight, cellWidth;
    int ix, iy, iw, ih;
    int tx, ty, th;
    int bx, by, bw, bh;
    Entry *rowPtr;
    GC gc;
    Icon icon;
    
    viewPtr = stylePtr->viewPtr;
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    relief = stylePtr->relief;
    rowHeight = rowPtr->height - rowPtr->ruleHeight;
    colWidth  = colPtr->width - colPtr->ruleWidth;
    if ((colWidth <= 0) || (rowHeight <= 0)) {
        return;
    }
    if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & DISABLED) {
        /* Disabled */
        bg = CHOOSE(viewPtr->disabledBg, stylePtr->disabledBg);
        gc = stylePtr->disabledGC;
    } else if ((stylePtr->flags & ACTIVE_COLORS) && 
               (viewPtr->activeCellPtr == cellPtr)) {
        /* Active */
        bg = CHOOSE(viewPtr->activeBg, stylePtr->activeBg);
        gc = stylePtr->activeGC;
        relief = stylePtr->activeRelief;
    } else if (RowSelected(rowPtr)) {
        /* Selected */
        bg = CHOOSE(viewPtr->selectBg, stylePtr->selectBg);
        gc = stylePtr->selectGC;
        if (viewPtr->activeCellPtr == cellPtr) {
            relief = stylePtr->activeRelief;
        }
    } else if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & HIGHLIGHT) {
        /* Highlighted */
        bg = stylePtr->highlightBg;
        gc = stylePtr->highlightGC;
    } else {
        /* Normal */
        if (rowPtr->flatIndex & 0x1) {
            bg = CHOOSE(viewPtr->altBg, stylePtr->altBg);
        } else {
            bg = CHOOSE(viewPtr->normalBg, stylePtr->normalBg);
        }            
        gc = stylePtr->normalGC;
    }

    /* Draw background. */
    Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, x, y, 
                colWidth, rowHeight, stylePtr->borderWidth, relief);

    /* Draw Rule */
    if (rowPtr->ruleHeight > 0) {
        XFillRectangle(viewPtr->display, drawable, rowPtr->ruleGC, 
                x, y + rowHeight, colWidth, rowPtr->ruleHeight);
    }
    if (colPtr->ruleWidth > 0) {
        XFillRectangle(viewPtr->display, drawable, colPtr->ruleGC, 
                x + colWidth, y, colPtr->ruleWidth, rowHeight);
    }
    rowHeight -= 2 * stylePtr->borderWidth;
    colWidth  -= 2 * stylePtr->borderWidth - PADDING(colPtr->pad);

    x += stylePtr->borderWidth + colPtr->pad.side1;
    y += stylePtr->borderWidth;

    /* Draw the focus ring if this cell has focus. */
    if ((viewPtr->flags & FOCUS) && (viewPtr->focusCellPtr == cellPtr)) {
        XDrawRectangle(viewPtr->display, drawable, gc, x+2, y+2, colWidth - 5, 
                       rowHeight - 4);
    }
    x += CELL_PADX + FOCUS_PAD;
    y += CELL_PADY + FOCUS_PAD;
    rowHeight -= 2 * (FOCUS_PAD + CELL_PADY);
    colWidth  -= 2 * (FOCUS_PAD + CELL_PADX);

    cellHeight = cellPtr->height - 
        2 * (stylePtr->borderWidth + CELL_PADY + FOCUS_PAD);
    cellWidth =  cellPtr->width  - PADDING(colPtr->pad) - 
        2 * (stylePtr->borderWidth + CELL_PADX + FOCUS_PAD);

    /* Justify (x) and center (y) the contents of the cell. */
    if (rowHeight > cellHeight) {
        y += (rowHeight - cellHeight) / 2;
        rowHeight = cellHeight;
    }
    if (colWidth > cellWidth) {
        switch(stylePtr->justify) {
        case TK_JUSTIFY_RIGHT:
            x += (colWidth - cellWidth);
            break;
        case TK_JUSTIFY_CENTER:
            x += (colWidth - cellWidth) / 2;
            break;
        case TK_JUSTIFY_LEFT:
            break;
        }
    }
    th = iw = ih = 0;                   /* Suppress compiler warning. */
    gap = 0;

    if (cellPtr->textObjPtr == NULL) {
        bool = 0;
    } else {
        const char *s1, *s2;

        s1 = Tcl_GetString(stylePtr->onValueObjPtr);
        s2 = Tcl_GetString(cellPtr->textObjPtr);
        bool = (strcmp(s1, s2) == 0);
    }
    textPtr = (bool) ? stylePtr->onPtr : stylePtr->offPtr;

    /*
     * Draw the box and check. 
     *
     *          +-----------+
     *          |           |
     *          |         * |
     *          |        *  |
     *          | *     *   |
     *          |  *   *    |
     *          |   * *     |
     *          |    *      |
     *          +-----------+
     */
    bw = bh = ODD(stylePtr->size);
    bx = x;
    by = y;
    if (rowHeight > bh) {
        by += (rowHeight - bh) / 2;
    }
    {
        Blt_Picture picture;

        if (bx < 0) {
            bw += bx;
            bx = 0;
        }
        if (by < 0) {
            bh += by;
            by = 0;
        }
        if ((bx + bw) > Tk_Width(viewPtr->tkwin)) {
            bw = Tk_Width(viewPtr->tkwin) - bx;
        }
        if ((by + bh) > Tk_Height(viewPtr->tkwin)) {
            bh = Tk_Height(viewPtr->tkwin) - by;
        }
        picture = (bool) ? stylePtr->selectBox : stylePtr->normalBox;
        if (stylePtr->painter == NULL) {
            stylePtr->painter = Blt_GetPainter(viewPtr->tkwin, 1.0);
        }
        Blt_PaintPicture(stylePtr->painter, drawable, picture, 0, 0, 
                bw, bh, bx, by);
    }
    iw = ih = 0;
    icon = (bool) ? stylePtr->onIcon : stylePtr->offIcon;
    if (icon == NULL) {
        icon = stylePtr->icon;
    }
    if (icon != NULL) {
        iw = IconWidth(icon);
        ih = IconHeight(icon);
    }
    th = 0;
    gap = 0;
    if (stylePtr->flags & SHOW_VALUE) {
        th = textPtr->height;
        if (icon != NULL) {
            gap = stylePtr->gap;
        }
    }
    x = bx + bw + stylePtr->gap;

    /* The icon sits to the left of the text. */
    ix = x;
    iy = y + (rowHeight - ih) / 2;
    tx = ix + iw + gap;
    ty = y + (rowHeight - th) / 2;
    if (icon != NULL) {
        Tk_RedrawImage(IconBits(icon), 0, 0, iw, ih, drawable, ix, iy);
    }
    if ((stylePtr->flags & SHOW_VALUE) && (textPtr != NULL)) {
        TextStyle ts;
        int xMax;

        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_SetGC(ts, gc);
        xMax = colWidth - iw - bw - gap - stylePtr->gap;
        Blt_Ts_SetMaxLength(ts, xMax);
        Blt_Ts_DrawLayout(viewPtr->tkwin, drawable, textPtr, &ts, tx, ty);
        if ((stylePtr->flags & UNDERLINE_ACTIVE) && 
            (viewPtr->activeCellPtr == cellPtr)) {
            Blt_Ts_UnderlineChars(viewPtr->tkwin, drawable, textPtr,
                &ts, tx, ty);
        }
    }
    stylePtr->flags &= ~STYLE_DIRTY;
}

/*
 *---------------------------------------------------------------------------
 *
 * CheckBoxStyleIdentifyProc --
 *
 *      Determines if the pointer is over the box of "checkbox".
 *
 * Results:
 *      Returns a string "button" is over the button and "text" otherwise.
 *
 *---------------------------------------------------------------------------
 */
static const char *
CheckBoxStyleIdentifyProc(Cell *cellPtr, CellStyle *cellStylePtr, 
                          int x, int y)
{
    CheckBoxStyle *stylePtr = (CheckBoxStyle *)cellStylePtr;
    int tx;
    unsigned int bw;
    Column *colPtr;

    colPtr = cellPtr->colPtr;
    bw = ODD(stylePtr->size);
    tx = stylePtr->borderWidth + FOCUS_PAD + CELL_PADX + 
        colPtr->pad.side1 + bw + stylePtr->gap;
    if ((x >= 0) && (x < tx)) {
        return "button";
    }
    return "text";
}

/*
 *---------------------------------------------------------------------------
 *
 * CheckBoxStyleFreeProc --
 *
 *      Releases resources allocated for the checkbox. The resources freed
 *      by this routine are specific only to the "checkbox".  Other
 *      resources (common to all styles) are freed in the
 *      Blt_TreeView_FreeStyle routine.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs allocated for the checkbox are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
CheckBoxStyleFreeProc(CellStyle *cellStylePtr)
{
    CheckBoxStyle *stylePtr = (CheckBoxStyle *)cellStylePtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    iconOption.clientData = viewPtr;
    Blt_FreeOptions(stylePtr->classPtr->specs, (char *)stylePtr, 
                    viewPtr->display, 0);
    if (stylePtr->offPtr != NULL) {
        Blt_Free(stylePtr->offPtr);
    }
    if (stylePtr->onPtr != NULL) {
        Blt_Free(stylePtr->onPtr);
    }
    if (stylePtr->selectBox != NULL) {
        Blt_FreePicture(stylePtr->selectBox);
    }
    if (stylePtr->normalBox != NULL) {
        Blt_FreePicture(stylePtr->normalBox);
    }
    if (stylePtr->disabledBox != NULL) {
        Blt_FreePicture(stylePtr->disabledBox);
    }
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&viewPtr->styleTable, stylePtr->hashPtr);
    } 
    if (stylePtr->link != NULL) {
        /* Only user-generated styles will be in the list. */
        Blt_Chain_DeleteLink(viewPtr->userStyles, stylePtr->link);
    }
    Blt_Free(stylePtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * NewComboBoxStyle --
 *
 *      Creates a "combobox" style.
 *
 * Results:
 *      A pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static ComboBoxStyle *
NewComboBoxStyle(TreeView *viewPtr, Blt_HashEntry *hPtr)
{
    ComboBoxStyle *stylePtr;

    stylePtr = Blt_AssertCalloc(1, sizeof(ComboBoxStyle));
    stylePtr->classPtr = &comboBoxClass;
    stylePtr->arrowRelief = TK_RELIEF_RAISED;
    stylePtr->postedRelief = TK_RELIEF_SUNKEN;
    stylePtr->relief = stylePtr->activeRelief = TK_RELIEF_FLAT;
    stylePtr->arrowBorderWidth = 1;
    stylePtr->borderWidth = 1;
    stylePtr->name = Blt_GetHashKey(&viewPtr->styleTable, hPtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->link = NULL;
    stylePtr->flags = EDITABLE | UNDERLINE_ACTIVE;
    stylePtr->refCount = 1;
    stylePtr->viewPtr = viewPtr;
    Blt_SetHashValue(hPtr, stylePtr);
    return stylePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ComboBoxStyleConfigureProc --
 *
 *      Configures a "combobox" style.  This routine performs generates the
 *      GCs required for a combobox style.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs are created for the style.
 *
 *---------------------------------------------------------------------------
 */
static void
ComboBoxStyleConfigureProc(CellStyle *cellStylePtr)
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)cellStylePtr;
    GC newGC;
    TreeView *viewPtr;
    XGCValues gcValues;
    unsigned long gcMask;

    viewPtr = stylePtr->viewPtr;

    gcMask = GCForeground | GCFont | GCDashList | GCLineWidth | GCLineStyle;
    gcValues.dashes = 1;
    gcValues.font = Blt_Font_Id(CHOOSE(viewPtr->font, stylePtr->font));
    gcValues.line_width = 0;
    gcValues.line_style = LineOnOffDash;

    /* Normal text. */
    gcValues.foreground = CHOOSE(viewPtr->normalFg, stylePtr->normalFg)->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    stylePtr->normalGC = newGC;

    /* Active text. */
    gcValues.foreground = stylePtr->activeFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    stylePtr->activeGC = newGC;

    /* Disabled text. */
    gcValues.foreground = stylePtr->disabledFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    stylePtr->disabledGC = newGC;

    /* Highlight text. */
    gcValues.foreground = stylePtr->highlightFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    stylePtr->highlightGC = newGC;

    /* Selected text. */
    gcValues.foreground = stylePtr->selectFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    stylePtr->selectGC = newGC;

    if (Blt_ConfigModified(stylePtr->classPtr->specs, "-font", (char *)NULL)) {
        /* Font sizes can change the size of the cell. */
        PropagateStyleChanges(cellStylePtr);
    }
}

static int
GetComboMenuGeometry(Tcl_Interp *interp, TreeView *viewPtr, 
                     ComboBoxStyle *stylePtr, unsigned int *widthPtr, 
                     unsigned int *heightPtr)
{
    Tcl_Obj *cmdObjPtr, *objPtr;
    unsigned int maxWidth, maxHeight;
    Tcl_Obj **objv;
    int objc, i, result;

    cmdObjPtr = Tcl_DuplicateObj(stylePtr->menuObjPtr);
    objPtr = Tcl_NewStringObj("names", 5);
    Tcl_ListObjAppendElement(interp, cmdObjPtr, objPtr);
    Tcl_IncrRefCount(cmdObjPtr);
    result = Tcl_EvalObjEx(interp, cmdObjPtr, TCL_EVAL_GLOBAL);
    Tcl_DecrRefCount(cmdObjPtr);
    if (result != TCL_OK) {
        return TCL_ERROR;
    }
    objPtr = Tcl_GetObjResult(interp);
    Tcl_IncrRefCount(objPtr);
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    maxWidth = maxHeight = 0;
    for (i = 0; i < objc ; i++) {
        const char *text;
        TextStyle ts;
        unsigned int tw, th;

        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        text = Tcl_GetString(objv[i]);
        Blt_Ts_GetExtents(&ts, text, &tw, &th);
        if (maxWidth < tw) {
            maxWidth = tw;
        }
        if (maxHeight < th) {
            maxHeight = th;
        }
    }
    Tcl_DecrRefCount(objPtr);
    *widthPtr = maxWidth;
    *heightPtr = maxHeight;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ComboBoxStyleGeometryProc --
 *
 *      Determines the space requirements for the "combobox" given the
 *      value to be displayed.  Depending upon whether an icon or text is
 *      displayed and their relative placements, this routine computes the
 *      space needed for the text entry.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The width and height fields of *valuePtr* are set with the computed
 *      dimensions.
 *
 *      |b|p|f|x|i|g|t|g|a|x|f|p|b|
 *      +-----------------+     
 *      ||Icon| |text| |v||     
 *      +--------------+--+
 *  
 *---------------------------------------------------------------------------
 */
static void
ComboBoxStyleGeometryProc(Cell *cellPtr, CellStyle *cellStylePtr)
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)cellStylePtr;
    TreeView *viewPtr;
    unsigned int iw, ih, tw, th, ah, aw;
    Column *colPtr;
    Entry *rowPtr;
    Blt_Font font;
    Blt_FontMetrics fm;
    int gap;

    viewPtr = stylePtr->viewPtr;
    cellPtr->flags &= ~GEOMETRY;        /* Remove the dirty flag from the
                                         * cell. */
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    tw = th = iw = ih = 0;
    cellPtr->width = cellPtr->height = 2 * (stylePtr->borderWidth + FOCUS_PAD);
    cellPtr->width  += 2 * CELL_PADX;
    cellPtr->height += 2 * CELL_PADY;
    cellPtr->width  += colPtr->ruleWidth + PADDING(colPtr->pad);
    cellPtr->height += rowPtr->ruleHeight;
    FormatComboBoxStyleCell(cellStylePtr, cellPtr);
    if (stylePtr->icon != NULL) {
        iw = IconWidth(stylePtr->icon);
        ih = IconHeight(stylePtr->icon);
    } 
    gap = 0;
    /* We don't know if the menu changed.  Do this once for the style. */
    if (stylePtr->menuObjPtr != NULL) {
        GetComboMenuGeometry(viewPtr->interp, viewPtr, stylePtr, &tw, &th);
    } else if (cellPtr->textObjPtr != NULL) {
        TextStyle ts;
        const char *string;
        
        string = Tcl_GetString(cellPtr->textObjPtr);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_GetExtents(&ts, string, &tw, &th);
        if (stylePtr->icon != NULL) {
            gap = stylePtr->gap;
        }
    }
    cellPtr->textWidth = tw;
    cellPtr->textHeight = th;

    font = CHOOSE(viewPtr->font, stylePtr->font);
    Blt_Font_GetMetrics(font, &fm);
    stylePtr->arrowHeight = fm.linespace;
    stylePtr->arrowWidth = stylePtr->arrowHeight * 60 / 100;
    stylePtr->arrowHeight += 2 * stylePtr->arrowBorderWidth;
    stylePtr->arrowWidth += 2 * stylePtr->arrowBorderWidth;
    aw = stylePtr->arrowWidth;
    ah = stylePtr->arrowHeight;
    aw += 2 * 1;
    ah += 2 * 1;
    cellPtr->width  += iw + 2 * gap + aw + tw;
    cellPtr->height += MAX3(th, ih, ah);
}

static Blt_Picture
GetArrowPicture(ComboBoxStyle *stylePtr, int w, int h, XColor *colorPtr)
{
    if ((stylePtr->downArrow == NULL) ||
        (Blt_Picture_Width(stylePtr->downArrow) != w) ||
        (Blt_Picture_Height(stylePtr->downArrow) != h)) {
        int ih, iw;
        Blt_Picture picture;
        int ix, iy;

        if (stylePtr->downArrow != NULL) {
            Blt_FreePicture(stylePtr->downArrow);
        }
        iw = w * 75 / 100;
        ih = h * 40 / 100;
        
        picture = Blt_CreatePicture(w, h);
        Blt_BlankPicture(picture, 0x0);
        iy = (h - ih) / 2;
        ix = (w - iw) / 2;
        Blt_PaintArrowHead(picture, ix, iy, iw, ih,
                           Blt_XColorToPixel(colorPtr), ARROW_DOWN);
        stylePtr->downArrow = picture;
    }
    return stylePtr->downArrow;
}

/*
 *---------------------------------------------------------------------------
 *
 * ComboBoxStyleDrawProc --
 *
 *      Draws the "combobox" given the screen coordinates and the value to
 *      be displayed.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The combobox value is drawn.
 *
 *      +-----------------+     
 *      ||Icon| |text| |v||     
 *      +--------------+--+
 *  
 *---------------------------------------------------------------------------
 */
static void
ComboBoxStyleDrawProc(Cell *cellPtr, Drawable drawable, 
                      CellStyle *cellStylePtr, int x, int y)
{
    Blt_Bg bg;
    Column *colPtr;
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)cellStylePtr;
    GC gc;
    Entry *rowPtr;
    int ix, iy, tx, ty;
    int gap, colWidth, rowHeight, cellWidth, cellHeight;
    int iw, ih, th;
    int relief;
    TreeView *viewPtr;
    int x0;

    viewPtr = stylePtr->viewPtr;
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;
    relief = stylePtr->relief;
    rowHeight = rowPtr->height - rowPtr->ruleHeight;
    colWidth  = colPtr->width - colPtr->ruleWidth;
    if ((colWidth <= 0) || (rowHeight <= 0)) {
        return;
    }
    if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & DISABLED) {
        /* Disabled */
        bg = CHOOSE(viewPtr->disabledBg, stylePtr->disabledBg);
        gc = stylePtr->disabledGC;
    } else if ((stylePtr->flags & ACTIVE_COLORS) && 
               (viewPtr->activeCellPtr == cellPtr)) {
        /* Active */
        bg = CHOOSE(viewPtr->activeBg, stylePtr->activeBg);
        gc = stylePtr->activeGC;
        relief = stylePtr->activeRelief;
    } else if (RowSelected(rowPtr)) {
        /* Selected */
        bg = CHOOSE(viewPtr->selectBg, stylePtr->selectBg);
        gc = stylePtr->selectGC;
    } else if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & HIGHLIGHT) {
        /* Highlight */
        bg = stylePtr->highlightBg;
        gc = stylePtr->highlightGC;
    } else {
        /* Normal */
        if (rowPtr->flatIndex & 0x1) {
            bg = CHOOSE(viewPtr->altBg, stylePtr->altBg);
        } else {
            bg = CHOOSE(viewPtr->normalBg, stylePtr->normalBg);
        }            
        gc = stylePtr->normalGC;
    }

    /* Draw background. */
    Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, x, y, colWidth,
        rowHeight, stylePtr->borderWidth, relief);

    /* Draw Rule */
    if (rowPtr->ruleHeight > 0) {
        XFillRectangle(viewPtr->display, drawable, rowPtr->ruleGC, 
                x, y + rowHeight, colWidth, rowPtr->ruleHeight);
    }
    if (colPtr->ruleWidth > 0) {
        XFillRectangle(viewPtr->display, drawable, colPtr->ruleGC, 
                x + colWidth, y, colPtr->ruleWidth, rowHeight);
    }

    rowHeight -= 2 * stylePtr->borderWidth;
    colWidth  -= 2 * stylePtr->borderWidth - PADDING(colPtr->pad);

    x0 = x;
    x += stylePtr->borderWidth + colPtr->pad.side1;
    y += stylePtr->borderWidth;

    /* Draw the focus ring if this cell has focus. */
    if ((viewPtr->flags & FOCUS) && (viewPtr->focusCellPtr == cellPtr)) {
        XDrawRectangle(viewPtr->display, drawable, gc, x+2, y+2, colWidth - 5, 
                       rowHeight - 4);
    }
    x += CELL_PADX + FOCUS_PAD;
    y += CELL_PADY + FOCUS_PAD;
    rowHeight -= 2 * (FOCUS_PAD + CELL_PADY);
    colWidth  -= 2 * (FOCUS_PAD + CELL_PADX);

    cellHeight = cellPtr->height - rowPtr->ruleHeight -
        2 * (stylePtr->borderWidth + CELL_PADY + FOCUS_PAD);
    cellWidth  = cellPtr->width  - colPtr->ruleWidth - PADDING(colPtr->pad) - 
        2 * (stylePtr->borderWidth + CELL_PADX + FOCUS_PAD);

    /* Justify (x) and center (y) the contents of the cell. */
    if (rowHeight > cellHeight) {
        y += (rowHeight - cellHeight) / 2;
        rowHeight = cellHeight;
    }
    if (colWidth > cellWidth) {
        switch(stylePtr->justify) {
        case TK_JUSTIFY_RIGHT:
            x += (colWidth - cellWidth);
            break;
        case TK_JUSTIFY_CENTER:
            x += (colWidth - cellWidth) / 2;
            break;
        case TK_JUSTIFY_LEFT:
            break;
        }
    }
    th = iw = ih = 0;                   /* Suppress compiler warning. */
    gap = 0;
    if (cellPtr->icon != NULL) {
        iw = IconWidth(cellPtr->icon);
        ih = IconHeight(cellPtr->icon);
    }
    if (cellPtr->textObjPtr != NULL) {
        th = cellPtr->textHeight;
        if (cellPtr->icon != NULL) {
            gap = stylePtr->gap;
        }
    }    
    ix = tx = x, iy = ty = y;
    if (rowHeight > ih) {
        iy += (rowHeight - ih) / 2;
    }
    if (rowHeight > th) {
        ty += (rowHeight - th) / 2;
    }
    tx = ix + gap + iw;

    if (cellPtr->icon != NULL) {
        Tk_RedrawImage(IconBits(cellPtr->icon), 0, 0, iw, ih, drawable, ix,iy);
    }
    if (cellPtr->textObjPtr != NULL) {
        TextStyle ts;
        int maxLength;
        TextLayout *textPtr;
        const char *string;
        int length;

        string = Tcl_GetStringFromObj(cellPtr->textObjPtr, &length);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_SetGC(ts, gc);
        maxLength = cellWidth - stylePtr->arrowWidth;
        Blt_Ts_SetMaxLength(ts, maxLength);
        textPtr = Blt_Ts_CreateLayout(string, length, &ts);
        Blt_Ts_DrawLayout(viewPtr->tkwin, drawable, textPtr, &ts, tx, ty);
        if ((stylePtr->flags & UNDERLINE_ACTIVE) && 
            (viewPtr->activeCellPtr == cellPtr)) {
            Blt_Ts_UnderlineChars(viewPtr->tkwin, drawable, textPtr,
                &ts, tx, ty);
        }
        Blt_Free(textPtr);
    }
    if ((stylePtr->flags & EDITABLE) && (viewPtr->activeCellPtr == cellPtr)) {
        int ax, ay;
        unsigned int aw, ah;
        XColor *fg;
        
        aw = stylePtr->arrowWidth;
        ah = stylePtr->arrowHeight;
        ax = x0 + colPtr->width - colPtr->ruleWidth - stylePtr->arrowWidth - 
            - colPtr->pad.side1 - 1;
        ay = y;
        
        if (rowHeight > ah) {
            ay += (cellHeight - ah) / 2;
        }
        fg = stylePtr->activeFg;
        bg = (viewPtr->activeCellPtr == cellPtr) ? 
            stylePtr->activeArrowBg : 
            CHOOSE(viewPtr->activeBg, stylePtr->activeBg);
        relief = (viewPtr->postPtr == cellPtr) ? 
            stylePtr->postedRelief : stylePtr->arrowRelief;
        Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, ax, ay, aw, ah, 
                stylePtr->arrowBorderWidth, relief);
        aw -= 2 * stylePtr->arrowBorderWidth;
        ax += stylePtr->arrowBorderWidth;
        ah -= 2 * stylePtr->arrowBorderWidth;
        ay += stylePtr->arrowBorderWidth;
        {
            Blt_Picture picture;
            
            picture = GetArrowPicture(stylePtr, aw, ah, fg);
            if (stylePtr->painter == NULL) {
                stylePtr->painter = Blt_GetPainter(viewPtr->tkwin, 1.0);
            }
            Blt_PaintPicture(stylePtr->painter, drawable, picture, 0, 0,
                             aw, ah, ax, ay);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ComboBoxStyleIdentifyProc --
 *
 *      Draws the "combobox" given the screen coordinates and the cell to
 *      be displayed.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The checkbox cell is drawn.
 *
 *---------------------------------------------------------------------------
 */
static const char *
ComboBoxStyleIdentifyProc(Cell *cellPtr, CellStyle *cellStylePtr, 
                          int x, int y)
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)cellStylePtr;
    int ax;
    unsigned int aw;
    Column *colPtr;

    colPtr = cellPtr->colPtr;
    aw = stylePtr->arrowWidth + (2 * stylePtr->arrowBorderWidth);
    ax = colPtr->width - stylePtr->borderWidth - aw - stylePtr->gap;
    if ((x >= 0) && (x < ax)) {
        return "text";
    }
    return "button";
}

/*
 *---------------------------------------------------------------------------
 *
 * ComboBoxStyleFreeProc --
 *
 *      Releases resources allocated for the combobox. The resources freed
 *      by this routine are specific only to the "combobox".  Other
 *      resources (common to all styles) are freed in the
 *      Blt_TreeView_FreeStyle routine.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs allocated for the combobox are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
ComboBoxStyleFreeProc(CellStyle *cellStylePtr)
{
    ComboBoxStyle *stylePtr = (ComboBoxStyle *)cellStylePtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    iconOption.clientData = viewPtr;
    Blt_FreeOptions(stylePtr->classPtr->specs, (char *)stylePtr, 
                    viewPtr->display, 0);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    if (stylePtr->painter != NULL) {
        Blt_FreePainter(stylePtr->painter);
    }
    if (stylePtr->downArrow != NULL) {
        Blt_FreePicture(stylePtr->downArrow);
    }
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&viewPtr->styleTable, stylePtr->hashPtr);
    } 
    if (stylePtr->link != NULL) {
        /* Only user-generated styles will be in the list. */
        Blt_Chain_DeleteLink(viewPtr->userStyles, stylePtr->link);
    }
    Blt_Free(stylePtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * NewImageBoxStyle --
 *
 *      Creates a "imagebox" style.
 *
 * Results:
 *      A pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static ImageBoxStyle *
NewImageBoxStyle(TreeView *viewPtr, Blt_HashEntry *hPtr)
{
    ImageBoxStyle *stylePtr;

    stylePtr = Blt_AssertCalloc(1, sizeof(ImageBoxStyle));
    stylePtr->classPtr = &imageBoxStyleClass;
    stylePtr->viewPtr = viewPtr;
    stylePtr->borderWidth = 1;
    stylePtr->relief = stylePtr->activeRelief = TK_RELIEF_FLAT;
    stylePtr->name = Blt_GetHashKey(&viewPtr->styleTable, hPtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->flags = SHOW_TEXT | UNDERLINE_ACTIVE;
    stylePtr->refCount = 1;
    stylePtr->padX.side1 = stylePtr->padX.side2 = 2;
    stylePtr->padY.side1 = stylePtr->padY.side2 = 2;
    Blt_SetHashValue(hPtr, stylePtr);
    return stylePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageBoxStyleConfigureProc --
 *
 *      Configures a "imagebox" style.  This routine performs generates the
 *      GCs required for a combobox style.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs are created for the style.
 *
 *---------------------------------------------------------------------------
 */
static void
ImageBoxStyleConfigureProc(CellStyle *cellStylePtr)
{
    ImageBoxStyle *stylePtr = (ImageBoxStyle *)cellStylePtr;
    GC newGC;
    XGCValues gcValues;
    unsigned long gcMask;
    TreeView *viewPtr;


    viewPtr = stylePtr->viewPtr;
    gcMask = GCForeground | GCFont | GCDashList | GCLineWidth | GCLineStyle;
    gcValues.dashes = 1;
    gcValues.font = Blt_Font_Id(CHOOSE(viewPtr->font, stylePtr->font));
    gcValues.line_width = 0;
    gcValues.line_style = LineOnOffDash;

    /* Normal text. */
    gcValues.foreground = stylePtr->normalFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    stylePtr->normalGC = newGC;

    /* Disabled text. */
    gcValues.foreground = stylePtr->disabledFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    stylePtr->disabledGC = newGC;

    /* Selected text. */
    gcValues.foreground = stylePtr->selectFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    stylePtr->selectGC = newGC;

    /* Active text. */
    gcValues.foreground = stylePtr->activeFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    stylePtr->activeGC = newGC;

    /* Highlight text. */
    gcValues.foreground = stylePtr->highlightFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    stylePtr->highlightGC = newGC;

    if ((stylePtr->flags & SHOW_TEXT) && 
        (Blt_ConfigModified(stylePtr->classPtr->specs, "-font", (char *)NULL))){
        /* Font sizes can change the size of the cell. */
        PropagateStyleChanges(cellStylePtr);
    }
}

static int
ParseImageFormat(Tcl_Interp *interp, TreeView *viewPtr, Cell *cellPtr)
{
    Tcl_Obj **objv;
    int objc;
    const char *imageName;
    Icon icon;
    Column *colPtr;
    Entry *rowPtr;
    Tcl_Obj *valueObjPtr;
    CellStyle *stylePtr;
    
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;
    if (GetData(rowPtr, colPtr->key, &valueObjPtr) != TCL_OK) {
        return TCL_ERROR;                            
    }
    if (valueObjPtr == NULL) {
        return TCL_ERROR;
    }
    if (Tcl_ListObjGetElements(interp, valueObjPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    if ((objc < 1) || (objc > 2)) {
        Tcl_AppendResult(interp, "wrong # of arguments in image result",
                         (char *)NULL);
        return TCL_ERROR;
    }
    imageName = Tcl_GetString(objv[0]);
    stylePtr = GetCurrentStyle(viewPtr, cellPtr->colPtr, cellPtr);
    icon = GetIcon(stylePtr, imageName);
    if (icon == NULL) {
        return TCL_ERROR;
    }
    if (cellPtr->icon != NULL) {
        FreeIcon(cellPtr->icon);
    }
    cellPtr->icon = icon;
    if (cellPtr->textObjPtr != NULL) {
        Tcl_DecrRefCount(cellPtr->textObjPtr);
    }
    cellPtr->textObjPtr = (objc == 2) ? objv[1] : objv[0];
    Tcl_IncrRefCount(cellPtr->textObjPtr);
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * ImageBoxStyleGeometryProc --
 *
 *      Determines the space requirements for the imagebox given the image,
 *      text, and icon to be displayed.  
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The width and height fields of *cellPtr* are set with the computed
 *      dimensions.
 *
 *      +------+ +-------+
 *      |      | |       |
 *      | Icon | | Image | Text
 *      |      | |       |             
 *      +------+ +-------+             
 *              ^         ^  gap
 *---------------------------------------------------------------------------
 */
static void
ImageBoxStyleGeometryProc(Cell *cellPtr, CellStyle *cellStylePtr)
{
    ImageBoxStyle *stylePtr = (ImageBoxStyle *)cellStylePtr;
    Column *colPtr;
    Entry *rowPtr;
    Tcl_Interp *interp;
    unsigned int w, h;
    TreeView *viewPtr;
    int iw, ih;
    
    viewPtr = stylePtr->viewPtr;
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    cellPtr->flags &= ~GEOMETRY;        /* Remove the dirty flag from the
                                         * cell. */
    cellPtr->width = cellPtr->height = 2 * (stylePtr->borderWidth + FOCUS_PAD);
    cellPtr->width  += 2 * (CELL_PADX + PADDING(stylePtr->padX));
    cellPtr->height += 2 * (CELL_PADY + PADDING(stylePtr->padY));
    cellPtr->width  += colPtr->ruleWidth + PADDING(colPtr->pad);
    cellPtr->height += rowPtr->ruleHeight;

    interp = viewPtr->interp;
    if (ParseImageFormat(viewPtr->interp, viewPtr, cellPtr) != TCL_OK) {
        Tcl_BackgroundError(interp);
        return;
    }
    w = h = 0;
    /* Icon */
    if (stylePtr->icon != NULL) {
        w  += IconWidth(stylePtr->icon) + stylePtr->gap;
        if (h < IconHeight(stylePtr->icon)) {
            h = IconHeight(stylePtr->icon);
        }
    } 
    /* Image.  */
    ih = iw = 0;
    if (cellPtr->icon != NULL) {
        int w, h;

        w  = IconWidth(cellPtr->icon);
        h  = IconHeight(cellPtr->icon);
        if (w > iw) {
            iw = w;
        }
        if (h > ih) {
            ih = h;
        }
    }
    if (iw > 0) {
        w += iw + PADDING(stylePtr->padX) + 2*stylePtr->borderWidth +
            stylePtr->gap;
    }
    if (ih > h) {
        h += ih + PADDING(stylePtr->padY) + 2*stylePtr->borderWidth;
    }
    if ((stylePtr->flags & SHOW_VALUE) && (cellPtr->textObjPtr != NULL)) {
        TextStyle ts;
        unsigned int tw, th;
        
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_GetExtents(&ts, Tcl_GetString(cellPtr->textObjPtr), &tw, &th);
        if (th > h) {
            h = th;
        }
        w += tw + stylePtr->gap;
    }
    cellPtr->width += w;
    cellPtr->height += h;
    if (stylePtr->icon != NULL) {
        cellPtr->width += stylePtr->gap;
    }
    cellPtr->width  = ODD(cellPtr->width);
    cellPtr->height = ODD(cellPtr->height);
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageBoxStyleDrawProc --
 *
 *      Draws the imagebox given the screen coordinates and the value to be
 *      displayed.
 *
 *      +------+ +-------+
 *      |      | |       |
 *      | Icon | | Image | Text
 *      |      | |       |             
 *      +------+ +-------+             
 *              ^         ^  gap
 *
 *---------------------------------------------------------------------------
 */
static void
ImageBoxStyleDrawProc(Cell *cellPtr, Drawable drawable, CellStyle *cellStylePtr,
                      int x, int y)
{
    Blt_Bg bg;
    Entry *rowPtr;
    Column *colPtr;
    GC gc;
    ImageBoxStyle *stylePtr = (ImageBoxStyle *)cellStylePtr;
    int colWidth, rowHeight, cellWidth, cellHeight;
    int relief;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;
    relief = stylePtr->relief;
    rowHeight = rowPtr->height - rowPtr->ruleHeight;
    colWidth  = colPtr->width - colPtr->ruleWidth;
    if ((colWidth <= 0) || (rowHeight <= 0)) {
        return;
    }
    if ((rowPtr->flags|colPtr->flags|cellPtr->flags) & DISABLED) {
        /* Disabled */
        bg = CHOOSE(viewPtr->disabledBg, stylePtr->disabledBg);
        gc = stylePtr->disabledGC;
    } else if ((stylePtr->flags & ACTIVE_COLORS) && 
               (viewPtr->activeCellPtr == cellPtr)) {
        /* Active */
        bg = CHOOSE(viewPtr->activeBg, stylePtr->activeBg);
        gc = stylePtr->activeGC;
        relief = stylePtr->activeRelief;
    } else if (RowSelected(rowPtr)) { 
        /* Selected */
        bg = CHOOSE(viewPtr->selectBg, stylePtr->selectBg);
        gc = stylePtr->selectGC;
    } else if ((rowPtr->flags|colPtr->flags|cellPtr->flags) & HIGHLIGHT) { 
        /* Highlighted */
        bg = stylePtr->highlightBg;
        gc = stylePtr->highlightGC;
    } else {            
        /* Normal */
        if (rowPtr->flatIndex & 0x1) {
            bg = CHOOSE(viewPtr->altBg, stylePtr->altBg);
        } else {
            bg = CHOOSE(viewPtr->normalBg, stylePtr->normalBg);
        }            
        gc = stylePtr->normalGC;
    }

    /* Draw background. */
    Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, x, y, colWidth,
        rowHeight, stylePtr->borderWidth, relief);

    /* Draw Rule */
    if (rowPtr->ruleHeight > 0) {
        XFillRectangle(viewPtr->display, drawable, rowPtr->ruleGC, 
                x, y + rowHeight - rowPtr->ruleHeight, 
                colWidth, rowPtr->ruleHeight);
        rowHeight -= rowPtr->ruleHeight;
    }
    if (colPtr->ruleWidth > 0) {
        XFillRectangle(viewPtr->display, drawable, colPtr->ruleGC, 
                       x + colWidth - colPtr->ruleWidth, y, 
                       colPtr->ruleWidth, rowHeight);
        colWidth -= colPtr->ruleWidth;
    }

    colWidth  -= 2 * stylePtr->borderWidth - PADDING(colPtr->pad);
    rowHeight -= 2 * stylePtr->borderWidth + 3;
    colWidth  -= 2 * stylePtr->borderWidth + 3;
    x += stylePtr->borderWidth + 1;
    y += stylePtr->borderWidth + 1;
    /* Draw the focus ring if this cell has focus. */
    if ((viewPtr->flags & FOCUS) && (viewPtr->focusCellPtr == cellPtr)) {
        XDrawRectangle(viewPtr->display, drawable, gc, x, y, colWidth, 
                       rowHeight);
    }
    x += CELL_PADX;
    y += CELL_PADY;
    cellHeight = cellPtr->height - 2 * (stylePtr->borderWidth + CELL_PADY) - 3;
    cellWidth = cellPtr->width - 2 * (stylePtr->borderWidth + CELL_PADX) - 3;

    /* Justify (x) and center (y) the contents of the cell. */
    if (rowHeight > cellHeight) {
        y += (rowHeight - cellHeight) / 2;
        rowHeight = cellHeight;
    }
    if (colWidth > cellWidth) {
        switch(stylePtr->justify) {
        case TK_JUSTIFY_RIGHT:
            x += (colWidth - cellWidth);
            break;
        case TK_JUSTIFY_CENTER:
            x += (colWidth - cellWidth) / 2;
            break;
        case TK_JUSTIFY_LEFT:
            break;
        }
    }
    if (stylePtr->icon != NULL) {
        int ix, iy, iw, ih;

        iw = IconWidth(stylePtr->icon);
        ih = IconHeight(stylePtr->icon);
        ix = x;
        iy = y + (rowHeight - ih) / 2;
        Tk_RedrawImage(IconBits(stylePtr->icon), 0, 0, iw, 
                       ih, drawable, ix, iy);
        x += stylePtr->gap + iw;
    }
    /* Image. */
    if (cellPtr->icon != NULL) {
        int ix, iy, iw, ih;
        
        iw = IconWidth(cellPtr->icon);
        ih = IconHeight(cellPtr->icon);
        iw += 2 * stylePtr->borderWidth + PADDING(stylePtr->padX);
        ih += 2 * stylePtr->borderWidth + PADDING(stylePtr->padY); 
        iy = y;
        ix = x;
        x += iw + stylePtr->gap;
        if (rowHeight > ih) {
            iy += (rowHeight - ih) / 2;
        }
        Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, ix, iy, iw, ih,
                             stylePtr->borderWidth, relief);
        iw -= 2 * stylePtr->borderWidth + PADDING(stylePtr->padX);
        ih -= 2 * stylePtr->borderWidth + PADDING(stylePtr->padY);
        ix += stylePtr->borderWidth + stylePtr->padX.side1;
        iy += stylePtr->borderWidth + stylePtr->padY.side1;
        Tk_RedrawImage(cellPtr->icon->tkImage, 0, 0, iw, ih, drawable, ix, iy);
    }

    if ((stylePtr->flags & SHOW_VALUE) && (cellPtr->textObjPtr != NULL)) {
        TextStyle ts;
        int xMax;
        TextLayout *textPtr;
        const char *text;
        int length;
        int tx, ty;
        
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_SetGC(ts, gc);
        xMax = colWidth;
        Blt_Ts_SetMaxLength(ts, xMax);
        text = Tcl_GetStringFromObj(cellPtr->textObjPtr, &length);
        textPtr = Blt_Ts_CreateLayout(text, length, &ts);
        ty = y;
        tx = x;
        if (rowHeight > textPtr->height) {
            ty += (rowHeight - textPtr->height) / 2;
        }
        Blt_Ts_DrawLayout(viewPtr->tkwin, drawable, textPtr, &ts, tx, ty);
        if ((stylePtr->flags & UNDERLINE_ACTIVE) && 
            (viewPtr->activeCellPtr == cellPtr)) {
            Blt_Ts_UnderlineChars(viewPtr->tkwin, drawable, textPtr,
               &ts, tx, ty);
        }
        Blt_Free(textPtr);
    }
}

#ifdef notdef
/*
 *---------------------------------------------------------------------------
 *
 * ImageBoxStyleIdentifyProc --
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The checkbox value is drawn.
 *
 *---------------------------------------------------------------------------
 */
static int
ImageBoxStyleIdentifyProc(TreeView *viewPtr, Cell *cellPtr, 
                          CellStyle *cellStylePtr, int x, int y)
{
    ImageBoxStyle *stylePtr = (ImageBoxStyle *)cellStylePtr;

    /* Pick the image, image title, and icon. */
    if ((x >= 0) && (x < width)) && (y >= 0) && (y < height)) {
        return TRUE;
    }
    return FALSE;
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * ImageBoxStyleFreeProc --
 *
 *      Releases resources allocated for the imagebox. 
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs allocated for the combobox are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
ImageBoxStyleFreeProc(CellStyle *cellStylePtr)
{
    ImageBoxStyle *stylePtr = (ImageBoxStyle *)cellStylePtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    iconOption.clientData = viewPtr;
    Blt_FreeOptions(stylePtr->classPtr->specs, (char *)stylePtr, 
                    viewPtr->display, 0);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&viewPtr->styleTable, stylePtr->hashPtr);
    } 
    if (stylePtr->link != NULL) {
        /* Only user-generated styles will be in the list. */
        Blt_Chain_DeleteLink(viewPtr->userStyles, stylePtr->link);
    }
    Blt_Free(stylePtr);
}


/*
 *---------------------------------------------------------------------------
 *
 * NewPushButtonStyle --
 *
 *      Creates a "imagebox" style.
 *
 * Results:
 *      A pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static CellStyle *
NewPushButtonStyle(TreeView *viewPtr, Blt_HashEntry *hPtr)
{
    PushButtonStyle *stylePtr;

    stylePtr = Blt_AssertCalloc(1, sizeof(PushButtonStyle));
    stylePtr->classPtr = &pushButtonStyleClass;
    stylePtr->viewPtr = viewPtr;
    stylePtr->relief = TK_RELIEF_RAISED;
    stylePtr->name = Blt_GetHashKey(&viewPtr->styleTable, hPtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->activeRelief = TK_RELIEF_RAISED;
    stylePtr->flags = SHOW_VALUE | EDITABLE | UNDERLINE_ACTIVE;
    stylePtr->borderWidth = 2;
    stylePtr->refCount = 1;
    stylePtr->offRelief = TK_RELIEF_FLAT;
    stylePtr->onRelief = TK_RELIEF_SUNKEN;
    stylePtr->activeButtonRelief = TK_RELIEF_RAISED;
    stylePtr->padX.side1 = stylePtr->padX.side2 = 2;
    stylePtr->padY.side1 = stylePtr->padY.side2 = 2;
    Blt_SetHashValue(hPtr, stylePtr);
    return (CellStyle *)stylePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * PushButtonStyleConfigureProc --
 *
 *      Configures a "imagebox" style.  This routine performs generates the
 *      GCs required for a combobox style.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs are created for the style.
 *
 *---------------------------------------------------------------------------
 */
static void
PushButtonStyleConfigureProc(CellStyle *cellStylePtr)
{
    PushButtonStyle *stylePtr = (PushButtonStyle *)cellStylePtr;
    GC newGC;
    XGCValues gcValues;
    unsigned long gcMask;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    gcMask = GCForeground | GCFont | GCLineWidth;
    gcValues.font = Blt_Font_Id(CHOOSE(viewPtr->font, stylePtr->font));
    gcValues.line_width = 1;

    /* Normal text. */
    gcValues.foreground = stylePtr->normalFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    stylePtr->normalGC = newGC;

    /* Disabled text. */
    gcValues.foreground = stylePtr->disabledFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    stylePtr->disabledGC = newGC;

    /* Selected text. */
    gcValues.foreground = stylePtr->selectFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    stylePtr->selectGC = newGC;

    /* Active text. */
    gcValues.foreground = stylePtr->activeFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    stylePtr->activeGC = newGC;

    /* Highlight text. */
    gcValues.foreground = stylePtr->highlightFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    stylePtr->highlightGC = newGC;

    if (Blt_ConfigModified(stylePtr->classPtr->specs, "-font", (char *)NULL)) {
        PropagateStyleChanges(cellStylePtr);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * PushButtonStyleGeometryProc --
 *
 *      Determines the space requirements for the pushbox given the image,
 *      text, and icon to be displayed.  
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The width and height fields of *cellPtr* are set with the computed
 *      dimensions.
 *
 *      +------+ +--------+
 *      |      | | Push   |
 *      | Icon | | Button | Text
 *      |      | | Image  |             
 *      +------+ +--------+             
 *              ^          ^  gap
 *---------------------------------------------------------------------------
 */
static void
PushButtonStyleGeometryProc(Cell *cellPtr, CellStyle *cellStylePtr)
{
    Column *colPtr;
    PushButtonStyle *stylePtr = (PushButtonStyle *)cellStylePtr;
    Entry *rowPtr;
    Tcl_Interp *interp;
    unsigned int width, height;
    TreeView *viewPtr;
    Tcl_Obj *objPtr;
    int imageWidth, imageHeight;
    int iconWidth, iconHeight;
    
    viewPtr = stylePtr->viewPtr;
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    cellPtr->flags &= ~GEOMETRY;        /* Remove the dirty flag from the
                                         * cell. */
    cellPtr->width = cellPtr->height = 2 * (stylePtr->borderWidth + FOCUS_PAD);
    cellPtr->width  += 2 * (CELL_PADX + PADDING(stylePtr->padX));
    cellPtr->height += 2 * (CELL_PADY + PADDING(stylePtr->padY));
    cellPtr->width  += colPtr->ruleWidth + PADDING(colPtr->pad);
    cellPtr->height += rowPtr->ruleHeight;

    interp = viewPtr->interp;
    objPtr = FormatCell(cellStylePtr, cellPtr);
    if (objPtr == NULL) {
        Tcl_BackgroundError(interp);
        return;
    }
    iconWidth = iconHeight = 0;
    /* Icon */
    if (stylePtr->onIcon != NULL) {
        int w, h;
        
        w = IconWidth(stylePtr->onIcon);
        if (w > iconWidth) {
            iconWidth = w;
        }
        h = IconHeight(stylePtr->onIcon);
        if (h > iconHeight) {
            iconHeight = h;
        }
    }
    if (stylePtr->offIcon != NULL) {
        int w, h;
        
        w = IconWidth(stylePtr->offIcon);
        if (w > iconWidth) {
            iconWidth = w;
        }
        h = IconHeight(stylePtr->offIcon);
        if (h > iconHeight) {
            iconHeight = h;
        }
    }
    if (stylePtr->icon != NULL) {
        int w, h;
        
        w = IconWidth(stylePtr->icon);
        if (w > iconWidth) {
            iconWidth = w;
        }
        h = IconHeight(stylePtr->icon);
        if (h > iconHeight) {
            iconHeight = h;
        }
    } 
    /* On image.  */
    imageHeight = imageWidth = 0;
    if (stylePtr->onImage != NULL) {
        int w, h;

        Tk_SizeOfImage(stylePtr->onImage, &w, &h);
        if (w > imageWidth) {
            imageWidth = w;
        }
        if (h > imageHeight) {
            imageHeight = h;
        }
    }
    /* Off image.  */
    if (stylePtr->offImage != NULL) {
        int w, h;

        Tk_SizeOfImage(stylePtr->offImage, &w, &h);
        if (w > imageWidth) {
            imageWidth = w;
        }
        if (h > imageHeight) {
            imageHeight = h;
        }
    }
    width = iconWidth;
    height = iconHeight;
    if (iconWidth > 0) {
        width += stylePtr->gap;
    }
    if (imageWidth > 0) {
        imageWidth += PADDING(stylePtr->padX) + 2*stylePtr->borderWidth;
        width += imageWidth + stylePtr->gap;
    }
    if (imageHeight > height) {
        imageHeight += PADDING(stylePtr->padY) + 2*stylePtr->borderWidth;
        if (height < imageHeight) {
            height = imageHeight;
        }
    }
    if ((stylePtr->flags & SHOW_VALUE) && (cellPtr->textObjPtr != NULL)) {
        TextStyle ts;
        unsigned int tw, th;
        
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_GetExtents(&ts, Tcl_GetString(cellPtr->textObjPtr), &tw, &th);
        if (th > height) {
            height = th;
        }
       width += tw + stylePtr->gap;
    }
    cellPtr->width += width;
    cellPtr->height += height;
    cellPtr->width  = ODD(cellPtr->width);
    cellPtr->height = ODD(cellPtr->height);
}

/*
 *---------------------------------------------------------------------------
 *
 * PushButtonStyleDrawProc --
 *
 *      Draws the "imagebox" given the screen coordinates and the
 *      value to be displayed.  
 *
 *      +------+ +--------+
 *      |      | | Push   |
 *      | Icon | | Button | Text
 *      |      | | Image  |             
 *      +------+ +--------+             
 *              ^          ^  gap
 *---------------------------------------------------------------------------
 */
static void
PushButtonStyleDrawProc(Cell *cellPtr, Drawable drawable,
                        CellStyle *cellStylePtr, int x, int y)
{
    Blt_Bg bg, buttonBg;
    Entry *rowPtr;
    Column *colPtr;
    GC gc;
    PushButtonStyle *stylePtr = (PushButtonStyle *)cellStylePtr;
    int colWidth, rowHeight, cellWidth, cellHeight;
    int buttonRelief;
    Tcl_Obj *textObjPtr;
    TreeView *viewPtr;
    int bool;
    Tk_Image tkImage;
    
    viewPtr = stylePtr->viewPtr;
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    buttonRelief = -1;
    if (cellPtr->textObjPtr == NULL) {
        bool = 0;
    } else {
        const char *s1, *s2;

        s1 = Tcl_GetString(stylePtr->onValueObjPtr);
        s2 = Tcl_GetString(cellPtr->textObjPtr);
        bool = (strcmp(s1, s2) == 0);
    }
    if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & DISABLED) {
        /* Disabled */
        bg = CHOOSE(viewPtr->disabledBg, stylePtr->disabledBg);
        gc = stylePtr->disabledGC;
    } else if (RowSelected(rowPtr)) {
        /* Selected */
        bg = CHOOSE(viewPtr->selectBg, stylePtr->selectBg);
        gc = stylePtr->selectGC;
    } else if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & HIGHLIGHT) {
        /* Highlighted */
        bg = stylePtr->highlightBg;
        gc = stylePtr->highlightGC;
    } else {
        /* Normal */
        if (rowPtr->flatIndex & 0x1) {
            bg = CHOOSE(viewPtr->altBg, stylePtr->altBg);
        } else {
            bg = CHOOSE(viewPtr->normalBg, stylePtr->normalBg);
        }            
        gc = stylePtr->normalGC;
    }
    rowHeight = rowPtr->height - rowPtr->ruleHeight;
    colWidth  = colPtr->width - colPtr->ruleWidth;
    if (bool) {
        textObjPtr = stylePtr->onValueObjPtr;
        buttonRelief = stylePtr->onRelief;
        buttonBg = CHOOSE(bg, stylePtr->onButtonBg);
    } else {
        textObjPtr = stylePtr->offValueObjPtr;
        buttonRelief = stylePtr->offRelief;
        buttonBg = CHOOSE(bg, stylePtr->offButtonBg);
    }
    if ((viewPtr->activeCellPtr == cellPtr) && (viewPtr->postPtr == cellPtr)) {
        buttonBg = stylePtr->activeButtonBg;
        if (viewPtr->postPtr == cellPtr) {
            buttonRelief = stylePtr->postedButtonRelief;
        }
    }
    
    /* Draw background. */
    Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, x, y, colWidth,
        rowHeight, 0, TK_RELIEF_FLAT);

    /* Draw Rule */
    if (rowPtr->ruleHeight > 0) {
        XFillRectangle(viewPtr->display, drawable, rowPtr->ruleGC, 
                x, y + rowHeight, colWidth, rowPtr->ruleHeight);
    }
    if (colPtr->ruleWidth > 0) {
        XFillRectangle(viewPtr->display, drawable, colPtr->ruleGC, 
                x + colWidth, y, colPtr->ruleWidth, rowHeight);
    }
    x += stylePtr->borderWidth + colPtr->pad.side1;
    y += stylePtr->borderWidth;


    x += CELL_PADX + FOCUS_PAD;
    y += CELL_PADY + FOCUS_PAD;
    rowHeight -= 2 * (FOCUS_PAD + CELL_PADY);
    colWidth  -= 2 * (FOCUS_PAD + CELL_PADX);

    cellHeight = cellPtr->height - 
        2 * (stylePtr->borderWidth + CELL_PADY + FOCUS_PAD);
    cellWidth  = cellPtr->width  - PADDING(colPtr->pad) - 
        2 * (stylePtr->borderWidth + CELL_PADX + FOCUS_PAD);

    /* Justify (x) and center (y) the contents of the cell. */
    if (rowHeight > cellHeight) {
        y += (rowHeight - cellHeight) / 2;
        rowHeight = cellHeight;
    }
    if (colWidth > cellWidth) {
        switch(stylePtr->justify) {
        case TK_JUSTIFY_RIGHT:
            x += (colWidth - cellWidth);
            break;
        case TK_JUSTIFY_CENTER:
            x += (colWidth - cellWidth) / 2;
            break;
        case TK_JUSTIFY_LEFT:
            break;
        }
    }
    if (stylePtr->icon != NULL) {
        int ix, iy, iw, ih;

        iw = IconWidth(stylePtr->icon);
        ih = IconHeight(stylePtr->icon);
        ix = x;
        iy = y + (rowHeight - ih) / 2;
        Tk_RedrawImage(IconBits(stylePtr->icon), 0, 0, iw, 
                       ih, drawable, ix, iy);
        x += stylePtr->gap + iw;
    }
    /* Pushbutton. */
    tkImage = NULL;
    tkImage = (bool) ? stylePtr->onImage : stylePtr->offImage;
    if (tkImage == NULL) {
        tkImage = stylePtr->onImage;
    }
    if (tkImage != NULL) {
        int ix, iy, iw, ih;
        
        Tk_SizeOfImage(tkImage, &iw, &ih);
        iw += 2 * stylePtr->borderWidth + PADDING(stylePtr->padX);
        ih += 2 * stylePtr->borderWidth + PADDING(stylePtr->padY); 
        iy = y;
        ix = x;
        x += iw + stylePtr->gap;
        if (rowHeight > ih) {
            iy += (rowHeight - ih) / 2;
        }
        Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, buttonBg, ix, iy, iw, ih,
                             stylePtr->borderWidth, buttonRelief);
        iw -= 2 * stylePtr->borderWidth + PADDING(stylePtr->padX);
        ih -= 2 * stylePtr->borderWidth + PADDING(stylePtr->padY);
        ix += stylePtr->borderWidth + stylePtr->padX.side1;
        iy += stylePtr->borderWidth + stylePtr->padY.side1;
        Tk_RedrawImage(tkImage, 0, 0, iw, ih, drawable, ix, iy);
    }
    if ((stylePtr->flags & SHOW_VALUE) && (textObjPtr != NULL)) {
        TextStyle ts;
        int xMax;
        TextLayout *textPtr;
        const char *text;
        int length;
        int tx, ty;
        
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_SetGC(ts, gc);
        xMax = colWidth;
        Blt_Ts_SetMaxLength(ts, xMax);
        text = Tcl_GetStringFromObj(textObjPtr, &length);
        textPtr = Blt_Ts_CreateLayout(text, length, &ts);
        ty = y;
        tx = x;
        if (rowHeight > textPtr->height) {
            ty += (rowHeight - textPtr->height) / 2;
        }
        Blt_Ts_DrawLayout(viewPtr->tkwin, drawable, textPtr, &ts, tx, ty);
        if ((stylePtr->flags & UNDERLINE_ACTIVE) && 
            (viewPtr->activeCellPtr == cellPtr)) {
            Blt_Ts_UnderlineChars(viewPtr->tkwin, drawable, textPtr,
               &ts, tx, ty);
        }
        Blt_Free(textPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * PushButtonStyleIdentifyProc --
 *
 *      +------+ +--------+
 *      |      | | Push   |
 *      | Icon | | Button | Text
 *      |      | | Image  |             
 *      +------+ +--------+             
 *              ^          ^  gap
 *---------------------------------------------------------------------------
 */
static const char *
PushButtonStyleIdentifyProc(Cell *cellPtr, CellStyle *cellStylePtr, int x,
                            int y)
{
    PushButtonStyle *stylePtr = (PushButtonStyle *)cellStylePtr;
    Entry *rowPtr;
    Column *colPtr;
    int rowHeight, colWidth;
    Tk_Image tkImage;
    int bool;
    int xOffset, yOffset;
    
    /* x-y coordinates are relative to the cell. */
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;
    /* Pick the image, image title, and icon. */
    rowHeight = rowPtr->height;
    colWidth = colPtr->width;
#ifdef notdef
    fprintf(stderr, "cell test: x=%d y=%d 0,0 %dx%d\n",
                x, y, colWidth, rowHeight);
#endif
    if ((x < 0) || (x >= colWidth) || (y < 0) || (y >= rowHeight)) {
        return "";
    }
    xOffset = stylePtr->borderWidth + colPtr->pad.side1;
    yOffset = stylePtr->borderWidth;
    xOffset += CELL_PADX + FOCUS_PAD;
    yOffset += CELL_PADY + FOCUS_PAD;
    rowHeight -= 2 * (FOCUS_PAD + CELL_PADY);
    colWidth  -= 2 * (FOCUS_PAD + CELL_PADX);
    if (stylePtr->icon != NULL) {
        int ix, iy, ih, iw;
        
        ih = IconHeight(stylePtr->icon);
        iw = IconWidth(stylePtr->icon);
        iy = yOffset + (rowHeight - ih) / 2;
        ix = xOffset;
#ifdef notdef
        fprintf(stderr, "icon test: x=%d y=%d %d,%d %dx%d\n",
                x, y, ix, iy, iw, ih);
#endif
        if ((x >= ix) && (x < (ix+iw)) && (y >= iy) && (y < (ih+iy))) {
            return "icon";
        }
        xOffset += stylePtr->gap + iw;
    }
    if (cellPtr->textObjPtr == NULL) {
        bool = 0;
    } else {
        const char *s1, *s2;

        s1 = Tcl_GetString(stylePtr->onValueObjPtr);
        s2 = Tcl_GetString(cellPtr->textObjPtr);
        bool = (strcmp(s1, s2) == 0);
    }
    /* Pushbutton. */
    tkImage = NULL;
    tkImage = (bool) ? stylePtr->onImage : stylePtr->offImage;
    if (tkImage == NULL) {
        tkImage = stylePtr->onImage;
    }
    if (tkImage != NULL) {
        int ix, iy, iw, ih;
        
        Tk_SizeOfImage(tkImage, &iw, &ih);
        iw += 2 * stylePtr->borderWidth + PADDING(stylePtr->padX);
        ih += 2 * stylePtr->borderWidth + PADDING(stylePtr->padY); 
        ix = xOffset;
        iy = yOffset + (rowHeight - ih) / 2;
#ifdef notdef
        fprintf(stderr, "button text: x=%d y=%d %d,%d %dx%d\n",
                x, y, ix, iy, iw, ih);
#endif
        if ((x >= ix) && (x < (ix+iw)) && (y >= iy) && (y < (iy+ih))) {
            return "button";
        }
        x -= stylePtr->gap + iw;
    }
    return "text";
}

/*
 *---------------------------------------------------------------------------
 *
 * PushButtonStyleFreeProc --
 *
 *      Releases resources allocated for the pushbutton. 
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs allocated for the combobox are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
PushButtonStyleFreeProc(CellStyle *cellStylePtr)
{
    PushButtonStyle *stylePtr = (PushButtonStyle *)cellStylePtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    iconOption.clientData = viewPtr;
    Blt_FreeOptions(stylePtr->classPtr->specs, (char *)stylePtr, 
                    viewPtr->display, 0);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&viewPtr->styleTable, stylePtr->hashPtr);
    } 
    if (stylePtr->link != NULL) {
        /* Only user-generated styles will be in the list. */
        Blt_Chain_DeleteLink(viewPtr->userStyles, stylePtr->link);
    }
    Blt_Free(stylePtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * NewRadioButtonStyle --
 *
 *      Creates a "radiobutton" style.
 *
 * Results:
 *      A pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static RadioButtonStyle *
NewRadioButtonStyle(TreeView *viewPtr, Blt_HashEntry *hPtr)
{
    RadioButtonStyle *stylePtr;

    stylePtr = Blt_AssertCalloc(1, sizeof(RadioButtonStyle));
    stylePtr->classPtr = &radioButtonStyleClass;
    stylePtr->viewPtr = viewPtr;
    stylePtr->gap = 4;
    stylePtr->size = 15;
    stylePtr->lineWidth = 2;
    stylePtr->name = Blt_GetHashKey(&viewPtr->styleTable, hPtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->flags = SHOW_VALUE | EDITABLE | UNDERLINE_ACTIVE;
    stylePtr->relief = TK_RELIEF_FLAT;
    stylePtr->activeRelief = TK_RELIEF_FLAT;
    stylePtr->borderWidth = 1;
    stylePtr->refCount = 1;
    Blt_SetHashValue(hPtr, stylePtr);
    return stylePtr;
}

static Tcl_Obj *
FormatRadioButtonStyleCell(CellStyle *cellStylePtr, Cell *cellPtr)
{
    Column *colPtr;
    Tcl_Obj *valueObjPtr, *fmtCmdObjPtr;
    Entry *rowPtr;
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)cellStylePtr;
    Tcl_Interp *interp;
    Tcl_Obj *textObjPtr;
    
    interp = stylePtr->viewPtr->interp;
    if (cellPtr->textObjPtr != NULL) {
        Tcl_DecrRefCount(cellPtr->textObjPtr);
        cellPtr->textObjPtr = NULL;
    }
    if (cellPtr->icon != NULL) {
        FreeIcon(cellPtr->icon);
        cellPtr->icon = NULL;
    }
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    if (GetData(rowPtr, colPtr->key, &valueObjPtr) != TCL_OK) {
        return NULL;                            /* No data ??? */
    }
    if (valueObjPtr == NULL) {
        return NULL;
    }
    if (stylePtr->iconMapObjPtr != NULL) {
        Tcl_Obj *iconObjPtr;
        
        iconObjPtr = Tcl_ObjGetVar2(interp, stylePtr->iconMapObjPtr,
                                    valueObjPtr, TCL_GLOBAL_ONLY);
        if (iconObjPtr != NULL) {
            const char *iconName;
            Icon icon;
            
            iconName = Tcl_GetString(iconObjPtr);
            icon = GetIcon(cellStylePtr, iconName);
            if (icon == NULL) {
                return NULL;
            }
            if (cellPtr->icon != NULL) {
                FreeIcon(cellPtr->icon);
            }
            cellPtr->icon = icon;
        }
    }
    if (stylePtr->textMapObjPtr != NULL) {
        textObjPtr = Tcl_ObjGetVar2(interp, stylePtr->textMapObjPtr,
                valueObjPtr, TCL_GLOBAL_ONLY);
    } else {
        textObjPtr = valueObjPtr;
    }
    if (stylePtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = stylePtr->fmtCmdObjPtr;
    } else if (colPtr->fmtCmdObjPtr != NULL) {
        fmtCmdObjPtr = colPtr->fmtCmdObjPtr;
    } else {
        fmtCmdObjPtr = NULL;
    } 
    if (fmtCmdObjPtr != NULL) {
        Tcl_Interp *interp = rowPtr->viewPtr->interp;
        Tcl_Obj *fmtCmdObjPtr, *objPtr;
        int result;
        
        fmtCmdObjPtr = Tcl_DuplicateObj(colPtr->fmtCmdObjPtr);
        objPtr = Tcl_NewLongObj(Blt_Tree_NodeId(rowPtr->node));
        /* Add the node Id */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, objPtr);
        /* And the cell value. */
        Tcl_ListObjAppendElement(interp, fmtCmdObjPtr, valueObjPtr);
        Tcl_IncrRefCount(fmtCmdObjPtr);
        result = Tcl_EvalObjEx(interp, fmtCmdObjPtr, TCL_EVAL_GLOBAL);
        Tcl_DecrRefCount(fmtCmdObjPtr);
        if (result != TCL_OK) {
            Tcl_BackgroundError(interp);
            return NULL;
        }
        objPtr = Tcl_GetObjResult(interp);
        /* Need to make a copy of the result. */
        Tcl_IncrRefCount(objPtr);
        cellPtr->textObjPtr = objPtr;
        return objPtr;
    } else {
        Tcl_IncrRefCount(textObjPtr);
        cellPtr->textObjPtr = textObjPtr;
        return textObjPtr;
    }
    return NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * RadioButtonStyleConfigureProc --
 *
 *      Configures a "radiobutton" style.  This routine performs generates the
 *      GCs required for a checkbox style.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs are created for the style.
 *
 *---------------------------------------------------------------------------
 */
static void
RadioButtonStyleConfigureProc(CellStyle *cellStylePtr)
{
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)cellStylePtr;
    GC newGC;
    TreeView *viewPtr;
    XGCValues gcValues;
    unsigned long gcMask;

    viewPtr = stylePtr->viewPtr;

    gcMask = GCForeground | GCFont | GCDashList | GCLineWidth | GCLineStyle;
    gcValues.dashes = 1;
    gcValues.font = Blt_Font_Id(CHOOSE(viewPtr->font, stylePtr->font));
    gcValues.line_width = 0;
    gcValues.line_style = LineOnOffDash;

    /* Normal text. */
    gcValues.foreground = CHOOSE(viewPtr->normalFg, stylePtr->normalFg)->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    stylePtr->normalGC = newGC;

    /* Active text. */
    gcValues.foreground = stylePtr->activeFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    stylePtr->activeGC = newGC;

    /* Disabled text. */
    gcValues.foreground = stylePtr->disabledFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    stylePtr->disabledGC = newGC;

    /* Highlight text. */
    gcValues.foreground = stylePtr->highlightFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    stylePtr->highlightGC = newGC;

    /* Selected text. */
    gcValues.foreground = stylePtr->selectFg->pixel;
    newGC = Tk_GetGC(viewPtr->tkwin, gcMask, &gcValues);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    stylePtr->selectGC = newGC;

    if ((stylePtr->flags & SHOW_VALUE) && 
        (Blt_ConfigModified(stylePtr->classPtr->specs, "-font", (char *)NULL))){
        /* Font sizes can change the size of the cell. */
        PropagateStyleChanges(cellStylePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * RadioButtonStyleGeometryProc --
 *
 *      Determines the space requirements for the "radiobutton" given the
 *      value to be displayed.  Depending upon whether an icon or text is
 *      displayed and their relative placements, this routine computes the
 *      space needed for the text entry.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The width and height fields of *valuePtr* are set with the computed
 *      dimensions.
 *
 *---------------------------------------------------------------------------
 */
static void
RadioButtonStyleGeometryProc(Cell *cellPtr, CellStyle *cellStylePtr)
{
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)cellStylePtr;
    unsigned int bw, bh, iw, ih, tw, th, gap;
    TreeView *viewPtr;
    Entry *rowPtr;
    Column *colPtr;

    viewPtr = stylePtr->viewPtr;
    cellPtr->flags &= ~GEOMETRY;        /* Remove the geometry flag from
                                         * the cell. */
    rowPtr = cellPtr->entryPtr;
    colPtr = cellPtr->colPtr;

    bw = bh = ODD(stylePtr->size);
    tw = th = iw = ih = 0;

    cellPtr->width  = 2 * (stylePtr->borderWidth + FOCUS_PAD + CELL_PADX);
    cellPtr->height = 2 * (stylePtr->borderWidth + FOCUS_PAD + CELL_PADY);
    cellPtr->width  += colPtr->ruleWidth + PADDING(colPtr->pad);
    cellPtr->height += rowPtr->ruleHeight;

    if (stylePtr->icon != NULL) {
        iw = IconWidth(stylePtr->icon);
        ih = IconHeight(stylePtr->icon);
    } 
    FormatRadioButtonStyleCell(cellStylePtr, cellPtr);
    gap = 0;
    cellPtr->textWidth = cellPtr->textHeight =  0;
    if ((cellPtr->textObjPtr != NULL) && (stylePtr->flags & SHOW_VALUE)) {
        TextStyle ts;
        const char *string;
        unsigned int tw, th;

        string = Tcl_GetString(cellPtr->textObjPtr);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_GetExtents(&ts, string, &tw, &th);
        if (stylePtr->icon != NULL) {
            gap = stylePtr->gap;
        }
        cellPtr->textWidth = tw;
        cellPtr->textHeight = th;
    }
    cellPtr->width += stylePtr->gap + bw + iw + gap + tw;
    cellPtr->height += MAX3(bh, th, ih);
}

/*
 *---------------------------------------------------------------------------
 *
 * RadioButtonStyleDrawProc --
 *
 *      Draws the "radiobutton" given the screen coordinates and the cell to
 *      be displayed.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The checkbox cell is drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
RadioButtonStyleDrawProc(Cell *cellPtr, Drawable drawable,
                         CellStyle *cellStylePtr, int x, int y)
{
    Blt_Bg bg;
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)cellStylePtr;
    Column *colPtr;
    TreeView *viewPtr;
    int bool;
    int relief;
    int gap, colWidth, rowHeight, cellHeight, cellWidth;
    int ix, iy, iw, ih;
    int tx, ty, th;
    int bx, by, bw, bh;
    Entry *rowPtr;
    GC gc;
    Icon icon;
    
    viewPtr = stylePtr->viewPtr;
    colPtr = cellPtr->colPtr;
    rowPtr = cellPtr->entryPtr;
    relief = stylePtr->relief;
    rowHeight = rowPtr->height - rowPtr->ruleHeight;
    colWidth  = colPtr->width - colPtr->ruleWidth;
    if ((colWidth <= 0) || (rowHeight <= 0)) {
        return;
    }
    if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & DISABLED) {
        /* Disabled */
        bg = CHOOSE(viewPtr->disabledBg, stylePtr->disabledBg);
        gc = stylePtr->disabledGC;
    } else if ((stylePtr->flags & ACTIVE_COLORS) && 
               (viewPtr->activeCellPtr == cellPtr)) {
        /* Active */
        bg = CHOOSE(viewPtr->activeBg, stylePtr->activeBg);
        gc = stylePtr->activeGC;
        relief = stylePtr->activeRelief;
    } else if (RowSelected(rowPtr)) {
        /* Selected */
        bg = CHOOSE(viewPtr->selectBg, stylePtr->selectBg);
        gc = stylePtr->selectGC;
        if (viewPtr->activeCellPtr == cellPtr) {
            relief = stylePtr->activeRelief;
        }
    } else if ((cellPtr->flags|rowPtr->flags|colPtr->flags) & HIGHLIGHT) {
        /* Highlighted */
        bg = stylePtr->highlightBg;
        gc = stylePtr->highlightGC;
    } else {
        /* Normal */
        if (rowPtr->flatIndex & 0x1) {
            bg = CHOOSE(viewPtr->altBg, stylePtr->altBg);
        } else {
            bg = CHOOSE(viewPtr->normalBg, stylePtr->normalBg);
        }            
        gc = stylePtr->normalGC;
    }

    /* Draw background. */
    Blt_Bg_FillRectangle(viewPtr->tkwin, drawable, bg, x, y, 
                colWidth, rowHeight, stylePtr->borderWidth, relief);

    /* Draw Rule */
    if (rowPtr->ruleHeight > 0) {
        XFillRectangle(viewPtr->display, drawable, rowPtr->ruleGC, 
                x, y + rowHeight, colWidth, rowPtr->ruleHeight);
    }
    if (colPtr->ruleWidth > 0) {
        XFillRectangle(viewPtr->display, drawable, colPtr->ruleGC, 
                x + colWidth, y, colPtr->ruleWidth, rowHeight);
    }
    rowHeight -= 2 * stylePtr->borderWidth;
    colWidth  -= 2 * stylePtr->borderWidth - PADDING(colPtr->pad);

    x += stylePtr->borderWidth + colPtr->pad.side1;
    y += stylePtr->borderWidth;

    /* Draw the focus ring if this cell has focus. */
    if ((viewPtr->flags & FOCUS) && (viewPtr->focusCellPtr == cellPtr)) {
        XDrawRectangle(viewPtr->display, drawable, gc, x+2, y+2, colWidth - 5, 
                       rowHeight - 4);
    }
    x += CELL_PADX + FOCUS_PAD;
    y += CELL_PADY + FOCUS_PAD;
    rowHeight -= 2 * (FOCUS_PAD + CELL_PADY);
    colWidth  -= 2 * (FOCUS_PAD + CELL_PADX);

    cellHeight = cellPtr->height - 
        2 * (stylePtr->borderWidth + CELL_PADY + FOCUS_PAD);
    cellWidth =  cellPtr->width  - PADDING(colPtr->pad) - 
        2 * (stylePtr->borderWidth + CELL_PADX + FOCUS_PAD);

    /* Justify (x) and center (y) the contents of the cell. */
    if (rowHeight > cellHeight) {
        y += (rowHeight - cellHeight) / 2;
        rowHeight = cellHeight;
    }
    if (colWidth > cellWidth) {
        switch(stylePtr->justify) {
        case TK_JUSTIFY_RIGHT:
            x += (colWidth - cellWidth);
            break;
        case TK_JUSTIFY_CENTER:
            x += (colWidth - cellWidth) / 2;
            break;
        case TK_JUSTIFY_LEFT:
            break;
        }
    }
    th = iw = ih = 0;                   /* Suppress compiler warning. */
    gap = 0;

    bool = 0;

    if (stylePtr->varObjPtr != NULL) {
        Tcl_Obj *valueObjPtr;
        
        valueObjPtr = Tcl_ObjGetVar2(viewPtr->interp, stylePtr->varObjPtr,
                                     NULL, 
                TCL_GLOBAL_ONLY | TCL_LEAVE_ERR_MSG);
        if (valueObjPtr != NULL) {
            const char *s1, *s2;
            s1 = Tcl_GetString(valueObjPtr);
            s2 = Tcl_GetString(cellPtr->textObjPtr);
            bool = (strcmp(s1, s2) == 0);
        }
    } else if (cellPtr->textObjPtr != NULL) {
        int value;
        
        if (Tcl_GetIntFromObj(NULL, cellPtr->textObjPtr, &value) == TCL_OK) {
            bool = value;
        }
    }

    /*
     * Draw the indicator. 
     */
    bw = bh = ODD(stylePtr->size);
    bx = x;
    by = y;
    if (rowHeight > bh) {
        by += (rowHeight - bh) / 2;
    }
    {
        Blt_Picture picture;
        unsigned int bw, bh;

        bw = bh = ODD(stylePtr->size) + 2;
        picture = Blt_PaintRadioButton(bw, bh, bg,
                stylePtr->fillColor, stylePtr->checkColor, bool);
        if (stylePtr->painter == NULL) {
            stylePtr->painter = Blt_GetPainter(viewPtr->tkwin, 1.0);
        }
        Blt_PaintPicture(stylePtr->painter, drawable, picture, 0, 0,
                         bw, bh, bx, by);
    }
    iw = ih = 0;
    icon = (cellPtr->icon != NULL) ? cellPtr->icon : stylePtr->icon;
    if (icon != NULL) {
        iw = IconWidth(icon);
        ih = IconHeight(icon);
    }
    th = 0;
    gap = 0;
    if (stylePtr->flags & SHOW_VALUE) {
        th = cellPtr->textHeight;
        if (icon != NULL) {
            gap = stylePtr->gap;
        }
    }
    x = bx + bw + stylePtr->gap;

    /* The icon sits to the left of the text. */
    ix = x;
    iy = y + (rowHeight - ih) / 2;
    tx = ix + iw + gap;
    ty = y + (rowHeight - th) / 2;
    if (icon != NULL) {
        Tk_RedrawImage(IconBits(icon), 0, 0, iw, ih, drawable, ix, iy);
    }
    if ((cellPtr->textObjPtr != NULL) && (stylePtr->flags & SHOW_VALUE)) {
        TextStyle ts;
        int maxLength;
        const char *string;
        int length;
        TextLayout *textPtr;

        string = Tcl_GetStringFromObj(cellPtr->textObjPtr, &length);
        Blt_Ts_InitStyle(ts);
        Blt_Ts_SetFont(ts, CHOOSE(viewPtr->font, stylePtr->font));
        Blt_Ts_SetGC(ts, gc);
        maxLength = colWidth - iw - bw - gap - stylePtr->gap;
        Blt_Ts_SetMaxLength(ts, maxLength);
        textPtr = Blt_Ts_CreateLayout(string, length, &ts);
        Blt_Ts_DrawLayout(viewPtr->tkwin, drawable, textPtr, &ts, tx, ty);
        if ((stylePtr->flags & UNDERLINE_ACTIVE) && 
            (viewPtr->activeCellPtr == cellPtr)) {
            Blt_Ts_UnderlineChars(viewPtr->tkwin, drawable, textPtr,
                &ts, tx, ty);
        }
        Blt_Free(textPtr);
    }
    stylePtr->flags &= ~STYLE_DIRTY;
}

/*
 *---------------------------------------------------------------------------
 *
 * RadioButtonStyleIdentifyProc --
 *
 *      Draws the radiobutton given the screen coordinates and the cell to
 *      be displayed.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The checkbox cell is drawn.
 *
 *---------------------------------------------------------------------------
 */
static const char *
RadioButtonStyleIdentifyProc(Cell *cellPtr, CellStyle *cellStylePtr, 
                          int x, int y)
{
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)cellStylePtr;
    int tx;
    unsigned int bw;
    Column *colPtr;

    colPtr = cellPtr->colPtr;
    bw = ODD(stylePtr->size);
    tx = stylePtr->borderWidth + FOCUS_PAD + CELL_PADX + 
        colPtr->pad.side1 + bw + stylePtr->gap;
    if ((x >= 0) && (x < tx)) {
        return "button";
    }
    return "text";
}

/*
 *---------------------------------------------------------------------------
 *
 * RadioButtonStyleFreeProc --
 *
 *      Releases resources allocated for the checkbox. The resources freed
 *      by this routine are specific only to the "radiobutton".  Other
 *      resources (common to all styles) are freed in the
 *      Blt_TreeView_FreeStyle routine.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      GCs allocated for the checkbox are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
RadioButtonStyleFreeProc(CellStyle *cellStylePtr)
{
    RadioButtonStyle *stylePtr = (RadioButtonStyle *)cellStylePtr;
    TreeView *viewPtr;

    viewPtr = stylePtr->viewPtr;
    iconOption.clientData = viewPtr;
    Blt_FreeOptions(stylePtr->classPtr->specs, (char *)stylePtr, 
                    viewPtr->display, 0);
    if (stylePtr->selectGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->selectGC);
    }
    if (stylePtr->highlightGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->highlightGC);
    }
    if (stylePtr->disabledGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->disabledGC);
    }
    if (stylePtr->activeGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->activeGC);
    }
    if (stylePtr->normalGC != NULL) {
        Tk_FreeGC(viewPtr->display, stylePtr->normalGC);
    }
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&viewPtr->styleTable, stylePtr->hashPtr);
    } 
    if (stylePtr->link != NULL) {
        /* Only user-generated styles will be in the list. */
        Blt_Chain_DeleteLink(viewPtr->userStyles, stylePtr->link);
    }
    Blt_Free(stylePtr);
}

CellStyle *
Blt_TreeView_CreateStyle(
    Tcl_Interp *interp,
    TreeView *viewPtr,                  /* Blt_TreeView_ widget. */
    int type,                           /* Type of style: either
                                         * STYLE_TEXTBOX, STYLE_COMBOBOX,
                                         * STYLE_RADIOBUTTON, or
                                         * STYLE_CHECKBOX */
    const char *styleName,              /* Name of the new style. */
    int objc,
    Tcl_Obj *const *objv)
{    
    Blt_HashEntry *hPtr;
    int isNew;
    CellStyle *stylePtr;
    
    hPtr = Blt_CreateHashEntry(&viewPtr->styleTable, styleName, &isNew);
    if (!isNew) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "cell style \"", styleName, 
                             "\" already exists", (char *)NULL);
        }
        return NULL;
    }
    /* Create the new marker based upon the given type */
    switch (type) {
    case STYLE_TEXTBOX:
        stylePtr = (CellStyle *)NewTextBoxStyle(viewPtr, hPtr);      break;
    case STYLE_COMBOBOX:
        stylePtr = (CellStyle *)NewComboBoxStyle(viewPtr, hPtr);     break;
    case STYLE_CHECKBOX:
        stylePtr = (CellStyle *)NewCheckBoxStyle(viewPtr, hPtr);     break;
    case STYLE_IMAGEBOX:
        stylePtr = (CellStyle *)NewImageBoxStyle(viewPtr, hPtr);     break;
    case STYLE_RADIOBUTTON:
        stylePtr = (CellStyle *)NewRadioButtonStyle(viewPtr, hPtr);  break;
    case STYLE_PUSHBUTTON:
        stylePtr = (CellStyle *)NewPushButtonStyle(viewPtr, hPtr);   break;
    default:
        return NULL;
    }
    iconOption.clientData = viewPtr;
    if (Blt_ConfigureComponentFromObj(interp, viewPtr->tkwin, styleName, 
        stylePtr->classPtr->className, stylePtr->classPtr->specs, 
        objc, objv, (char *)stylePtr, 0) != TCL_OK) {
        (*stylePtr->classPtr->freeProc)(stylePtr);
        return NULL;
    }
    return stylePtr;
}

#endif /*TREEVIEW*/
