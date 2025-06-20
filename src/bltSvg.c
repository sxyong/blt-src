
/*
 * bltSvg.c --
 *
 * This module implements general SVG conversion routines.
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
#include "bltPictFmts.h"
#include "bltSvgInt.h"
#include "bltAfm.h"
#include "tkIntBorder.h"
#include "tkDisplay.h"
#include "tkFont.h"

#define PS_MAXPATH      1500            /* Maximum number of components in
                                         * a SVG (level 1) path. */

typedef struct _Blt_Picture Pict;


int
Blt_Svg_NextId(Svg *svgPtr)
{
    return svgPtr->nextId++;
}

void 
Blt_Svg_SetPage(Svg *svgPtr, SvgPage *pagePtr)
{
    svgPtr->pagePtr = pagePtr;
}

const char *
Blt_Svg_GetValue(Svg *svgPtr, int *lengthPtr)
{
    *lengthPtr = Blt_DBuffer_Length(svgPtr->dbuffer);
    return (const char *)Blt_DBuffer_Bytes(svgPtr->dbuffer);
}

void
Blt_Svg_SetInterpResult(Svg *svgPtr, Tcl_Interp *interp)
{
    Tcl_SetObjResult(interp, Blt_DBuffer_StringObj(svgPtr->dbuffer));
}

ClientData
Blt_Svg_GetClientData(Svg *svgPtr)
{
    return svgPtr->clientData;
}

void
Blt_Svg_SetClientData(Svg *svgPtr, ClientData clientData)
{
    svgPtr->clientData = clientData;
}

INLINE static char *
GetScratchBuffer(Svg *svgPtr)
{
    return svgPtr->scratchArr;
}

void
Blt_Svg_AppendBytes(Svg *svgPtr, const char *bytes, int length)
{
    Blt_DBuffer_AppendString(svgPtr->dbuffer, bytes, length);
}

void
Blt_Svg_Append(Svg *svgPtr, const char *string)
{
    Blt_Svg_AppendBytes(svgPtr, string, -1);
}

void
Blt_Svg_Format(Svg *svgPtr, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vsnprintf(svgPtr->scratchArr, POSTSCRIPT_BUFSIZ, fmt, args);
    va_end(args);
    Blt_Svg_AppendBytes(svgPtr, svgPtr->scratchArr, -1);
}

void
Blt_Svg_AttributeAppend(Svg *svgPtr, const char *string)
{
    Blt_DBuffer_AppendString(svgPtr->attrBuffer, string, -1);
}

void
Blt_Svg_FormatAttribute(Svg *svgPtr, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vsnprintf(svgPtr->scratchArr, POSTSCRIPT_BUFSIZ, fmt, args);
    va_end(args);
    Blt_DBuffer_AppendString(svgPtr->attrBuffer, svgPtr->scratchArr, -1);
}

const char *
Blt_Svg_GetAttributes(Svg *svgPtr)
{
    return Blt_DBuffer_String(svgPtr->attrBuffer);
}

void
Blt_Svg_ResetAttributes(Svg *svgPtr)
{
    Blt_DBuffer_SetLength(svgPtr->attrBuffer, 0);
}

/*
 *---------------------------------------------------------------------------
 *
 * XColorToSvg --
 *
 *      Convert the a XColor (from its RGB values) to a SVG command.
 *      If a Tk color map variable exists, it will be consulted for a
 *      SVG translation based upon the color name.
 *
 *      Masvg an X color intensity (0 to 2^16-1) to a floating point value
 *      [0..1].  Many versions of Tk don't properly handle the the lower 8
 *      bits of the color intensity, so we can only consider the upper 8
 *      bits.
 *
 * Results:
 *      The string representing the color mode is returned.
 *
 *---------------------------------------------------------------------------
 */
const char *
Blt_Svg_PixelToSvg(Blt_Svg svg, Blt_Pixel *p)
{
    static char string[20];

    sprintf(string, "#%02x%02x%02x", p->Red, p->Green, p->Blue);
    return string;
}

