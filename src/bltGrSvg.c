/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrSvg.c --
 *
 * This module implements the "svg" operation for BLT graph widget.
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
 * Svg routines to print a graph
 *
 *      Page is measured and set in pica (72dpi).
 *
 *      AFM Font metrics are in converted to 300 dpi.
 *      Graph is mapped at 300 dpi.  
 *
 *      While I was originally trying to stay faithful to what was
 *      displayed on screen, the point of printing to a high resolution
 *      device is to take advantage of the higher resolution. Therefore
 *      printed lines and borders will be appear thinner than they do on
 *      screen (assuming your screen is less than 300dpi).
 *      
 *      Fonts must be converted back to pica.
 *      Bitmaps must be converted back to pica.
 *
 *      The graph is resized and mapped to 300 dpi.  
 *      
 *         graph width *= 300 / screen x dpi
 *         graph height *= 300 / screen y dpi
 *
 *      The scale is also flipped so that the origin is the top left corner 
 *      like X11.  The means I don't have to convert every graph coordinate
 *      to a Svg coordinate.
 *
 *      Lines and symbols will appear thinner.  Their size will remain in
 *      pixels. The scale of text will remain in printer points. Images
 *      used for patterns are scale to 300 dpi.  Both images and text have
 *      to be filled back to display correctly.
 *
 *      Svg does not handle transparency. Colorbars, area fills, etc.
 *      will be opaque (the alpha value is ignored).  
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
#include "bltPdf.h"
#include "bltSvg.h"
#include "bltBg.h"
#include "bltPicture.h"
#include "tkDisplay.h"
#include "bltSvgInt.h"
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

#define DEF_SVG_COMMENTS         ""
#define DEF_SVG_DECORATIONS      "no"
#define DEF_SVG_HEIGHT           "0"
#define DEF_SVG_WIDTH            "0"

