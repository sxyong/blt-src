/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrContour.c --
 *
 * This module implements contour elements for the BLT graph widget.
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

#define mul257(i)       (((int)(i) << 8) + ((int)(i)))

#define BUILD_BLT_TK_PROCS 1
#include "bltInt.h"

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#ifdef HAVE_STDLIB_H
  #include <stdlib.h>
#endif /* HAVE_STDLIB_H */

#include <X11/Xutil.h>
#include "bltAlloc.h"
#include "bltMath.h"
#include "bltPool.h"
#include "bltChain.h"
#include "bltHash.h"
#include "bltBind.h"
#include "bltBg.h"
#include "bltOp.h"
#include "bltImage.h"
#include "bltPalette.h"
#include "bltPicture.h"
#include "bltPainter.h"
#include "tkDisplay.h"
#include "bltPdf.h"
#include "bltPs.h"
#include "bltSvg.h"
#include "bltGraph.h"
#include "bltPicture.h"
#include "bltGrAxis.h"
#include "bltGrLegd.h"
#include "bltGrElem.h"
#include "bltGrIsoline.h"
#include "bltMesh.h"
#include "bltVector.h"

#define DEBUG_CUTLINE 0

/* Use to compute symbol for isolines. */
#define SQRT_PI         1.77245385090552
#define S_RATIO         0.886226925452758

/* Special color values for isolines. */
#define ALLOW_DEFAULT   1
#define PEN(e)          ((((e)->penPtr == NULL) ? \
                          (e)->builtinPenPtr : (e)->penPtr))

/*
 * XDrawLines() points: XMaxRequestSize(dpy) - 3
 * XFillPolygon() points:  XMaxRequestSize(dpy) - 4
 * XDrawSegments() segments:  (XMaxRequestSize(dpy) - 3) / 2
 * XDrawRectangles() rectangles:  (XMaxRequestSize(dpy) - 3) / 2
 * XFillRectangles() rectangles:  (XMaxRequestSize(dpy) - 3) / 2
 * XDrawArcs() or XFillArcs() arcs:  (XMaxRequestSize(dpy) - 3) / 3
 */

#define MAX_DRAWPOINTS(d)       Blt_MaxRequestSize(d, sizeof(XPoint))
#define MAX_DRAWLINES(d)        Blt_MaxRequestSize(d, sizeof(XPoint))
#define MAX_DRAWPOLYGON(d)      Blt_MaxRequestSize(d, sizeof(XPoint))
#define MAX_DRAWSEGMENTS(d)     Blt_MaxRequestSize(d, sizeof(XSegment))
#define MAX_DRAWRECTANGLES(d)   Blt_MaxRequestSize(d, sizeof(XRectangle))
#define MAX_DRAWARCS(d)         Blt_MaxRequestSize(d, sizeof(XArc))

/* Trace flags. */
#define RECOUNT         (1<<10)         /* Trace needs to be fixed. */

/* Flags for trace's point and segments. */
#define VISIBLE         (1<<0)          /* Point is visible on-screen. */
#define KNOT            (1<<1)          /* Point is a knot, an original data
                                         * point. */
#define SYMBOL          (1<<2)          /* Point is designated to be drawn
                                         * with a symbol. This is only used
                                         * when reqMaxSymbols is
                                         * non-zero. */
#define ACTIVE_POINT    (1<<3)          /* Point is active. This is only
                                         * used when numActivePoints is
                                         * greater than zero. */
#define ISOLINES        (1<<12)         /* Draw isolines on top of the
                                         * mesh. */
#define COLORMAP        (1<<13)         /* Fill the triangles of the
                                         * mesh. */
#define BOUNDARY        (1<<14)         /* Draw the convex hull
                                         * representing the outer boundary
                                         * of the mesh. */
#define WIREFRAME       (1<<20)         /* Draw the edges of the triangular
                                         * mesh. */
#define TRIANGLES       (1<<21)         /* Map mesh. */
#define VALUES          (1<<16)         /* Display the z-values at the
                                         * vertices of the mesh. */
#define SYMBOLS         (1<<17)         /* Draw the symbols on top of the
                                         * isolines. */
#define PALETTE         (1<<18)         /* Use the interpolated palette color 
                                         * for the isolines. */

#define DRAWN(t,f)      (((f) & (t)->drawFlags) == (t)->drawFlags)
#define imul8x8(a,b,t)  ((t) = (a)*(b)+128,(((t)+((t)>>8))>>8))
#define CLAMP(c)        ((((c) < 0) ? 0 : ((c) > 255) ? 255 : (c)))

#define Ax elemPtr->vertices[t->a].x
#define Bx elemPtr->vertices[t->b].x
#define Cx elemPtr->vertices[t->c].x
#define Ay elemPtr->vertices[t->a].y
#define By elemPtr->vertices[t->b].y
#define Cy elemPtr->vertices[t->c].y
#define Az elemPtr->vertices[t->a].z
#define Bz elemPtr->vertices[t->b].z
#define Cz elemPtr->vertices[t->c].z

typedef struct _ContourElement ContourElement;
typedef struct _ContourPen ContourPen;
typedef struct _Blt_Picture Pict;

/* 
 * Vertex -- 
 *
 *      Represents a vertex of a triangle in the mesh. It contains the
 *      converted screen coordinates of the point and an index back into
 *      the array of field values (z) and x and y coordinate arrays.  It
 *      also contains the associated interpolated color for this point.
 */
typedef struct {
    int index;                          /* Index to the array of values
                                         * (also arrays of original x and y
                                         * coordinates). */
    unsigned int flags;                 /* Flags for vertex. */
    float x, y, z;                      /* Screen coordinates of this point
                                         * in the mesh and it's normalized
                                         * [0..1] value. */
    Blt_Pixel color;                    /* Color at this vertex. */
}  Vertex;

typedef struct {
    int a, b, c;                        /* Indices of the vectices that
                                         * form the triangle. */
    float min, max;                     /* Minimum and maximum z field
                                         * values, used to sort the
                                         * triangles. */
    unsigned int flags;
    int index;
} Triangle;

typedef struct {
    int a, b;                           /* Indices of the vertices that
                                         * form the edge. */
    int64_t A, B, C;                    /* Coefficents of edge equation. */
} Edge;

typedef struct {
    int a, b;                           /* Indices of the vertices that
                                         * form the edge. */
} EdgeKey;

typedef struct {
    float x, y;                         /* Coordinates of point. */
} PointKey;

/* 
 * Trace -- 
 *
 *      Represents a polyline of connected line segments using the same
 *      line and symbol style.  They are stored in a chain of traces.
 */
typedef struct {
    ContourElement *elemPtr;
    TracePoint *head, *tail;
    int numPoints;                      /* # of points in the trace. */
    Blt_ChainLink link;                 /* Pointer of this entry in the
                                         * chain of traces. */
    ContourPen *penPtr;
    unsigned short flags;               /* Flags associated with a trace
                                         * are described blow. */
    unsigned short drawFlags;           /* Flags for individual points and
                                         * segments when drawing the
                                         * trace. */
} Trace;

/* HIDDEN               (1<<0) */
#define ABSOLUT         (1<<4)
/* ACTIVE               (1<<6) */


struct _ContourPen {
    GraphObject obj;
    const char *typeId;                 /* String token identifying the
                                         * type of pen */
    unsigned int flags;                 /* Indicates if the pen element is
                                         * active or normal */
    int refCount;                       /* Reference count for elements
                                         * using this pen. */
    Blt_HashEntry *hashPtr;

    Blt_ConfigSpec *configSpecs;        /* Configuration specifications */

    PenConfigureProc *configProc;
    PenDestroyProc *destroyProc;
    XColor *disabledColor;

    /* Symbol attributes. */
    Symbol symbol;                      /* Element symbol type */

    /* Trace attributes. */
    Blt_Dashes traceDashes;             /* Dash on-off list value */
    XColor *traceColor;                 /* Line segment color */
    XColor *traceOffColor;              /* Line segment dash gap color */
    GC traceGC;                         /* Line segment graphics context */
    GC disabledTraceGC;                 /* Line segment graphics context */
    int traceWidth;                     /* Width of the line segments. If
                                         * lineWidth is 0, no line will be
                                         * drawn, only symbols. */

    /* Show value attributes. */
    unsigned int valueFlags;            /* Indicates whether to display
                                         * text of the data value.  Values
                                         * are x, y, both, or none. */
    const char *valueFormat;            /* A printf format string. */
    TextStyle valueStyle;               /* Text attributes (color, font,
                                         * rotation, etc.) of the value. */
    Tcl_Obj *colorObjPtr;               /* Default color name.  May be
                                         * "auto" to automatically rotate
                                         * through different colors. */
    Tcl_Obj *outlineObjPtr;             /* Color for the 3D border outline
                                         * and the stipple.  "defcolor" 
                                         * selects the -color value. */
    Tcl_Obj *fillObjPtr;                /* Color for the background of the
                                         * bar. May be "". "defcolor" selects
                                         * the -color value. */
    Tcl_Obj *valueObjPtr;               /* Color for the value text.
                                         * "defcolor" selects the -color
                                         * value. */
    Tcl_Obj *traceObjPtr;               /* Color for the trace. "defcolor" 
                                         * selects the -color
                                         * value. */
    Tcl_Obj *traceOffObjPtr;            /* Color for the off dash trace.
                                         * May be "". "defcolor" selects
                                         * the -color value. */
};

typedef struct {
    ClassId classId;
    unsigned int flags;
    int numSegments;

    Isoline *isoPtr;
    ContourElement *elemPtr;

    Blt_HashEntry *hashPtr;		/* Pointer to entry in contour
					 * element's hash table */
    double relValue;                    /* Relative value 0..1 of the
                                         * isoline. */
    Blt_ChainLink link;                 /* This item in list of isolines. */
    Blt_Chain traces;                   /* Set of traces that describe the
                                         * polyline(s) that represent the
                                         * isoline. */
    void *segments;                     /* Segments used for isolines. */

    Blt_Pixel paletteColor;
    double reqMin, reqMax;
} ContourIsoline;

struct _ContourElement {
    GraphObject obj;                  /* Must be first field in element. */
    unsigned int flags;         
    Blt_HashEntry *hashPtr;

    /* Fields specific to elements. */
    Blt_ChainLink link;                 /* Element's link in display list. */
    const char *label;                  /* Label displayed in legend. There
                                         * may be sub-labels for each
                                         * contour range/value. */
    Axis2d axes;                        /* X-axis and Y-axis mapping the
                                         * element */
    ElemValues z, dummy1, w;            /* Contains array of floating point
                                         * graph coordinate values. Also
                                         * holds min/max and the number of
                                         * coordinates */
    Blt_HashTable activeTable;          /* Table of indices that indicate
                                         * the data points are active
                                         * (drawn with "active" colors). */
    int numActiveIndices;               /* # of active data points.
                                         * Special case: if
                                         * numActiveIndices < 0 and the
                                         * active bit is set in "flags",
                                         * then all data * points are drawn
                                         * active. */
    ElementProcs *procsPtr;
    Blt_ConfigSpec *configSpecs;        /* Configuration specifications. */
    ContourPen *activePenPtr;           /* Standard Pens */
    ContourPen *penPtr;
    ContourPen *builtinPenPtr;
    Blt_Chain dummy2;                   /* Placeholder: Palette of pens. */
    int scaleSymbols;                   /* If non-zero, the symbols will
                                         * scale in size as the graph is
                                         * zoomed in/out.  */
    double xRange, yRange;              /* Initial X-axis and Y-axis
                                         * ranges: used to scale the size
                                         * of element's symbol. */
    int state;

    /* Contour-specific fields. */
    ContourPen builtinPen;
    Axis *zAxisPtr;
    int reqMaxSymbols;                  /* Indicates the interval the draw
                                         * symbols.  Zero (and one) means draw
                                         * all symbols. */

    Blt_Mesh mesh;                      /* Mesh associated with contour
                                         * data set. */
    Blt_Pool pointPool;                 /* Pool of the points used in the
                                         * traces formed by the isolines. */
    Blt_Pool segmentPool;
    Blt_Chain hullTraces;               /* List of traces representing the 
                                         * boundary of the contour.  */
    Vertex *vertices;                   /* Vertices of mesh converted to
                                         * screen coordinates. */
    Triangle *triangles;                /* Triangles of the */
    Segment2d *wires;                   /* Segments (in screen coordinates)
                                         * forming the wireframe of the
                                         * mesh.  */
    int numWires;                       /* # of segments in above array. */
    int numVertices;                    /* # of vertices in above array. */
    int numTriangles;                   /* # of triangles in the above
                                         * array. */
    int nextIsoline;
    const char *valueFormat;            /* A printf format string. */
    TextStyle valueStyle;               /* Text attributes (color, font,
                                         * rotation, etc.) of the value. */
    ContourPen *boundaryPenPtr;
    Blt_Picture picture;
    Blt_Painter painter;
    float opacity;                      /* Global alpha to be used.  By
                                         * default all triangles are
                                         * opaque. * */
    ContourIsoline *activePtr;
    struct _Blt_Tags isoTags;           /* Table of tags. */
    Blt_Chain isolines;

    /* Mesh attributes. */
    Blt_Dashes meshDashes;              /* Dash on-off list value */
    XColor *meshColor;                  /* Line segment color */
    XColor *meshOffColor;               /* Line segment dash gap color */
    GC meshGC;                          /* Line segment graphics context */
    int meshWidth;                      /* Width of the line segments. If
                                         * lineWidth is 0, no line will be
                                         * drawn, only symbols. */
};

static Blt_OptionFreeProc FreePenColorsProc;
static Blt_OptionParseProc ObjToPenColorsProc;
static Blt_OptionPrintProc PenColorsToObjProc;
static Blt_CustomOption penColorsOption = {
    ObjToPenColorsProc, PenColorsToObjProc, FreePenColorsProc, (ClientData)0
};

static Blt_OptionFreeProc FreeIsolinesProc;
static Blt_OptionParseProc ObjToIsolinesProc;
static Blt_OptionPrintProc IsolinesToObjProc;
static Blt_CustomOption isolinesOption = {
    ObjToIsolinesProc, IsolinesToObjProc, FreeIsolinesProc, (ClientData)0
};

static Blt_OptionFreeProc FreeMesh;
static Blt_OptionParseProc ObjToMesh;
static Blt_OptionPrintProc MeshToObj;
static Blt_CustomOption meshOption = {
    ObjToMesh, MeshToObj, FreeMesh, (ClientData)0
};

BLT_EXTERN Blt_CustomOption bltElementOption;
BLT_EXTERN Blt_CustomOption bltElementSymbolOption;
BLT_EXTERN Blt_CustomOption bltContourPenOption;
BLT_EXTERN Blt_CustomOption bltElementTagsOption;
BLT_EXTERN Blt_CustomOption bltLimitOption;
BLT_EXTERN Blt_CustomOption bltValuePairsOption;
BLT_EXTERN Blt_CustomOption bltValuesOption;
BLT_EXTERN Blt_CustomOption bltXAxisOption;
BLT_EXTERN Blt_CustomOption bltYAxisOption;
BLT_EXTERN Blt_CustomOption bltZAxisOption;

#define DEF_ACTIVE_PEN          "activeIsoline"
#define DEF_AXIS_X              "x"
#define DEF_AXIS_Y              "y"
#define DEF_AXIS_Z              "z"
#define DEF_BACKGROUND          "navyblue"
#define DEF_FOREGROUND          "blue"
#define DEF_HIDE                "no"
#define DEF_ISOLINES            (char *)NULL
#define DEF_LABEL_RELIEF        "flat"
#define DEF_MAX_SYMBOLS         "0"
#define DEF_MESH                (char *)NULL
#define DEF_MESH_COLOR          RGB_BLACK
#define DEF_MESH_DASHES         (char *)NULL
#define DEF_MESH_LINEWIDTH      "1"
#define DEF_MESH_OFFDASH_COLOR  (char *)NULL
#define DEF_NORMAL_STIPPLE      ""
#define DEF_OPACITY             "100.0"
#define DEF_RELIEF              "raised"
#define DEF_SCALE_SYMBOLS       "yes"
#define DEF_SHOW                "yes"
#define DEF_SHOW_BOUNDARY       "0"
#define DEF_SHOW_COLORMAP       "1"
#define DEF_SHOW_ERRORBARS      "both"
#define DEF_SHOW_ISOLINES       "1"
#define DEF_SHOW_SYMBOLS        "0"
#define DEF_SHOW_VALUES         "0"
#define DEF_SHOW_WIREFRAME      "0"
#define DEF_USE_PALETTE         "0"
#define DEF_STATE               "normal"
#define DEF_TAGS                "all"
#define DEF_WIDTH               "0.0"

#define DEF_PEN_ACTIVE_COLOR            RGB_RED
#define DEF_PEN_ACTIVE_SYMBOL           "circle"
#define DEF_PEN_DASHES                  (char *)NULL
#define DEF_PEN_DIRECTION               "both"
#define DEF_PEN_DISABLED_COLOR          "gray40"
#define DEF_PEN_LINEWIDTH               "1"
#define DEF_PEN_LINE_COLOR              "defcolor"
#define DEF_PEN_NORMAL_COLOR            "auto"
#define DEF_PEN_OFFDASH_COLOR           ""
#define DEF_PEN_OUTLINE_WIDTH           "1"
#define DEF_PEN_PIXELS                  "0.05i"
#define DEF_PEN_SHOW_VALUES             "no"
#define DEF_PEN_SHOW_SYMBOLS            "0"
#define DEF_PEN_SYMBOL                  "none"
#define DEF_PEN_SYMBOL_FILL_COLOR       "defcolor"
#define DEF_PEN_SYMBOL_OUTLINE_COLOR    "defcolor"
#define DEF_PEN_TRACE_COLOR             "defcolor"
#define DEF_PEN_TYPE                    "line"
#define DEF_PEN_VALUE_ANCHOR            "s"
#define DEF_PEN_VALUE_ANGLE             (char *)NULL
#define DEF_PEN_VALUE_COLOR             RGB_BLACK
#define DEF_PEN_VALUE_FONT              STD_FONT_NUMBERS
#define DEF_PEN_VALUE_FORMAT            "%g"