/*
 *---------------------------------------------------------------------------
 *
 * XColorToSvg --
 *
 *      Convert the a XColor (from its RGB values) to a SVG command.
 *      If a Tk color map variable exists, it will be consulted for a
 *      SVG translation based upon the color name.
 *
 *      Masvg an X color intensity (0 to 2^16-1) to a floating point value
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
XColorToSvg(XColor *colorPtr)
{
    static char string[20];
    /* 
     * Shift off the lower byte before dividing because some versions of Tk
     * don't fill the lower byte correctly.
     */
    sprintf(string, "#%02x%02x%02x",
	    (unsigned int)(colorPtr->red / 257),
	    (unsigned int)(colorPtr->green / 257),
	    (unsigned int)(colorPtr->blue / 257));
    return string;
}

void
Blt_Svg_SetStrokeColor(Blt_Svg svg, XColor *colorPtr)
{
    const char *color;
    
    if (colorPtr == NULL) {
	color = "none";
    } else {
	color = XColorToSvg(colorPtr);
    }
    Blt_Svg_FormatAttribute(svg, "  stroke=\"%s\"\n", color);
}
    
void
Blt_Svg_SetFillColor(Blt_Svg svg, XColor *colorPtr)
{
    const char *color;

    if (colorPtr == NULL) {
	color = "none";
    } else {
	color = XColorToSvg(colorPtr);
    }
    Blt_Svg_FormatAttribute(svg, "  fill=\"%s\"\n", color);
}
    
void
Blt_Svg_XSetForeground(Blt_Svg svg, XColor *colorPtr)
{
    const char *color;

    if (colorPtr == NULL) {
	color = "none";
    } else {
	color = XColorToSvg(colorPtr);
    }
    Blt_Svg_FormatAttribute(svg, "  stroke=\"%s\"\n", color);
}
    
void
Blt_Svg_XSetBackground(Blt_Svg svg, XColor *colorPtr)
{
    const char *color;
    
    if (colorPtr == NULL) {
	color = "none";
    } else {
	color = XColorToSvg(colorPtr);
    }
    Blt_Svg_FormatAttribute(svg, "  fill=\"%s\"\n", color);
}
    

/*
 *---------------------------------------------------------------------------
 *
 * ReverseBits --
 *
 *      Convert a byte from a X image into SVG image order.  This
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
 * Blt_Svg_XSetBitmapData --
 *
 *      Output a SVG image string of the given bitmap image.  It is
 *      assumed the image is one bit deep and a zero value indicates an
 *      off-pixel.  To convert to SVG, the bits need to be reversed
 *      from the X11 image order.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The SVG image string is appended.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Svg_XSetBitmapData(
    Svg *svgPtr,
    Display *display,
    Pixmap bitmap,
    int width, int height)
{
    int x, y, bitPos;
    unsigned long pixel;
    int byteCount;
    char string[10];
    unsigned char *srcBits;
    int bytesPerRow;

    srcBits = Blt_GetBitmapData(display, bitmap, width, height, &bytesPerRow);
    if (srcBits == NULL) {
        OutputDebugString("Can't get bitmap data");
        return;
    }
    Blt_Svg_Append(svgPtr, "\t<");
    byteCount = bitPos = 0;             /* Suppress compiler warning */
    for (y = height - 1; y >= 0; y--) {
        unsigned char byte;
        unsigned char *srcPtr;

        srcPtr = srcBits + (bytesPerRow * y);
        byte = 0;
        for (x = 0; x < width; x++) {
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
                    string[3] = '\t';
                    string[4] = '\0';
                    byteCount = 0;
                }
                Blt_Svg_Append(svgPtr, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            string[2] = '\0';
            Blt_Svg_Append(svgPtr, string);
            byteCount++;
        }
    }                           /* y */
    Blt_Free(srcBits);
    Blt_Svg_Append(svgPtr, ">\n");
}

