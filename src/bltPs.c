
/*
 * bltPs.c --
 *
 * This module implements general PostScript conversion routines.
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
#include "bltPsInt.h"
#include "bltAfm.h"
#include "tkIntBorder.h"
#include "tkDisplay.h"
#include "tkFont.h"

#define PS_MAXPATH      1500            /* Maximum number of components in
                                         * a PostScript (level 1) path. */

typedef struct _Blt_Picture Pict;

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_ComputeBoundingBox --
 *
 *      Computes the bounding box for the PostScript plot.  First get the
 *      size of the plot (by default, it's the size of graph's X window).
 *      If the plot plus the page border is bigger than the designated
 *      paper size, or if the "-maxpect" option is turned on, scale the
 *      plot to the page.
 *
 *      Note: All coordinates/sizes are in screen coordinates, not
 *            PostScript coordinates.  This includes the computed bounding
 *            box and paper size.  They will be scaled to printer points
 *            later.
 *
 * Results:
 *      Returns the height of the paper in screen coordinates.
 *
 * Side Effects:
 *      The graph dimensions (width and height) are changed to the
 *      requested PostScript plot size.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Ps_ComputeBoundingBox(Page *pagePtr, Tk_Window tkwin, int sw, int sh)
{
    int psPaperWidth, psPaperHeight, psWidth, psHeight, psPadX, psPadY;
    int x, y, w, h;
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
        psWidth = (int)((psWidth * scale) + 0.5f);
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
    pagePtr->psLeft   = x;
    pagePtr->psBottom = y;
    pagePtr->psRight  = x + psWidth;
    pagePtr->psTop    = y + psHeight;
    pagePtr->psPaperHeight = psPaperHeight;
    pagePtr->psPaperWidth  = psPaperWidth;
    return psPaperHeight;
}

void 
Blt_Ps_SetPrinting(PostScript *psPtr, int state)
{
    Blt_Afm_SetPrinting(psPtr->interp, state);
}

const char *
Blt_Ps_GetValue(PostScript *psPtr, int *lengthPtr)
{
    *lengthPtr = Blt_DBuffer_Length(psPtr->dbuffer);
    return (const char *)Blt_DBuffer_Bytes(psPtr->dbuffer);
}

const char *
Blt_Ps_GetString(PostScript *psPtr)
{
    return Blt_DBuffer_String(psPtr->dbuffer);
}

void
Blt_Ps_SetInterp(PostScript *psPtr, Tcl_Interp *interp)
{
    Tcl_SetObjResult(interp, Blt_DBuffer_StringObj(psPtr->dbuffer));
}

ClientData
Blt_Ps_GetClientData(PostScript *psPtr)
{
    return psPtr->clientData;
}

void
Blt_Ps_SetClientData(PostScript *psPtr, ClientData clientData)
{
    psPtr->clientData = clientData;
}

char *
Blt_Ps_GetScratchBuffer(PostScript *psPtr)
{
    return psPtr->scratchArr;
}

Blt_DBuffer
Blt_Ps_GetDBuffer(PostScript *psPtr)
{
    return psPtr->dbuffer;
}

int 
Blt_Ps_SaveFile(Tcl_Interp *interp, PostScript *psPtr, const char *fileName)
{
    return Blt_DBuffer_WriteFile(interp, psPtr->dbuffer, fileName);
}

void
Blt_Ps_VarAppend(PostScript *psPtr, ...)
{
    va_list args;

    va_start(args, psPtr);
    for (;;) {
        const char *string;

        string = va_arg(args, char *);
        if (string == NULL) {
            break;
        }
        Blt_Ps_AppendBytes(psPtr, string, -1);
    }
    va_end(args);
}

void
Blt_Ps_AppendBytes(PostScript *psPtr, const char *bytes, int length)
{
    Blt_DBuffer_AppendString(psPtr->dbuffer, bytes, length);
}

void
Blt_Ps_Append(PostScript *psPtr, const char *string)
{
    Blt_Ps_AppendBytes(psPtr, string, -1);
}

void
Blt_Ps_Format(PostScript *psPtr, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vsnprintf(psPtr->scratchArr, POSTSCRIPT_BUFSIZ, fmt, args);
    va_end(args);
    Blt_Ps_AppendBytes(psPtr, psPtr->scratchArr, -1);
}

