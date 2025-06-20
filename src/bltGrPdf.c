/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrPdf.c --
 *
 * This module implements the "pdf" operation for BLT graph widget.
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
 * PDF routines to print a graph
 *
 *      Page is measured and set in pica (72dpi).
 *
 *      AFM Font metrics are in converted to 300 dpi.
 *      Graph is mapped and drawn at 300 dpi.  
 *
 *      While I was originally trying to stay faithful to what was
 *      displayed on screen, the point of printing to a high resolution
 *      device is to take advantage of the higher resolution. So printed 
 *      lines and borders will be appear thinner than they do on screen.
 *
 *      
 *      Fonts must be converted back to pica.
 *      Bitmaps must be converted back to pica.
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
#include "bltBg.h"
#include "bltPicture.h"
#include "tkDisplay.h"
#include "bltPdfInt.h"
#include "bltGraph.h"
#include "bltGrAxis.h"
#include "bltGrLegd.h"
#include "bltOp.h"

#define PICA_INCH       72.0

#define S_RATIO         0.886226925452758
#define H_RATIO         1.1663402261671607
#define B_RATIO         1.3467736870885982
#define TAN30           0.57735026918962573
#define COS30           0.86602540378443871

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

#define DEF_PDF_CENTER           "yes"
#define DEF_PDF_COLOR_MAP        (char *)NULL
#define DEF_PDF_GREYSCALE        "no"
#define DEF_PDF_DECORATIONS      "no"
#define DEF_PDF_FONT_MAP         (char *)NULL
#define DEF_PDF_FOOTER           "no"
#define DEF_PDF_LEVEL            "1"
#define DEF_PDF_HEIGHT           "0"
#define DEF_PDF_LANDSCAPE        "no"
#define DEF_PDF_MAXPECT          "no"
#define DEF_PDF_PADX             "1.0i"
#define DEF_PDF_PADY             "1.0i"
#define DEF_PDF_PAPERHEIGHT      "11.0i"
#define DEF_PDF_PAPERWIDTH       "8.5i"
#define DEF_PDF_WIDTH            "0"
#define DEF_PDF_COMMENTS         ""

