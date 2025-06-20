/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltPdf.h --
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

#ifndef _BLT_PDF_H
#define _BLT_PDF_H

#include "bltPage.h"

typedef struct _Blt_Pdf *Blt_Pdf;

BLT_EXTERN void Blt_Pdf_Append(Blt_Pdf pdf, const char *string);

BLT_EXTERN void Blt_Pdf_AppendBytes(Blt_Pdf pdf, const char *bytes, int length);

BLT_EXTERN Blt_Pdf Blt_Pdf_Create(Tcl_Interp *interp, const char *producer,
        Page *pagePtr, Blt_DBuffer dbuffer);

BLT_EXTERN void Blt_Pdf_Destroy(Blt_Pdf pdf);

BLT_EXTERN void Blt_Pdf_Finish(Blt_Pdf pdf);

BLT_EXTERN void Blt_Pdf_Format(Blt_Pdf pdf, const char *fmt, ...);

BLT_EXTERN ClientData Blt_Pdf_GetClientData(Blt_Pdf pdf);

BLT_EXTERN int Blt_Pdf_GetColorSpace(Blt_Pdf pdf, const char *ident);

BLT_EXTERN Blt_DBuffer Blt_Pdf_GetDBuffer(Blt_Pdf pdf);

BLT_EXTERN Page *Blt_Pdf_GetPage(Blt_Pdf pdf);

BLT_EXTERN char *Blt_Pdf_GetScratchBuffer(Blt_Pdf pdf);

BLT_EXTERN const char *Blt_Pdf_GetString(Blt_Pdf pdf);

BLT_EXTERN const char *Blt_Pdf_GetValue(Blt_Pdf pdf, int *lengthPtr);

BLT_EXTERN void Blt_Pdf_Line(Blt_Pdf pdf, double x1, double y1, double x2,
        double y2);

BLT_EXTERN int Blt_Pdf_NextObjectId(Blt_Pdf pdf);

BLT_EXTERN int Blt_Pdf_Offset(Blt_Pdf pdf);

BLT_EXTERN void Blt_Pdf_Polygon(Blt_Pdf pdf, int n, Point2d *points);

BLT_EXTERN void Blt_Pdf_Polyline(Blt_Pdf pdf, int n, Point2d *points);

BLT_EXTERN void Blt_Pdf_PolylineFromXPoints(Blt_Pdf pdf, int n, XPoint *points);

BLT_EXTERN void Blt_Pdf_Rectangle(Blt_Pdf pdf, int x, int y, int w, int h);

BLT_EXTERN void Blt_Pdf_Rectangle2(Blt_Pdf pdf, double x1, double y1, double x2,
        double y2);

BLT_EXTERN int Blt_Pdf_SaveFile(Tcl_Interp *interp, Blt_Pdf pdf, 
        const char *fileName);

BLT_EXTERN void Blt_Pdf_SetClientData(Blt_Pdf pdf, ClientData clientData);

BLT_EXTERN void Blt_Pdf_SetPage(Blt_Pdf pdf, Page *pagePtr);

BLT_EXTERN void Blt_Pdf_SetPrinting(Blt_Pdf pdf, int value);

BLT_EXTERN void Blt_Pdf_SetStreamFinish(Blt_Pdf pdf);

BLT_EXTERN void Blt_Pdf_SetStreamStart(Blt_Pdf pdf);

BLT_EXTERN void Blt_Pdf_Start(Blt_Pdf pdf);

BLT_EXTERN int Blt_Pdf_StreamLength(Blt_Pdf pdf);

#ifdef _TK

#include "bltText.h"

BLT_EXTERN int Blt_Pdf_ComputePageLayout(Page *pagePtr, Tk_Window tkwin,
        int sw, int sh);

BLT_EXTERN void Blt_Pdf_Draw3DRectangle(Blt_Pdf pdf, Tk_3DBorder border, 
        double x, double y, int width, int height, int borderWidth, int relief);

BLT_EXTERN void Blt_Pdf_DrawCircle(Blt_Pdf pdf, double cx, double cy, double r);

BLT_EXTERN void Blt_Pdf_DrawLine(Blt_Pdf pdf, double x1, double y1, double x2,
        double y2);

BLT_EXTERN void Blt_Pdf_DrawOval(Blt_Pdf pdf, double cx, double cy, double w,
        double h);


BLT_EXTERN void Blt_Pdf_DrawPolyline(Blt_Pdf pdf, int n, Point2d *points);

BLT_EXTERN void Blt_Pdf_DrawSegments2d(Blt_Pdf pdf, int n, Segment2d *segments);

BLT_EXTERN void Blt_Pdf_DrawText(Blt_Pdf pdf, const char *string, 
        TextStyle *attrPtr, double x, double y);

BLT_EXTERN void Blt_Pdf_Fill3DRectangle(Blt_Pdf pdf, Tk_3DBorder border,
        double x, double y, int width, int height, int borderWidth, int relief);

BLT_EXTERN void Blt_Pdf_FillCircle(Blt_Pdf pdf, double cx, double cy, double r);

BLT_EXTERN void Blt_Pdf_FillOval(Blt_Pdf pdf, double cx, double cy, double w,
        double h);

BLT_EXTERN int Blt_Pdf_GetImageFlags(Blt_Pdf pdf, Tk_Image tkImage);

BLT_EXTERN int Blt_Pdf_GetImageId(Blt_Pdf pdf, Tk_Image tkImage);

#ifdef _BLT_PICTURE_H
BLT_EXTERN int Blt_Pdf_GetPicture(Blt_Pdf pdf, Blt_Picture picture);
#endif

BLT_EXTERN int Blt_Pdf_GetTkImage(Blt_Pdf pdf, Tk_Image tkImage);

BLT_EXTERN void Blt_Pdf_SetClearBackground(Blt_Pdf pdf);

BLT_EXTERN void Blt_Pdf_SetFillColor(Blt_Pdf pdf, XColor *colorPtr);

BLT_EXTERN void Blt_Pdf_SetStipple(Blt_Pdf pdf, Display *display, Pixmap bitmap,
        XColor *colorPtr);

BLT_EXTERN void Blt_Pdf_SetStrokeColor(Blt_Pdf pdf, XColor *colorPtr);

BLT_EXTERN void Blt_Pdf_FillPolygon(Blt_Pdf pdf, int n, Point2d *points);

BLT_EXTERN void Blt_Pdf_XFillRectangle(Blt_Pdf pdf, double x, double y,
        double w, double h);

BLT_EXTERN void Blt_Pdf_XFillRectangles(Blt_Pdf pdf, int n, XRectangle *rects);

BLT_EXTERN void Blt_Pdf_XSetCapStyle(Blt_Pdf pdf, int capStyle);

BLT_EXTERN void Blt_Pdf_XSetDashes(Blt_Pdf pdf, Blt_Dashes *dashesPtr);

BLT_EXTERN void Blt_Pdf_XSetFont(Blt_Pdf pdf, Blt_Font font);

BLT_EXTERN void Blt_Pdf_XSetJoinStyle(Blt_Pdf pdf, int joinStyle);

BLT_EXTERN void Blt_Pdf_XSetLineAttributes(Blt_Pdf pdf, XColor *colorPtr,
        int lineWidth, Blt_Dashes *dashesPtr, int capStyle, int joinStyle);

BLT_EXTERN void Blt_Pdf_XSetLineWidth(Blt_Pdf pdf, int lineWidth);

#endif /* _TK */

#endif /* BLT_PDF_H */