int
Blt_Ps_IncludeFile(Tcl_Interp *interp, Blt_Ps ps, const char *fileName)
{
    Tcl_Channel channel;
    Tcl_DString ds;
    char *buf;
    char *libDir;
    int numBytes;

    buf = Blt_Ps_GetScratchBuffer(ps);

    /*
     * Read in a standard prolog file from file and append it to the
     * PostScript output stored in the Tcl_DString in psPtr.
     */

    libDir = (char *)Tcl_GetVar(interp, "blt_library", TCL_GLOBAL_ONLY);
    if (libDir == NULL) {
        Tcl_AppendResult(interp, "couldn't find BLT script library:",
            "global variable \"blt_library\" doesn't exist", (char *)NULL);
        return TCL_ERROR;
    }
    Tcl_DStringInit(&ds);
    Tcl_DStringAppend(&ds, libDir, -1);
    Tcl_DStringAppend(&ds, "/", -1);
    Tcl_DStringAppend(&ds, fileName, -1);
    fileName = Tcl_DStringValue(&ds);
    Blt_Ps_VarAppend(ps, "\n% including file \"", fileName, "\"\n\n", 
        (char *)NULL);
    channel = Tcl_OpenFileChannel(interp, fileName, "r", 0);
    if (channel == NULL) {
        Tcl_AppendResult(interp, "couldn't open prologue file \"", fileName,
                 "\": ", Tcl_PosixError(interp), (char *)NULL);
        return TCL_ERROR;
    }
    for (;;) {
        numBytes = Tcl_Read(channel, buf, POSTSCRIPT_BUFSIZ);
        if (numBytes < 0) {
            Tcl_AppendResult(interp, "error reading prologue file \"", 
                     fileName, "\": ", Tcl_PosixError(interp), 
                     (char *)NULL);
            Tcl_Close(interp, channel);
            Tcl_DStringFree(&ds);
            return TCL_ERROR;
        }
        if (numBytes == 0) {
            break;
        }
        buf[numBytes] = '\0';
        Blt_Ps_Append(ps, buf);
    }
    Tcl_DStringFree(&ds);
    Tcl_Close(interp, channel);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * XColorToPostScript --
 *
 *      Convert the a XColor (from its RGB values) to a PostScript command.
 *      If a Tk color map variable exists, it will be consulted for a
 *      PostScript translation based upon the color name.
 *
 *      Maps an X color intensity (0 to 2^16-1) to a floating point value
 *      [0..1].  Many versions of Tk don't properly handle the the lower 8
 *      bits of the color intensity, so we can only consider the upper 8
 *      bits.
 *
 * Results:
 *      The string representing the color mode is returned.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Ps_PixelToPostScript(Blt_Ps ps, unsigned int pixel)
{
    Blt_Pixel sp;
    
    sp.u32 = pixel;
    Blt_Ps_Format(ps, "%d %d %d setrgbcolor", sp.Red, sp.Green, sp.Blue);
}

/*
 *---------------------------------------------------------------------------
 *
 * XColorToPostScript --
 *
 *      Convert the a XColor (from its RGB values) to a PostScript command.
 *      If a Tk color map variable exists, it will be consulted for a
 *      PostScript translation based upon the color name.
 *
 *      Maps an X color intensity (0 to 2^16-1) to a floating point value
 *      [0..1].  Many versions of Tk don't properly handle the the lower 8
 *      bits of the color intensity, so we can only consider the upper 8
 *      bits.
 *
 * Results:
 *      The string representing the color mode is returned.
 *
 *---------------------------------------------------------------------------
 */
static void
XColorToPostScript(Blt_Ps ps, XColor *colorPtr)
{
    /* 
     * Shift off the lower byte before dividing because some versions of Tk
     * don't fill the lower byte correctly.
     */
    Blt_Ps_Format(ps, "%g %g %g",
        ((double)(colorPtr->red >> 8) / 255.0),
        ((double)(colorPtr->green >> 8) / 255.0),
        ((double)(colorPtr->blue >> 8) / 255.0));
}

void
Blt_Ps_XSetBackground(PostScript *psPtr, XColor *colorPtr)
{
    /* If the color name exists in TCL array variable, use that
     * translation */
    if ((psPtr->pagePtr != NULL) && (psPtr->pagePtr->colorVarName != NULL)) {
        const char *psColor;

        psColor = Tcl_GetVar2(psPtr->interp, psPtr->pagePtr->colorVarName,
            Tk_NameOfColor(colorPtr), 0);
        if (psColor != NULL) {
            Blt_Ps_VarAppend(psPtr, " ", psColor, "\n", (char *)NULL);
            return;
        }
    }
    XColorToPostScript(psPtr, colorPtr);
    Blt_Ps_Append(psPtr, " setrgbcolor\n");
    if (psPtr->pagePtr->flags & PS_GREYSCALE) {
        Blt_Ps_Append(psPtr, " currentgray setgray\n");
    }
}

void
Blt_Ps_XSetForeground(PostScript *psPtr, XColor *colorPtr)
{
    /* If the color name exists in TCL array variable, use that
     * translation */
    if ((psPtr->pagePtr != NULL) && (psPtr->pagePtr->colorVarName != NULL)) {
        const char *psColor;

        psColor = Tcl_GetVar2(psPtr->interp, psPtr->pagePtr->colorVarName,
            Tk_NameOfColor(colorPtr), 0);
        if (psColor != NULL) {
            Blt_Ps_VarAppend(psPtr, " ", psColor, "\n", (char *)NULL);
            return;
        }
    }
    XColorToPostScript(psPtr, colorPtr);
    Blt_Ps_Append(psPtr, " setrgbcolor\n");
    if (psPtr->pagePtr->flags & PS_GREYSCALE) {
        Blt_Ps_Append(psPtr, " currentgray setgray\n");
    }
}

void
Blt_Ps_SetStrokeColor(Blt_Ps ps, XColor *colorPtr)
{
    Blt_Ps_XSetForeground(ps, colorPtr);
}
    
void
Blt_Ps_SetFillColor(Blt_Ps ps, XColor *colorPtr)
{
    Blt_Ps_XSetBackground(ps, colorPtr);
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
 * Blt_Ps_XSetBitmapData --
 *
 *      Output a PostScript image string of the given bitmap image.  It is
 *      assumed the image is one bit deep and a zero value indicates an
 *      off-pixel.  To convert to PostScript, the bits need to be reversed
 *      from the X11 image order.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The PostScript image string is appended.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Ps_XSetBitmapData(
    PostScript *psPtr,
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
    Blt_Ps_Append(psPtr, "\t<");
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
                Blt_Ps_Append(psPtr, string);
            }
        }                       /* x */
        if (bitPos != 7) {
            byte = ReverseBits(byte);
            ByteToHex(byte, string);
            string[2] = '\0';
            Blt_Ps_Append(psPtr, string);
            byteCount++;
        }
    }                           /* y */
    Blt_Free(srcBits);
    Blt_Ps_Append(psPtr, ">\n");
}

