/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrPs.c --
 *
 * This module implements the "postscript" operation for BLT graph widget.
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
 *---------------------------------------------------------------------------
 *
 * PostScript routines to print a graph
 *
 *      This yet another pass as PostScript generation.  
 *
 *      While graph coordinates are floating point, most of the display
 *      related screen coordinates are stored as integers.  This is OK
 *      for the screen resolution, but no good for higher resolution
 *      devices.  While I was originally trying to stay faithful to what
 *      was displayed on screen, the point of printing to a high
 *      resolution device is to take advantage of the higher resolution.
 *
 *      If the requested print size is smaller than the current graph
 *      size, draw the graph at its current size and simply scale the
 *      PostScript.  This will make everything smaller: fonts, lines,
 *      symbols, etc. The graph will still be drawn at 300 dpi.
 *
 *      If the requested print size is bigger than the current graph
 *      size, draw the graph at the requested print size. The size of
 *      the fonts and symbols will scale, but the lines will appear to
 *      shrink.
 *
 *      This is assuming the following is true.  If you want to print the
 *      graph smaller than the it appears on the screen you probably
 *      want it to look similar to the screen.  Just a smaller version
 *      of the screen. But if you print the graph bigger than it appears
 *      on the screen, you will want to take advantage of the higher DPI
 *      device rather than scaling everything upward.
 *
 *      So without changing all the coordinates to floating point and
 *      dealing with rounding issues everywhere, the current method is
 *      to scale everything up to 300 dpi when printing.  AFM Font
 *      metrics are scaled to 300 dpi.  Graph is mapped at 300 dpi.
 *      Printed lines and borders will be appear thinner than they do on
 *      screen (assuming your screen is less than 300dpi).  
 *      
 *      Fonts must be converted back to pica.  Bitmaps must be converted
 *      back to pica.  So many things will appear approximately the same size
 *      as on the screen.
 *
 *      The graph is resized and mapped to 300 dpi.  
 *      
 *         graph width *= 300 / screen x dpi
 *         graph height *= 300 / screen y dpi
 *
 *      The scale is also flipped so that the origin is the top left
 *      corner like X11.  This means I don't have to convert every graph
 *      coordinate to into a PostScript coordinate.
 *
 *      Lines will appear thinner.  Their size will remain in
 *      pixels. The scale of text will remain in printer points. Images
 *      used for patterns are scale to 300 dpi.  Both images and text
 *      have to be filled back to display correctly.
 *
 *      PostScript does not handle transparency. Colorbars, area fills,
 *      etc. will be opaque (the alpha value is ignored). Nor does it
 *      handle unicode character sets.
 *
 *---------------------------------------------------------------------------
 */
#define BUILD_BLT_TK_PROCS 1
#include "bltInt.h"

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#ifdef HAVE_STDARG_H
  #include <stdarg.h>
#endif  /* HAVE_STDARG_H */

#ifdef HAVE_STDLIB_H
  #include <stdlib.h>
#endif /* HAVE_STDLIB_H */

#include <X11/Xutil.h>

#include "bltAlloc.h"
#include "bltHash.h"
#include "bltChain.h"
#include "bltBind.h"
#include "bltPs.h"
#include "bltBg.h"
#include "bltPicture.h"
#include "tkDisplay.h"
#include "bltPsInt.h"
#include "bltGraph.h"
#include "bltGrAxis.h"
#include "bltGrLegd.h"
#include "bltOp.h"

#define PICA_INCH       72.0

static Blt_OptionParseProc ObjToPica;
static Blt_OptionPrintProc PicaToObj;
static Blt_CustomOption picaOption =
{
    ObjToPica, PicaToObj, NULL, (ClientData)0,
};

static Blt_OptionParseProc ObjToPad;
static Blt_OptionPrintProc PadToObj;
static Blt_CustomOption padOption =
{
    ObjToPad, PadToObj, NULL, (ClientData)0,
};

