/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltStyledText.c --
 *
 *	This file implements styled text objects for BLT. It allows BLT
 *	widgets to use Tk text widget-like styled text without replicating
 *	operations in each widget to handle styled text.
 *
 * Copyright 2019 George A. Howlett. All rights reserved.  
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

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#include <bltAlloc.h>
#include "bltChain.h"
#include "bltHash.h"
#include "bltImage.h"
#include "bltPicture.h"
#include "bltFont.h"
#include "bltStyledText.h"
#include "bltBg.h"
#include "bltPainter.h"
#include "bltBind.h"
#include "bltSwitch.h"
#include "bltOp.h"
#include "bltInitCmd.h"

#define DEF_STYLED_TEXT         (char *)NULL
#define DEF_TEXT                (char *)NULL
#define DEF_DELETE_COMMAND      (char *)NULL

#define DEF_STYLE_ACTIVE_COLOR        (char *)NULL
#define DEF_STYLE_BACKGROUND          (char *)NULL
#define DEF_STYLE_DISABLED_COLOR      (char *)NULL
#define DEF_STYLE_FONT                (char *)NULL
#define DEF_STYLE_FOREGROUND          (char *)NULL
#define DEF_STYLE_LINECOLOR           (char *)NULL
#define DEF_STYLE_LINETHICKNESS      "1"
#define DEF_STYLE_NORMAL_COLOR        (char *)NULL
#define DEF_STYLE_PRESERVE            (char *)NULL
#define DEF_STYLE_STRIKETHROUGH       "0"
#define DEF_STYLE_UNDERLINE           "0"
#define DEF_STYLE_WRAPLENGTH          "0"
#define DEF_STYLE_INDENT              "0"
#define DEF_STYLE_TABWIDTH            "0"
#define DEF_STYLE_TABS                (char *)NULL
#define DEF_STYLE_JUSTIFY             ""

#define LAYOUT_PENDING          (1<<0)
#define DONT_DELETE             (1<<1)

#define DEBUG 0

/*

Underline color.
? Underline double line.
? Underline thickness.
? Underline offset.

Composite segments.
Strikethrough.
Use cases: TableView cells. styles?
           TreeView cells.
           Would require rotated text.
           Graph axis titles/labels/legend
           Canvas label.
           
Selections.
styledTextName selection anchor client x y 
styledTextName selection mark client x y 
styledTextName selection clear
styledTextName selection present
styledTextName selection get
Clients save last screen position.
0. Find the clientPtr based upon the tkwin.
1. Get byte index from x,y coordinate.
   Know start of segment. Determine first character (starting byte offset) 
   and last character (last byte offset) selected.
2. Split text items on first/last selected offsets.  No split if starts
   a text item or ends a text item.

Mini TeX parser.
blt::styledtext create ?styledTextName? ?option value ...?
blt::styledtext destroy ?styledTextName ...?
blt::styledtext exists styledTextName
blt::styledtext names ?pattern ...?

StyledText objects are reference counted (by number of clients).  If
deleted by destroy command, all clients are notified of deletion, and the
object is destroyed.  If client releases object, when a object has no more
clients the object is automatically destroyed.  This way text objects can
be treated like strings and automatically get removed when the widget is
destroyed.

Layouts are different per client as they use client text style for base
attributes.

Notify proc tells the client that either the object was destroyed or the
object has changed and that a new layout is required.  Clients are not
required to retain generated layouts.

Layouts are internal to the the client.  Hmmmm.  What about all the munging
of layouts?  Trickier with images.

Font cache
FontKey {
        family
        size
        slant
        weight
}
Internal, overlapping styles.
Cache font and style.

-minitex -title @styledtext
Blt_CreateStyledText(interp, name, string);
Does it create command?  no?  How to delete without command.
Can check cmdToken and then directly call destroy.
internal styledtext names in different table?  don't let names see it.
What about call back?

styledTextName tex insert string option value
  -style style
  -imagemap mapvar
  -fontmap mapvar

\frac{a}{b}             Composite item/segment.
\sub{a}                 Offset adjustment.
\sup{a}                 Offset adjustment.
\textcolor{blue}        
\font{arial 10}         
\theta                  Greeks
\image{imageName}       Image
\int{a}{b}              Composite item/segment
{a^b} {a_b}             Sup/sub offset adjustment
\it     Italic          Allocate font (smart to know if exists).
\bf     Bold            
\sl     Slant
\rm     Roman           Defined roman font 
\font{arial 10 italic}
\color{color}

Newline is a character kept in a single text item.


*/

#define STYLED_TEXT_THREAD_KEY "BLT Styled Text Command Interface"

#define PRESERVE_NONE           (0)
#define PRESERVE_NEWLINES       (1<<0)
#define PRESERVE_PARAGRAPHS     (1<<1)
#define PRESERVE_SPACES         (1<<2)
#define PRESERVE_TABS           (1<<3)
#define PRESERVE_WHITESPACE     (PRESERVE_NEWLINES|PRESERVE_SPACES|\
                                 PRESERVE_TABS|PRESERVE_PARAGRAPHS)
#define PRESERVE_MASK           (PRESERVE_NEWLINES|PRESERVE_SPACES|\
                                 PRESERVE_TABS|PRESERVE_PARAGRAPHS)

/* Attribute flags. */
#define UNDERLINE     (1<<5)
#define STRIKETHROUGH (1<<6)
#define SPECIAL_MASK  (UNDERLINE|STRIKETHROUGH|SPECIAL_NONE)

/*
 * StyledTextCmdInterpData --
 *
 *      Structure containing global data, used on a interpreter by
 *      interpreter basis.
 *
 *      This structure holds the hash table of instances of styledtext
 *      commands associated with a particular interpreter.
 */
typedef struct {
    Blt_HashTable instTable;            /* Tracks styledText objects in
                                         * use. */
    Tcl_Interp *interp;
} StyledTextCmdInterpData;

typedef struct {
    Tk_Image tkImage;
    int refCount;
    const char *name;
    Blt_HashEntry *hashPtr;
    int reqWidth, reqHeight;            /* Overrides the size of the image.
                                         * Image displayed will be
                                         * resampled. */
    float relHeight;                    /* Specifies the size of the image
                                         * relative the height of the
                                         * line. */
    struct StyledTextObject *textPtr;
} StyledTextImage;

/*
 * Style --
 *
 *      Styles are attributes to be applied to a the text in a item or
 *      segment.  How the text is drawn will be determined by the style and
 *      the default text style.  If a style attribute is 0 or NULL, this
 *      indicates to use this attribute from the default text style.
 */
typedef struct {
    const char *name;                   /* Name of this style. */
    Blt_HashEntry *hashPtr;             /* Pointer to this entry in the
                                         * object's style hash table. */
    /* Configurable Attributes */
    XColor *textColor;			/* If non-NULL, color to draw the
                                         * text when the state is normal. */
    XColor *disabledTextColor;          /* If non-NULL, color to draw the
                                         * text when the text is disabled. */
    XColor *activeTextColor;            /* If non-NULL, color to draw the
                                         * text when the text is active. */
    Blt_Bg bg;                          /* If non-NULL, background color of
					 * text. */
    Blt_Font font;                      /* If non-NULL, font to use to draw
					 * text. Otherwise use global font. */
    unsigned int flags;			/* UNDERLINE, STRIKETHROUGH, */
    int offset;                         /* Offset of baseline. A positive
                                         * number indicates to lower the
                                         * baseline.  A negative number
                                         * raises the baseline.*/
    int wrapLength;                     /* Specifies distance to wrap text.
                                         * Wraps at nearest whitespace, if
                                         * possible. */
    Blt_Pad padX, padY;                 /* # pixels padding of around text
                                         * region. */
    int lineThickness;
    int indent;                         /* Specifies distance to indent text. */
    XColor *lineColor;
    Tk_Justify justify;
    int tabWidth;                       /* Width of tab. */
    int *tabs;
} Style;

typedef enum ItemTypes {
    ITEM_TEXT,
    ITEM_IMAGE,
    ITEM_EOL,
    ITEM_TAB
} ItemType;

/* 
 * Item --
 */
typedef struct {
    Blt_ChainLink link;                 /* Link to this item in object's
                                         * list of items.  */
    int type;                           /* Type of item. */
    int numBytes;                       /*  */
} Item;

/*
 * TextItem --
 */
typedef struct {
    Blt_ChainLink link;                 /* Link to this item in object's
                                         * list of items.  */
    int type;                           /* Type of item. Always
                                         * ITEM_TEXT. */
    int numBytes;                       /*  */
    Style *stylePtr;
    char text[1];                       /* Must be last field. */
} TextItem;
    
/*
 * ImageItem --
 */
typedef struct {
    Blt_ChainLink link;                 /* Link to this item in object's
                                         * list of items.  */
    ItemType type;                      /* Type of item. Always
                                         * ITEM_IMAGE. */
    int offset;                         /* Offset of baseline. A positive
                                         * number indicates to lower the
                                         * baseline.  A negative number
                                         * raises the baseline.*/
    Blt_Pad padX, padY;
    int reqWidth, reqHeight;
    StyledTextImage *imagePtr;
} ImageItem;


/*
 * TabItem --
 */
typedef struct {
    Blt_ChainLink link;                 /* Link to this item in object's
                                         * list of items.  */
    int type;                           /* Type of item. Always
                                         * ITEM_TAB. */
    int numBytes;                       /*  */
    Style *stylePtr;
} TabItem;
    

/*
 * StyledTextObject --
 *
 *      Main structure for the styledtext object.  Maintains a list of
 *      clients that are using this structure.  Holds a table of images
 *      used by the object.
 *
 *      The styled text from the user is stored in a linked list of text
 *      items.  Preserved newlines may break text items.
 */
typedef struct StyledTextObject {
    StyledTextCmdInterpData *dataPtr;
    unsigned int flags;
    Tcl_Interp *interp;                 /* Interpreter this command is
                                         * associated with. */
    Tcl_Command cmdToken;               /* Token for TCL command
                                         * representing this styledtext
                                         * object. */
    const char *name;
    Blt_HashEntry *hashPtr;
    Tk_Window tkwin;                    /* Window associated with interp. */
    Display *display;
    Blt_HashTable imageTable;           /* Hash table of images. */
    Blt_HashTable styleTable;           /* Shared table of styles. */
    Blt_HashTable clientTable;          /* Hash table of clients using
                                         * this text object. */
    Blt_Chain clients;                  /* List of clients to notify when
                                         * the styledText object changes.
                                         * When the list of clients hits 0,
                                         * the styledText object is
                                         * destroyed.*/
    Blt_Chain items;                    /* Input to create text segments. */
    Tcl_Obj *styledTextObjPtr;
    Tcl_Obj *textObjPtr;
    Tcl_Obj *delCmdObjPtr;
} StyledTextObject;

typedef enum SegmentTypes {
    SEGMENT_TEXT,
    SEGMENT_IMAGE,
    SEGMENT_EOL,
    SEGMENT_TAB,
} SegmentType;

/* 
 * Segment --
 *
 *      Base type for various segments.  Segments represent the text layout 
 *      and are stored in a list for each client.
 */
typedef struct {
    Blt_ChainLink link;                 /* Link in chain of segments. */
    float x0, y0;                       /* Unrotated baseline of text or
                                         * origin of image.  */
    float x, y;                         /* Rotated baseline of text or
                                         * origin of image.  */
    unsigned short int width, height;   /* Extents of segment. */
    SegmentType type;                   /* Type of segment. */
} Segment;

/* 
 * TextSegment --
 *
 *      Text segment is component of a client layout.
 */
typedef struct {
    Blt_ChainLink link;                 /* Link in chain of segments. */
    float x0, y0;                       /* Baseline of text.  */
    float x, y;                         /* Rotated baseline of text or
                                         * origin of image.  */
    unsigned short int width, height;   /* Extents of segment. */
    SegmentType type;                   /* Type of segment. Always
                                         * SEGMENT_TEXT. */
    /* Text-specific fields */
    unsigned short int numBytes;
    int numChars;
    Style *stylePtr;
    unsigned short int ascent;
    unsigned short int descent;
    char text[1];
} TextSegment;

/* 
 * ImageSegment --
 *
 *      Image segment is component of a client layout.
 */
typedef struct {
    Blt_ChainLink link;                 /* Link in chain of segments. */
    float x0, y0;                         /* Origin (upper-left corner) of
                                           * the image.  */
    float x, y;                         /* Rotated origin of the image. */

    unsigned short int width, height;   /* Extents of text or image. */
    SegmentType type;                   /* Type of segment. Always
                                         * SEGMENT_IMAGE. */
    /* Image-specific fields */
    ImageItem *itemPtr;
    Blt_Picture picture;                /* Blt picture representing the Tk
                                         * image. Possibly rotated or
                                         * scaled.*/
} ImageSegment;

/* 
 * EolSegment --
 *
 *      Newline segment is component of a client layout. It is a place
 *      holder marking the end of line.
 */
typedef struct {
    Blt_ChainLink link;                 /* Link in chain of segments. */
    float x0, y0;                         /* Origin (upper-left corner) of
                                           * the image.  */
    float x, y;                         /* Rotated origin of the image. */
    unsigned short int width, height;   /* Extents of single space. */
    SegmentType type;                   /* Type of segment. Always
                                         * SEGMENT_EOL. */
} EolSegment;

/* 
 * TabSegment --
 *
 *      Tab segment is component of a client layout. It is a place
 *      holder marking tab in the text.
 */
typedef struct {
    Blt_ChainLink link;                 /* Link in chain of segments. */
    float x0, y0;                       /* Baseline of the tab. Not used
                                         * for drawing or layout. */
    float x, y;                         /* Rotated origin of the segment. */
    unsigned short int width, height;   /* Extents of tab. */
    SegmentType type;                   /* Type of segment. Always
                                         * SEGMENT_TAB. */
} TabSegment;


/*
 * StyledTextClient --
 *
 *      Structure representing the token given to a client when a styledtext
 *      object has been requested by Blt_GetStyledTextObject procedure.
 *
 *      It contains client specific information for callbacks to notify
 *      the client of changes to the styledtext object.
 */