#else

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_XSetBitmapData --
 *
 *      Output a PostScript image string of the given bitmap image.  It is
 *      assumed the image is one bit deep and a zero value indicates an
 *      off-pixel.  To convert to PostScript, the bits need to be reversed
 *      from the X11 image order.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The PostScript image string is appended to interp->result.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Ps_XSetBitmapData(Blt_Ps ps, Display *display, Pixmap bitmap, int w, int h)
{
    XImage *imagePtr;
    int byteCount;
    int y, bitPos;

    imagePtr = XGetImage(display, bitmap, 0, 0, w, h, 1, ZPixmap);
    Blt_Ps_Append(ps, "       <");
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
                Blt_Ps_Append(ps, string);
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
            Blt_Ps_Append(ps, string);
        }
    }                           /* y */
    Blt_Ps_Append(ps, ">\n");
    XDestroyImage(imagePtr);
}

#endif /* WIN32 */


/*
 *---------------------------------------------------------------------------
 * Routines to convert X drawing functions to PostScript commands.
 *---------------------------------------------------------------------------
 */
void
Blt_Ps_SetClearBackground(Blt_Ps ps)
{
    Blt_Ps_Append(ps, "1 1 1 setrgbcolor\n");
}

void
Blt_Ps_XSetCapStyle(Blt_Ps ps, int capStyle)
{
    /*
     * X11:not last = 0, butt = 1, round = 2, projecting = 3
     * PS: butt = 0, round = 1, projecting = 2
     */
    if (capStyle > 0) {
        capStyle--;
    }
    Blt_Ps_Format(ps, "%d setlinecap\n", capStyle);
}

void
Blt_Ps_XSetJoinStyle(Blt_Ps ps, int joinStyle)
{
    /*
     * miter = 0, round = 1, bevel = 2
     */
    Blt_Ps_Format(ps, "%d setlinejoin\n", joinStyle);
}

void
Blt_Ps_XSetLineWidth(Blt_Ps ps, int lineWidth)
{
    if (lineWidth < 1) {
        lineWidth = 1;
    }
    Blt_Ps_Format(ps, "%d setlinewidth\n", lineWidth);
}

void
Blt_Ps_XSetDashes(Blt_Ps ps, Blt_Dashes *dashesPtr)
{

    Blt_Ps_Append(ps, "[ ");
    if (dashesPtr != NULL) {
        unsigned char *p;

        for (p = dashesPtr->values; *p != 0; p++) {
            unsigned int value;

            value = (unsigned int)*p;
            if (value == 0) {
                break;
            }
            Blt_Ps_Format(ps, " %d", value);
        }
    }
    Blt_Ps_Append(ps, "] 0 setdash\n");
}

void
Blt_Ps_XSetLineAttributes(
    Blt_Ps ps,
    XColor *colorPtr,
    int lineWidth,
    Blt_Dashes *dashesPtr,
    int capStyle, 
    int joinStyle)
{
    Blt_Ps_XSetJoinStyle(ps, joinStyle);
    Blt_Ps_XSetCapStyle(ps, capStyle);
    Blt_Ps_XSetForeground(ps, colorPtr);
    Blt_Ps_XSetLineWidth(ps, lineWidth);
    Blt_Ps_XSetDashes(ps, dashesPtr);
    Blt_Ps_Append(ps, "/DashesProc {} def\n");
}

void
Blt_Ps_Rectangle(Blt_Ps ps, double x, double y, double w, double h)
{
    Blt_Ps_Format(ps,
                  "newpath\n"
                  "  %g %g moveto\n"
                  "  %g 0 rlineto\n"
                  "  0 %g rlineto\n" 
                  "  %g 0 rlineto\n"
                  "closepath\n",
                  x, y, w, h, -w);
}

void
Blt_Ps_Rectangle2(Blt_Ps ps, double x1, double y1, double x2, double y2)
{
    Blt_Ps_Append(ps, "newpath\n");
    Blt_Ps_Format(ps, "  %g %g moveto\n", x1, y1);
    Blt_Ps_Format(ps, "  %g %g lineto\n", x1, y2);
    Blt_Ps_Format(ps, "  %g %g lineto\n", x2, y2);
    Blt_Ps_Format(ps, "  %g %g lineto\n", x2, y1);
    Blt_Ps_Append(ps, "closepath\n");
}