static Blt_ConfigSpec penSpecs[] =
{
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_NORMAL_COLOR, 
        Blt_Offset(ContourPen, colorObjPtr), NORMAL_PEN, &penColorsOption},
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_ACTIVE_COLOR, 
        Blt_Offset(ContourPen, colorObjPtr), ACTIVE_PEN, &penColorsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_PEN_DASHES, 
        Blt_Offset(ContourPen, traceDashes), BLT_CONFIG_NULL_OK | ALL_PENS},
    {BLT_CONFIG_COLOR, "-disabledcolor", "disabledColor", "DisabledColor",
       DEF_PEN_DISABLED_COLOR, Blt_Offset(ContourPen, disabledColor), ALL_PENS},
    {BLT_CONFIG_OBJ, "-fill", "fill", "Fill", DEF_PEN_SYMBOL_FILL_COLOR, 
        Blt_Offset(ContourPen, fillObjPtr), ALL_PENS},
    {BLT_CONFIG_OBJ, "-linecolor", "lineColor", "LineColor", DEF_PEN_LINE_COLOR,
        Blt_Offset(ContourPen, traceObjPtr), ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth", 
        DEF_PEN_LINEWIDTH, Blt_Offset(ContourPen, traceWidth), 
        ALL_PENS | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-offdash", "offDash", "OffDash", DEF_PEN_OFFDASH_COLOR,
        Blt_Offset(ContourPen, traceOffObjPtr), ALL_PENS},
    {BLT_CONFIG_OBJ, "-outline", "outline", "Outline",
        DEF_PEN_SYMBOL_OUTLINE_COLOR,
        Blt_Offset(ContourPen, outlineObjPtr), ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-outlinewidth", "outlineWidth", "OutlineWidth",
        DEF_PEN_OUTLINE_WIDTH, Blt_Offset(ContourPen, symbol.outlineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT | ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-pixels", "pixels", "Pixels", DEF_PEN_PIXELS, 
        Blt_Offset(ContourPen, symbol.size), ALL_PENS},
    {BLT_CONFIG_CUSTOM, "-symbol", "symbol", "Symbol", DEF_PEN_SYMBOL, 
        Blt_Offset(ContourPen, symbol),
        BLT_CONFIG_DONT_SET_DEFAULT | NORMAL_PEN, &bltElementSymbolOption},
    {BLT_CONFIG_CUSTOM, "-symbol", "symbol", "Symbol", DEF_PEN_ACTIVE_SYMBOL, 
        Blt_Offset(ContourPen, symbol),
        BLT_CONFIG_DONT_SET_DEFAULT | ACTIVE_PEN, &bltElementSymbolOption},
    {BLT_CONFIG_STRING, "-type", (char *)NULL, (char *)NULL, DEF_PEN_TYPE, 
        Blt_Offset(Pen, typeId), ALL_PENS | BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_ANCHOR, "-valueanchor", "valueAnchor", "ValueAnchor",
        DEF_PEN_VALUE_ANCHOR, Blt_Offset(ContourPen, valueStyle.anchor), 
        ALL_PENS},
    {BLT_CONFIG_OBJ, "-valuecolor", "valueColor", "ValueColor",
        DEF_PEN_VALUE_COLOR, Blt_Offset(ContourPen, valueObjPtr), ALL_PENS},
    {BLT_CONFIG_FONT, "-valuefont", "valueFont", "ValueFont",
        DEF_PEN_VALUE_FONT, Blt_Offset(ContourPen, valueStyle.font), ALL_PENS},
    {BLT_CONFIG_STRING, "-valueformat", "valueFormat", "ValueFormat",
        DEF_PEN_VALUE_FORMAT, Blt_Offset(ContourPen, valueFormat),
        ALL_PENS | BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_FLOAT, "-valuerotate", "valueRotate", "ValueRotate",
        DEF_PEN_VALUE_ANGLE, Blt_Offset(ContourPen, valueStyle.angle), 
        ALL_PENS},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static Blt_ConfigSpec contourSpecs[] =
{
    {BLT_CONFIG_CUSTOM, "-activepen", "activePen", "ActivePen",
        DEF_ACTIVE_PEN, Blt_Offset(ContourElement, activePenPtr),
        BLT_CONFIG_NULL_OK, &bltContourPenOption},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_NORMAL_COLOR, 
        Blt_Offset(ContourElement, builtinPen.colorObjPtr), 0,
        &penColorsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_PEN_DASHES, 
        Blt_Offset(ContourElement, builtinPen.traceDashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-disabledcolor", "disabledColor", "DisabledColor",
       DEF_PEN_DISABLED_COLOR,
       Blt_Offset(ContourElement, builtinPen.disabledColor), 0},
    {BLT_CONFIG_OBJ, "-fill", "fill", "Fill", DEF_PEN_SYMBOL_FILL_COLOR, 
        Blt_Offset(ContourElement, builtinPen.fillObjPtr), 0},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_HIDE, 
        Blt_Offset(ContourElement, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_CUSTOM, "-isolines", "isolines", "Isolines", DEF_ISOLINES, 
        Blt_Offset(ContourElement, isolines), NORMAL_PEN, &isolinesOption},
    {BLT_CONFIG_STRING, "-label", "label", "Label", (char *)NULL, 
        Blt_Offset(ContourElement, label), BLT_CONFIG_NULL_OK},
     {BLT_CONFIG_OBJ, "-linecolor", "lineColor", "LineColor",
        DEF_PEN_LINE_COLOR, Blt_Offset(ContourElement, builtinPen.traceObjPtr),
        0},
  {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_PEN_LINEWIDTH, Blt_Offset(ContourElement, builtinPen.traceWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_AXIS_X, 
        Blt_Offset(ContourElement, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_AXIS_Y, 
        Blt_Offset(ContourElement, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapz", "mapZ", "MapZ", DEF_AXIS_Z, 
        Blt_Offset(ContourElement, zAxisPtr), 0, &bltZAxisOption},
    {BLT_CONFIG_INT_NNEG, "-maxsymbols", "maxSymbols", "MaxSymbols",
        DEF_MAX_SYMBOLS, Blt_Offset(ContourElement, reqMaxSymbols),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mesh", "mesh", "Mesh", DEF_MESH, 
        Blt_Offset(ContourElement, mesh), BLT_CONFIG_NULL_OK, &meshOption},
    {BLT_CONFIG_COLOR, "-meshcolor", "meshcolor", "MeshColor", DEF_MESH_COLOR, 
        Blt_Offset(ContourElement, meshColor), 0},
    {BLT_CONFIG_COLOR, "-meshoffdashcolor", "meshOffDashColor", 
        "MeshOffDashColor", DEF_MESH_OFFDASH_COLOR, 
        Blt_Offset(ContourElement, meshOffColor), BLT_CONFIG_NULL_OK}, 
    {BLT_CONFIG_PIXELS_NNEG, "-meshlinewidth", "meshLineWidth", "MeshLineWidth",
        DEF_MESH_LINEWIDTH, Blt_Offset(ContourElement, meshWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_DASHES, "-meshdashes", "meshDashes", "MeshDashes", 
        DEF_MESH_DASHES, Blt_Offset(ContourElement, meshDashes), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_OBJ, "-offdash", "offDash", "OffDash", DEF_PEN_OFFDASH_COLOR, 
        Blt_Offset(ContourElement, builtinPen.traceOffObjPtr), 0},
    {BLT_CONFIG_FLOAT, "-opacity", "opacity", "Opacity", DEF_OPACITY, 
        Blt_Offset(ContourElement, opacity), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-outline", "outline", "Outline",
        DEF_PEN_SYMBOL_OUTLINE_COLOR, 
        Blt_Offset(ContourElement, builtinPen.outlineObjPtr), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-outlinewidth", "outlineWidth", "OutlineWidth",
        DEF_PEN_OUTLINE_WIDTH, 
        Blt_Offset(ContourElement, builtinPen.symbol.outlineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-pen", "pen", "Pen", (char *)NULL, 
        Blt_Offset(ContourElement, penPtr), BLT_CONFIG_NULL_OK, 
        &bltContourPenOption},
    {BLT_CONFIG_PIXELS_NNEG, "-pixels", "pixels", "Pixels", DEF_PEN_PIXELS, 
        Blt_Offset(ContourElement, builtinPen.symbol.size), GRAPH | STRIPCHART}, 
    {BLT_CONFIG_BOOLEAN, "-scalesymbols", "scaleSymbols", "ScaleSymbols",
        DEF_SCALE_SYMBOLS, Blt_Offset(ContourElement, scaleSymbols),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMASK_INVERT, "-show", "show", "show", DEF_SHOW, 
        Blt_Offset(ContourElement, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_STATE, 
        Blt_Offset(ContourElement, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-symbol", "symbol", "Symbol", DEF_PEN_SYMBOL, 
        Blt_Offset(ContourElement, builtinPen.symbol), 
        BLT_CONFIG_DONT_SET_DEFAULT, &bltElementSymbolOption},
    {BLT_CONFIG_BITMASK, "-usepalette", "usePalette", "UsePalette",
        DEF_USE_PALETTE, Blt_Offset(ContourElement, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)PALETTE},
    {BLT_CONFIG_ANCHOR, "-valueanchor", "valueAnchor", "ValueAnchor",
        DEF_PEN_VALUE_ANCHOR, 
        Blt_Offset(ContourElement, builtinPen.valueStyle.anchor), 0},
    {BLT_CONFIG_OBJ, "-valuecolor", "valueColor", "ValueColor",
        DEF_PEN_VALUE_COLOR, Blt_Offset(ContourElement, builtinPen.valueObjPtr),
        0},
    {BLT_CONFIG_FONT, "-valuefont", "valueFont", "ValueFont",
        DEF_PEN_VALUE_FONT, 
        Blt_Offset(ContourElement, builtinPen.valueStyle.font), 0},
    {BLT_CONFIG_STRING, "-valueformat", "valueFormat", "ValueFormat",
        DEF_PEN_VALUE_FORMAT, 
        Blt_Offset(ContourElement, builtinPen.valueFormat),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_FLOAT, "-valuerotate", "valueRotate", "ValueRotate",
        DEF_PEN_VALUE_ANGLE, 
        Blt_Offset(ContourElement, builtinPen.valueStyle.angle), 0},
    {BLT_CONFIG_CUSTOM, "-weights", "weights", "Weights", (char *)NULL, 
        Blt_Offset(ContourElement, w), 0, &bltValuesOption},
    {BLT_CONFIG_BITMASK, "-showboundary", "showBoundary", "ShowBoundary",
        DEF_SHOW_BOUNDARY, Blt_Offset(ContourElement, flags), 0,
        (Blt_CustomOption *)BOUNDARY},
    {BLT_CONFIG_BITMASK, "-showcolormap", "showColormap", "ShowColormap",
        DEF_SHOW_COLORMAP, Blt_Offset(ContourElement, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)COLORMAP},
    {BLT_CONFIG_BITMASK, "-showisolines", "showIsolines", "ShowIsolines",
        DEF_SHOW_ISOLINES, Blt_Offset(ContourElement, flags),
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)ISOLINES},
    {BLT_CONFIG_BITMASK, "-showsymbols", "showSymbols", "ShowSymbols",
        DEF_SHOW_SYMBOLS, Blt_Offset(ContourElement, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)SYMBOLS},
    {BLT_CONFIG_BITMASK, "-showvalues", "showValues", "ShowValues",
        DEF_SHOW_VALUES, Blt_Offset(ContourElement, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)VALUES},
    {BLT_CONFIG_BITMASK, "-showwireframe", "showWireframe", "ShowWireframe",
        DEF_SHOW_WIREFRAME, Blt_Offset(ContourElement, flags), 
        BLT_CONFIG_DONT_SET_DEFAULT, (Blt_CustomOption *)WIREFRAME},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_TAGS, 0,
        BLT_CONFIG_NULL_OK, &bltElementTagsOption},
    {BLT_CONFIG_CUSTOM, "-values", "values", "Values", (char *)NULL, 
        Blt_Offset(ContourElement, z), 0, &bltValuesOption},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

/* Forward declarations */
static PenConfigureProc ConfigurePenProc;
static PenDestroyProc DestroyPenProc;
static ElementNearestProc NearestProc;
static ElementConfigProc ConfigureProc;
static ElementDestroyProc DestroyProc;
static ElementDrawProc DrawActiveProc;
static ElementDrawProc DrawProc;
static ElementDrawSymbolProc DrawSymbolProc;
/* static ElementFindProc *FindProc; */
static ElementExtentsProc ExtentsProc;
static ElementToPostScriptProc ActiveToPostScriptProc;
static ElementToPostScriptProc NormalToPostScriptProc;
static ElementSymbolToPostScriptProc SymbolToPostScriptProc;
static ElementToPdfProc ActiveToPdfProc;
static ElementToPdfProc NormalToPdfProc;
static ElementSymbolToPdfProc SymbolToPdfProc;
static ElementToSvgProc ActiveToSvgProc;
static ElementToSvgProc NormalToSvgProc;
static ElementSymbolToSvgProc SymbolToSvgProc;
static ElementMapProc MapProc;

static void DrawTriangle(ContourElement *elemPtr, Blt_Picture picture, 
        Triangle *t, int xOffset, int yOffset);

INLINE static int
IsBetween(double x, double min, double max)
{
    double range;

    range = max - min;
    if (range < DBL_EPSILON) {
        return (FABS(max - x) >= DBL_EPSILON);
    } else {
        double t;

        t = (x - min) / range;
        if ((t > 0.0) && (t < 1.0)) {
            return TRUE;
        }
        if ((Blt_AlmostEquals(t, 0.0)) || (Blt_AlmostEquals(t, 1.0))) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
 *---------------------------------------------------------------------------
 * Custom option parse and print procedures
 *---------------------------------------------------------------------------
 */
/*
 *---------------------------------------------------------------------------
 *
 * MeshChangedProc
 *
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
MeshChangedProc(Blt_Mesh mesh, ClientData clientData, unsigned int flags)
{
    ContourElement *elemPtr = clientData;

    elemPtr->flags |= MAP_PENDING | TRIANGLES;
    elemPtr->obj.graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    Blt_Graph_EventuallyRedraw(elemPtr->obj.graphPtr);
}

/*ARGSUSED*/
static void
FreeMesh(ClientData clientData, Display *display, char *widgRec, int offset)
{
    Blt_Mesh *meshPtr = (Blt_Mesh *)(widgRec + offset);
    ContourElement *elemPtr = (ContourElement *)widgRec;

    Blt_Mesh_DeleteNotifier(*meshPtr, MeshChangedProc, elemPtr);
    *meshPtr = NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToMesh --
 *
 *      Convert the string representation of a mesh into its token.
 *
 * Results:
 *      The return value is a standard TCL result.  The mesh token is
 *      written into the widget record.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToMesh(
    ClientData clientData,              /* Not used. */
    Tcl_Interp *interp,                 /* Interpreter where to send
                                         * results. */
    Tk_Window tkwin,                    /* Not used. */
    Tcl_Obj *objPtr,                    /* String representing symbol type */
    char *widgRec,                      /* Element information record */
    int offset,                         /* Offset to field in structure */
    int flags)                          /* Not used. */
{
    Blt_Mesh *meshPtr = (Blt_Mesh *)(widgRec + offset);
    ContourElement *elemPtr = (ContourElement *)widgRec;
    const char *string;
    
    string = Tcl_GetString(objPtr);
    if ((string == NULL) || (string[0] == '\0')) {
        FreeMesh(clientData, Tk_Display(tkwin), widgRec, offset);
        return TCL_OK;
    }
    if (Blt_GetMeshFromObj(interp, objPtr, meshPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    Blt_Mesh_CreateNotifier(*meshPtr, MeshChangedProc, elemPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MeshToObj --
 *
 *      Convert the mesh token into a string.
 *
 * Results:
 *      The string representing the symbol type or line style is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
MeshToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          char *widgRec, int offset, int flags)
{
    Blt_Mesh mesh = *(Blt_Mesh *)(widgRec + offset);

    if (mesh == NULL) {
        return Tcl_NewStringObj("", -1);
    } 
    return Tcl_NewStringObj(Blt_Mesh_Name(mesh), -1);
}

/* Trace/point generation procedures. */

/*
 *---------------------------------------------------------------------------
 *
 * NewTrace --
 *
 *      Creates a new trace and prepends to the list of traces for 
 *      this element.
 *
 * Results:
 *      Returns a pointer to the new trace.
 *
 * Side Effects:
 *      The trace is prepended to the element's list of traces.
 *
 *---------------------------------------------------------------------------
 */
INLINE static Trace *
NewTrace(Blt_Chain chain)
{
    Trace *tracePtr;
    Blt_ChainLink link;
    
    link = Blt_Chain_AllocLink(sizeof(Trace));
    tracePtr = Blt_Chain_GetValue(link);
    memset(tracePtr, 0, sizeof(Trace));
    tracePtr->link = link;
    Blt_Chain_PrependLink(chain, link);
    return tracePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * RemoveHead --
 *
 *      Removes the point at the head of the trace.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The trace is shrunk.
 *
 *---------------------------------------------------------------------------
 */
static void
RemoveHead(ContourElement *elemPtr, Trace *tracePtr)
{
    TracePoint *p;

    p = tracePtr->head;
    tracePtr->head = p->next;
    if (tracePtr->tail == p) {
        tracePtr->tail = tracePtr->head;
    }
    Blt_Pool_FreeItem(elemPtr->pointPool, p);
    tracePtr->numPoints--;
}

#ifdef notdef
/*
 *---------------------------------------------------------------------------
 *
 * FreeTrace --
 *
 *      Frees the memory associated with a trace.
 *      Note:  The points and segments of the trace are freed enmass when 
 *             destroying the memory poll associated with the element.
 *
 * Results:
 *      Returns a pointer to the new trace.
 *
 * Side Effects:
 *      The trace is prepended to the element's list of traces.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeTrace(Blt_Chain chain, Trace *tracePtr)
{
    if (tracePtr->link != NULL) {
        Blt_Chain_DeleteLink(chain, tracePtr->link);
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * FixTraces --
 *
 *      Fixes the trace by recounting the number of points.
 *      
 * Results:
 *      None.
 *
 * Side Effects:
 *      Removes the trace if it is empty.
 *
 *---------------------------------------------------------------------------
 */
static void
FixTraces(Blt_Chain chain)
{
    Blt_ChainLink link, next;

    for (link = Blt_Chain_FirstLink(chain); link != NULL; link = next) {
        Trace *tracePtr;
        int count;
        TracePoint *p, *q;

        next = Blt_Chain_NextLink(link);
        tracePtr = Blt_Chain_GetValue(link);
        if ((tracePtr->flags & RECOUNT) == 0) {
            continue;
        }
        /* Count the number of points in the trace. */
        count = 0;
        q = NULL;
        for (p = tracePtr->head; p != NULL; p = p->next) {
            count++;
            q = p;
        }
        if (count == 0) {
            Blt_Chain_DeleteLink(chain, tracePtr->link);
        } else {
            /* Reset the number of points and the tail pointer. */
            tracePtr->numPoints = count;
            tracePtr->flags &= ~RECOUNT;
            tracePtr->tail = q;
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NewPoint --
 *
 *      Creates a new point 
 *
 * Results:
 *      Returns a pointer to the new trace.
 *
 * Side Effects:
 *      The trace is prepended to the element's list of traces.
 *
 *---------------------------------------------------------------------------
 */
INLINE static TracePoint *
NewPoint(ContourElement *elemPtr, double x, double y, int index)
{
    TracePoint *p;
    Region2d exts;

    p = Blt_Pool_AllocItem(elemPtr->pointPool, sizeof(TracePoint));
    p->next = NULL;
    p->flags = 0;
    p->x = x;
    p->y = y;
    p->index = index;
    Blt_Graph_Extents(elemPtr, &exts);
    if (PointInRegion(&exts, p->x, p->y)) {
        p->flags |= VISIBLE;
    }
    return p;
}

/*
 *---------------------------------------------------------------------------
 *
 * AddSegment --
 *
 *      Creates a new segment in the isoline.
 *
 * Results:
 *      Returns a pointer to the new segment.
 *
 * Side Effects:
 *      The segment is prepended to the isoline's list of segments.
 *
 *---------------------------------------------------------------------------
 */
static IsolineSegment *
AddSegment(ContourElement *elemPtr, float x1, float y1, float x2, float y2, 
           ContourIsoline *isoPtr)
{
    IsolineSegment *s;

    s = Blt_Pool_AllocItem(elemPtr->segmentPool, sizeof(IsolineSegment));
    memset(s, 0, sizeof(IsolineSegment));
    s->x1 = x1;
    s->y1 = y1;
    s->x2 = x2;
    s->y2 = y2;
    s->next = NULL;
    s->flags = 0;
#ifdef notdef
    fprintf(stderr, "adding segment %ld px=%.15g py=%.15g qx=%.15g qy=%.15g\n",
            isoPtr->numSegments, s->x1, s->y1, s->x2, s->y2);
#endif
    if (isoPtr->segments == NULL) {
        isoPtr->segments = s;
    } else {
        s->next = isoPtr->segments;
        isoPtr->segments = s;
    }
    isoPtr->numSegments++;
    return s;
}

/*
 *---------------------------------------------------------------------------
 *
 * AppendPoint --
 *
 *      Appends the point to the given trace.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The trace's counter is incremented.
 *
 *---------------------------------------------------------------------------
 */
INLINE static void
AppendPoint(Trace *tracePtr, TracePoint *p)
{
    if (tracePtr->head == NULL) {
        tracePtr->tail = tracePtr->head = p;
    } else {
        assert(tracePtr->tail != NULL);
        tracePtr->tail->next = p;
    }
    tracePtr->tail = p;
    tracePtr->numPoints++;
}

/* make up an edge */
INLINE static void
MakeEdgeKey(EdgeKey *keyPtr, int a, int b) 
{
    if (a < b) {
        keyPtr->a = a;
        keyPtr->b = b;
    } else {
        keyPtr->a = b;
        keyPtr->b = a;
    }
}

/* make up an edge */
INLINE static void
MakePointKey(PointKey *keyPtr, float x, float y) 
{
    keyPtr->x = x;
    keyPtr->y = y;
}

static void
ResetElement(ContourElement *elemPtr)
{
    Blt_ChainLink link;

    if (elemPtr->segmentPool != NULL) {
        Blt_Pool_Destroy(elemPtr->segmentPool);
    }
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;

        contIsoPtr = Blt_Chain_GetValue(link);
        Blt_Chain_Reset(contIsoPtr->traces);
        contIsoPtr->elemPtr = elemPtr;
        contIsoPtr->segments = NULL;
        contIsoPtr->numSegments = 0;
    }   
    if (elemPtr->pointPool != NULL) {
        Blt_Pool_Destroy(elemPtr->pointPool);
    }
    if (elemPtr->hullTraces != NULL) {
        Blt_Chain_Reset(elemPtr->hullTraces);
    }
    if (elemPtr->vertices != NULL) {
        Blt_Free(elemPtr->vertices);
        elemPtr->vertices = NULL;
        elemPtr->numVertices = 0;
    }
    if (elemPtr->wires != NULL) {
        Blt_Free(elemPtr->wires);
        elemPtr->wires = NULL;
        elemPtr->numWires = 0;
    }
    if (elemPtr->picture != NULL) {
        Blt_FreePicture(elemPtr->picture);
        elemPtr->picture = NULL;
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * GetScreenPoints --
 *
 *      Generates a coordinate array of transformed screen coordinates from
 *      the data points.
 *
 * Results:
 *      The transformed screen coordinates are returned.
 *
 * Side effects:
 *      Memory is allocated for the coordinate array.
 *
 *---------------------------------------------------------------------------
 */
static void
GetScreenPoints(ContourElement *elemPtr)
{
    Axis *zAxisPtr;
    AxisRange *rangePtr;
    Graph *graphPtr = elemPtr->obj.graphPtr;
    Point2d *meshVertices;
    Region2d exts;
    Trace *tracePtr;
    Vertex *vertices;
    int *hull;
    int i;
    int numMeshVertices, numHullPts;
    
    zAxisPtr = elemPtr->zAxisPtr;
    /* 
     * Step 1: Create array of vertices and apply the current palette.
     */
    vertices = Blt_AssertMalloc(sizeof(Vertex) * elemPtr->z.numValues);
    Blt_Graph_Extents(elemPtr, &exts);
    rangePtr = &zAxisPtr->dataRange;
    
    meshVertices = Blt_Mesh_GetVertices(elemPtr->mesh, &numMeshVertices);
    for (i = 0; i < numMeshVertices; i++) {
        Point2d p;
        double z;
        Vertex *v;

        v = vertices + i;
        v->index = i;
        p = Blt_Graph_Map2D(graphPtr, meshVertices[i].x, meshVertices[i].y,
                      &elemPtr->axes);
        v->x = p.x;
        v->y = p.y;
        if (PointInRegion(&exts, p.x, p.y)) {
            v->flags |= VISIBLE;
        }
        /* Map graph z-coordinate to normalized coordinates [0..1] */
        z = elemPtr->z.values[i];
        z = (z - rangePtr->min)  * rangePtr->scale;
        v->z = z;
        if (zAxisPtr->palette != NULL) {
            v->color.u32 = Blt_Palette_GetAssociatedColor(zAxisPtr->palette,
                v->z);
        }
    }
    elemPtr->vertices = vertices;
    elemPtr->numVertices = i;
    tracePtr = NewTrace(elemPtr->hullTraces);
    tracePtr->elemPtr = elemPtr;
    hull = Blt_Mesh_GetHull(elemPtr->mesh, &numHullPts);
    for (i = 0; i < numHullPts; i++) {
        TracePoint *p;
        Point2d p1;
        int j;

        j = hull[i];
        p1 = Blt_Graph_Map2D(graphPtr, meshVertices[j].x, meshVertices[j].y,
                      &elemPtr->axes);
        p = NewPoint(elemPtr, p1.x, p1.y, j);
        AppendPoint(tracePtr, p);
    }
}    


static int
CompareTriangles(const void *a, const void *b)
{
    const Triangle *t1 = a;
    const Triangle *t2 = b;

    /* 
     * Sort first by minimum, then maximum z values.
     */
    if (t1->min < t2->min) {
        return -1;
    } else if (t1->min > t2->min) {
        return 1;
    }
    if (t1->max < t2->max) {
        return -1;
    } else if (t1->max > t2->max) {
        return 1;
    }
    return 0;
}

/* Mapping procedures. */

/*
 *---------------------------------------------------------------------------
 *
 * MapWireframe --
 *
 *      Creates an array of the visible (possible clipped) line segments
 *      representing the wireframe of the mesh.
 *
 *      This can be called only after 1) the screen coordinates of vertices
 *      has been computed and 2) the mesh has been mapped, creating the
 *      array of triangle.
 *      
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is  allocated for the line segment array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapWireframe(ContourElement *elemPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;
    Blt_HashTable edgeTable;
    Region2d exts;
    Segment2d *segments;
    int count;
    int i;

    /* Use a hash table to generate a list of unique edges.  */
    Blt_InitHashTable(&edgeTable, sizeof(EdgeKey) / sizeof(int));
    for (i = 0; i < elemPtr->numTriangles; i++) {
        EdgeKey key;
        Triangle *t;
        int isNew;

        t = elemPtr->triangles + i;
        MakeEdgeKey(&key, t->a, t->b);
        Blt_CreateHashEntry(&edgeTable, &key, &isNew);
        MakeEdgeKey(&key, t->b, t->c);
        Blt_CreateHashEntry(&edgeTable, &key, &isNew);
        MakeEdgeKey(&key, t->a, t->c);
        Blt_CreateHashEntry(&edgeTable, &key, &isNew);
    }
    Blt_Graph_Extents(elemPtr, &exts);
    segments = Blt_AssertMalloc(sizeof(Segment2d) * edgeTable.numEntries);
    count = 0;
    /* Now for each edge, add a (possibly clipped) line segment. */
    for (hPtr = Blt_FirstHashEntry(&edgeTable, &iter); hPtr != NULL;
         hPtr = Blt_NextHashEntry(&iter)) {
        EdgeKey *keyPtr;
        Point2d p1, p2;

        keyPtr = Blt_GetHashKey(&edgeTable, hPtr);
        p1.x = elemPtr->vertices[keyPtr->a].x;
        p1.y = elemPtr->vertices[keyPtr->a].y;
        p2.x = elemPtr->vertices[keyPtr->b].x;
        p2.y = elemPtr->vertices[keyPtr->b].y;
        if (Blt_LineRectClip(&exts, &p1, &p2)) {
            segments[count].p = p1;
            segments[count].q = p2;
            count++;
        }
    }
    Blt_DeleteHashTable(&edgeTable);
    /* Resize the array to the actual number of visible segments.  */
    segments = Blt_Realloc(segments, sizeof(Segment2d) * count);
    elemPtr->wires = segments;
    elemPtr->numWires = count;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapTrace --
 *
 *      Adjust the trace by testing each segment of the trace to the graph
 *      area.  If the segment is totally off screen, remove it from the
 *      trace.  If one end point is off screen, replace it with the clipped
 *      point.  Create new traces as necessary.
 *      
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is  allocated for the line segment array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapTrace(ContourElement *elemPtr, Blt_Chain chain, Trace *tracePtr)
{
    Region2d exts;
    TracePoint *p, *q;

    Blt_Graph_Extents(elemPtr, &exts);
    for (p = tracePtr->head, q = p->next; q != NULL; q = q->next) {
        if (p->flags & q->flags & VISIBLE) {
            p = q;
            continue;                   /* Segment is visible. */
        }
        /* Clip required. */
        if (p->flags & VISIBLE) {       /* Last point is off screen. */
            Point2d p1, p2;

            p1.x = p->x, p1.y = p->y;
            p2.x = q->x, p2.y = q->y;
            if (Blt_LineRectClip(&exts, &p1, &p2)) {
                TracePoint *t;
                Trace *newPtr;

                /* Last point is off screen.  Add the clipped end the
                 * current trace. */
                t = NewPoint(elemPtr, p2.x, p2.y, p->index);
                t->flags = VISIBLE;
                tracePtr->flags |= RECOUNT;
                tracePtr->tail = t;
                p->next = t;            /* Point t terminates the trace. */

                /* Create a new trace and attach the current chain to
                 * it. */
                newPtr = NewTrace(chain);
                newPtr->elemPtr = elemPtr;
                newPtr->flags |= RECOUNT;
                newPtr->head = newPtr->tail = q;
                tracePtr = newPtr;
            }
        } else if (q->flags & VISIBLE) {  /* First point in offscreen. */
            Point2d p1, p2;

            /* First point is off screen.  Replace it with the clipped end. */
            p1.x = p->x, p1.y = p->y;
            p2.x = q->x, p2.y = q->y;
            if (Blt_LineRectClip(&exts, &p1, &p2)) {
                p->x = p1.x;
                p->y = p1.y;
                /* The replaced point is now visible but longer a knot. */
                p->flags |= VISIBLE;
            }
        } else {
            /* Segment is offscreen. Remove the first point. */
            assert(tracePtr->head == p);
            RemoveHead(elemPtr, tracePtr);
        }
        p = q;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * MapTraces --
 *
 *      Creates an array of line segments of the graph coordinates.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is  allocated for the line segment array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapTraces(ContourElement *elemPtr, Blt_Chain chain)
{
    Blt_ChainLink link;

    /* Step 1: Process traces by clipping them against the plot area. */
    for (link = Blt_Chain_FirstLink(chain); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        if (tracePtr->numPoints < 2) {
            continue;
        }
        MapTrace(elemPtr, chain, tracePtr);
    }
    /* Step 2: Fix traces that have been split. */
    FixTraces(chain);
}

/*
 *---------------------------------------------------------------------------
 *
 * MapMesh --
 *
 *      Creates an array of the triangles representing the mesh converted
 *      to screen coordinates.  The range of field values among the three
 *      vertices of the triangle is computed.  This is used later to sort
 *      the triangles.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is  allocated for the triangle array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapMesh(ContourElement *elemPtr)
{ 
    Blt_MeshTriangle *meshTriangles;
    Triangle *triangles;
    int i;
    int numMeshTriangles;
    
    meshTriangles = Blt_Mesh_GetTriangles(elemPtr->mesh, &numMeshTriangles);
    triangles = Blt_AssertMalloc(sizeof(Triangle) * numMeshTriangles);
    for (i = 0; i < numMeshTriangles; i++) {
        Blt_MeshTriangle *t;

        t = meshTriangles + i;
        triangles[i].a = t->a;
        triangles[i].b = t->b;
        triangles[i].c = t->c;
        triangles[i].min = MIN3(Az, Bz, Cz);
        triangles[i].max = MAX3(Az, Bz, Cz);
        triangles[i].index = i;
    }
    /* Next sort the triangles by the current set of field values */
    qsort(triangles, numMeshTriangles, sizeof(Triangle), CompareTriangles);
    if (elemPtr->triangles != NULL) {
        Blt_Free(elemPtr->triangles);
    }
    elemPtr->triangles = triangles;
   elemPtr->numTriangles = numMeshTriangles;
    elemPtr->flags &= ~TRIANGLES;
}    
    
static int triangleIntersections[3][3][3] = {
    {
        { 
            0,                  /* 0: 0,0,0 */
            0,                  /* 1: 0,0,1     AC vertex.*/
            0                   /* 2: 0,0,2     AC interpolated point. */
        },
        { 
            0,                  /* 3: 0,1,0     BC vertex. */
            1,                  /* 4: 0,1,1     BC and AC vertices. */
            1                   /* 5: 0,1,2     BC vertex, 
                                 *              AC interpolated point. */
        },
        { 
            0,                  /* 6: 0,2,0     BC interpolated point.*/
            1,                  /* 7: 0,2,1     BC interpolated point, 
                                 *              AC vertex. */
            1                   /* 8: 0,2,2     BC interpolated point, 
                                 *              AC interpolated point. */
        }
    },
    {
        { 
            0,                  /* 9: 1,0,0     AB vertex. */
            1,                  /* 10: 1,0,1 */
            1                   /* 11: 1,0,2 */
        },
        { 
            1,                  /* 12: 1,1,0 */
            0,                  /* 13: 1,1,1 */
            1                   /* 14: 1,1,2 */
        },
        { 
            1,                  /* 15: 1,2,0 */
            1,                  /* 16: 1,2,1 */
            0                   /* 17: 1,2,2    Not possible. */
        }
    },
    {
        { 
            0,                  /* 18: 2,0,0 */
            1,                  /* 19: 2,0,1 */
            1                   /* 20: 2,0,2 */
        },
        { 
            1,                  /* 21: 2,1,0 */
            1,                  /* 22: 2,1,1 */
            0                   /* 23: 2,1,2 */
        },
        { 
            1,                  /* 24: 2,2,0 */
            0,                  /* 25: 2,2,1 */
            0                   /* 26: 2,2,2 */
        }
    }
};

INLINE static int 
TriangleHasIntersection(int ab, int bc, int ac) {
    return triangleIntersections[ab][bc][ac];
}

/* Process a triangle  */
static void 
ProcessTriangle(ContourElement *elemPtr, Triangle *t, ContourIsoline *isoPtr) 
{
    int ab, bc, ca;
    double t1, t2, t3, range;
    Region2d exts;

    Blt_Graph_Extents(elemPtr, &exts);
    t1 = t2 = t3 = 0.0;
    ab = bc = ca = 0;
    range = Bz - Az;
    if (fabs(range) < DBL_EPSILON) {
        ab = Blt_AlmostEquals(Az, isoPtr->relValue);
    } else {
        t1 = (isoPtr->relValue - Az) / range; /* A to B */
        if (Blt_AlmostEquals(t1, 0.0)) {
            ab = 1;                     /* At a vertex. */
        } else if (Blt_AlmostEquals(t1, 1.0)) {
            ab = 1;                     /* At a vertex. */
        } else if ((t1 < 0.0) || (t1 > 1.0)) {
            ab = 0;                     /* Outside of edge. */
        } else {
            ab = 2;                     /* Inside of edge. */
        }
    }
    range = Cz - Bz;
    if (fabs(range) < DBL_EPSILON) {
        bc = Blt_AlmostEquals(Bz, isoPtr->relValue);
    } else {
        t2 = (isoPtr->relValue - Bz) / range; /* B to C */
        if (Blt_AlmostEquals(t2, 0.0)) {
            bc = 1;                     /* At a vertex. */
        } else if (Blt_AlmostEquals(t2, 1.0)) {
            bc = 1;                     /* At a vertex. */
        } else if ((t2 < 0.0) || (t2 > 1.0)) {
            bc = 0;                     /* Outside of edge. */
        } else {
            bc = 2;                     /* Inside of edge. */
        }
    }

    range = Az - Cz;
    if (fabs(range) < DBL_EPSILON) {
        ca = Blt_AlmostEquals(Cz, isoPtr->relValue);
    } else {
        t3 = (isoPtr->relValue - Cz) / range; /* A to B */
        if (Blt_AlmostEquals(t3, 0.0)) {
            ca = 1;                     /* At a vertex. */
        } else if (Blt_AlmostEquals(t3, 1.0)) {
            ca = 1;                     /* At a vertex. */
        } else if ((t3 < 0.0) || (t3 > 1.0)) {
            ca = 0;                     /* Outside of edge. */
        } else {
            ca = 2;                     /* Inside of edge. */
        }
    }
    if (TriangleHasIntersection(ab, bc, ca)) {
        if (ab > 0) {
            if (bc > 0) {
                Point2d p, q;
                int result;

                /* Compute interpolated points ab and bc */
                p.x = Ax + t1 * (Bx - Ax);
                p.y = Ay + t1 * (By - Ay);
                q.x = Bx + t2 * (Cx - Bx);
                q.y = By + t2 * (Cy - By);
                result = Blt_LineRectClip(&exts, &p, &q);
                if (result > 0) {
                    IsolineSegment *s;

                    s = AddSegment(elemPtr, p.x, p.y, q.x, q.y, isoPtr);
                    s->flags |= result;
                }
            } else if (ca > 0) {
                Point2d p, q;
                int result;

                /* Compute interpolated points ab and ac */
                p.x = Ax + t1 * (Bx - Ax);
                p.y = Ay + t1 * (By - Ay);
                q.x = Cx + t3 * (Ax - Cx);
                q.y = Cy + t3 * (Ay - Cy);
                result = Blt_LineRectClip(&exts, &p, &q);
                if (result > 0) {
                    IsolineSegment *s;

                    s = AddSegment(elemPtr, p.x, p.y, q.x, q.y, isoPtr);
                    s->flags |= result;
                }
            }
        } else if (bc > 0) {
            if (ca > 0) {
                Point2d p, q;
                int result;

                /* Compute interpolated points bc and ac */
                p.x = Bx + t2 * (Cx - Bx);
                p.y = By + t2 * (Cy - By);
                q.x = Cx + t3 * (Ax - Cx);
                q.y = Cy + t3 * (Ay - Cy);
                result = Blt_LineRectClip(&exts, &p, &q);
                if (result > 0) {
                    IsolineSegment *s;

                    s = AddSegment(elemPtr, p.x, p.y, q.x, q.y, isoPtr);
                    s->flags |= result;
                }
            }
        } else {
            /* Can't happen. Must have two interpolated points or
             * vertices. */
        }
    } else {
#ifdef notdef
        fprintf(stderr,
                "ignoring triangle %d a=%d b=%d c=%d relvalue=%.17g a=%.17g b=%.17g c=%.17g\n",
                t->index, t->a, t->b, t->c, isoPtr->relValue, Az, Bz, Cz);
        fprintf(stderr, "\tab=%d, bc=%d ca=%d\n", ab, bc, ca);
        fprintf(stderr, "\tt1=%.17g t2=%.17g t3=%.17g\n", t1, t2, t3);
        fprintf(stderr, "\tt->min=%.17g t->max=%.17g MIN3=%.17g MAX3=%.17g\n", 
                t->min, t->max, MIN3(Az,Bz,Cz), MAX3(Az,Bz,Cz));
#endif
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * MapIsoline --
 *
 *      Maps the isoline.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is  allocated for the line segment array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapIsoline(ContourElement *elemPtr, ContourIsoline *contIsoPtr)
{
    Axis *axisPtr;
    AxisRange *rangePtr;
    int i;
    Blt_HashTable pointTable;
    
    axisPtr = elemPtr->zAxisPtr;
    rangePtr = &axisPtr->tickRange;
    /* Step 1: Convert relative isoline values to absolute. */
    if (contIsoPtr->flags & ABSOLUT) {
        if (fabs(rangePtr->range) < DBL_EPSILON) {
            return;
        }
        contIsoPtr->relValue =
            (contIsoPtr->isoPtr->reqValue - rangePtr->min) * rangePtr->scale;
    } else {
        contIsoPtr->relValue = contIsoPtr->isoPtr->reqValue;
    }
    if (axisPtr->palette != NULL) {
        double value;

        value = contIsoPtr->relValue;
        contIsoPtr->paletteColor.u32 = Blt_Palette_GetAssociatedColor(
                axisPtr->palette, value);
    } else {
        contIsoPtr->paletteColor.u32 = 0xFF000000; /* Solid black. */
    }
    /* Process the isoline, computing its line segments, looking at all
     * relevant triangles in the mesh. */
    Blt_InitHashTable(&pointTable, sizeof(PointKey) / sizeof(int));
    for (i = 0; i < elemPtr->numTriangles; i++) {
        double norm, range;
        Triangle *t;

        t = elemPtr->triangles + i;
        range = t->max - t->min;
        if (fabs(range) < DBL_EPSILON) {
            continue;                   /* All three vertices have the same 
                                         * value. */
        } 
        norm = (contIsoPtr->relValue - t->min) / range;
        if ((norm < 0.0) && (!Blt_AlmostEquals(norm, 0.0))) {
            break;                      /* No more triangles in range. */
        }
        if ((norm < 1.0) || (Blt_AlmostEquals(norm, 1.0))) {
            ProcessTriangle(elemPtr, t, contIsoPtr);
        }
    }
    Blt_DeleteHashTable(&pointTable);
#ifdef notdef
    StitchSegments(isoPtr);
#endif
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawSymbolProc --
 *
 *      Draw the symbol centered at the each given x,y coordinate.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Draws a symbol at the coordinate given.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawSymbolProc(Graph *graphPtr, Drawable drawable, int x, int y, Pen *basePenPtr,
               int size, ClientData clientData)
{
    ContourIsoline *contIsoPtr;
    ContourPen *penPtr = (ContourPen *)basePenPtr;
    ContourElement *elemPtr;
    GraphObject *objPtr = clientData;

    contIsoPtr = NULL;
    if (objPtr->classId == CID_ISOLINE) {
        contIsoPtr = clientData;
        elemPtr = (ContourElement *)contIsoPtr->elemPtr;
    } else {
        elemPtr = clientData;
    }
    if ((elemPtr->flags & ISOLINES) && (penPtr->traceWidth > 0)) {
        XColor *colorPtr;
        
        colorPtr = NULL;                    /* FIXME */
        if ((contIsoPtr != NULL) && (elemPtr->flags & PALETTE)) {
            XColor color;
            
            color.red   = contIsoPtr->paletteColor.Red * 257;
            color.green = contIsoPtr->paletteColor.Green * 257;
            color.blue  = contIsoPtr->paletteColor.Blue * 257;
            colorPtr = Tk_GetColorByValue(graphPtr->tkwin, &color);
            /* Temporarily set the color from the interpolated value. */
            XSetForeground(graphPtr->display, penPtr->traceGC, colorPtr->pixel);
        }
        /*
         * Draw an extra line offset by one pixel from the previous to give a
         * thicker appearance.  This is only for the legend entry.  This
         * routine is never called for drawing the actual line segments.
         */
        XDrawLine(graphPtr->display, drawable, penPtr->traceGC, 
                  x - size, y, x + size, y);
        XDrawLine(graphPtr->display, drawable, penPtr->traceGC, 
                  x - size, y + 1, x + size, y + 1);
        if (colorPtr != NULL) {
            Tk_FreeColor(colorPtr);
            XSetForeground(graphPtr->display, penPtr->traceGC,
                           penPtr->traceColor->pixel);
        }
    }
    if ((elemPtr->flags & SYMBOLS) && (penPtr->symbol.type != SYMBOL_NONE)) {
        Blt_Graph_DrawSymbol(graphPtr, drawable, &penPtr->symbol, x, y, size);
    }
}

/* Drawing procedures. */

#ifdef WIN32
/* 
 * DrawPolyline --
 *
 *      Draws the connected line segments representing the trace.
 *
 *      This MSWindows version arbitrarily breaks traces greater than one
 *      hundred points that are wide lines, into smaller pieces.
 */
static void
DrawPolyline(Graph *graphPtr, Drawable drawable, Trace *tracePtr, 
             ContourPen *penPtr)
{
    HBRUSH brush, oldBrush;
    HDC dc;
    HPEN pen, oldPen;
    POINT *points;
    TkWinDCState state;
    TracePoint *p;
    size_t numReq, numMax, count;
#ifdef notdef
    fprintf(stderr, "Entry DrawPolyline\n");
#endif
    /*  
     * If the line is wide (> 1 pixel), arbitrarily break the line in
     * sections of 100 points.  This bit of weirdness has to do with wide
     * geometric pens.  The longer the polyline, the slower it draws.  The
     * trade off is that we lose dash and cap uniformity for unbearably
     * slow polyline draws.
     */
    numReq = tracePtr->numPoints;
    if (penPtr->traceGC->line_width > 1) {
        numMax = 100;
    } else {
        numMax = Blt_MaxRequestSize(graphPtr->display, sizeof(POINT)) - 1;
    }
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    }
    points = Blt_AssertMalloc((numMax + 1) * sizeof(POINT));

    dc = TkWinGetDrawableDC(graphPtr->display, drawable, &state);

    /* FIXME: Add clipping region here. */

    pen = Blt_GCToPen(dc, penPtr->traceGC);
    oldPen = SelectPen(dc, pen);
    brush = CreateSolidBrush(penPtr->traceGC->foreground);
    oldBrush = SelectBrush(dc, brush);
    /* SetROP2(dc, tkpWinRopModes[penPtr->traceGC->function]); */

    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        points[count].x = ROUND(p->x);
        points[count].y = ROUND(p->y);
        count++;
        if (count >= numMax) {
            Polyline(dc, points, count);
            points[0] = points[count - 1];
            count = 1;
        }
    }
    if (count > 1) {
        Polyline(dc, points, count);
    }
    Blt_Free(points);
    DeletePen(SelectPen(dc, oldPen));
    DeleteBrush(SelectBrush(dc, oldBrush));
    TkWinReleaseDrawableDC(drawable, dc, &state);
#ifdef notdef
    fprintf(stderr, "Leave DrawPolyline\n");
#endif
}

#else

/* 
 * DrawPolyline --
 *
 *      Draws the connected line segments representing the trace.
 *
 *      This X11 version arbitrarily breaks traces greater than the server
 *      request size, into smaller pieces.
 */
static void
DrawPolyline(Graph *graphPtr, Drawable drawable, Trace *tracePtr, 
             ContourPen *penPtr)
{
    TracePoint *p;
    XPoint *points;
    size_t numMax, numReq, count;

    numReq = tracePtr->numPoints;
    numMax = MAX_DRAWLINES(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    points = Blt_AssertMalloc((numMax + 1) * sizeof(XPoint));
    count = 0;                  /* Counter for points */
#ifdef notdef
    fprintf(stderr, "Drawing %d points\n", tracePtr->numPoints);
#endif
    for (p = tracePtr->head; p != NULL; p = p->next) {
#ifdef notdef
        fprintf(stderr, "%d: x=%g,y=%g\n", p->index, p->x, p->y);
#endif
        points[count].x = ROUND(p->x);
        points[count].y = ROUND(p->y);
        count++;
        if (count >= numMax) {
            XDrawLines(graphPtr->display, drawable, penPtr->traceGC, points, 
                count, CoordModeOrigin);
            points[0] = points[count - 1];
            count = 1;
        }
    }
    if (count > 1) {
        XDrawLines(graphPtr->display, drawable, penPtr->traceGC, points, count, 
                CoordModeOrigin);
    }
    Blt_Free(points);
}
#endif /* WIN32 */

/*
 *---------------------------------------------------------------------------
 *
 * DrawTriangles --
 *
 *      Draws the segments forming of the mesh wireframe.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawTriangles(Graph *graphPtr, Drawable drawable, ContourElement *elemPtr,
              ContourPen *penPtr)
{
    Region2d exts;
    int i;
    int x, y, w, h;
    Axis *axisPtr;
    double min, max;
    
    Blt_Graph_Extents(elemPtr, &exts);
    w = (exts.right - exts.left) + 1;
    h = (exts.bottom - exts.top) + 1;
    if (elemPtr->picture != NULL) {
        Blt_FreePicture(elemPtr->picture);
    }
    elemPtr->picture = Blt_CreatePicture(w, h);
    Blt_BlankPicture(elemPtr->picture, 0x0);
    x = exts.left, y = exts.top;
    axisPtr = elemPtr->zAxisPtr;
    /* Get min and max of axis as normalized values (between 0 and 1)  */
    min = (axisPtr->min - axisPtr->dataRange.min) / axisPtr->dataRange.range;
    max = (axisPtr->max - axisPtr->dataRange.min) / axisPtr->dataRange.range;
    for (i = 0; i < elemPtr->numTriangles; i++) {
        Triangle *t;

        t = elemPtr->triangles + i;
        /* Test if min or max of triangle is outside of axis range. */
        if ((t->min > max) || (t->max < min)) {
#ifdef notdef
            fprintf(stderr,
 "triangle %d is outside axis range tmin=%g, tmax=%g min=%g max=%g amin=%g amax=%g rmin=%g rmax=%g rrange=%g\n",
                    i, t->min, t->max, min, max, axisPtr->min, axisPtr->max,
                    axisPtr->dataRange.min, axisPtr->dataRange.max,
                    axisPtr->dataRange.range);
#endif
            continue;

        }
        DrawTriangle(elemPtr, elemPtr->picture, t, x, y);
    }
    if ((elemPtr->opacity < 100.0) && (IsBetween(elemPtr->opacity, 0.0, 100.0))) {
            Blt_FadePicture(elemPtr->picture, 0, 0, w, h,
                            1.0 - (elemPtr->opacity * 0.01));
    }
    Blt_PaintPictureWithBlend(elemPtr->painter, drawable, elemPtr->picture, 
        0, 0, w, h, exts.left, exts.top);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawWireframe --
 *
 *      Draws the segments forming of the mesh grid.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawWireframe(Graph *graphPtr, Drawable drawable, ContourElement *elemPtr,
              ContourPen *penPtr)
{
    XSegment *segments;
    Segment2d *s, *send;
    size_t numMax, numReq, count;

    numReq = elemPtr->numWires;
    numMax = MAX_DRAWSEGMENTS(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    segments = Blt_Malloc(numMax * sizeof(XSegment));
    if (segments == NULL) {
        return;
    }
    count = 0;                          /* Counter for segments */
    for (s = elemPtr->wires, send = s + elemPtr->numWires; s < send; s++) {
        segments[count].x1 = (short int)ROUND(s->p.x);
        segments[count].y1 = (short int)ROUND(s->p.y);
        segments[count].x2 = (short int)ROUND(s->q.x);
        segments[count].y2 = (short int)ROUND(s->q.y);
        count++;
        if (count >= numMax) {
            XDrawSegments(graphPtr->display, drawable, elemPtr->meshGC, 
                segments, count);
            count = 0;
        }
    }
    if (count > 0) {
        XDrawSegments(graphPtr->display, drawable, elemPtr->meshGC, segments, 
                      count);
    }
    Blt_Free(segments);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawHull --
 *
 *      Draws the convex hull representing the boundary of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawHull(Graph *graphPtr, Drawable drawable, ContourElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->hullTraces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        
        tracePtr = Blt_Chain_GetValue(link);
        DrawPolyline(graphPtr, drawable, tracePtr, elemPtr->boundaryPenPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawMesh --
 *
 *      Draws the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawMesh(Graph *graphPtr, Drawable drawable, ContourElement *elemPtr)
{
    ContourPen *penPtr;

    penPtr = PEN(elemPtr);
    if (elemPtr->flags & COLORMAP) {
        DrawTriangles(graphPtr, drawable, elemPtr, penPtr);
    }
    if ((elemPtr->numWires > 0) && (elemPtr->flags & WIREFRAME)) {
        DrawWireframe(graphPtr, drawable, elemPtr, penPtr);
    }
    if (elemPtr->flags & BOUNDARY) {
        DrawHull(graphPtr, drawable, elemPtr);
    }
}

/* Draw multiple-symbol procedure. */

/* 
 * DrawPointSymbols --
 *
 *      Draws the symbols of the trace as points.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original points,
 *      not generated).  The "play" function can limit what points are drawn.
 */
static void
DrawPointSymbols(Graph *graphPtr, Drawable drawable, Trace *tracePtr, 
                 ContourPen *penPtr)
{
    TracePoint *p;
    XPoint *points;
    size_t numMax, numReq, count;

    numReq = tracePtr->numPoints;
    numMax = MAX_DRAWPOINTS(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    points = Blt_Malloc(numMax * sizeof(XPoint));
    if (points == NULL) {
        return;
    }
    count = 0;                          /* Counter for points. */
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        points[count].x = ROUND(p->x);
        points[count].y = ROUND(p->y);
        count++;
        if (count >= numMax) {
            XDrawPoints(graphPtr->display, drawable, penPtr->symbol.fillGC, 
                        points, count, CoordModeOrigin);
            count = 0;
        }
    }
    if (count > 0) {
        XDrawPoints(graphPtr->display, drawable, penPtr->symbol.fillGC, 
                    points, count, CoordModeOrigin);
    }
    Blt_Free(points);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawSymbols --
 *
 *      Draw the symbols centered at the each given x,y coordinate in the array
 *      of points.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Draws a symbol at each coordinate given.  If active, only those
 *      coordinates which are currently active are drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawSymbols(Graph *graphPtr, Drawable drawable, ContourIsoline *isoPtr,
            ContourPen *penPtr)
{
    int size;
    Blt_ChainLink link;

    size = penPtr->symbol.size;
    for (link = Blt_Chain_FirstLink(isoPtr->traces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        
        tracePtr = Blt_Chain_GetValue(link);
        if (size < 3) {
            DrawPointSymbols(graphPtr, drawable, tracePtr, penPtr);
        } else {
            tracePtr->drawFlags |= SYMBOL;
            tracePtr->elemPtr = (ContourElement *)isoPtr->elemPtr;
            Blt_Graph_DrawSymbols(graphPtr, drawable,
                                  (ElementTrace *)tracePtr,
                                  &penPtr->symbol, size);
        }
    }
}

#ifdef notdef
/*
 *---------------------------------------------------------------------------
 *
 * DrawValues --
 *
 *      Draws the numeric value at isoline points.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawValues(Graph *graphPtr, Drawable drawable, Trace *tracePtr, 
        ContourPen *penPtr)
{
    TracePoint *p;
    Point2d *vertices;
    const char *fmt;
    
    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    points = tracePtr->elemPtr->vertices;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[200];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        x = vertices[p->index].x;
        y = vertices[p->index].y;
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_DrawText(graphPtr->tkwin, drawable, string, 
             &penPtr->valueStyle, ROUND(p->x), ROUND(p->y));
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * DrawIsoline --
 *
 *      Draws each isolines as one or more polylines.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawIsoline(Graph *graphPtr, Drawable drawable, ContourElement *elemPtr,
            ContourIsoline *isoPtr, ContourPen *penPtr)
{
    XSegment *segments;
    IsolineSegment *s;
    XColor *colorPtr;
    size_t numMax, numReq, count;

#ifdef notdef
    fprintf(stderr, "DrawIsoline isoline=%s #segments=%d relValue=%g, reqValue=%g\n", 
            isoPtr->obj.name, isoPtr->numSegments, isoPtr->relValue, 
            isoPtr->reqValue);
    fprintf(stderr, "DrawIsoline isoline=%s #segments=%d relValue=%g, reqValue=%g penPtr=%x, elemPtr->builtinPenPtr=%x\n", 
            isoPtr->obj.name, isoPtr->numSegments, isoPtr->relValue, 
            isoPtr->reqValue, penPtr, elemPtr->builtinPenPtr);
#endif
    numReq = isoPtr->numSegments;
    numMax = MAX_DRAWSEGMENTS(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    segments = Blt_Malloc(numMax * sizeof(XSegment));
    if (segments == NULL) {
        return;
    }

    colorPtr = NULL;                    /* FIXME */
    if (elemPtr->flags & PALETTE) {
        XColor color;
        
        color.red   = isoPtr->paletteColor.Red * 257;
        color.green = isoPtr->paletteColor.Green * 257;
        color.blue  = isoPtr->paletteColor.Blue * 257;
        colorPtr = Tk_GetColorByValue(graphPtr->tkwin, &color);
        /* Temporarily set the color from the interpolated value. */
        XSetForeground(graphPtr->display, penPtr->traceGC, colorPtr->pixel);
    }
    count = 0;                          /* Counter for segments */
    for (s = isoPtr->segments; s != NULL; s = s->next) {
        segments[count].x1 = (short int)ROUND(s->x1);
        segments[count].y1 = (short int)ROUND(s->y1);
        segments[count].x2 = (short int)ROUND(s->x2);
        segments[count].y2 = (short int)ROUND(s->y2);
        count++;
        if (count >= numMax) {
            XDrawSegments(graphPtr->display, drawable, penPtr->traceGC, 
                          segments, count);
            count = 0;
        }
    }
    if (count > 0) {
        XDrawSegments(graphPtr->display, drawable, penPtr->traceGC, 
                      segments, count);
    }
    Blt_Free(segments);
    if (colorPtr != NULL) {
        Tk_FreeColor(colorPtr);
        if (elemPtr->flags & PALETTE) {
            XSetForeground(graphPtr->display, penPtr->traceGC,
                           penPtr->traceColor->pixel);
        }
    }
}

/* Nearest isoline procedures. */

static double
DistanceToLine(
    int x, int y,                       /* Sample X-Y coordinate. */
    Point2d *p, Point2d *q,             /* End points of the line segment. */
    Point2d *t)                         /* (out) Point on line segment. */
{
    double right, left, top, bottom;

    *t = Blt_GetProjection(x, y, p, q);
    if (p->x > q->x) {
        right = p->x, left = q->x;
    } else {
        left = p->x, right = q->x;
    }
    if (p->y > q->y) {
        bottom = p->y, top = q->y;
    } else {
        top = p->y, bottom = q->y;
    }
    if (t->x > right) {
        t->x = right;
    } else if (t->x < left) {
        t->x = left;
    }
    if (t->y > bottom) {
        t->y = bottom;
    } else if (t->y < top) {
        t->y = top;
    }
    return hypot((t->x - x), (t->y - y));
}

static void
NearestPoint(ContourElement *elemPtr, NearestElement *nearestPtr)
{
    int i;

    for (i = 0; i < elemPtr->numVertices; i++) {
        Vertex *v;
        double d;

        v = elemPtr->vertices + i;
        if ((v->flags & VISIBLE) == 0) {
            continue;
        }
        d = hypot(v->x - nearestPtr->x, v->y - nearestPtr->y);
        if (d < nearestPtr->distance) {
            nearestPtr->index = v->index;
            nearestPtr->distance = d;
            nearestPtr->item = elemPtr;
            nearestPtr->value = elemPtr->z.values[nearestPtr->index];
            nearestPtr->point.x = elemPtr->vertices[nearestPtr->index].x;
            nearestPtr->point.y = elemPtr->vertices[nearestPtr->index].y;
        }
    }
}

static void
NearestEdge(ContourElement *elemPtr, NearestElement *nearestPtr)
{
    int i;
    Graph *graphPtr;

    graphPtr = elemPtr->obj.graphPtr;
    for (i = 0; i < elemPtr->numTriangles; i++) {
        Point2d p1, p2, b;
        Triangle *t;
        double d;

        t = elemPtr->triangles + i;
        /* Compare AB */
        p1.x = Ax, p1.y = Ay;
        p2.x = Bx, p2.y = By;
        d = DistanceToLine(nearestPtr->x, nearestPtr->y, &p1, &p2, &b);
        if (d < nearestPtr->distance) {
            nearestPtr->index = t->a;
            nearestPtr->value = elemPtr->z.values[nearestPtr->index];
            nearestPtr->distance = d;
            nearestPtr->item = elemPtr;
            nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, b.x, b.y,&elemPtr->axes);
        }
        /* Compare BC */
        p1.x = Bx, p1.y = By;
        p2.x = Cx, p2.y = Cy;
        d = DistanceToLine(nearestPtr->x, nearestPtr->y, &p1, &p2, &b);
        if (d < nearestPtr->distance) {
            nearestPtr->index = t->b;
            nearestPtr->value = elemPtr->z.values[nearestPtr->index];
            nearestPtr->distance = d;
            nearestPtr->item = elemPtr;
            nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, b.x, b.y,&elemPtr->axes);
        }
        /* Compare CA */
        p1.x = Cx, p1.y = Cy;
        p2.x = Ax, p2.y = Ay;
        d = DistanceToLine(nearestPtr->x, nearestPtr->y, &p1, &p2, &b);
        if (d < nearestPtr->distance) {
            nearestPtr->index = t->c;
            nearestPtr->value = elemPtr->z.values[nearestPtr->index];
            nearestPtr->distance = d;
            nearestPtr->item = elemPtr;
            nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, b.x, b.y,
                &elemPtr->axes);
        }
    }   
}

static void
FreeIsolines(Blt_Chain chain)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(chain); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->traces != NULL) {
            Blt_Chain_Destroy(contIsoPtr->traces);
        }
        Blt_Graph_FreeIsoline(contIsoPtr->isoPtr);
    }
    Blt_Chain_Reset(chain);
}

/*ARGSUSED*/
static void
FreeIsolinesProc(ClientData clientData, Display *display, char *widgRec,
                 int offset)
{
    Blt_Chain chain = *(Blt_Chain *)(widgRec + offset);

    FreeIsolines(chain);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToIsolines --
 *
 *      Convert the list of isoline names into list of ContourIsoline 
 *      structures.  The order of the list assumes the display order.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToIsolinesProc(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Blt_Chain *chainPtr = (Blt_Chain *)(widgRec + offset);
    ContourElement *elemPtr = (ContourElement *)widgRec;
    Graph *graphPtr;
    Tcl_Obj **objv;
    int i;
    int objc;
    
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    graphPtr = elemPtr->obj.graphPtr;
    for (i = 0; i < objc; i++) {
        Isoline *isoPtr;
        Blt_ChainLink link;
        ContourIsoline *contIsoPtr;
        
        if (Blt_Graph_GetIsolineFromObj(interp, graphPtr, objv[i], &isoPtr)
            != TCL_OK) {
            FreeIsolines(*chainPtr);
            return TCL_ERROR;
        }
        link = Blt_Chain_AllocLink(sizeof(ContourIsoline));
        contIsoPtr = Blt_Chain_GetValue(link);
        memset(contIsoPtr, 0, sizeof(ContourIsoline));
        contIsoPtr->classId = CID_ISOLINE;
        contIsoPtr->isoPtr = isoPtr;
        contIsoPtr->traces = Blt_Chain_Create();
        contIsoPtr->link = link;
        contIsoPtr->elemPtr = elemPtr;
        Blt_Chain_AppendLink(*chainPtr, link);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * IsolinesToObjProc --
 *
 *      Returns the list of isolines.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
IsolinesToObjProc(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                  char *widgRec, int offset, int flags)
{
    Blt_Chain chain = *(Blt_Chain *)(widgRec + offset);
    Blt_ChainLink link;
    Tcl_Obj *listObjPtr;
    
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (link = Blt_Chain_FirstLink(chain); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        Tcl_Obj *objPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        objPtr = Tcl_NewStringObj(contIsoPtr->isoPtr->obj.name, -1);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    }
    return listObjPtr;
}


/* Contour pen procedures.  */

static XColor *
GetSymbolColors(ContourPen *penPtr, XColor **fillColorPtr,
                XColor **outlineColorPtr)
{
    XColor *outlineColor, *fillColor, *defaultColor;
    
    /* Set line and foreground attributes */
    outlineColor = penPtr->symbol.outlineColor;
    fillColor    = penPtr->symbol.fillColor;
    defaultColor = penPtr->traceColor;
    
    *outlineColorPtr = outlineColor;
    *fillColorPtr = fillColor;
    return defaultColor;
}

static const char *
NextColor()
{
    const char *color;
    static int counter = 0;
    static const char *autoColors[] = {
#ifdef notdef
        "#FFA4A4", "#A4FFA4", "#FFE1A4", "#ABC6FF", "#FFFFCC", "#E0A9FF",
        "#FFB2A4", "#A4FFCB", "#FFE6CC", "#B0B9FF", "#F4FFA4", "#FFCCFF",
        "#FFC4A4", "#b3ffe6", "#FFfBb3", "#B7B0FF", "#e6ffcc", "#FFA4EE",
        "#FFCCb3", "#A4FFFF", "#FFCFA4", "#aacce6", "#E1FFA4", "#FFA4D7",
        "#dFD5A4", "#ABE3FF", "#bFD4A4", "#CBACFF", "#D5FFA4", "#ffb3e8",
        "#FFDBA4", "#ABD3FF", "#FFE9A4", "#D4ABFF", "#C4FFA4", "#FFB7B7",
#endif
        "#0072BD",	
        "#D95319",
        "#EDB120",
        "#7E2F8E",
        "#77AC30",
        "#4DBEEE",
        "#A2142F",
        /*old*/
	"#74FF00",                      /* V8 */
	"#E100FF",                      /* V9 */
	"#0099FF",                      /* V10 */
	"#FFBF00",                      /* V11 */
	"#FF001A",                      /* V12 */
	"#0099FF",                      /* V13 */
	"#B5FF00",                      /* v14 */
	"#00FFF3",                      /* V15 */
	"#FF00A5",                      /* V16 */
	"#FFF400",                      /* V17 */
	"#FF6300",                      /* V18 */
	"#0039FF",                      /* V19 */
	"#3600FF",                      /* V20 */
	"#00FF24",                      /* V21 */
	"#00FF81",                      /* V22 */
	"#0039FF",                      /* V23 */
	"#7300FF",                      /* V24 */
	"#FFF400",                      /* V25 */
        "#3a5fcd", "#cdcd00", "#cd1076", "#0000cd", "#cd0000",
        "#00cd00", "#009acd", "#00c5cd", "#a2b5cd", "#7ac5cd",
        "#66cdaa", "#a2cd5a", "#cd9b9b", "#cdba96", "#cd3333",
        "#cd6600", "#cd8c95", "#cd00cd", "#9a32cd", "#6ca6cd",
        "#9ac0cd", "#9bcd9b", "#00cd66", "#cdc673", "#cdad00",
        "#cd5555", "#cd853f", "#cd7054", "#cd5b45", "#cd6889",
        "#cd69c9", "#551a8b"
    };
    static int numColors = sizeof(autoColors) / sizeof(char *);
    if (counter >= numColors) {
        counter = 0;
    }
    color = autoColors[counter];
    counter++;
    return color;
    
}

static Tcl_Obj *
NextColorObj()
{
    return Tcl_NewStringObj(NextColor(), -1);
}

/*
 *---------------------------------------------------------------------------
 *
 * IsDarkShadowColor --
 *
 *---------------------------------------------------------------------------
 */
INLINE static int
IsDarkShadowColor(Tcl_Obj *objPtr)
{
    const char *string;

    string = Tcl_GetString(objPtr);
    if ((string[0] == 'd') && (strcmp("darkshadow", string) == 0)) {
        return 1;
    }
    return 0;
}

/*
 *---------------------------------------------------------------------------
 *
 * IsLightShadowColor --
 *
 *---------------------------------------------------------------------------
 */
INLINE static int
IsLightShadowColor(Tcl_Obj *objPtr)
{
    const char *string;

    string = Tcl_GetString(objPtr);
    if ((string[0] == 'l') && (strcmp("lightshadow", string) == 0)) {
        return 1;
    }
    return 0;
}

/*
 *---------------------------------------------------------------------------
 *
 * IsDefaultColor --
 *
 *---------------------------------------------------------------------------
 */
INLINE static int
IsDefaultColor(Tcl_Obj *objPtr)
{
    const char *string;

    string = Tcl_GetString(objPtr);
    if ((string[0] == 'd') && (strcmp("defcolor", string) == 0)) {
        return 1;
    }
    return 0;
}

/*
 *---------------------------------------------------------------------------
 *
 * IsEmptyColor --
 *
 *---------------------------------------------------------------------------
 */
INLINE static int
IsEmptyColor(Tcl_Obj *objPtr)
{
    int length;

    Tcl_GetStringFromObj(objPtr, &length);
    if (length == 0) {
        return 1;
    }
    return 0;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreePenColors --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
FreePenColors(ContourPen *penPtr)
{
    Tcl_DecrRefCount(penPtr->colorObjPtr);
    if (penPtr->symbol.fillColor != NULL) {
        Tk_FreeColor(penPtr->symbol.fillColor);
    }
    if (penPtr->symbol.outlineColor != NULL) {
        Tk_FreeColor(penPtr->symbol.outlineColor);
    }
    if (penPtr->valueStyle.color != NULL) {
        Tk_FreeColor(penPtr->valueStyle.color);
    }
    if (penPtr->traceOffColor != NULL) {
        Tk_FreeColor(penPtr->traceOffColor);
    }
    if (penPtr->traceColor != NULL) {
        Tk_FreeColor(penPtr->traceColor);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigurePenColors --
 *
 *      Builds fill, outline, errorbar, and value color resources according
 *      the default color and the overrides given.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigurePenColors(Tcl_Interp *interp, Tk_Window tkwin, ContourPen *penPtr)
{
    XColor *colorPtr;
    Tcl_Obj *fillObjPtr, *outlineObjPtr, *valueObjPtr;
    Tcl_Obj *traceObjPtr, *traceOffObjPtr;
    Blt_Pixel color, light, dark;
    const char *colorName;
    
    traceOffObjPtr = traceObjPtr = valueObjPtr = outlineObjPtr =
        fillObjPtr = penPtr->colorObjPtr;

    if (Blt_GetPixel(interp, Tcl_GetString(penPtr->colorObjPtr), &color)) {
        return TCL_ERROR;
    }
    Blt_GetShadows(color, &light, &dark);
    if (!IsDefaultColor(penPtr->fillObjPtr)) {
        fillObjPtr = penPtr->fillObjPtr;
    }
    if (!IsDefaultColor(penPtr->outlineObjPtr)) {
        outlineObjPtr = penPtr->outlineObjPtr;
    }
    if (!IsDefaultColor(penPtr->valueObjPtr)) {
        valueObjPtr = penPtr->valueObjPtr;
    }
    if (!IsDefaultColor(penPtr->traceOffObjPtr)) {
        traceOffObjPtr = penPtr->traceOffObjPtr;
    }
    if (!IsDefaultColor(penPtr->traceObjPtr)) {
        traceObjPtr = penPtr->traceObjPtr;
    }

    /* Trace color */
    if (IsDarkShadowColor(traceObjPtr)) {
        colorName = Blt_NameOfPixel(&dark);
    } else if (IsLightShadowColor(traceObjPtr)) {
        colorName = Blt_NameOfPixel(&light);
    } else {
        colorName = Tcl_GetString(traceObjPtr);
    }
    colorPtr = Tk_GetColor(interp, tkwin, colorName);
    if (colorPtr == NULL) {
        fprintf(stderr, "can't get trace color from %s\n", colorName);
        return TCL_ERROR;
    }
    if (penPtr->traceColor != NULL){
        Tk_FreeColor(penPtr->traceColor);
    }
    penPtr->traceColor = colorPtr;
    
    /* Trace off dash color */
    if (IsEmptyColor(traceOffObjPtr)) {
        colorPtr = NULL;
    } else {
        if (IsDarkShadowColor(traceOffObjPtr)) {
            colorName = Blt_NameOfPixel(&dark);
        } else if (IsLightShadowColor(traceOffObjPtr)) {
            colorName = Blt_NameOfPixel(&light);
        } else {
            colorName = Tcl_GetString(traceOffObjPtr);
        }
        colorPtr = Tk_GetColor(interp, tkwin, colorName);
        if (colorPtr == NULL) {
            fprintf(stderr, "can't get trace off color from %s\n", colorName);
            return TCL_ERROR;
        }
    }
    if (penPtr->traceOffColor != NULL) {
        Tk_FreeColor(penPtr->traceOffColor);
    }
    penPtr->traceOffColor = colorPtr;

    /* Symbol background */
    if (IsEmptyColor(fillObjPtr)) {
        colorPtr = NULL;
    } else {
        const char *colorName;
        
        if (IsDarkShadowColor(fillObjPtr)) {
            colorName = Blt_NameOfPixel(&dark);
        } else if (IsLightShadowColor(fillObjPtr)) {
            colorName = Blt_NameOfPixel(&light);
        } else {
            colorName = Tcl_GetString(fillObjPtr);
        }
        colorPtr = Tk_GetColor(interp, tkwin, colorName);
        if (colorPtr == NULL) {
            fprintf(stderr, "can't get background from %s\n",
                    colorName);
            return TCL_ERROR;
        }
    }
    if (penPtr->symbol.fillColor != NULL) {
        Tk_FreeColor(penPtr->symbol.fillColor);
    }
    penPtr->symbol.fillColor = colorPtr;

    /* Symbol outline */
    if (IsEmptyColor(outlineObjPtr)) {
        colorPtr = NULL;
    } else {
        const char *colorName;
        
        if (IsDarkShadowColor(outlineObjPtr)) {
            colorName = Blt_NameOfPixel(&dark);
        } else if (IsLightShadowColor(outlineObjPtr)) {
            colorName = Blt_NameOfPixel(&light);
        } else {
            colorName = Tcl_GetString(outlineObjPtr);
        }
        colorPtr = Tk_GetColor(interp, tkwin, colorName);
        if (colorPtr == NULL) {
            fprintf(stderr, "can't get outline from %s\n",
                    colorName);
            return TCL_ERROR;
        }
    }
    if (penPtr->symbol.outlineColor != NULL) {
        Tk_FreeColor(penPtr->symbol.outlineColor);
    }
    penPtr->symbol.outlineColor = colorPtr;

    /* Value color */
    colorPtr = Tk_AllocColorFromObj(interp, tkwin, valueObjPtr);
    if (colorPtr == NULL) {
        fprintf(stderr, "can't get value color from %s\n",
                Tcl_GetString(valueObjPtr));
        return TCL_ERROR;
    }
    if (penPtr->valueStyle.color != NULL) {
        Tk_FreeColor(penPtr->valueStyle.color);
    }
    penPtr->valueStyle.color = colorPtr;
    return TCL_OK;
}


/*ARGSUSED*/
static void
FreePenColorsProc(ClientData clientData, Display *display, char *widgRec,
                  int offset)
{
    Tcl_Obj *colorObjPtr = *(Tcl_Obj **)(widgRec + offset);

    Tcl_DecrRefCount(colorObjPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToPenColorsProc --
 *
 *      Convert the string representation of a color into a XColor pointer
 *      and sets all the pen's colors to that color.
 *
 * Results:
 *      The return value is a standard TCL result.  The color pointer is
 *      written into the widget record.
 *
 * TODO
 *      Add "auto" color.  Recognize the value hasn't changed.  
 *      
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPenColorsProc(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Tcl_Obj **colorObjPtrPtr = (Tcl_Obj **)(widgRec + offset);
    const char *string;
    
    string = Tcl_GetString(objPtr);
    if ((string[0] == 'a') && (strcmp(string, "auto") == 0)) {
        *colorObjPtrPtr = NextColorObj();
    } else {
        Blt_Pixel pixel;
        
        if (Blt_GetPixel(interp, string, &pixel) != TCL_OK) {
            return TCL_ERROR;
        }
        *colorObjPtrPtr = objPtr;
    }
    Tcl_IncrRefCount(*colorObjPtrPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PenColorsToObjProc --
 *
 *      Convert the color value into a string.
 *
 * Results:
 *      The string representing the symbol color is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PenColorsToObjProc(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               char *widgRec, int offset, int flags)
{
    Tcl_Obj *colorObjPtr = *(Tcl_Obj **)(widgRec + offset);

    Tcl_IncrRefCount(colorObjPtr);
    return colorObjPtr;
}

static void
InitPen(ContourPen *penPtr)
{
    Blt_Ts_InitStyle(penPtr->valueStyle);
    penPtr->configProc = ConfigurePenProc;
    penPtr->configSpecs = penSpecs;
    penPtr->destroyProc = DestroyPenProc;
    penPtr->flags = NORMAL_PEN;
    penPtr->symbol.outlineWidth = penPtr->traceWidth = 1;
    penPtr->symbol.type = SYMBOL_NONE;
    penPtr->valueFlags = SHOW_NONE;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigurePenProc --
 *
 *      Sets up the appropriate configuration parameters in the GC.  It is
 *      assumed the parameters have been previously set by a call to
 *      Blt_ConfigureWidget.
 *
 * Results:
 *      The return value is a standard TCL result.  If TCL_ERROR is returned,
 *      then interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information such as line width, line style, color
 *      etc. get set in a new GC.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigurePenProc(Graph *graphPtr, Pen *basePtr)
{
    ContourPen *penPtr = (ContourPen *)basePtr;
    unsigned long gcMask;
    GC newGC;
    XGCValues gcValues;
    XColor *colorPtr;

    if (ConfigurePenColors(graphPtr->interp, graphPtr->tkwin, penPtr)
        != TCL_OK) {
        return TCL_ERROR;
    }
    /*
     * Set the outline GC for this pen: GCForeground is outline color.
     * GCBackground is the fill color (only used for bitmap symbols).
     */
    /*
     * Set the outline GC for this pen: GCForeground is outline color.
     */
    gcMask = (GCLineWidth | GCForeground | GCLineStyle | GCCapStyle |
        GCJoinStyle);
    colorPtr = penPtr->symbol.outlineColor;
    gcValues.foreground = colorPtr->pixel;
    gcValues.line_width = LineWidth(penPtr->symbol.outlineWidth);
    gcValues.cap_style = CapProjecting;
    gcValues.join_style = JoinRound;
    gcValues.line_style = LineSolid;

    newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    if (penPtr->symbol.outlineGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.outlineGC);
    }
    penPtr->symbol.outlineGC = newGC;

    gcValues.foreground = penPtr->disabledColor->pixel;
    newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    if (penPtr->symbol.disabledOutlineGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.disabledOutlineGC);
    }
    penPtr->symbol.disabledOutlineGC = newGC;
    
    /* Fill GC for symbols: GCForeground is fill color */

    gcMask = (GCLineWidth | GCForeground);
    colorPtr = penPtr->symbol.fillColor;
    newGC = NULL;
    if (colorPtr != NULL) {
        gcValues.foreground = colorPtr->pixel;
        newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    }
    if (penPtr->symbol.fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.fillGC);
    }
    penPtr->symbol.fillGC = newGC;

    gcValues.foreground = penPtr->disabledColor->pixel;
    newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    if (penPtr->symbol.disabledFillGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.disabledFillGC);
    }
    penPtr->symbol.disabledFillGC = newGC;

    /* Line segments */

    gcMask = (GCLineWidth | GCForeground | GCLineStyle | GCCapStyle |
        GCJoinStyle);
    gcValues.cap_style = CapProjecting;
    gcValues.join_style = JoinRound;
    gcValues.line_style = LineSolid;
    gcValues.line_width = LineWidth(penPtr->traceWidth);

    colorPtr = penPtr->traceOffColor;
    if (colorPtr != NULL) {
        gcMask |= GCBackground;
        gcValues.background = colorPtr->pixel;
    }
    colorPtr = penPtr->traceColor;
    gcValues.foreground = colorPtr->pixel;
    if (LineIsDashed(penPtr->traceDashes)) {
        gcValues.line_width = penPtr->traceWidth;
        gcValues.line_style = (colorPtr == NULL) ? 
            LineOnOffDash : LineDoubleDash;
    }
    newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
    if (LineIsDashed(penPtr->traceDashes)) {
        penPtr->traceDashes.offset = penPtr->traceDashes.values[0] / 2;
        Blt_SetDashes(graphPtr->display, newGC, &penPtr->traceDashes);
    }
    if (penPtr->traceGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, penPtr->traceGC);
    }
    penPtr->traceGC = newGC;

    gcValues.foreground = penPtr->disabledColor->pixel;
    gcValues.background = penPtr->disabledColor->pixel;
    newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
    if (LineIsDashed(penPtr->traceDashes)) {
        penPtr->traceDashes.offset = penPtr->traceDashes.values[0] / 2;
        Blt_SetDashes(graphPtr->display, newGC, &penPtr->traceDashes);
    }
    if (penPtr->disabledTraceGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, penPtr->disabledTraceGC);
    }
    penPtr->disabledTraceGC = newGC;

    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DestroyPenProc --
 *
 *      Release memory and resources allocated for the style.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Everything associated with the pen style is freed up.
 *
 *---------------------------------------------------------------------------
 */
static void
DestroyPenProc(Graph *graphPtr, Pen *basePtr)
{
    ContourPen *penPtr = (ContourPen *)basePtr;

    FreePenColors(penPtr);
    Blt_Ts_FreeStyle(graphPtr->display, &penPtr->valueStyle);
    if (penPtr->symbol.outlineGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.outlineGC);
    }
    if (penPtr->symbol.fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.fillGC);
    }
    if (penPtr->symbol.disabledFillGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.disabledFillGC);
    }
    if (penPtr->symbol.disabledOutlineGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.disabledOutlineGC);
    }
    if (penPtr->traceGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, penPtr->traceGC);
    }
    if (penPtr->disabledTraceGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, penPtr->disabledTraceGC);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureProc --
 *
 *      Sets up the appropriate configuration parameters in the GC.  It is
 *      assumed the parameters have been previously set by a call to
 *      Blt_ConfigureWidget.
 *
 * Results:
 *      The return value is a standard TCL result.  If TCL_ERROR is returned,
 *      then interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information such as contour foreground/background
 *      color and stipple etc. get set in a new GC.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigureProc(Graph *graphPtr, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    unsigned long gcMask;
    GC newGC;
    XGCValues gcValues;

    if (ConfigurePenProc(graphPtr, (Pen *)elemPtr->builtinPenPtr) != TCL_OK) {
        return TCL_ERROR;
    }

    /* Line segments */

    gcMask = (GCLineWidth | GCForeground | GCLineStyle | GCCapStyle |
        GCJoinStyle);
    gcValues.cap_style  = CapRound;
    gcValues.join_style = JoinRound;
    gcValues.line_style = LineSolid;
    gcValues.line_width = LineWidth(elemPtr->meshWidth);
    gcValues.background = gcValues.foreground = elemPtr->meshColor->pixel;
    if (elemPtr->meshOffColor != NULL) {
        gcValues.background = elemPtr->meshOffColor->pixel;
    }
    if (LineIsDashed(elemPtr->meshDashes)) {
        gcValues.line_style = (elemPtr->meshOffColor != NULL) ?
            LineDoubleDash : LineOnOffDash;
    }
    newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
    if (LineIsDashed(elemPtr->meshDashes)) {
        elemPtr->meshDashes.offset = elemPtr->meshDashes.values[0] / 2;
        Blt_SetDashes(graphPtr->display, newGC, &elemPtr->meshDashes);
    }
    if (elemPtr->meshGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, elemPtr->meshGC);
    }
    elemPtr->meshGC = newGC;
    if (Blt_ConfigModified(elemPtr->configSpecs, "-values", "-mesh", 
                (char *)NULL)) {
        graphPtr->flags |= RESET_WORLD;
        elemPtr->flags |= MAP_PENDING | TRIANGLES;
    }
    if (Blt_ConfigModified(elemPtr->configSpecs, "-*data", "-showwireframe", 
            "-map*", "-label", "-hide", "-z", "-mesh", (char *)NULL)) {
        elemPtr->flags |= MAP_PENDING;
        graphPtr->flags |= MAP_PENDING;
    }
    return TCL_OK;
}

static void
ExtentsProc(Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    float xMin, yMin, xMax, yMax;
    int numVertices;
    
    if ((elemPtr->mesh == NULL) || (elemPtr->z.numValues == 0)) {
        return;                         /* No mesh or values configured. */
    }
    Blt_Mesh_GetVertices(elemPtr->mesh, &numVertices);
    if (numVertices < 3) {
        return;
    }
    Blt_Mesh_GetExtents(elemPtr->mesh, &xMin, &yMin, &xMax, &yMax);
    if (xMin < elemPtr->axes.x->dataRange.min) {
        elemPtr->axes.x->dataRange.min = xMin;
    }
    if (xMax > elemPtr->axes.x->dataRange.max) {
        elemPtr->axes.x->dataRange.max = xMax;
    }
    if (yMin < elemPtr->axes.y->dataRange.min) {
        elemPtr->axes.y->dataRange.min = yMin;
    }
    if (yMax > elemPtr->axes.y->dataRange.max) {
        elemPtr->axes.y->dataRange.max = yMax;
    }
    if (elemPtr->z.min < elemPtr->zAxisPtr->dataRange.min) {
        elemPtr->zAxisPtr->dataRange.min = elemPtr->z.min;
    } 
    if (elemPtr->z.max > elemPtr->zAxisPtr->dataRange.max) {
        elemPtr->zAxisPtr->dataRange.max = elemPtr->z.max;
    } 
}

/*
 *---------------------------------------------------------------------------
 *
 * NearestProc --
 *
 *      Find the nearest mesh vertex to the specified screen coordinates.
 *
 * Results:
 *      None.
 *
 * Side Effects:  
 *      The search structure will be willed with the information of the
 *      nearest point.
 *
 *---------------------------------------------------------------------------
 */
static void
NearestProc(Graph *graphPtr, Element *basePtr, NearestElement *nearestPtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;

    if (nearestPtr->mode == NEAREST_SEARCH_POINTS) {
        NearestPoint(elemPtr, nearestPtr);
    } else {
        NearestEdge(elemPtr, nearestPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DestroyProc --
 *
 *      Release memory and resources allocated for the contour element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Everything associated with the contour element is freed up.
 *
 *---------------------------------------------------------------------------
 */
static void
DestroyProc(Graph *graphPtr, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;

    DestroyPenProc(graphPtr, (Pen *)elemPtr->builtinPenPtr);
    ResetElement(elemPtr);
    if (elemPtr->triangles != NULL) {
        Blt_Free(elemPtr->triangles);
        elemPtr->triangles = NULL;
        elemPtr->numTriangles = 0;
    }
    Blt_Chain_Destroy(elemPtr->hullTraces);
    Blt_Chain_Destroy(elemPtr->isolines);
    Blt_Tags_Reset(&elemPtr->isoTags);
    if (elemPtr->meshGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, elemPtr->meshGC);
    }
    if (elemPtr->mesh != NULL) {
        Blt_Mesh_DeleteNotifier(elemPtr->mesh, MeshChangedProc, elemPtr);
    }
}

static void
MapSymbols(Graph *graphPtr, ContourElement *elemPtr, ContourIsoline *isoPtr)
{
    Blt_HashTable pointTable;
    IsolineSegment *s;
    Region2d exts;
    Trace *tracePtr;
    TracePoint *p;
 
    Blt_InitHashTable(&pointTable, sizeof(PointKey) / sizeof(int));
    Blt_Graph_Extents(elemPtr, &exts);
    tracePtr = NewTrace(isoPtr->traces);
    for (s = isoPtr->segments; s != NULL; s = s->next) {
        PointKey key;
        Blt_HashEntry *hPtr;
        int isNew;

        if ((s->flags & CLIP_LEFT) == 0) {
            MakePointKey(&key, s->x1, s->y1);
            hPtr = Blt_CreateHashEntry(&pointTable, &key, &isNew);
            assert(hPtr != NULL);
            if ((isNew) && (PointInRegion(&exts, s->x1, s->y1))) {
                p = NewPoint(elemPtr, s->x1, s->y1, pointTable.numEntries);
                AppendPoint(tracePtr, p);
                p->flags |= SYMBOL;
            }
        }
        if ((s->flags & CLIP_RIGHT) == 0) {
            MakePointKey(&key, s->x2, s->y2);
            hPtr = Blt_CreateHashEntry(&pointTable, &key, &isNew);
            assert(hPtr != NULL);
            if ((isNew) && (PointInRegion(&exts, s->x2, s->y2))) {
                p = NewPoint(elemPtr, s->x2, s->y2, pointTable.numEntries);
                AppendPoint(tracePtr, p);
                p->flags |= SYMBOL;
            }
        }
    }
    Blt_DeleteHashTable(&pointTable);
}

/*
 *---------------------------------------------------------------------------
 *
 * MapProc --
 *
 *      Calculates the actual screen coordinates of the contour element.
 *      The screen coordinates are saved in the contour element structure.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MapProc(Graph *graphPtr, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;
    Tcl_Interp *interp;
    int numVertices;
    
    interp = elemPtr->obj.graphPtr->interp;
    ResetElement(elemPtr);
    elemPtr->pointPool = Blt_Pool_Create(BLT_FIXED_SIZE_ITEMS);
    elemPtr->segmentPool = Blt_Pool_Create(BLT_FIXED_SIZE_ITEMS);
    if (elemPtr->mesh == NULL) {
        return;
    }
    Blt_Mesh_GetVertices(elemPtr->mesh, &numVertices);
    if (elemPtr->z.numValues != numVertices) {
        char mesg[500];

        sprintf(mesg, "# of mesh (%d) and field points (%d) disagree.",
                numVertices, elemPtr->z.numValues);
        Tcl_AppendResult(interp, mesg, (char *)NULL);
        Tcl_BackgroundError(interp);
        return;                         /* Wrong # of field points */
    }
    GetScreenPoints(elemPtr);
    if (elemPtr->flags & TRIANGLES) {
        MapMesh(elemPtr);
    }
    if (elemPtr->flags & WIREFRAME) {
        MapWireframe(elemPtr);
    }
    /* Map the convex hull representing the boundary of the mesh. */
    MapTraces(elemPtr, elemPtr->hullTraces);
#ifdef notdef
    MapActiveTriangles(elemPtr);
#endif
    /* Map contour isolines. */
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;

        contIsoPtr = Blt_Chain_GetValue(link);
        MapIsoline(elemPtr, contIsoPtr);
        MapSymbols(graphPtr, elemPtr, contIsoPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawProc --
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      X drawing commands are output.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawProc(Graph *graphPtr, Drawable drawable, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    DrawMesh(graphPtr, drawable, elemPtr);
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->flags & HIDDEN) {
            continue;                   /* Don't draw this isoline. */
        }
        penPtr = (contIsoPtr->isoPtr->penPtr != NULL) ?
            (ContourPen *)contIsoPtr->isoPtr->penPtr : elemPtr->penPtr;
        if (elemPtr->flags & ISOLINES) {
            DrawIsoline(graphPtr, drawable, elemPtr, contIsoPtr, penPtr);
        }
        if ((elemPtr->flags & SYMBOLS) && (penPtr->symbol.type != SYMBOL_NONE)) {
            DrawSymbols(graphPtr, drawable, contIsoPtr, penPtr);
        }
  }
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawActiveProc --
 *
 *      Draws contours representing the active segments of the isolines.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      X drawing commands are output.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawActiveProc(Graph *graphPtr, Drawable drawable, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    /*  DrawMesh(graphPtr, drawable, elemPtr); */
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;

        contIsoPtr = Blt_Chain_GetValue(link);
        if ((contIsoPtr->flags & ACTIVE) == 0) {
            continue;                   /* Only draw active isolines. */
        }
        penPtr = (ContourPen *)contIsoPtr->isoPtr->activePenPtr;
        if (penPtr == NULL) {
            penPtr = elemPtr->activePenPtr;
        }
        if ((elemPtr->flags & ISOLINES) && (penPtr->traceWidth > 0)) {
            DrawIsoline(graphPtr, drawable, elemPtr, contIsoPtr, penPtr);
        }
        if (penPtr->symbol.type != SYMBOL_NONE) {
            DrawSymbols(graphPtr, drawable, contIsoPtr, penPtr);
        }
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * ScaleSymbol --
 *
 *      Returns the scaled size for the line element. Scaling depends upon
 *      when the base line ranges for the element were set and the current
 *      range of the graph.
 *
 * Results:
 *      The new size of the symbol, after considering how much the graph
 *      has been scaled, is returned.
 *
 *---------------------------------------------------------------------------
 */
static int
ScaleSymbol(ContourElement *elemPtr, int normalSize)
{
    int maxSize;
    double scale;
    int newSize;

    scale = 1.0;
    if (elemPtr->scaleSymbols) {
        double xRange, yRange;

        xRange = (elemPtr->axes.x->max - elemPtr->axes.x->min);
        yRange = (elemPtr->axes.y->max - elemPtr->axes.y->min);
        if (elemPtr->flags & SCALE_SYMBOL) {
            /* Save the ranges as a baseline for future scaling. */
            elemPtr->xRange = xRange;
            elemPtr->yRange = yRange;
            elemPtr->flags &= ~SCALE_SYMBOL;
        } else {
            double xScale, yScale;

            /* Scale the symbol by the smallest change in the X or Y axes */
            xScale = elemPtr->xRange / xRange;
            yScale = elemPtr->yRange / yRange;
            scale = MIN(xScale, yScale);
        }
    }
    newSize = ROUND(normalSize * scale);

    /*
     * Don't let the size of symbols go unbounded. Both X and Win32 drawing
     * routines assume coordinates to be a signed short int.
     */
    maxSize = (int)MIN(elemPtr->obj.graphPtr->hRange, 
                       elemPtr->obj.graphPtr->vRange);
    if (newSize > maxSize) {
        newSize = maxSize;
    }

    /* Make the symbol size odd so that its center is a single pixel. */
    newSize |= 0x01;
    return newSize;
}

/* PostScript generation procedures. */

/*
 *---------------------------------------------------------------------------
 *
 * GetSymbolPostScriptInfo --
 *
 *      Set up the PostScript environment with the macros and attributes
 *      needed to draw the symbols of the element.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
GetSymbolPostScriptInfo(Blt_Ps ps, ContourPen *penPtr, double size)
{
    XColor *outlineColor, *fillColor, *defaultColor;

    defaultColor = GetSymbolColors(penPtr, &fillColor, &outlineColor);

    if (penPtr->symbol.type == SYMBOL_NONE) {
        Blt_Ps_XSetLineAttributes(ps, defaultColor, penPtr->traceWidth + 2,
                 &penPtr->traceDashes, CapButt, JoinMiter);
    } else {
        Blt_Ps_XSetLineWidth(ps, penPtr->symbol.outlineWidth);
        Blt_Ps_XSetDashes(ps, (Blt_Dashes *)NULL);
    }
    /*
     * Build a PostScript procedure to draw the symbols. Otherwise fill and
     * stroke the path already formed.
     */
    Blt_Ps_Append(ps, "\n/Sy {\n");
    Blt_Graph_SymbolToPostScript(ps, &penPtr->symbol, size);
    Blt_Ps_Append(ps, "} def\n\n");
}

static void
SetLineAttributes(Blt_Ps ps, ContourPen *penPtr)
{
    /* Set the attributes of the line (color, dashes, linewidth) */
    Blt_Ps_XSetLineAttributes(ps, penPtr->traceColor, penPtr->traceWidth,
                              &penPtr->traceDashes, CapButt, JoinMiter);
    if ((LineIsDashed(penPtr->traceDashes)) && 
        (penPtr->traceOffColor != NULL)) {
        Blt_Ps_Append(ps, "/DashesProc {\n  gsave\n    ");
        Blt_Ps_XSetBackground(ps, penPtr->traceOffColor);
        Blt_Ps_Append(ps, "    ");
        Blt_Ps_XSetDashes(ps, (Blt_Dashes *)NULL);
        Blt_Ps_Append(ps, "stroke\n  grestore\n} def\n");
    } else {
        Blt_Ps_Append(ps, "/DashesProc {} def\n");
    }
}

static void
PolylineToPostScript(Blt_Ps ps, Trace *tracePtr, ContourPen *penPtr)
{
    Point2d *points;
    TracePoint *p;
    size_t count;

    SetLineAttributes(ps, penPtr);
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        points[count].x = p->x;
        points[count].y = p->y;
        count++;
    }
    Blt_Ps_Append(ps, "% start trace\n");
    Blt_Ps_DrawPolyline(ps, count, points);
    Blt_Ps_Append(ps, "% end trace\n");
    Blt_Free(points);
}

/*
 *---------------------------------------------------------------------------
 *
 * HullToPostScript --
 *
 *      Draws the convex hull representing the boundary of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
HullToPostScript(Graph *graphPtr, Blt_Ps ps, ContourElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->hullTraces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        
        tracePtr = Blt_Chain_GetValue(link);
        PolylineToPostScript(ps, tracePtr, elemPtr->boundaryPenPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WireframeToPostScript --
 *
 *      Draws the segments forming of the mesh grid.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
WireframeToPostScript(Graph *graphPtr, Blt_Ps ps, ContourElement *elemPtr,
                      ContourPen *penPtr)
{
    Blt_Ps_XSetLineAttributes(ps, elemPtr->meshColor, elemPtr->meshWidth + 2,
                 &elemPtr->meshDashes, CapButt, JoinRound);
    Blt_Ps_DrawSegments2d(ps, elemPtr->numWires, elemPtr->wires);
}

/*
 *---------------------------------------------------------------------------
 *
 * TrianglesToPostScript --
 *
 *      Draws the triangles forming of the colormap of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
TrianglesToPostScript(Graph *graphPtr, Blt_Ps ps, ContourElement *elemPtr,
                      ContourPen *penPtr)
{
    Region2d exts;
    int x, y, w, h;
    int i;
    Blt_Pixel color;
    
    Blt_Graph_Extents(elemPtr, &exts);
    w = (exts.right  - exts.left) + 1;
    h = (exts.bottom - exts.top)  + 1;
    if (elemPtr->picture != NULL) {
        Blt_FreePicture(elemPtr->picture);
    }
    /* This isn't exactly right.  It assumes there is nothing drawn under
     * the triangles. There could be markers, grid lines, or other
     * elements. PDF is a better solution since it allows transparent
     * regions. */
    elemPtr->picture = Blt_CreatePicture(w, h);
    color.u32 = Blt_XColorToPixel(Blt_Bg_BorderColor(graphPtr->plotBg));
    Blt_BlankPicture(elemPtr->picture, color.u32);
    x = exts.left, y = exts.top;
    for (i = 0; i < elemPtr->numTriangles; i++) {
        DrawTriangle(elemPtr, elemPtr->picture, elemPtr->triangles + i, x, y);
    }
    /* Create a clip path from the hull and draw the picture */
    Blt_Ps_Format(ps,
                  "%% Draw triangle fill\n");
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  %g %g translate\n"
                  "  %d %d scale\n",
                  exts.left, exts.top + h,
                  w, -h);
    Blt_Ps_DrawPicture(ps, elemPtr->picture);
    Blt_Ps_Format(ps,
                  "grestore\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * MeshToPostScript --
 *
 *      Draws the mesh of contour.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MeshToPostScript(Graph *graphPtr, Blt_Ps ps, ContourElement *elemPtr)
{
    ContourPen *penPtr;

    penPtr = PEN(elemPtr);
    if (elemPtr->flags & COLORMAP) {
        TrianglesToPostScript(graphPtr, ps, elemPtr, penPtr);
    }
    if (elemPtr->flags & WIREFRAME) {
        WireframeToPostScript(graphPtr, ps, elemPtr, penPtr);
    }
    if (elemPtr->flags & BOUNDARY) {
        HullToPostScript(graphPtr, ps, elemPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * SymbolToPostScriptProc --
 *
 *      Draw a symbol centered at the given x,y window coordinate based
 *      upon the element symbol type and size.
 *
 * Results:
 *      None.
 *
 * Problems:
 *      Most notable is the round-off errors generated when calculating the
 *      centered position of the symbol.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolToPostScriptProc(Blt_Ps ps, double x, double y, Pen *basePenPtr, int size)
{
    ContourPen *penPtr = (ContourPen *)basePenPtr;
    double symbolSize;

    if (penPtr->traceWidth > 0) {
        SetLineAttributes(ps, penPtr);
        Blt_Ps_Append(ps, "% start symbolline\n");
        Blt_Ps_Append(ps, "newpath\n");
        Blt_Ps_Format(ps, "  %g %g moveto %g %g lineto\n", 
                      x - size, y, x + size, y);
        Blt_Ps_Append(ps, "DashesProc stroke\n");
        Blt_Ps_Append(ps, "% end segments\n");
    }
    symbolSize = (double)size;
    GetSymbolPostScriptInfo(ps, penPtr, symbolSize);
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  %g %g translate\n"
                  "  Sy\n"
                  "grestore\n",
                  x, y);
}

/*
 *---------------------------------------------------------------------------
 *
 * IsolineToPostScript --
 *
 *      Draws each isolines as one or more polylines.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
IsolineToPostScript(Graph *graphPtr, Blt_Ps ps, ContourElement *elemPtr,
                    ContourIsoline *isoPtr, ContourPen *penPtr)
{
    IsolineSegment *s;

    SetLineAttributes(ps, penPtr);
    if (elemPtr->flags & PALETTE) {
        XColor xc;
        XColor *colorPtr;

        xc.red   = mul257(isoPtr->paletteColor.Red);
        xc.green = mul257(isoPtr->paletteColor.Green);
        xc.blue  = mul257(isoPtr->paletteColor.Blue);
        colorPtr = Tk_GetColorByValue(graphPtr->tkwin, &xc);
        /* Temporarily set the color from the interpolated value. */
        Blt_Ps_XSetForeground(ps, colorPtr);
    } 
    Blt_Ps_Append(ps, "% start segments\n");
    Blt_Ps_Append(ps, "newpath\n");
    for (s = isoPtr->segments; s != NULL; s = s->next) {
        Blt_Ps_Format(ps, "  %g %g moveto %g %g lineto\n", 
                s->x1, s->y1, s->x2, s->y2);
        Blt_Ps_Append(ps, "DashesProc stroke\n");
    }
    Blt_Ps_Append(ps, "% end segments\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * SymbolsToPostScriptProc --
 *
 *      Draw a symbol centered at the given x,y window coordinate based
 *      upon the element symbol type and size.
 *
 * Results:
 *      None.
 *
 * Problems:
 *      Most notable is the round-off errors generated when calculating the
 *      centered position of the symbol.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolsToPostScriptProc(Blt_Ps ps, ContourIsoline *isoPtr, ContourPen *penPtr)
{
    Blt_ChainLink link;
    double size;
    int symbolSize;
    ContourElement *elemPtr;

    elemPtr = (ContourElement *)isoPtr->elemPtr;
    if (elemPtr->scaleSymbols) {
        symbolSize = ScaleSymbol(elemPtr, penPtr->symbol.size);
    } else {
        symbolSize = penPtr->symbol.size;
    }
    size = (double)symbolSize;
    GetSymbolPostScriptInfo(ps, penPtr, size);
    for (link = Blt_Chain_FirstLink(isoPtr->traces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;
        
        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags |= SYMBOL;
        for (p = tracePtr->head; p != NULL; p = p->next) {
            if (!DRAWN(tracePtr, p->flags)) {
                continue;
            }
            Blt_Ps_Format(ps,
                          "gsave\n"
                          "  %g %g translate\n"
                          "  Sy\n"
                          "grestore\n",
                          p->x, p->y, size);
        }
    }
}

#ifdef notdef
static void
ValuesToPostScript(Blt_Ps ps, Trace *tracePtr, ContourPen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    Vertex *vertices;

    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    vertices = tracePtr->elemPtr->vertices;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[TCL_DOUBLE_SPACE * 2 + 2];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        x = vertices[p->index].x;
        y = vertices[p->index].y;
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_Ps_DrawText(ps, string, &penPtr->valueStyle, p->x, p->y);
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToPostScriptProc --
 *
 *      Similar to the NormalToPostScript procedure, generates PostScript
 *      commands to display the contours representing the active contour
 *      segments of the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
ActiveToPostScriptProc(Graph *graphPtr, Blt_Ps ps, Element *basePtr)
{
#ifdef notdef
    /* FIXME */
    ContourElement *elemPtr = (ContourElement *)basePtr;
#endif
}

/*
 *---------------------------------------------------------------------------
 *
 * NormalToPostScriptProc --
 *
 *      Generates PostScript commands to form the mesh and isolines
 *      representing the contour element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
NormalToPostScriptProc(Graph *graphPtr, Blt_Ps ps, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    MeshToPostScript(graphPtr, ps, elemPtr);
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->flags & HIDDEN) {
            continue;                   /* Don't draw this isoline. */
        }
        penPtr = (ContourPen *)contIsoPtr->isoPtr->penPtr;
        if (penPtr == NULL) {
            penPtr = elemPtr->penPtr;
        }
        if (elemPtr->flags & ISOLINES) {
            IsolineToPostScript(graphPtr, ps, elemPtr, contIsoPtr, penPtr);
        }
        if (penPtr->symbol.type != SYMBOL_NONE) {
        }
            SymbolsToPostScriptProc(ps, contIsoPtr, penPtr);
    }
}

static double
GetDistance(double x, double y, Segment2d *segPtr)
{
    double dx, dy, d1, d2, t;

    dx = (x - segPtr->p.x);
    dy = (y - segPtr->p.y);
    d1 = hypot(dx, dy);
    dx = (segPtr->q.x - segPtr->p.x);
    dy = (segPtr->q.y - segPtr->p.y);
    d2 = hypot(dx, dy);
    t = d1 / d2;                        /* Distance along cutline. */
    return t;
}


void
Blt_Graph_ContourCutline(Element *basePtr, Segment2d *cutlinePtr, 
                   Blt_Vector *xVectorPtr, Blt_Vector *yVectorPtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    long i;
    double minX, maxX, minY, maxY;
    AxisRange *rangePtr;
    
    if (cutlinePtr->p.x < cutlinePtr->q.x) {
        minX = cutlinePtr->p.x, maxX = cutlinePtr->q.x;
    } else {
        minX = cutlinePtr->q.x, maxX = cutlinePtr->p.x;
    }
    if (cutlinePtr->p.y < cutlinePtr->q.y) {
        minY = cutlinePtr->p.y, maxY = cutlinePtr->q.y;
    } else {
        minY = cutlinePtr->q.y, maxY = cutlinePtr->p.y;
    }
    Blt_ResizeVector(xVectorPtr, 0);
    Blt_ResizeVector(yVectorPtr, 0);
    rangePtr = &elemPtr->zAxisPtr->dataRange;
    for (i = 0; i < elemPtr->numTriangles; i++) {
        double x43, y43, x31, y31, x21, y21;
        double t1, t2;
        Triangle *t;
        double denom, num1, num2;

        t = elemPtr->triangles + i;
        if ((maxX < MIN3(Ax,Bx,Cx)) || (minX > MAX3(Ax,Bx,Cx)) ||
            (maxY < MIN3(Ay,By,Cy)) || (minY > MAX3(Ay,By,Cy))) {
#if DEBUG_CUTLINE
            fprintf (stderr, "ignoring triangle %d\n", i);
#endif
            continue;                   /* Quick bbox test. */
        }

        /* A = 3, B = 4 */
        x43 = Bx - Ax;
        y43 = By - Ay;
        x31 = Ax - cutlinePtr->p.x;
        y31 = Ay - cutlinePtr->p.y;
        x21 = cutlinePtr->q.x - cutlinePtr->p.x;
        y21 = cutlinePtr->q.y - cutlinePtr->p.y;
        denom = (x43 * y21) - (x21 * y43);
        num1 = ((x43 * y31) - (x31 * y43));
        num2 = ((x21 * y31) - (x31 * y21));
        if (Blt_AlmostEquals(denom, 0.0)) {
            if (Blt_AlmostEquals(num1+num2, 0.0)) {
                /* Co-linear segments. */
                if ((IsBetween(Ax, cutlinePtr->p.x, cutlinePtr->q.x)) &&
                    (IsBetween(Ay, cutlinePtr->p.y, cutlinePtr->q.y))) {
                    double value;

                    t1 = GetDistance(Ax, Ay, cutlinePtr);
                    Blt_AppendToVector(xVectorPtr, t1);
                    value = rangePtr->min + Az * rangePtr->range;
                    Blt_AppendToVector(yVectorPtr, value);
                }
                if ((IsBetween(Bx, cutlinePtr->p.x, cutlinePtr->q.x)) &&
                    (IsBetween(By, cutlinePtr->p.y, cutlinePtr->q.y))) {
                    double value;

                    t1 = GetDistance(Bx, By, cutlinePtr);
                    Blt_AppendToVector(xVectorPtr, t1);
                    value = rangePtr->min + Bz * rangePtr->range;
                    Blt_AppendToVector(yVectorPtr, value);
                }
            }
        } else {
            t1 = num1 / denom;
            t2 = num2 / denom;
            if ((IsBetween(t1, 0.0, 1.0)) && (IsBetween(t2, 0.0, 1.0))) {
                double z, value;
                
                Blt_AppendToVector(xVectorPtr, t1); /* Cutline */
                z = Az + t2 * (Bz - Az);          /* Relative z-value */
                value = rangePtr->min + z * rangePtr->range;
#if DEBUG_CUTLINE
                fprintf(stderr, "1. t2=%g Az=%g Bz=%g z=%g value=%g\n", 
                        t2, Az, Bz, z, value);
#endif
                Blt_AppendToVector(yVectorPtr, value);
            }
        }
        /* B = 3, C = 4 */
        x43 = Cx - Bx;
        y43 = Cy - By;
        x31 = Bx - cutlinePtr->p.x;
        y31 = By - cutlinePtr->p.y;
        x21 = cutlinePtr->q.x - cutlinePtr->p.x;
        y21 = cutlinePtr->q.y - cutlinePtr->p.y;
        denom = (x43 * y21) - (x21 * y43);
        num1 = ((x43 * y31) - (x31 * y43));
        num2 = ((x21 * y31) - (x31 * y21));
        if (Blt_AlmostEquals(denom, 0.0)) {
            if (Blt_AlmostEquals(num1+num2, 0.0)) {
                /* Co-linear segments. */
                if ((IsBetween(Bx, cutlinePtr->p.x, cutlinePtr->q.x)) &&
                    (IsBetween(By, cutlinePtr->p.y, cutlinePtr->q.y))) {
                    double value;

                    t1 = GetDistance(Bx, By, cutlinePtr);
                    Blt_AppendToVector(xVectorPtr, t1);
                    value = rangePtr->min + (Bz * rangePtr->range);
                    Blt_AppendToVector(yVectorPtr, value);
                }
                if ((IsBetween(Cx, cutlinePtr->p.x, cutlinePtr->q.x)) &&
                    (IsBetween(Cy, cutlinePtr->p.y, cutlinePtr->q.y))) {
                    double value;

                    t1 = GetDistance(Cx, Cy, cutlinePtr);
                    Blt_AppendToVector(xVectorPtr, t1);
                    value = rangePtr->min + (Cz * rangePtr->range);
                    Blt_AppendToVector(yVectorPtr, value);
                }
            }
        } else {
            t1 = num1 / denom;
            t2 = num2 / denom;
            if ((IsBetween(t1, 0.0, 1.0)) && (IsBetween(t2, 0.0, 1.0))) {
                double z, value;
                
                Blt_AppendToVector(xVectorPtr, t1); /* Cutline */
                z = Bz + t2 * (Cz - Bz);          /* Relative z-value */
                value = rangePtr->min + (z * rangePtr->range);
#if DEBUG_CUTLINE
                fprintf(stderr, "2. t2=%g Bz=%g Cz=%g z=%g value=%g\n", 
                        t2, Bz, Cz, z, value);
#endif
                Blt_AppendToVector(yVectorPtr, value);
            }
        }
        /* C = 3, A = 4 */
        x43 = Ax - Cx;
        y43 = Ay - Cy;
        x31 = Cx - cutlinePtr->p.x;
        y31 = Cy - cutlinePtr->p.y;
        x21 = cutlinePtr->q.x - cutlinePtr->p.x;
        y21 = cutlinePtr->q.y - cutlinePtr->p.y;
        denom = (x43 * y21) - (x21 * y43);
        num1 = ((x43 * y31) - (x31 * y43));
        num2 = ((x21 * y31) - (x31 * y21));
        if (Blt_AlmostEquals(denom, 0.0)) {
            if (Blt_AlmostEquals(num1+num2, 0.0)) {
                /* 
                 * Do the segments overlap?
                 * Add edge vertices that are interior to cutline. 
                 *  x-------o----o-------x 
                 *  o------------o-------x 
                 *  x-------o------------o 
                 *  o--------------------o 
                 *  o-------x----o-------x 
                 *  x-------o----x-------o 
                 * Not handled yet. Cutline is interior to edge. 
                 *  o-------x----x-------o 
                 */
                /* Co-linear segments. */
                if ((IsBetween(Cx, cutlinePtr->p.x, cutlinePtr->q.x)) &&
                    (IsBetween(Cy, cutlinePtr->p.y, cutlinePtr->q.y))) {
                    double value;

                    t1 = GetDistance(Cx, Cy, cutlinePtr);
                    Blt_AppendToVector(xVectorPtr, t1);
                    value = rangePtr->min + Cz * rangePtr->range;
                    Blt_AppendToVector(yVectorPtr, value);
                }
                if ((IsBetween(Ax, cutlinePtr->p.x, cutlinePtr->q.x)) &&
                    (IsBetween(Ay, cutlinePtr->p.y, cutlinePtr->q.y))) {
                    double value;

                    t1 = GetDistance(Ax, Ay, cutlinePtr);
                    Blt_AppendToVector(xVectorPtr, t1);
                    value = rangePtr->min + Az * rangePtr->range;
                    Blt_AppendToVector(yVectorPtr, value);
                }
            }
        } else {
            t1 = num1 / denom;
            t2 = num2 / denom;
            if ((IsBetween(t1, 0.0, 1.0)) && (IsBetween(t2, 0.0, 1.0))) {
                double z, value;
                
                Blt_AppendToVector(xVectorPtr, t1); /* Cutline */
                z = Cz + t2 * (Az - Cz);          /* Relative z-value */
                value = rangePtr->min + z * rangePtr->range;
#if DEBUG_CUTLINE
                fprintf(stderr, "3. t2=%g Cz=%g Az=%g z=%g value=%g\n", 
                        t2, Cz, Az, z, value);
#endif
                Blt_AppendToVector(yVectorPtr, value);
            }
        }
    }
}
  
#ifdef INTEGER_MATH

#define  FRACBITS 12

typedef struct {
    int64_t A, B, C;                    /* C is the signed area of the
                                         * triangle. */
    int flag;
} EdgeEquation;

typedef struct { 
    EdgeEquation edge[3];
    int64_t red[3], green[3], blue[3], alpha[3];
    int64_t value[3];
    int64_t x1, x2, y1, y2;            
    int xOffset, yOffset;
} TriangleRenderer;

static void
InitEdgeEquation(EdgeEquation *eq, Vertex *p, Vertex *q)
{
    double a, b, c;

    a = p->y - q->y;
    b = q->x - p->x;
    c = -0.5 * ((a * (p->x + q->x)) + (b * (p->y + q->y)));
    eq->A = (int64_t)(a * (1<<FRACBITS));
    eq->B = (int64_t)(b * (1<<FRACBITS));
    eq->C = (int64_t)(c * (1<<FRACBITS));
    eq->flag = 0;
    if (eq->A >= 0) {
        eq->flag += 8;
    }
    if (eq->B >= 0) {
        eq->flag += 1;
    }
}

INLINE static void
FlipEquation(EdgeEquation *eq)
{
    eq->A = -eq->A;
    eq->B = -eq->B;
    eq->C = -eq->C;
}

static int 
InitRenderer(ContourElement *elemPtr, Triangle *t, TriangleRenderer *renPtr)
{
    Region2d bbox, exts;
    Vertex *v1, *v2, *v3;
    double scale;
    double sp0, sp1, sp2;
    int64_t a, b, c;
    int64_t area;

    v1 = elemPtr->vertices + t->a;
    v2 = elemPtr->vertices + t->b;
    v3 = elemPtr->vertices + t->c;
    memset(renPtr, 0, sizeof(TriangleRenderer));

    /* Get the triangle's bounding box. */
    bbox.left   = MIN3(v1->x, v2->x, v3->x);
    bbox.right  = MAX3(v1->x, v2->x, v3->x);
    bbox.top    = MIN3(v1->y, v2->y, v3->y);
    bbox.bottom = MAX3(v1->y, v2->y, v3->y);

    Blt_Graph_Extents(elemPtr, &exts);
    /* Do a quick minmax test on the bounding box with the plot area. */
    if ((bbox.right < exts.left) || (bbox.bottom < exts.top) ||
        (bbox.top > exts.bottom) || (bbox.left > exts.right)) {
        return FALSE;                   /* Triangle isn't visible. */
    }
    /* Clip the (possibly visible) bounding box to plot area */
    if (exts.left > bbox.left) {
        bbox.left = exts.left;
    }
    if (exts.right < bbox.right) {
        bbox.right = exts.right;
    }
    if (exts.top > bbox.top) {
        bbox.top = exts.top;
    }
    if (exts.bottom < bbox.bottom) {
        bbox.bottom = exts.bottom;
    }
#define A0      renPtr->edge[0].A
#define A1      renPtr->edge[1].A
#define A2      renPtr->edge[2].A 
#define B0      renPtr->edge[0].B
#define B1      renPtr->edge[1].B
#define B2      renPtr->edge[2].B        
#define C0      renPtr->edge[0].C
#define C1      renPtr->edge[1].C
#define C2      renPtr->edge[2].C        

    renPtr->x2 = (int64_t)(bbox.right + ((bbox.right < 0.0) ? -0.5 : 0.5));
    renPtr->x1 = (int64_t)(bbox.left + ((bbox.left < 0.0) ? -0.5 : 0.5));
    renPtr->y2 = (int64_t)(bbox.bottom + ((bbox.bottom < 0.0) ? -0.5 : 0.5));
    renPtr->y1 = (int64_t)(bbox.top + ((bbox.top < 0.0) ? -0.5 : 0.5));

    /* Compute the three edge equations */
    InitEdgeEquation(renPtr->edge + 0, v1, v2);
    InitEdgeEquation(renPtr->edge + 1, v2, v3);
    InitEdgeEquation(renPtr->edge + 2, v3, v1);
    scale = 0.0;
    /*
     * Orient edges so that the triangle's interior lies within all of
     * their positive half-spaces.
     * 
     * Assuring that the area is positive accomplishes this.
     */
    area = C0 + C1 + C2;
    if (area == 0.0) {
        return FALSE;                   /* Degenerate triangle. */
    }
    if (area < 0.0) {
        FlipEquation(renPtr->edge + 0);
        FlipEquation(renPtr->edge + 1);
        FlipEquation(renPtr->edge + 2);
        area = -area;
    }
    if (scale <= 0.0) {
        scale = (1 << FRACBITS) / ((double) area);
    }
    sp0 = v1->color.Alpha * scale;
    sp1 = v2->color.Alpha * scale;
    sp2 = v3->color.Alpha * scale;
    a = (int64_t)((A0 * sp2) + (A1 * sp0) + (A2 * sp1));
    b = (int64_t)((B0 * sp2) + (B1 * sp0) + (B2 * sp1));
    c = (int64_t)((C0 * sp2) + (C1 * sp0) + (C2 * sp1));
    renPtr->alpha[0] = a;
    renPtr->alpha[1] = b;
    renPtr->alpha[2] = (a * renPtr->x1) + (b * renPtr->y1) + c + 
        (1 << (FRACBITS - 1));
    sp0 = v1->color.Red * scale;
    sp1 = v2->color.Red * scale;
    sp2 = v3->color.Red * scale;
    a = (int64_t)((A0 * sp2) + (A1 * sp0) + (A2 * sp1));
    b = (int64_t)((B0 * sp2) + (B1 * sp0) + (B2 * sp1));
    c = (int64_t)((C0 * sp2) + (C1 * sp0) + (C2 * sp1));
    renPtr->red[0] = a;
    renPtr->red[1] = b;
    renPtr->red[2] = (a * renPtr->x1) + (b * renPtr->y1) + c + 
        (1 << (FRACBITS - 1));
    sp0 = v1->color.Green * scale;
    sp1 = v2->color.Green * scale;
    sp2 = v3->color.Green * scale;
    a = (int64_t)((A0 * sp2) + (A1 * sp0) + (A2 * sp1));
    b = (int64_t)((B0 * sp2) + (B1 * sp0) + (B2 * sp1));
    c = (int64_t)((C0 * sp2) + (C1 * sp0) + (C2 * sp1));
    renPtr->green[0] = a;
    renPtr->green[1] = b;
    renPtr->green[2] = (a * renPtr->x1) + (b * renPtr->y1) + c + 
        (1 << (FRACBITS - 1));
    sp0 = v1->color.Blue * scale;
    sp1 = v2->color.Blue * scale;
    sp2 = v3->color.Blue * scale;
    a = (int64_t)((A0 * sp2) + (A1 * sp0) + (A2 * sp1));
    b = (int64_t)((B0 * sp2) + (B1 * sp0) + (B2 * sp1));
    c = (int64_t)((C0 * sp2) + (C1 * sp0) + (C2 * sp1));
    renPtr->blue[0] = a;
    renPtr->blue[1] = b;
    renPtr->blue[2] = (a * renPtr->x1) + (b * renPtr->y1) + c + 
        (1 << (FRACBITS - 1));

    sp0 = elemPtr->z.values[v1->index] * scale;
    sp1 = elemPtr->z.values[v2->index] * scale;
    sp2 = elemPtr->z.values[v3->index] * scale;
    a = (int64_t)((A0 * sp2) + (A1 * sp0) + (A2 * sp1));
    b = (int64_t)((B0 * sp2) + (B1 * sp0) + (B2 * sp1));
    c = (int64_t)((C0 * sp2) + (C1 * sp0) + (C2 * sp1));
    renPtr->value[0] = a;
    renPtr->value[1] = b;
    renPtr->value[2] = (a * renPtr->x1) + (b * renPtr->y1) + c + 
        (1 << (FRACBITS - 1));
    return TRUE;
}
 
static void 
DrawTriangle(ContourElement *elemPtr, Pict *destPtr, Triangle *t, int xoff, 
             int yoff)
{
    int64_t t0, t1, t2, ta, tr, tb, tg;
    int x, y;  
    Blt_Pixel *destRowPtr;
    TriangleRenderer ren;
    Axis *zAxisPtr;
    
    zAxisPtr = elemPtr->zAxisPtr;
#undef A0
#undef A1
#undef A2
#undef B0
#undef B1
#undef B2
#undef C0
#undef C1
#undef C2

#define A0      ren.edge[0].A
#define A1      ren.edge[1].A
#define A2      ren.edge[2].A 
#define B0      ren.edge[0].B
#define B1      ren.edge[1].B
#define B2      ren.edge[2].B        
#define C0      ren.edge[0].C
#define C1      ren.edge[1].C
#define C2      ren.edge[2].C        
#define Aa      ren.alpha[0]
#define Ab      ren.blue[0]
#define Ag      ren.green[0]
#define Ar      ren.red[0]
#define Ba      ren.alpha[1]
#define Bb      ren.blue[1]
#define Bg      ren.green[1]
#define Br      ren.red[1]

    if (!InitRenderer(elemPtr, t, &ren)) {
        return;
    }
#ifdef notdef
    fprintf(stderr, "ren.x1=%d y1=%d x2=%d y2=%d\n", 
            ren.x1, ren.y1, ren.x2, ren.y1);
#endif
    t0 = (A0 * ren.x1) + (B0 * ren.y1) + C0;
    t1 = (A1 * ren.x1) + (B1 * ren.y1) + C1;
    t2 = (A2 * ren.x1) + (B2 * ren.y1) + C2;
    tr = ren.red[2];
    tg = ren.green[2];
    tb = ren.blue[2];
    ta = ren.alpha[2];

    destRowPtr = destPtr->bits + (destPtr->pixelsPerRow * (ren.y1 - yoff));
    for (y = ren.y1; y <= ren.y2; y++) {
        int64_t e0, e1, e2;
        int64_t r, g, b, a; 
        int inside;
        Blt_Pixel *dp;

        e0 = t0, e1 = t1, e2 = t2;
        r = tr, g = tg, b = tb, a = ta;
        inside = FALSE;
        for (x = (ren.x1 - xoff), dp = destRowPtr + x; x <= (ren.x2 - xoff); 
                x++, dp++) {
            /* all 3 edges must be >= 0 */
            if ((e0|e1|e2) >= 0) {
                int64_t cr, cb, cg;

                double cz;
                
                cz = z;
                if (cz > t->max) {
                    cz = t->max;
                }
                if (cz < t->min) {
                    cz = t->min;
                }
                dp->u32 = Blt_Palette_GetAssociatedColor(zAxisPtr->palette, cz);
#ifdef notdef
                fprintf(stderr, "z=%.17g color=(%d %d %d %d)\n",
                        cz, dp->Red, dp->Green, dp->Blue, dp->Alpha);
#endif
                dp->Alpha = 0xFF;

                cr = r >> FRACBITS;
                cg = g >> FRACBITS;
                cb = b >> FRACBITS;
                dp->Red   = CLAMP(cr);
                dp->Green = CLAMP(cg);
                dp->Blue  = CLAMP(cb);
                dp->Alpha = 0xFF;
                inside = TRUE;
            } else if (inside) {
                break;
            }
            e0 += A0, e1 += A1, e2 += A2;
            r += Ar, g += Ag, b += Ab, a += Aa;
        }
        t0 += B0, t1 += B1, t2 += B2;
        tr += Br, tg += Bg, tb += Bb, ta += Ba;   
        destRowPtr += destPtr->pixelsPerRow;
    }
}

#else 

typedef struct {
    double A, B, C;
} EdgeEquation;

typedef struct { 
    EdgeEquation eq[3];
    double value[3];
    int x1, x2, y1, y2;
    int xOffset, yOffset;
} TriangleRenderer;

static void
InitEdgeEquation(EdgeEquation *eq, Vertex *p, Vertex *q)
{
    double a, b, c;

    a = p->y - q->y;
    b = q->x - p->x;
    c = -0.5 * ((a * (p->x + q->x)) + (b * (p->y + q->y)));
    eq->A = a;
    eq->B = b;
    eq->C = c;
}

INLINE static void 
FlipEquation(EdgeEquation *eq)
{
    eq->A = -eq->A;
    eq->B = -eq->B;
    eq->C = -eq->C;
}

static int 
InitRenderer(ContourElement *elemPtr, Triangle *t, TriangleRenderer *renPtr)
{
    Region2d bbox;
    Region2d exts;
    Vertex *v1, *v2, *v3;
    double a, b, c;
    double area, scale;
    double sp0, sp1, sp2;

#define A0      renPtr->eq[0].A
#define B0      renPtr->eq[0].B
#define C0      renPtr->eq[0].C
#define A1      renPtr->eq[1].A
#define B1      renPtr->eq[1].B
#define C1      renPtr->eq[1].C
#define A2      renPtr->eq[2].A 
#define B2      renPtr->eq[2].B        
#define C2      renPtr->eq[2].C        

    v1 = elemPtr->vertices + t->a;
    v2 = elemPtr->vertices + t->b;
    v3 = elemPtr->vertices + t->c;
    memset(renPtr, 0, sizeof(TriangleRenderer));

    /* Get the triangle's bounding box. */
    bbox.left   = MIN3(v1->x, v2->x, v3->x);
    bbox.right  = MAX3(v1->x, v2->x, v3->x);
    bbox.top    = MIN3(v1->y, v2->y, v3->y);
    bbox.bottom = MAX3(v1->y, v2->y, v3->y);

    Blt_Graph_Extents(elemPtr, &exts);
    /* Do a quick minmax test on the bounding box with the plot area. */
    if ((bbox.right < exts.left) || (bbox.bottom < exts.top) ||
        (bbox.top > exts.bottom) || (bbox.left > exts.right)) {
#ifdef notdef
        fprintf(stderr, "deciding not to draw triangle %d: bbox=%g %g %g %g exts=%g %g %g %g test=%d %d %d %d\n",
                t->index, bbox.left, bbox.right, bbox.top, bbox.bottom,
                exts.left, exts.right, exts.top, exts.bottom,
                (bbox.right < exts.left), (bbox.bottom < exts.top),
                (bbox.top > exts.bottom), (bbox.left > exts.right));
#endif
        return FALSE;                   /* Triangle isn't visible. */
    }
    /* Clip the (possibly visible) bounding box to plot area */
    if (exts.left > bbox.left) {
        bbox.left = exts.left;
    }
    if (exts.right < bbox.right) {
        bbox.right = exts.right;
    }
    if (exts.top > bbox.top) {
        bbox.top = exts.top;
    }
    if (exts.bottom < bbox.bottom) {
        bbox.bottom = exts.bottom;
    }
    renPtr->x2 = (int64_t)(bbox.right + ((bbox.right < 0.0) ? -0.5 : 0.5));
    renPtr->x1 = (int64_t)(bbox.left + ((bbox.left < 0.0) ? -0.5 : 0.5));
    renPtr->y2 = (int64_t)(bbox.bottom + ((bbox.bottom < 0.0) ? -0.5 : 0.5));
    renPtr->y1 = (int64_t)(bbox.top + ((bbox.top < 0.0) ? -0.5 : 0.5));

    /* Compute the three edge equations */
    InitEdgeEquation(renPtr->eq + 0, v1, v2);
    InitEdgeEquation(renPtr->eq + 1, v2, v3);
    InitEdgeEquation(renPtr->eq + 2, v3, v1);
    /*
     * Orient edges so that the triangle's interior lies within all of
     * their positive half-spaces. Assuring that the area is positive
     * accomplishes this.
     */
    area = C0 + C1 + C2;
    if (area == 0.0) {
        fprintf(stderr, "deciding not to draw triangle: area is 0 (%g %g %g)\n",
                C0, C1, C2);
        return FALSE;                   /* Degenerate triangle. */
    }
    if (area < 0.0) {
        FlipEquation(renPtr->eq + 0);
        FlipEquation(renPtr->eq + 1);
        FlipEquation(renPtr->eq + 2);
        area = -area;
    }
    scale = 1.0 / ((double) area);
    sp0 = scale * Az;
    sp1 = scale * Bz;
    sp2 = scale * Cz;
    a = (A0 * sp2) + (A1 * sp0) + (A2 * sp1);
    b = (B0 * sp2) + (B1 * sp0) + (B2 * sp1);
    c = (C0 * sp2) + (C1 * sp0) + (C2 * sp1);
    renPtr->value[0] = a;
    renPtr->value[1] = b;
    renPtr->value[2] = a * renPtr->x1 + b * renPtr->y1 + c;
    return TRUE;
}
 
/*
 *---------------------------------------------------------------------------
 *
 * DrawTriangle --
 *
 *      Performs a scanline fill of the triangle.  The difference between
 *      this an the previous version is that here we do a palette color
 *      lookup for each pixel, instead of interpolating the color from the
 *      triangle vertices.
 *
 *---------------------------------------------------------------------------
 */
static void 
DrawTriangle(ContourElement *elemPtr, Pict *destPtr, Triangle *t, int xoff, 
             int yoff)
{
    double t0, t1, t2, tz;
    int x, y, j;  
    Blt_Pixel *destRowPtr;
    TriangleRenderer ren;
    Axis *zAxisPtr;
    
    zAxisPtr = elemPtr->zAxisPtr;
#undef A0
#undef A1
#undef A2
#undef B0
#undef B1
#undef B2
#undef C0
#undef C1
#undef C2
#define A0      ren.eq[0].A
#define B0      ren.eq[0].B
#define C0      ren.eq[0].C
#define A1      ren.eq[1].A
#define B1      ren.eq[1].B
#define C1      ren.eq[1].C
#define A2      ren.eq[2].A 
#define B2      ren.eq[2].B        
#define C2      ren.eq[2].C        
#define Av      ren.value[0]
#define Bv      ren.value[1]
#define Cv      ren.value[2]
    if (zAxisPtr->palette == NULL) {
        return;
    }
    if (!InitRenderer(elemPtr, t, &ren)) {
        return;
    }
    t0 = (A0 * ren.x1) + (B0 * ren.y1) + C0;
    t1 = (A1 * ren.x1) + (B1 * ren.y1) + C1;
    t2 = (A2 * ren.x1) + (B2 * ren.y1) + C2;
    tz = ren.value[2];
    destRowPtr = destPtr->bits + (destPtr->pixelsPerRow * (ren.y1 - yoff));
    for (j = 0, y = ren.y1; y <= ren.y2; y++, j++) {
        Blt_Pixel *dp;
        double e0, e1, e2;
        double z;
        int inside;

        e0 = t0, e1 = t1, e2 = t2;
        z = tz;
        inside = FALSE;
        for (x = (ren.x1 - xoff), dp = destRowPtr + x; x <= (ren.x2 - xoff); 
             x++, dp++) {
            /* all 3 edges must be >= 0 */
            if ((e0 >= 0) && (e1 >= 0) && (e2 >= 0)) {
                double cz;
                
                cz = z;
                if (cz > t->max) {
                    cz = t->max;
                }
                if (cz < t->min) {
                    cz = t->min;
                }
                dp->u32 = Blt_Palette_GetAssociatedColor(zAxisPtr->palette, cz);
#ifdef notdef
                fprintf(stderr, "z=%.17g color=(%d %d %d %d)\n",
                        cz, dp->Red, dp->Green, dp->Blue, dp->Alpha);
#endif
                dp->Alpha = 0xFF;
                inside = TRUE;
            } else if (inside) {
                break;
            }
            e0 += A0, e1 += A1, e2 += A2;
            z += Av;
        }
        t0 += B0, t1 += B1, t2 += B2;
        tz += Bv;
        destRowPtr += destPtr->pixelsPerRow;
    }
}
#endif

Pen *
Blt_Graph_CreateContourPen(Graph *graphPtr, unsigned int id, Blt_HashEntry *hPtr)
{
    ContourPen *penPtr;

    penPtr = Blt_AssertCalloc(1, sizeof(ContourPen));
    penPtr->obj.name = Blt_GetHashKey(&graphPtr->penTable, hPtr);
    penPtr->obj.classId = id;
    penPtr->obj.graphPtr = graphPtr;
    penPtr->hashPtr = hPtr;
    InitPen(penPtr);
    if (strcmp(penPtr->obj.name, "activeIsoline") == 0) {
        penPtr->flags = ACTIVE_PEN;
        penPtr->symbol.type = SYMBOL_CIRCLE;
    }
    Blt_SetHashValue(hPtr, penPtr);
    return (Pen *)penPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ContourElement --
 *
 *      Allocate memory and initialize methods for the new contour element.
 *
 * Results:
 *      The pointer to the newly allocated element structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the contour element structure.
 *
 *---------------------------------------------------------------------------
 */
static ElementProcs contourProcs =
{
    ConfigureProc,
    DestroyProc,
    DrawActiveProc,
    DrawProc,
    DrawSymbolProc,
    ExtentsProc,
    NULL,                               /* Find the points within the search
                                         * radius. */
    MapProc,
    NearestProc,

    ActiveToPostScriptProc,
    NormalToPostScriptProc,
    SymbolToPostScriptProc,
    ActiveToPdfProc,
    NormalToPdfProc,
    SymbolToPdfProc,
    ActiveToSvgProc,
    NormalToSvgProc,
    SymbolToSvgProc,
};

Element *
Blt_Graph_ContourElement(Graph *graphPtr, ClassId classId, Blt_HashEntry *hPtr)
{
    ContourElement *elemPtr;

    elemPtr = Blt_AssertCalloc(1, sizeof(ContourElement));
    elemPtr->procsPtr = &contourProcs;
    elemPtr->configSpecs = contourSpecs;
    elemPtr->obj.name = Blt_GetHashKey(&graphPtr->elements.nameTable, hPtr);
    Blt_Graph_SetObjectClass(&elemPtr->obj, classId);
    elemPtr->obj.graphPtr = graphPtr;
    /* By default an element's name and label are the same. */
    elemPtr->label = Blt_AssertStrdup(elemPtr->obj.name);
    elemPtr->builtinPenPtr = &elemPtr->builtinPen;
    InitPen(elemPtr->builtinPenPtr);
    elemPtr->builtinPenPtr->obj.graphPtr = graphPtr;
    elemPtr->builtinPenPtr->obj.classId = classId;
    elemPtr->penPtr = elemPtr->builtinPenPtr;
    elemPtr->hashPtr = hPtr;
    elemPtr->boundaryPenPtr = &elemPtr->builtinPen;
    elemPtr->flags |= COLORMAP | ISOLINES | TRIANGLES;
    elemPtr->opacity = 100.0;
    elemPtr->isolines = Blt_Chain_Create();
    elemPtr->hullTraces = Blt_Chain_Create();
    Blt_SetHashValue(hPtr, elemPtr);
    elemPtr->painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    return (Element *)elemPtr;
}


/* PDF generation procedures. */

static void
PdfSetLineAttributes(Blt_Pdf pdf, ContourPen *penPtr)
{
    /* Set the attributes of the line (color, dashes, linewidth) */
    Blt_Pdf_XSetLineAttributes(pdf, penPtr->traceColor,
        penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
}

static void
PolylineToPdf(Blt_Pdf pdf, Trace *tracePtr, ContourPen *penPtr)
{
    Point2d *points;
    TracePoint *p;
    size_t count;

    PdfSetLineAttributes(pdf, penPtr);
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        points[count].x = p->x;
        points[count].y = p->y;
        count++;
    }
    Blt_Pdf_DrawPolyline(pdf, count, points);
    Blt_Pdf_Append(pdf,
                   "  s\n");
    Blt_Free(points);
}

/*
 *---------------------------------------------------------------------------
 *
 * HullToPdf --
 *
 *      Draws the convex hull representing the boundary of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
HullToPdf(Graph *graphPtr, Blt_Pdf pdf, ContourElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->hullTraces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        
        tracePtr = Blt_Chain_GetValue(link);
        PolylineToPdf(pdf, tracePtr, elemPtr->boundaryPenPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WireframeToPdf --
 *
 *      Draws the segments forming of the mesh grid.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
WireframeToPdf(Graph *graphPtr, Blt_Pdf pdf, ContourElement *elemPtr,
                      ContourPen *penPtr)
{
    Blt_Pdf_XSetLineAttributes(pdf, elemPtr->meshColor, elemPtr->meshWidth + 2,
                 &elemPtr->meshDashes, CapButt, JoinRound);
    Blt_Pdf_DrawSegments2d(pdf, elemPtr->numWires, elemPtr->wires);
}

/*
 *---------------------------------------------------------------------------
 *
 * TrianglesToPdf --
 *
 *      Draws the triangles forming of the colormap of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
TrianglesToPdf(Graph *graphPtr, Blt_Pdf pdf, ContourElement *elemPtr,
                      ContourPen *penPtr)
{
    Region2d exts;
    int x, y, w, h;
    int i, id;
    Blt_Picture picture;
    
    Blt_Graph_Extents(elemPtr, &exts);
    w = (exts.right  - exts.left) + 1;
    h = (exts.bottom - exts.top)  + 1;

    picture = Blt_CreatePicture(w, h);
    Blt_BlankPicture(picture, 0x0);
    Blt_Picture_SetDisposalFlag(picture);
    x = exts.left, y = exts.top;
    for (i = 0; i < elemPtr->numTriangles; i++) {
        DrawTriangle(elemPtr, picture, elemPtr->triangles + i, x, y);
    }
    id = Blt_Pdf_GetPicture(pdf, picture);
    Blt_Pdf_Format(pdf, "%% Element \"%s\" triangles\n", elemPtr->obj.name);
    Blt_Pdf_Append(pdf, "  q    % Begin image\n");
#if 0
    Blt_Pdf_Format(pdf,
                   "    0 0 0 rg\n"
                   "    %d %d %d %d re\n"
                   "    f\n",
                   x, y, w, h);
#endif
    Blt_Pdf_Format(pdf,
                   "    %d 0 0 %d %d %d cm\n"
                   "    /Im%d Do\n",
                   w, -h, x, y + h, id);
    Blt_Pdf_Append(pdf, "  Q    % End image\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * MeshToPdf --
 *
 *      Draws the mesh of contour.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MeshToPdf(Graph *graphPtr, Blt_Pdf pdf, ContourElement *elemPtr)
{
    ContourPen *penPtr;

    penPtr = PEN(elemPtr);
    if (elemPtr->flags & COLORMAP) {
        TrianglesToPdf(graphPtr, pdf, elemPtr, penPtr);
    }
    if (elemPtr->flags & WIREFRAME) {
        WireframeToPdf(graphPtr, pdf, elemPtr, penPtr);
    }
    if (elemPtr->flags & BOUNDARY) {
        HullToPdf(graphPtr, pdf, elemPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * SymbolToPdfProc --
 *
 *      Print a symbol centered at the given x,y coordinate based
 *      upon the element symbol type and size.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolToPdfProc(Blt_Pdf pdf, double x, double y, Pen *basePenPtr, int size)             
{
    ContourPen *penPtr = (ContourPen *)basePenPtr;
    
    if (penPtr->traceWidth > 0) {
        /* Add the sample trace line to sit underneath the symbol. */
        Blt_Pdf_SetStrokeColor(pdf, penPtr->traceColor);
        Blt_Pdf_XSetLineWidth(pdf, penPtr->symbol.outlineWidth);
        Blt_Pdf_XSetDashes(pdf, &penPtr->traceDashes);
        Blt_Pdf_Format(pdf,
                       "  %g %g m %g %g l s\n",
                       x - size, y, x + size, y);
    }
    Blt_Graph_SymbolToPdf(pdf, &penPtr->symbol, x, y, (double)size);
}

/*
 *---------------------------------------------------------------------------
 *
 * IsolineToPdf --
 *
 *      Draws each isolines as one or more polylines.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
IsolineToPdf(Graph *graphPtr, Blt_Pdf pdf, ContourElement *elemPtr,
                    ContourIsoline *isoPtr, ContourPen *penPtr)
{
    IsolineSegment *s;

    PdfSetLineAttributes(pdf, penPtr);
    if (elemPtr->flags & PALETTE) {
        XColor *colorPtr;
        XColor xc;
        
        xc.red   = mul257(isoPtr->paletteColor.Red);
        xc.green = mul257(isoPtr->paletteColor.Green);
        xc.blue  = mul257(isoPtr->paletteColor.Blue);
        colorPtr = Tk_GetColorByValue(graphPtr->tkwin, &xc);
        /* Temporarily set the color from the interpolated value. */
        Blt_Pdf_SetStrokeColor(pdf, colorPtr);
    } 
    Blt_Pdf_Append(pdf, "% start segments\n");
    for (s = isoPtr->segments; s != NULL; s = s->next) {
        Blt_Pdf_Format(pdf, "  %g %g m %g %g l\n", 
                s->x1, s->y1, s->x2, s->y2);
        Blt_Pdf_Append(pdf, "  s\n");
    }
    Blt_Pdf_Append(pdf, "% end segments\n");
}


/*
 *---------------------------------------------------------------------------
 *
 * GetSymbolPdfInfo --
 *
 *      Set up the PDF environment with the colors and attributes
 *      needed to draw the symbols of the element.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolInfoToPdf(Blt_Pdf pdf, ContourPen *penPtr, int size)
{
    if (penPtr->symbol.type == SYMBOL_NONE) {
        return;
    }
    if (penPtr->symbol.type == SYMBOL_NONE) {
        Blt_Pdf_XSetLineAttributes(pdf, penPtr->traceColor,
                penPtr->traceWidth + 2, &penPtr->traceDashes, CapButt,
                JoinMiter);
    } else {
        Blt_Pdf_XSetLineWidth(pdf, penPtr->symbol.outlineWidth);
        Blt_Pdf_XSetDashes(pdf, (Blt_Dashes *)NULL);
    }

    if (penPtr->symbol.fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, penPtr->symbol.fillColor);
    }
    if ((penPtr->symbol.outlineColor != NULL) &&
        (penPtr->symbol.outlineWidth > 0)) {
        Blt_Pdf_SetStrokeColor(pdf, penPtr->symbol.outlineColor);
    }
    if (penPtr->symbol.type == SYMBOL_IMAGE) {
        Blt_Pdf_GetTkImage(pdf, penPtr->symbol.tkImage);
    }
}
/*
 *---------------------------------------------------------------------------
 *
 * SymbolsToPdf --
 *
 *      Draw a symbol centered at the given x,y window coordinate based upon
 *      the element symbol type and size.
 *
 * Results:
 *      None.
 *
 * Problems:
 *      Most notable is the round-off errors generated when calculating the
 *      centered position of the symbol.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolsToPdf(Blt_Pdf pdf, ContourIsoline *isoPtr, ContourPen *penPtr)
{
    Blt_ChainLink link;
    int size;
    Symbol *symbolPtr = &penPtr->symbol;
    
    if (isoPtr->elemPtr->scaleSymbols) {
        size = ScaleSymbol((ContourElement *)isoPtr->elemPtr, symbolPtr->size);
    } else {
        size = symbolPtr->size;
    }
    SymbolInfoToPdf(pdf, penPtr, size);
    for (link = Blt_Chain_FirstLink(isoPtr->traces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;
        
        tracePtr = Blt_Chain_GetValue(link);
        for (p = tracePtr->head; p != NULL; p = p->next) {
            if (!DRAWN(tracePtr, p->flags)) {
                continue;
            }
            Blt_Graph_SymbolToPdf(pdf, &penPtr->symbol, (double)p->x,
                                  (double)p->y, (double)size);
        }
    }
}


#ifdef notdef
static void
ValuesToPdf(Blt_Pdf pdf, Trace *tracePtr, ContourPen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    Vertex *vertices;

    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    vertices = tracePtr->elemPtr->vertices;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[TCL_DOUBLE_SPACE * 2 + 2];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        x = vertices[p->index].x;
        y = vertices[p->index].y;
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_Pdf_DrawText(pdf, string, &penPtr->valueStyle, p->x, p->y);
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToPdfProc --
 *
 *      Similar to the NormalToPdf procedure, generates Pdf
 *      commands to display the contours representing the active contour
 *      segments of the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Pdf pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
ActiveToPdfProc(Graph *graphPtr, Blt_Pdf pdf, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    MeshToPdf(graphPtr, pdf, elemPtr);
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->flags & HIDDEN) {
            continue;                   /* Don't draw this isoline. */
        }
        penPtr = (ContourPen *)contIsoPtr->isoPtr->activePenPtr;
        if (penPtr == NULL) {
            penPtr = elemPtr->activePenPtr;
        }
        if (elemPtr->flags & ISOLINES) {
            IsolineToPdf(graphPtr, pdf, elemPtr, contIsoPtr, penPtr);
        }
        if (penPtr->symbol.type != SYMBOL_NONE) {
            SymbolsToPdf(pdf, contIsoPtr, penPtr);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NormalToPdfProc --
 *
 *      Generates Pdf commands to form the mesh and isolines
 *      representing the contour element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Pdf pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
NormalToPdfProc(Graph *graphPtr, Blt_Pdf pdf, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    MeshToPdf(graphPtr, pdf, elemPtr);
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->flags & HIDDEN) {
            continue;                   /* Don't draw this isoline. */
        }
        penPtr = (ContourPen *)contIsoPtr->isoPtr->penPtr;
        if (penPtr == NULL) {
            penPtr = elemPtr->penPtr;
        }
        if (elemPtr->flags & ISOLINES) {
            IsolineToPdf(graphPtr, pdf, elemPtr, contIsoPtr, penPtr);
        }
        if (penPtr->symbol.type != SYMBOL_NONE) {
            SymbolsToPdf(pdf, contIsoPtr, penPtr);
        }
    }
}

/* SVG generation procedures. */

static void
SvgSetLineAttributes(Blt_Svg svg, ContourPen *penPtr)
{
    /* Set the attributes of the line (color, dashes, linewidth) */
    Blt_Svg_XSetLineAttributes(svg, penPtr->traceColor,
        penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
}

static void
PolylineToSvg(Blt_Svg svg, Trace *tracePtr, ContourPen *penPtr)
{
    Point2d *points;
    TracePoint *p;
    size_t count;

    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        points[count].x = p->x;
        points[count].y = p->y;
        count++;
    }
    SvgSetLineAttributes(svg, penPtr);
    Blt_Svg_Polyline(svg, count, points);
    Blt_Free(points);
}

/*
 *---------------------------------------------------------------------------
 *
 * HullToSvg --
 *
 *      Draws the convex hull representing the boundary of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
HullToSvg(Graph *graphPtr, Blt_Svg svg, ContourElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->hullTraces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        
        tracePtr = Blt_Chain_GetValue(link);
        PolylineToSvg(svg, tracePtr, elemPtr->boundaryPenPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WireframeToSvg --
 *
 *      Draws the segments forming of the mesh grid.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
WireframeToSvg(Graph *graphPtr, Blt_Svg svg, ContourElement *elemPtr,
                      ContourPen *penPtr)
{
    Blt_Svg_XSetLineAttributes(svg, elemPtr->meshColor, elemPtr->meshWidth + 2,
                 &elemPtr->meshDashes, CapButt, JoinRound);
    Blt_Svg_DrawSegments2d(svg, elemPtr->numWires, elemPtr->wires);
}

/*
 *---------------------------------------------------------------------------
 *
 * TrianglesToSvg --
 *
 *      Draws the triangles forming of the colormap of the mesh.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
TrianglesToSvg(Graph *graphPtr, Blt_Svg svg, ContourElement *elemPtr,
                      ContourPen *penPtr)
{
    Region2d exts;
    int x, y, w, h;
    int i;
    Blt_Picture picture;
    
    Blt_Graph_Extents(elemPtr, &exts);
    w = (exts.right  - exts.left) + 1;
    h = (exts.bottom - exts.top)  + 1;

    picture = Blt_CreatePicture(w, h);
    Blt_BlankPicture(picture, 0x0);
    Blt_Picture_SetDisposalFlag(picture);
    x = exts.left, y = exts.top;
    for (i = 0; i < elemPtr->numTriangles; i++) {
        DrawTriangle(elemPtr, picture, elemPtr->triangles + i, x, y);
    }
    Blt_Svg_Format(svg,
                   "<!-- Element \"%s\" triangles -->\n"
                   "<g transform=\"translate(%d,%d)\">\n",
                   elemPtr->obj.name, x, y);
    Blt_Svg_DrawPicture(svg, picture);
    Blt_Svg_Format(svg,
                   "</g>\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * MeshToSvg --
 *
 *      Draws the mesh of contour.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MeshToSvg(Graph *graphPtr, Blt_Svg svg, ContourElement *elemPtr)
{
    ContourPen *penPtr;

    penPtr = PEN(elemPtr);
    if (elemPtr->flags & COLORMAP) {
        TrianglesToSvg(graphPtr, svg, elemPtr, penPtr);
    }
    if (elemPtr->flags & WIREFRAME) {
        WireframeToSvg(graphPtr, svg, elemPtr, penPtr);
    }
    if (elemPtr->flags & BOUNDARY) {
        HullToSvg(graphPtr, svg, elemPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * SymbolToSvgProc --
 *
 *      Print a symbol centered at the given x,y coordinate based
 *      upon the element symbol type and size.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolToSvgProc(Blt_Svg svg, double x, double y, Pen *basePenPtr, int size)             
{
    ContourPen *penPtr = (ContourPen *)basePenPtr;
    double symbolSize;
    
    symbolSize = size;
    if (penPtr->traceWidth > 0) {
        /* Add the sample trace line to sit underneath the symbol. */
        Blt_Svg_SetStrokeColor(svg, penPtr->traceColor);
        Blt_Svg_XSetLineWidth(svg, penPtr->symbol.outlineWidth);
        Blt_Svg_XSetDashes(svg, &penPtr->traceDashes);
        Blt_Svg_Line(svg, x - symbolSize, y, x + symbolSize, y);
    }
    Blt_Svg_Format(svg,
                   "<g transform=\"translate(%g,%g)\">\n",
                   x, y);
    Blt_Graph_SymbolToSvg(svg, &penPtr->symbol, size);
    Blt_Svg_Format(svg,
                   "</g>\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * IsolineToSvg --
 *
 *      Draws each isolines as one or more polylines.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
IsolineToSvg(Graph *graphPtr, Blt_Svg svg, ContourElement *elemPtr,
                    ContourIsoline *isoPtr, ContourPen *penPtr)
{
    IsolineSegment *s;

    SvgSetLineAttributes(svg, penPtr);
    if (elemPtr->flags & PALETTE) {
        XColor *colorPtr;
        XColor xc;
        
        xc.red   = mul257(isoPtr->paletteColor.Red);
        xc.green = mul257(isoPtr->paletteColor.Green);
        xc.blue  = mul257(isoPtr->paletteColor.Blue);
        colorPtr = Tk_GetColorByValue(graphPtr->tkwin, &xc);
        /* Temporarily set the color from the interpolated value. */
        Blt_Svg_SetStrokeColor(svg, colorPtr);
    } 
    Blt_Svg_Format(svg,
                   "<path\n"
                   "  d=\"\n");
    for (s = isoPtr->segments; s != NULL; s = s->next) {
        Blt_Svg_Format(svg,
                       "\nM %g %g L %g %g", 
                       s->x1, s->y1, s->x2, s->y2);
    }
    Blt_Svg_Format(svg,
                   "\"\n"
                   "%s\n"
                   "/>",
                   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
}

/*
 *---------------------------------------------------------------------------
 *
 * GetSymbolSvgInfo --
 *
 *      Defines a line symbol "Ls#" that include all attributes.  
 *
 * Results:
 *      Returns the unique id of the line symbol.
 *
 *---------------------------------------------------------------------------
 */
static int
SymbolInfoToSvg(Blt_Svg svg, ContourPen *penPtr, int size)
{
    int id;
    
    if (penPtr->symbol.type == SYMBOL_NONE) {
        return -1;
    }
    Blt_Svg_Format(svg,
                   "<defs>\n");
    id = Blt_Svg_NextId(svg);
    Blt_Svg_FormatAttribute(svg, "  id=\"Ls%d\"\n", id);
    Blt_Graph_SymbolToSvg(svg, &penPtr->symbol, size);
    Blt_Svg_Format(svg,
                   "</defs>\n");
    return id;
}


/*
 *---------------------------------------------------------------------------
 *
 * SymbolsToSvg --
 *
 *      Draw a symbol centered at the given x,y window coordinate based upon
 *      the element symbol type and size.
 *
 * Results:
 *      None.
 *
 * Problems:
 *      Most notable is the round-off errors generated when calculating the
 *      centered position of the symbol.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolsToSvg(Blt_Svg svg, ContourIsoline *isoPtr, ContourPen *penPtr)
{
    Blt_ChainLink link;
    int size;
    Symbol *symbolPtr = &penPtr->symbol;
    int id;
    
    if (isoPtr->elemPtr->scaleSymbols) {
        size = ScaleSymbol((ContourElement *)isoPtr->elemPtr, symbolPtr->size);
    } else {
        size = symbolPtr->size;
    }

    /* Define how to draw the symbol.  */
    id = SymbolInfoToSvg(svg, penPtr, size);

    for (link = Blt_Chain_FirstLink(isoPtr->traces); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;
        
        tracePtr = Blt_Chain_GetValue(link);
        for (p = tracePtr->head; p != NULL; p = p->next) {
            if (!DRAWN(tracePtr, p->flags)) {
                continue;
            }
            /* Use the definition at the specific coordinate. */
            Blt_Svg_Format(svg,
                           "<use href=\"#Ls%d\" x=\"%g\" y=\"%g\"/>\n",
                           id, p->x, p->y);
        }
    }
}


#ifdef notdef
static void
ValuesToSvg(Blt_Svg svg, Trace *tracePtr, ContourPen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    Vertex *vertices;

    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    vertices = tracePtr->elemPtr->vertices;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[TCL_DOUBLE_SPACE * 2 + 2];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        x = vertices[p->index].x;
        y = vertices[p->index].y;
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_Svg_DrawText(svg, string, &penPtr->valueStyle, p->x, p->y);
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToSvgProc --
 *
 *      Similar to the NormalToSvg procedure, generates Svg
 *      commands to display the contours representing the active contour
 *      segments of the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Svg pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
ActiveToSvgProc(Graph *graphPtr, Blt_Svg svg, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    MeshToSvg(graphPtr, svg, elemPtr);
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->flags & HIDDEN) {
            continue;                   /* Don't draw this isoline. */
        }
        penPtr = (ContourPen *)contIsoPtr->isoPtr->activePenPtr;
        if (penPtr == NULL) {
            penPtr = elemPtr->activePenPtr;
        }
        if (elemPtr->flags & ISOLINES) {
            IsolineToSvg(graphPtr, svg, elemPtr, contIsoPtr, penPtr);
        }
        if (penPtr->symbol.type != SYMBOL_NONE) {
            SymbolsToSvg(svg, contIsoPtr, penPtr);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NormalToSvgProc --
 *
 *      Generates Svg commands to form the mesh and isolines
 *      representing the contour element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Svg pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
NormalToSvgProc(Graph *graphPtr, Blt_Svg svg, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    Blt_ChainLink link;

    MeshToSvg(graphPtr, svg, elemPtr);
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        ContourPen *penPtr;
        
        contIsoPtr = Blt_Chain_GetValue(link);
        if (contIsoPtr->flags & HIDDEN) {
            continue;                   /* Don't draw this isoline. */
        }
        penPtr = (ContourPen *)contIsoPtr->isoPtr->penPtr;
        if (penPtr == NULL) {
            penPtr = elemPtr->penPtr;
        }
        if (elemPtr->flags & ISOLINES) {
            IsolineToSvg(graphPtr, svg, elemPtr, contIsoPtr, penPtr);
        }
        if (penPtr->symbol.type != SYMBOL_NONE) {
            SymbolsToSvg(svg, contIsoPtr, penPtr);
        }
    }
}

Blt_Chain
Blt_Graph_GetIsolines(Graph *graphPtr, Element *basePtr)
{
    ContourElement *elemPtr = (ContourElement *)basePtr;
    
    return elemPtr->isolines;
}

Pen *
Blt_Graph_GetPen(ClientData clientData)
{
    ContourIsoline *contIsoPtr = clientData;
    
    return (Pen *)contIsoPtr->isoPtr->penPtr;
}

const char *
Blt_Graph_GetLabel(ClientData clientData)
{
    ContourIsoline *contIsoPtr = clientData;
    
    return contIsoPtr->isoPtr->label;
}

void
Blt_Graph_NearestPoint(Graph *graphPtr, Element *basePtr,
                       NearestElement *nearestPtr)
{
    Blt_ChainLink link;
    ContourElement *elemPtr = (ContourElement *)basePtr;
    
    if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
        return;
    }
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        IsolineSegment *s;
        int i;
        
        contIsoPtr = Blt_Chain_GetValue(link);
	if (contIsoPtr->isoPtr->flags & HIDDEN) {
	    continue;
	}
        for (i = 0, s = contIsoPtr->segments; s != NULL; s = s->next, i++) {
            double d1, d2;
            
            d1 = hypot(s->x1 - nearestPtr->x, s->y1 - nearestPtr->y);
            d2 = hypot(s->x2 - nearestPtr->x, s->y2 - nearestPtr->y);
#ifdef notdef
            fprintf(stderr, "segment %d: x=%d, y=%d d1=%g d2=%g x1=%g y1=%g x2=%g y2=%g\n",
                    i, nearestPtr->x, nearestPtr->y, d1, d2,
                    s->x1, s->y1, s->x2, s->y2);
#endif
            if ((d1 < d2) && (d1 < nearestPtr->distance)) {
                nearestPtr->index = i;
                nearestPtr->distance = d1;
                nearestPtr->item = contIsoPtr;
                nearestPtr->value = contIsoPtr->relValue;
                nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, s->x1, s->y1,
                                                       &elemPtr->axes);
            } else if (d2 < nearestPtr->distance) {
                nearestPtr->index = i;
                nearestPtr->distance = d2;
                nearestPtr->item = contIsoPtr->isoPtr;
                nearestPtr->value = contIsoPtr->relValue;
                nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, s->x2, s->y2,
                                                       &elemPtr->axes);
            }
        }
    }
}

void
Blt_Graph_NearestSegment(Graph *graphPtr, Element *basePtr,
                         NearestElement *nearestPtr)
{
    Blt_ChainLink link;
    ContourElement *elemPtr = (ContourElement *)basePtr;

    if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
        return;
    }
    for (link = Blt_Chain_FirstLink(elemPtr->isolines); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        ContourIsoline *contIsoPtr;
        IsolineSegment *s;
        int i;
        
        contIsoPtr = Blt_Chain_GetValue(link);
	if (contIsoPtr->isoPtr->flags & HIDDEN) {
	    continue;
	}
        for (i = 0, s = contIsoPtr->segments; s != NULL; s = s->next, i++) {
            Point2d p1, p2, b;
            double d;
            
            p1.x = s->x1, p1.y = s->y1;
            p2.x = s->x2, p2.y = s->y2;
            d = DistanceToLine(nearestPtr->x, nearestPtr->y, &p1, &p2, &b);
            if (d < nearestPtr->distance) {
                nearestPtr->index = i;
                nearestPtr->distance = d;
                nearestPtr->item = contIsoPtr->isoPtr;
                nearestPtr->value = contIsoPtr->relValue;
                nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, b.x, b.y,
                        &elemPtr->axes);
            }
        }
    }   
}