static Blt_ConfigSpec configSpecs[] =
{
    {BLT_CONFIG_BITMASK, "-center", "center", "Center", DEF_PDF_CENTER, 
        Blt_Offset(Page, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)PS_CENTER},
    {BLT_CONFIG_STRING, "-colormap", "colorMap", "ColorMap",
        DEF_PDF_COLOR_MAP, Blt_Offset(Page, colorVarName),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_LISTOBJ,    "-comments", "comments", "Comments",
        DEF_PDF_COMMENTS, Blt_Offset(Page, cmtsObjPtr),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-decorations", "decorations", "Decorations",
        DEF_PDF_DECORATIONS, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_DECORATIONS},
    {BLT_CONFIG_STRING, "-fontmap", "fontMap", "FontMap",
        DEF_PDF_FONT_MAP, Blt_Offset(Page, fontVarName),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-footer", "footer", "Footer", DEF_PDF_FOOTER, 
        Blt_Offset(Page, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)PS_FOOTER},
    {BLT_CONFIG_BITMASK, "-greyscale", "greyscale", "Greyscale",
        DEF_PDF_GREYSCALE, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_GREYSCALE},
    {BLT_CONFIG_CUSTOM, "-height", "height", "Height", DEF_PDF_HEIGHT, 
        Blt_Offset(Page, reqPsHeight), BLT_CONFIG_DONT_SET_DEFAULT,
        &picaOption},
    {BLT_CONFIG_BITMASK, "-landscape", "landscape", "Landscape",
        DEF_PDF_LANDSCAPE, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_LANDSCAPE},
    {BLT_CONFIG_INT_POS, "-level", "level", "Level", DEF_PDF_LEVEL, 
        Blt_Offset(Page, level), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMASK, "-maxpect", "maxpect", "Maxpect",
        DEF_PDF_MAXPECT, Blt_Offset(Page, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PS_MAXPECT},
    {BLT_CONFIG_CUSTOM, "-padx", "padX", "PadX", DEF_PDF_PADX, 
        Blt_Offset(Page, padX), 0, &padOption},
    {BLT_CONFIG_CUSTOM, "-pady", "padY", "PadY", DEF_PDF_PADY, 
        Blt_Offset(Page, padY), 0, &padOption},
    {BLT_CONFIG_CUSTOM, "-paperheight", "paperHeight", "PaperHeight",
        DEF_PDF_PAPERHEIGHT, Blt_Offset(Page, reqPsPaperHeight), 0,
        &picaOption},
    {BLT_CONFIG_CUSTOM, "-paperwidth", "paperWidth", "PaperWidth",
        DEF_PDF_PAPERWIDTH, Blt_Offset(Page, reqPsPaperWidth), 0,
        &picaOption},
    {BLT_CONFIG_CUSTOM, "-width", "width", "Width", DEF_PDF_WIDTH, 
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

/*
 *---------------------------------------------------------------------------
 *
 * StartPdf
 *
 *      The PDF preamble calculates the needed translation and
 *      scaling to make X11 coordinates compatible with PDF.
 *
 *---------------------------------------------------------------------------
 */
static void
BeginPdf(Blt_Pdf pdf, Graph *graphPtr)
{
    Page *pagePtr = &graphPtr->pdfPage;
    int id;
    
    Blt_Pdf_SetPage(pdf, &graphPtr->pdfPage);
    Blt_Pdf_Start(pdf);

    /* Content Stream  */
    id = Blt_Pdf_NextObjectId(pdf);
    Blt_Pdf_Format(pdf, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Length %d 0 R\n"
                   ">>\n"
                   "stream\n",
                   id, id+1);
    Blt_Pdf_SetStreamStart(pdf);
    Blt_Pdf_Format(pdf,
                   "%% %d %d %d %d Re f\n",
                   pagePtr->psLeft-1, pagePtr->psBottom-1,
                   pagePtr->psRight - pagePtr->psLeft + 2,
                   pagePtr->psTop - pagePtr->psBottom + 2);
    Blt_Pdf_Format(pdf, "%% Convert origin to upper-left of area\n");
    if (pagePtr->flags & PS_LANDSCAPE) {
        Blt_Pdf_Format(pdf, "1 -90 -1  %d %d cm\n",
                   pagePtr->psLeft,
                   pagePtr->psPaperHeight - pagePtr->psBottom);
    }
    Blt_Pdf_Format(pdf, 
                   "  1 0 0 1 0 %d cm\n"  /* Translate */
                   "  1 0 0 1 %d %d cm\n"  /* Translate */
                   "  %g 0 0 %g 0 0 cm\n",  /* Scale */
                   pagePtr->psPaperHeight,
                   pagePtr->psLeft, -pagePtr->psBottom,
                   PS_DEVICE_TO_PICA, -PS_DEVICE_TO_PICA);

    /* Turn on PDF measurements when computing the graph's layout. */
    Blt_Afm_SetPrinting(graphPtr->interp, TRUE);
}


static int
EndPdf(Blt_Pdf pdf)
{
    int id;
    Graph *graphPtr;
    
    /* Finish the content stream */
    Blt_Pdf_SetStreamFinish(pdf);
    Blt_Pdf_Append(pdf, 
                   "endstream\n"
                   "endobj\n\n");
    /* Length of content stream object */
    id = Blt_Pdf_NextObjectId(pdf);
    Blt_Pdf_Format(pdf, 
                   "%d 0 obj\n"
                   "  %ld\n"
                   "endobj\n\n",
                   id, Blt_Pdf_StreamLength(pdf));
    Blt_Pdf_Finish(pdf);

    /* Turn off PDF measurements when computing the graph's layout. */
    graphPtr = Blt_Pdf_GetClientData(pdf);
    Blt_Afm_SetPrinting(graphPtr->interp, FALSE);
    return TCL_OK;
}

static void
MarginsToPdf(Graph *graphPtr, Blt_Pdf pdf)
{
    Page *pagePtr = &graphPtr->pdfPage;
    XRectangle margin[4];

    Blt_Pdf_Append(pdf, "% Margins\n");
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
        Blt_Pdf_Format(pdf, "%% set fill color to '%s'\n",
                       Tk_NameOfColor(Blt_Bg_BorderColor(graphPtr->normalBg)));
        Blt_Pdf_SetFillColor(pdf, Blt_Bg_BorderColor(graphPtr->normalBg));
    } else {
        Blt_Pdf_Format(pdf, "%% No decs clear backrgound\n");
        Blt_Pdf_SetClearBackground(pdf);
    }
    Blt_Pdf_XFillRectangles(pdf, 4, margin);
    
    Blt_Pdf_Append(pdf, "% Interior 3D border\n");
    /* Interior 3D border */
    if (graphPtr->plotBorderWidth > 0) {
        Tk_3DBorder border;
        double x, y, w, h;

        x = graphPtr->x1 - graphPtr->plotBorderWidth;
        y = graphPtr->y1 - graphPtr->plotBorderWidth;
        w = (graphPtr->x2 - graphPtr->x1) + (2*graphPtr->plotBorderWidth);
        h = (graphPtr->y2 - graphPtr->y1) + (2*graphPtr->plotBorderWidth);
        border = Blt_Bg_Border(graphPtr->normalBg);
        Blt_Pdf_Draw3DRectangle(pdf, border, x, y, w, h,
                graphPtr->plotBorderWidth, graphPtr->plotRelief);
    }
    if (Blt_Graph_GetLegendSite(graphPtr) & LEGEND_MARGIN_MASK) {
        /*
         * Print the legend if we're using a site which lies in one of the
         * margins (left, right, top, or bottom) of the graph.
         */
        Blt_Graph_LegendToPdf(graphPtr, pdf);
    }
    if (graphPtr->title != NULL) {
        Blt_Pdf_Append(pdf, "% Graph title\n");
        Blt_Pdf_DrawText(pdf, graphPtr->title, &graphPtr->titleTextStyle, 
                (double)graphPtr->titleX, (double)graphPtr->titleY);
    }
    Blt_Graph_AxesToPdf(graphPtr, pdf);
    if ((pagePtr->flags & PS_DECORATIONS) &&
        (graphPtr->borderWidth > 0) && (graphPtr->relief != TK_RELIEF_FLAT)) {
        Blt_Pdf_Draw3DRectangle(pdf, Blt_Bg_Border(graphPtr->normalBg), 0, 0,
                graphPtr->width,
                graphPtr->height, graphPtr->borderWidth, graphPtr->relief);
    }
}

static int
GraphToPdf(Graph *graphPtr, const char *ident, Blt_Pdf pdf)
{
    double x, y, w, h;
    int result;
    Page *pagePtr = &graphPtr->pdfPage;
    
    result = TCL_OK;
    Blt_Pdf_SetClientData(pdf, graphPtr);
    /*   
     * We need to know how big a graph to print.  If the graph hasn't been
     * drawn yet, the width and height will be 1.  Instead use the
     * requested size of the widget.  The user can still override this with
     * the -width and -height options.
     */
    graphPtr->width = Tk_Width(graphPtr->tkwin);
    graphPtr->height = Tk_Height(graphPtr->tkwin);
    if (graphPtr->width < 2) {
        graphPtr->width = Tk_ReqWidth(graphPtr->tkwin);
    }
    if (graphPtr->height < 2) {
        graphPtr->height = Tk_ReqHeight(graphPtr->tkwin);
    }
    Blt_Pdf_ComputePageLayout(pagePtr, graphPtr->tkwin,
                              graphPtr->width, graphPtr->height);
    graphPtr->flags |= LAYOUT | RESET_WORLD;

    BeginPdf(pdf, graphPtr);
    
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
     * advantage of the higher DPI device.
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
            Blt_Pdf_Format(pdf, 
                           "  %g 0 0 %g 0 0 cm\n",  /* Scale */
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

    /* Determine rectangle of the plotting area for the graph window */
    x = graphPtr->x1 - graphPtr->plotBorderWidth;
    y = graphPtr->y1 - graphPtr->plotBorderWidth;

    w = (graphPtr->x2  - graphPtr->x1 + 1) + (2*graphPtr->plotBorderWidth);
    h = (graphPtr->y2 - graphPtr->y1  + 1) + (2*graphPtr->plotBorderWidth);


    Blt_Pdf_XSetFont(pdf, Blt_Ts_GetFont(graphPtr->titleTextStyle));

    Blt_Pdf_SetFillColor(pdf, Blt_Bg_BorderColor(graphPtr->plotBg));
    Blt_Pdf_Append(pdf,
                   "  q         % Save state for clipping to plot area\n");
    Blt_Pdf_Rectangle(pdf, x, y, w, h);
    Blt_Pdf_Append(pdf,
                   "  W\n"              /* Clip to plot area.*/
                   "  f\n");            /* Fill plot area background. */

    /* Draw the grid, elements, and markers in the plotting area. */
    Blt_Graph_GridsToPdf(graphPtr, pdf);
    Blt_Graph_MarkersToPdf(graphPtr, pdf, TRUE);
    if ((Blt_Graph_GetLegendSite(graphPtr) & LEGEND_PLOTAREA_MASK) && 
        (!Blt_Graph_LegendIsRaised(graphPtr))) {
        /* Print legend underneath elements and markers */
        Blt_Graph_LegendToPdf(graphPtr, pdf);
    }
    Blt_Graph_AxisLimitsToPdf(graphPtr, pdf);
    Blt_Graph_ElementsToPdf(graphPtr, pdf);
    if ((Blt_Graph_GetLegendSite(graphPtr) & LEGEND_PLOTAREA_MASK) && 
        (Blt_Graph_LegendIsRaised(graphPtr))) {
        /* Print legend above elements (but not markers) */
        Blt_Graph_LegendToPdf(graphPtr, pdf);
    }
    Blt_Graph_MarkersToPdf(graphPtr, pdf, FALSE);
    Blt_Graph_ActiveElementsToPdf(graphPtr, pdf);
    Blt_Pdf_Append(pdf,
                   "  Q         % Unset clipping\n\n");
    MarginsToPdf(graphPtr, pdf);
    EndPdf(pdf);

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
    Page *pagePtr = &graphPtr->pdfPage;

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
 *      A new PDF file is created.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    int flags = BLT_CONFIG_OBJV_ONLY;
    Page *pagePtr = &graphPtr->pdfPage;

    if (objc == 3) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)pagePtr, (Tcl_Obj *)NULL, flags);
    } else if (objc == 4) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)pagePtr, objv[3], flags);
    }
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
                "pdf", "Pdf", configSpecs, objc - 3, objv + 3,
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
 *      A new PDF file is created.
 *
 *---------------------------------------------------------------------------
 */