void
Blt_Ps_FillRectangle(Blt_Ps ps, double x, double y, double w, double h)
{
    Blt_Ps_Rectangle(ps, x, y, w, h);
    Blt_Ps_Append(ps, "fill\n");
}

void
Blt_Ps_PolylineFromXPoints(Blt_Ps ps, int n, XPoint *points)
{
    int i;

    Blt_Ps_Append(ps, "newpath\n");
    Blt_Ps_Format(ps, "  %d %d moveto\n", points[0].x, points[0].y);
    for (i = 1; i < n; i++) {
        Blt_Ps_Format(ps, "  %d %d lineto\n", points[i].x, points[i].y);
    }
}

void
Blt_Ps_Polyline(Blt_Ps ps, int numScreenPts, Point2d *points)
{
    int i;

    Blt_Ps_Append(ps, "newpath\n");
    Blt_Ps_Format(ps, "  %g %g moveto\n", points[0].x, points[0].y);
    for (i = 1; i < numScreenPts; i++) {
        Blt_Ps_Format(ps, "  %g %g lineto\n", points[i].x, points[i].y);
    }
}

void
Blt_Ps_Polygon(Blt_Ps ps, Point2d *screenPts, int numScreenPts)
{
    int i;

    Blt_Ps_Append(ps, "newpath\n");
    Blt_Ps_Format(ps, "  %g %g moveto\n", screenPts[0].x, screenPts[0].y);
    for (i = 1; i < numScreenPts; i++) {
        Blt_Ps_Format(ps, "  %g %g lineto\n", screenPts[i].x, screenPts[i].y);
    }
    /* Close the path. */
    Blt_Ps_Format(ps, "  %g %g lineto\n", screenPts[0].x, screenPts[0].y);
    Blt_Ps_Append(ps, "closepath\n");
}


void
Blt_Ps_DrawCircle(Blt_Ps ps, double x, double y, double r)
{
    Blt_Ps_Format(ps,
		  "%g %g %g 0 360 arc closepath\n",
		  x, y, r);
}

void
Blt_Ps_DrawOval(Blt_Ps ps, double x, double y, double w, double h)
{
    Blt_Ps_Format(ps,
		  "  %g %g translate\n"
		  "  %g %g scale\n"
		  "  0 0 1 0 360 arc closepath\n"
		  "  %g %g scale\n",
		  x, y, w * 0.5, h * 0.5, 1.0 / w, 1.0 / h);
}

/* Used by marker */
void
Blt_Ps_FillPolygon(Blt_Ps ps, int numScreenPts, Point2d *screenPts)
{
    Blt_Ps_Polygon(ps, screenPts, numScreenPts);
    Blt_Ps_Append(ps, "fill\n");
}

void
Blt_Ps_XDrawSegments(Blt_Ps ps, int numSegments, XSegment *segments)
{
    XSegment *sp, *send;

    Blt_Ps_Append(ps, "DashesProc\n");
    for (sp = segments, send = sp + numSegments; sp < send; sp++) {
        Blt_Ps_Format(ps, "%d %d moveto %d %d lineto\n", sp->x1, sp->y1, 
                      sp->x2, sp->y2);
        Blt_Ps_Append(ps, "stroke\n");
    }
}


/* Used by graph margins. */
void
Blt_Ps_XFillRectangles(Blt_Ps ps, int numRectangles, XRectangle *rectangles)
{
    XRectangle *rp, *rend;

    for (rp = rectangles, rend = rp + numRectangles; rp < rend; rp++) {
        Blt_Ps_FillRectangle(ps, (double)rp->x, (double)rp->y, 
                (double)rp->width, (double)rp->height);
    }
}

#ifndef TK_RELIEF_SOLID
#define TK_RELIEF_SOLID         -1      /* Set the an impossible value. */
#endif /* TK_RELIEF_SOLID */