typedef struct _Blt_StyledText {
    int flags;
    StyledTextObject *textPtr;          /* Master styledtext object. */
    Blt_HashEntry *hashPtr;             /* Pointer to this entry in the
                                         * styledtext object's client hash
                                         * table. */
    Blt_ChainLink link;                 /* Pointer to this entry in the
                                         * styledtext object's client
                                         * list. */
    Display *display;                   /* Display associated with this
                                         * styledtext object. */
    Blt_StyledTextChangedProc *proc;    /* Procedure to call to notify
                                         * client that the styledtext
                                         * object hash changed. */
    ClientData clientData;              /* Passed to client callbacks when
                                         * the styledtext object
                                         * changes. */
    float width, height;                /* Dimensions of text bounding
                                         * box */
    Blt_Chain segments;                 /* List of parsed/layout segments. */
} StyledTextClient;

typedef struct {
    Blt_StyledTextChangedProc *proc;    /* Procedure to call to notify
                                         * client that the styledtext
                                         * object hash changed. */
    ClientData clientData;              /* Passed to client callbacks when
                                         * the styledtext object
                                         * changes. */
    Display *display;                   /* Display associated with this
                                         * styledtext object. */
} ClientKey;

static Blt_ConfigSpec textSpecs[] = {
    {BLT_CONFIG_OBJ, "-deletecommand", "deleteCommand", "DeleteCommand",
        DEF_DELETE_COMMAND, Blt_Offset(StyledTextObject, delCmdObjPtr),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-styledtext", "styledText", "StyledText", DEF_STYLED_TEXT,
        Blt_Offset(StyledTextObject, styledTextObjPtr),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-text", "text", "Text", DEF_TEXT,
        Blt_Offset(StyledTextObject, textObjPtr), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END}
};