static int
OutputOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *buffer;
    Blt_Pdf pdf;
    Blt_DBuffer dbuffer;
    Page *pagePtr = &graphPtr->pdfPage;
    int closeChannel;
    Tcl_Channel channel;
    const char *fileName;               /* Name of file to write PDF
                                         * output If NULL, output is returned
                                         * via interp->result. */
    int length;

    fileName = NULL;                    /* Used to identify the output sink. */
    channel = NULL;
    closeChannel = FALSE;
    if (objc > 3) {
        fileName = Tcl_GetString(objv[3]);
        if (fileName[0] != '-') {
            if ((fileName[0] == '@') && (fileName[1] != '\0')) {
                int mode;
                
                channel = Tcl_GetChannel(interp, fileName+1, &mode);
                if (channel == NULL) {
                    return TCL_ERROR;
                }
                if ((mode & TCL_WRITABLE) == 0) {
                    Tcl_AppendResult(interp, "channel \"", fileName, 
                        "\" not opened for writing", (char *)NULL);
                    return TCL_ERROR;
                }
            } else {
                channel = Tcl_OpenFileChannel(interp, fileName, "w", 0666);
                if (channel == NULL) {
                    return TCL_ERROR;
                }
                if (Tcl_SetChannelOption(interp, channel, "-translation",
                                         "binary") != TCL_OK) {
                    return TCL_ERROR;
                }
                closeChannel = TRUE;
            }
            objv++, objc--;          /* First argument is the file name. */
        }
    }

    dbuffer = Blt_DBuffer_Create();
    pdf = Blt_Pdf_Create(graphPtr->interp, Tk_Class(graphPtr->tkwin), pagePtr,
                         dbuffer);
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
                "pdf", "Pdf", configSpecs, objc - 3, objv + 3,
                (char *)pagePtr, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        return TCL_ERROR;
    }
    if (GraphToPdf(graphPtr, fileName, pdf) != TCL_OK) {
        goto error;
    }
    buffer = Blt_Pdf_GetValue(pdf, &length);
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
        if (closeChannel) {
            Tcl_Close(interp, channel);
        }
    } else {
        Tcl_SetStringObj(Tcl_GetObjResult(interp), buffer, length);
    }
    Blt_Pdf_Destroy(pdf);
    Blt_DBuffer_Destroy(dbuffer);
    return TCL_OK;

  error:
    if (channel != NULL) {
        Tcl_Close(interp, channel);
    }
    Blt_Pdf_Destroy(pdf);
    Blt_DBuffer_Destroy(dbuffer);
    return TCL_ERROR;
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_PdfOp --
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
 *      graphName pdf output -data -file 
 *      graphName pdf cget option
 *      graphName pdf configure option value ...
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec pdfOps[] =
{
    {"cget",      2, CgetOp,      4, 4, "option",},
    {"configure", 2, ConfigureOp, 3, 0, "?option value ...?",},
    {"output",    1, OutputOp,    3, 0, "?fileName? ?option value ...?",},
};