/* Used in barchart, legend */
void
Blt_Ps_Draw3DRectangle(
    Blt_Ps ps,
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
        Blt_Ps_Draw3DRectangle(ps, border, x, y, w, h, halfWidth, 
            (relief == TK_RELIEF_GROOVE) ? TK_RELIEF_SUNKEN : TK_RELIEF_RAISED);
        Blt_Ps_Draw3DRectangle(ps, border, x + insideOffset, y + insideOffset, 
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
    Blt_Ps_XSetBackground(ps, bottomPtr);
    Blt_Ps_FillRectangle(ps, x, y + h - (double)bw, w, (double)bw);
    Blt_Ps_FillRectangle(ps, x + w - bw, y, (double)bw, h);

    Blt_Ps_Format(ps, "%% x=%g y=%g bw=%d w=%d h=%d\n", x, y, bw, w, h);

    points[0].x = points[1].x = points[6].x = x;
    points[0].y = points[6].y = y + h;
    points[1].y = points[2].y = y;
    points[2].x = x + w;
    points[3].x = x + w - bw;
    points[3].y = points[4].y = y + bw;
    points[4].x = points[5].x = x + bw;
    points[5].y = y + h - bw;
    if (relief != TK_RELIEF_FLAT) {
        Blt_Ps_XSetBackground(ps, topPtr);
    }
    Blt_Ps_FillPolygon(ps, 7, points);
}

/* Use in axis and legend. */
void
Blt_Ps_Fill3DRectangle(Blt_Ps ps,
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

    Blt_Ps_XSetBackground(ps, borderPtr->bgColor);
    Blt_Ps_FillRectangle(ps, x, y, w, h);
    Blt_Ps_Draw3DRectangle(ps, border, x, y, w, h, bw, relief);
}

void
Blt_Ps_StippleFill(PostScript *psPtr, Display *display, Pixmap bitmap)
{
    int width, height;
    int xdpi, ydpi;
    double xs, ys;

    Tk_SizeOfBitmap(display, bitmap, &width, &height);
    Blt_ScreenDPI(Tk_MainWindow(psPtr->interp), &xdpi, &ydpi);
    xs = ((double)xdpi) / (double)PS_DPI;
    ys = ((double)ydpi) / (double)PS_DPI;

    Blt_Ps_Format(psPtr, 
		  "  gsave\n"
		  "    clip\n"
		  "    %g %g scale\n"
		  "    %d %d\n", 
		  xs, ys, width, height);
    Blt_Ps_XSetBitmapData(psPtr, display, bitmap, width, height);
    Blt_Ps_VarAppend(psPtr, 
        "    StippleFill\n"
        "  grestore\n", (char *)NULL);
}

#ifdef notdef
static void
Base85Encode(PostScript *psPtr, Blt_DBuffer dBuffer)
{
    unsigned char *dp; 
    int count;
    int extra, numBytes, oldLength;
    int n, remainder;
    unsigned char *sp, *send;

    oldLength = Blt_DBuffer_Length(psPtr->dbuffer);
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
    Blt_DBuffer_SetLength(psPtr->dbuffer, extra + oldLength);

    n = oldLength;
    count = 0;
    dp = Blt_DBuffer_Bytes(psPtr->dbuffer) + oldLength;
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
        Blt_DBuffer_SetLength(psPtr->dbuffer, n);
    }
}
#endif

static void
AsciiHexEncode(PostScript *psPtr, Blt_DBuffer dBuffer)
{
    static char hexDigits[] = "0123456789ABCDEF";
    int length, oldLength;
    int numBytes;

    /*
     * Compute the length of the buffer needed for the encoding.  That is 2
     * characters per byte.  There are newlines every 64 characters.
     */
    length = oldLength = Blt_DBuffer_Length(psPtr->dbuffer);
    numBytes =  Blt_DBuffer_Length(dBuffer) * 2;  /* Two characters per byte */
    length += numBytes;         
    length += (numBytes+63)/64; /* Number of newlines required. */
    Blt_DBuffer_SetLength(psPtr->dbuffer, length);
    {
        unsigned char *sp, *send;
        unsigned char *dp; 
        int count, n;

        count = n = 0;
        dp = Blt_DBuffer_Bytes(psPtr->dbuffer) + oldLength;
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
        Blt_DBuffer_SetLength(psPtr->dbuffer, oldLength + n);
    }
}

static void
DrawBitmapMask(Blt_Ps ps, Blt_Picture picture)
{
    int byteCount;
    int w, h, y, bitPos;
    Blt_Pixel *srcRowPtr;

    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);

    Blt_Ps_Append(ps, "       <");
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
                Blt_Ps_Append(ps, string);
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
            Blt_Ps_Append(ps, string);
        }                           /* y */
        srcRowPtr += Blt_Picture_Stride(picture);
    }
    Blt_Ps_Append(ps, ">\n");
}