static Blt_ConfigSpec imageSpecs[] = {
    {BLT_CONFIG_PIXELS_NNEG, "-height", (char *)NULL, (char *)NULL,
       (char *)NULL,
        Blt_Offset(ImageItem, reqHeight), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-width", (char *)NULL, (char *)NULL,
     (char *)NULL,
        Blt_Offset(ImageItem, reqWidth), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-padx", (char *)NULL, (char *)NULL,
        (char *)NULL,
        Blt_Offset(ImageItem, padX), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-pady", (char *)NULL, (char *)NULL,
        (char *)NULL,
        Blt_Offset(ImageItem, padY), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-offset", (char *)NULL, (char *)NULL,
        (char *)NULL,
        Blt_Offset(ImageItem, offset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END}
};

static Blt_OptionParseProc ObjToPreserve;
static Blt_OptionPrintProc PreserveToObj;
static Blt_CustomOption preserveOption = {
    ObjToPreserve, PreserveToObj, NULL, (ClientData)0
};

static Blt_OptionFreeProc FreeTabs;
static Blt_OptionParseProc ObjToTabs;
static Blt_OptionPrintProc TabsToObj;
static Blt_CustomOption tabsOption = {
    ObjToTabs, TabsToObj, FreeTabs, (ClientData)0
};

static Blt_OptionParseProc ObjToJustify;
static Blt_OptionPrintProc JustifyToObj;
static Blt_CustomOption justifyOption = {
    ObjToJustify, JustifyToObj, NULL, (ClientData)0
};


static Blt_ConfigSpec styleSpecs[] = {
    {BLT_CONFIG_COLOR, "-activecolor", "activeColor", "ActiveColor",
        DEF_STYLE_ACTIVE_COLOR, Blt_Offset(Style, activeTextColor),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT },
    {BLT_CONFIG_BACKGROUND, "-background", "background", "Background", 
	DEF_STYLE_BACKGROUND, Blt_Offset(Style, bg), 0},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_COLOR, "-color", "color", "Color", DEF_STYLE_NORMAL_COLOR,
        Blt_Offset(Style, textColor),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT },
    {BLT_CONFIG_COLOR, "-disabledcolor", "disabledColor", "DisabledColor",
        DEF_STYLE_DISABLED_COLOR, Blt_Offset(Style, disabledTextColor),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_FONT, "-font", "font", "Font", DEF_STYLE_FONT, 
        Blt_Offset(Style, font),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_SYNONYM, "-foreground", "color"},
    {BLT_CONFIG_PIXELS_NNEG, "-indent", "indent", "Indent",
        DEF_STYLE_INDENT, Blt_Offset(Style, indent),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-justify", "justify", "Justify", DEF_STYLE_JUSTIFY, 
        Blt_Offset(Style, justify),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT, &justifyOption },
    {BLT_CONFIG_COLOR, "-linecolor", "lineColor", "LineColor",
        DEF_STYLE_LINECOLOR, Blt_Offset(Style, lineColor),
        BLT_CONFIG_DONT_SET_DEFAULT | BLT_CONFIG_NULL_OK },
    {BLT_CONFIG_PIXELS_NNEG, "-linethickness", "lineThickness", "LineThickness",
        DEF_STYLE_LINETHICKNESS, Blt_Offset(Style, lineThickness),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-preserve", "preserve", "Preserve",
       DEF_STYLE_PRESERVE, Blt_Offset(Style, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, &preserveOption},
    {BLT_CONFIG_BITMASK, "-strikethrough", "strikeThrough", "StrikeThrough", 
        DEF_STYLE_STRIKETHROUGH, Blt_Offset(Style, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)STRIKETHROUGH},
    {BLT_CONFIG_PIXELS_NNEG, "-tabwidth", "tabWidth", "TabWidth",
        DEF_STYLE_TABWIDTH, Blt_Offset(Style, tabWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tabs", "tabs", "Tabs", DEF_STYLE_TABS,
        Blt_Offset(Style, tabs), BLT_CONFIG_DONT_SET_DEFAULT, &tabsOption},
    {BLT_CONFIG_BITMASK, "-underline", "underline", "Underline", 
        DEF_STYLE_UNDERLINE, Blt_Offset(Style, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)UNDERLINE},
    {BLT_CONFIG_PIXELS_NNEG, "-wraplength", "wrapLength", "WrapLength",
        DEF_STYLE_WRAPLENGTH, Blt_Offset(Style, wrapLength),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END}
};


static Blt_ConfigSpec extentsSpecs[] = {
    {BLT_CONFIG_FLOAT, "-angle", (char *)NULL, (char *)NULL, (char *)NULL,
       Blt_Offset(Blt_TextStyle, angle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_FONT, "-font", (char *)NULL, (char *)NULL, (char *)NULL,
        Blt_Offset(Blt_TextStyle, font), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_NNEG, "-indent", (char *)NULL, (char *)NULL,
        DEF_STYLE_INDENT, Blt_Offset(Blt_TextStyle, indent),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-leader", (char *)NULL, (char *)NULL,
        (char *)NULL, Blt_Offset(Blt_TextStyle, leader),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-maxlength", (char *)NULL, (char *)NULL,
        (char *)NULL, Blt_Offset(Blt_TextStyle, maxLength),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-padx", (char *)NULL, (char *)NULL, (char *)NULL,
        Blt_Offset(Blt_TextStyle, padX), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-pady", (char *)NULL, (char *)NULL, (char *)NULL,
        Blt_Offset(Blt_TextStyle, padY), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMASK, "-strikethrough", (char *)NULL, (char *)NULL,
        (char *)NULL, Blt_Offset(Blt_TextStyle, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)STRIKETHROUGH},
    {BLT_CONFIG_BITMASK, "-underline", (char *)NULL, (char *)NULL, (char *)NULL,
        Blt_Offset(Style, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)UNDERLINE},
    {BLT_CONFIG_PIXELS_NNEG, "-wraplength", (char *)NULL, (char *)NULL,
        (char *)NULL,
        Blt_Offset(Blt_TextStyle, wrapLength), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END}
};

typedef struct _SpecialChar {
    const char *name;
    int uniChar;                        /* Unicode character */
} SpecialChar;

static SpecialChar specialChars[] = {
    {    "0",            	0x2205 },
    {    "Delta",		0x0394 },
    {    "Gamma",		0x0393 },
    {    "Im",           	0x2111 },
    {    "Lambda",		0x039B },
    {    "Leftarrow",           0x21D0 },
    {    "Omega",		0x03A9 },
    {    "Phi",          	0x03A6 },
    {    "Pi",           	0x03A0 },
    {    "Psi",          	0x03A8 },
    {    "Re",           	0x211C },
    {    "Rightarrow",          0x21D2 },
    {    "Sigma",		0x03A3 },
    {    "Theta",		0x0398 },
    {    "Upsilon",		0x03D2 },
    {    "Xi",           	0x039E },
    {    "aleph",		0x2135 },
    {    "alpha",		0x03B1 },
    {    "angle",		0x2220 },
    {    "approx",		0x2248 },
    {    "ast",          	0x2217 },
    {    "beta",         	0x03B2 },
    {    "bullet",		0x2219 },
    {    "cap",          	0x2229 },
    {    "cdot",         	0x22C5 },
    {    "chi",          	0x03C7 },
    {    "circ",         	0x2218 },
    {    "clubsuit",		0x2663 },
    {    "cong",         	0x2245 },
    {    "copyright",           0x00A9 },
    {    "cup",          	0x222A },
    {    "deg",          	0x00B0 },
    {    "delta",		0x03B4 },
    {    "diamondsuit",         0x2666 },
    {    "div",          	0x00F7 },
    {    "downarrow",           0x2193 },
    {    "epsilon",		0x03B5 },
    {    "equiv",		0x2261 },
    {    "eta",          	0x03B7 },
    {    "exists",		0x2203 },
    {    "forall",		0x2200 },
    {    "gamma",		0x03B3 },
    {    "geq",          	0x2265 },
    {    "heartsuit",           0x2665 },
    {    "in",           	0x2208 },
    {    "infty",		0x221E },
    {    "int",          	0x222B },
    {    "iota",         	0x03B9 },
    {    "kappa",		0x03BA },
    {    "lambda",		0x03BB },
    {    "langle",		0x27E8 },
    {    "lceil",		0x2308 },
    {    "ldots",		0x2026 },
    {    "leftarrow",           0x2190 },
    {    "leftrightarrow",	0x2194 },
    {    "leq",          	0x2264 },
    {    "lfloor",		0x230A },
    {    "mid",          	0x2223 },
    {    "mu",           	0x03BC },
    {    "nabla",		0x2207 },
    {    "neg",          	0x00AC },
    {    "neq",          	0x2260 },
    {    "ni",           	0x220B },
    {    "nu",           	0x03BD },
    {    "o",            	0x03BF },
    {    "omega",		0x03C9 },
    {    "oplus",		0x2295 },
    {    "oslash",		0x2298 },
    {    "otimes",		0x2297 },
    {    "partial",		0x2202 },
    {    "perp",         	0x22A5 },
    {    "phi",          	0x03C6 },
    {    "pi",           	0x03C0 },
    {    "pm",           	0x00B1 },
    {    "prime",		0x2032 },
    {    "propto",		0x221D },
    {    "psi",          	0x03C8 },
    {    "rangle",		0x27E9 },
    {    "rceil",		0x2309 },
    {    "rfloor",		0x230B },
    {    "rho",          	0x03C1 },
    {    "rightarrow",          0x2192 },
    {    "sigma",		0x03C3 },
    {    "sim",          	0x223C },
    {    "spadesuit",           0x2660 },
    {    "subset",		0x2282 },
    {    "subseteq",		0x2286 },
    {    "supset",		0x2283 },
    {    "supseteq",		0x2287 },
    {    "surd",         	0x221A },
    {    "tau",          	0x03C4 },
    {    "theta",		0x03B8 },
    {    "times",		0x00D7 },
    {    "uparrow",		0x2191 },
    {    "upsilon",		0x03C5 },
    {    "varpi",		0x03D6 },
    {    "varsigma",		0x03C2 },
    {    "vartheta",		0x03D1 },
    {    "vee",          	0x2228 },
    {    "wedge",		0x2227 },
    {    "wp",           	0x2118 },
    {    "xi",           	0x03BE },
    {    "zeta",         	0x03B6 },
};

static int numSpecialChars = sizeof(specialChars) / sizeof(SpecialChar);

static void DestroyStyledTextClient(StyledTextClient *clientPtr);
static void DestroyStyledTextObject(StyledTextObject *textPtr);

/*
 *---------------------------------------------------------------------------
 *
 * ObjToPreserve --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPreserve(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                 Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int *flagsPtr = (int *)(widgRec + offset);
    int mask;
    int i, objc;
    Tcl_Obj **objv;
    
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    mask = 0;
    for (i = 0; i < objc; i++) {
        const char *string;
        char c;

        string = Tcl_GetString(objv[i]);
        c = string[0];

        if ((c == 's') && (strcmp(string, "spaces") == 0)) {
            mask |= PRESERVE_SPACES;
        } else if ((c == 't') && (strcmp(string, "tabs") == 0)) {
            mask |= PRESERVE_TABS;
        } else if ((c == 'w') && (strcmp(string, "whitespace") == 0)) {
            mask |= PRESERVE_WHITESPACE;
        } else if ((c == 'n') && (strcmp(string, "newlines") == 0)) {
            mask |= PRESERVE_NEWLINES;
        } else if ((c == 'p') && (strcmp(string, "paragraphs") == 0)) {
            mask |= PRESERVE_PARAGRAPHS;
        } else if ((c == 'n') && (strcmp(string, "none") == 0)) {
            mask = 0;
        } else {
            Tcl_AppendResult(interp, "bad value \"", string,
                "\": should be spaces, newlines, tabs, whitespace or none",
                             (char *)NULL);
            return TCL_ERROR;
        }
    }
    *flagsPtr &= ~PRESERVE_MASK;
    *flagsPtr |= mask;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PreserveToObj --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PreserveToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
              char *widgRec, int offset, int flags)
{
    Tcl_Obj *objPtr, *listObjPtr;
    int whtspcFlags = *(int *)(widgRec + offset);
    
    if ((whtspcFlags & PRESERVE_MASK) == PRESERVE_NONE) {
        return Tcl_NewStringObj("", -1);
    }
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    if (whtspcFlags & PRESERVE_SPACES) {
        objPtr = Tcl_NewStringObj("spaces", 6);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    }
    if (whtspcFlags & PRESERVE_TABS) {
        objPtr = Tcl_NewStringObj("tabs", 4);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    }
    if (whtspcFlags & PRESERVE_NEWLINES) {
        objPtr = Tcl_NewStringObj("newlines", 8);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    }
    if (whtspcFlags & PRESERVE_PARAGRAPHS) {
        objPtr = Tcl_NewStringObj("paragraphs", 10);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    }
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTabs --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
FreeTabs(ClientData clientData, Display *display, char *widgRec, int offset)
{
    int **tabsPtr = (int **)(widgRec + offset);

    if (*tabsPtr != NULL) {
        Blt_Free(*tabsPtr);
        *tabsPtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToTabs --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToTabs(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                 Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int **tabsPtr = (int **)(widgRec + offset);
    int *tabs;
    int objc;
    Tcl_Obj **objv;
    int i, last;
    
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    if (objc == 0) {
        if (*tabsPtr != NULL) {
            Blt_Free(*tabsPtr);
            *tabsPtr = NULL;
        }
        return TCL_OK;
    }
    last = 0;
    tabs = Blt_AssertMalloc((objc + 1) * sizeof(int));
    for (i = 0; i < objc; i++) {
        int numPixels;

        if (Blt_GetIntegerPixelsFromObj(interp, tkwin, objv[i], PIXELS_NNEG,
                                        &numPixels) != TCL_OK) {
            Blt_Free(tabs);
            return TCL_ERROR;
        }
        if (numPixels <= last) {
            Tcl_AppendResult(interp, "invalid tabs value \"",
                Tcl_GetString(objPtr), "\": stop must be increasing",
                (char *)NULL);
            Blt_Free(tabs);
            return TCL_ERROR;
        }
        tabs[i] = last = numPixels;
    }
    tabs[i] = -1;
    if (*tabsPtr != NULL) {
        Blt_Free(*tabsPtr);
    }
    *tabsPtr = tabs;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TabsToObj --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
TabsToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          char *widgRec, int offset, int flags)
{
    int *tabs = *(int **)(widgRec + offset);
    Tcl_Obj *listObjPtr;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    if (tabs != NULL) {
        int *p;

        for (p = tabs; *p > 0; p++) {
            Tcl_Obj *objPtr;
            
            objPtr = Tcl_NewIntObj(*p);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
    }
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToJustify --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToJustify(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
              Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int *justifyPtr = (int *)(widgRec + offset);
    int length;
    Tk_Justify justify;
    
    Tcl_GetStringFromObj(objPtr, &length);
    if (length == 0) {
        *justifyPtr = -1;
        return TCL_OK;
    }
    if (Tk_GetJustifyFromObj(interp, objPtr, &justify) != TCL_OK) {
        return TCL_ERROR;
    }
    *justifyPtr = (int)justify;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PreserveToObj --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
JustifyToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
              char *widgRec, int offset, int flags)
{
    int justify = *(int *)(widgRec + offset);
    const char *string;
    
    if (justify < 0) {
        string = "";
    } else {
        string = Tk_NameOfJustify(justify);
    }
    return Tcl_NewStringObj(string, -1);
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextInterpDeleteProc --
 *
 *      This is called when the interpreter registering the "datatable"
 *      command is deleted.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Removes the hash table managing all table names.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
StyledTextInterpDeleteProc(ClientData clientData, Tcl_Interp *interp)
{
    StyledTextCmdInterpData *dataPtr = clientData;

    Blt_Free(dataPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * GetStyledTextCmdInterpData --
 *
 *---------------------------------------------------------------------------
 */
static StyledTextCmdInterpData *
GetStyledTextCmdInterpData(Tcl_Interp *interp)
{
    StyledTextCmdInterpData *dataPtr;
    Tcl_InterpDeleteProc *proc;

    dataPtr = (StyledTextCmdInterpData *)
        Tcl_GetAssocData(interp, STYLED_TEXT_THREAD_KEY, &proc);
    if (dataPtr == NULL) {
        dataPtr = Blt_AssertMalloc(sizeof(StyledTextCmdInterpData));
        dataPtr->interp = interp;
        Tcl_SetAssocData(interp, STYLED_TEXT_THREAD_KEY,
                StyledTextInterpDeleteProc, dataPtr);
        Blt_InitHashTable(&dataPtr->instTable, BLT_STRING_KEYS);
    }
    return dataPtr;
}


/*
 *---------------------------------------------------------------------------
 *
 * NotifyClients --
 *
 *      Notify each client that the styledtext object has changed or is
 *      being destroyed.
 *
 *---------------------------------------------------------------------------
 */
static void
NotifyClients(StyledTextObject *textPtr, unsigned int flags)
{
    Blt_ChainLink link, next;
    
    for (link = Blt_Chain_FirstLink(textPtr->clients); link != NULL;
         link = next) {
        StyledTextClient *clientPtr;

        next = Blt_Chain_NextLink(link);
        /* Notify each client that the styledtext object has changed. The
         * client should schedule itself for redrawing.  */
        clientPtr = Blt_Chain_GetValue(link);
        clientPtr->flags |= LAYOUT_PENDING;
        if (clientPtr->proc != NULL) {
            (*clientPtr->proc)(clientPtr->clientData, flags);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DestroyStyle --
 *
 *      Frees the memory associated with the style.
 *      being destroyed.
 *
 *---------------------------------------------------------------------------
 */
static void
DestroyStyle(StyledTextObject *textPtr, Style *stylePtr)
{
    Blt_FreeOptions(styleSpecs, (char *)stylePtr, textPtr->display, 0);
    if (stylePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&textPtr->styleTable, stylePtr->hashPtr);
    }
    Blt_Free(stylePtr);
}

static void
DestroyStyledTextImage(StyledTextObject *textPtr, StyledTextImage *imagePtr)
{
    if (imagePtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&textPtr->imageTable, imagePtr->hashPtr);
    }
    if (imagePtr->tkImage != NULL) {
        Tk_FreeImage(imagePtr->tkImage);
    }
    Blt_Free(imagePtr);
}

static void
DestroyStyledTextObject(StyledTextObject *textPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;
    Blt_ChainLink link, next;
    StyledTextCmdInterpData *dataPtr;
    
    if (textPtr->delCmdObjPtr != NULL) {
        int result;
        Tcl_Interp *interp;
        
        interp = textPtr->dataPtr->interp;
        result = Tcl_EvalObjEx(interp, textPtr->delCmdObjPtr, TCL_EVAL_GLOBAL);
        if (result != TCL_OK) {
            Tcl_BackgroundError(interp);
        }
    }
    NotifyClients(textPtr, BLT_STYLED_TEXT_DESTROYED);
    Blt_FreeOptions(textSpecs, (char *)textPtr, textPtr->display, 0);
    for (link = Blt_Chain_FirstLink(textPtr->clients); link != NULL;
         link = next) {
        StyledTextClient *clientPtr;

        next = Blt_Chain_NextLink(link);
        clientPtr = Blt_Chain_GetValue(link);
        DestroyStyledTextClient(clientPtr);
    }
    Blt_DeleteHashTable(&textPtr->clientTable);

    Blt_Chain_Destroy(textPtr->clients);

    for (hPtr = Blt_FirstHashEntry(&textPtr->styleTable, &iter);
         hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
        Style *stylePtr;

        stylePtr = Blt_GetHashValue(hPtr);
        stylePtr->hashPtr = NULL;
        DestroyStyle(textPtr, stylePtr);
    }
    Blt_DeleteHashTable(&textPtr->styleTable);

    for (hPtr = Blt_FirstHashEntry(&textPtr->imageTable, &iter);
         hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
        StyledTextImage *imagePtr;

        imagePtr = Blt_GetHashValue(hPtr);
        imagePtr->hashPtr = NULL;
        DestroyStyledTextImage(textPtr, imagePtr);
    }
    Blt_DeleteHashTable(&textPtr->imageTable);

    dataPtr = textPtr->dataPtr;
    if (textPtr->cmdToken != NULL) {
        Tcl_DeleteCommandFromToken(dataPtr->interp, textPtr->cmdToken);
    }
    if (textPtr->hashPtr != NULL) {
        dataPtr = textPtr->dataPtr;
        Blt_DeleteHashEntry(&dataPtr->instTable, textPtr->hashPtr);
    }
    Blt_Free(textPtr);
}

static void
DestroyStyledTextClient(StyledTextClient *clientPtr)
{
    StyledTextObject *textPtr;
    
    textPtr = clientPtr->textPtr;
    if (clientPtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&textPtr->clientTable, clientPtr->hashPtr);
    }
    if (clientPtr->link != NULL) {
        Blt_Chain_DeleteLink(textPtr->clients, clientPtr->link);
    }
    if (((textPtr->flags & DONT_DELETE) == 0) &&
        (Blt_Chain_GetLength(textPtr->clients) == 0)) {
        if (textPtr->cmdToken != NULL) {
            Tcl_DeleteCommandFromToken(textPtr->dataPtr->interp,
                                       textPtr->cmdToken);
        }
    }
    Blt_Free(clientPtr);
}

    
static int
StyledTextObjectExists(Tcl_Interp *interp, const char *name)
{
    Blt_HashEntry *hPtr;
    Blt_ObjectName objName;
    StyledTextCmdInterpData *dataPtr;
    Tcl_DString ds;
    const char *qualName;

    dataPtr = GetStyledTextCmdInterpData(interp);
    /* Put apart the table name and put is back together in a standard
     * format. */
    if (!Blt_ParseObjectName(interp, name, &objName, 0)) {
        return FALSE;                   /* No such parent namespace. */
    }
    /* Rebuild the fully qualified name. */
    qualName = Blt_MakeQualifiedName(&objName, &ds);
    hPtr = Blt_FindHashEntry(&dataPtr->instTable, qualName);
    Tcl_DStringFree(&ds);
    if (hPtr == NULL) {
        return FALSE;
    }
    return TRUE;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetStyledTextObject --
 *
 *      Returns the styledtext object associated with the name given.
 *      The name of the styledtext object is first reformatted into a 
 *      fully qualified form.
 *
 *      The styledtext objects are stored in an interpreter-specific hash
 *      table. This table is used to look up the object.
 *
 *---------------------------------------------------------------------------
 */
static int
GetStyledTextObject(Tcl_Interp *interp, Tcl_Obj *objPtr,
                    StyledTextObject **textPtrPtr)
{
    Blt_HashEntry *hPtr;
    Blt_ObjectName objName;
    StyledTextCmdInterpData *dataPtr;
    Tcl_DString ds;
    const char *qualName, *name;

    dataPtr = GetStyledTextCmdInterpData(interp);
    /* Put apart the table name and put is back together in a standard
     * format. */
    name = Tcl_GetString(objPtr);
    if (!Blt_ParseObjectName(interp, name, &objName, 0)) {
        return TCL_ERROR;            /* No such parent namespace. */
    }
    /* Rebuild the fully qualified name. */
    qualName = Blt_MakeQualifiedName(&objName, &ds);
    hPtr = Blt_FindHashEntry(&dataPtr->instTable, qualName);
    Tcl_DStringFree(&ds);
    if (hPtr == NULL) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "can't find a styledtext object \"",
                             Tcl_GetString(objPtr), "\"", (char *)NULL);
        }
        return TCL_ERROR;
    }
    *textPtrPtr = Blt_GetHashValue(hPtr);
    return TCL_OK;
}

static int
GetStyle(Tcl_Interp *interp, StyledTextObject *textPtr, Tcl_Obj *objPtr,
         Style **stylePtrPtr)
{
    Blt_HashEntry *hPtr;
    const char *styleName;

    styleName = Tcl_GetString(objPtr);
    hPtr = Blt_FindHashEntry(&textPtr->styleTable, styleName);
    if (hPtr != NULL) {
        *stylePtrPtr = Blt_GetHashValue(hPtr);
        return TCL_OK;
    }
    if (interp != NULL) {
        Tcl_AppendResult(interp, "can't find a style \"", styleName, "\"", 
                     (char *)NULL);
    }
    return TCL_ERROR;
}

static void
FreeImage(StyledTextObject *textPtr, StyledTextImage *imagePtr)
{
    imagePtr->refCount--;
    if (imagePtr->refCount <= 0) {
        DestroyStyledTextImage(textPtr, imagePtr);
    }
}

static void
FreeImageItem(StyledTextObject *textPtr, ImageItem *itemPtr)
{
    if (itemPtr->imagePtr != NULL) {
        FreeImage(textPtr, itemPtr->imagePtr);
    }
    if (itemPtr->link != NULL) {
        Blt_Chain_DeleteLink(textPtr->items, itemPtr->link);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageChangedProc
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
ImageChangedProc(ClientData clientData, int x, int y, int width, int height,
                 int imageWidth, int imageHeight)
{
    StyledTextImage *imagePtr = clientData;
    StyledTextObject *textPtr;

    textPtr = imagePtr->textPtr;
    if (Blt_Image_IsDeleted(imagePtr->tkImage)) {
        Blt_ChainLink link;

        imagePtr->tkImage = NULL;
        for (link = Blt_Chain_FirstLink(textPtr->items); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            ImageItem *itemPtr;

            itemPtr = Blt_Chain_GetValue(link);
            if ((itemPtr->type == ITEM_IMAGE) &&
                (itemPtr->imagePtr == imagePtr)) {
                FreeImageItem(textPtr, itemPtr);
            }
        }
    }
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
}

static int
GetStyledTextImage(Tcl_Interp *interp, StyledTextObject *textPtr,
                   Tcl_Obj *objPtr, StyledTextImage **imagePtrPtr)
{
    StyledTextImage *imagePtr;
    Blt_HashEntry *hPtr;
    int isNew;
    const char *styleName;
    
    styleName = Tcl_GetString(objPtr);
    hPtr = Blt_CreateHashEntry(&textPtr->imageTable, styleName, &isNew);
    if (isNew) {
        int width, height;
        Tk_Image tkImage;
        
        imagePtr = Blt_AssertCalloc(1, sizeof(StyledTextImage));
        imagePtr->refCount = 1;
        imagePtr->name = Blt_GetHashKey(&textPtr->imageTable, hPtr);
        imagePtr->hashPtr = hPtr;
        imagePtr->textPtr = textPtr;
        tkImage = Tk_GetImage(interp, textPtr->tkwin, styleName,
                              ImageChangedProc, imagePtr);
        if (tkImage == NULL) {
            DestroyStyledTextImage(textPtr, imagePtr);
        }
        Tk_SizeOfImage(tkImage, &width, &height);
        imagePtr->tkImage = tkImage;
        imagePtr->reqHeight = height;
        imagePtr->reqWidth = width;
        Blt_SetHashValue(hPtr, imagePtr);
    } else {
        imagePtr = Blt_GetHashValue(hPtr);
    } 
    *imagePtrPtr = imagePtr;
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * FreeStyle --
 *
 *---------------------------------------------------------------------------
 */
static void
FreeStyle(StyledTextObject *textPtr, Style *stylePtr)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(textPtr->items); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        TextItem *itemPtr;
        
        itemPtr = Blt_Chain_GetValue(link);
        if ((itemPtr->type == ITEM_TEXT) &&
            (itemPtr->stylePtr == stylePtr)) {
            itemPtr->stylePtr = NULL;
        }
    }
    DestroyStyle(textPtr, stylePtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * NewStyle --
 *
 *      Creates a new style structure.  A style contains information about how
 *	to draw a text item.  These attributes are combined to form the GC
 *      to draw the text.
 *
 * Results:
 *      Returns a pointer to the new style structure.
 *
 *---------------------------------------------------------------------------
 */
static Style *
NewStyle(Tcl_Interp *interp, StyledTextObject *textPtr, const char *styleName)
{
    Style *stylePtr;
    Blt_HashEntry *hPtr;
    int isNew;

    hPtr = Blt_CreateHashEntry(&textPtr->styleTable, styleName, &isNew);
    if (!isNew) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "a style \"", styleName, 
                "\" already exists in \"", Tk_PathName(textPtr->name), "\"",
                (char *)NULL);
        }
        return NULL;
    }
    stylePtr = Blt_AssertCalloc(1, sizeof(Style));
    stylePtr->flags = PRESERVE_WHITESPACE;
    stylePtr->name = Blt_GetHashKey(&textPtr->styleTable, hPtr);
    Blt_SetHashValue(hPtr, stylePtr);
    stylePtr->hashPtr = hPtr;
    stylePtr->justify = -1;
    return stylePtr;
}

static int
ConfigureStyle(StyledTextObject *textPtr, Style *stylePtr)
{
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
    return TCL_OK;
}

static int
GetSpecialUnicharFromObj(Tcl_Interp *interp, Tcl_Obj *objPtr,
                         int *unicharPtr)
{
    int low, high;
    const char *specName;

    specName = Tcl_GetString(objPtr);
    low = 0;
    high = numSpecialChars - 1;
    while (low <= high) {
        int comp;
        int median;
        
        median = (low + high) >> 1;
        comp = strcmp(specName, specialChars[median].name);
        if (comp == 0) {
            *unicharPtr = specialChars[median].uniChar;
            return TCL_OK;
        }
        if (comp < 0) {
            high = median - 1;
        } else if (comp > 0) {
            low = median + 1;
        }
    }
    Tcl_AppendResult(interp, "can't find a special character \"",
                     specName, "\"", (char *)NULL);
    return TCL_ERROR;                       /* Can't find number. */
}


static void
AppendItem(StyledTextObject *textPtr, Item *itemPtr)
{
    Blt_ChainLink after;
    
    after = Blt_Chain_LastLink(textPtr->items);
    Blt_Chain_LinkAfter(textPtr->items, itemPtr->link, after);
}

static int
CanCompress(unsigned int flags, int c)
{
    if ((c == ' ') && ((flags & PRESERVE_SPACES) == 0)) {
        return 1;
    }
    if ((c == '\t') && ((flags & PRESERVE_TABS) == 0)) {
        return 1;
    }
    if ((c == '\n') &&
        ((flags & (PRESERVE_PARAGRAPHS|PRESERVE_NEWLINES)) == 0)) {
        return 1;
    }
    return 0;
}

static int
ProcessCharacters(char *dest, int flags, const char *src, int length)
{
    const char *sp, *endPtr;
    char *dp;
    int numBytes;
    
    endPtr = src + length;
    dp = dest;

    /* Process string. */
    for (sp = src; sp < endPtr; /*empty*/) {
        int numBytes;
        Tcl_UniChar c;
        int count;

        numBytes = Tcl_UtfToUniChar(sp, &c);
        if ((c == ' ') && ((flags & PRESERVE_SPACES) == 0)) {
            /* Compress multiple whitespace into a single space. */
            *dp++ = ' ';
            do {
                sp += numBytes;
                numBytes = Tcl_UtfToUniChar(sp, &c);
            } while ((sp < endPtr) && (CanCompress(flags, c)));
        } else if ((c == '\t')  && ((flags & PRESERVE_TABS) == 0)) {
            /* Compress multiple tabs into a single space. */
            if (dp != dest) {
                *dp++ = ' ';
            }
            do {
                sp += numBytes;
                numBytes = Tcl_UtfToUniChar(sp, &c);
            } while ((sp < endPtr) && (CanCompress(flags, c)));
        } else if ((c == '\n')  && ((flags & PRESERVE_NEWLINES) == 0)) {
            /* Compress multiple newlines into a two newlines. */
            /* Convert single newline into a single space. */
            count = 0;
            do {
                sp += numBytes;
                numBytes = Tcl_UtfToUniChar(sp, &c);
                count++;
            } while ((c == '\n') && (sp < endPtr));
            if (count == 1) {
                *dp++ = ' ';
            } else {
                if (flags & PRESERVE_PARAGRAPHS) {
                    *dp++ = '\n';
                }
                *dp++ = '\n';
            }                    
        } else {
            strncpy(dp, sp, numBytes);
            dp += numBytes;
            sp += numBytes;
        }
    }
    numBytes = dp - dest;
    return numBytes;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTextItem --
 *
 *      Allocates a text item for the given string.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeTextItem(StyledTextObject *textPtr, TextItem *itemPtr)
{
    if (itemPtr->link != NULL) {
        Blt_Chain_DeleteLink(textPtr->items, itemPtr->link);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NewTextItem --
 *
 *      Allocates a text item for the given string. Pre-processes the
 *      text string to preserve newlines and/or whitespace.  This is the
 *      default.  Newlines will 
 *
 *---------------------------------------------------------------------------
 */
static Item *
NewTextItem(StyledTextObject *textPtr, const char *string, int numBytes,
            Style *stylePtr)
{
    TextItem *itemPtr;
    Blt_ChainLink link;
    
    link = Blt_Chain_AllocLink(sizeof(TextItem) + numBytes + 1);
    itemPtr = Blt_Chain_GetValue(link);
    memset(itemPtr, 0, sizeof(TextItem));
    itemPtr->type = ITEM_TEXT;
    strncpy(itemPtr->text, string, numBytes);
    itemPtr->numBytes = numBytes;
    itemPtr->stylePtr = stylePtr;
    itemPtr->link = link;
    AppendItem(textPtr, (Item *)itemPtr);
    return (Item *)itemPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeEolItem --
 *
 *      Frees an end-of-lne item.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeEolItem(StyledTextObject *textPtr, Item *itemPtr)
{
    if (itemPtr->link != NULL) {
        Blt_Chain_DeleteLink(textPtr->items, itemPtr->link);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NewEolItem --
 *
 *      Allocates an end-of-lne item.
 *
 *---------------------------------------------------------------------------
 */
static Item *
NewEolItem(StyledTextObject *textPtr)
{
    Item *itemPtr;
    Blt_ChainLink link;
    
    link = Blt_Chain_AllocLink(sizeof(Item));
    itemPtr = Blt_Chain_GetValue(link);
    memset(itemPtr, 0, sizeof(Item));
    itemPtr->type = ITEM_EOL;
    itemPtr->link = link;
    itemPtr->numBytes = 1;
    AppendItem(textPtr, itemPtr);
    return (Item *)itemPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTabItem --
 *
 *      Frees an end-of-lne item.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeTabItem(StyledTextObject *textPtr, Item *itemPtr)
{
    if (itemPtr->link != NULL) {
        Blt_Chain_DeleteLink(textPtr->items, itemPtr->link);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * NewTabItem --
 *
 *      Allocates a tab item.
 *
 *---------------------------------------------------------------------------
 */
static Item *
NewTabItem(StyledTextObject *textPtr, Style *stylePtr)
{
    TabItem *itemPtr;
    Blt_ChainLink link;
    
    link = Blt_Chain_AllocLink(sizeof(TabItem));
    itemPtr = Blt_Chain_GetValue(link);
    memset(itemPtr, 0, sizeof(TabItem));
    itemPtr->type = ITEM_TAB;
    itemPtr->stylePtr = stylePtr;
    itemPtr->link = link;
    itemPtr->numBytes = 1;
    AppendItem(textPtr, (Item *)itemPtr);
    return (Item *)itemPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * AppendText --
 *
 *      Appends a text item to the styledtext object.
 *
 *---------------------------------------------------------------------------
 */
static int
AppendText(StyledTextObject *textPtr, const char *string, int length,
           Style *stylePtr)
{
    int count;
    const char *sp, *endPtr, *start;
    char *buffer;
    unsigned int flags;
    
    count = 0;
    buffer = Blt_AssertMalloc(length + 1);

    flags = (stylePtr == NULL) ? 0 : stylePtr->flags;
    /* Step 1: Preprocess the string, possibly compressing whitespace. */
    length = ProcessCharacters(buffer, flags, string, length);
    /* Step 2: Process string. Build text, tab, and eol items. */
    endPtr = buffer + length;
    start = buffer;
    /* Process string. */
    for (sp = buffer; sp < endPtr; /*empty*/) {
        int numBytes;
        Tcl_UniChar c;

        numBytes = Tcl_UtfToUniChar(sp, &c);
        if ((c < 256) && (c == '\n')) {
            if (count > 0) {
                /* There characters before the newline. Make a text item
                 * for charcters up the that point. */
                NewTextItem(textPtr, start, count, stylePtr);
            }
            /* Add the end-of-line item. */
            NewEolItem(textPtr);
            sp += numBytes;
            start = sp;
            count = 0;
            continue;
        }
        if ((c < 256) && (c == '\t')) {
            if (count > 0) {
                /* There a characters before the tab. Make a text item
                 * for charcters up the that point. */
                NewTextItem(textPtr, start, count, stylePtr);
            }
            /* Add the tab item. */
            NewTabItem(textPtr, stylePtr);
            sp += numBytes;
            start = sp;
            count = 0;
            continue;
        }
        count += numBytes;
        sp += numBytes;
    }
    if (count > 0) {
        /* There are remaining charcters. */
        NewTextItem(textPtr, start, count, stylePtr);
    }
    Blt_Free(buffer);
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * NewImageItem --
 *
 *      Allocates an image item for the given image.
 *
 *---------------------------------------------------------------------------
 */
static ImageItem *
NewImageItem(StyledTextObject *textPtr, StyledTextImage *imagePtr)
{
    ImageItem *itemPtr;
    Blt_ChainLink link;
    
    link = Blt_Chain_AllocLink(sizeof(ImageItem));
    itemPtr = Blt_Chain_GetValue(link);
    memset(itemPtr, 0, sizeof(ImageItem));
    itemPtr->type = ITEM_IMAGE;
    itemPtr->imagePtr = imagePtr;
    itemPtr->link = link;
    AppendItem(textPtr, (Item *)itemPtr);
    return itemPtr;
}

static int
AppendImage(StyledTextObject *textPtr, StyledTextImage *imagePtr, int objc,
            Tcl_Obj *const *objv)
{
    ImageItem *itemPtr;
    
    itemPtr = NewImageItem(textPtr, imagePtr);
    if (Blt_ConfigureWidgetFromObj(textPtr->dataPtr->interp, textPtr->tkwin,
                imageSpecs,
        objc, objv, (char *)itemPtr, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        FreeImageItem(textPtr, itemPtr);
        return TCL_ERROR;
    }
    return TCL_OK;
}

static void
FreeItems(StyledTextObject *textPtr)
{
    Blt_ChainLink link, next;
    
    for (link = Blt_Chain_FirstLink(textPtr->items); link != NULL;
         link = next) {
        Item *itemPtr;
        
        next = Blt_Chain_NextLink(link);
        itemPtr = Blt_Chain_GetValue(link);
        switch (itemPtr->type) {
        case ITEM_EOL:
            FreeEolItem(textPtr, itemPtr);
            break;
        case ITEM_TEXT:
            FreeTextItem(textPtr, (TextItem *)itemPtr);
            break;
        case ITEM_IMAGE:
            FreeImageItem(textPtr, (ImageItem *)itemPtr);
            break;
        case ITEM_TAB:
            FreeTabItem(textPtr, itemPtr);
            break;
        }
    }
}



/* StyledText operations. */

/*
 *---------------------------------------------------------------------------
 *
 * AppendOp --
 *
 *      Inserts text into the styledtext object.
 *
 *      styledTextName append chars ?style chars style...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
AppendOp(ClientData clientData, Tcl_Interp *interp, int objc, 
         Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    int i;

    for (i = 2; i < objc; i += 2) {
        Style *stylePtr;
        const char *string;
        int numBytes;
        
        string = Tcl_GetStringFromObj(objv[i], &numBytes);
        stylePtr = NULL;
        if ((i + 1) < objc) {
            int length;

            Tcl_GetStringFromObj(objv[i+1], &length);
            if (length > 0) {
                if (GetStyle(interp, textPtr, objv[i+1], &stylePtr) != TCL_OK) {
                    return TCL_ERROR;
                }
            }
        }
        if (AppendText(textPtr, string, numBytes, stylePtr) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CgetOp --
 *
 *      styledTextName cget option
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
CgetOp(ClientData clientData, Tcl_Interp *interp, int objc, 
        Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 

    return Blt_ConfigureValueFromObj(interp, textPtr->tkwin, textSpecs,
        (char *)textPtr, objv[2], 0);
}


/*
 *---------------------------------------------------------------------------
 *
 * CharAppendOp --
 *
 *      Appends one or more special characters into the text.
 *
 *      styledTextName char append ?char style ...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
CharAppendOp(ClientData clientData, Tcl_Interp *interp, int objc, 
       Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    int i;

    for (i = 3; i < objc; i += 2) {
        Style *stylePtr;
        int uniChar;
        int numBytes;
        char buf[TCL_UTF_MAX];
        
        if (GetSpecialUnicharFromObj(interp, objv[i], &uniChar) != TCL_OK) {
            return TCL_ERROR;
        }
        stylePtr = NULL;
        if ((i + 1) < objc) {
            int length;

            Tcl_GetStringFromObj(objv[i+1], &length);
            if (length > 0) {
                if (GetStyle(interp, textPtr, objv[i+1], &stylePtr) != TCL_OK) {
                    return TCL_ERROR;
                }
            }
        }
        numBytes = Tcl_UniCharToUtf(uniChar, buf);
        if (AppendText(textPtr, buf, numBytes, stylePtr) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CharNamesOp --
 *
 *      Returns the names of all the special character available.
 *
 *      styledTextName char names ?pattern ...?
 *
 *---------------------------------------------------------------------------
 */
static int
CharNamesOp(ClientData clientData, Tcl_Interp *interp, int objc, 
             Tcl_Obj *const *objv)
{
    Tcl_Obj *listObjPtr;
    int i;
    
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    for (i = 0; i < numSpecialChars; i++) {
	int found;

	found = FALSE;
	if (objc == 3) {
	    found = TRUE;
	} else {
	    int j;

	    for (j = 3; j < objc; j++) {
		const char *pattern;

		pattern = Tcl_GetString(objv[j]);
		if (Tcl_StringMatch(specialChars[i].name, pattern)) {
		    found = TRUE;
		    break;
		}
	    }
	}
	if (found) {
            Tcl_Obj *objPtr;

	    objPtr = Tcl_NewStringObj(specialChars[i].name, -1);
	    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
	}
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CharOp --
 *
 *      This procedure handles char operations.
 *
 * Results:
 *      A standard TCL result.
 *
 *	styledTextName char op ...
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec charOps[] =
{
    {"append",    1, CharAppendOp, 3, 0, "?char style...?",},
    {"names",     1, CharNamesOp,  3, 0, "?pattern ...?",},
};

static int numCharOps = sizeof(charOps) / sizeof(Blt_OpSpec);

static int
CharOp(ClientData clientData, Tcl_Interp *interp, int objc,
        Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numCharOps, charOps, BLT_OP_ARG2, 
           objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc)(clientData, interp, objc, objv);
}

/*
 *---------------------------------------------------------------------------
 *
 * ClearOp --
 *
 *      Deletes all the text in the styledtext object.
 *
 *      styledTextName clear
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ClearOp(ClientData clientData, Tcl_Interp *interp, int objc, 
             Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 

    FreeItems(textPtr);
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureOp --
 *
 *      Configure a styledtext object.
 *
 *      styledTextName configure ?option value...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc, 
            Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    int result;
    
    if (objc == 2) {
        return Blt_ConfigureInfoFromObj(interp, textPtr->tkwin, textSpecs, 
                (char *)textPtr, (Tcl_Obj *)NULL, BLT_CONFIG_OBJV_ONLY);
    } else if (objc == 3) {
        return Blt_ConfigureInfoFromObj(interp, textPtr->tkwin, textSpecs, 
                (char *)textPtr, objv[2], BLT_CONFIG_OBJV_ONLY);
    }
    Tcl_Preserve(textPtr);
    result = Blt_ConfigureWidgetFromObj(interp, textPtr->tkwin, textSpecs,
        objc-2, objv+2, (char *)textPtr, BLT_CONFIG_OBJV_ONLY);
    Tcl_Release(textPtr);
    if (result == TCL_ERROR) {
        return TCL_ERROR;
    }
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ExtentsOp --
 *
 *      Returns the extents of the text.
 *      
 *      styledTextObject extents ?option value...?
 *
 *---------------------------------------------------------------------------
 */
static int
ExtentsOp(ClientData clientData, Tcl_Interp *interp, int objc,
          Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData;
    Blt_TextStyle textStyle;
    Tcl_Obj *objPtr, *listObjPtr;
    StyledTextClient *clientPtr;
    int w, h;
    
    Blt_TextStyle_Init(textStyle);
    if (Blt_ConfigureWidgetFromObj(interp, textPtr->tkwin, extentsSpecs,
        objc - 2, objv + 2, (char *)&textStyle, BLT_CONFIG_OBJV_ONLY)
        != TCL_OK) {
        return TCL_ERROR;
    }
    clientPtr = Blt_GetStyledText(interp, textPtr->tkwin, textPtr->name,
                                  NULL, 0);
    Blt_LayoutStyledText(clientPtr, &textStyle, &w, &h);
    textPtr->flags |= DONT_DELETE;
    Blt_FreeStyledText(clientPtr);
    textPtr->flags &= ~DONT_DELETE;
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    objPtr = Tcl_NewIntObj(w);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    objPtr = Tcl_NewIntObj(h);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    Blt_FreeOptions(extentsSpecs, (char *)&textStyle, textPtr->display, 0);
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * GetOp --
 *
 *      Returns the text (without images),
 *      
 * Results:
 *      A standard TCL result.  If one of the names given doesn't represent
 *      an instance, TCL_ERROR is returned and an error message is left in
 *      the interpreter result.
 *
 *---------------------------------------------------------------------------
 */
static int
GetOp(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData;
    Tcl_Obj *resultPtr;
    Blt_ChainLink link;
        
    resultPtr = Tcl_NewStringObj("", 0);
    for (link = Blt_Chain_FirstLink(textPtr->items); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        TextItem *itemPtr;
        
        itemPtr = Blt_Chain_GetValue(link);
        switch (itemPtr->type) {
        case ITEM_EOL:
            Tcl_AppendToObj(resultPtr, "\n", 1);
            break;
        case ITEM_TEXT:
            Tcl_AppendToObj(resultPtr, itemPtr->text, itemPtr->numBytes);
            break;
        case ITEM_IMAGE:
            break;
        case ITEM_TAB:
            Tcl_AppendToObj(resultPtr, "\t", 1);
            break;
        }
    }
    Tcl_SetObjResult(interp, resultPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageAppendOp --
 *
 *      Inserts a Tk image into a text object at a given character
 *      position.  The Tk image cannot already have been inserted into the
 *      input string.  In that case, the character representing the image
 *      must be deleted first.
 *
 *      styledTextName image append imageName ?option value...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ImageAppendOp(ClientData clientData, Tcl_Interp *interp, int objc, 
              Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    StyledTextImage *imagePtr;

    if (GetStyledTextImage(interp, textPtr, objv[3], &imagePtr) != TCL_OK) {
        return TCL_ERROR;
    }
    if (AppendImage(textPtr, imagePtr, objc - 4, objv + 4) != TCL_OK) {
        return TCL_ERROR;
    }
    NotifyClients(textPtr, BLT_STYLED_TEXT_CHANGED);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageNamesOp --
 *
 *      Returns the names of all the images used in the text object.  If
 *      one of more pattern arguments are provided, then only the styles
 *      matching in those patterns are returned.
 *
 *      styledTextName image names ?pattern ...?
 *
 *---------------------------------------------------------------------------
 */
static int
ImageNamesOp(ClientData clientData, Tcl_Interp *interp, int objc, 
             Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    Tcl_Obj *listObjPtr, *objPtr;
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    for (hPtr = Blt_FirstHashEntry(&textPtr->imageTable, &iter); hPtr != NULL;
         hPtr = Blt_NextHashEntry(&iter)) {
	StyledTextImage *imagePtr;
	int found;

	imagePtr = Blt_GetHashValue(hPtr);
	found = FALSE;
	if (objc == 3) {
	    found = TRUE;
	} else {
	    int i;

	    for (i = 3; i < objc; i++) {
		const char *pattern;

		pattern = Tcl_GetString(objv[i]);
		if (Tcl_StringMatch(imagePtr->name, pattern)) {
		    found = TRUE;
		    break;
		}
	    }
	}
	if (found) {
	    objPtr = Tcl_NewStringObj(imagePtr->name, -1);
	    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
	}
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageOp --
 *
 *      This procedure handles image operations.
 *
 * Results:
 *      A standard TCL result.
 *
 *	styledTextName image op ...
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec imageOps[] =
{
    {"append",    1, ImageAppendOp, 4, 0, "imageName ?option value ...?",},
    {"names",     1, ImageNamesOp,  3, 0, "?pattern ...?",},
};

static int numImageOps = sizeof(imageOps) / sizeof(Blt_OpSpec);

static int
ImageOp(ClientData clientData, Tcl_Interp *interp, int objc,
        Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numImageOps, imageOps, BLT_OP_ARG2, 
           objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc)(clientData, interp, objc, objv);
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleCgetOp --
 *
 *        styledTextObject style cget styleName option
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StyleCgetOp(ClientData clientData, Tcl_Interp *interp, int objc, 
          Tcl_Obj *const *objv)
{
    Style *stylePtr;
    StyledTextObject *textPtr = clientData; 

    if (GetStyle(interp, textPtr, objv[3], &stylePtr) != TCL_OK) {
        return TCL_ERROR;
    }
    return Blt_ConfigureValueFromObj(interp, textPtr->tkwin, styleSpecs,
        (char *)stylePtr, objv[4], 0);
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleConfigureOp --
 *
 *      This procedure is called to process a list of configuration options
 *      database, in order to reconfigure the options for one or more
 *      styles in the widget.
 *
 *        styledTextObject style configure styleName ?option value ...?
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side Effects:
 *      Configuration information, such as text string, colors, font,
 *      etc. get set; old resources get freed, if there were any.  The
 *      widget is redisplayed if needed.
 *
 *      styledTextObject style configure styleName ?option value ...?
 *---------------------------------------------------------------------------
 */
static int
StyleConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc, 
               Tcl_Obj *const *objv)
{
    Style *stylePtr;
    StyledTextObject *textPtr = clientData; 
    int result;

    if (GetStyle(interp, textPtr, objv[3], &stylePtr) != TCL_OK) {
	return TCL_ERROR;   /* Can't find style. */
    }
    if (objc == 4) {
	return Blt_ConfigureInfoFromObj(interp, textPtr->tkwin, styleSpecs, 
                (char *)stylePtr, (Tcl_Obj *)NULL, 0);
    } else if (objc == 5) {
	return Blt_ConfigureInfoFromObj(interp, textPtr->tkwin, styleSpecs, 
                (char *)stylePtr, objv[4], 0);
    }
    Tcl_Preserve(stylePtr);
    result = Blt_ConfigureWidgetFromObj(interp, textPtr->tkwin, styleSpecs, 
                objc - 4, objv + 4, (char *)stylePtr, BLT_CONFIG_OBJV_ONLY);
    Tcl_Release(stylePtr);
    if (result == TCL_ERROR) {
	return TCL_ERROR;
    }
    if (ConfigureStyle(textPtr, stylePtr) != TCL_OK) {
	return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleCreateOp --
 *
 *      styledTextName style create styleName ?option value ...?
 *
 *---------------------------------------------------------------------------
 */
static int
StyleCreateOp(ClientData clientData, Tcl_Interp *interp, int objc, 
	    Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    Style *stylePtr;
    const char *styleName;
    
    styleName = Tcl_GetString(objv[3]);
    if (GetStyle(NULL, textPtr, objv[3], &stylePtr) == TCL_OK) {
        Tcl_AppendResult(interp, "style \"", styleName, 
			 "\" already exists in the styledtext object \"", 
			 textPtr->name, "\"", (char *)NULL);
	return TCL_ERROR;
    }
    stylePtr = NewStyle(interp, textPtr, styleName);
    if (stylePtr == NULL) {
	return TCL_ERROR;
    }
    if (Blt_ConfigureWidgetFromObj(interp, textPtr->tkwin, styleSpecs, 
           objc - 4, objv + 4, (char *)stylePtr, 0) != TCL_OK) {
	DestroyStyle(textPtr, stylePtr);
        return TCL_ERROR;
    }
    if (ConfigureStyle(textPtr, stylePtr) != TCL_OK) {
	DestroyStyle(textPtr, stylePtr);
	return TCL_ERROR;
    }
#ifdef notdef
    /* Simple version. Don't worry about duplicate styles. */
    AddStyleToHashTable(textPtr, stylePtr);
#endif
    Tcl_SetStringObj(Tcl_GetObjResult(interp), stylePtr->name, -1);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleDeleteOp --
 *
 *      styledTextName style delete ?styleName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
StyleDeleteOp(ClientData clientData, Tcl_Interp *interp, int objc, 
              Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    int i;

    for (i = 3; i < objc; i++) {
        Style *stylePtr;
        
        if (GetStyle(interp, textPtr, objv[i], &stylePtr) != TCL_OK) {
            return TCL_ERROR;
        }
	FreeStyle(textPtr, stylePtr);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleExistsOp --
 *
 *      Indicates if the given style exists in the text object. 
 *
 *      styledTextName style exists styleName
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StyleExistsOp(ClientData clientData, Tcl_Interp *interp, int objc, 
              Tcl_Obj *const *objv)
{
    Style *stylePtr;
    StyledTextObject *textPtr = clientData; 
    int state;

    state = FALSE;
    if (GetStyle(NULL, textPtr, objv[3], &stylePtr) == TCL_OK) {
	state = TRUE;
    }
    Tcl_SetBooleanObj(Tcl_GetObjResult(interp), state);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleNamesOp --
 *
 *      Returns the names of all the styles (used or unused) in the text
 *      object.  If one of more pattern arguments are provided, then only
 *      the styles matching in those patterns are returned.
 *
 *      styledTextName style names ?pattern ...?
 *
 *---------------------------------------------------------------------------
 */
static int
StyleNamesOp(ClientData clientData, Tcl_Interp *interp, int objc, 
           Tcl_Obj *const *objv)
{
    StyledTextObject *textPtr = clientData; 
    Tcl_Obj *listObjPtr, *objPtr;
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    for (hPtr = Blt_FirstHashEntry(&textPtr->styleTable, &iter);
         hPtr != NULL;
	 hPtr = Blt_NextHashEntry(&iter)) {
	Style *stylePtr;
	int found;

	stylePtr = Blt_GetHashValue(hPtr);
	found = FALSE;
	if (objc == 3) {
	    found = TRUE;
	} else {
	    int i;

	    for (i = 3; i < objc; i++) {
		const char *pattern;

		pattern = Tcl_GetString(objv[i]);
		if (Tcl_StringMatch(stylePtr->name, pattern)) {
		    found = TRUE;
		    break;
		}
	    }
	}
	if (found) {
	    objPtr = Tcl_NewStringObj(stylePtr->name, -1);
	    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
	}
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyleOp --
 *
 *      This procedure handles style operations.
 *
 * Results:
 *      A standard TCL result.
 *
 *	styledTextName style op ...
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec styleOps[] =
{
    {"cget",      2, StyleCgetOp,      5, 5, "styleName option",},
    {"configure", 2, StyleConfigureOp, 4, 0, "styleName ?option value ...?",},
    {"create",    2, StyleCreateOp,    4, 0, "styleName ?option value ...?",},
    {"delete",    1, StyleDeleteOp,    3, 0, "?styleName ...?",},
    {"exists",    1, StyleExistsOp,    4, 4, "styleName",},
    {"names",     1, StyleNamesOp,     3, 0, "?pattern ...?",},
};

static int numStyleOps = sizeof(styleOps) / sizeof(Blt_OpSpec);

static int
StyleOp(ClientData clientData, Tcl_Interp *interp, int objc,
        Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numStyleOps, styleOps, BLT_OP_ARG2, 
           objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc)(clientData, interp, objc, objv);
}

static Blt_OpSpec styledTextOps[] =
{
    {"append",     1, AppendOp,     3, 0, "chars ?style chars style ...?",},
    {"cget",       2, CgetOp,       3, 3, "value",},
    {"char",       2, CharOp,       3, 0, "op args...",},
    {"clear",      2, ClearOp,      2, 2, "",},
    {"configure",  2, ConfigureOp,  5, 0, "?option value ...?",},
    {"extents",    1, ExtentsOp,    2, 0, "?option value ...?",},
    {"get",        1, GetOp,        2, 2, "",},
    {"image",      1, ImageOp,      3, 0, "imageName ?option value...?",},
    {"style",      1, StyleOp,      3, 0, "op args...",},
};

static int numStyledTextOps = sizeof(styledTextOps) / sizeof(Blt_OpSpec);

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextInstObjCmd --
 *
 *      This procedure is invoked to process commands on behalf of the
 *      instance of the table-object.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side Effects:
 *      See the user documentation.
 *
 *---------------------------------------------------------------------------
 */
static int
StyledTextInstObjCmd(
    ClientData clientData,              /* Pointer to the datatable command
                                         * structure. */
    Tcl_Interp *interp,                 /* Interpreter to report errors. */
    int objc,                           /* # of arguments. */
    Tcl_Obj *const *objv)               /* Vector of argument strings. */
{
    StyledTextObject *textPtr = clientData;
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numStyledTextOps, styledTextOps,
                BLT_OP_ARG1, objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    Tcl_Preserve(textPtr);
    result = (*proc) (clientData, interp, objc, objv);
    Tcl_Release(textPtr);
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextInstDeleteProc --
 *
 *      Deletes the command associated with the table.  This is called only
 *      when the command associated with the styledtext object is
 *      destroyed.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The styledtext object is released and bookkeeping data for traces
 *      and notifiers are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
StyledTextInstDeleteProc(ClientData clientData)
{
    StyledTextObject *textPtr = clientData;

    DestroyStyledTextObject(textPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * NewStyledTextObject --
 *
 *      This is a helper routine used by StyledTextCreateOp.  It create a new
 *      instance of a table command.  Memory is allocated for the command
 *      structure and a new TCL command is created (same as the instance
 *      name).  All table commands have hash table entries in a global
 *      (interpreter-specific) registry.
 *      
 * Results:
 *      Returns a pointer to the newly allocated table command structure.
 *
 * Side Effects:
 *      Memory is allocated for the structure and a hash table entry is
 *      added.  
 *
 *---------------------------------------------------------------------------
 */
static StyledTextObject *
NewStyledTextObject(Tcl_Interp *interp, const char *name)
{
    StyledTextObject *textPtr;
    StyledTextCmdInterpData *dataPtr;
    int isNew;

    textPtr = Blt_AssertCalloc(1, sizeof(StyledTextObject));
    textPtr->interp = interp;
    textPtr->tkwin = Tk_MainWindow(interp);
    Blt_InitHashTable(&textPtr->clientTable, sizeof(ClientKey)/sizeof(int));
    Blt_InitHashTable(&textPtr->imageTable, BLT_ONE_WORD_KEYS);
    Blt_InitHashTable(&textPtr->styleTable,  BLT_STRING_KEYS);
    textPtr->items = Blt_Chain_Create();
    textPtr->clients = Blt_Chain_Create();
    textPtr->cmdToken = Tcl_CreateObjCommand(interp, name,
                StyledTextInstObjCmd, textPtr, StyledTextInstDeleteProc);
    dataPtr = GetStyledTextCmdInterpData(interp);
    textPtr->dataPtr = dataPtr;
    textPtr->hashPtr = Blt_CreateHashEntry(&dataPtr->instTable, name, &isNew);
    Blt_SetHashValue(textPtr->hashPtr, textPtr);
    textPtr->name = Blt_GetHashKey(&dataPtr->instTable, textPtr->hashPtr);
    return textPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * GenerateName --
 *
 *      Generates an unique table command name.  StyledText names are in the
 *      form "styledtextN", where N is a non-negative integer. Check each
 *      name generated to see if it is already a table. We want to recycle
 *      names if possible.
 *      
 * Results:
 *      Returns the unique name.  The string itself is stored in the dynamic
 *      string passed into the routine.
 *
 *---------------------------------------------------------------------------
 */
static const char *
GenerateName(Tcl_Interp *interp, const char *prefix, const char *suffix,
             Tcl_DString *resultPtr)
{

    int n;
    const char *instName;

    /* 
     * Parse the command and put back so that it's in a consistent format.
     *
     *  t1         <current namespace>::t1
     *  n1::t1     <current namespace>::n1::t1
     *  ::t1       ::t1
     *  ::n1::t1   ::n1::t1
     */
    instName = NULL;                    /* Suppress compiler warning. */
    for (n = 0; n < INT_MAX; n++) {
        Blt_ObjectName objName;
        Tcl_DString ds;
        char string[200];

        Tcl_DStringInit(&ds);
        Tcl_DStringAppend(&ds, prefix, -1);
        Blt_FmtString(string, 200, "styledtext%d", n);
        Tcl_DStringAppend(&ds, string, -1);
        Tcl_DStringAppend(&ds, suffix, -1);
        if (!Blt_ParseObjectName(interp, Tcl_DStringValue(&ds), 
                                 &objName, 0)) {
            return NULL;
        }
        instName = Blt_MakeQualifiedName(&objName, resultPtr);
        Tcl_DStringFree(&ds);
        /* 
         * Check if the command already exists. 
         */
        if (Blt_CommandExists(interp, instName)) {
            continue;
        }
        if (!StyledTextObjectExists(interp, instName)) {
            /* 
             * We want the name of the styledtext command and the
             * underlying object to be the same. Check that the free
             * command name isn't an already a table object name.
             */
            break;
        }
    }
    return instName;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextCreateOp --
 *
 *      Creates a new instance of a styledtext object.  
 *
 *      This routine insures that instance and object names are the same.
 *      For example, you can't create an instance with the name of an
 *      object that already exists.  And because each instance has a TCL
 *      command associated with it (used to access the object), we
 *      additionally check more that it's not an existing TCL command.
 *
 *      Instance names are namespace-qualified.  If the given name doesn't
 *      have a namespace qualifier, that instance will be created in the
 *      current namespace (not the global namespace).
 *      
 * Results:
 *      A standard TCL result.  If the instance is successfully created,
 *      the namespace-qualified name of the instance is returned. If not,
 *      then TCL_ERROR is returned and an error message is left in the
 *      interpreter result.
 *
 *      blt::styledtext create ?switches?
 * 
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StyledTextCreateOp(ClientData clientData, Tcl_Interp *interp, int objc, 
                   Tcl_Obj *const *objv)
{
    const char *instName;
    Tcl_DString ds;

    instName = NULL;
    if (objc == 3) {
        instName = Tcl_GetString(objv[2]);
    }
    Tcl_DStringInit(&ds);
    if (instName == NULL) {
        instName = GenerateName(interp, "", "", &ds);
    } else {
        char *p;

        p = strstr(instName, "#auto");
        if (p != NULL) {
            *p = '\0';
            instName = GenerateName(interp, instName, p + 5, &ds);
            *p = '#';
        } else {
            Blt_ObjectName objName;

            /* 
             * Parse the command and put back so that it's in a consistent
             * format.  
             *
             *  t1         <current namespace>::t1
             *  n1::t1     <current namespace>::n1::t1
             *  ::t1       ::t1
             *  ::n1::t1   ::n1::t1
             */
            if (!Blt_ParseObjectName(interp, instName, &objName, 0)) {
                return TCL_ERROR;
            }
            instName = Blt_MakeQualifiedName(&objName, &ds);
            /* 
             * Check if the command already exists. 
             */
            if (Blt_CommandExists(interp, instName)) {
                Tcl_AppendResult(interp, "a command \"", instName,
                                 "\" already exists", (char *)NULL);
                goto error;
            }
            if (StyledTextObjectExists(interp, instName)) {
                Tcl_AppendResult(interp, "a styledtext object \"", instName, 
                        "\" already exists", (char *)NULL);
                goto error;
            }
        } 
    } 
    if (instName == NULL) {
        goto error;
    }
    NewStyledTextObject(interp, instName);
    Tcl_SetStringObj(Tcl_GetObjResult(interp), instName, -1);
    Tcl_DStringFree(&ds);
    return TCL_OK;
 error:
    Tcl_DStringFree(&ds);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextDestroyOp --
 *
 *      Deletes one or more instances of styledtext objects.  The deletion
 *      process is done by deleting the TCL command associated with the
 *      object.
 *      
 * Results:
 *      A standard TCL result.  If one of the names given doesn't represent
 *      an instance, TCL_ERROR is returned and an error message is left in
 *      the interpreter result.
 *
 *      blt::styledtext destroy ?styleTextName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
StyledTextDestroyOp(ClientData clientData, Tcl_Interp *interp, int objc,
                    Tcl_Obj *const *objv)
{
    int i;

    for (i = 2; i < objc; i++) {
        StyledTextObject *textPtr;

        if (GetStyledTextObject(interp, objv[i], &textPtr) != TCL_OK) {
            Tcl_AppendResult(interp, "can't find styledtext \"", 
                Tcl_GetString(objv[i]), "\"", (char *)NULL);
            return TCL_ERROR;
        }
        Tcl_DeleteCommandFromToken(interp, textPtr->cmdToken);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextExistsOp --
 *
 *      Indicates if the table object exists.  
 *      
 * Results:
 *      A standard TCL result.  If one of the names given doesn't represent
 *      an instance, TCL_ERROR is returned and an error message is left in
 *      the interpreter result.
 *
 *      blt::styledtext exists styledTextName
 *
 *---------------------------------------------------------------------------
 */
static int
StyledTextExistsOp(ClientData clientData, Tcl_Interp *interp, int objc,
                   Tcl_Obj *const *objv)
{
    int bool;
    
    bool = StyledTextObjectExists(interp, Tcl_GetString(objv[2]));
    Tcl_SetBooleanObj(Tcl_GetObjResult(interp), bool);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextNamesOp --
 *
 *      Returns the names of all the styledtext-object instances matching a
 *      given pattern.  If no pattern argument is provided, then all object
 *      names are returned.  The names returned are namespace qualified.
 *      
 * Results:
 *      Always returns TCL_OK.  The names of the matching objects is
 *      returned via the interpreter result.
 *
 *      blt::datatable names ?pattern ...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
StyledTextNamesOp(ClientData clientData, Tcl_Interp *interp, int objc,
                  Tcl_Obj *const *objv)
{
    StyledTextCmdInterpData *dataPtr = clientData;
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;
    Tcl_Obj *listObjPtr;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    for (hPtr = Blt_FirstHashEntry(&dataPtr->instTable, &iter);
         hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
        const char *name;
        int match;
        int i;

        name = Blt_GetHashKey(&dataPtr->instTable, hPtr);
        match = TRUE;
        for (i = 2; i < objc; i++) {
            match = Tcl_StringMatch(name, Tcl_GetString(objv[i]));
            if (match) {
                break;
            }
        }
        if (!match) {
            continue;
        }
        Tcl_ListObjAppendElement(interp, listObjPtr, Tcl_NewStringObj(name,-1));
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StyledTextObjCmd --
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec styledTextCmdOps[] =
{
    {"create",  1, StyledTextCreateOp,  2, 3, "?styledTextName?",},
    {"destroy", 1, StyledTextDestroyOp, 2, 0, "?styledTextName ...?",},
    {"exists",  1, StyledTextExistsOp,  3, 3, "styledTextName",},
    {"names",   1, StyledTextNamesOp,   2, 0, "?pattern ...?",},
};

static int numStyledTextCmdOps = sizeof(styledTextCmdOps) / sizeof(Blt_OpSpec);

/*ARGSUSED*/
static int
StyledTextObjCmd(ClientData clientData, Tcl_Interp *interp, int objc, 
            Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numStyledTextCmdOps, styledTextCmdOps,
        BLT_OP_ARG1, objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc)(clientData, interp, objc, objv);
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_StyledTextdCmdInitProc --
 *
 *      This procedure is invoked to initialize the "styledtext" command.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_StyledTextCmdInitProc(Tcl_Interp *interp)
{
    static Blt_CmdSpec cmdSpec = { "styledtext", StyledTextObjCmd, };
    StyledTextCmdInterpData *dataPtr;
        
    dataPtr = GetStyledTextCmdInterpData(interp);
    cmdSpec.clientData = dataPtr;
    if (Blt_InitCmd(interp, "::blt", &cmdSpec) != TCL_OK) {
        return TCL_ERROR;
    }
    Blt_InitHashTable(&dataPtr->instTable, BLT_STRING_KEYS);
    return TCL_OK;
}

        
static void
SetStartingTextPositions(StyledTextClient *clientPtr, double angle)
{
    if (angle == 0.0) {
        Blt_ChainLink link;

        for (link = Blt_Chain_FirstLink(clientPtr->segments);
             link != NULL; link = Blt_Chain_NextLink(link)) {
            Segment *segPtr;
            
            segPtr = Blt_Chain_GetValue(link);
            segPtr->x = segPtr->x0;
            segPtr->y = segPtr->y0;
        }
    } else {
        Point2d offset1, offset2;
        double radians;
        double w, h, rw, rh;
        double sinTheta, cosTheta;
        Blt_ChainLink link;
        
        w = clientPtr->width;
        h = clientPtr->height;
        Blt_GetBoundingBox(w, h, angle, &rw, &rh, (Point2d *)NULL);
        /* Offset from center of unrotated box. */
        offset1.x = w * 0.5;
        offset1.y = h * 0.5;
        /* Offset from center of rotated box. */
        offset2.x = rw * 0.5;
        offset2.y = rh * 0.5;
        radians = -angle * DEG2RAD;
        sinTheta = sin(radians), cosTheta = cos(radians);
        
        for (link = Blt_Chain_FirstLink(clientPtr->segments);
             link != NULL; link = Blt_Chain_NextLink(link)) {
            Segment *segPtr;
            Point2d p, q;
            
            segPtr = Blt_Chain_GetValue(link);
            /* Translate the start of the fragment to the center of box. */
            p.x = segPtr->x0 - offset1.x;
            p.y = segPtr->y0 - offset1.y;
            /* Rotate the point. */
            q.x = (p.x * cosTheta) - (p.y * sinTheta);
            q.y = (p.x * sinTheta) + (p.y * cosTheta);
            /* Translate the point back toward the upper-left corner of the
             * rotated bounding box. */
            q.x += offset2.x;
            q.y += offset2.y;
            segPtr->x = q.x;
            segPtr->y = q.y;
        }
    }
}

static INLINE unsigned int
GetFlagsAttribute(TextSegment *segPtr)
{
    if (segPtr->stylePtr != NULL) {
        return segPtr->stylePtr->flags;
    }
    return 0;
}

static INLINE Blt_Font
GetFontAttribute(TextSegment *segPtr, Blt_TextStyle *tsPtr)
{
    if ((segPtr->stylePtr != NULL) &&
        (segPtr->stylePtr->font != NULL))  {
        return segPtr->stylePtr->font;
    }
    return tsPtr->font;
}

static INLINE XColor *
GetTextColorAttribute(TextSegment *segPtr, Blt_TextStyle *tsPtr)
{
    Style *stylePtr;

    /* Handle selection foreground. */
    stylePtr = segPtr->stylePtr;
    if (stylePtr != NULL) {
        XColor *color;

        color = NULL;
        if (tsPtr->state & STATE_DISABLED)  {
            color = stylePtr->disabledTextColor;
        } else if (tsPtr->state & STATE_ACTIVE)  {
            color = stylePtr->activeTextColor;
        } 
        if (color == NULL) {
            color = stylePtr->textColor;
        }
        if (color != NULL) {
            return color;
        }
    }
    return tsPtr->color;
}

static INLINE Blt_Bg
GetBackgroundAttribute(TextSegment *segPtr, Blt_TextStyle *tsPtr)
{
    /* Handle selection backgrond. */
    if ((segPtr->stylePtr != NULL) &&
        (segPtr->stylePtr->bg != NULL))  {
        return segPtr->stylePtr->bg;
    }
    return tsPtr->bg;
}

static int
GetTabOffset(TabSegment *segPtr, Style *stylePtr, int lineLength,
             Blt_TextStyle *tsPtr)
{
    int tabWidth, tabOffset;

    tabWidth = 0;
    if (stylePtr != NULL) {
        if (stylePtr->tabs != NULL) {
            int *p;
            
            for (p = stylePtr->tabs; *p > 0; p++) {
                if (*p > lineLength) {
                    tabOffset = *p - lineLength;
                    return tabOffset;
                }
            }
        } else if (stylePtr->tabWidth > 0) {
            tabWidth = stylePtr->tabWidth;
        } 
    }
    if (tabWidth == 0) {
        Blt_Font font;

        if ((stylePtr != NULL) &&
            (stylePtr->font != NULL))  {
            font = stylePtr->font;
        } else {
            font = tsPtr->font;
        }
        tabWidth = Blt_TextWidth(font, " ", 1);
    }
    tabOffset = tabWidth - (lineLength % tabWidth);
    return tabOffset;
}

static void
AppendSegment(StyledTextClient *clientPtr, Segment *segPtr)
{
    Blt_ChainLink after;
    
    after = Blt_Chain_LastLink(clientPtr->segments);
    Blt_Chain_LinkAfter(clientPtr->segments, segPtr->link, after);
}


static Segment *
NewTabSegment(StyledTextClient *clientPtr, Item *basePtr, int *lineLengthPtr,
              Blt_TextStyle *tsPtr)
{
    TabItem *itemPtr = (TabItem *)basePtr;
    TabSegment *segPtr;
    Blt_ChainLink link;
    
    link = Blt_Chain_AllocLink(sizeof(TabSegment));
    segPtr = Blt_Chain_GetValue(link);
    memset(segPtr, 0, sizeof(TabSegment));
    segPtr->link = link;
    segPtr->type = SEGMENT_TAB;
    segPtr->height = 0;
    segPtr->width = GetTabOffset(segPtr, itemPtr->stylePtr, *lineLengthPtr,
                                 tsPtr);
    return (Segment *)segPtr;
}

static Segment *
NewEolSegment(StyledTextClient *clientPtr)
{
    EolSegment *segPtr;
    Blt_ChainLink link;

    link = Blt_Chain_AllocLink(sizeof(EolSegment));
    segPtr = Blt_Chain_GetValue(link);
    memset(segPtr, 0, sizeof(EolSegment));
    segPtr->link = link;
    segPtr->type = SEGMENT_EOL;
    segPtr->height = segPtr->width = 0;
    AppendSegment(clientPtr, (Segment *)segPtr);
    return (Segment *)segPtr;
}
 
static Segment *
NewTextSegment(StyledTextClient *clientPtr, const char *text, int numBytes,
               Style *stylePtr, Blt_TextStyle *tsPtr)
{
    TextSegment *segPtr;
    Blt_ChainLink link;
    Blt_FontMetrics fm;
    Blt_Font font;
    
    link = Blt_Chain_AllocLink(sizeof(TextSegment) + numBytes + 1);
    segPtr = Blt_Chain_GetValue(link);
    memset(segPtr, 0, sizeof(TextSegment));
    segPtr->type = SEGMENT_TEXT;
    segPtr->link = link;
    segPtr->stylePtr = stylePtr;
    font = GetFontAttribute(segPtr, tsPtr);
    segPtr->width = Blt_TextWidth(font, text, numBytes);
    Blt_Font_GetMetrics(font, &fm);
    segPtr->height = fm.linespace;
    if (stylePtr != NULL) {
        segPtr->height += PADDING(stylePtr->padY) + ABS(stylePtr->offset);
    }
    strncpy(segPtr->text, text, numBytes);
    segPtr->numBytes = numBytes;
    return (Segment *)segPtr; 
}

static Segment *
NewImageSegment(StyledTextClient *clientPtr, Item *basePtr,
                Blt_TextStyle *tsPtr)
{
    ImageItem *itemPtr = (ImageItem *)basePtr;
    ImageSegment *segPtr;
    Blt_ChainLink link;
    Blt_Picture picture;
    
    link = Blt_Chain_AllocLink(sizeof(ImageSegment));
    segPtr = Blt_Chain_GetValue(link);
    memset(segPtr, 0, sizeof(ImageSegment));
    segPtr->type = SEGMENT_IMAGE;
    segPtr->link = link;
    picture = Blt_GetPictureFromTkImage(clientPtr->textPtr->dataPtr->interp,
                                        itemPtr->imagePtr->tkImage);
    segPtr->width = Blt_Picture_Width(picture);
    segPtr->height = Blt_Picture_Height(picture);
    if (tsPtr->angle != 0.0) {
        Blt_Picture rotated;

        rotated = Blt_RotatePicture(picture, tsPtr->angle);
        if (Blt_Picture_IsDisposable(picture)) {
            Blt_FreePicture(picture);
        }
        picture = rotated;
    }
    segPtr->picture = picture;
    segPtr->width += PADDING(itemPtr->padX);
    segPtr->height += PADDING(itemPtr->padY) + ABS(itemPtr->offset);
    segPtr->itemPtr = itemPtr;
    return (Segment *)segPtr;
}

static Segment *
ProcessTextItem(StyledTextClient *clientPtr, Item *basePtr, int *lineLengthPtr,
                Blt_TextStyle *tsPtr)
{
    Blt_Font font;
    TextItem *itemPtr = (TextItem *)basePtr;
    Segment *segPtr;
    Style *stylePtr;
    char *string;
    int length;
    int wrapLength;
    int flags;
    const char *p, *pend;
    
    segPtr = NULL;
    length = itemPtr->numBytes;
    string = itemPtr->text;
    stylePtr = itemPtr->stylePtr;
    if ((stylePtr != NULL) && (stylePtr->wrapLength > 0)) {
        wrapLength = stylePtr->wrapLength;
    } else {
        wrapLength = tsPtr->wrapLength;
    }
    if ((stylePtr != NULL) && (stylePtr->font != NULL)) {
        font = stylePtr->font;
    } else {
        font = tsPtr->font;
    }
    if (wrapLength == 0) {
        /* No wraplength set. Just create a segment of the entire string. */
        return NewTextSegment(clientPtr, string, length, stylePtr, tsPtr);
    }
    if (stylePtr != NULL) {
        flags = stylePtr->flags;
    } else {
        flags = 0;
    }
    for (p = string, pend = string + length; p < pend; /* empty */) {
        int numBytes;
        int x;
        
        if ((!(flags & PRESERVE_SPACES)) && (*lineLengthPtr == 0)) {
            while (isspace(*p)) {
                p++;
                length--;
            }
        }
        /* Measure the text. Stop when it's bigger then the wrap length. */
        numBytes = Blt_Font_Measure(font, p, length,
                                    wrapLength - *lineLengthPtr,
                                    TK_WHOLE_WORDS, &x);
        if ((numBytes == 0) && (*lineLengthPtr == 0)) {
#if DEBUG
        fprintf(stderr,
                "Measure again (%.*s) ll=%d wl=%d nb=%d l=%d x=%d\n",
                length, p,
                *lineLengthPtr, wrapLength, numBytes, length, x);
#endif
            numBytes = Blt_Font_Measure(font, p, length,
                                    wrapLength - *lineLengthPtr,
                                    TK_PARTIAL_OK, &x);
        }
        if (numBytes == length) {
#if DEBUG
        fprintf(stderr,
                "Last text segment (%.*s) ll=%d wl=%d nb=%d l=%d x=%d\n",
                numBytes, p,
                *lineLengthPtr, wrapLength, numBytes, length, x);
#endif
            /* Done. Return the entire segment. */
            return NewTextSegment(clientPtr, p, length, stylePtr, tsPtr);
        }
        if (numBytes > 0) {
            /* Otherwise split the text creating multiple segements. */
            segPtr = NewTextSegment(clientPtr, p, numBytes, stylePtr, tsPtr);
            AppendSegment(clientPtr, (Segment *)segPtr);
        }
#if DEBUG
        fprintf(stderr,
                "Adding newline segment (%.*s) ll=%d wl=%d nb=%d l=%d x=%d\n",
                numBytes, p,
                *lineLengthPtr, wrapLength, numBytes, length, x);
#endif
        NewEolSegment(clientPtr);
        *lineLengthPtr = 0;
        if (numBytes > 0) {
            p += numBytes;
            length -= numBytes;
#ifdef notdef
            *lineLengthPtr += segPtr->width;
#endif
        }
    }
    return segPtr;
}

static void
ProcessItems(StyledTextClient *clientPtr, Blt_TextStyle *tsPtr)
{
    StyledTextObject *textPtr;
    int lineLength;
    Blt_ChainLink link;

    /* Release any previously created layout. */
    if (clientPtr->segments != NULL) {
        /* FIXME: Can't do this.  Have to free images.  */
        Blt_Chain_Reset(clientPtr->segments);
    } else {
        clientPtr->segments = Blt_Chain_Create();
    }
    lineLength = 0;
    textPtr = clientPtr->textPtr;
    for (link = Blt_Chain_FirstLink(textPtr->items); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Item *itemPtr;
        Segment *segPtr;
        
        segPtr = NULL;
        itemPtr = Blt_Chain_GetValue(link);
        switch (itemPtr->type) {
        case ITEM_EOL:
            NewEolSegment(clientPtr);
            lineLength = 0;
            break;
        case ITEM_TAB:
            segPtr = NewTabSegment(clientPtr, itemPtr, &lineLength, tsPtr);
            break;
        case ITEM_TEXT:
            segPtr = ProcessTextItem(clientPtr, itemPtr, &lineLength, tsPtr);
            break;
        case ITEM_IMAGE:
            segPtr = NewImageSegment(clientPtr, itemPtr, tsPtr);
            break;
        }
        if (segPtr == NULL) {
            continue;
        }
        /* See if you need to add an end-of-line segment before adding the
         * currently processed segment. If it's the first segment starting
         * a line, add it without the end-of-line anyway. */
        if ((tsPtr->wrapLength > 0) && (lineLength > 0) &&
            ((lineLength + segPtr->width) > tsPtr->wrapLength)) {
            NewEolSegment(clientPtr);
            lineLength = 0;
        }
        lineLength += segPtr->width;
        /* Append the new segment onto our layout list.  */
        AppendSegment(clientPtr, (Segment *)segPtr);
    }
}

static void
JustifySegments(StyledTextClient *clientPtr, Tk_Justify justify)
{
    Blt_ChainLink first;
    
    first = Blt_Chain_FirstLink(clientPtr->segments);
    while (first != NULL) {
        int lineWidth, dx;
        Blt_ChainLink link, last;

        /* Pass 1: Find end of line. */
        lineWidth = 0;
        for (link = first; link != NULL; link = Blt_Chain_NextLink(link)) {
            Segment *basePtr;
            
            basePtr = Blt_Chain_GetValue(link);
            if (basePtr->type == SEGMENT_EOL) {
                break;
            }
            lineWidth += basePtr->width;
        }
        last = link;
        /* Pass 2: Adjust x position of each item */
        if  (justify == TK_JUSTIFY_RIGHT) {
            dx = clientPtr->width - lineWidth;
        } else if (justify == TK_JUSTIFY_CENTER) {
            dx = (clientPtr->width - lineWidth) / 2;
        } else {
            dx = 10;
        }
        for (link = first; link != last; link = Blt_Chain_NextLink(link)) {
            Segment *basePtr;
            
            basePtr = Blt_Chain_GetValue(link);
            basePtr->x0 += dx;
        }
        if (last == NULL) {
            break;
        }
        first = Blt_Chain_NextLink(last);
    }
}

int
Blt_IsStyledText(Tcl_Interp *interp, const char *name)
{
    StyledTextCmdInterpData *dataPtr;
    Blt_HashEntry *hPtr;
    
    dataPtr = GetStyledTextCmdInterpData(interp);
    hPtr = Blt_FindHashEntry(&dataPtr->instTable, name);
    return (hPtr != NULL);
}

Blt_StyledText 
Blt_GetStyledText(Tcl_Interp *interp, Tk_Window tkwin, const char *name,
                  Blt_StyledTextChangedProc proc, ClientData clientData)
{
    ClientKey clientKey;
    StyledTextClient *clientPtr;
    StyledTextCmdInterpData *dataPtr;
    StyledTextObject *textPtr;
    Blt_HashEntry *hPtr;
    int isNew;
    
    dataPtr = GetStyledTextCmdInterpData(interp);
    hPtr = Blt_FindHashEntry(&dataPtr->instTable, name);
    if (hPtr == NULL) {
        Tcl_AppendResult(interp, "unknown styledtext object \"",
                         name, "\"", (char *)NULL);
        return NULL;
    }
    textPtr = Blt_GetHashValue(hPtr);
    clientKey.proc = proc;
    clientKey.clientData = clientData;
    clientKey.display = Tk_Display(tkwin);
    hPtr = Blt_CreateHashEntry(&textPtr->clientTable, &clientKey, &isNew);
    if (isNew) {
        clientPtr = Blt_AssertCalloc(1, sizeof(StyledTextClient));
        clientPtr->textPtr = textPtr;
        clientPtr->display = Tk_Display(tkwin);
        clientPtr->clientData = clientData;
        clientPtr->proc = proc;
        clientPtr->hashPtr = hPtr;
        clientPtr->link = Blt_Chain_Append(textPtr->clients, clientPtr);
        clientPtr->segments = Blt_Chain_Create();
    } else {
        Blt_ChainLink after;
        
        clientPtr = Blt_GetHashValue(hPtr);
        Blt_Chain_DeleteLink(textPtr->clients, clientPtr->link);
        after = Blt_Chain_LastLink(textPtr->clients);
        Blt_Chain_LinkAfter(textPtr->clients, clientPtr->link, after);
    }
    Blt_SetHashValue(hPtr, clientPtr);
    return clientPtr;
}

const char *
Blt_NameOfStyledText(StyledTextClient *clientPtr)
{
    return clientPtr->textPtr->name;
}

void
Blt_FreeStyledText(StyledTextClient *clientPtr)
{
    DestroyStyledTextClient(clientPtr);
}

void
Blt_LayoutStyledText(StyledTextClient *clientPtr, Blt_TextStyle *tsPtr,
                     int *widthPtr, int *heightPtr)
{
    int maxWidth, maxBaseline, maxDescent;
    int x, y;
    Blt_ChainLink first;
    ProcessItems(clientPtr, tsPtr);

    clientPtr->flags &= ~LAYOUT_PENDING;
    first = Blt_Chain_FirstLink(clientPtr->segments);
    y = tsPtr->padY.side1;
    maxWidth = 0;
    while (first != NULL) {
        int maxHeight;
        Blt_ChainLink link, last;
        /* Pass 1 */
        maxHeight = 0;
        maxDescent = maxBaseline = 0;
        for (link = first; link != NULL; link = Blt_Chain_NextLink(link)) {
            Segment *basePtr;
            
            basePtr = Blt_Chain_GetValue(link);
            switch (basePtr->type) {
            case SEGMENT_TEXT:
                {
                    TextSegment *segPtr = (TextSegment *)basePtr;
                    Style *stylePtr;
                    Blt_Font font;
                    int height, baseline, descent;
                    Blt_FontMetrics fm;
                    
                    stylePtr = segPtr->stylePtr;
                    font = GetFontAttribute(segPtr, tsPtr);
                    Blt_Font_GetMetrics(font, &fm);
                    height = fm.linespace;
                    if (stylePtr != NULL) {
                        height += PADDING(stylePtr->padY) +
                            ABS(stylePtr->offset);
                    }
                    if (maxHeight < height) {
                        maxHeight = height;
                    }
                    baseline = fm.ascent;
                    if (stylePtr != NULL) {
                        baseline += stylePtr->padY.side1 + stylePtr->offset;
                    }
                    if (maxBaseline < baseline) {
                        maxBaseline = baseline;
                    }
                    descent = fm.descent;
                    if (maxDescent < descent) {
                        maxDescent = descent;
                    }
                }
                break;

            case SEGMENT_EOL:
                goto done;
                break;

            case SEGMENT_TAB:
                break;

            case SEGMENT_IMAGE:
                {
                    ImageSegment *segPtr = (ImageSegment *)basePtr;
                    int height;
                    
                    height = segPtr->height + PADDING(segPtr->itemPtr->padY) +
                        ABS(segPtr->itemPtr->offset);
                    if (maxHeight < height) {
                        maxHeight = height;
                    }
                }
                break;
            }
        }
    done:
        last = link;
        if (maxHeight > (maxBaseline + maxDescent)) {
            maxBaseline = (maxHeight + maxBaseline) / 2;
        }
        /* Pass 2: Layout single line horizontally. */
        x = tsPtr->padX.side1;
        for (link = first; link != last; link = Blt_Chain_NextLink(link)) {
            Segment *basePtr;
            
            basePtr = Blt_Chain_GetValue(link);
            basePtr->x0 = x;
            x += basePtr->width;
            switch (basePtr->type) {
            case SEGMENT_TEXT:
                {
                    TextSegment *segPtr = (TextSegment *)basePtr;

                    segPtr->y0 = y + maxBaseline;
                    segPtr->ascent = maxBaseline;
                    segPtr->descent = maxDescent;
                }
                break;
            case SEGMENT_IMAGE:
                {
                    ImageSegment *segPtr = (ImageSegment *)basePtr;

                    segPtr->y0 = y + segPtr->itemPtr->padY.side1 +
                            (maxHeight - segPtr->itemPtr->padY.side1 - segPtr->height) / 2;
                    segPtr->x0 += segPtr->itemPtr->padX.side1;
                }
                break;

            case SEGMENT_TAB:
            case SEGMENT_EOL:
                break;
            }
        }
        if (maxHeight == 0) {
            y += 10;
        } else {
            y += maxHeight;
        } 
        if (maxWidth < x) {
            maxWidth = x;
        }
        if (last == NULL) {
            break;
        }
        first = Blt_Chain_NextLink(last);
        if (first != NULL) {
            y += tsPtr->leader;
        }
    }
    clientPtr->width = maxWidth + tsPtr->padX.side2;
    clientPtr->height = y + tsPtr->padY.side2;
    if (tsPtr->justify != TK_JUSTIFY_LEFT) {
        JustifySegments(clientPtr, tsPtr->justify);
    }
    *widthPtr = clientPtr->width;
    *heightPtr = clientPtr->height;
}
 

void
Blt_GetStyledTextExtents(StyledTextClient *clientPtr, Blt_TextStyle *tsPtr,
                         int *widthPtr, int *heightPtr)
{
    if (clientPtr->flags & LAYOUT_PENDING) {
        int w, h;
        
        Blt_LayoutStyledText(clientPtr, tsPtr, &w, &h);
    }
    *widthPtr = clientPtr->width;
    *heightPtr = clientPtr->height;
}

static void
DrawImageSegment(Tk_Window tkwin, Drawable drawable, Segment *basePtr,
                 int x, int y)
{
    Blt_Painter painter;
    ImageSegment *segPtr = (ImageSegment *)basePtr;
    int w, h;
    
    painter = Blt_GetPainter(tkwin, 1.0);
    w = Blt_Picture_Width(segPtr->picture);
    h = Blt_Picture_Height(segPtr->picture);
    Blt_PaintPicture(painter, drawable, segPtr->picture, 0, 0, w, h, segPtr->x + x, segPtr->y + y);
}

static void
DrawTextSegment(Tk_Window tkwin, Drawable drawable, Segment *basePtr,
                int x, int y, Blt_TextStyle *tsPtr)
{
    int depth;
    TextSegment *segPtr = (TextSegment *)basePtr;
    Display *display;
    GC gc;
    Blt_Font font;
    Blt_Bg bg;
    int flags;
    
    display = Tk_Display(tkwin);
    depth = Tk_Depth(tkwin);
    gc = tsPtr->gc;
    bg = GetBackgroundAttribute(segPtr, tsPtr);
    font = GetFontAttribute(segPtr, tsPtr);

    if (bg != NULL) {
        if (tsPtr->angle != 0.0) {
            Point2d outline[5];
            XPoint points[5];
            double rw, rh;
            int i;
            
            Blt_GetBoundingBox(segPtr->width, segPtr->ascent+segPtr->descent,
                               tsPtr->angle, &rw, &rh, outline);
            points[4] = points[0];
            for (i = 0; i < 5; i++) {
                points[i].x = outline[i].x + x + segPtr->x;
                points[i].y = outline[i].y + y - segPtr->y - segPtr->ascent;
            }
            Blt_Bg_FillPolygon(tkwin, drawable, bg, points, 4, 0,
                               TK_RELIEF_FLAT);
        } else {
            Blt_Bg_FillRectangle(tkwin, drawable, bg, x + segPtr->x - 2,
                                 y + segPtr->y - segPtr->ascent, segPtr->width + 4,
                                 segPtr->ascent + segPtr->descent, 0,
                                 TK_RELIEF_FLAT);
        }
    }

    Blt_Font_SetClipRegion(font, tsPtr->rgn);
    XSetForeground(display, gc, GetTextColorAttribute(segPtr, tsPtr)->pixel);
    XSetFont(display, gc, Blt_Font_Id(font));
    if ((tsPtr->maxLength > 0) &&
        ((segPtr->width + segPtr->x) > tsPtr->maxLength)) {
        Blt_DrawWithEllipsis(tkwin, drawable, gc, font, depth, tsPtr->angle, 
                segPtr->text, segPtr->numBytes, x + segPtr->x, y + segPtr->y,
                tsPtr->maxLength - (int)segPtr->x);
    } else {
        Blt_Font_Draw(Tk_Display(tkwin), drawable, gc, font, depth,
                      tsPtr->angle, segPtr->text, segPtr->numBytes,
                      x + segPtr->x, y + segPtr->y);
    }
    Blt_Font_SetClipRegion(font, NULL);

    flags = GetFlagsAttribute(segPtr);
    if (flags & UNDERLINE) {
        Blt_FontMetrics fm;
        
        Blt_Font_GetMetrics(font, &fm);
        y += segPtr->y + fm.underlinePos + 1;
        if ((segPtr->stylePtr != NULL) && (segPtr->stylePtr->lineColor != NULL)) {
            XSetForeground(display, gc, segPtr->stylePtr->lineColor->pixel);
        }
        XFillRectangle(display, drawable, gc, x + segPtr->x, y,
                       (unsigned int)segPtr->width,
                       (unsigned int)fm.underlineHeight);
    }
    if (flags & STRIKETHROUGH) {
        int y;
        Blt_FontMetrics fm;
        
        Blt_Font_GetMetrics(font, &fm);
        y = segPtr->y + fm.underlinePos + 1;
        XFillRectangle(display, drawable, gc, x + segPtr->x, y,
                       (unsigned int)segPtr->width,
                       (unsigned int)fm.underlineHeight);
    }
}
    
void
Blt_DrawStyledText(Tk_Window tkwin, Drawable drawable, Blt_StyledText text,
                   int x, int y, Blt_TextStyle *tsPtr)
{
    StyledTextClient *clientPtr = text;
    Blt_ChainLink link;

    /* Save x,y coordinate in client for selections. */
    SetStartingTextPositions(clientPtr, tsPtr->angle);
    for (link = Blt_Chain_FirstLink(clientPtr->segments);
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Segment *segPtr;

        segPtr = Blt_Chain_GetValue(link);
        switch (segPtr->type) {
        case SEGMENT_TEXT:
            DrawTextSegment(tkwin, drawable,  segPtr, x, y, tsPtr);
            break;
        case SEGMENT_IMAGE:
            DrawImageSegment(tkwin, drawable, segPtr, x, y);
            break;
        case SEGMENT_TAB:
        case SEGMENT_EOL:
            /* empty */
            break;
        }
    }
}
