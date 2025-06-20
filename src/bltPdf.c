/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltPdf.c --
 *
 * This module implements general PDF conversion routines.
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

/* 
 * TODO For bltGrPdf.c

   1. Routine to individual draw symbols for graph(s).
        See #4.  (done_
   2. How to do stipple patterns. (done)
        Ingredients:  XObject of bitmap. ImageMask true
                      Pattern object. PaintType 2
                      ColorSpace object.
        What is scale of bitmap? (convert to 300 dpi)
        What is pattern origin? (don't know)
        What about tiling? (don't know)
   3. How to do tranparency. extgstate dictionary 
        For area under curve, contour fills, image symbols (need example). 
        (done).
   4. How to do arcs with bezier curves. (done).
   5. How to do triangle vertex shading. 
        Contour.
   6. How to do linear gradient.
        Color bar with stops.
   7. Test dashed lines, striped lines. (done)
   8. Text multi-line text. (done)
   9. Add disposal of pictures in XObjects (done).
  10. Image markers (done).
  11. Image markers and bitmap markers plot area reverse transformation 
      back.
  12. 
 */

#define BUILD_BLT_TK_PROCS 1
#include "bltInt.h"

#ifdef HAVE_STDLIB_H
  #include <stdlib.h>
#endif /* HAVE_STDLIB_H */

#ifdef HAVE_CTYPE_H
  #include <ctype.h>
#endif /* HAVE_CTYPE_H */

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#ifdef HAVE_STDARG_H
  #include <stdarg.h>
#endif  /* HAVE_STDARG_H */


#include <X11/Xutil.h>
#include <X11/Xatom.h>

#include "bltAlloc.h"
#include "bltMath.h"
#include "bltDBuffer.h"
#include "bltPicture.h"
#include "bltPdfInt.h"
#include "bltAfm.h"
#include "tkIntBorder.h"
#include "tkDisplay.h"
#include "tkFont.h"

#define PDF_MAXPATH      (1<<15)        /* Maximum number of components in
                                         * a PDF (level 1) path. */

typedef struct _Blt_Picture Picture;

typedef struct _StipplePattern {
    Display *display;
    Pixmap pixmap;
    int bitmapId, patternId, xObjId;
    int width, height;
} StipplePattern;

typedef struct _XObject {
    int id;
    int flags;
    Blt_Picture picture;
} XObject;