#define DEF_PS_CENTER           "yes"
#define DEF_PS_COLOR_MAP        (char *)NULL
#define DEF_PS_GREYSCALE        "no"
#define DEF_PS_DECORATIONS      "no"
#define DEF_PS_FONT_MAP         (char *)NULL
#define DEF_PS_FOOTER           "no"
#define DEF_PS_HEIGHT           "0"
#define DEF_PS_LANDSCAPE        "no"
#define DEF_PS_MAXPECT          "no"
#define DEF_PS_PADX             "1.0i"
#define DEF_PS_PADY             "1.0i"
#define DEF_PS_PAPERHEIGHT      "11.0i"
#define DEF_PS_PAPERWIDTH       "8.5i"
#define DEF_PS_WIDTH            "0"
#define DEF_PS_COMMENTS         ""

static Blt_ConfigSpec configSpecs[] =
{
    {BLT_CONFIG_BITMASK, "-center", "center", "Center", DEF_PS_CENTER, 
        Blt_Offset(Page, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)PS_CENTER},
    {BLT_CONFIG_STRING, "-colormap", "colorMap", "ColorMap",
        DEF_PS_COLOR_MAP, Blt_Offset(Page, colorVarName),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_LISTOBJ,    "-comments", "comments", "Comments",
        DEF_PS_COMMENTS, Blt_Offset(Page, cmtsObjPtr),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-decorations", "decorations", "Decorations",
        DEF_PS_DECORATIONS, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_DECORATIONS},
    {BLT_CONFIG_STRING, "-fontmap", "fontMap", "FontMap",
        DEF_PS_FONT_MAP, Blt_Offset(Page, fontVarName),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-footer", "footer", "Footer", DEF_PS_FOOTER, 
        Blt_Offset(Page, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)PS_FOOTER},
    {BLT_CONFIG_BITMASK, "-greyscale", "greyscale", "Greyscale",
        DEF_PS_GREYSCALE, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_GREYSCALE},
    {BLT_CONFIG_CUSTOM, "-height", "height", "Height", DEF_PS_HEIGHT, 
        Blt_Offset(Page, reqPsHeight), BLT_CONFIG_DONT_SET_DEFAULT,
        &picaOption},
    {BLT_CONFIG_BITMASK, "-landscape", "landscape", "Landscape",
        DEF_PS_LANDSCAPE, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_LANDSCAPE},
    {BLT_CONFIG_BITMASK, "-maxpect", "maxpect", "Maxpect",
        DEF_PS_MAXPECT, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_MAXPECT},
    {BLT_CONFIG_CUSTOM, "-padx", "padX", "PadX", DEF_PS_PADX, 
        Blt_Offset(Page, padX), 0, &padOption},
    {BLT_CONFIG_CUSTOM, "-pady", "padY", "PadY", DEF_PS_PADY, 
        Blt_Offset(Page, padY), 0, &padOption},
    {BLT_CONFIG_CUSTOM, "-paperheight", "paperHeight", "PaperHeight",
        DEF_PS_PAPERHEIGHT, Blt_Offset(Page, reqPsPaperHeight), 0,
        &picaOption},
    {BLT_CONFIG_CUSTOM, "-paperwidth", "paperWidth", "PaperWidth",
        DEF_PS_PAPERWIDTH, Blt_Offset(Page, reqPsPaperWidth), 0,
        &picaOption},
    {BLT_CONFIG_CUSTOM, "-width", "width", "Width", DEF_PS_WIDTH, 
        Blt_Offset(Page, reqPsWidth), BLT_CONFIG_DONT_SET_DEFAULT, 
        &picaOption},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

/*
 *---------------------------------------------------------------------------
 *
 * ObjToPica --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPica(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int *picaPtr = (int *)(widgRec + offset);

    return Blt_GetPicaFromObj(interp, objPtr, picaPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * PicaToObj --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PicaToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          char *widgRec, int offset, int flags)
{
    int pica = *(int *)(widgRec + offset);

    return Tcl_NewIntObj(pica);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToPad --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPad(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
         Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Blt_Pad *padPtr = (Blt_Pad *) (widgRec + offset);

    return Blt_GetPicaPadFromObj(interp, objPtr, padPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * PadToObj --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PadToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
         char *widgRec, int offset, int flags)
{
    Blt_Pad *padPtr = (Blt_Pad *)(widgRec + offset);
    Tcl_Obj *objPtr, *listObjPtr;
            
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    objPtr = Tcl_NewIntObj(padPtr->side1);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    objPtr = Tcl_NewIntObj(padPtr->side2);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    return listObjPtr;
}

static void
AddComments(Blt_Ps ps, Tcl_Obj *objPtr)
{
    Tcl_Obj **objv;
    int objc;
    int i;
    
    Tcl_ListObjGetElements(NULL, objPtr, &objc, &objv);
    for (i = 0; i < objc; i += 2) {
        if ((i+1) == objc) {
            break;
        }
        Blt_Ps_Format(ps, "%% %s: %s\n", Tcl_GetString(objv[i]),
                      Tcl_GetString(objv[i+1]));
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * EndPostScript
 *
 *---------------------------------------------------------------------------
 */
static void
EndPostScript(Blt_Ps ps)
{
    Graph *graphPtr;

    Blt_Ps_VarAppend(ps,
        "showpage\n",
        "%Trailer\n",
        "grestore\n",
        "end\n",
        "%%Trailer\n",
        "%%EOF\n", (char *)NULL);
    graphPtr = Blt_Ps_GetClientData(ps);
    Blt_Afm_SetPrinting(graphPtr->interp, FALSE);
    Blt_Afm_SetDotsPerInch(graphPtr->interp, 300);
}

/*
 *---------------------------------------------------------------------------
 *
 * BeginPostScript
 *
 *      The PostScript preamble calculates the needed translation and
 *      scaling to make X11 coordinates compatible with PostScript.
 *
 *---------------------------------------------------------------------------
 */

#ifdef TIME_WITH_SYS_TIME
  #include <sys/time.h>
  #include <time.h>
#else
  #ifdef HAVE_SYS_TIME_H
    #include <sys/time.h>
  #else
    #include <time.h>
  #endif /* HAVE_SYS_TIME_H */
#endif /* TIME_WITH_SYS_TIME */

static int
BeginPostScript(Graph *graphPtr, const char *fileName, Blt_Ps ps)
{
    Page *pagePtr = &graphPtr->psPage;
    time_t ticks;
    char date[200];                     /* Holds the date string from ctime() */
    const char *version;
    char *newline;

    if (fileName == NULL) {
        fileName = Tk_PathName(graphPtr->tkwin);
    }
    Blt_Ps_Append(ps, "%!PS-Adobe-3.0 EPSF-3.0\n");

    /*
     * The "BoundingBox" comment is required for EPS files. The box
     * coordinates are integers.
     */
    Blt_Ps_Format(ps, "%%%%BoundingBox: %d %d %d %d\n",
        pagePtr->psLeft,  pagePtr->psBottom,
        pagePtr->psRight, pagePtr->psTop);
        
    Blt_Ps_Append(ps, "%%Pages: 1\n");

    version = Tcl_GetVar(graphPtr->interp, "blt_version", TCL_GLOBAL_ONLY);
    if (version == NULL) {
        version = "???";
    }
    ticks = time((time_t *) NULL);
    strcpy(date, ctime(&ticks));
    newline = date + strlen(date) - 1;
    if (*newline == '\n') {
        *newline = '\0';
    }
    Blt_Ps_Format(ps,
                  "%%%%Creator: (BLT %s %s)\n"
                  "%%%%CreationDate: (%s)\n"
                  "%%%%Title: (%s)\n"
                  "%%%%DocumentData: Clean7Bit\n"
                  "%%%%DocumentNeededResources: font Helvetica Courier\n"
                  "%%%%PageOrientation: %s\n",
                  version, Tk_Class(graphPtr->tkwin), date, fileName, 
                  (pagePtr->flags & PS_LANDSCAPE) ? "Landscape" : "Portrait");
    if (pagePtr->cmtsObjPtr != NULL) {
        AddComments(ps, pagePtr->cmtsObjPtr);
    }
    Blt_Ps_Append(ps, "%%EndComments\n\n");
    if (Blt_Ps_IncludeFile(graphPtr->interp, ps, "bltGraph.pro") != TCL_OK) {
        return TCL_ERROR;
    }
    if (pagePtr->flags & PS_LANDSCAPE) {
        Blt_Ps_Format(ps,
                      "%% Landscape orientation\n"
                      "%g %g translate\n"
                      "-90 rotate\n"
                      "%g %g translate\n",
                      pagePtr->psPaperWidth * 0.5,
                      pagePtr->psPaperHeight * 0.5,
                      -pagePtr->psPaperWidth * 0.5,
                      -pagePtr->psPaperHeight * 0.5);
    } 
    if (pagePtr->flags & PS_FOOTER) {
        const char *who;

        who = getenv("LOGNAME");
        if (who == NULL) {
            who = "???";
        }
        Blt_Ps_VarAppend(ps,
            "8 /Helvetica SetFont\n",
            "10 30 moveto\n",
            "(Date: ", date, ") show\n",
            "10 20 moveto\n",
            "(File: ", fileName, ") show\n",
            "10 10 moveto\n",
            "(Created by: ", who, "@", Tcl_GetHostName(), ") show\n",
            "0 0 moveto\n",
            (char *)NULL);
    }
    /*
     * Set the conversion from PostScript to X11 coordinates.  Scale pica to
     * pixels and flip the y-axis (the origin is the upperleft corner).
     */
    Blt_Ps_VarAppend(ps,
        "% Transform coordinate system to use X11 coordinates\n\n",
        "% 1. Flip y-axis over by reversing the scale,\n",
        "% 2. Translate the origin to the other side of the page,\n",
        "%    making the origin the upper left corner\n", (char *)NULL);

    Blt_Ps_Format(ps, "%% %d %d %d %d Box fill\n", pagePtr->psLeft-1,
                  pagePtr->psBottom-1, pagePtr->psRight - pagePtr->psLeft + 2,
                  pagePtr->psTop - pagePtr->psBottom + 2);
    Blt_Ps_Format(ps, "%% h %d\n", graphPtr->height);
    Blt_Ps_Format(ps, "0 %d translate\n", pagePtr->psPaperHeight);

    Blt_Ps_Format(ps, "%% Set origin\n%d %d translate\n\n",
        pagePtr->psLeft, -pagePtr->psBottom);
    Blt_Ps_Format(ps, "%g -%g scale\n", PS_DEVICE_TO_PICA, PS_DEVICE_TO_PICA);
    /* Papersize is in pixels.  Translate the new origin *after* changing
     * the scale. */
    Blt_Ps_VarAppend(ps, "% User defined page layout\n\n", (char *)NULL);
    Blt_Ps_Append(ps, "\n%%EndSetup\n\n");
    /* Turn on PostScript measurements when computing the graph's layout. */
    Blt_Afm_SetPrinting(graphPtr->interp, TRUE);
    return TCL_OK;
}

static void
MarginsToPostScript(Graph *graphPtr, Blt_Ps ps)
{
    Page *pagePtr = &graphPtr->psPage;
    XRectangle margin[4];

    Blt_Ps_Append(ps, "% Margins\n");
    margin[0].x = margin[0].y = margin[3].x = margin[1].x = 0;
    margin[0].width = margin[3].width = graphPtr->width;
    margin[0].height = graphPtr->y1;
    margin[3].y = graphPtr->y2;
    margin[3].height = graphPtr->height - graphPtr->y2;
    margin[2].y = margin[1].y = graphPtr->y1;
    margin[1].width = graphPtr->x1;
    margin[2].height = margin[1].height = graphPtr->y2 - graphPtr->y1;
    margin[2].x = graphPtr->x2;
    margin[2].width = graphPtr->width - graphPtr->x2;

    /* Clear the surrounding margins and clip the plotting surface */
    if (pagePtr->flags & PS_DECORATIONS) {
        Blt_Ps_XSetBackground(ps,Blt_Bg_BorderColor(graphPtr->normalBg));
    } else {
        Blt_Ps_SetClearBackground(ps);
    }
    Blt_Ps_XFillRectangles(ps, 4, margin);
    
    Blt_Ps_Append(ps, "% Interior 3D border\n");
    /* Interior 3D border */
    if (graphPtr->plotBorderWidth > 0) {
        Tk_3DBorder border;
        double x, y, w, h;

        x = graphPtr->x1 - graphPtr->plotBorderWidth;
        y = graphPtr->y1 - graphPtr->plotBorderWidth;
        w = (graphPtr->x2 - graphPtr->x1) + (2*graphPtr->plotBorderWidth);
        h = (graphPtr->y2 - graphPtr->y1) + (2*graphPtr->plotBorderWidth);
        border = Blt_Bg_Border(graphPtr->normalBg);
        Blt_Ps_Draw3DRectangle(ps, border, x, y, w, h,
                graphPtr->plotBorderWidth, graphPtr->plotRelief);
    }
    if (Blt_Graph_GetLegendSite(graphPtr) & LEGEND_MARGIN_MASK) {
        /*
         * Print the legend if we're using a site which lies in one of the
         * margins (left, right, top, or bottom) of the graph.
         */
        Blt_Graph_LegendToPostScript(graphPtr, ps);
    }
    if (graphPtr->title != NULL) {
        Blt_Ps_Append(ps, "% Graph title\n");
        Blt_Ps_DrawText(ps, graphPtr->title, &graphPtr->titleTextStyle, 
                (double)graphPtr->titleX, (double)graphPtr->titleY);
    }
    Blt_Graph_AxesToPostScript(graphPtr, ps);

    if ((pagePtr->flags & PS_DECORATIONS) &&
        (graphPtr->borderWidth > 0) && (graphPtr->relief != TK_RELIEF_FLAT)) {
        Blt_Ps_Draw3DRectangle(ps, Blt_Bg_Border(graphPtr->normalBg), 0, 0,
                graphPtr->width,
                graphPtr->height, graphPtr->borderWidth, graphPtr->relief);
    }
}

static int
GraphToPostScript(Graph *graphPtr, const char *ident, Blt_Ps ps)
{
    double x, y, w, h;
    int result;
    Page *pagePtr = &graphPtr->psPage;
    
    /*   
     * We need to know how big a graph to print.  If the graph hasn't been
     * drawn yet, the width and height will be 1.  Instead use the
     * requested size of the widget.  The user can still override this with
     * the -width and -height postscript options.
     */
    graphPtr->width = Tk_Width(graphPtr->tkwin);
    graphPtr->height = Tk_Height(graphPtr->tkwin);
    if (graphPtr->width < 2) {
        graphPtr->width = Tk_ReqWidth(graphPtr->tkwin);
    }
    if (graphPtr->height < 2) {
        graphPtr->height = Tk_ReqHeight(graphPtr->tkwin);
    }
    Blt_Ps_ComputeBoundingBox(pagePtr, graphPtr->tkwin, graphPtr->width,
                              graphPtr->height);
    graphPtr->flags |= LAYOUT | RESET_WORLD;


    result = BeginPostScript(graphPtr, ident, ps);
    
    w = (pagePtr->psRight - pagePtr->psLeft) * PICA_TO_PS_DEVICE;
    h = (pagePtr->psTop - pagePtr->psBottom) * PICA_TO_PS_DEVICE;
    
    /* 
     * If the requested size is smaller than the current graph size,
     * draw the graph at its current size and set scale for both axes.
     *
     * If the requested size is bigger than the current graph size,
     * draw the graph at the requested size.
     *
     * This is assuming that if you print the graph smaller than the screen
     * you want it to look somewhat like the screen.  Font sizes will match.
     * If you print the graph bigger than the screen, you want to take
     * advantage of the higher DPI device instead of scaling a lower DPI
     * to a higher one.
     */
    {
        int xdpi, ydpi;
        double  pw, ph;
        
        Blt_ScreenDPI(graphPtr->tkwin, &xdpi, &ydpi);
        pw = (pagePtr->psRight - pagePtr->psLeft) /
            (double)PICA_INCH * (double)xdpi;
        ph = (pagePtr->psTop - pagePtr->psBottom) /
            (double)PICA_INCH * (double)ydpi;
        if ((graphPtr->width > pw) || (graphPtr->height > ph)) {
            double xs, ys;
            
            xs = pw / graphPtr->width;
            ys = ph / graphPtr->height;
            Blt_Ps_Format(ps, 
                           "  %g %g scale\n",  /* Scale */
                           xs, ys);
            graphPtr->width *= 300.0 / xdpi;
            graphPtr->height *= 300.0 / xdpi;
        } else {
            graphPtr->width = ROUND(w);
            graphPtr->height = ROUND(h);
        }
    }
    Blt_Graph_Reconfigure(graphPtr);
    Blt_Graph_Map(graphPtr);

    if (result != TCL_OK) {
        goto error;
    }
    /* Determine rectangle of the plotting area for the graph window */
    x = graphPtr->x1 - graphPtr->plotBorderWidth;
    y = graphPtr->y1 - graphPtr->plotBorderWidth;

    w = (graphPtr->x2 - graphPtr->x1 + 1) + (2*graphPtr->plotBorderWidth);
    h = (graphPtr->y2 - graphPtr->y1 + 1) + (2*graphPtr->plotBorderWidth);

    Blt_Ps_Append(ps, "%%Page: 1 1\n\n");
    Blt_Ps_XSetFont(ps, Blt_Ts_GetFont(graphPtr->titleTextStyle));
    Blt_Ps_XSetBackground(ps, Blt_Bg_BorderColor(graphPtr->plotBg));
    Blt_Ps_FillRectangle(ps, x, y, w, h);
    Blt_Ps_Rectangle(ps, x, y, w, h);
    Blt_Ps_Append(ps, "gsave clip\n\n");
    /* Draw the grid, elements, and markers in the plotting area. */
    Blt_Graph_GridsToPostScript(graphPtr, ps);
    Blt_Graph_MarkersToPostScript(graphPtr, ps, TRUE);
    if ((Blt_Graph_GetLegendSite(graphPtr) & LEGEND_PLOTAREA_MASK) && 
        (!Blt_Graph_LegendIsRaised(graphPtr))) {
        /* Print legend underneath elements and markers */
        Blt_Graph_LegendToPostScript(graphPtr, ps);
    }
    Blt_Graph_AxisLimitsToPostScript(graphPtr, ps);
    Blt_Graph_ElementsToPostScript(graphPtr, ps);
    if ((Blt_Graph_GetLegendSite(graphPtr) & LEGEND_PLOTAREA_MASK) && 
        (Blt_Graph_LegendIsRaised(graphPtr))) {
        /* Print legend above elements (but not markers) */
        Blt_Graph_LegendToPostScript(graphPtr, ps);
    }
    Blt_Graph_MarkersToPostScript(graphPtr, ps, FALSE);
    Blt_Graph_ActiveElementsToPostScript(graphPtr, ps);
    Blt_Ps_VarAppend(ps, "\n",
        "% Unset clipping\n",
        "grestore\n\n", (char *)NULL);
    MarginsToPostScript(graphPtr, ps);
  error:
    EndPostScript(ps);
    /* Reset height and width of graph window */
    graphPtr->width = Tk_Width(graphPtr->tkwin);
    graphPtr->height = Tk_Height(graphPtr->tkwin);
    graphPtr->flags |= MAP_WORLD;
    Blt_Graph_Reconfigure(graphPtr);
    Blt_Graph_Map(graphPtr);
    /*
     * Redraw the graph in order to re-calculate the layout as soon as
     * possible. This is in the case the crosshairs are active.
     */
    Blt_Graph_EventuallyRedraw(graphPtr);
    return result;
}


/*
 *---------------------------------------------------------------------------
 *
 * CgetOp --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
CgetOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Page *pagePtr = &graphPtr->psPage;

    if (Blt_ConfigureValueFromObj(interp, graphPtr->tkwin, configSpecs, 
        (char *)pagePtr, objv[3], 0) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureOp --
 *
 *      This procedure is invoked to print the graph in a file.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side effects:
 *      A new PostScript file is created.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    int flags = BLT_CONFIG_OBJV_ONLY;
    Page *pagePtr = &graphPtr->psPage;

    if (objc == 3) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)pagePtr, (Tcl_Obj *)NULL, flags);
    } else if (objc == 4) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)pagePtr, objv[3], flags);
    }
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
                "postscript", "PostScript", configSpecs, objc - 3, objv + 3,
                (char *)pagePtr, flags) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * OutputOp --
 *
 *      This procedure is invoked to print the graph in a file.
 *
 * Results:
 *      Standard TCL result.  TCL_OK if plot was successfully printed, 
 *      TCL_ERROR otherwise.
 *
 * Side effects:
 *      A new PostScript file is created.
 *
 *---------------------------------------------------------------------------
 */
static int
OutputOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *buffer;
    PostScript *psPtr;
    Tcl_Channel channel;
    const char *fileName;               /* Name of file to write PostScript
                                         * output If NULL, output is returned
                                         * via interp->result. */
    int length;

    fileName = NULL;                    /* Used to identify the output sink. */
    channel = NULL;
    if (objc > 3) {
        fileName = Tcl_GetString(objv[3]);
        if (fileName[0] != '-') {
            objv++, objc--;             /* First argument is the file name. */
            channel = Tcl_OpenFileChannel(interp, fileName, "w", 0666);
            if (channel == NULL) {
                return TCL_ERROR;
            }
            if (Tcl_SetChannelOption(interp, channel, "-translation", "binary") 
                != TCL_OK) {
                return TCL_ERROR;
            }
        }
    }

    psPtr = Blt_Graph_CreatePostScript(graphPtr);
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
                "postscript", "PostScript", configSpecs, objc - 3, objv + 3,
                (char *)&graphPtr->psPage, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        return TCL_ERROR;
    }
    if (GraphToPostScript(graphPtr, fileName, psPtr) != TCL_OK) {
        goto error;
    }
    buffer = Blt_Ps_GetValue(psPtr, &length);
    if (channel != NULL) {
        int numBytes;
        /*
         * If a file name was given, write the results to that file
         */
        numBytes = Tcl_Write(channel, buffer, length);
        if (numBytes < 0) {
            Tcl_AppendResult(interp, "error writing file \"", fileName, "\": ",
                Tcl_PosixError(interp), (char *)NULL);
            goto error;
        }
        Tcl_Close(interp, channel);
    } else {
        Tcl_SetStringObj(Tcl_GetObjResult(interp), buffer, length);
    }
    Blt_Ps_Free(psPtr);
    return TCL_OK;

  error:
    if (channel != NULL) {
        Tcl_Close(interp, channel);
    }
    Blt_Ps_Free(psPtr);
    return TCL_ERROR;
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
void
Blt_Graph_InitPostScript(Graph *graphPtr)
{
    Page *pagePtr = &graphPtr->psPage;

    pagePtr->flags = PS_CENTER;
    if (Blt_ConfigureComponentFromObj(graphPtr->interp, graphPtr->tkwin,
        "postscript", "PostScript", configSpecs, 0, (Tcl_Obj **)NULL,
        (char *)pagePtr, 0) != TCL_OK) {
        Blt_Free(pagePtr);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_PostScriptOp --
 *
 *      This procedure is invoked to process the TCL command that corresponds
 *      to a widget managed by this module.  See the user documentation for
 *      details on what it does.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side effects:
 *      See the user documentation.
 *
 *      graphName postscript output fileName ?option value ...?
 *      graphName postscript cget option
 *      graphName postscript configure option value ...
 *      
 *      graphName pdf output fileName ?option value ...?
 *      graphName pdf cget option
 *      graphName pdf configure option value ...
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec psOps[] =
{
    {"cget",      2, CgetOp,      4, 4, "option",},
    {"configure", 2, ConfigureOp, 3, 0, "?option value ...?",},
    {"output",    1, OutputOp,    3, 0, "?fileName? ?option value ...?",},
};

static int numPsOps = sizeof(psOps) / sizeof(Blt_OpSpec);

int
Blt_Graph_PostScriptOp(ClientData clientData, Tcl_Interp *interp, int objc, 
                       Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numPsOps, psOps, BLT_OP_ARG2, objc,
        objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    result = (*proc) (clientData, interp, objc, objv);
    return result;
}


PostScript *
Blt_Graph_CreatePostScript(Graph *graphPtr)
{
    PostScript *psPtr;

    psPtr = Blt_AssertMalloc(sizeof(PostScript));
    psPtr->pagePtr = &graphPtr->psPage;
    psPtr->interp = graphPtr->interp;
    psPtr->dbuffer = Blt_DBuffer_Create();
    psPtr->clientData = graphPtr;
    return psPtr;
}

void
Blt_Graph_DestroyPostScript(Graph*graphPtr)
{
    Page *pagePtr = &graphPtr->psPage;

    if (pagePtr != NULL) {
        Blt_FreeOptions(configSpecs, (char *)pagePtr, graphPtr->display, 0);
    }
}