#else

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Svg_XSetBitmapData --
 *
 *      Output a SVG image string of the given bitmap image.  It is
 *      assumed the image is one bit deep and a zero value indicates an
 *      off-pixel.  To convert to SVG, the bits need to be reversed
 *      from the X11 image order.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The SVG image string is appended to interp->result.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Svg_XSetBitmapData(Blt_Svg svg, Display *display, Pixmap bitmap, int w, int h)
{
    XImage *imagePtr;
    int byteCount;
    int y, bitPos;

    imagePtr = XGetImage(display, bitmap, 0, 0, w, h, 1, ZPixmap);
    Blt_Svg_Append(svg, "       <");
    byteCount = bitPos = 0;     /* Suppress compiler warning */
    for (y = 0; y < h; y++) {
        unsigned char byte;
        char string[10];
        int x;

        byte = 0;
        for (x = 0; x < w; x++) {
            unsigned long pixel;

            pixel = XGetPixel(imagePtr, x, y);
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
                    string[3] = '\t';
                    string[4] = '\0';
                    byteCount = 0;
                }
                Blt_Svg_Append(svg, string);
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
            Blt_Svg_Append(svg, string);
        }
    }                           /* y */
    Blt_Svg_Append(svg, ">\n");
    XDestroyImage(imagePtr);
}

#endif /* WIN32 */


/*
 *---------------------------------------------------------------------------
 * Routines to convert X drawing functions to SVG commands.
 *---------------------------------------------------------------------------
 */

void
Blt_Svg_XSetCapStyle(Blt_Svg svg, int capStyle)
{
    static const char *capStyles[] = {
	"butt",				/* CapNotLast */
	"butt",				/* CapButt */
	"round",			/* CapRound */
	"square"			/* CapProjecting */
    };
    Blt_Svg_FormatAttribute(svg, "  stroke-linecap=\"%s\"\n",
	capStyles[capStyle]);
}

void
Blt_Svg_XSetJoinStyle(Blt_Svg svg, int joinStyle)
{
    static const char *joinStyles[] = {
	"miter",			/* JoinMiter */
	"round",			/* JoinRound */
	"bevel"				/* JoinBevel */
    };
    Blt_Svg_FormatAttribute(svg, "  stroke-linejoin=\"%s\"\n",
	joinStyles[joinStyle]);
}

void
Blt_Svg_XSetLineWidth(Blt_Svg svg, int lineWidth)
{
    if (lineWidth < 1) {
        lineWidth = 1;
    }
    Blt_Svg_FormatAttribute(svg, "  stroke-width=\"%d\"\n", lineWidth);
}

void
Blt_Svg_XSetDashes(Blt_Svg svg, Blt_Dashes *dashesPtr)
{

    Blt_Svg_AttributeAppend(svg, "  stroke-dasharray=\"");
    if (dashesPtr != NULL) {
        unsigned char *p;

        for (p = dashesPtr->values; *p != 0; p++) {
            unsigned int value;

            value = (unsigned int)*p;
            if (value == 0) {
                break;
            }
            Blt_Svg_FormatAttribute(svg, " %d", value);
        }
    }
    Blt_Svg_AttributeAppend(svg, "\"\n");
}

void
Blt_Svg_SetDashes(Blt_Svg svg, int dash)
{

    Blt_Svg_FormatAttribute(svg, "  stroke-dasharray=\"%d\"\n", dash);
}

void
Blt_Svg_XSetLineAttributes(Blt_Svg svg, XColor *colorPtr, int lineWidth,
    Blt_Dashes *dashesPtr, int capStyle, int joinStyle)
{
    Blt_Svg_XSetJoinStyle(svg, joinStyle);
    Blt_Svg_XSetCapStyle(svg, capStyle);
    Blt_Svg_XSetForeground(svg, colorPtr);
    Blt_Svg_XSetLineWidth(svg, lineWidth);
    Blt_Svg_XSetDashes(svg, dashesPtr);
}

void
Blt_Svg_ClipRectangle(Blt_Svg svg, const char *clipId, double x, double y,
			 double w, double h)
{
    Blt_Svg_Format(svg,
		   "<defs>\n"
		   "  <clipPath id=\"%s\">\n"
		   "    <rect x=\"%g\" y=\"%g\" width=\"%g\" height=\"%g\"/>\n"
		   "  </clipPath>\n"
		   "</defs>\n",
		   clipId, x, y, w, h);
}