/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_NextObjectId --
 *
 *      Returns the number of the next PDF object. Adds the current
 *      offset to the xref table which marks the offset to the start
 *      of the object.
 *
 * Side effects:
 *      Storage is reallocated if the number of objects exceeds the
 *      current size of the xref table.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_NextObjectId(Pdf *pdfPtr)
{
    if (pdfPtr->numObjects == pdfPtr->numAllocatedObjects) {
        int *xref;

        pdfPtr->numAllocatedObjects += pdfPtr->numAllocatedObjects;
        xref = Blt_AssertRealloc(pdfPtr->xref, pdfPtr->numAllocatedObjects *
                                 sizeof(int));
        pdfPtr->xref = xref;
    }
    pdfPtr->xref[pdfPtr->numObjects] =  Blt_DBuffer_Length(pdfPtr->dbuffer);
    pdfPtr->numObjects++;
    return pdfPtr->numObjects;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_Offset --
 *
 *      Returns the current offset (length) of the buffer.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_Offset(Pdf *pdfPtr)
{
    return Blt_DBuffer_Length(pdfPtr->dbuffer);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_SetStreamStart --
 *
 *      Mark the starting offset of the stream.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_SetStreamStart(Pdf *pdfPtr)
{
    if (pdfPtr->startOffset != -1) {
        fprintf(stderr, "Setting stream start overwrites current %d\n",
                pdfPtr->startOffset);
    }
    pdfPtr->startOffset = Blt_DBuffer_Length(pdfPtr->dbuffer);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_SetStreamFinish --
 *
 *      Mark the finishing offset of the stream.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_SetStreamFinish(Pdf *pdfPtr)
{
    pdfPtr->finishOffset = Blt_DBuffer_Length(pdfPtr->dbuffer);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_SteamLength --
 *
 *      Returns the length of the stream.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_StreamLength(Pdf *pdfPtr)
{
    int length;
    
    length = (pdfPtr->finishOffset - pdfPtr->startOffset);
    pdfPtr->startOffset = -1;
    return length;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_GetValue --
 *
 *      Returns the current buffer as a string.
 *
 *---------------------------------------------------------------------------
 */
const char *
Blt_Pdf_GetValue(Pdf *pdfPtr, int *lengthPtr)
{
    *lengthPtr = Blt_DBuffer_Length(pdfPtr->dbuffer);
    return (const char *)Blt_DBuffer_Bytes(pdfPtr->dbuffer);
}

const char *
Blt_Pdf_GetString(Pdf *pdfPtr)
{
    return Blt_DBuffer_String(pdfPtr->dbuffer);
}

ClientData
Blt_Pdf_GetClientData(Pdf *pdfPtr)
{
    return pdfPtr->clientData;
}

void
Blt_Pdf_SetClientData(Pdf *pdfPtr, ClientData clientData)
{
    pdfPtr->clientData = clientData;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_SetPage --
 *
 *      Sets the page information for writing PDF.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_SetPage(Pdf *pdfPtr, Page *pagePtr)
{
    pdfPtr->pagePtr = pagePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_SetPage --
 *
 *      Sets the page information for writing PDF.
 *
 *---------------------------------------------------------------------------
 */
Page *
Blt_Pdf_GetPage(Pdf *pdfPtr)
{
    return pdfPtr->pagePtr;
}


char *
Blt_Pdf_GetScratchBuffer(Pdf *pdfPtr)
{
    return pdfPtr->scratchArr;
}

Blt_DBuffer
Blt_Pdf_GetDBuffer(Pdf *pdfPtr)
{
    return pdfPtr->dbuffer;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_SaveFile --
 *
 *      Writes the contents to the named file.
 *
 *---------------------------------------------------------------------------
 */
int 
Blt_Pdf_SaveFile(Tcl_Interp *interp, Pdf *pdfPtr, const char *fileName)
{
    return Blt_DBuffer_WriteFile(interp, pdfPtr->dbuffer, fileName);
}

void
Blt_Pdf_AppendBytes(Pdf *pdfPtr, const char *bytes, int length)
{
    Blt_DBuffer_AppendString(pdfPtr->dbuffer, bytes, length);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_Append --
 *
 *      Appends the string to the PDF buffer.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_Append(Pdf *pdfPtr, const char *string)
{
    Blt_Pdf_AppendBytes(pdfPtr, string, -1);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_Format --
 *
 *      Formats a string and appends it to the PDF buffer.  The formatted
 *      string can not exceed the maximum PDF buffer size.  
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_Format(Pdf *pdfPtr, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vsnprintf(pdfPtr->scratchArr, POSTSCRIPT_BUFSIZ, fmt, args);
    va_end(args);
    Blt_Pdf_AppendBytes(pdfPtr, pdfPtr->scratchArr, -1);
}

/*
 *---------------------------------------------------------------------------
 *
 * GetFont --
 *
 *      Creates a new font entry in the font table if needed.
 *
 * Results:
 *      Returns the identifier (integer) for the font entry in the table.
 *
 * Side effects:
 *      Storage if allocated if the named font doesn't exist in the table.
 *
 *---------------------------------------------------------------------------
 */
static int
GetFont(Pdf *pdfPtr, const char *fontName)
{
    Blt_HashEntry *hPtr;
    int isNew, fontId;
    
    hPtr = Blt_CreateHashEntry(&pdfPtr->fontTable, fontName, &isNew);
    if (isNew) {
        fontId = pdfPtr->fontTable.numEntries;
        Blt_SetHashValue(hPtr, (intptr_t)fontId);
        Blt_Chain_Append(pdfPtr->fonts, hPtr);
    } else {
        fontId = (int)(intptr_t)Blt_GetHashValue(hPtr);
    }
    return fontId;
}

/*
 *---------------------------------------------------------------------------
 *
 * AddFont --
 *
 *      Creates a new font entry in the font table if needed.
 *
 * Results:
 *      Returns the identifier (integer) for the font entry in the table.
 *
 * Side effects:
 *      Storage if allocated if the named font doesn't exist in the table.
 *
 *---------------------------------------------------------------------------
 */

int
Blt_Pdf_GetImageId(Pdf *pdfPtr, Tk_Image tkImage)
{
    Blt_HashEntry *hPtr;
    XObject *xObjPtr;

    hPtr = Blt_FindHashEntry(&pdfPtr->imageTable, tkImage);
    assert(hPtr != NULL);
    xObjPtr = Blt_GetHashValue(hPtr);
    return xObjPtr->id;
}


Blt_Pdf
Blt_Pdf_Create(Tcl_Interp *interp, const char *producer, Page *pagePtr,
               Blt_DBuffer dbuffer)
{
    Pdf *pdfPtr;

    pdfPtr = Blt_AssertMalloc(sizeof(Pdf));
    pdfPtr->xref = Blt_AssertCalloc(32, sizeof(int));
    pdfPtr->numAllocatedObjects = 32;
    pdfPtr->numObjects = 0;
    pdfPtr->producer = producer;
    pdfPtr->pagePtr = pagePtr;
    pdfPtr->interp = interp;
    pdfPtr->startOffset = pdfPtr->finishOffset = -1;
    pdfPtr->dbuffer = dbuffer;
    pdfPtr->fonts = Blt_Chain_Create();
    pdfPtr->images = Blt_Chain_Create();
    pdfPtr->patterns = Blt_Chain_Create();
    pdfPtr->colorSpaces = Blt_Chain_Create();
    pdfPtr->extGStates = Blt_Chain_Create();
    Blt_InitHashTable(&pdfPtr->fontTable, BLT_STRING_KEYS);
    Blt_InitHashTable(&pdfPtr->imageTable, BLT_ONE_WORD_KEYS);
    Blt_InitHashTable(&pdfPtr->patternTable, BLT_ONE_WORD_KEYS);
    Blt_InitHashTable(&pdfPtr->extGStateTable, BLT_ONE_WORD_KEYS);
    Blt_InitHashTable(&pdfPtr->colorSpaceTable, BLT_STRING_KEYS);
    return pdfPtr;
}

void 
Blt_Pdf_SetPrinting(Pdf *pdfPtr, int state)
{
    Blt_Afm_SetPrinting(pdfPtr->interp, state);
}

void
Blt_Pdf_Destroy(Pdf *pdfPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch cursor;
    
    /* Delete image table. */
    for (hPtr = Blt_FirstHashEntry(&pdfPtr->imageTable, &cursor);
         hPtr != NULL; hPtr = Blt_NextHashEntry(&cursor)) {
        XObject *xObjPtr;

        xObjPtr = Blt_GetHashValue(hPtr);
        Blt_Free(xObjPtr);
    }
    Blt_DeleteHashTable(&pdfPtr->imageTable);
    Blt_Chain_Destroy(pdfPtr->images);
    /* Delete pattern table. */
    for (hPtr = Blt_FirstHashEntry(&pdfPtr->patternTable, &cursor);
         hPtr != NULL; hPtr = Blt_NextHashEntry(&cursor)) {
        StipplePattern *patPtr;

        patPtr = Blt_GetHashValue(hPtr);
        Blt_Free(patPtr);
    }
    Blt_DeleteHashTable(&pdfPtr->patternTable);
    Blt_Chain_Destroy(pdfPtr->patterns);

    /* Delete font table. */
    Blt_DeleteHashTable(&pdfPtr->fontTable);
    Blt_Chain_Destroy(pdfPtr->fonts);
    
    /* Delete ExtGState table. */
    Blt_DeleteHashTable(&pdfPtr->extGStateTable);
    Blt_Chain_Destroy(pdfPtr->extGStates);

    /* Delete ColorSpace table. */
    Blt_DeleteHashTable(&pdfPtr->colorSpaceTable);
    Blt_Chain_Destroy(pdfPtr->colorSpaces);

    if (pdfPtr->xref != NULL) {
        Blt_Free(pdfPtr->xref);
    }
    Blt_Free(pdfPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_ComputePageLayout --
 *
 *      Computes the bounding box for the PDF plot.  First get the size of
 *      the plot (by default, it's the size of graph's X window).  If the
 *      plot plus the page border is bigger than the designated paper size,
 *      or if the "-maxpect" option is turned on, scale the plot to the
 *      page.
 *
 * Results:
 *      Returns the height of the paper in pica.
 *
 * Side Effects:
 *      The graph dimensions (width and height) are changed to the
 *      requested PDF plot size.
 *
 *
 *      -maxpect  -width   -height 
 *       no        no       no     Use picture dimensions.
 *       yes       no       no     Use page dimensions. Maintain aspect.
 *       yes       yes      no     Use width. Maintain aspect.
 *       yes       no       yes    Use height.  Maintain aspect.
 *       no        yes      yes    Use selected dimensions.
 *       yes       yes      yes    Use selected dimensions. Maintain aspect. 
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_ComputePageLayout(Page *pagePtr, Tk_Window tkwin, int sw, int sh)
{
    int psPaperWidth, psPaperHeight;
    int x, y, w, h, psWidth, psHeight, psPadX, psPadY;
    float scale;
    int xdpi, ydpi;

    x = pagePtr->padLeft;
    y = pagePtr->padTop;

    psPadX = PADDING(pagePtr->padX);
    psPadY = PADDING(pagePtr->padY);

    Blt_ScreenDPI(tkwin, &xdpi, &ydpi);

    if (pagePtr->reqPsWidth > 0) {
        w = pagePtr->reqPsWidth;
    } else {
        w = ROUND(sw * (PICA_INCH / (double)xdpi));
    }
    if (pagePtr->reqPsHeight > 0) {
        h = pagePtr->reqPsHeight;
    } else {
        h = ROUND(sh * (PICA_INCH / (double)ydpi));
    }
    if (pagePtr->flags & PS_MAXPECT) {
	float s;
        if ((pagePtr->reqPsWidth > 0) && (pagePtr->reqPsHeight > 0)) {

            /* Use the scale of the bigger dimension. */
            if (pagePtr->reqPsWidth > pagePtr->reqPsHeight) {
                s = (float)pagePtr->reqPsWidth / (float)sw;
                h = ROUND(sh * s);
            } else {
                s = (float)pagePtr->reqPsHeight / (float)sh;
                w = ROUND(sw * s);
            }
        } else if (pagePtr->reqPsWidth > 0) {
	    s = (float)pagePtr->reqPsWidth / (float)sw;
            h = ROUND(sh * s);
        }  else if (pagePtr->reqPsHeight > 0) {
	    s = (float)pagePtr->reqPsHeight / (float)sh;
	    w = ROUND(sw * s);
        }
    }
    if (pagePtr->flags & PS_LANDSCAPE) {
        psWidth = h;
        psHeight = w;
    } else {
        psWidth = w;
        psHeight = h;
    }

    /*
     * If the paper size wasn't specified, set it to the drawing size plus
     * the paper border.
     */
    psPaperWidth = (pagePtr->reqPsPaperWidth > 0) ? pagePtr->reqPsPaperWidth :
        psWidth + psPadX;
    psPaperHeight =
        (pagePtr->reqPsPaperHeight > 0) ? pagePtr->reqPsPaperHeight :
        psHeight + psPadY;

    scale = 1.0f;
    if ((pagePtr->flags & PS_MAXPECT) &&
        (pagePtr->reqPsWidth == 0) && (pagePtr->reqPsHeight == 0)) {
        float xScale, yScale;

        xScale = yScale = 1.0f;
        /*
         * Set -maxpect with no requested drawing size: Scale the drawing
         * area to the available space on the page.
         */
        if ((psWidth + psPadX) < psPaperWidth) {
            xScale = (float)(psPaperWidth - psPadX) / (float)psWidth;
        }
        if ((psHeight + psPadY) < psPaperHeight) {
            yScale = (float)(psPaperHeight - psPadY) / (float)psHeight;
        }
        scale = MIN(xScale, yScale);
    }
    if (scale != 1.0f) {
        psWidth  = (int)((psWidth * scale) + 0.5f);
        psHeight = (int)((psHeight * scale) + 0.5f);

    }
    pagePtr->scale = scale;
    if (pagePtr->flags & PS_CENTER) {
        if (psPaperWidth > psWidth) {
            x = (psPaperWidth - psWidth) / 2;
        }
        if (psPaperHeight > psHeight) {
            y = (psPaperHeight - psHeight) / 2;
        }
    }
    pagePtr->psLeft        = x;
    pagePtr->psBottom      = y;
    pagePtr->psRight       = x + psWidth;
    pagePtr->psTop         = y + psHeight;
    pagePtr->psPaperHeight = psPaperHeight;
    pagePtr->psPaperWidth  = psPaperWidth;
    return psPaperHeight;
}

void
Blt_Pdf_Rectangle(Blt_Pdf pdf, int x, int y, int w, int h)
{
    Blt_Pdf_Format(pdf,
                   "  %d %d %d %d re\n",
                   x, y, w, h);
}

void
Blt_Pdf_Rectangle2(Blt_Pdf pdf, double x1, double y1, double x2, double y2)
{
    /* New path is implied in moveto */
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n", 
                   "  %g %g l\n", 
                   "  %g %g l\n", 
                   "  %g %g l\n", 
                   "  h\n", 
                   x1, y1, x1, y2, x2, y2, x2, y1);
}

void
Blt_Pdf_Line(Blt_Pdf pdf, double x1, double y1, double x2, double y2)
{
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n", 
                   "  %g %g l\n", 
                   x1, y1, x2, y2);
}

void
Blt_Pdf_DrawLine(Blt_Pdf pdf, double x1, double y1, double x2, double y2)
{
    Blt_Pdf_Format(pdf,
                   "  %g %g m %g %g l s\n",
                   x1, y1, x2, y2);
}

void
Blt_Pdf_DrawSegments2d(Blt_Pdf pdf, int n, Segment2d *segments)
{
    Segment2d *sp, *send;

    for (sp = segments, send = sp + n; sp < send; sp++) {
        Blt_Pdf_Format(pdf,
                       "  %10.4f %10.4f m %10.4f %10.4f l s\n", 
                       sp->p.x, sp->p.y, sp->q.x, sp->q.y);
    }
}

void
Blt_Pdf_PolylineFromXPoints(Blt_Pdf pdf, int n, XPoint *points)
{
    int i;

    assert(n > 0);
    /* New path is implied in moveto */
    Blt_Pdf_Format(pdf, "  %d %d m\n", points[0].x, points[0].y);
    for (i = 1; i < n; i++) {
        Blt_Pdf_Format(pdf, "  %d %d l\n", points[i].x, points[i].y);
    }
}

void
Blt_Pdf_Polyline(Blt_Pdf pdf, int n, Point2d *screenPts)
{
    int i;

    assert(n > 0);
    /* New path is implied in moveto */
    Blt_Pdf_Format(pdf, "  %g %g m\n", screenPts[0].x, screenPts[0].y);
    for (i = 1; i < n; i++) {
        Blt_Pdf_Format(pdf, "  %g %g l\n", screenPts[i].x, screenPts[i].y);
    }
}

void
Blt_Pdf_Polygon(Blt_Pdf pdf, int n, Point2d *screenPts)
{
    int i;

    assert(n > 0);
    /* New path is implied in moveto */
    Blt_Pdf_Format(pdf, "  %g %g m\n", screenPts[0].x, screenPts[0].y);
    for (i = 1; i < n; i++) {
        Blt_Pdf_Format(pdf, "  %g %g l\n", screenPts[i].x, screenPts[i].y);
    }
    /* Close the path. */
    Blt_Pdf_Format(pdf, "  %g %g l\n", screenPts[0].x, screenPts[0].y);
    Blt_Pdf_Append(pdf, "  h\n");
}

void
Blt_Pdf_DrawPolyline(Blt_Pdf pdf, int n, Point2d *points)
{
    int numLeft;

    if (n <= 0) {
        return;
    }
    for (numLeft = n; numLeft > 0; numLeft -= PDF_MAXPATH) {
        int length;

        length = MIN(PDF_MAXPATH, numLeft);
        Blt_Pdf_Polyline(pdf, length, points);
        Blt_Pdf_Append(pdf, "  S\n");
        points += length;
    }
}

#ifndef TK_RELIEF_SOLID
#define TK_RELIEF_SOLID         -1      /* Set the an impossible value. */
#endif /* TK_RELIEF_SOLID */

/* Used in barchart, legend */
void
Blt_Pdf_Draw3DRectangle(
    Blt_Pdf pdf,
    Tk_3DBorder border,         /* Token for border to draw. */
    double x, double y,         /* Coordinates of rectangle */
    int width, int height,      /* Region to be drawn. */
    int borderWidth,            /* Desired width for border, in pixels. */
    int relief)                 /* Should be either TK_RELIEF_RAISED or
                                 * TK_RELIEF_SUNKEN; indicates position of
                                 * interior of window relative to
                                 * exterior. */
{
    Point2d points[7];
    TkBorder *borderPtr = (TkBorder *) border;
    XColor *lightPtr, *darkPtr;
    XColor *topPtr, *bottomPtr;
    XColor light, dark;
    int twiceWidth = (borderWidth * 2);

    if ((width < twiceWidth) || (height < twiceWidth)) {
        return;
    }
    if ((relief == TK_RELIEF_SOLID) ||
        (borderPtr->lightColor == NULL) || (borderPtr->darkColor == NULL)) {
        if (relief == TK_RELIEF_SOLID) {
            dark.red = dark.blue = dark.green = 0x00;
            light.red = light.blue = light.green = 0x00;
            relief = TK_RELIEF_SUNKEN;
        } else {
            light = *borderPtr->bgColor;
            dark.red = dark.blue = dark.green = 0xFF;
        }
        lightPtr = &light;
        darkPtr = &dark;
    } else {
        lightPtr = borderPtr->lightColor;
        darkPtr = borderPtr->darkColor;
    }

    /* Handle grooves and ridges with recursive calls. */

    if ((relief == TK_RELIEF_GROOVE) || (relief == TK_RELIEF_RIDGE)) {
        int halfWidth, insideOffset;

        halfWidth = borderWidth / 2;
        insideOffset = borderWidth - halfWidth;
        Blt_Pdf_Draw3DRectangle(pdf, border, (double)x, (double)y,
            width, height, halfWidth, 
            (relief == TK_RELIEF_GROOVE) ? TK_RELIEF_SUNKEN : TK_RELIEF_RAISED);
        Blt_Pdf_Draw3DRectangle(pdf, border, 
            (double)(x + insideOffset), (double)(y + insideOffset), 
            width - insideOffset * 2, height - insideOffset * 2, halfWidth,
            (relief == TK_RELIEF_GROOVE) ? TK_RELIEF_RAISED : TK_RELIEF_SUNKEN);
        return;
    }
    if (relief == TK_RELIEF_RAISED) {
        topPtr = lightPtr;
        bottomPtr = darkPtr;
    } else if (relief == TK_RELIEF_SUNKEN) {
        topPtr = darkPtr;
        bottomPtr = lightPtr;
    } else {
        topPtr = bottomPtr = borderPtr->bgColor;
    }
    Blt_Pdf_SetFillColor(pdf, bottomPtr);
    Blt_Pdf_XFillRectangle(pdf, x, y+height-borderWidth, width, borderWidth);
    Blt_Pdf_XFillRectangle(pdf, x+width-borderWidth, y, borderWidth, height);
    points[0].x = points[1].x = points[6].x = x;
    points[0].y = points[6].y = y + height;
    points[1].y = points[2].y = y;
    points[2].x = x + width;
    points[3].x = x + width - borderWidth;
    points[3].y = points[4].y = y + borderWidth;
    points[4].x = points[5].x = x + borderWidth;
    points[5].y = y + height - borderWidth;
    if (relief != TK_RELIEF_FLAT) {
        Blt_Pdf_SetFillColor(pdf, topPtr);
    }
    Blt_Pdf_FillPolygon(pdf, 7, points);
}

/* Used in axis and legend. */
void
Blt_Pdf_Fill3DRectangle(
    Blt_Pdf pdf,
    Tk_3DBorder border,         /* Token for border to draw. */
    double x, double y,         /* Coordinates of top-left of border area */
    int w, int h,               /* Dimension of border to be drawn. */
    int borderWidth,            /* Desired width for border, in pixels. */
    int relief)                 /* Should be either TK_RELIEF_RAISED or
                                 * TK_RELIEF_SUNKEN; indicates position of
                                 * interior of window relative to
                                 * exterior. */
{
    TkBorder *borderPtr = (TkBorder *) border;

    Blt_Pdf_SetFillColor(pdf, borderPtr->bgColor);
    Blt_Pdf_XFillRectangle(pdf, x, y, w, h);
    Blt_Pdf_Draw3DRectangle(pdf, border, x, y, w, h, borderWidth, relief);
}


/*
 *---------------------------------------------------------------------------
 *
 * XColorToPdf --
 *
 *      Convert the a XColor (from its RGB values) to a Pdf command.
 *      If a Tk color map variable exists, it will be consulted for a
 *      Pdf translation based upon the color name.
 *
 *      Mapdf an X color intensity (0 to 2^16-1) to a floating point value
 *      [0..1].  Many versions of Tk don't properly handle the the lower 8
 *      bits of the color intensity, so we can only consider the upper 8
 *      bits.
 *
 * Results:
 *      The string representing the color mode is returned.
 *
 *---------------------------------------------------------------------------
 */
static const char *
XColorToPdf(XColor *colorPtr)
{
    static char buf[200];

    sprintf(buf, "%g %g %g",
        ((double)(colorPtr->red >> 8) / 255.0),
        ((double)(colorPtr->green >> 8) / 255.0),
        ((double)(colorPtr->blue >> 8) / 255.0));
    return buf;
}

void
Blt_Pdf_SetFillColor(Pdf *pdfPtr, XColor *colorPtr)
{
    /* If the color name exists in TCL array variable, use that
     * translation */
    if ((pdfPtr->pagePtr != NULL) && (pdfPtr->pagePtr->colorVarName != NULL)) {
        const char *pdfColor;

        pdfColor = Tcl_GetVar2(pdfPtr->interp, pdfPtr->pagePtr->colorVarName,
            Tk_NameOfColor(colorPtr), 0);
        if (pdfColor != NULL) {
            Blt_Pdf_Format(pdfPtr, "  %s\n", pdfColor);
            return;
        }
    }

    Blt_Pdf_Format(pdfPtr,
                   "  %s rg\n",
                   XColorToPdf(colorPtr));
    if (pdfPtr->pagePtr->flags & PS_GREYSCALE) {
        /* FIXME what's currentgray? */
        Blt_Pdf_Append(pdfPtr, " currentgray G\n");
    }
}

void
Blt_Pdf_SetStrokeColor(Pdf *pdfPtr, XColor *colorPtr)
{
    /* If the color name exists in TCL array variable, use that
     * translation */
    if ((pdfPtr->pagePtr != NULL) && (pdfPtr->pagePtr->colorVarName != NULL)) {
        const char *pdfColor;

        pdfColor = Tcl_GetVar2(pdfPtr->interp, pdfPtr->pagePtr->colorVarName,
            Tk_NameOfColor(colorPtr), 0);
        if (pdfColor != NULL) {
            Blt_Pdf_Format(pdfPtr, "  %s\n", pdfColor);
            return;
        }
    }
    Blt_Pdf_Format(pdfPtr,
                   "  %s RG\n",
                   XColorToPdf(colorPtr));
    if (pdfPtr->pagePtr->flags & PS_GREYSCALE) {
        /* FIXME what's currentgray? */
        Blt_Pdf_Append(pdfPtr, " currentgray g\n");
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * ReverseBits --
 *
 *      Convert a byte from a X image into PostScript image order.  This
 *      requires not only the nybbles to be reversed but also their bit
 *      values.
 *
 * Results:
 *      The converted byte is returned.
 *
 *---------------------------------------------------------------------------
 */
INLINE static unsigned char
ReverseBits(unsigned char byte)
{
    byte = ((byte >> 1) & 0x55) | ((byte << 1) & 0xaa);
    byte = ((byte >> 2) & 0x33) | ((byte << 2) & 0xcc);
    byte = ((byte >> 4) & 0x0f) | ((byte << 4) & 0xf0);
    return byte;
}

/*
 *---------------------------------------------------------------------------
 *
 * ByteToHex --
 *
 *      Convert a byte to its ASCII hexadecimal equivalent.
 *
 * Results:
 *      The converted 2 ASCII character string is returned.
 *
 *---------------------------------------------------------------------------
 */
INLINE static void
ByteToHex(unsigned char byte, char *string)
{
    static char hexDigits[] = "0123456789ABCDEF";

    string[0] = hexDigits[byte >> 4];
    string[1] = hexDigits[byte & 0x0F];
}

#ifdef WIN32
/*
 *---------------------------------------------------------------------------
 *
 * SetBitmapData --
 *
 *      Output a Pdf image string of the given bitmap image.  It is
 *      assumed the image is one bit deep and a zero value indicates an
 *      off-pixel.  To convert to Pdf, the bits need to be reversed
 *      from the X11 image order.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The Pdf image string is appended.
 *
 *---------------------------------------------------------------------------
 */
static int
SetBitmapData(Pdf *pdfPtr, Display *display, Pixmap bitmap,
              int w, int h)
{
    int x, y, bitPos;
    unsigned long pixel;
    int byteCount;
    char string[10];
    unsigned char *srcBits;
    int bytesPerRow;

    srcBits = Blt_GetBitmapData(display, bitmap, w, h, &bytesPerRow);
    if (srcBits == NULL) {
        OutputDebugString("Can't get bitmap data");
        return -1;
    }
    Blt_Pdf_SetStreamStart(pdfPtr);
    Blt_Pdf_Append(pdfPtr, "  ");
    byteCount = bitPos = 0;             /* Suppress compiler warning */
    for (y = h - 1; y >= 0; y--) {
        unsigned char byte;
        unsigned char *srcPtr;

        srcPtr = srcBits + (bytesPerRow * y);
        byte = 0;
        for (x = 0; x < w; x++) {
            bitPos = x % 8;
            pixel = (*srcPtr & (0x80 >> bitPos));
            if (pixel) {
                byte |= (unsigned char)(1 << bitPos);
            }
            if (bitPos == 7) {
                byte = ReverseBits(byte);
                ByteToHex(byte, string);
                string[2] = '\0';
                byteCount++;
                srcPtr++;
                byte = 0;
                if (byteCount >= 30) {
                    string[2] = '\n';
                    string[3] = ' ';
                    string[4] = ' ';
                    string[5] = '\0';
                    byteCount = 0;
                }
                Blt_Pdf_Append(pdfPtr, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            string[2] = '\0';
            Blt_Pdf_Append(pdfPtr, string);
            byteCount++;
        }
    }                           /* y */
    Blt_Free(srcBits);
    Blt_Pdf_Append(pdfPtr, "\n");
    Blt_Pdf_SetStreamFinish(pdfPtr);
    return Blt_Pdf_StreamLength(pdfPtr);
}

#else

/*
 *---------------------------------------------------------------------------
 *
 * SetBitmapData --
 *
 *      Output a Pdf image string of the given bitmap image.  It is
 *      assumed the image is one bit deep and a zero value indicates an
 *      off-pixel.  To convert to Pdf, the bits need to be reversed
 *      from the X11 image order.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The Pdf image string is appended to interp->result.
 *
 *---------------------------------------------------------------------------
 */
static int
SetBitmapData(Blt_Pdf pdf, Display *display, Pixmap bitmap,
              int w, int h)
{
    XImage *imagePtr;
    int byteCount;
    int y, bitPos;

    imagePtr = XGetImage(display, bitmap, 0, 0, w, h, 1, ZPixmap);
    Blt_Pdf_SetStreamStart(pdf);
    Blt_Pdf_Append(pdf, "  ");
    byteCount = bitPos = 0;     /* Suppress compiler warning */
    for (y = 0; y < h; y++) {
        unsigned char byte;
        char string[10];
        int x;

        byte = 0;
        for (x = 0; x < w; x++) {
            unsigned long pixel;

            pixel = XGetPixel(imagePtr, x, y);
            pixel = !pixel;
            bitPos = x % 8;
            byte |= (unsigned char)(pixel << bitPos);
            if (bitPos == 7) {
                byte = ReverseBits(byte);
                ByteToHex(byte, string);
                string[2] = '\0';
                byteCount++;
                byte = 0;
                if (byteCount >= 30) {
                    string[2] = '\n';
                    string[3] = ' ';
                    string[4] = ' ';
                    string[5] = '\0';
                    byteCount = 0;
                }
                Blt_Pdf_Append(pdf, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            byteCount++;
            string[2] = '\0';
            if (byteCount >= 30) {
                string[2] = '\n';
                string[3] = ' ';
                string[4] = ' ';
                string[5] = '\0';
                byteCount = 0;
            }
            Blt_Pdf_Append(pdf, string);
        }
    }                           /* y */
    XDestroyImage(imagePtr);
    Blt_Pdf_Append(pdf, "\n");
    Blt_Pdf_SetStreamFinish(pdf);
    return Blt_Pdf_StreamLength(pdf);
}

#endif /* WIN32 */


/*
 *---------------------------------------------------------------------------
 * Routines to convert X drawing functions to Pdf commands.
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_SetClearBackground(Blt_Pdf pdf)
{
    Blt_Pdf_Append(pdf, "  1 1 1 rg\n");
}

void
Blt_Pdf_XSetCapStyle(Blt_Pdf pdf, int capStyle)
{
    /*
     * X11:not last = 0, butt = 1, round = 2, projecting = 3
     * PDF: butt = 0, round = 1, projecting = 2
     */
    if (capStyle > 0) {
        capStyle--;
    }
    Blt_Pdf_Format(pdf, "  %d J\n", capStyle);
}

void
Blt_Pdf_XSetJoinStyle(Blt_Pdf pdf, int joinStyle)
{
    /*
     * miter = 0, round = 1, bevel = 2
     */
    Blt_Pdf_Format(pdf, "  %d j\n", joinStyle);
}

void
Blt_Pdf_XSetLineWidth(Blt_Pdf pdf, int lineWidth)
{
    if (lineWidth < 1) {
        lineWidth = 1;
    }
    Blt_Pdf_Format(pdf, "  %d w\n", lineWidth);
}

void
Blt_Pdf_XSetDashes(Blt_Pdf pdf, Blt_Dashes *dashesPtr)
{

    Blt_Pdf_Append(pdf, "  [");
    if (dashesPtr != NULL) {
        unsigned char *p;

        for (p = dashesPtr->values; *p != 0; p++) {
            unsigned int value;

            value = (unsigned int)*p;
            if (value == 0) {
                break;
            }
            Blt_Pdf_Format(pdf, " %d", value);
        }
    }
    /* Phase is always 0 */
    Blt_Pdf_Append(pdf, " ] 0 d\n");
}

void
Blt_Pdf_XSetLineAttributes(Blt_Pdf pdf, XColor *colorPtr, int lineWidth,
                           Blt_Dashes *dashesPtr, int capStyle, int joinStyle)
{
    Blt_Pdf_SetStrokeColor(pdf, colorPtr);
    Blt_Pdf_XSetLineWidth(pdf, lineWidth);
    Blt_Pdf_XSetDashes(pdf, dashesPtr);
    Blt_Pdf_XSetJoinStyle(pdf, joinStyle);
    Blt_Pdf_XSetCapStyle(pdf, capStyle);
    Blt_Pdf_Append(pdf, "\n");
}

void
Blt_Pdf_XFillRectangle(Blt_Pdf pdf, double x, double y, double w, double h)
{
    Blt_Pdf_Rectangle(pdf, x, y, w, h);
    Blt_Pdf_Append(pdf, "  f\n");
}

/* Used by marker */
void
Blt_Pdf_FillPolygon(Blt_Pdf pdf, int n, Point2d *screenPts)
{
    Blt_Pdf_Polygon(pdf, n, screenPts);
    Blt_Pdf_Append(pdf, "  f\n");
}

/* Used by graph margins. */
void
Blt_Pdf_XFillRectangles(Blt_Pdf pdf, int numRectangles, XRectangle *rectArr)
{
    XRectangle *rp, *rend;

    for (rp = rectArr, rend = rp + numRectangles; rp < rend; rp++) {
        Blt_Pdf_XFillRectangle(pdf, (double)rp->x, (double)rp->y, 
                (int)rp->width, (int)rp->height);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * GetStipplePattern --
 *
 *      Creates a new font entry in the font table if needed.
 *
 * Results:
 *      Returns the identifier (integer) for the font entry in the table.
 *
 * Side effects:
 *      Storage if allocated if the named font doesn't exist in the table.
 *
 *---------------------------------------------------------------------------
 */
static int
GetStipplePattern(Pdf *pdfPtr, Display *display, Pixmap pixmap)
{
    Blt_HashEntry *hPtr;
    int isNew;
    StipplePattern *patPtr;
    
    hPtr = Blt_CreateHashEntry(&pdfPtr->patternTable, pixmap, &isNew);
    if (isNew) {
        int bw, bh;
        
        Tk_SizeOfBitmap(display, pixmap, &bw, &bh);
        patPtr = Blt_AssertCalloc(1, sizeof(StipplePattern));
        patPtr->patternId = pdfPtr->patternTable.numEntries;
        patPtr->bitmapId = patPtr->patternId;
        patPtr->display = display;
        patPtr->pixmap = pixmap;
        patPtr->width = bw;
        patPtr->height = bh;
        Blt_SetHashValue(hPtr, patPtr);
        Blt_Chain_Append(pdfPtr->patterns, patPtr);
    } else {
        patPtr = Blt_GetHashValue(hPtr);
    }
    return patPtr->patternId;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_GetColorSpace --
 *
 *      Creates a new entry in the colorspace table if needed.
 *
 * Results:
 *      Returns the identifier (integer) for the colorspace entry in the
 *      table.
 *
 * Side effects:
 *      Storage if allocated if the named colorspace doesn't exist in the
 *      table.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_GetColorSpace(Pdf *pdfPtr, const char *name)
{
    Blt_HashEntry *hPtr;
    int isNew;
    int csId;
    
    hPtr = Blt_CreateHashEntry(&pdfPtr->colorSpaceTable, name, &isNew);
    if (isNew) {
        csId = pdfPtr->colorSpaceTable.numEntries;
        Blt_SetHashValue(hPtr, (intptr_t)csId);
        Blt_Chain_Append(pdfPtr->colorSpaces, hPtr);
    } else {
        csId = (int)(intptr_t)Blt_GetHashValue(hPtr);
    }
    return csId;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_GetPicture --
 *
 *      Creates a new XObject entry in the image table if needed.
 *
 * Results:
 *      Returns the identifier (integer) for the image entry in the table.
 *
 * Side effects:
 *      Storage if allocated if the named font doesn't exist in the table.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_GetPicture(Pdf *pdfPtr, Blt_Picture picture)
{
    Blt_HashEntry *hPtr;
    XObject *xObjPtr;
    int isNew;
    
    hPtr = Blt_CreateHashEntry(&pdfPtr->imageTable, picture, &isNew);
    if (isNew) {
        xObjPtr = Blt_Calloc(1, sizeof(XObject));
        xObjPtr->id = pdfPtr->imageTable.numEntries;
        xObjPtr->flags = XOBJECT_PICTURE;
        xObjPtr->picture = picture;
        Blt_ClassifyPicture(picture);
        if (Blt_Picture_IsBitmap(picture)) {
            xObjPtr->flags |= XOBJECT_BITMAP;
        }
        if (Blt_Picture_IsMaskedBitmap(picture)) {
            xObjPtr->flags |= XOBJECT_MASKED;
        }
        if (!Blt_Picture_IsOpaque(picture)) {
            xObjPtr->flags |= XOBJECT_SMASK;
        }
        Blt_SetHashValue(hPtr, xObjPtr);
        Blt_Chain_Append(pdfPtr->images, xObjPtr);
    } else {
        xObjPtr = Blt_GetHashValue(hPtr);
    }
    return xObjPtr->id;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_GetTkImage --
 *
 *      Creates a new XObject entry in the image table if needed.
 *
 * Results:
 *      Returns the identifier (integer) for the image entry in the table.
 *
 * Side effects:
 *      Storage if allocated if the named font doesn't exist in the table.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Pdf_GetTkImage(Pdf *pdfPtr, Tk_Image tkImage)
{
    Blt_HashEntry *hPtr;
    XObject *xObjPtr;
    int isNew;
    
    hPtr = Blt_CreateHashEntry(&pdfPtr->imageTable, tkImage, &isNew);
    if (isNew) {
        Blt_Picture picture;
        
        picture = Blt_GetPictureFromTkImage(pdfPtr->interp, tkImage);
        xObjPtr = Blt_Calloc(1, sizeof(XObject));
        xObjPtr->id = pdfPtr->imageTable.numEntries;
        xObjPtr->flags = XOBJECT_PICTURE;
        Blt_ClassifyPicture(picture);
        xObjPtr->picture = picture;
        if (Blt_Picture_IsBitmap(picture)) {
            xObjPtr->flags |= XOBJECT_BITMAP;
        }
        if (!Blt_Picture_IsOpaque(picture)) {
            xObjPtr->flags |= XOBJECT_SMASK;
        }
        if (Blt_Picture_IsMaskedBitmap(picture)) {
            xObjPtr->flags |= XOBJECT_MASKED;
        }
        Blt_SetHashValue(hPtr, xObjPtr);
        Blt_Chain_Append(pdfPtr->images, xObjPtr);
    } else {
        xObjPtr = Blt_GetHashValue(hPtr);
    }
    return xObjPtr->id;
}

int
Blt_Pdf_GetImageFlags(Pdf *pdfPtr, Tk_Image tkImage)
{
    Blt_HashEntry *hPtr;
    XObject *xObjPtr;
    
    hPtr = Blt_FindHashEntry(&pdfPtr->imageTable, tkImage);
    if (hPtr == NULL) {
        return 0;
    }
    xObjPtr = Blt_GetHashValue(hPtr);
    return xObjPtr->flags;
}

/*
 *  Blt_Pdf_SetStipple 
 *
 *      Adds a stipple to the Pattern dictionary.
 *      Adds a Image object to the XObject dictionary. ImageMask true
 *      Adds a ColorSpace object if necessary.
 *      
 *
 */
void
Blt_Pdf_SetStipple(Pdf *pdfPtr, Display *display, Pixmap bitmap, 
                   XColor *colorPtr)
{
    int id, csId;
    
    id = GetStipplePattern(pdfPtr, display, bitmap);
    csId = Blt_Pdf_GetColorSpace(pdfPtr, "default");
    Blt_Pdf_Format(pdfPtr, 
                   "  /Cs%d cs\n"
                   "  %s /P%d scn\n",
                   csId, XColorToPdf(colorPtr), id);
}

#ifdef notdef
static void
Base85Encode(Pdf *pdfPtr, Blt_DBuffer dBuffer)
{
    unsigned char *dp; 
    int count;
    int extra, numBytes, oldLength;
    int n, remainder;
    unsigned char *sp, *send;

    oldLength = Blt_DBuffer_Length(pdfPtr->dbuffer);
    numBytes = Blt_DBuffer_Length(dBuffer);

    /*
     * Compute worst-case length of buffer needed for encoding.  That is 5
     * characters per 4 bytes.  There are newlines every 65 characters. The
     * actual size can be smaller, depending upon the number of 0 tuples
     * ('z' bytes).
     */
    extra = ((numBytes + 3)/4) * 5;     /* 5 characters per 4 bytes. */
    remainder = extra % 4;
    extra += (numBytes + 64) / 65;     /* # of newlines. */
    Blt_DBuffer_SetLength(pdfPtr->dbuffer, extra + oldLength);

    n = oldLength;
    count = 0;
    dp = Blt_DBuffer_Bytes(pdfPtr->dbuffer) + oldLength;
    for (sp = Blt_DBuffer_Bytes(dBuffer), send = sp + (numBytes - remainder);
         sp < send; sp += 4) {
        unsigned int tuple;
        
        tuple = 0;
#ifdef WORDS_BIGENDIAN
        tuple |= (sp[3] << 24);
        tuple |= (sp[2] << 16); 
        tuple |= (sp[1] <<  8);
        tuple |= sp[0];
#else 
        tuple |= (sp[0] << 24);
        tuple |= (sp[1] << 16); 
        tuple |= (sp[2] <<  8);
        tuple |= sp[3];
#endif
        if (tuple == 0) {
            *dp++ = 'z';
            count++;
            n++;
        } else {
            dp[4] = '!' + (tuple % 85);
            tuple /= 85;
            dp[3] = '!' + (tuple % 85);
            tuple /= 85;
            dp[2] = '!' + (tuple % 85);
            tuple /= 85;
            dp[1] = '!' + (tuple % 85);
            tuple /= 85;
            dp[0] = '!' + (tuple % 85);
            dp += 5;
            n += 5;
            count += 5;
        }
        if (count > 64) {
            *dp++ = '\n';
            n++;
            count = 0;
        }
    }
    
    {
        unsigned int tuple;

        /* Handle remaining bytes (0-3). */
        numBytes = (numBytes & 0x3);
        sp -= numBytes;
        tuple = 0;
        switch (numBytes) {
#ifdef WORDS_BIGENDIAN
        case 3:
            tuple |= (sp[2] <<  8);
        case 2:
            tuple |= (sp[1] << 16); 
        case 1:
            tuple |= (sp[0] << 24);
#else
        case 3:
            tuple |= (sp[2] << 24);
        case 2:
            tuple |= (sp[1] << 16); 
        case 1:
            tuple |= (sp[0] <<  8);
#endif
        default:
            break;
        }
        if (numBytes > 0) {
            tuple /= 85;        
            if (numBytes > 2) {
                dp[3] = '!' + (tuple % 85);
                n++;
            }
            tuple /= 85;        
            if (numBytes > 1) { 
                dp[2] = '!' + (tuple % 85);
                n++;
            }
            tuple /= 85;        
            dp[1] = '!' + (tuple % 85);
            tuple /= 85;        
            dp[0] = '!' + (tuple % 85);
            *dp++ = '\n';
            n += 3;
        }
        Blt_DBuffer_SetLength(pdfPtr->dbuffer, n);
    }
}

static void
AsciiHexEncode(Pdf *pdfPtr, Blt_DBuffer dBuffer)
{
    static char hexDigits[] = "0123456789ABCDEF";
    int length, oldLength;
    int numBytes;

    /*
     * Compute the length of the buffer needed for the encoding.  That is 2
     * characters per byte.  There are newlines every 64 characters.
     */
    length = oldLength = Blt_DBuffer_Length(pdfPtr->dbuffer);
    numBytes =  Blt_DBuffer_Length(dBuffer) * 2;  /* Two characters per byte */
    length += numBytes;         
    length += (numBytes+63)/64; /* Number of newlines required. */
    Blt_DBuffer_SetLength(pdfPtr->dbuffer, length);
    {
        unsigned char *sp, *send;
        unsigned char *dp; 
        int count, n;

        count = n = 0;
        dp = Blt_DBuffer_Bytes(pdfPtr->dbuffer) + oldLength;
        for (sp = Blt_DBuffer_Bytes(dBuffer), 
                 send = sp + Blt_DBuffer_Length(dBuffer); 
             sp < send; sp++) {
            dp[0] = hexDigits[*sp >> 4];
            dp[1] = hexDigits[*sp & 0x0F];
            dp += 2;
            n += 2;
            count++;
            if ((count & 0x1F) == 0) {
                *dp++ = '\n';
                n++;
            }
        }
    }
}
#endif

static int
EncodeBuffer(Pdf *pdfPtr, unsigned char *bytes, size_t numBytes)
{
#if HAVE_LIBZ
    Blt_DBuffer dbuffer;
        
    dbuffer = Blt_DBuffer_Create();

    if (!Blt_DBuffer_Deflate(dbuffer, bytes, numBytes)) {
        return FALSE;
    }
    Blt_DBuffer_EncodeBase85(pdfPtr->dbuffer, Blt_DBuffer_Bytes(dbuffer), 
                             Blt_DBuffer_Length(dbuffer));
    Blt_DBuffer_Destroy(dbuffer);
#else
    Blt_DBuffer_EncodeBase85(pdfPtr->dbuffer, bytes, numBytes);
#endif
    return TRUE;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_XSetFont --
 *
 *      Map the Tk font to a Pdf font and point size.
 *
 *      If a TCL array variable was specified, each element should be
 *      indexed by the X11 font name and contain a list of 1-2 elements;
 *      the Pdf font name and the desired point size.  The point
 *      size may be omitted and the X font point size will be used.
 *
 *      Otherwise, if the foundry is "Adobe", we try to do a plausible
 *      mapping looking at the full name of the font and building a string
 *      in the form of "Family-TypeFace".
 *
 * Returns:
 *      None.
 *
 * Side Effects:
 *      Pdf commands are output to change the type and the point
 *      size of the current font.
 *
 *---------------------------------------------------------------------------
 */

void
Blt_Pdf_XSetFont(Pdf *pdfPtr, Blt_Font font) 
{
    Page *pagePtr;
    Tcl_Interp *interp = pdfPtr->interp;
    const char *family;
    int fontId;

    pagePtr = Blt_Pdf_GetPage(pdfPtr);
    /* Use the font variable information if it exists. */
    if ((pagePtr != NULL) && (pagePtr->fontVarName != NULL)) {
        Tcl_Obj *valueObjPtr;

        valueObjPtr = Tcl_GetVar2Ex(interp, pagePtr->fontVarName, 
                                    Blt_Font_Name(font), 0);
        if (valueObjPtr != NULL) {
            Tcl_Obj **objv = NULL;
            int objc;
            int newSize;
            double pointSize;
            const char *fontName;
            
            if (Tcl_ListObjGetElements(NULL, valueObjPtr, &objc, &objv)
                != TCL_OK) {
                return;
            }
            fontName = Tcl_GetString(objv[0]);
            if ((objc != 2) || 
                (Tcl_GetIntFromObj(interp, objv[1], &newSize) != TCL_OK)) {
                return;
            }
            pointSize = (double)newSize;
            fontId = GetFont(pdfPtr, fontName);
            Blt_Pdf_Format(pdfPtr, "  /F%d %g Tf\n", fontId, pointSize);
            return;
        }
        /*FallThru*/
    }

    /*
     * Check to see if it's a PDF font. 
     */
    family = Blt_Afm_GetPostscriptFamily(Blt_Font_Family(font));
    if (family != NULL) {
        Tcl_DString ds;
        double pointSize;
        
        Tcl_DStringInit(&ds);
        pointSize = (double)Blt_Font_PostscriptName(font, &ds);
        pointSize = Blt_Font_PointSize(font);
        fontId = GetFont(pdfPtr, Tcl_DStringValue(&ds));
        Blt_Pdf_Format(pdfPtr, "  /F%d %g Tf\n", fontId, pointSize);
        Tcl_DStringFree(&ds);
        return;
    }

    /* FIXME: Failing on "Helevtica-Bold" is generally wrong as the AFM
    *         fonts metrics won't match what the display is using. */
    fontId = GetFont(pdfPtr, "Helvetica-Bold");
    Blt_Pdf_Format(pdfPtr, "  /F%d %g Tf\n", fontId, Blt_Font_PointSize(font));
}

static void
TextLayoutToPdf(Blt_Pdf pdf, int x, int y, TextLayout *textPtr)
{
    char *bp, *dst;
    int count;                          /* Counts the # of bytes written to
                                         * the intermediate scratch
                                         * buffer. */
    const char *src, *end;
    TextFragment *fragPtr;
    int i;
    unsigned char c;
#if HAVE_UTF
    Tcl_UniChar ch;
#endif
    int limit;

    limit = POSTSCRIPT_BUFSIZ - 4;      /* High water mark for scratch
                                         * buffer. */
    fragPtr = textPtr->fragments;
    for (i = 0; i < textPtr->numFragments; i++, fragPtr++) {
        if (fragPtr->numBytes < 1) {
            continue;
        }
        Blt_Pdf_Format(pdf,
                       "    q       %% Start of text fragment.\n"
                       "      %g 0 0 %g %g %g cm\n"
                       "      BT\n"
                       "        (",
                       PICA_TO_PS_DEVICE, -PICA_TO_PS_DEVICE,
                       x + fragPtr->x, y + fragPtr->y);

        count = 0;
        dst = Blt_Pdf_GetScratchBuffer(pdf);
        src = fragPtr->text;
        end = fragPtr->text + fragPtr->numBytes;
        while (src < end) {
            if (count > limit) {
                /* Don't let the scatch buffer overflow */
                dst = Blt_Pdf_GetScratchBuffer(pdf);
                dst[count] = '\0';
                Blt_Pdf_Append(pdf, dst);
                count = 0;
            }
#if HAVE_UTF
            /*
             * INTL: For now we just treat the characters as binary data and
             * display the lower byte.  Eventually this should be revised to
             * handle international postscript fonts.
             */
            src += Tcl_UtfToUniChar(src, &ch);
            c = (unsigned char)(ch & 0xff);
#else 
            c = *src++;
#endif

            if ((c == '\\') || (c == '(') || (c == ')')) {
                /*
                 * If special Pdf characters characters "\", "(",
                 * and ")" are contained in the text string, prepend
                 * backslashes to them.
                 */
                *dst++ = '\\';
                *dst++ = c;
                count += 2;
            } else if ((c < ' ') || (c > '~')) {
                /* Convert non-printable characters into octal. */
                Blt_FmtString(dst, 5, "\\%03o", c);
                dst += 4;
                count += 4;
            } else {
                *dst++ = c;
                count++;
            }
        }
        bp = Blt_Pdf_GetScratchBuffer(pdf);
        bp[count] = '\0';
        Blt_Pdf_Append(pdf, bp);
        Blt_Pdf_Format(pdf,
                       ") Tj\n"
                       "      ET\n"
                       "    Q       %% End of text fragment.\n");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_DrawText --
 *
 *      Output Pdf commands to print a text string. The string may
 *      be rotated at any arbitrary angle, and placed according the anchor
 *      type given. The anchor indicates how to interpret the window
 *      coordinates as an anchor for the text bounding box.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Text string is drawn using the given font and GC on the graph
 *      window at the given coordinates, anchor, and rotation
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_DrawText(
    Blt_Pdf pdf,
    const char *string,                 /* String to convert to
                                         * Pdf */
    TextStyle *tsPtr,                   /* Text attribute information */
    double x, double y)                 /* Window coordinates where to
                                         * print text */
{
    TextLayout *textPtr;
    Point2d t;
    float angle;

    if ((string == NULL) || (*string == '\0')) { /* Empty string, do nothing */
        return;
    }

    Blt_Pdf_XSetFont(pdf, tsPtr->font);
    Blt_Pdf_SetFillColor(pdf, tsPtr->color);
    Blt_Pdf_Append(pdf,
                   "  q         % Start of text block\n");
    textPtr = Blt_Ts_CreateLayout(string, -1, tsPtr);
    angle = FMOD(tsPtr->angle, (double)360.0);
    if (angle != 0.0) {
        double rw, rh;
        double cosTheta, sinTheta, radians;
        Point2d c;
        
        Blt_GetBoundingBox((double)textPtr->width, (double)textPtr->height, 
                angle, &rw, &rh, (Point2d *)NULL);
        /*
         * Find the center of the bounding box
         */
        t = Blt_AnchorPoint(x, y, rw, rh, tsPtr->anchor); 
        c.x = t.x + (rw * 0.5);
        c.y = t.y + (rh * 0.5);
        radians = -angle * DEG2RAD;
        cosTheta = cos(radians), sinTheta = sin(radians);
        Blt_Pdf_Format(pdf,
                       "    %% Rotate text block by %g degrees\n"
                       "    1 0 0 1 %g %g cm\n" /* Origin is center of text. */
                       "    %f %f %f %f 0 0 cm\n" /* Rotate. */
                       "    1 0 0 1 %g %g cm\n", /* Move back to the start. */
                       angle, c.x, c.y,
                       cosTheta, sinTheta, -sinTheta, cosTheta,
                       -t.x - (textPtr->width * 0.5),
                       -t.y - (textPtr->height * 0.5));
    } else {
        /*
         * Find the center of the bounding box
         */
        t = Blt_AnchorPoint(x, y, (double)textPtr->width,
                            (double)textPtr->height,
                            tsPtr->anchor); 
        
    }        

    /* Initialize text (sets translation and rotation) */
    TextLayoutToPdf(pdf, t.x, t.y, textPtr);
    Blt_Free(textPtr);
    Blt_Pdf_Append(pdf,
                   "  Q         % End of text block\n\n");
}

#ifdef notdef
static void
DrawBitmapMask(Blt_Pdf pdf, Blt_Picture picture)
{
    int byteCount;
    int w, h, y, bitPos;
    Blt_Pixel *srcRowPtr;

    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);

    srcRowPtr = Blt_Picture_Bits(picture);
    byteCount = bitPos = 0;     /* Suppress compiler warning */
    for (y = 0; y < h; y++) {
        unsigned char byte;
        char string[10];
        int x;
        Blt_Pixel *sp;

        byte = 0;
        for (x = 0, sp = srcRowPtr; x < w; sp++, x++) {
            unsigned int bit;
                
            bit = (sp->Alpha == 0xFF);
            bitPos = x % 8;
            byte |= (unsigned char)(bit << bitPos);
            if (bitPos == 7) {
                byte = ReverseBits(byte);
                ByteToHex(byte, string);
                string[2] = '\0';
                byteCount++;
                byte = 0;
                if (byteCount >= 30) {
                    string[2] = '\n';
                    string[3] = '\t';
                    string[4] = '\0';
                    byteCount = 0;
                }
                Blt_Pdf_Append(pdf, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            byteCount++;
            string[2] = '\0';
            if (byteCount >= 30) {
                string[2] = '\n';
                string[3] = '\t';
                string[4] = '\0';
                byteCount = 0;
            }
            Blt_Pdf_Append(pdf, string);
        }                           /* y */
        srcRowPtr += Blt_Picture_Stride(picture);
    }
}

void
DrawBitmap(Blt_Pdf pdf, Blt_Picture picture)
{
    int byteCount;
    int w, h, y, bitPos;
    Blt_Pixel *srcRowPtr;

    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);

    srcRowPtr = Blt_Picture_Bits(picture);
    byteCount = bitPos = 0;     /* Suppress compiler warning */
    for (y = 0; y < h; y++) {
        unsigned char byte;
        char string[10];
        int x;
        Blt_Pixel *sp;

        byte = 0;
        for (x = 0, sp = srcRowPtr; x < w; sp++, x++) {
            unsigned int bit;
                
            bit = (sp->Red == 0x00) && (sp->Alpha == 0xFF);
            bitPos = x % 8;
            byte |= (unsigned char)(bit << bitPos);
            if (bitPos == 7) {
                byte = ReverseBits(byte);
                ByteToHex(byte, string);
                string[2] = '\0';
                byteCount++;
                byte = 0;
                if (byteCount >= 30) {
                    string[2] = '\n';
                    string[3] = '\t';
                    string[4] = '\0';
                    byteCount = 0;
                }
                Blt_Pdf_Append(pdf, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            byteCount++;
            string[2] = '\0';
            if (byteCount >= 30) {
                string[2] = '\n';
                string[3] = '\t';
                string[4] = '\0';
                byteCount = 0;
            }
            Blt_Pdf_Append(pdf, string);
        }                           /* y */
        srcRowPtr += Blt_Picture_Stride(picture);
    }
}
#endif

/* Control point are 4/3 * tan(PI/8) or 4 * (sqrt(2)-1)/3 */
#define CONTROL (0.552284749831)
    
static void
FillBezierOvalQuarter(Blt_Pdf pdf, double cx, double cy, double w, double h)
{
    Blt_Pdf_Format(pdf,
                   "  %g %g m  %g %g l\n"
                   "  %g %g %g %g %g %g c\n"
                   "  F\n",
                   cx, cy,
                   cx - w, cy,
                   cx - w, cy - (CONTROL * h),
                   cx - (CONTROL * w), cy - h,
                   cx, cy - h);

}

static void
StrokeBezierOvalQuarter(Blt_Pdf pdf, double cx, double cy, double w, double h)
{
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n"
                   "  %g %g %g %g %g %g c\n"
                   "  S\n",
                   cx - w, cy,
                   cx - w, cy - (CONTROL * h),
                   cx - (CONTROL * w), cy - h,
                   cx, cy - h);

}

void
Blt_Pdf_DrawCircle(Blt_Pdf pdf, double cx, double cy, double r)
{
    StrokeBezierOvalQuarter(pdf, cx, cy, -r, r);
    StrokeBezierOvalQuarter(pdf, cx, cy, r, r);
    StrokeBezierOvalQuarter(pdf, cx, cy, r, -r);
    StrokeBezierOvalQuarter(pdf, cx, cy, -r, -r);

}

void
Blt_Pdf_FillCircle(Blt_Pdf pdf, double cx, double cy, double r)
{
    FillBezierOvalQuarter(pdf, cx, cy, -r, r);
    FillBezierOvalQuarter(pdf, cx, cy, r, r);
    FillBezierOvalQuarter(pdf, cx, cy, r, -r);
    FillBezierOvalQuarter(pdf, cx, cy, -r, -r);
}


void
Blt_Pdf_DrawOval(Blt_Pdf pdf, double cx, double cy, double w, double h)
{
    w *= 0.5;
    h *= 0.5;
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n",
                   cx - w, cy);
    StrokeBezierOvalQuarter(pdf, cx, cy, -w, h);
    StrokeBezierOvalQuarter(pdf, cx, cy, w, h);
    StrokeBezierOvalQuarter(pdf, cx, cy, w, -h);
    StrokeBezierOvalQuarter(pdf, cx, cy, -w, -h);
}

void
Blt_Pdf_FillOval(Blt_Pdf pdf, double cx, double cy, double w, double h)
{
    w *= 0.5;
    h *= 0.5;
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n",
                   cx - w, cy);
    FillBezierOvalQuarter(pdf, cx, cy, -w, h);
    FillBezierOvalQuarter(pdf, cx, cy, w, h);
    FillBezierOvalQuarter(pdf, cx, cy, w, -h);
    FillBezierOvalQuarter(pdf, cx, cy, -w, -h);
}

static size_t
WriteBitmapMaskStream(Blt_Pdf pdf, Blt_Picture picture)
{
    int byteCount;
    int w, h, y, bitPos;
    Blt_Pixel *srcRowPtr;
    size_t start, finish;

    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);

    srcRowPtr = Blt_Picture_Bits(picture);
    start = Blt_Pdf_Offset(pdf);
    byteCount = bitPos = 0;             /* Suppress compiler warning */
    Blt_Pdf_Append(pdf, "  ");
    for (y = 0; y < h; y++) {
        unsigned char byte;
        char string[10];
        int x;
        Blt_Pixel *sp;

        byte = 0;
        for (x = 0, sp = srcRowPtr; x < w; sp++, x++) {
            unsigned int bit;
                
            bit = (sp->Alpha == 0x00);
            bitPos = x % 8;
            byte |= (unsigned char)(bit << bitPos);
            if (bitPos == 7) {
                byte = ReverseBits(byte);
                ByteToHex(byte, string);
                string[2] = '\0';
                byteCount++;
                byte = 0;
                if (byteCount >= 30) {
                    string[2] = '\n';
                    string[3] = ' ';
                    string[4] = ' ';
                    string[5] = '\0';
                    byteCount = 0;
                }
                Blt_Pdf_Append(pdf, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            byteCount++;
            string[2] = '\0';
            if (byteCount >= 30) {
                string[2] = '\n';
                string[3] = ' ';
                string[4] = ' ';
                string[5] = '\0';
                byteCount = 0;
            }
            Blt_Pdf_Append(pdf, string);
        }                           /* y */
        srcRowPtr += Blt_Picture_Stride(picture);
    }
    Blt_Pdf_Append(pdf, "\n");
    finish = Blt_Pdf_Offset(pdf);
    return finish - start;
}

static size_t
WriteBitmapStream(Blt_Pdf pdf, Blt_Picture picture)
{
    int byteCount;
    int w, h, y, bitPos;
    Blt_Pixel *srcRowPtr;
    size_t start, finish;

    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);

    srcRowPtr = Blt_Picture_Bits(picture);
    byteCount = bitPos = 0;     /* Suppress compiler warning */
    start = Blt_Pdf_Offset(pdf);
    Blt_Pdf_Append(pdf, "  ");
    for (y = 0; y < h; y++) {
        unsigned char byte;
        char string[10];
        int x;
        Blt_Pixel *sp;

        byte = 0;
        for (x = 0, sp = srcRowPtr; x < w; sp++, x++) {
            unsigned int bit;
                
            bit = (sp->Red == 0x00) && (sp->Alpha == 0xFF);
            bitPos = x % 8;
            byte |= (unsigned char)(bit << bitPos);
            if (bitPos == 7) {
                byte = ReverseBits(byte);
                ByteToHex(byte, string);
                string[2] = '\0';
                byteCount++;
                byte = 0;
                if (byteCount >= 30) {
                    string[2] = '\n';
                    string[3] = ' ';
                    string[4] = ' ';
                    string[5] = '\0';
                    byteCount = 0;
                }
                Blt_Pdf_Append(pdf, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            byteCount++;
            string[2] = '\0';
            if (byteCount >= 30) {
                string[2] = '\n';
                string[3] = ' ';
                string[4] = ' ';
                string[5] = '\0';
                byteCount = 0;
            }
            Blt_Pdf_Append(pdf, string);
        }                           /* y */
        srcRowPtr += Blt_Picture_Stride(picture);
    }
    Blt_Pdf_Append(pdf, "\n");
    finish = Blt_Pdf_Offset(pdf);
    return finish - start;
}

/*
 *---------------------------------------------------------------------------
 *
 * BitmapPictureToPdf --
 *
 *      Generates the XObject representing the 1-bit deep bitmap.
 *      The bitmap is always assumed to be a mask. 
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *      The PDF code for the bitmap will be appended to the buffer.
 *
 *---------------------------------------------------------------------------
 */
static void
BitmapPictureToXObject(Pdf *pdfPtr, Picture *srcPtr, int imageId)
{
    size_t length;
    int id;
    
    Blt_ClassifyPicture(srcPtr);
    Blt_Pdf_Format(pdfPtr, "%% Bitmap picture (%x)\n", srcPtr->flags);
    /* Image object */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Type /XObject\n"
                   "  /Subtype /Image\n"
                   "  /Name /Im%d\n"
                   "  /Length %d 0 R\n" 
                   "  /Width %d\n"
                   "  /Height %d\n"
                   "  /ImageMask true\n"
                   "  /Decode [1 0]\n"
                   "  /BitsPerComponent 1\n"
                   "  /Filter /ASCIIHexDecode\n"
                   ">>\n"
                   "stream\n",
                   id, imageId, id+1,
                   srcPtr->width, srcPtr->height);

    length = WriteBitmapStream(pdfPtr, srcPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "endstream\n"
                   "endobj\n\n", (char *)NULL);

    /* Length of image stream object. */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n" 
                   "  %ld\n"
                   "endobj\n\n", 
                   id, length);

    if (srcPtr->flags & BLT_PIC_BITMASK) {
        /* Image object */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n"
                       "  /Type /XObject\n"
                       "  /Subtype /Image\n"
                       "  /Name /Imm%d\n"
                       "  /Length %d 0 R\n" 
                       "  /Width %d\n"
                       "  /Height %d\n"
                       "  /ImageMask true\n"
                       "  /ColorSpace /DeviceGray\n"
                       "  /BitsPerComponent 1\n"
                       "  /Filter /ASCIIHexDecode\n"
                       ">>\n"
                       "stream\n",
                       id, imageId, id+1,
                       srcPtr->width, srcPtr->height);
        
        length = WriteBitmapMaskStream(pdfPtr, srcPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "endstream\n"
                       "endobj\n\n", (char *)NULL);
        
        /* Length of image stream object. */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n" 
                       "  %ld\n"
                       "endobj\n\n", 
                       id, length);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * GreyscalePictureToXObject --
 *
 *      Generates the XObject representing the 8-bit greyscale image.
 *      The picture may also possibly contain an 8-bit alpha channel.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *      The PDF code for the picture will be appended to the buffer.
 *
 *---------------------------------------------------------------------------
 */
static void
GreyscalePictureToXObject(Pdf *pdfPtr, Picture *srcPtr, int imageId,
                          Blt_Pixel bg)
{
    Blt_Pixel *srcRowPtr;
    int y;
    int id;
    unsigned char *dp;
    Picture *original;
    unsigned char *imgData;
    size_t start, finish;
    
    original = srcPtr;
    
    Blt_ClassifyPicture(srcPtr);
    Blt_Pdf_Format(pdfPtr, "%% Greyscale picture (%x)\n", srcPtr->flags);
    if (srcPtr->flags & BLT_PIC_PREMULT_COLORS) {
        Blt_Picture unassoc;
        /* 
         * The picture has alphas burned into its color components.
         * Create a temporary copy removing pre-multiplied alphas.
         */ 
        unassoc = Blt_ClonePicture(srcPtr);
        Blt_UnmultiplyColors(unassoc);
        if (srcPtr != original) {
            Blt_FreePicture(srcPtr);
        }
        srcPtr = unassoc;
    }
    /* Transfer image data to buffer. */
    imgData = Blt_AssertMalloc(srcPtr->width * srcPtr->height);

    srcRowPtr = srcPtr->bits;
    dp = imgData;
    for (y = 0; y < srcPtr->height; y++) {
        Blt_Pixel *sp, *send;
        
        for (sp = srcRowPtr, send = sp + srcPtr->width; sp < send; sp++) {
            *dp++ = sp->Red;
        }
        srcRowPtr += srcPtr->pixelsPerRow;
    }

    /* Image object */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Type /XObject\n"
                   "  /Subtype /Image\n"
                   "  /Name /Im%d\n"
                   "  /Length %d 0 R\n" 
                   "  /Width %d\n"
                   "  /Height %d\n"
                   "  /ColorSpace /DeviceGray\n"
                   "  /BitsPerComponent 8\n"
#if HAVE_LIBZ
                   "  /Filter [/ASCII85Decode /FlateDecode]\n",
#else
                   "  /Filter /ASCII85Decode\n",
#endif
                   id, imageId, id+1,
                   srcPtr->width, srcPtr->height);
    
    if (!Blt_Picture_IsOpaque(srcPtr)) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /SMask %d 0 R\n", id+2);
    }
    Blt_Pdf_Format(pdfPtr, 
                   ">>\n"
                   "stream\n");
    
    start = Blt_Pdf_Offset(pdfPtr);
    EncodeBuffer(pdfPtr, imgData, srcPtr->width * srcPtr->height);
    finish = Blt_Pdf_Offset(pdfPtr);
    Blt_Pdf_Append(pdfPtr, 
                   "\n"
                   "endstream\n"
                   "endobj\n\n");
    
    /* Length of image stream object. */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n" 
                   "  %ld\n"
                   "endobj\n\n", 
                   id, finish - start);
    Blt_Free(imgData);

    if (!Blt_Picture_IsOpaque(srcPtr)) {
        unsigned char *maskData, *dp;
        Blt_Pixel *srcRowPtr;
        int y;

        maskData = Blt_AssertMalloc(srcPtr->width * srcPtr->height);
        srcRowPtr = srcPtr->bits;
        dp = maskData;
        for (y = 0; y < srcPtr->height; y++) {
            Blt_Pixel *sp, *send;

            for (sp = srcRowPtr, send = sp + srcPtr->width; sp < send; sp++) {
                *dp++ = sp->Alpha;
            }
            srcRowPtr += srcPtr->pixelsPerRow;
        }
        /* Softmask object */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n"
                       "  /Type /XObject\n"
                       "  /Subtype /Image\n"
                       "  /Name /Sm%d\n"
                       "  /Length %d 0 R\n" 
                       "  /Width %d\n"
                       "  /Height %d\n"
                       "  /ColorSpace /DeviceGray\n"
                       "  /BitsPerComponent 8\n"
#if HAVE_LIBZ
                       "  /Filter [/ASCII85Decode /FlateDecode]\n"
#else
                       "  /Filter /ASCII85Decode\n"
#endif
                       ">>\n",
                       id, imageId, id+1, srcPtr->width, srcPtr->height);
        Blt_Pdf_Append(pdfPtr, "stream\n");

        start = Blt_Pdf_Offset(pdfPtr);
        EncodeBuffer(pdfPtr, maskData, srcPtr->width * srcPtr->height);
        finish = Blt_Pdf_Offset(pdfPtr);

        Blt_Pdf_Append(pdfPtr, 
                       "\n"
                       "endstream\n"
                       "endobj\n\n");
        
        /* Length of softmask stream object. */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n" 
                       "  %ld\n"
                       "endobj\n\n", 
                       id, finish - start);
        Blt_Free(maskData);
    }
    if (srcPtr != original) {
        Blt_FreePicture(srcPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ColorPictureToXObject --
 *
 *      Generates the XObject representing the 24-bit color image.
 *      The picture may also possibly contain an 8-bit alpha channel.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *      The PDF code for the picture will be appended to the buffer.
 *
 *---------------------------------------------------------------------------
 */
static void
ColorPictureToXObject(Pdf *pdfPtr, Picture *srcPtr, int imageId, Blt_Pixel bg)
{
    Blt_Pixel *srcRowPtr;
    int y;
    int id;
    unsigned char *dp;
    unsigned char *imgData;
    Picture *original;
    size_t start, finish;
    
    original = srcPtr;
    
    Blt_ClassifyPicture(srcPtr);
    Blt_Pdf_Format(pdfPtr, "%% Color picture (%x)\n", srcPtr->flags);
    if (srcPtr->flags & BLT_PIC_PREMULT_COLORS) {
        Blt_Picture unassoc;
        /* 
         * The picture has alphas burned into its color components.
         * Create a temporary copy removing pre-multiplied alphas.
         */ 
        unassoc = Blt_ClonePicture(srcPtr);
        Blt_UnmultiplyColors(unassoc);
        if (srcPtr != original) {
            Blt_FreePicture(srcPtr);
        }
        srcPtr = unassoc;
    }

    /* Transfer image data to buffer. */
    imgData = Blt_AssertMalloc(srcPtr->width * srcPtr->height * 3);

    srcRowPtr = srcPtr->bits;
    dp = imgData;
    for (y = 0; y < srcPtr->height; y++) {
        Blt_Pixel *sp, *send;
        
        for (sp = srcRowPtr, send = sp + srcPtr->width; sp < send; sp++) {
            dp[0] = sp->Red;
            dp[1] = sp->Green;
            dp[2] = sp->Blue;
            dp += 3;
        }
        srcRowPtr += srcPtr->pixelsPerRow;
    }
    /* Image object */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Type /XObject\n"
                   "  /Subtype /Image\n"
                   "  /Name /Im%d\n"
                   "  /Length %d 0 R\n" 
                   "  /Width %d\n"
                   "  /Height %d\n"
                   "  /ColorSpace /DeviceRGB\n"
                   "  /BitsPerComponent 8\n"
#if HAVE_LIBZ
                   "  /Filter [/ASCII85Decode /FlateDecode]\n",
#else
                   "  /Filter /ASCII85Decode\n",
#endif
                   id, imageId, id+1, srcPtr->width, srcPtr->height);
    
    if (!Blt_Picture_IsOpaque(srcPtr)) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /SMask %d 0 R\n",
                       id+2);
    }
    Blt_Pdf_Format(pdfPtr, 
                   ">>\n"
                   "stream\n");

    start = Blt_Pdf_Offset(pdfPtr);
    EncodeBuffer(pdfPtr, imgData, srcPtr->width * srcPtr->height * 3);
    finish = Blt_Pdf_Offset(pdfPtr);
    Blt_Pdf_Append(pdfPtr, 
                   "\n"
                   "endstream\n"
                   "endobj\n\n");
    
    /* Length of image stream object. */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n" 
                   "  %ld\n"
                   "endobj\n\n", 
                   id, finish - start);
    Blt_Free(imgData);

    if (!Blt_Picture_IsOpaque(srcPtr)) {
        unsigned char *maskData, *dp;
        Blt_Pixel *srcRowPtr;
        int y;

        maskData = Blt_AssertMalloc(srcPtr->width * srcPtr->height);
        srcRowPtr = srcPtr->bits;
        dp = maskData;
        for (y = 0; y < srcPtr->height; y++) {
            Blt_Pixel *sp, *send;

            for (sp = srcRowPtr, send = sp + srcPtr->width; sp < send; sp++) {
                *dp++ = sp->Alpha;
            }
            srcRowPtr += srcPtr->pixelsPerRow;
        }
        /* Softmask object */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n"
                       "  /Type /XObject\n"
                       "  /Subtype /Image\n"
                       "  /Name /Sm%d\n"
                       "  /Length %d 0 R\n" 
                       "  /Width %d\n"
                       "  /Height %d\n"
                       "  /ColorSpace /DeviceGray\n"
                       "  /BitsPerComponent 8\n"
#if HAVE_LIBZ
                       "  /Filter [/ASCII85Decode /FlateDecode]\n"
#else
                       "  /Filter /ASCII85Decode\n"
#endif
                       ">>\n"
                       "stream\n",
                       id, imageId, id+1, srcPtr->width, srcPtr->height);

        start = Blt_Pdf_Offset(pdfPtr);
        EncodeBuffer(pdfPtr, maskData, srcPtr->width * srcPtr->height);
        finish = Blt_Pdf_Offset(pdfPtr);

        Blt_Pdf_Append(pdfPtr, 
                       "\n"
                       "endstream\n"
                       "endobj\n\n");
        
        /* Length of softmask stream object. */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n" 
                       "  %ld\n"
                       "endobj\n\n", 
                       id, finish - start);
        Blt_Free(maskData);
    }
    if (srcPtr != original) {
        Blt_FreePicture(srcPtr);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * WritePageResources
 *
 *      Writes the page /Resource objects for each Font, XObject, Pattern,
 *      ColorSpace, and ExtGSState used.
 *
 *      It's important that the object numbering follow the numbering used
 *      when instantiating each object later.
 *
 *---------------------------------------------------------------------------
 */
static void
WritePageResources(Pdf *pdfPtr)
{
    int id;
    int count;
    Blt_ChainLink link;
    
    /* Page resources: Always object 7 */
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n" 
                   "<<\n" 
                   "  /ProcSet [ /PDF /ImageC /ImageB /Text]\n",
                   id);
    count = id + 1;
    if (Blt_Chain_GetLength(pdfPtr->fonts) > 0) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /Font %d 0 R\n",
                       count);
        count++;
    }
    if ((Blt_Chain_GetLength(pdfPtr->images) > 0) ||
        (Blt_Chain_GetLength(pdfPtr->patterns) > 0)) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /XObject %d 0 R\n",
                       count);
        count++;
    }
    if (Blt_Chain_GetLength(pdfPtr->patterns) > 0) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /Pattern %d 0 R\n",
                       count);
        count++;
    }
    if (Blt_Chain_GetLength(pdfPtr->colorSpaces) > 0) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /ColorSpace %d 0 R\n",
                       count);
        count++;
    }
    if (Blt_Chain_GetLength(pdfPtr->extGStates) > 0) {
        Blt_Pdf_Format(pdfPtr, 
                       "  /ExtGState %d 0 R\n",
                       count);
        count++;
    }
    Blt_Pdf_Format(pdfPtr, 
                   ">>\n"
                   "endobj\n\n");

    if (Blt_Chain_GetLength(pdfPtr->fonts) > 0) {
        /* Font dictionary */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n",
                       id);
        for (link = Blt_Chain_FirstLink(pdfPtr->fonts); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            Blt_HashEntry *hPtr;
            int fontId;
            
            hPtr = Blt_Chain_GetValue(link);
            fontId = (int)(intptr_t)Blt_GetHashValue(hPtr);
            Blt_Pdf_Format(pdfPtr, 
                           "  /F%d %d 0 R\n",
                           fontId, count);
            count++;
        }
        Blt_Pdf_Format(pdfPtr, 
                       ">>\n"
                       "endobj\n\n");
    }
    if ((Blt_Chain_GetLength(pdfPtr->images) > 0) ||
        (Blt_Chain_GetLength(pdfPtr->patterns) > 0)) {
        /* XObject dictionary */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n",
                       id);
        /* First include images. */
        for (link = Blt_Chain_FirstLink(pdfPtr->images); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            XObject *xObjPtr;
            
            xObjPtr = Blt_Chain_GetValue(link);
            Blt_Pdf_Format(pdfPtr, 
                           "  /Im%d %d 0 R\n",
                           xObjPtr->id, count);
            count += 2;                 /* Image object + length object */

            if (xObjPtr->flags & XOBJECT_SMASK) {
                Blt_Pdf_Format(pdfPtr, 
                           "  /Sm%d %d 0 R\n",
                               xObjPtr->id, count);
                count += 2;
            } else if (xObjPtr->flags & XOBJECT_MASKED) {
                Blt_Pdf_Format(pdfPtr, 
                           "  /Imm%d %d 0 R\n",
                               xObjPtr->id, count);
                count += 2;             /* Image mask + length object.  */
            }
            /* FIXME: There may be 2 more objects if softmask is present. */
        }
        /* Then bitmaps. */
        for (link = Blt_Chain_FirstLink(pdfPtr->patterns); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            StipplePattern *patPtr;
            
            patPtr = Blt_Chain_GetValue(link);
            Blt_Pdf_Format(pdfPtr, 
                           "  /Bm%d %d 0 R\n",
                           patPtr->bitmapId, count);
            count += 2;
        }
        Blt_Pdf_Format(pdfPtr, 
                       ">>\n"
                       "endobj\n\n");
    }
    if (Blt_Chain_GetLength(pdfPtr->patterns) > 0) {
        /* Pattern dictionary */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n",
                       id);
        /* First include images. */
        for (link = Blt_Chain_FirstLink(pdfPtr->patterns); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            StipplePattern *patPtr;
            
            patPtr = Blt_Chain_GetValue(link);
            Blt_Pdf_Format(pdfPtr, 
                           "  /P%d %d 0 R\n",
                           patPtr->patternId, count);
            count += 2;                 /* Pattern and length object. */
        }
        Blt_Pdf_Format(pdfPtr, 
                       ">>\n"
                       "endobj\n\n");
    }

    if (Blt_Chain_GetLength(pdfPtr->colorSpaces) > 0) {
        /* Colorspace dictionary */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n",
                       id);
        for (link = Blt_Chain_FirstLink(pdfPtr->colorSpaces); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            Blt_HashEntry *hPtr;
            int csId;
            
            hPtr = Blt_Chain_GetValue(link);
            csId = (int)(intptr_t)Blt_GetHashValue(hPtr);
            Blt_Pdf_Format(pdfPtr, 
                           "  /Cs%d %d 0 R\n",
                           csId, count);
            count++;
        }
        Blt_Pdf_Format(pdfPtr, 
                       ">>\n"
                       "endobj\n\n");
    }

    if (Blt_Chain_GetLength(pdfPtr->extGStates) > 0) {
        /* ExtGState dictionary */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n",
                       id);
        for (link = Blt_Chain_FirstLink(pdfPtr->extGStates); link != NULL;
             link = Blt_Chain_NextLink(link)) {
            int gsId;
            
            gsId = (int)(intptr_t)Blt_Chain_GetValue(link);
            Blt_Pdf_Format(pdfPtr, 
                           "  /Gs%d %d 0 R\n",
                           gsId, count);
            count++;
        }
        Blt_Pdf_Format(pdfPtr, 
                       ">>\n"
                       "endobj\n\n");
    }
}

#ifdef notdef
static void
JpgErrorProc(j_common_ptr commPtr)
{
    JpgErrorHandler *errorPtr = (JpgErrorHandler *)commPtr->err;

    (*errorPtr->pub.output_message) (commPtr);
    longjmp(errorPtr->jmpbuf, 1);
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * WriteBitmapXObject
 *
 *      Writes a /XObject and /Length objects associated with a stipple
 *      pattern bitmap.  
 *
 *---------------------------------------------------------------------------
 */
static void
WriteBitmapXObject(Blt_Pdf pdf, StipplePattern *patPtr)
{ 
    int id;
    size_t length;
    
    /* XObject */
    id = Blt_Pdf_NextObjectId(pdf);
    patPtr->xObjId = id;
    Blt_Pdf_Format(pdf,
                  "%d 0 obj\n"
                  "<<\n"
                  "  /Type /XObject\n"
                  "  /Subtype /Image\n"
                  "  /Name /Bm%d\n"
                  "  /ImageMask true\n"
                  "  /Length %d 0 R\n"
                  "  /Width %d\n"
                  "  /Height %d\n"
                  "  /ColorSpace /DeviceGray\n"
                  "  /BitsPerComponent 1\n"
                  "  /Filter /ASCIIHexDecode\n"
                   ">>\n"
                   "stream\n",
                   id, patPtr->bitmapId, id+1, patPtr->width, patPtr->height);

    length = SetBitmapData(pdf, patPtr->display, patPtr->pixmap,
                           patPtr->width, patPtr->height);
    Blt_Pdf_Format(pdf, 
                   "endstream\n"
                   "endobj\n\n", (char *)NULL);
    /* Length object. */
    id = Blt_Pdf_NextObjectId(pdf);
    Blt_Pdf_Format(pdf, 
                   "%d 0 obj\n" 
                   "  %ld\n"
                   "endobj\n\n", 
                   id, length);
}

/*
 *---------------------------------------------------------------------------
 *
 * WriteXObjects
 *
 *      Writes /XObject objects for each image and stipple pattern in the
 *      image and pattern tables.  
 *
 *---------------------------------------------------------------------------
 */
static void
WriteXObjects(Pdf *pdfPtr)
{
    Blt_ChainLink link;
    Page *pagePtr;

    pagePtr = Blt_Pdf_GetPage(pdfPtr);
    for (link = Blt_Chain_FirstLink(pdfPtr->images); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Blt_Picture picture;
        XObject *xObjPtr;
        
        xObjPtr = Blt_Chain_GetValue(link);
        picture = xObjPtr->picture;
        assert (picture != NULL);
        if (xObjPtr->flags & XOBJECT_BITMAP) {
            BitmapPictureToXObject(pdfPtr, picture, xObjPtr->id);
        } else if (Blt_Picture_IsGreyscale(picture)) {
            GreyscalePictureToXObject(pdfPtr, picture, xObjPtr->id,
                                      pagePtr->bg);
        } else { 
            ColorPictureToXObject(pdfPtr, picture, xObjPtr->id, pagePtr->bg);
        }
        if (Blt_Picture_IsDisposable(picture)) {
            Blt_FreePicture(picture);
        }
    }
    for (link = Blt_Chain_FirstLink(pdfPtr->patterns); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        StipplePattern *patPtr;
        
        patPtr = Blt_Chain_GetValue(link);
        WriteBitmapXObject(pdfPtr, patPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WriteFonts
 *
 *      Writes /Font objects for each Type 1 PS font in the font table.
 *
 *---------------------------------------------------------------------------
 */
static void
WriteFonts(Pdf *pdfPtr)
{
    Blt_ChainLink link;
    int count;
    
    count = 1;
    for (link = Blt_Chain_FirstLink(pdfPtr->fonts); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Blt_HashEntry *hPtr;
        int id;
        const char *fontName;
        
        id = Blt_Pdf_NextObjectId(pdfPtr);
        hPtr = Blt_Chain_GetValue(link);
        fontName = Blt_GetHashKey(&pdfPtr->fontTable, hPtr);
        Blt_Pdf_Format(pdfPtr, 
                       "%d 0 obj\n"
                       "<<\n"
                       "  /Type /Font\n"
                       "  /Subtype /Type1\n"
                       "  /BaseFont /%s\n"
                       "  /Encoding /WinAnsiEncoding\n"
                       "  /Name /F%d\n"
                       ">>\n"
                       "endobj\n\n",
                       id, fontName, count);
        count++;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WritePatterns
 *
 *      Writes /Pattern and /Length objects for each stipple pattern in the
 *      pattern table.  The XObject associated with the pattern was 
 *      previously written.
 *
 *---------------------------------------------------------------------------
 */
static void
WritePatterns(Pdf *pdfPtr)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(pdfPtr->patterns); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        int id;
        int xdpi, ydpi;
        double xs, ys;
        StipplePattern *patPtr;
        
        patPtr = Blt_Chain_GetValue(link);
        /* Pattern object. */
        id = Blt_Pdf_NextObjectId(pdfPtr);

        Blt_ScreenDPI(Tk_MainWindow(pdfPtr->interp), &xdpi, &ydpi);
        xs = ((double)xdpi) / (double)PS_DPI;
        ys = ((double)ydpi) / (double)PS_DPI;
        
        Blt_Pdf_Format(pdfPtr,
                       "%d 0 obj\n"
                       "<<\n"
                       "  /Type /Pattern\n"
                       "  /PatternType 1\n"   /* Tiling pattern */
                       "  /PaintType 2\n"     /* Uncolored */
                       "  /TilingType 2\n"
                       "  /BBox [0 0 %d %d]\n"
                       "  /XStep %d\n"
                       "  /YStep %d\n"
                       "  /Length %d 0 R\n"
                       "  /Matrix [%g 0.0 0.0 %g 0.0 0.0]\n"
                       "  /Resources <</XObject << /Bm%d %d 0 R >> >>\n"
                       ">>\n"
                       "stream\n",
                       id,
                       patPtr->width, patPtr->height,
                       patPtr->width, patPtr->height,
                       xs, ys, id+1, patPtr->bitmapId, patPtr->xObjId);

        Blt_Pdf_SetStreamStart(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "q\n"
                       "  1 0 0 1 0 0 cm\n"
                       "  %d 0 0 %d 0 0 cm\n"
                       "  /Bm%d Do\n"
                       "Q\n",
                       patPtr->width, patPtr->height, patPtr->bitmapId);
        Blt_Pdf_SetStreamFinish(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "endstream\n"
                       "endobj\n\n");

        /* Length object */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "%d 0 obj\n"
                       "  %d\n"
                       "endobj\n\n",
                       id, Blt_Pdf_StreamLength(pdfPtr));
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WriteColorSpaces
 *
 *      Writes /Pattern and /Length objects for each stipple pattern in the
 *      pattern table.  The XObject associated with the pattern was 
 *      previously written.
 *
 *---------------------------------------------------------------------------
 */
static void
WriteColorSpaces(Pdf *pdfPtr)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(pdfPtr->colorSpaces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        int id;
        
        /* FIXME: finish this.  */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "%d 0 obj\n"
                       "  [ /Pattern /DeviceRGB ]\n"
                       "endobj\n\n",
                       id);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WriteExtGStates
 *
 *      Writes /Pattern and /Length objects for each stipple pattern in the
 *      pattern table.  The XObject associated with the pattern was 
 *      previously written.
 *
 *---------------------------------------------------------------------------
 */
static void
WriteExtGStates(Pdf *pdfPtr)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(pdfPtr->extGStates); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        int id;
        StipplePattern *patPtr;
        
        patPtr = Blt_Chain_GetValue(link);
        /* Pattern object. */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "%d 0 obj\n"
                       "<<\n"
                       "  /Type /Pattern\n"
                       "  /PatternType 1\n"   /*  Tiling pattern */
                       "  /PaintType 2\n"     /* Uncolored */
                       "  /TilingType 2\n"
                       "  /BBox [0 0 %d %d]\n"
                       "  /XStep %d\n"
                       "  /YStep %d\n"
                       "  /Length %d 0 R\n"
                       ">>\n"
                       "stream\n",
                       id,
                       patPtr->width, patPtr->height,
                       patPtr->width, patPtr->height,
                       id+1);

        Blt_Pdf_SetStreamStart(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "q\n"
                       "  1 0 0 1 0 0 cm\n"
                       "  %d 0 0 %d 0 0 cm\n"
                       " /Bm%d Do\n"
                       "Q\n",
                       patPtr->width, patPtr->height, patPtr->bitmapId);
        Blt_Pdf_SetStreamFinish(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                   "endstream\n"
                   "endobj\n\n");

        /* Length object */
        id = Blt_Pdf_NextObjectId(pdfPtr);
        Blt_Pdf_Format(pdfPtr,
                       "%d 0 obj\n"
                       "  %d\n"
                       "endobj\n\n",
                       id, Blt_Pdf_StreamLength(pdfPtr));
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_Start
 *
 *      Writes the beginning of the PDF file.  This includes 
 *      the Catalog, Outlines, Pages, and Page objects.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_Start(Pdf *pdfPtr)
{
    Page *pagePtr = pdfPtr->pagePtr;
    int id;
    
    Blt_Pdf_Format(pdfPtr,
                   "%%PDF-1.4\n"
                   "%%\303\242\303\243\303\217\303\223\n\n");
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr,
                   "%d 0 obj\n"
                   "<< \n"
                   "  /Type /Catalog\n"
                   "  /Outlines %d 0 R\n"
                   "  /Pages %d 0 R\n"
                   ">>\n"
                   "endobj\n\n",
                   id, id+1, id+2);
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr,
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Type /Outlines\n"
                   "  /Count 0\n"
                   ">>\n"
                   "endobj\n\n",
                   id);
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr,
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Type /Pages\n"
                   "  /Kids [ %d 0 R ]\n"
                   "  /Count 1\n"
                   ">>\n"
                   "endobj\n\n",
                   id, id+1);
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Type /Page\n"
                   "  /Parent %d 0 R\n"
                   "  /MediaBox [ 0 0 %d %d ]\n"
                   "  /CropBox [ %d %d %d %d ]\n"
                   "  /Contents 5 0 R\n"
                   "  /Resources 7 0 R\n"
                   ">>\n"
                   "endobj\n\n",
                   id, id-1,
                   pagePtr->psPaperWidth, pagePtr->psPaperHeight,
                   pagePtr->psLeft,  pagePtr->psBottom,
                   pagePtr->psRight, pagePtr->psTop);
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_Pdf_Finish --
 *
 *      Writes the finish of the PDF file to the buffer.  This includes the
 *      Page Resources, Fonts, XObjects, Patterns, ExtGSStates, and
 *      ColorSpaces.  Finally both the XRef table and trailer are written.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Pdf_Finish(Pdf *pdfPtr)
{
    char date[200];             /* Holds the date string from strftime() */
    const char *version;
    int i, id, offset;
    struct tm *tmPtr;
    time_t ticks;
    
    /* Page resources: Always object 6 */
    WritePageResources(pdfPtr);
    WriteFonts(pdfPtr);
    WriteXObjects(pdfPtr);
    WritePatterns(pdfPtr);
    WriteExtGStates(pdfPtr);
    WriteColorSpaces(pdfPtr);

    ticks = time((time_t *) NULL);
    tmPtr = gmtime(&ticks);
    strftime(date, 200, "D:%Y%m%d%H%M%SZ", tmPtr);
    version = Tcl_GetVar(pdfPtr->interp, "blt_version", TCL_GLOBAL_ONLY);
    if (version == NULL) {
        version = "???";
    }
    
    id = Blt_Pdf_NextObjectId(pdfPtr);
    Blt_Pdf_Format(pdfPtr, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Creator (?)\n"
                   "  /Producer (BLT %s %s)\n"
                   "  /CreationDate (%s)\n"
                   ">>\n"
                   "endobj\n\n",
                   id, version, pdfPtr->producer, date);

    /* XRef table */
    offset = Blt_Pdf_Offset(pdfPtr);
    Blt_Pdf_Format(pdfPtr,
                   "xref\n"
                   "0 %d\n"
                   "0000000000 65535 f \n",
                   pdfPtr->numObjects + 1);
    for (i = 0; i < pdfPtr->numObjects; i++) {
        Blt_Pdf_Format(pdfPtr,
                       "%010ld 00000 n \n", 
                       pdfPtr->xref[i]);
    }

    /* Trailer */
    Blt_Pdf_Format(pdfPtr, 
                   "\n"
                   "trailer\n"
                   "<<\n"
                   "  /Size %d\n"
                   "  /Root 1 0 R\n"
                   "  /Info %d 0 R\n"
                   ">>\n"
                   "\n"
                   "startxref\n"
                   "%d\n"
                   "%%%%EOF\n",
                   pdfPtr->numObjects + 1, pdfPtr->numObjects, offset);
}