static Blt_ConfigSpec configSpecs[] =
{
    {BLT_CONFIG_LISTOBJ,    "-comments", "comments", "Comments",
        DEF_SVG_COMMENTS, Blt_Offset(SvgPage, cmtsObjPtr),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-decorations", "decorations", "Decorations",
        DEF_SVG_DECORATIONS, Blt_Offset(SvgPage, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_DECORATIONS},
    {BLT_CONFIG_CUSTOM, "-height", "height", "Height", DEF_SVG_HEIGHT, 
        Blt_Offset(SvgPage, reqHeight), BLT_CONFIG_DONT_SET_DEFAULT,
        &picaOption},
    {BLT_CONFIG_CUSTOM, "-width", "width", "Width", DEF_SVG_WIDTH, 
        Blt_Offset(SvgPage, reqWidth), BLT_CONFIG_DONT_SET_DEFAULT, 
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

#ifdef notdef
static void
AddComments(Blt_Svg svg, Tcl_Obj *objPtr)
{
    Tcl_Obj **objv;
    int objc;
    int i;
    
    Tcl_ListObjGetElements(NULL, objPtr, &objc, &objv);
    for (i = 0; i < objc; i += 2) {
        if ((i+1) == objc) {
            break;
        }
        Blt_Svg_Format(svg, "<!-- %s: %s -->\n", Tcl_GetString(objv[i]),
                      Tcl_GetString(objv[i+1]));
    }
}
#endif
/*
 *---------------------------------------------------------------------------
 *
 * SvgPreamble
 *
 *      The Svg preamble calculates the needed translation and
 *      scaling to make X11 coordinates compatible with Svg.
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


/*
 *---------------------------------------------------------------------------
 *
 * BeginSvg
 *
 *      The SVG preamble calculates the needed translation and
 *      scaling to make X11 coordinates compatible with PDF.
 *
 *---------------------------------------------------------------------------
 */
static void
BeginSvg(Blt_Svg svg, Graph *graphPtr)
{
    SvgPage *pagePtr = &graphPtr->svgPage;
    
    Blt_Svg_SetPage(svg, pagePtr);
    Blt_Svg_SetClientData(svg, graphPtr);
    Blt_Svg_Format(svg,
		   "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
		   "<!DOCTYPE svg PUBLIC \"-//W3C//DTD SVG 1.1//EN\"\n"
		   "    \"http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd\">\n"
		   "<svg \n"
                   "  xmlns=\"http://www.w3.org/2000/svg\"\n"
                   "  version=\"1.1\"\n"
		   "  width=\"%d\"\n"
                   "  height=\"%d\"\n"
                   ">\n",
		   graphPtr->width, graphPtr->height);
}


static int
EndSvg(Blt_Svg svg)
{
    Blt_Svg_Format(svg,
		   "</svg>\n");
    return TCL_OK;
}

static void
MarginsToSvg(Graph *graphPtr, Blt_Svg svg)
{
    SvgPage *pagePtr = &graphPtr->svgPage;
     XRectangle margin[4];

    Blt_Svg_Append(svg, "<!-- Margins -->\n");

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
        Blt_Svg_XSetBackground(svg, Blt_Bg_BorderColor(graphPtr->normalBg));
    } else {
        Blt_Svg_XSetBackground(svg, Blt_Bg_BorderColor(graphPtr->plotBg));
    }
    Blt_Svg_XFillRectangles(svg, 4, margin);
    
    Blt_Svg_Append(svg, "<!-- Interior 3D border -->\n");
    /* Interior 3D border */
    if (graphPtr->plotBorderWidth > 0) {
        Tk_3DBorder border;
        double x, y, w, h;

        x = graphPtr->x1 - graphPtr->plotBorderWidth;
        y = graphPtr->y1 - graphPtr->plotBorderWidth;
        w = (graphPtr->x2 - graphPtr->x1) + (2*graphPtr->plotBorderWidth);
        h = (graphPtr->y2 - graphPtr->y1) + (2*graphPtr->plotBorderWidth);
        border = Blt_Bg_Border(graphPtr->normalBg);
        Blt_Svg_Draw3DRectangle(svg, border, x, y, w, h,
                graphPtr->plotBorderWidth, graphPtr->plotRelief);
    }
    if (Blt_Graph_GetLegendSite(graphPtr) & LEGEND_MARGIN_MASK) {
        /*
         * Print the legend if we're using a site which lies in one of the
         * margins (left, right, top, or bottom) of the graph.
         */
        Blt_Graph_LegendToSvg(graphPtr, svg);
    }
    if (graphPtr->title != NULL) {
        Blt_Svg_Append(svg, "<!-- Graph title -->\n");
        Blt_Svg_DrawText(svg, graphPtr->title, &graphPtr->titleTextStyle, 
                (double)graphPtr->titleX, (double)graphPtr->titleY);
    }
    Blt_Graph_AxesToSvg(graphPtr, svg);
    if ((pagePtr->flags & PS_DECORATIONS) &&
        (graphPtr->borderWidth > 0) && (graphPtr->relief != TK_RELIEF_FLAT)) {
        Blt_Svg_Draw3DRectangle(svg, Blt_Bg_Border(graphPtr->normalBg), 0, 0,
                graphPtr->width,
                graphPtr->height, graphPtr->borderWidth, graphPtr->relief);
    }
}

static int
GraphToSvg(Graph *graphPtr, const char *ident, Blt_Svg svg)
{
    double x, y, w, h;
    int result;
    SvgPage *pagePtr = &graphPtr->svgPage;

    result = TCL_OK;
    /*   
     * We need to know how big a graph to print.  If the graph hasn't been
     * drawn yet, the width and height will be 1.  Instead use the
     * requested size of the widget.  The user can still override this with
     * the -width and -height svg options.
     */
    graphPtr->width = Tk_Width(graphPtr->tkwin);
    graphPtr->height = Tk_Height(graphPtr->tkwin);
    if (graphPtr->width < 2) {
        graphPtr->width = Tk_ReqWidth(graphPtr->tkwin);
    }
    if (graphPtr->height < 2) {
        graphPtr->height = Tk_ReqHeight(graphPtr->tkwin);
    }
    graphPtr->flags |= LAYOUT | RESET_WORLD;

    if (pagePtr->reqWidth > 0) {
        graphPtr->width = pagePtr->reqWidth;
    }
    if (pagePtr->reqHeight > 0) {
        graphPtr->height = pagePtr->reqHeight;
    }

    BeginSvg(svg, graphPtr);
    Blt_Graph_Reconfigure(graphPtr);
    Blt_Graph_Map(graphPtr);

    /* Determine rectangle of the plotting area for the graph window */
    x = graphPtr->x1 - graphPtr->plotBorderWidth;
    y = graphPtr->y1 - graphPtr->plotBorderWidth;

    w = (graphPtr->x2 - graphPtr->x1 + 1) + (2*graphPtr->plotBorderWidth);
    h = (graphPtr->y2 - graphPtr->y1 + 1) + (2*graphPtr->plotBorderWidth);

    Blt_Svg_XSetBackground(svg, Blt_Bg_BorderColor(graphPtr->plotBg));
    Blt_Svg_XFillRectangle(svg, x, y, w, h);

    /* Clip to the plot area. */
    Blt_Svg_Format(svg,
                   "<g x=\"%g\" y=\"g\" width=\"%g\" height=\"%g\">\n",
                   x, y, w, h);
    
    /* Draw the grid, elements, and markers in the plotting area. */
    Blt_Graph_GridsToSvg(graphPtr, svg);
    Blt_Graph_MarkersToSvg(graphPtr, svg, TRUE);
    if ((Blt_Graph_GetLegendSite(graphPtr) & LEGEND_PLOTAREA_MASK) && 
        (!Blt_Graph_LegendIsRaised(graphPtr))) {
        /* Print legend underneath elements and markers */
        Blt_Graph_LegendToSvg(graphPtr, svg);
    }
    Blt_Graph_AxisLimitsToSvg(graphPtr, svg);
    Blt_Graph_ElementsToSvg(graphPtr, svg);
    if ((Blt_Graph_GetLegendSite(graphPtr) & LEGEND_PLOTAREA_MASK) && 
        (Blt_Graph_LegendIsRaised(graphPtr))) {
        /* Print legend above elements (but not markers) */
        Blt_Graph_LegendToSvg(graphPtr, svg);
    }
    Blt_Graph_MarkersToSvg(graphPtr, svg, FALSE);
    Blt_Graph_ActiveElementsToSvg(graphPtr, svg);
    Blt_Svg_Format(svg, 
                   "</g>\n",
                   (char *)NULL);
    MarginsToSvg(graphPtr, svg);
    EndSvg(svg);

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
    SvgPage *pagePtr = &graphPtr->svgPage;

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
 *      This procedure is called to configure the SVG page.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    int flags = BLT_CONFIG_OBJV_ONLY;
    SvgPage *pagePtr = &graphPtr->svgPage;

    if (objc == 3) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)pagePtr, (Tcl_Obj *)NULL, flags);
    } else if (objc == 4) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)pagePtr, objv[3], flags);
    }
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
                "svg", "Svg", configSpecs, objc - 3, objv + 3,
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
 *      A new Svg file is created.
 *
 *---------------------------------------------------------------------------
 */