static int numPdfOps = sizeof(pdfOps) / sizeof(Blt_OpSpec);

int
Blt_Graph_PdfOp(ClientData clientData, Tcl_Interp *interp, int objc, 
                Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numPdfOps, pdfOps, BLT_OP_ARG2, objc,
        objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    result = (*proc) (clientData, interp, objc, objv);
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_InitPdf --
 *
 *      Creates a PDF structure.
 *
 * Results:
 *      Always TCL_OK.
 *
 * Side effects:
 *      A new PD structure is created and the page configuration options
 *      are initialized.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_InitPdf(Graph *graphPtr)
{
    Page *pagePtr = &graphPtr->pdfPage;

    pagePtr->flags = PS_CENTER | PS_EXPORT_ALPHA;
    pagePtr->level = 1;
    if (Blt_ConfigureComponentFromObj(graphPtr->interp, graphPtr->tkwin,
        "pdf", "Pdf", configSpecs, 0, (Tcl_Obj **)NULL,
        (char *)pagePtr, 0) != TCL_OK) {
        Blt_Free(pagePtr);
    }
}

void
Blt_Graph_DestroyPdf(Graph*graphPtr)
{
    Page *pagePtr = &graphPtr->pdfPage;

    if (pagePtr != NULL) {
        Blt_FreeOptions(configSpecs, (char *)pagePtr, graphPtr->display, 0);
    }
}