void
Blt_Svg_RectangleUsingCorners(Blt_Svg svg, double x1, double y1, double x2,
			      double y2)
{
    Blt_Svg_Format(svg,
		   "<rect\n"
		   "  x=\"%g\" y=\"%g\" width=\"%g\" height=\"%g\"\n"
		   "%s/>\n",
		   x1, y1, x2-x1, y2-y1,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

void
Blt_Svg_XFillRectangle(Blt_Svg svg, int x, int y, int w, int h)
{
    Blt_Svg_Format(svg,
		   "<rect\n"
		   "  x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\"\n"
		   "%s/>\n",
		   x, y, w, h,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

void
Blt_Svg_XDrawRectangle(Blt_Svg svg, int x, int y, int w, int h)
{
    Blt_Svg_Format(svg,
		   "<rect\n"
		   "  x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\"\n"
		   "%s/>\n",
		   x, y, w, h,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}


void
Blt_Svg_Rectangle(Blt_Svg svg, double x, double y, double w, double h)
{
    Blt_Svg_Format(svg,
		   "<rect\n"
		   "  x=\"%g\" y=\"%g\" width=\"%g\" height=\"%g\"\n"
		   "%s/>\n",
		   x, y, w, h,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

void
Blt_Svg_Polyline(Blt_Svg svg, int n, Point2d *points)
{
    int i;

    if (n == 0) {
	return;
    }
    Blt_Svg_Format(svg,
		   "<path \n"
		   "  d=\"\n"
		   "M %g %g",
		   points[0].x, points[0].y);
    for (i = 1; i < n; i++) {
        Blt_Svg_Format(svg,
		       "\nL %g %g",
		       points[i].x, points[i].y);
    }
    Blt_Svg_FormatAttribute(svg, "  fill=\"none\"\n");
    Blt_Svg_Format(svg,
		   "\"\n"
		   "%s/>\n",
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);

}

void
Blt_Svg_Polygon(Blt_Svg svg, int n, Point2d *points)
{
    int i;

    Blt_Svg_Append(svg,
		   "<polygon \n"
		   "  points=\"");
    for (i = 0; i < n; i++) {
	Blt_Svg_Format(svg, "\n%g %g", points[i].x, points[i].y);
    }
    Blt_Svg_Format(svg,
		   "\"\n"
		   "%s/>\n",
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

/* 
 * Blt_Svg_Circle --
 *
 *	Draws a circle with a given radius.
 *	X-Y coordinate is the center of the circle.
 */
void
Blt_Svg_Circle(Blt_Svg svg, double x, double y, double r)
{
    Blt_Svg_Format(svg,
		   "<circle \n"
		   "  cx=\"%g\" cy=\"%g\" r=\"%g\"\n"
		   "%s/>\n",
		   x, y, r,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

/* 
 * Blt_Svg_Oval --
 *
 *	Draws an axis-aligned oval with a given width and height.
 *	X-Y coordinate is the center of the oval.
 */
void
Blt_Svg_Oval(Blt_Svg svg, double x, double y, double w, double h)
{
    Blt_Svg_Format(svg,
		   "<ellipse \n"
		   "  cx=\"%g\" cy=\"%g\" rx=\"%g\" ry=\"%g\"\n"
		   "%s/>\n",
		   x, y, w * 0.5, h * 0.5,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

/* Used by graph margins. */
void
Blt_Svg_XFillRectangles(Blt_Svg svg, int numRectangles, XRectangle *rectangles)
{
    XRectangle *rp, *rend;

    for (rp = rectangles, rend = rp + numRectangles; rp < rend; rp++) {
	Blt_Svg_Format(svg,
		   "<rect\n"
		   "  x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\"\n"
		   "%s/>\n",
		   rp->x, rp->y, rp->width, rp->height,
		   Blt_Svg_GetAttributes(svg));
    }
    Blt_Svg_ResetAttributes(svg);
}

#ifndef TK_RELIEF_SOLID
#define TK_RELIEF_SOLID         -1      /* Set the an impossible value. */
#endif /* TK_RELIEF_SOLID */

/* Used in barchart, legend */
void
Blt_Svg_Draw3DRectangle(
    Blt_Svg svg,
    Tk_3DBorder border,         /* Token for border to draw. */
    double x, double y,         /* Coordinates of rectangle */
    double w, double h,         /* Region to be drawn. */
    int bw,                     /* Desired width for border, in pixels. */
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
    double twiceWidth = (bw * 2);

    if ((w < twiceWidth) || (h < twiceWidth)) {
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
        double halfWidth, insideOffset;

        halfWidth = bw * 0.5;
        insideOffset = bw - halfWidth;
        Blt_Svg_Draw3DRectangle(svg, border, x, y, w, h, halfWidth, 
            (relief == TK_RELIEF_GROOVE) ? TK_RELIEF_SUNKEN : TK_RELIEF_RAISED);
        Blt_Svg_Draw3DRectangle(svg, border, x + insideOffset, y + insideOffset, 
            w - insideOffset * 2, h - insideOffset * 2, halfWidth,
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
    Blt_Svg_XSetBackground(svg, bottomPtr);
    Blt_Svg_XFillRectangle(svg, x, y + h - bw, w, bw);
    Blt_Svg_XSetBackground(svg, bottomPtr);
    Blt_Svg_XFillRectangle(svg, x + w - bw, y, bw, h);

    Blt_Svg_Format(svg,
		   "<!-- 3D rectangle: x=%g y=%g bw=%d w=%g h=%g -->\n",
		   x, y, bw, w, h);

    points[0].x = points[1].x = points[6].x = x;
    points[0].y = points[6].y = y + h;
    points[1].y = points[2].y = y;
    points[2].x = x + w;
    points[3].x = x + w - bw;
    points[3].y = points[4].y = y + bw;
    points[4].x = points[5].x = x + bw;
    points[5].y = y + h - bw;
    if (relief != TK_RELIEF_FLAT) {
        Blt_Svg_XSetBackground(svg, topPtr);
    } else {
	Blt_Svg_XSetBackground(svg, bottomPtr);
    }
    Blt_Svg_Polygon(svg, 7, points);
}

/* Use in axis and legend. */
void
Blt_Svg_Fill3DRectangle(Blt_Svg svg,
    Tk_3DBorder border,         /* Token for border to draw. */
    double x, double y,         /* Coordinates of top-left of border area */
    double w, double h,         /* Dimension of border to be drawn. */
    int bw,                     /* Desired width for border, in pixels. */
    int relief)                 /* Should be either TK_RELIEF_RAISED or
                                 * TK_RELIEF_SUNKEN; indicates position of
                                 * interior of window relative to
                                 * exterior. */
{
    TkBorder *borderPtr = (TkBorder *) border;

    Blt_Svg_XSetBackground(svg, borderPtr->bgColor);
    Blt_Svg_Rectangle(svg, x, y, w, h);
    Blt_Svg_Draw3DRectangle(svg, border, x, y, w, h, bw, relief);
}


static int
WeightToSvg(const char *string)
{
    char c;
    int weight;
	
    c = string[0];
    if ((c == 'b') && (strcmp(string, "black") == 0)) {
	weight = 800;			/* 210 */
    } else if ((c == 'b') && (strcmp(string, "bold") == 0)) {
	weight = 700;			/* 200 */
    } else if ((c == 'd') && (strcmp(string, "demibold") == 0)) {
	weight = 600;			/* 180 */
    } else if ((c == 'd') && (strcmp(string, "demilight") == 0)) {
	weight = 700;			/* 55 */
    } else if ((c == 's') && (strcmp(string, "semilight") == 0)) {
	weight = 700;			/* 55 */
    } else if ((c == 'e') && (strcmp(string, "extrablack") == 0)) {
	weight = 900;			/* 215 */
    } else if ((c == 'e') && (strcmp(string, "extralight") == 0)) {
	weight = 200;			/* 40 */
    } else if ((c == 'l') && (strcmp(string, "light") == 0)) {
	weight = 300;			/* 50 */
    } else if ((c == 'm') && (strcmp(string, "medium") == 0)) {
	weight = 500;			/* 100 */
    } else if ((c == 'n') && (strcmp(string, "normal") == 0)) {
	weight = 400;			/* 80 */
    } else if ((c == 'r') && (strcmp(string, "regular") == 0)) {
	weight = 400;			/* 80 */
    } else if ((c == 't') && (strcmp(string, "thin") == 0)) {
	weight = 100;			/* 0 */
    } else {
	weight = 400;
    }
    return weight;
}

static const char *
SlantToSvg(const char *string)
{
    char c;
    
    c = string[0];
    if ((c == 'r') && (strcmp(string, "roman") == 0)) {
	string = "normal";
    } else if ((c == 'i') && (strcmp(string, "italic") == 0)) {
	string = "italic";
    } else if ((c == 'o') && (strcmp(string, "oblique") == 0)) {
	string = "oblique";
    } else {
	string = "normal";
    }
    return string;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Svg_XSetFont --
 *
 *      Map the Tk font to a SVG font and point size.
 *
 *      If a TCL array variable was specified, each element should be
 *      indexed by the X11 font name and contain a list of 1-2 elements;
 *      the SVG font name and the desired point size.  The point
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
 *      SVG commands are output to change the type and the point
 *      size of the current font.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Svg_XSetFont(Svg *svgPtr, Blt_Font font) 
{
    const char *family, *slant, *weight;

#ifdef notdef
    /* Use the font variable information if it exists. */
    if ((svgPtr->pagePtr != NULL) && (svgPtr->pagePtr->fontVarName != NULL)) {
        Tcl_Obj *valueObjPtr;
	Tcl_Interp *interp = svgPtr->interp;

        valueObjPtr = Tcl_GetVar2Ex(interp, svgPtr->pagePtr->fontVarName, 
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
            Blt_Svg_FormatAttribute(svgPtr,
				    "  font-family=\"%s\"\n"
				    "  font-size=\"%g\"\n",
				    fontName, pointSize);
            return;
        }
        /*FallThru*/
    }
#endif
    /*
     * Check to see if it's a Postscript font. 
     */
    family = Blt_Afm_GetPostscriptFamily(Blt_Font_Family(font));
    if (family == NULL) {
	family = Blt_Font_Family(font);
    }
    slant = Blt_Font_Slant(font);
    weight = Blt_Font_Weight(font);
    Blt_Svg_FormatAttribute(svgPtr,
			    "  font-family=\"%s\"\n"
			    "  font-weight=\"%d\"\n"
			    "  font-style=\"%s\"\n"
			    "  font-size=\"%g\"\n",
			    family,
			    WeightToSvg(weight),
			    SlantToSvg(slant),
			    Blt_Font_PixelSize(font));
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
            Blt_Svg_Format(svg,
			   "<tspan x=\"%g\" y=\"%g\" textLength=\"%d\">",
                           fragPtr->x, fragPtr->y, fragPtr->w);
            Blt_Svg_AppendBytes(svg, fragPtr->text, fragPtr->numBytes);
            Blt_Svg_Format(svg, "</tspan>\n");
        }
    }
    Blt_Svg_Format(svg, "</text>\n");
}  

void
Blt_Svg_SetLineWidth(Blt_Svg svg, double lineWidth)
{
    Blt_Svg_FormatAttribute(svg, "  stroke-width=\"%g\"\n", lineWidth);
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_Svg_DrawText --
 *
 *      Output SVG commands to print a text string. The string may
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
Blt_Svg_DrawText(
    Blt_Svg svg,
    const char *string,                 /* String to convert to
                                         * SVG */
    TextStyle *tsPtr,                   /* Text attribute information */
    double x, double y)                 /* Window coordinates where to
                                         * print text */
{
    TextLayout *layoutPtr;
    Point2d p;
    float angle;
    double rw, rh, iw, ih;
    Point2d center;
    
    if ((string == NULL) || (*string == '\0')) { /* Empty string, do nothing */
        return;
    }
    layoutPtr = Blt_Ts_CreateLayout(string, -1, tsPtr);
    iw = layoutPtr->width;
    ih = layoutPtr->height;
    angle = FMOD(tsPtr->angle, (double)360.0);
    Blt_GetBoundingBox(iw, ih, angle, &rw, &rh, NULL);
    p = Blt_AnchorPoint(x, y, rw, rh, tsPtr->anchor);

    /* Get center of the rotated text. */
    center.x = p.x + (rw * 0.5);
    center.y = p.y + (rh * 0.5);

#ifdef notdef
    /* Debug rectangle */
    Blt_Svg_SetStrokeColor(svg, tsPtr->color);
    Blt_Svg_SetFillColor(svg, NULL);
    Blt_Svg_Rectangle(svg, center.x - iw * 0.5, center.y - ih * 0.5, iw, ih);
#endif
    
    if (angle == 0.0) {
	Blt_Svg_Format(svg,
		       "<g transform=\"translate(%g,%g)\">\n",
		       p.x, p.y);
    } else {

	Blt_Svg_Format(svg,
		       "<g transform=\""
		       "translate(%g,%g) "
		       "rotate(%g) "
		       "translate(%g,%g)\">\n",
		       center.x, center.y,
		       -angle,
		       -iw*0.5, -ih*0.5);
    }
    Blt_Svg_XSetFont(svg, tsPtr->font);
    Blt_Svg_SetFillColor(svg, tsPtr->color);
    TextLayoutToSvg(svg, layoutPtr, 0, 0);
    Blt_Svg_Format(svg,
		   "</g>\n");
    Blt_Svg_ResetAttributes(svg);
}

void
Blt_Svg_Line(Blt_Svg svg, double x1, double y1, double x2, double y2)
{
    Blt_Svg_Format(svg,
		   "<line\n"
		   "  x1=\"%g\" y1=\"%g\" x2=\"%g\" y2=\"%g\"\n"
		   "%s/>\n",
		   x1, y1, x2, y2,
		   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}


void
Blt_Svg_DrawSegments2d(Blt_Svg svg, int n, Segment2d *segments)
{
    Segment2d *sp, *send;
    
    if (n == 0) {
	return;
    }
    Blt_Svg_Append(svg,
		   "<path \n"
		   "  d=\"");
    for (sp = segments, send = sp + n; sp < send; sp++) {
	Blt_Svg_Format(svg,
		       "\nM %g %g L %g %g",
		       sp->p.x, sp->p.y, sp->q.x, sp->q.y);
    }
    Blt_Svg_FormatAttribute(svg, "  fill=\"none\"\n");
    Blt_Svg_Format(svg,
		   "\"\n"
		   "%s/>\n",
		   Blt_Svg_GetAttributes(svg)); 
    Blt_Svg_ResetAttributes(svg);
}

static Tcl_Obj *
PictureToPng(Tcl_Interp *interp, Blt_Picture picture)
{
    Blt_PictFormat *fmtPtr;

    fmtPtr = Blt_FindPictureFormat(interp, "png");
    if (fmtPtr == NULL) {
	return NULL;
    }
    return Blt_PictureToFormat(interp, picture, fmtPtr);
}


static Tcl_Obj *
BitmapToPng(Tcl_Interp *interp, Display *display, Pixmap bitmap,
	    int *widthPtr, int *heightPtr)
{
    Tcl_Obj *objPtr;
    Blt_Picture picture;
    int w, h;
    
    Tk_SizeOfBitmap(display, bitmap, &w, &h);
    picture = Blt_BitmapToPicture(Tk_MainWindow(interp), bitmap, w, h);
    Blt_ClassifyPicture(picture);
    Blt_ChangeBitmapColors2(picture, 0x00000000, 0xFFFFFFFF);
    objPtr = PictureToPng(interp, picture);
    *widthPtr = Blt_Picture_Width(picture);
    *heightPtr = Blt_Picture_Height(picture);
    Blt_FreePicture(picture);
    return objPtr;
}

/*
 *  Blt_Svg_SetStipple 
 *
 *      Adds a pattern and mask to the <defs>.
 */
void
Blt_Svg_SetStipple(Svg *svgPtr, Display *display, Pixmap bitmap, 
                   double x, double y, double w, double h)
{
    int id, maskId;
    Blt_HashEntry *hPtr;
    int isNew;
    
    hPtr = Blt_CreateHashEntry(&svgPtr->patternTable, bitmap, &isNew);
    if (isNew) {
	Tcl_Obj *objPtr;
	int bw, bh;
	
	id = svgPtr->nextPatternId++;
	objPtr = BitmapToPng(svgPtr->interp, display, bitmap, &bw, &bh);
	if (objPtr == NULL) {
	    Blt_DeleteHashEntry(&svgPtr->patternTable, hPtr);
	    return;
	}
	Blt_Svg_Format(svgPtr, 
		   "<defs>\n"
		   "<pattern\n"
		   "  id=\"Pi%d\"\n"
		   "  x=\"0\" y=\"0\" width=\"%d\" height=\"%d\"\n"
		   "  patternUnits=\"userSpaceOnUse\">\n",
		   id, bw, bh);
	Blt_Svg_Format(svgPtr, 
		       "  <image\n"
		       "    href=\"data:image/png;charset=utf-8;base64,\n"
		       "%s\"\n"
		       "  />\n"
		       "</pattern>\n"
		       "</defs>\n",
		       Tcl_GetString(objPtr));
	Tcl_DecrRefCount(objPtr);
	Blt_SetHashValue(hPtr, (intptr_t)id);
    } else {
	id = (intptr_t)Blt_GetHashValue(hPtr);
    }
    maskId = svgPtr->nextMaskId++;

    Blt_Svg_Format(svgPtr,
		   "<mask id=\"Pm%d\">\n"
		   "  <rect\n"
		   "    x=\"%g\"\n"
		   "    y=\"%g\"\n"
		   "    width=\"%g\"\n"
		   "    height=\"%g\"\n"
		   "    fill=\"url(#Pi%d)\"\n"
		   "  />\n"
		   "</mask>\n",
		   maskId, x, y, w, h, id);

    Blt_Svg_FormatAttribute(svgPtr,
			    "  mask=\"url(#Pm%d)\"\n",
			    maskId);
}

/*
 *  Blt_Svg_DrawImage 
 *
 *      Adds a pattern and mask to the <defs>.
 */
void
Blt_Svg_DrawPicture(Svg *svgPtr, Blt_Picture picture)
{
    Tcl_Obj *objPtr;
    double w, h;
    const char *base64;
    int length;
    
    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture),
    objPtr = PictureToPng(svgPtr->interp, picture);
    Blt_Svg_Format(svgPtr, 
		   "<image\n"
		   "  x=\"0\" y=\"0\" width=\"%g\" height=\"%g\"\n"
		   "  href=\"data:image/png;charset=utf-8;base64,\n",
		   w, h);
    base64 = Tcl_GetStringFromObj(objPtr, &length);
    Blt_Svg_AppendBytes(svgPtr, base64, length);
    Blt_Svg_Format(svgPtr, 
		   "\"\n"
		   "/>\n");
    Tcl_DecrRefCount(objPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * CreatePage --
 *
 *      Creates a postscript structure.
 *
 * Results:
 *      Always TCL_OK.
 *
 * Side effects:
 *      A new Svg structure is created.
 *
 *---------------------------------------------------------------------------
 */
Blt_Svg
Blt_Svg_Create(Tcl_Interp *interp, SvgPage *pagePtr)
{
    Svg *svgPtr;
    
    svgPtr = Blt_AssertCalloc(1, sizeof(Svg));
    svgPtr->interp = interp;
    svgPtr->pagePtr = pagePtr;
    svgPtr->dbuffer = Blt_DBuffer_Create();
    svgPtr->attrBuffer = Blt_DBuffer_Create();
    Blt_InitHashTable(&svgPtr->patternTable, BLT_ONE_WORD_KEYS);
    Blt_InitHashTable(&svgPtr->imageTable, BLT_ONE_WORD_KEYS);
    return svgPtr;
}

void
Blt_Svg_Destroy(Svg *svgPtr)
{
    Blt_DBuffer_Destroy(svgPtr->dbuffer);
    Blt_DBuffer_Destroy(svgPtr->attrBuffer);
    Blt_DeleteHashTable(&svgPtr->patternTable);
    Blt_DeleteHashTable(&svgPtr->imageTable);
    Blt_Free(svgPtr);
}
