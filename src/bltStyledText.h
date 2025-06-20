/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltStyledText.h --
 *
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

#ifndef _BLT_STYLED_TEXT_H
#define _BLT_STYLED_TEXT_H

#include "bltBg.h"

#define DEF_TEXT_FLAGS (TK_PARTIAL_OK | TK_IGNORE_NEWLINES)
#define UPDATE_GC       1

/*
 * TextItem --
 * 
 *      Parsed form for markup string.  Each item is a scrap of text
 *      describes the font, position, and characters to be displayed.
 *      
 *      subscript x_y  very small subset of latex markup.
 *      superscript x^y
 *      grouping a^{x+y} a_{i,j}
 *      supersuper a^{10^8}
 *      \hat{a} \bar{b} \vec{c}
 *      \overline{} \underline{}
 *      \frac \tfrac
 *      \Alpha \Beta ...
 *      \mathbf{} \mathit{} \mathrm{}  \boldsymbol{}
 *      \angstrom \degree 
 *
 *      -mathtext instead of -text 
 *
 *      Can use TextItem where you don't directly edit the text:
 *        label, treeview, graph, barchart...
 *
 *      Font selector (bold, italic, size adjust) from base font.
 *      Global font table reference counted. 
 *
 */

/*
 * Blt_TextStyle --
 *
 *      A somewhat convenient structure to hold text attributes that determine
 *      how a text string is to be displayed on the screen or drawn with
 *      PostScript commands.  The alternative is to pass lots of parameters to
 *      the drawing and printing routines. This seems like a more efficient
 *      and less cumbersome way of passing parameters.
 */
typedef struct {
    unsigned int state;                 /* If non-zero, indicates to draw
                                         * text in the active color */
    XColor *color;                      /* Color to draw the text. */
    Blt_Font font;                      /* Font to use to draw text */
    Blt_Bg bg;                          /* Background color of text.  This
                                         * is also used for drawing
                                         * disabled text. */
    float angle;                        /* Rotation of text in degrees. */
    Tk_Justify justify;                 /* Justification of the text
                                         * string. This only matters if the
                                         * text is composed of multiple
                                         * lines. */
    Tk_Anchor anchor;                   /* Indicates how the text is
                                         * anchored around its x,y
                                         * coordinates. */
    Blt_Pad padX, padY;                 /* # pixels padding of around text
                                         * region. */
    unsigned short int leader;          /* # pixels spacing between lines
                                         * of text. */
    short int underline;                /* Index of character to be underlined,
                                         * -1 if no underline. */
    int maxLength;                      /* Maximum length in pixels of
                                         * text */
    int indent;
    /* Private fields. */
    unsigned short flags;
    GC gc;                              /* GC used to draw the text */
    TkRegion rgn;
    int wrapLength;
} Blt_TextStyle;

#define BLT_STYLED_TEXT_DESTROYED (1<<0)
#define BLT_STYLED_TEXT_CHANGED   (1<<1)

typedef struct _Blt_StyledText *Blt_StyledText;

typedef void Blt_StyledTextChangedProc(ClientData clientData,
        unsigned int flags);

BLT_EXTERN Tcl_AppInitProc Blt_StyledTextCmdInitProc;

BLT_EXTERN Blt_StyledText Blt_GetStyledText(Tcl_Interp *interp,
        Tk_Window tkwin, const char *name, Blt_StyledTextChangedProc proc,
        ClientData clientData);
BLT_EXTERN void Blt_DrawStyledText(Tk_Window tkwin, Drawable drawable,
        Blt_StyledText text, int x, int y, Blt_TextStyle *tsPtr);

BLT_EXTERN void Blt_FreeStyledText(Blt_StyledText text);
BLT_EXTERN void Blt_LayoutStyledText(Blt_StyledText text, Blt_TextStyle *tsPtr,
        int *widthPtr, int *heightPtr);
BLT_EXTERN void Blt_GetStyledTextExtents(Blt_StyledText text,
        Blt_TextStyle *tsPtr, int *widthPtr, int *heightPtr);
BLT_EXTERN int Blt_IsStyledText(Tcl_Interp *interp, const char *name);
BLT_EXTERN const char *Blt_NameOfStyledText(Blt_StyledText text);


#define Blt_TextStyle_GetAnchor(ts)            ((ts).anchor)
#define Blt_TextStyle_GetAngle(ts)             ((ts).angle)
#define Blt_TextStyle_GetBackground(ts)        ((ts).bg)
#define Blt_TextStyle_GetFont(ts)              ((ts).font)
#define Blt_TextStyle_GetForeground(ts)        ((ts).color)
#define Blt_TextStyle_GetJustify(ts)           ((ts).justify)
#define Blt_TextStyle_GetLeader(ts)            ((ts).leader)

#define Blt_TextStyle_SetWrapLength(ts, l) ((ts).wrapLength = (l))
#define Blt_TextStyle_SetAnchor(ts, a) ((ts).anchor = (a))
#define Blt_TextStyle_SetAngle(ts, r)          ((ts).angle = (float)(r))
#define Blt_TextStyle_SetBackground(ts, b)     ((ts).bg = (b))
#define Blt_TextStyle_SetFont(ts, f)           \
        (((ts).font != (f)) ? ((ts).font = (f), (ts).flags |= UPDATE_GC) : 0)
#define Blt_TextStyle_SetForeground(ts, c)    \
        (((ts).color != (c)) ? ((ts).color = (c), (ts).flags |= UPDATE_GC) : 0)
#define Blt_TextStyle_SetGC(ts, g)     ((ts).gc = (g), (ts).flags &= ~UPDATE_GC)
#define Blt_TextStyle_SetJustify(ts, j)        ((ts).justify = (j))
#define Blt_TextStyle_SetLeader(ts, l) ((ts).leader = (l))
#define Blt_TextStyle_SetMaxLength(ts, l)      ((ts).maxLength = (l))
#define Blt_TextStyle_SetPadding(ts, l, r, t, b)       \
        ((ts).padX.side1 = (l),                 \
        (ts).padX.side2 = (r),                  \
        (ts).padY.side1 = (t),                  \
        (ts).padY.side2 = (b))
#define Blt_TextStyle_SetState(ts, s)          ((ts).state = (s))
#define Blt_TextStyle_SetUnderlineChar(ts, ul)     ((ts).underline = (ul))
#define Blt_TextStyle_SetFontClipRegion(ts, r) ((ts).rgn = (r))

#define Blt_TextStyle_Init(ts)                  \
    ((ts).anchor = TK_ANCHOR_NW,                \
     (ts).color = (XColor *)NULL,               \
     (ts).font = NULL,                          \
     (ts).justify = TK_JUSTIFY_LEFT,            \
     (ts).leader = 0,                           \
     (ts).padX.side1 = (ts).padX.side2 = 0,     \
     (ts).padY.side1 = (ts).padY.side2 = 0,     \
     (ts).state = 0,                            \
     (ts).flags = 0,                            \
     (ts).gc = NULL,                            \
     (ts).bg = NULL,                            \
     (ts).maxLength = -1,                       \
     (ts).angle = 0.0,                          \
     (ts).rgn = NULL)

#endif /* _BLT_STYLED_TEXT_H */