static int
OutputOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *buffer;
    Svg *svgPtr;
    Tcl_Channel channel;
    const char *fileName;               /* Name of file to write Svg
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

    svgPtr = Blt_Svg_Create(interp, &graphPtr->svgPage);
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
                "svg", "Svg", configSpecs, objc - 3, objv + 3,
                (char *)&graphPtr->svgPage, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        return TCL_ERROR;
    }
    if (GraphToSvg(graphPtr, fileName, svgPtr) != TCL_OK) {
        goto error;
    }
    buffer = Blt_Svg_GetValue(svgPtr, &length);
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
    Blt_Svg_Destroy(svgPtr);
    return TCL_OK;

  error:
    if (channel != NULL) {
        Tcl_Close(interp, channel);
    }
    Blt_Svg_Destroy(svgPtr);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * CreatePage --
 *
 *      Creates a svg structure.
 *
 * Results:
 *      Always TCL_OK.
 *
 * Side effects:
 *      A new Svg structure is created.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_InitSvg(Graph *graphPtr)
{
    SvgPage *pagePtr = &graphPtr->svgPage;

    if (Blt_ConfigureComponentFromObj(graphPtr->interp, graphPtr->tkwin,
        "svg", "Svg", configSpecs, 0, (Tcl_Obj **)NULL,
        (char *)pagePtr, 0) != TCL_OK) {
        Blt_Free(pagePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_SvgOp --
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
 *      graphName svg output fileName ?option value ...?
 *      graphName svg cget option
 *      graphName svg configure option value ...
 *      
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec svgOps[] =
{
    {"cget",      2, CgetOp,      4, 4, "option",},
    {"configure", 2, ConfigureOp, 3, 0, "?option value ...?",},
    {"output",    1, OutputOp,    3, 0, "?fileName? ?option value ...?",},
};

static int numSvgOps = sizeof(svgOps) / sizeof(Blt_OpSpec);

int
Blt_Graph_SvgOp(ClientData clientData, Tcl_Interp *interp, int objc, 
                       Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numSvgOps, svgOps, BLT_OP_ARG2, objc,
        objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    result = (*proc) (clientData, interp, objc, objv);
    return result;
}


void
Blt_Graph_DestroySvg(Graph*graphPtr)
{
    SvgPage *pagePtr = &graphPtr->svgPage;

    if (pagePtr != NULL) {
        Blt_FreeOptions(configSpecs, (char *)pagePtr, graphPtr->display, 0);
    }
}

