/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltSvg.h --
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

#ifndef _BLT_SVG_H
#define _BLT_SVG_H

#include "bltPage.h"

typedef struct _Blt_Svg *Blt_Svg;

/* Conversions to/from 72/300 dpi */
#define PICA_TO_SVG_DEVICE          4.16666666666667
#define SVG_DEVICE_TO_PICA          0.24

BLT_EXTERN void Blt_Svg_SetInterpResult(Blt_Svg svg, Tcl_Interp *interp);

BLT_EXTERN int Blt_Svg_NextId(Blt_Svg svg);

BLT_EXTERN void Blt_Svg_ClipRectangle(Blt_Svg svg, const char *clipId,
        double x, double y, double w, double h);

BLT_EXTERN void Blt_Svg_Polygon(Blt_Svg svg, int n, Point2d *points);

BLT_EXTERN void Blt_Svg_Circle(Blt_Svg svg, double x, double y, double r);

BLT_EXTERN void Blt_Svg_Oval(Blt_Svg svg, double x, double y, double w,
        double h);

BLT_EXTERN void Blt_Svg_Line(Blt_Svg svg, double x1, double y1, double x2,
        double y2);

BLT_EXTERN void Blt_Svg_Rectangle(Blt_Svg svg, double x, double y, double w,
        double h);

BLT_EXTERN void Blt_Svg_RectangleUsingCorners(Blt_Svg svg, double x1,
        double y1, double x2, double y2);


BLT_EXTERN Blt_Svg Blt_Svg_Create(Tcl_Interp *interp, SvgPage *pagePtr);

BLT_EXTERN void Blt_Svg_SetPage(Blt_Svg svg, SvgPage *pagePtr);

BLT_EXTERN void Blt_Svg_Destroy(Blt_Svg svg);

/* Used in bltGrSvg.c to get output */
BLT_EXTERN const char *Blt_Svg_GetValue(Blt_Svg svg, int *lengthPtr);

BLT_EXTERN void Blt_Svg_Append(Blt_Svg svg, const char *string);

BLT_EXTERN void Blt_Svg_AppendBytes(Blt_Svg svg, const char *string, int numBytes);

BLT_EXTERN void Blt_Svg_Format(Blt_Svg svg, const char *fmt, ...);

#ifdef _BLT_PICTURE_H
BLT_EXTERN void Blt_Svg_DrawPicture(Blt_Svg svg, Blt_Picture picture);
#endif

BLT_EXTERN ClientData Blt_Svg_GetClientData(Blt_Svg svg);
BLT_EXTERN void Blt_Svg_SetClientData(Blt_Svg svg, ClientData clientData);

BLT_EXTERN void Blt_Svg_AttributeAppend(Blt_Svg svg, const char *string);

BLT_EXTERN void Blt_Svg_FormatAttribute(Blt_Svg svg, const char *fmt, ...);

BLT_EXTERN const char *Blt_Svg_GetAttributes(Blt_Svg svg);

BLT_EXTERN void Blt_Svg_ResetAttributes(Blt_Svg svg);

BLT_EXTERN void Blt_Svg_SetLineWidth(Blt_Svg svg, double lineWidth);
BLT_EXTERN void Blt_Svg_SetDashes(Blt_Svg svg, int dash);

#ifdef _TK

#include "bltFont.h"
#include "bltText.h"

BLT_EXTERN void Blt_Svg_XSetLineWidth(Blt_Svg svg, int lineWidth);

BLT_EXTERN void Blt_Svg_XSetBackground(Blt_Svg svg, XColor *colorPtr);

BLT_EXTERN void Blt_Svg_XSetBitmapData(Blt_Svg svg, Display *display, 
        Pixmap bitmap, int width, int height);

BLT_EXTERN void Blt_Svg_XSetForeground(Blt_Svg svg, XColor *colorPtr);

BLT_EXTERN void Blt_Svg_XSetFont(Blt_Svg svg, Blt_Font font);

BLT_EXTERN void Blt_Svg_XSetDashes(Blt_Svg svg, Blt_Dashes *dashesPtr);

BLT_EXTERN void Blt_Svg_XSetLineAttributes(Blt_Svg svg, XColor *colorPtr,
        int lineWidth, Blt_Dashes *dashesPtr, int casvgtyle, int joinStyle);

BLT_EXTERN void Blt_Svg_SetStipple(Blt_Svg svg, Display *display, Pixmap bitmap,
        double x, double y, double w, double h);

BLT_EXTERN void Blt_Svg_Polyline(Blt_Svg svg, int n, Point2d *points);

BLT_EXTERN void Blt_Svg_DrawSegments2d(Blt_Svg svg, int n, Segment2d *segments);

BLT_EXTERN void Blt_Svg_Draw3DRectangle(Blt_Svg svg, Tk_3DBorder border, 
        double x, double y, double w, double h, int borderWidth, int relief);

BLT_EXTERN void Blt_Svg_Fill3DRectangle(Blt_Svg svg, Tk_3DBorder border, double x,
         double y, double w, double h, int borderWidth, int relief);

BLT_EXTERN void Blt_Svg_XFillRectangles(Blt_Svg svg, int n, XRectangle *rects);

BLT_EXTERN void Blt_Svg_DrawText(Blt_Svg svg, const char *string, 
        TextStyle *attrPtr, double x, double y);

BLT_EXTERN void Blt_Svg_XSetCapStyle(Blt_Svg svg, int capStyle);

BLT_EXTERN void Blt_Svg_XSetJoinStyle(Blt_Svg svg, int joinStyle);

BLT_EXTERN void Blt_Svg_SetStrokeColor(Blt_Svg svg, XColor *colorPtr);
BLT_EXTERN void Blt_Svg_SetFillColor(Blt_Svg svg, XColor *colorPtr);

BLT_EXTERN const char *Blt_Svg_PixelToSvg(Blt_Svg svg, Blt_Pixel *p);

BLT_EXTERN void Blt_Svg_XFillRectangle(Blt_Svg svg, int x, int y, int w, int h);
BLT_EXTERN void Blt_Svg_XDrawRectangle(Blt_Svg svg, int x, int y, int w, int h);

#endif /* _TK */

#endif /* BLT_SVG_H */