void
Blt_Ps_DrawBitmap(Blt_Ps ps, Blt_Picture picture)
{
    int byteCount;
    int w, h, y, bitPos;
    Blt_Pixel *srcRowPtr;

    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);

    Blt_Ps_Append(ps, "       <");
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
                Blt_Ps_Append(ps, string);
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
            Blt_Ps_Append(ps, string);
        }                           /* y */
        srcRowPtr += Blt_Picture_Stride(picture);
    }
    Blt_Ps_Append(ps, ">\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_DrawPicture --
 *
 *      Translates a picture into 3 component RGB PostScript output.  Uses
 *      PS Language Level 2 operator "colorimage".
 *
 *      Used in eps, graph axis, contour, marker, picture, etc.
 *
 * Results:
 *      The dynamic string will contain the PostScript output.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Ps_DrawPicture(PostScript *psPtr, Pict *srcPtr)
{
    int w, h;

    w = srcPtr->width;
    h = srcPtr->height;
    Blt_Ps_Format(psPtr, 
                  "  /DeviceRGB setcolorspace\n");
    if (srcPtr->flags & BLT_PIC_BITMASK) {
	Blt_Ps_Append(psPtr, "%  Bitmap mask\n");
        Blt_Ps_Format(psPtr,
                      "  Bg\n"
                      "  %d %d true [%d 0 0 %d 0 %d] {\n", 
                      w, h, w, -h, h);
        DrawBitmapMask(psPtr, srcPtr);
        Blt_Ps_Append(psPtr,
                      "  } imagemask\n");
	Blt_Ps_Append(psPtr, "%  Bitmap foreground\n");
        Blt_Ps_Format(psPtr,
                      "  Fg\n"
                      "  %d %d true [%d 0 0 %d 0 %d] {\n", 
                      w, h, w, -h, h);
        Blt_Ps_DrawBitmap(psPtr, srcPtr);
        Blt_Ps_Append(psPtr,
                      "  } imagemask\n");
    } else if (srcPtr->flags & BLT_PIC_BITMAP) {
	Blt_Ps_Append(psPtr, "%  Bitmap\n");
        Blt_Ps_Format(psPtr,
                      "  Fg\n"
                      "  %d %d true [%d 0 0 %d 0 %d] {\n", 
                      w, h, w, -h, h);
        Blt_Ps_DrawBitmap(psPtr, srcPtr);
        Blt_Ps_Append(psPtr,
                      "  } imagemask\n");
    } else if (srcPtr->flags & BLT_PIC_GREYSCALE) {
	Blt_DBuffer dBuffer;

	dBuffer = Blt_PictureToDBuffer(srcPtr, 1);
	if ((w * h) >= USHRT_MAX) {
	    Blt_Ps_Append(psPtr, "%  Greyscale big\n");
	    Blt_Ps_Format(psPtr,
			  "/picstr %d string def\n"
			  "%d %d 8\n"
			  "[%d 0 0 %d 0 0]\n"
			  "{\n"
			  "  currentfile picstr readhexstring pop\n"
			  "}\n",
			  w, w, h, w, h);
	    Blt_Ps_Append(psPtr, "image\n");
	    AsciiHexEncode(psPtr, dBuffer);
	} else {
	    Blt_Ps_Append(psPtr, "%  Greyscale small\n");
	    Blt_Ps_Format(psPtr,
			  "%%%d %d scale\n"
			  "%d %d 1 [%d 0 0 %d 0 0]\n"
			  "{<\n",
			  w, h, w, h, w, h);
	    AsciiHexEncode(psPtr, dBuffer);
	    Blt_Ps_Append(psPtr,
			  ">}\n"
			  "false 3 colorimage\n");
	    Blt_Ps_Format(psPtr, "\n");
	}
	Blt_DBuffer_Destroy(dBuffer);
    } else {
	Blt_DBuffer dBuffer;

	Blt_UnmultiplyColors(srcPtr);
	dBuffer = Blt_PictureToDBuffer(srcPtr, 3);
	if ((w * h * 3) >= USHRT_MAX) {
	    Blt_Ps_Append(psPtr, "%  Color big\n");
	    Blt_Ps_Format(psPtr,
			  "/picstr %d string def\n"
			  "%d %d 8\n"
			  "[%d 0 0 %d 0 0]\n"
			  "{\n"
			  "  currentfile picstr readhexstring pop\n"
			  "}\n",
			  w, w, h, w, h);
	    Blt_Ps_Append(psPtr, "false 3 colorimage\n");
	    AsciiHexEncode(psPtr, dBuffer);
	    Blt_Ps_Format(psPtr, "\n");
	} else {
	    Blt_Ps_Append(psPtr, "%  Color small\n");
	    Blt_Ps_Format(psPtr,
			  "%%%d %d scale\n"
			  "%d %d 8 [%d 0 0 %d 0 0]\n"
			  "{<\n",
			  w, h, w, h, w, h);
	    AsciiHexEncode(psPtr, dBuffer);
	    Blt_Ps_Append(psPtr,
			  ">}\n"
			  "false 3 colorimage\n");
	    Blt_Ps_Format(psPtr, "\n");
	}
	Blt_DBuffer_Destroy(dBuffer);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_XDrawWindow --
 *
 *      Converts a Tk window to PostScript.  If the window could not be
 *      "snapped", then a grey rectangle is drawn in its place.
 *
 *      Used in graph window markers.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Ps_XDrawWindow(Blt_Ps ps, Tk_Window tkwin, double x, double y)
{
    Blt_Picture picture;

    picture = Blt_DrawableToPicture(tkwin, Tk_WindowId(tkwin), 0, 0, 
        Tk_Width(tkwin), Tk_Height(tkwin), GAMMA);
    if (picture == NULL) {
        /* Can't grab window image so paint the window area grey */
        Blt_Ps_Format(ps, "% Can't grab window \"%s\"\n", Tk_PathName(tkwin));
        Blt_Ps_Append(ps, "0.5 0.5 0.5 setrgbcolor\n");
        Blt_Ps_FillRectangle(ps, x, y, (double)Tk_Width(tkwin),
                (double)Tk_Height(tkwin));
        return;
    }
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  %g %g translate\n",
                  x, y);
    Blt_Ps_DrawPicture(ps, picture);
    Blt_Ps_Format(ps,
                  "grestore\n");
    Blt_FreePicture(picture);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_DrawPhoto --
 *
 *      Output a PostScript image string of the given photo image.  The
 *      photo is first converted into a picture and then translated into
 *      PostScript.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The PostScript output representing the photo is appended to the
 *      psPtr's dynamic string.
 *
 *---------------------------------------------------------------------------
 */
/* Not used. */
void
Blt_Ps_DrawPhoto(Blt_Ps ps, Tk_PhotoHandle photo, double x, double y)
{
    Blt_Picture picture;

    picture = Blt_PhotoToPicture(photo);
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  %g %g translate\n",
                  x, y);
    Blt_Ps_DrawPicture(ps, picture);
    Blt_Ps_Format(ps,
                  "grestore\n");
    Blt_FreePicture(picture);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_XSetFont --
 *
 *      Map the Tk font to a PostScript font and point size.
 *
 *      If a TCL array variable was specified, each element should be
 *      indexed by the X11 font name and contain a list of 1-2 elements;
 *      the PostScript font name and the desired point size.  The point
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
 *      PostScript commands are output to change the type and the point
 *      size of the current font.
 *
 *---------------------------------------------------------------------------
 */

void
Blt_Ps_XSetFont(PostScript *psPtr, Blt_Font font) 
{
    Tcl_Interp *interp = psPtr->interp;
    const char *family;

    /* Use the font variable information if it exists. */
    if ((psPtr->pagePtr != NULL) && (psPtr->pagePtr->fontVarName != NULL)) {
        Tcl_Obj *valueObjPtr;

        valueObjPtr = Tcl_GetVar2Ex(interp, psPtr->pagePtr->fontVarName, 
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
            Blt_Ps_Format(psPtr, "%g /%s SetFont\n", pointSize, fontName);
            return;
        }
        /*FallThru*/
    }

    /*
     * Check to see if it's a PostScript font. Tk_PostScriptFontName silently
     * generates a bogus PostScript font name, so we have to check to see if
     * this is really a PostScript font first before we call it.
     */
    family = Blt_Afm_GetPostscriptFamily(Blt_Font_Family(font));
    if (family != NULL) {
        Tcl_DString ds;
        double pointSize;
        
        Tcl_DStringInit(&ds);
        pointSize = (double)Blt_Font_PostscriptName(font, &ds);
        pointSize = Blt_Font_PointSize(font);
        Blt_Ps_Format(psPtr, "%g /%s SetFont\n", pointSize, 
                Tcl_DStringValue(&ds));
        Tcl_DStringFree(&ds);
        return;
    }
    Blt_Ps_Format(psPtr, "%g /Helvetica-Bold SetFont\n", 
                  Blt_Font_PointSize(font));
}

void
Blt_Ps_TextString(Blt_Ps ps, const char *string, int numBytes) 
{
    char *bp, *dst;
    int count;                          /* Counts the # of bytes written to
                                         * the intermediate scratch
                                         * buffer. */
    const char *src, *end;
    unsigned char c;
#if HAVE_UTF
    Tcl_UniChar ch;
#endif
    int limit;

    limit = POSTSCRIPT_BUFSIZ - 4;      /* High water mark for scratch
                                         * buffer. */

    Blt_Ps_Append(ps, "(");
    count = 0;
    dst = Blt_Ps_GetScratchBuffer(ps);
    src = string;
    end = string + numBytes;
    while (src < end) {
        if (count > limit) {
            /* Don't let the scatch buffer overflow */
            dst = Blt_Ps_GetScratchBuffer(ps);
            dst[count] = '\0';
            Blt_Ps_Append(ps, dst);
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
             * If special PostScript characters characters "\", "(", and
             * ")" are contained in the text string, prepend backslashes
             * to them.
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
    bp = Blt_Ps_GetScratchBuffer(ps);
    bp[count] = '\0';
    Blt_Ps_Append(ps, bp);
    Blt_Ps_Append(ps, ")");
}    

static void
TextLayoutToPostScript(Blt_Ps ps, double x, double y, TextLayout *textPtr)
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
        count = 0;
        dst = Blt_Ps_GetScratchBuffer(ps);
        src = fragPtr->text;
        end = fragPtr->text + fragPtr->numBytes;
        while (src < end) {
            if (count > limit) {
                /* Don't let the scatch buffer overflow */
                dst = Blt_Ps_GetScratchBuffer(ps);
                dst[count] = '\0';
                Blt_Ps_Append(ps, dst);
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
                 * If special PostScript characters characters "\", "(",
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
        bp = Blt_Ps_GetScratchBuffer(ps);
        bp[count] = '\0';

        Blt_Ps_Append(ps, "  (");
        Blt_Ps_Append(ps, bp);
        Blt_Ps_Append(ps, ")\n");
        Blt_Ps_Format(ps,
                      "  %g %g moveto\n"
		      "  gsave\n"
                      "    %g %g scale\n"
                      "    show\n"
		      "  grestore\n",
                      x + fragPtr->x, y + fragPtr->y,
                      PICA_TO_PS_DEVICE, -(PICA_TO_PS_DEVICE));
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Ps_DrawText --
 *
 *      Output PostScript commands to print a text string. The string may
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
Blt_Ps_DrawText(
    Blt_Ps ps,
    const char *string,                 /* String to convert to
                                         * PostScript */
    TextStyle *tsPtr,                   /* Text attribute information */
    double x, double y)                 /* Window coordinates where to
                                         * print text */
{
    TextLayout *textPtr;
    Point2d t;
    float angle;
    double rw, rh;
    Point2d points[5];
        
    if ((string == NULL) || (*string == '\0')) { /* Empty string, do nothing */
        return;
    }
    textPtr = Blt_Ts_CreateLayout(string, -1, tsPtr);

    angle = FMOD(tsPtr->angle, (double)360.0);
    Blt_GetBoundingBox((double)textPtr->width, (double)textPtr->height, 
                       angle, &rw, &rh, points);
    t = Blt_AnchorPoint(x, y, rw, rh, tsPtr->anchor); 
#ifdef notdef
    {
        int i;

        /*
         * Simulate the rotated background of the bitmap by filling a
         * bounding polygon with the background color.
         */
        for (i = 0; i < 4; i++) {
            points[i].x += t.x + rw / 2;
            points[i].y += t.y + rh / 2;
        }
        Blt_Ps_Append(ps, "1 1 1 setrgbcolor\n");
        Blt_Ps_FillPolygon(ps, 4, points);
    }
#endif
    /*
     * Find the center of the bounding box
     */
    Blt_Ps_XSetFont(ps, tsPtr->font);
    Blt_Ps_XSetForeground(ps, tsPtr->color);
    if (angle != 0.0) {
        double cx, cy;

        cx = rw * 0.5;
        cy = rh * 0.5;
        /* Initialize text (sets translation and rotation) */
        Blt_Ps_Format(ps,
                      "gsave\n"
                      "  %g %g translate\n"
                      "  %g rotate\n"
                      "  %g %g translate\n",
                      t.x + cx, t.y + cy, -tsPtr->angle,
                      -textPtr->width * 0.5, -textPtr->height * 0.5);
    } else {
        Blt_Ps_Format(ps,
                      "gsave\n"
                      "  %g %g translate\n",
                      t.x, t.y);
    }
    TextLayoutToPostScript(ps, 0, 0, textPtr);
    Blt_Ps_Append(ps, "grestore\n");
    Blt_Free(textPtr);
}

void
Blt_Ps_XDrawLines(Blt_Ps ps, int n, XPoint *points)
{
    int numLeft;

    if (n <= 0) {
        return;
    }
    Blt_Ps_Append(ps, "DashesProc\n");
    for (numLeft = n; numLeft > 0; numLeft -= PS_MAXPATH) {
        int length;

        length = MIN(PS_MAXPATH, numLeft);
        Blt_Ps_PolylineFromXPoints(ps, length, points);
        Blt_Ps_Append(ps, "stroke\n");
        points += length;
    }
}

void
Blt_Ps_DrawPolyline(Blt_Ps ps, int numPoints, Point2d *points)
{
    int numLeft;

    if (numPoints <= 0) {
        return;
    }
    Blt_Ps_Append(ps, "DashesProc\n");
    for (numLeft = numPoints; numLeft > 0; numLeft -= PS_MAXPATH) {
        int length;

        length = MIN(PS_MAXPATH, numLeft);
        Blt_Ps_Polyline(ps, length, points);
        Blt_Ps_Append(ps, "stroke\n");
        points += length;
    }
}

#ifdef notdef
/* Not used */
void
Blt_Ps_DrawBitmap(
    Blt_Ps ps,
    Display *display,
    Pixmap bitmap,              /* Bitmap to be converted to PostScript */
    double xScale, double yScale)
{
    int width, height;
    double sw, sh;

    Tk_SizeOfBitmap(display, bitmap, &width, &height);
    sw = (double)width * xScale;
    sh = (double)height * yScale;
    Blt_Ps_Append(ps, "  gsave\n");
    Blt_Ps_Format(ps, "    %g %g translate\n", sw * -0.5, sh * 0.5);
    Blt_Ps_Format(ps, "    %g %g scale\n", sw, -sh);
    Blt_Ps_Format(ps, "    %d %d true [%d 0 0 %d 0 %d] {", 
        width, height, width, -height, height);
    Blt_Ps_XSetBitmapData(ps, display, bitmap, width, height);
    Blt_Ps_Append(ps, "    } imagemask\n  grestore\n");
}
#endif

void
Blt_Ps_DrawSegments2d(Blt_Ps ps, int numSegments, Segment2d *segments)
{
    Segment2d *sp, *send;

    Blt_Ps_Append(ps, "newpath\n");
    Blt_Ps_Append(ps, "DashesProc\n");
    for (sp = segments, send = sp + numSegments; sp < send; sp++) {
        Blt_Ps_Format(ps, "  %g %g moveto %g %g lineto\n", 
                sp->p.x, sp->p.y, sp->q.x, sp->q.y);
        Blt_Ps_Append(ps, "stroke\n");
    }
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
 *      A new PostScript structure is created.
 *
 *---------------------------------------------------------------------------
 */
Blt_Ps
Blt_Ps_Create(Tcl_Interp *interp, Page *pagePtr, Blt_DBuffer dbuffer)
{
    PostScript *psPtr;
    
    psPtr = Blt_AssertCalloc(1, sizeof(PostScript));
    psPtr->interp = interp;
    psPtr->pagePtr = pagePtr;
    psPtr->dbuffer = dbuffer;
    return psPtr;
}

void
Blt_Ps_Free(PostScript *psPtr)
{
    Blt_Free(psPtr);
}

