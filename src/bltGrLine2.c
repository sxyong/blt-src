/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrLine2.c --
 *
 * This module implements line graph and stripchart elements for the BLT
 * graph widget.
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

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#include <X11/Xutil.h>
#include "bltMath.h"
#include "bltBind.h"
#include "bltPdf.h"
#include "bltPs.h"
#include "bltSvg.h"
#include "bltBg.h"
#include "tkDisplay.h"
#include "bltImage.h"
#include "bltPalette.h"
#include "bltPicture.h"
#include "bltPaintBrush.h"
#include "bltGraph.h"
#include "bltGrAxis.h"
#include "bltGrLegd.h"
#include "bltGrElem.h"
#include "bltPainter.h"

#define JCLAMP(c)       ((((c) < 0.0) ? 0.0 : ((c) > 1.0) ? 1.0 : (c)))

#define SIN15           0.2588190451
#define COS15           0.96592582628
#define SIN18           0.3090169
#define COS18           0.90929
#define COS30           0.86602540378443871
#define COS36           0.8090169
#define COS45           0.7071067
#define COS72           0.3090169
#define SIN30           0.5
#define SIN36           0.5877852
#define SIN45           0.7071067
#define SIN72           0.9510565
#define SQRT_PI         1.77245385090552
#define S_RATIO         0.886226925452758

#define TAN36           0.7265425
#define TAN72           3.0776835
#define TAN18           0.3249196
/* Trace flags. */
#define RECOUNT         (1<<10)         /* Trace needs to be fixed. */

/* Flags for trace's point and segments. */
#define VISIBLE         (1<<0)          /* Point is on visible on screen. */
#define KNOT            (1<<1)          /* Point is a knot, original data
                                         * point. */
#define SYMBOL          (1<<2)          /* Point is designated to have a
                                         * symbol. This is only used when
                                         * reqMaxSymbols is non-zero. */
#define ACTIVE_POINT    (1<<3)          /* Point is active. This is only used
                                         * when numActiveIndices is greater
                                         * than zero. */
/* Flags describing visibility of error bars. */
#define XLOW            (1<<6)          /* Segment is part of the low x-value
                                         * error bar. */
#define XHIGH           (1<<7)          /* Segment is part of the high x-value
                                         * error bar. */
#define XERROR          (XHIGH | XLOW)  /* Display both low and high error bars 
                                         * for x-coordinates. */
#define YLOW            (1<<8)          /* Segment is part of the low y-value
                                         * error bar. */
#define YHIGH           (1<<9)          /* Segment is part of the high y-value
                                         * error bar. */
#define YERROR          (YHIGH | YLOW)  /* Display both low and high error
                                         * bars for y-coordinates. */

#define NOTPLAYING(g,i) \
    (((g)->subset.enabled) && (((i) < (g)->subset.t1) || \
                               ((i) > (g)->subset.t2)))

#define PLAYING(t,i) \
    ((!(t)->elemPtr->obj.graphPtr->subset.enabled) || \
     (((i) >= (t)->elemPtr->obj.graphPtr->subset.t1) && \
      ((i) <= (t)->elemPtr->obj.graphPtr->subset.t2)))

#define DRAWN(t,f)     (((f) & (t)->drawFlags) == (t)->drawFlags)

#define BROKEN_TRACE(dir,last,next) \
    (((((dir) & PEN_DECREASING) == 0) && ((next) < (last))) || \
     ((((dir) & PEN_INCREASING) == 0) && ((next) > (last))))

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

#define PATTERN_SOLID   ((Pixmap)1)

#define PEN_INCREASING  1               /* Draw line segments for only
                                         * those data points whose
                                         * abscissas are monotonically
                                         * increasing in order. */
#define PEN_DECREASING  2               /* Lines will be drawn between only
                                         * those points whose abscissas are
                                         * decreasing in order. */

#define PEN_BOTH_DIRECTIONS     (PEN_INCREASING | PEN_DECREASING)

/* Lines will be drawn between points regardless of the ordering of the
 * abscissas */


#define SMOOTH_NONE             0       /* Line segments */
#define SMOOTH_STEP             1       /* Step-and-hold */
#define SMOOTH_NATURAL          2       /* Natural cubic spline */
#define SMOOTH_QUADRATIC        3       /* Quadratic spline */
#define SMOOTH_CATROM           4       /* Catrom spline */

#define SMOOTH_PARAMETRIC       8       /* Parametric spline */

typedef struct {
    const char *name;
    int flags;
} SmoothingTable;

static SmoothingTable smoothingTable[] = {
    { "none",                   SMOOTH_NONE                             },
    { "linear",                 SMOOTH_NONE                             },
    { "step",                   SMOOTH_STEP                             },
    { "natural",                SMOOTH_NATURAL                          },
    { "cubic",                  SMOOTH_NATURAL                          },
    { "quadratic",              SMOOTH_QUADRATIC                        },
    { "catrom",                 SMOOTH_CATROM                           },
    { "parametriccubic",        SMOOTH_NATURAL | SMOOTH_PARAMETRIC      },
    { "parametricquadratic",    SMOOTH_QUADRATIC | SMOOTH_PARAMETRIC    },
    { (char *)NULL,             0                                       }
};

typedef struct _LineElement LineElement;

typedef struct {
    GraphObject obj;
    const char *typeId;                 /* String token identifying the
                                         * type of pen. */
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

    /* Error bar attributes. */
    unsigned int errorFlags;            /* Indicates error bars to display. */
    int errorLineWidth;                 /* Width of the error bar segments. */
    int errorCapWidth;                  /* Width of the cap on error bars. */
    XColor *errorColor;                 /* Color of the error bar. */
    GC errorGC;                         /* Error bar graphics context. */
    GC disabledErrorGC;                 /* Error bar graphics context. */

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
    Tcl_Obj *errorObjPtr;               /* Color for the errorbar. "defcolor" 
                                         * selects the -color value. */
    Tcl_Obj *outlineObjPtr;             /* Color for the 3D border outline
                                         * and the stipple.  "defcolor" 
                                         * selects the -color value. */
    Tcl_Obj *fillObjPtr;                /* Color for the background of the
                                         * bar. May be "". "defcolor" selects
                                         * the -color value. */
    Tcl_Obj *valueObjPtr;               /* Color for the value text.
                                         * "defcolor" selects the -color
                                         * value. */
    Tcl_Obj *stippleObjPtr;             /* Color for the stipple foreground.
                                         * "defcolor" selects the -color
                                         * value. */
    Tcl_Obj *traceObjPtr;               /* Color for the trace. "defcolor" 
                                         * selects the -color
                                         * value. */
    Tcl_Obj *traceOffObjPtr;            /* Color for the off dash trace.
                                         * May be "". "defcolor" selects
                                         * the -color value. */
} LinePen;

/* 
 * A TraceSegment represents the individual line segment (which is part of
 * an error bar) in a trace.  Included is the both the index of the data
 * point it is associated with and the flags or the point (if it's active,
 * etc).
 */
typedef struct _TraceSegment {
    struct _TraceSegment *next;         /* Pointer to next point in trace. */
    float x1, y1, x2, y2;               /* Screen coordinate of the point. */
    int index;                          /* Index of this coordinate
                                         * pointing back to the raw world
                                         * values in the individual data
                                         * arrays. This index is replicated
                                         * for generated values. */
    unsigned int flags;                 /* Flags associated with a segment
                                         * are described below. */
} TraceSegment;

/* 
 * A trace represents a polyline of connected line segments using the same
 * line and symbol style.  They are stored in a chain of traces.
 */
typedef struct _Trace {
    LineElement *elemPtr;
    TracePoint *head, *tail;
    Blt_ChainLink link;
    LinePen *penPtr;
    unsigned short flags;               /* Flags associated with a trace
                                         * are described blow. */
    unsigned short drawFlags;           /* Flags for individual points and
                                         * segments when drawing the
                                         * trace. */
    int numPoints;                      /* # of points in the trace. */

    /* Fields specific to the line trace. */
    TraceSegment *segments;             /* Segments used for errorbars. */
    int numSegments;
    Point2d *fillPts;                   /* Polygon representing the area
                                         * under the curve.  May be a
                                         * degenerate polygon. */
    int numFillPts;
} Trace;

typedef struct {
    Weight weight;                      /* Weight range where this pen is
                                         * valid. */
    LinePen *penPtr;                    /* Pen to use. */
} LineStyle;

struct _LineElement {
    GraphObject obj;                  /* Must be first field in element. */
    unsigned int flags;         
    Blt_HashEntry *hashPtr;

    /* Fields specific to elements. */
    Blt_ChainLink link;                 /* Element's link in display list. */
    const char *label;                  /* Label displayed in legend */
    Axis2d axes;                        /* X-axis and Y-axis mapping the
                                         * element */
    ElemValues x, y, w;                 /* Contains array of floating point
                                         * graph coordinate values. Also
                                         * holds min/max * and the number
                                         * of coordinates */
    Blt_HashTable activeTable;          /* Table of indices which indicate
                                         * which data points are active
                                         * (drawn * with "active"
                                         * colors). */
    int numActiveIndices;               /* Number of active data points.
                                         * Special case: if
                                         * numActiveIndices < 0 and the
                                         * active bit is set in "flags",
                                         * then all data points are drawn
                                         * active. */
    ElementProcs *procsPtr;
    Blt_ConfigSpec *configSpecs;        /* Configuration specifications. */
    /* Standard Pens */
    LinePen *activePenPtr;              
    LinePen *normalPenPtr;
    LinePen *builtinPenPtr;
    Blt_Chain styles;                   /* Palette of pens. */

    /* Symbol scaling */
    int scaleSymbols;                   /* If non-zero, the symbols will scale
                                         * in size as the graph is zoomed
                                         * in/out.  */

    double xRange, yRange;              /* Initial X-axis and Y-axis ranges:
                                         * used to scale the size of element's
                                         * symbol. */
    int state;
    Blt_HashTable isoTable;             /* Table of isolines to be
                                         * displayed. */

    /* Line-specific fields. */
    ElemValues xError;                  /* Relative/symmetric X error
                                         * values. */
    ElemValues yError;                  /* Relative/symmetric Y error
                                         * values. */
    ElemValues xHigh, xLow;             /* Absolute/asymmetric X-coordinate
                                         * high/low error values. */
    ElemValues yHigh, yLow;             /* Absolute/asymmetric Y-coordinate
                                         * high/low error values. */
    LinePen builtinPen;

    /* Line smoothing */
    unsigned int reqSmooth;             /* Requested smoothing function to
                                         * use for connecting the data
                                         * points */
    unsigned int smooth;                /* Smoothing function used. */
    float rTolerance;                   /* Tolerance to reduce the number
                                         * of points displayed. */

    /* Drawing-related data structures. */

    /* Area-under-curve fill attributes. */
    Blt_Bg areaBg;                      /* Background representing the
                                         * color of the area under the
                                         * curve. */
    Blt_PaintBrush brush;
    
    int reqMaxSymbols;                  /* Indicates the interval the draw
                                         * symbols.  Zero (and one) means
                                         * draw all symbols. */
    int penDir;                         /* Indicates if a change in the pen
                                         * direction should be considered a
                                         * retrace (line segment is not
                                         * drawn). */
    Blt_Chain traces;                   /* List of traces (a trace is a
                                         * series of contiguous line
                                         * segments).  New traces are
                                         * generated when either the next
                                         * segment changes the pen
                                         * direction, or the end point is
                                         * clipped by the plotting area. */
    Blt_Pool pointPool;
    Blt_Pool segmentPool;
    Axis *zAxisPtr;
};

typedef struct _Blt_Picture Pict;

static Blt_OptionParseProc ObjToSmooth;
static Blt_OptionPrintProc SmoothToObj;
static Blt_CustomOption smoothOption =
{
    ObjToSmooth, SmoothToObj, NULL, (ClientData)0
};

static Blt_OptionParseProc ObjToPenDir;
static Blt_OptionPrintProc PenDirToObj;
static Blt_CustomOption penDirOption =
{
    ObjToPenDir, PenDirToObj, NULL, (ClientData)0
};

static Blt_OptionParseProc ObjToErrorBars;
static Blt_OptionPrintProc ErrorBarsToObj;
static Blt_CustomOption errorbarsOption =
{
    ObjToErrorBars, ErrorBarsToObj, NULL, (ClientData)0
};

static Blt_OptionFreeProc FreeBackground;
static Blt_OptionParseProc ObjToBackground;
static Blt_OptionPrintProc BackgroundToObj;
static Blt_CustomOption backgroundOption = {
    ObjToBackground, BackgroundToObj, FreeBackground, (ClientData)0
};

static Blt_OptionFreeProc FreePenColorsProc;
static Blt_OptionParseProc ObjToPenColorsProc;
static Blt_OptionPrintProc PenColorsToObjProc;
static Blt_CustomOption penColorsOption = {
    ObjToPenColorsProc, PenColorsToObjProc, FreePenColorsProc, (ClientData)0
};

BLT_EXTERN Blt_CustomOption bltElementSymbolOption;
BLT_EXTERN Blt_CustomOption bltAxisOption;
BLT_EXTERN Blt_CustomOption bltColorOption;
BLT_EXTERN Blt_CustomOption bltElementTagsOption;
BLT_EXTERN Blt_CustomOption bltLinePenOption;
BLT_EXTERN Blt_CustomOption bltLineStylesOption;
BLT_EXTERN Blt_CustomOption bltValuePairsOption;
BLT_EXTERN Blt_CustomOption bltValuesOption;
BLT_EXTERN Blt_CustomOption bltXAxisOption;
BLT_EXTERN Blt_CustomOption bltYAxisOption;

#define DEF_ACTIVE_PEN          "activeLine"
#define DEF_AXIS_X              "x"
#define DEF_AXIS_Y              "y"
#define DEF_DATA                (char *)NULL
#define DEF_HIDE                "no"
#define DEF_LABEL               (char *)NULL
#define DEF_LABEL_RELIEF        "flat"
#define DEF_MAX_SYMBOLS         "0"
#define DEF_PATTERN_BG          (char *)NULL
#define DEF_PATTERN_FG          "black"
#define DEF_COLORMAP            (char *)NULL
#define DEF_REDUCE              "0.0"
#define DEF_SCALE_SYMBOLS       "yes"
#define DEF_SMOOTH              "linear"
#define DEF_STATE               "normal"
#define DEF_STYLES              ""
#define DEF_SYMBOL              "circle"
#define DEF_TAGS                "all"
#define DEF_X_DATA              (char *)NULL
#define DEF_Y_DATA              (char *)NULL


#define DEF_PEN_ACTIVE_COLOR            "red2"
#define DEF_PEN_DASHES                  (char *)NULL
#define DEF_PEN_DIRECTION               "both"
#define DEF_PEN_DISABLED_COLOR          "gray40"
#define DEF_PEN_ERRORBARS               "both"
#define DEF_PEN_ERRORBAR_CAPWIDTH       "0"
#define DEF_PEN_ERRORBAR_COLOR          RGB_BLACK
#define DEF_PEN_ERRORBAR_LINEWIDTH      "1"
#define DEF_PEN_LINEWIDTH               "1"
#define DEF_PEN_LINE_COLOR              "defcolor"
#define DEF_PEN_NORMAL_COLOR            "auto"
#define DEF_PEN_OFFDASH_COLOR           ""
#define DEF_PEN_OUTLINE_WIDTH           "1"
#define DEF_PEN_PIXELS                  "0.1i"
#define DEF_PEN_SHOW_VALUES             "no"
#define DEF_PEN_SYMBOL                  "circle"
#define DEF_PEN_SYMBOL_FILL_COLOR       "defcolor"
#define DEF_PEN_SYMBOL_OUTLINE_COLOR    "defcolor"
#define DEF_PEN_TRACE_COLOR             "defcolor"
#define DEF_PEN_TYPE                    "line"
#define DEF_PEN_VALUE_ANCHOR            "s"
#define DEF_PEN_VALUE_ANGLE             (char *)NULL
#define DEF_PEN_VALUE_COLOR             RGB_BLACK
#define DEF_PEN_VALUE_FONT              STD_FONT_NUMBERS
#define DEF_PEN_VALUE_FORMAT            "%g"

static Blt_ConfigSpec lineSpecs[] =
{
    {BLT_CONFIG_CUSTOM, "-activepen", "activePen", "ActivePen",
        DEF_ACTIVE_PEN, Blt_Offset(LineElement, activePenPtr),
        BLT_CONFIG_NULL_OK, &bltLinePenOption},
    {BLT_CONFIG_CUSTOM, "-areabackground", "areaBackground", 
        "AreaBackground", DEF_PATTERN_BG, 0, BLT_CONFIG_NULL_OK,
        &backgroundOption},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_NORMAL_COLOR, 
        Blt_Offset(LineElement, builtinPen.colorObjPtr), 0, &penColorsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_PEN_DASHES, 
        Blt_Offset(LineElement, builtinPen.traceDashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_CUSTOM, "-data", "data", "Data", DEF_DATA, 0, 0, 
        &bltValuePairsOption},
    {BLT_CONFIG_COLOR, "-disabledcolor", "disabledColor", "DisabledColor",
       DEF_PEN_DISABLED_COLOR,
       Blt_Offset(LineElement, builtinPen.disabledColor), 0},
    {BLT_CONFIG_CUSTOM, "-errorbars", "errorBars", "ErrorBars",
        DEF_PEN_ERRORBARS, Blt_Offset(LineElement, builtinPen.errorFlags), 
        BLT_CONFIG_DONT_SET_DEFAULT, &errorbarsOption},
    {BLT_CONFIG_OBJ, "-errorbarcolor", "errorBarColor", "ErrorBarColor",
        DEF_PEN_ERRORBAR_COLOR,
        Blt_Offset(LineElement, builtinPen.errorObjPtr), 0},
    {BLT_CONFIG_PIXELS_NNEG,"-errorbarlinewidth", "errorBarLineWidth", 
        "ErrorBarLineWidth", DEF_PEN_ERRORBAR_LINEWIDTH, 
        Blt_Offset(LineElement, builtinPen.errorLineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-errorbarcapwith", "errorBarCapWidth", 
        "ErrorBarCapWidth", DEF_PEN_ERRORBAR_CAPWIDTH, 
        Blt_Offset(LineElement, builtinPen.errorCapWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-fill", "fill", "Fill", DEF_PEN_SYMBOL_FILL_COLOR, 
        Blt_Offset(LineElement, builtinPen.fillObjPtr), 0},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_HIDE, 
        Blt_Offset(LineElement, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_STRING, "-label", "label", "Label", (char *)NULL, 
        Blt_Offset(LineElement, label), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_OBJ, "-linecolor", "lineColor", "LineColor", DEF_PEN_LINE_COLOR,
        Blt_Offset(LineElement, builtinPen.traceObjPtr), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_PEN_LINEWIDTH, Blt_Offset(LineElement, builtinPen.traceWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX",
        DEF_AXIS_X, Blt_Offset(LineElement, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY",
        DEF_AXIS_Y, Blt_Offset(LineElement, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_INT_NNEG, "-maxsymbols", "maxSymbols", "MaxSymbols",
        DEF_MAX_SYMBOLS, Blt_Offset(LineElement, reqMaxSymbols),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-offdash", "offDash", "OffDash", DEF_PEN_OFFDASH_COLOR, 
        Blt_Offset(LineElement, builtinPen.traceOffObjPtr), 0},
    {BLT_CONFIG_OBJ, "-outline", "outline", "Outline", 
        DEF_PEN_SYMBOL_OUTLINE_COLOR, 
        Blt_Offset(LineElement, builtinPen.outlineObjPtr), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-outlinewidth", "outlineWidth", "OutlineWidth",
        DEF_PEN_OUTLINE_WIDTH, 
        Blt_Offset(LineElement, builtinPen.symbol.outlineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-pen", "pen", "Pen", (char *)NULL, 
        Blt_Offset(LineElement, normalPenPtr), BLT_CONFIG_NULL_OK, 
        &bltLinePenOption},
    {BLT_CONFIG_CUSTOM, "-colormap", "colormap", "Colormap", DEF_COLORMAP, 
        Blt_Offset(LineElement, zAxisPtr), 0, &bltAxisOption},
    {BLT_CONFIG_PIXELS_NNEG, "-pixels", "pixels", "Pixels", DEF_PEN_PIXELS, 
        Blt_Offset(LineElement, builtinPen.symbol.size), GRAPH | STRIPCHART}, 
#ifdef notdef
    {BLT_CONFIG_FLOAT, "-reduce", "reduce", "Reduce",
        DEF_REDUCE, Blt_Offset(LineElement, rTolerance),
        GRAPH | STRIPCHART | BLT_CONFIG_DONT_SET_DEFAULT},
#endif
    {BLT_CONFIG_BOOLEAN, "-scalesymbols", "scaleSymbols", "ScaleSymbols",
        DEF_SCALE_SYMBOLS, Blt_Offset(LineElement, scaleSymbols),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_FILL, "-showvalues", "showValues", "ShowValues",
        DEF_PEN_SHOW_VALUES, Blt_Offset(LineElement, builtinPen.valueFlags),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-smooth", "smooth", "Smooth", DEF_SMOOTH, 
        Blt_Offset(LineElement, reqSmooth), BLT_CONFIG_DONT_SET_DEFAULT, 
        &smoothOption},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_STATE, 
        Blt_Offset(LineElement, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-styles", "styles", "Styles", DEF_STYLES, 
        Blt_Offset(LineElement, styles), 0, &bltLineStylesOption},
    {BLT_CONFIG_CUSTOM, "-symbol", "symbol", "Symbol", DEF_PEN_SYMBOL, 
        Blt_Offset(LineElement, builtinPen.symbol), 
        BLT_CONFIG_DONT_SET_DEFAULT, &bltElementSymbolOption},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_TAGS, 0,
        BLT_CONFIG_NULL_OK, &bltElementTagsOption},
    {BLT_CONFIG_CUSTOM, "-trace", "trace", "Trace", DEF_PEN_DIRECTION, 
        Blt_Offset(LineElement, penDir), 
        BLT_CONFIG_DONT_SET_DEFAULT, &penDirOption},
    {BLT_CONFIG_ANCHOR, "-valueanchor", "valueAnchor", "ValueAnchor",
        DEF_PEN_VALUE_ANCHOR, 
        Blt_Offset(LineElement, builtinPen.valueStyle.anchor), 0},
    {BLT_CONFIG_OBJ, "-valuecolor", "valueColor", "ValueColor",
        DEF_PEN_VALUE_COLOR, 
        Blt_Offset(LineElement, builtinPen.valueObjPtr), 0},
    {BLT_CONFIG_FONT, "-valuefont", "valueFont", "ValueFont",
        DEF_PEN_VALUE_FONT, 
        Blt_Offset(LineElement, builtinPen.valueStyle.font), 0},
    {BLT_CONFIG_STRING, "-valueformat", "valueFormat", "ValueFormat",
        DEF_PEN_VALUE_FORMAT, Blt_Offset(LineElement, builtinPen.valueFormat),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_FLOAT, "-valuerotate", "valueRotate", "ValueRotate",
        DEF_PEN_VALUE_ANGLE, 
        Blt_Offset(LineElement, builtinPen.valueStyle.angle), 0},
    {BLT_CONFIG_CUSTOM, "-weights", "weights", "Weights", (char *)NULL, 
        Blt_Offset(LineElement, w), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-x", "xData", "XData", (char *)NULL, 
        Blt_Offset(LineElement, x), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xdata", "xData", "XData", (char *)NULL, 
        Blt_Offset(LineElement, x), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xerror", "xError", "XError", (char *)NULL, 
        Blt_Offset(LineElement, xError), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xhigh", "xHigh", "XHigh", (char *)NULL, 
        Blt_Offset(LineElement, xHigh), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xlow", "xLow", "XLow", (char *)NULL, 
        Blt_Offset(LineElement, xLow), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-y", "yData", "YData", (char *)NULL, 
        Blt_Offset(LineElement, y), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-ydata", "yData", "YData", (char *)NULL, 
        Blt_Offset(LineElement, y), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-yerror", "yError", "YError", (char *)NULL, 
        Blt_Offset(LineElement, yError), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-yhigh", "yHigh", "YHigh", (char *)NULL, 
        Blt_Offset(LineElement, yHigh), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-ylow", "yLow", "YLow", (char *)NULL, 
        Blt_Offset(LineElement, yLow), 0, &bltValuesOption},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static Blt_ConfigSpec stripSpecs[] =
{
    {BLT_CONFIG_CUSTOM, "-activepen", "activePen", "ActivePen",
        DEF_ACTIVE_PEN, Blt_Offset(LineElement, activePenPtr), 
        BLT_CONFIG_NULL_OK, &bltLinePenOption},
    {BLT_CONFIG_CUSTOM, "-areabackground", "areaBackground", 
        "AreaBackground", DEF_PATTERN_BG, 0, BLT_CONFIG_NULL_OK,
        &backgroundOption},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_NORMAL_COLOR,
        Blt_Offset(LineElement, builtinPen.colorObjPtr), 0, &penColorsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_PEN_DASHES, 
        Blt_Offset(LineElement, builtinPen.traceDashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_CUSTOM, "-data", "data", "Data", DEF_DATA, 0, 0, 
        &bltValuePairsOption},
    {BLT_CONFIG_COLOR, "-disabledcolor", "disabledColor", "DisabledColor",
       DEF_PEN_DISABLED_COLOR,
       Blt_Offset(LineElement, builtinPen.disabledColor), 0},
    {BLT_CONFIG_CUSTOM, "-errorbars", "errorBars", "ErrorBars",
        DEF_PEN_ERRORBARS, Blt_Offset(LineElement, builtinPen.errorFlags), 
        BLT_CONFIG_DONT_SET_DEFAULT, &errorbarsOption},
    {BLT_CONFIG_OBJ, "-errorbarcolor", "errorBarColor", "ErrorBarColor",
        DEF_PEN_ERRORBAR_COLOR,
        Blt_Offset(LineElement, builtinPen.errorObjPtr), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-errorbarlinewidth", "errorBarLineWidth", 
        "ErrorBarLineWidth", DEF_PEN_ERRORBAR_LINEWIDTH, 
        Blt_Offset(LineElement, builtinPen.errorLineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-errorbarcapwidth", "errorBarCapWidth", 
        "ErrorBarCapWidth", DEF_PEN_ERRORBAR_CAPWIDTH, 
        Blt_Offset(LineElement, builtinPen.errorCapWidth), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-fill", "fill", "Fill", DEF_PEN_SYMBOL_FILL_COLOR, 
        Blt_Offset(LineElement, builtinPen.fillObjPtr), 0},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_HIDE, 
        Blt_Offset(LineElement, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_STRING, "-label", "label", "Label", (char *)NULL, 
        Blt_Offset(LineElement, label), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_OBJ, "-linecolor", "lineColor", "LineColor", DEF_PEN_LINE_COLOR,
        Blt_Offset(LineElement, builtinPen.traceObjPtr), 0},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth", 
        DEF_PEN_LINEWIDTH, Blt_Offset(LineElement, builtinPen.traceWidth), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_AXIS_X, 
        Blt_Offset(LineElement, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_AXIS_Y, 
        Blt_Offset(LineElement, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_INT_NNEG, "-maxsymbols", "maxSymbols", "MaxSymbols",
        DEF_MAX_SYMBOLS, Blt_Offset(LineElement, reqMaxSymbols),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-offdash", "offDash", "OffDash", DEF_PEN_OFFDASH_COLOR,
        Blt_Offset(LineElement, builtinPen.traceOffObjPtr), 0},
    {BLT_CONFIG_OBJ, "-outline", "outline", "Outline",
        DEF_PEN_SYMBOL_OUTLINE_COLOR, 
        Blt_Offset(LineElement, builtinPen.outlineObjPtr), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_NNEG, "-outlinewidth", "outlineWidth", "OutlineWidth",
        DEF_PEN_OUTLINE_WIDTH, 
        Blt_Offset(LineElement, builtinPen.symbol.outlineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-pen", "pen", "Pen", (char *)NULL, 
        Blt_Offset(LineElement, normalPenPtr), BLT_CONFIG_NULL_OK, 
        &bltLinePenOption},
    {BLT_CONFIG_PIXELS_NNEG, "-pixels", "pixels", "Pixels", DEF_PEN_PIXELS, 
        Blt_Offset(LineElement, builtinPen.symbol.size), 0},
    {BLT_CONFIG_BOOLEAN, "-scalesymbols", "scaleSymbols", "ScaleSymbols",
        DEF_SCALE_SYMBOLS, Blt_Offset(LineElement, scaleSymbols),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_FILL, "-showvalues", "showValues", "ShowValues",
        DEF_PEN_SHOW_VALUES, Blt_Offset(LineElement, builtinPen.valueFlags),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-smooth", "smooth", "Smooth", DEF_SMOOTH, 
        Blt_Offset(LineElement, reqSmooth), BLT_CONFIG_DONT_SET_DEFAULT, 
        &smoothOption},
    {BLT_CONFIG_CUSTOM, "-styles", "styles", "Styles", DEF_STYLES, 
        Blt_Offset(LineElement, styles), 0, &bltLineStylesOption},
    {BLT_CONFIG_CUSTOM, "-symbol", "symbol", "Symbol", DEF_PEN_SYMBOL, 
        Blt_Offset(LineElement, builtinPen.symbol), 
        BLT_CONFIG_DONT_SET_DEFAULT, &bltElementSymbolOption},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_TAGS, 0,
        BLT_CONFIG_NULL_OK, &bltElementTagsOption},
    {BLT_CONFIG_ANCHOR, "-valueanchor", "valueAnchor", "ValueAnchor",
        DEF_PEN_VALUE_ANCHOR, 
        Blt_Offset(LineElement, builtinPen.valueStyle.anchor), 0},
    {BLT_CONFIG_OBJ, "-valuecolor", "valueColor", "ValueColor",
        DEF_PEN_VALUE_COLOR, 
        Blt_Offset(LineElement, builtinPen.valueObjPtr), 0},
    {BLT_CONFIG_FONT, "-valuefont", "valueFont", "ValueFont",
        DEF_PEN_VALUE_FONT, 
        Blt_Offset(LineElement, builtinPen.valueStyle.font), 0},
    {BLT_CONFIG_STRING, "-valueformat", "valueFormat", "ValueFormat",
        DEF_PEN_VALUE_FORMAT, Blt_Offset(LineElement, builtinPen.valueFormat),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_FLOAT, "-valuerotate", "valueRotate", "ValueRotate",
        DEF_PEN_VALUE_ANGLE, 
        Blt_Offset(LineElement, builtinPen.valueStyle.angle),0},
    {BLT_CONFIG_CUSTOM, "-weights", "weights", "Weights", (char *)NULL, 
        Blt_Offset(LineElement, w), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-x", "xData", "XData", (char *)NULL, 
        Blt_Offset(LineElement, x), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xdata", "xData", "XData", (char *)NULL, 
        Blt_Offset(LineElement, x), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-y", "yData", "YData", (char *)NULL, 
        Blt_Offset(LineElement, y), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xerror", "xError", "XError", (char *)NULL, 
        Blt_Offset(LineElement, xError), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-ydata", "yData", "YData", (char *)NULL, 
        Blt_Offset(LineElement, y), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-yerror", "yError", "YError", (char *)NULL, 
        Blt_Offset(LineElement, yError), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xhigh", "xHigh", "XHigh", (char *)NULL, 
        Blt_Offset(LineElement, xHigh), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-xlow", "xLow", "XLow", (char *)NULL, 
        Blt_Offset(LineElement, xLow), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-yhigh", "yHigh", "YHigh", (char *)NULL, 
        Blt_Offset(LineElement, xHigh), 0, &bltValuesOption},
    {BLT_CONFIG_CUSTOM, "-ylow", "yLow", "YLow", (char *)NULL, 
        Blt_Offset(LineElement, yLow), 0, &bltValuesOption},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static Blt_ConfigSpec penSpecs[] =
{
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_ACTIVE_COLOR, 
        Blt_Offset(LinePen, colorObjPtr), ACTIVE_PEN, &penColorsOption},
    {BLT_CONFIG_CUSTOM, "-color", "color", "Color", DEF_PEN_NORMAL_COLOR, 
        Blt_Offset(LinePen, colorObjPtr), NORMAL_PEN, &penColorsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_PEN_DASHES, 
        Blt_Offset(LinePen, traceDashes), BLT_CONFIG_NULL_OK | ALL_PENS},
    {BLT_CONFIG_COLOR, "-disabledcolor", "disabledColor", "DisabledColor",
       DEF_PEN_DISABLED_COLOR, Blt_Offset(LinePen, disabledColor), ALL_PENS},
    {BLT_CONFIG_CUSTOM, "-errorbars", "errorBars", "ErrorBars",
        DEF_PEN_ERRORBARS, Blt_Offset(LinePen, errorFlags),
        BLT_CONFIG_DONT_SET_DEFAULT, &errorbarsOption},
    {BLT_CONFIG_OBJ, "-errorbarcolor", "errorBarColor", "ErrorBarColor",
        DEF_PEN_ERRORBAR_COLOR, Blt_Offset(LinePen, errorObjPtr), ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-errorbarlinewidth", "errorBarLineWidth", 
        "ErrorBarLineWidth", DEF_PEN_ERRORBAR_LINEWIDTH, 
        Blt_Offset(LinePen, errorLineWidth), 
        ALL_PENS | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-fill", "fill", "Fill", DEF_PEN_SYMBOL_FILL_COLOR, 
        Blt_Offset(LinePen, fillObjPtr), ALL_PENS},
    {BLT_CONFIG_OBJ, "-linecolor", "lineColor", "LineColor", DEF_PEN_LINE_COLOR,
        Blt_Offset(LinePen, traceObjPtr), ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth", 
        DEF_PEN_LINEWIDTH, Blt_Offset(LinePen, traceWidth), 
        ALL_PENS | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_OBJ, "-offdash", "offDash", "OffDash", DEF_PEN_OFFDASH_COLOR,
        Blt_Offset(LinePen, traceOffObjPtr), ALL_PENS},
    {BLT_CONFIG_OBJ, "-outline", "outline", "Outline",
        DEF_PEN_SYMBOL_OUTLINE_COLOR, Blt_Offset(LinePen, outlineObjPtr),
        ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-outlinewidth", "outlineWidth", "OutlineWidth",
        DEF_PEN_OUTLINE_WIDTH, Blt_Offset(LinePen, symbol.outlineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT | ALL_PENS},
    {BLT_CONFIG_PIXELS_NNEG, "-pixels", "pixels", "Pixels", DEF_PEN_PIXELS, 
        Blt_Offset(LinePen, symbol.size), ALL_PENS},
    {BLT_CONFIG_FILL, "-showvalues", "showValues", "ShowValues",
        DEF_PEN_SHOW_VALUES, Blt_Offset(LinePen, valueFlags),
        ALL_PENS | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-symbol", "symbol", "Symbol", DEF_PEN_SYMBOL, 
        Blt_Offset(LinePen, symbol), BLT_CONFIG_DONT_SET_DEFAULT | ALL_PENS, 
        &bltElementSymbolOption},
    {BLT_CONFIG_STRING, "-type", (char *)NULL, (char *)NULL, DEF_PEN_TYPE, 
        Blt_Offset(Pen, typeId), ALL_PENS | BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_ANCHOR, "-valueanchor", "valueAnchor", "ValueAnchor",
        DEF_PEN_VALUE_ANCHOR, Blt_Offset(LinePen, valueStyle.anchor), ALL_PENS},
    {BLT_CONFIG_OBJ, "-valuecolor", "valueColor", "ValueColor",
        DEF_PEN_VALUE_COLOR, Blt_Offset(LinePen, valueObjPtr), ALL_PENS},
    {BLT_CONFIG_FONT, "-valuefont", "valueFont", "ValueFont",
        DEF_PEN_VALUE_FONT, Blt_Offset(LinePen, valueStyle.font), ALL_PENS},
    {BLT_CONFIG_STRING, "-valueformat", "valueFormat", "ValueFormat",
        DEF_PEN_VALUE_FORMAT, Blt_Offset(LinePen, valueFormat),
        ALL_PENS | BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_FLOAT, "-valuerotate", "valueRotate", "ValueRotate",
        DEF_PEN_VALUE_ANGLE, Blt_Offset(LinePen, valueStyle.angle), ALL_PENS},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

typedef double (DistanceProc)(int x, int y, Point2d *p, Point2d *q, Point2d *t);

/* Forward declarations */
static PenConfigureProc ConfigurePenProc;
static PenDestroyProc DestroyPenProc;
static ElementNearestProc NearestProc;
static ElementConfigProc ConfigureProc;
static ElementDestroyProc DestroyProc;
static ElementDrawProc DrawActiveProc;
static ElementDrawProc DrawNormalProc;
static ElementDrawSymbolProc DrawSymbolProc;
static ElementFindProc FindProc;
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
static DistanceProc DistanceToYProc;
static DistanceProc DistanceToXProc;
static DistanceProc DistanceToLineProc;
static Blt_BackgroundChangedProc BackgroundChangedProc;
static Blt_BrushChangedProc BrushChangedProc;

#ifdef WIN32

static int tkpWinRopModes[] =
{
    R2_BLACK,                           /* GXclear */
    R2_MASKPEN,                         /* GXand */
    R2_MASKPENNOT,                      /* GXandReverse */
    R2_COPYPEN,                         /* GXcopy */
    R2_MASKNOTPEN,                      /* GXandInverted */
    R2_NOT,                             /* GXnoop */
    R2_XORPEN,                          /* GXxor */
    R2_MERGEPEN,                        /* GXor */
    R2_NOTMERGEPEN,                     /* GXnor */
    R2_NOTXORPEN,                       /* GXequiv */
    R2_NOT,                             /* GXinvert */
    R2_MERGEPENNOT,                     /* GXorReverse */
    R2_NOTCOPYPEN,                      /* GXcopyInverted */
    R2_MERGENOTPEN,                     /* GXorInverted */
    R2_NOTMASKPEN,                      /* GXnand */
    R2_WHITE                            /* GXset */
};

#endif


/*
 *---------------------------------------------------------------------------
 *
 * FreeBackground --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
FreeBackground(ClientData clientData, Display *display, char *widgRec,
               int offset)
{
    LineElement *elemPtr = (LineElement *)(widgRec + offset);

    if (elemPtr->brush != NULL) {
        Blt_FreeBrush(elemPtr->brush);
        elemPtr->brush = NULL;
    }
    if (elemPtr->areaBg != NULL) {
        Blt_Bg_Free(elemPtr->areaBg);
        elemPtr->areaBg = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToBackground --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToBackground(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    LineElement *elemPtr = (LineElement *)(widgRec + offset);
    Blt_Bg bg;
    Blt_PaintBrush brush;
    const char *string;
    int length;

    string = Tcl_GetStringFromObj(objPtr, &length);
    /* Handle NULL string.  */
    if (length == 0) {
        FreeBackground(clientData, Tk_Display(tkwin), widgRec, offset);
        return TCL_OK;
    }
    /* First try as a background */
    if (Blt_GetBgFromObj(interp, tkwin, objPtr, &bg) == TCL_OK) {
        FreeBackground(clientData, Tk_Display(tkwin), widgRec, offset);
        elemPtr->areaBg = bg;
    } else if (Blt_GetPaintBrushFromObj(interp, objPtr, &brush) == TCL_OK) {
        FreeBackground(clientData, Tk_Display(tkwin), widgRec, offset);
        elemPtr->brush = brush;
    } else {
        Tcl_ResetResult(interp);
        Tcl_AppendResult(interp, "bad color argument \"", string,
                "\": should be a color name, background, or paintbrush",
                (char *)NULL);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * BackgroundToObj --
 *
 *      Returns the mode style string based upon the mode flags.
 *
 * Results:
 *      The mode style string is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
BackgroundToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                char *widgRec, int offset, int flags)
{
    LineElement *elemPtr = (LineElement *)(widgRec + offset);
    const char *string;
    
    if (elemPtr->areaBg != NULL) {
        string = Blt_Bg_Name(elemPtr->areaBg);
    } else if (elemPtr->brush != NULL) {
        string = Blt_GetBrushName(elemPtr->brush);
    } else {
        string = "";
    }
    return Tcl_NewStringObj(string, -1);
}

/*
 * ObjToErrorBars --
 *
 *      Convert the string representation of a errorbar flags into its numeric
 *      form.
 *
 * Results:
 *      The return value is a standard TCL result.  The errorbar flags is
 *      written into the widget record.
 */
/*ARGSUSED*/
static int
ObjToErrorBars(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int *flagsPtr = (int *)(widgRec + offset);
    unsigned int mask;
    int i;
    int objc;
    Tcl_Obj **objv;

    if (Tcl_ListObjGetElements(NULL, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    mask = 0;
    for (i = 0; i < objc; i++) {
        const char *string;
        char c;
        
        string = Tcl_GetString(objv[i]);
        c = string[0];
        if ((c == 'x') && (strcmp(string, "x") == 0)) {
            mask |= XERROR;
        } else if ((c == 'y') && (strcmp(string, "y") == 0)) {
            mask |= YERROR;
        } else if ((c == 'x') && (strcmp(string, "xhigh") == 0)) {
            mask |= XHIGH;
        } else if ((c == 'y') && (strcmp(string, "yhigh") == 0)) {
            mask |= YHIGH;
        } else if ((c == 'x') && (strcmp(string, "xlow") == 0)) {
            mask |= XLOW;
        } else if ((c == 'y') && (strcmp(string, "ylow") == 0)) {
            mask |= YLOW;
        } else if ((c == 'b') && (strcmp(string, "both") == 0)) {
            mask |= YERROR | XERROR;
        } else {
            Tcl_AppendResult(interp, "bad errorbar value \"", string, 
                "\": should be x, y, xhigh, yhigh, xlow, ylow, or both", 
                (char *)NULL);
            return TCL_ERROR;
        }
    }
    *flagsPtr = mask;
    return TCL_OK;
}

/*
 * ErrorBarsToObj --
 *
 *      Convert the error flags value into a list of strings.
 *
 * Results:
 *      The list representing the errorbar flags is returned.
 */
/*ARGSUSED*/
static Tcl_Obj *
ErrorBarsToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               char *widgRec, int offset, int flags)
{
    int mask = *(int *)(widgRec + offset);
    Tcl_Obj *objPtr, *listObjPtr;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    if ((mask & XERROR) && (mask & YERROR)) {
        objPtr = Tcl_NewStringObj("both", 4);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    } else {
        if (mask & XERROR) {
            objPtr = Tcl_NewStringObj("x", 1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        } else if (mask & XHIGH) {
            objPtr = Tcl_NewStringObj("xhigh", 5);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        } else if (mask & XLOW) {
            objPtr = Tcl_NewStringObj("xlow", 4);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
        if (mask & YERROR) {
            objPtr = Tcl_NewStringObj("y", 1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        } else if (mask & YHIGH) {
            objPtr = Tcl_NewStringObj("yhigh", 5);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        } else if (mask & YLOW) {
            objPtr = Tcl_NewStringObj("ylow", 4);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
    }
    return listObjPtr;
}


/*
 *---------------------------------------------------------------------------
 *
 * NameOfSmooth --
 *
 *      Converts the smooth value into its string representation.
 *
 * Results:
 *      The static string representing the smooth type is returned.
 *
 *---------------------------------------------------------------------------
 */
static const char *
NameOfSmooth(unsigned int flags)
{
    SmoothingTable *smoothPtr;

    for (smoothPtr = smoothingTable; smoothPtr->name != NULL; smoothPtr++) {
        if (smoothPtr->flags == flags) {
            return smoothPtr->name;
        }
    }
    return "unknown smooth value";
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToSmooth --
 *
 *      Convert the string representation of a line style or smooth name
 *      into its numeric form.
 *
 * Results:
 *      The return value is a standard TCL result.  The smooth type is
 *      written into the widget record.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToSmooth(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    unsigned int *flagsPtr = (unsigned int *)(widgRec + offset);
    SmoothingTable *smoothPtr;
    const char *string;
    char c;

    string = Tcl_GetString(objPtr);
    c = string[0];
    for (smoothPtr = smoothingTable; smoothPtr->name != NULL; smoothPtr++) {
        if ((c == smoothPtr->name[0]) && (strcmp(string,smoothPtr->name)==0)) {
            *flagsPtr = smoothPtr->flags;
            return TCL_OK;
        }
    }
    Tcl_AppendResult(interp, "bad smooth value \"", string, "\": should be \
linear, step, natural, or quadratic", (char *)NULL);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * SmoothToObj --
 *
 *      Convert the smooth value into a string.
 *
 * Results:
 *      The string representing the smooth type or line style is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
SmoothToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            char *widgRec, int offset, int flags)
{
    int smooth = *(int *)(widgRec + offset);

    return Tcl_NewStringObj(NameOfSmooth(smooth), -1);
}


/*
 *---------------------------------------------------------------------------
 *
 * ObjToPenDir --
 *
 *      Convert the string representation of a line style or symbol name
 *      into its numeric form.
 *
 * Results:
 *      The return value is a standard TCL result.  The symbol type is
 *      written into the widget record.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPenDir(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int *penDirPtr = (int *)(widgRec + offset);
    int length;
    char c;
    char *string;

    string = Tcl_GetStringFromObj(objPtr, &length);
    c = string[0];
    if ((c == 'i') && (strncmp(string, "increasing", length) == 0)) {
        *penDirPtr = PEN_INCREASING;
    } else if ((c == 'd') && (strncmp(string, "decreasing", length) == 0)) {
        *penDirPtr = PEN_DECREASING;
    } else if ((c == 'b') && (strncmp(string, "both", length) == 0)) {
        *penDirPtr = PEN_BOTH_DIRECTIONS;
    } else {
        Tcl_AppendResult(interp, "bad trace value \"", string,
            "\" : should be \"increasing\", \"decreasing\", or \"both\"",
            (char *)NULL);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * NameOfPenDir --
 *
 *      Convert the pen direction into a string.
 *
 * Results:
 *      The static string representing the pen direction is returned.
 *
 *---------------------------------------------------------------------------
 */
static const char *
NameOfPenDir(int penDir)
{
    switch (penDir) {
    case PEN_INCREASING:
        return "increasing";
    case PEN_DECREASING:
        return "decreasing";
    case PEN_BOTH_DIRECTIONS:
        return "both";
    default:
        return "unknown trace direction";
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * PenDirToObj --
 *
 *      Convert the pen direction into a string.
 *
 * Results:
 *      The string representing the pen drawing direction is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PenDirToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            char *widgRec, int offset, int flags)
{
    int penDir = *(int *)(widgRec + offset);

    return Tcl_NewStringObj(NameOfPenDir(penDir), -1);
}

static XColor *
GetSymbolColors(LinePen *penPtr, XColor **fillColorPtr,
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
NextColor(Graph *graphPtr)
{
    const char *color;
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
    if (graphPtr->nextColorIndex >= numColors) {
        graphPtr->nextColorIndex = 0;
    }
    color = autoColors[graphPtr->nextColorIndex];
    graphPtr->nextColorIndex++;
    return color;
    
}

static Tcl_Obj *
NextColorObj(Graph *graphPtr)
{
    return Tcl_NewStringObj(NextColor(graphPtr), -1);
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
FreePenColors(LinePen *penPtr)
{
    if (penPtr->symbol.fillColor != NULL) {
        Tk_FreeColor(penPtr->symbol.fillColor);
    }
    if (penPtr->symbol.outlineColor != NULL) {
        Tk_FreeColor(penPtr->symbol.outlineColor);
    }
    if (penPtr->errorColor != NULL) {
        Tk_FreeColor(penPtr->errorColor);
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
ConfigurePenColors(Tcl_Interp *interp, Tk_Window tkwin, LinePen *penPtr)
{
    XColor *colorPtr;
    Tcl_Obj *fillObjPtr, *outlineObjPtr, *errorObjPtr, *valueObjPtr;
    Tcl_Obj *traceObjPtr, *traceOffObjPtr;
    Blt_Pixel color, light, dark;
    const char *colorName;
    
    traceOffObjPtr = traceObjPtr = valueObjPtr = errorObjPtr = outlineObjPtr =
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
    if (!IsDefaultColor(penPtr->errorObjPtr)) {
        errorObjPtr = penPtr->errorObjPtr;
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
    if (penPtr->traceColor != NULL) {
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

    /* Error bar color */
    colorPtr = Tk_AllocColorFromObj(interp, tkwin, errorObjPtr);
    if (colorPtr == NULL) {
        fprintf(stderr, "can't get error color from %s\n",
                Tcl_GetString(errorObjPtr));
        return TCL_ERROR;
    }
    if (penPtr->errorColor != NULL) {
        Tk_FreeColor(penPtr->errorColor);
    }
    penPtr->errorColor = colorPtr;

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


/*
 *---------------------------------------------------------------------------
 *
 * FreePenColorsProc --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
FreePenColorsProc(ClientData clientData, Display *display, char *widgRec,
               int offset)
{
    Tcl_Obj *colorObjPtr = *(Tcl_Obj **)(widgRec + offset);

    if (colorObjPtr != NULL) {
        Tcl_DecrRefCount(colorObjPtr);
    }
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
    GraphObject *grObjPtr = (GraphObject *)widgRec;
    Tcl_Obj **colorObjPtrPtr = (Tcl_Obj **)(widgRec + offset);
    const char *string;
    
    string = Tcl_GetString(objPtr);
    if ((string[0] == 'a') && (strcmp(string, "auto") == 0)) {
        *colorObjPtrPtr = NextColorObj(grObjPtr->graphPtr);
    } else {
        Blt_Pixel pixel;
        
        if (Blt_GetPixel(interp, string, &pixel) != TCL_OK) {
            return TCL_ERROR;
        }
        Tcl_IncrRefCount(objPtr);
        *colorObjPtrPtr = objPtr;
    }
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

/*
 *---------------------------------------------------------------------------
 *
 * ConfigurePen --
 *
 *      Sets up the appropriate configuration parameters in the GC.  It is
 *      assumed the parameters have been previously set by a call to
 *      Blt_ConfigureWidget.
 *
 * Results:
 *      The return value is a standard TCL result.  If TCL_ERROR is
 *      returned, then interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information such as line width, line style, color
 *      etc. get set in a new GC.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigurePen(Graph *graphPtr, LinePen *penPtr)
{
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
    gcValues.cap_style = CapRound;
    gcValues.join_style = JoinRound;
    gcValues.line_style = LineSolid;
    gcValues.line_width = LineWidth(penPtr->traceWidth);

    colorPtr = penPtr->traceOffColor;
    if (colorPtr != NULL) {
        gcMask |= GCBackground;
        gcValues.background = colorPtr->pixel;
    }
    gcValues.foreground = penPtr->traceColor->pixel;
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

    gcMask = (GCLineWidth | GCForeground);
    colorPtr = penPtr->errorColor;
    gcValues.line_width = LineWidth(penPtr->errorLineWidth);
    gcValues.foreground = colorPtr->pixel;
    newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    if (penPtr->errorGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->errorGC);
    }
    penPtr->errorGC = newGC;

    gcValues.foreground = penPtr->disabledColor->pixel;
    newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    if (penPtr->disabledErrorGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->disabledErrorGC);
    }
    penPtr->disabledErrorGC = newGC;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DestroyPen --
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
DestroyPen(Graph *graphPtr, LinePen *penPtr)
{
    FreePenColors(penPtr);
    Blt_Ts_FreeStyle(graphPtr->display, &penPtr->valueStyle);
    if (penPtr->symbol.outlineGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.outlineGC);
    }
    if (penPtr->symbol.fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.fillGC);
    }
    if (penPtr->errorGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->errorGC);
    }
    if (penPtr->traceGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, penPtr->traceGC);
    }
    if (penPtr->symbol.disabledOutlineGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.disabledOutlineGC);
    }
    if (penPtr->symbol.disabledFillGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->symbol.disabledFillGC);
    }
    if (penPtr->disabledErrorGC != NULL) {
        Tk_FreeGC(graphPtr->display, penPtr->disabledErrorGC);
    }
    if (penPtr->disabledTraceGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, penPtr->disabledTraceGC);
    }
}

static int
ConfigurePenProc(Graph *graphPtr, Pen *basePtr)
{
    return ConfigurePen(graphPtr, (LinePen *)basePtr);
}

static void
DestroyPenProc(Graph *graphPtr, Pen *basePtr)
{
    DestroyPen(graphPtr, (LinePen *)basePtr);
}

static void
InitPen(LinePen *penPtr)
{
    Blt_Ts_InitStyle(penPtr->valueStyle);
    penPtr->errorLineWidth = 1;
    penPtr->errorFlags = XERROR | YERROR;
    penPtr->configProc = ConfigurePenProc;
    penPtr->configSpecs = penSpecs;
    penPtr->destroyProc = DestroyPenProc;
    penPtr->flags = NORMAL_PEN;
    penPtr->symbol.outlineWidth = penPtr->traceWidth = 1;
    penPtr->symbol.type = SYMBOL_CIRCLE;
    penPtr->valueFlags = SHOW_NONE;
}

Pen *
Blt_Graph_CreateLinePen2(Graph *graphPtr, unsigned int id, Blt_HashEntry *hPtr)
{
    LinePen *penPtr;

    penPtr = Blt_AssertCalloc(1, sizeof(LinePen));
    penPtr->obj.name = Blt_GetHashKey(&graphPtr->penTable, hPtr);
    penPtr->obj.classId = id;
    penPtr->obj.graphPtr = graphPtr;
    penPtr->hashPtr = hPtr;
    InitPen(penPtr);
    if (strcmp(penPtr->obj.name, "activeLine") == 0) {
        penPtr->flags = ACTIVE_PEN;
    }
    Blt_SetHashValue(hPtr, penPtr);
    return (Pen *)penPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 *      In this section, the routines deal with building and filling the
 *      element's data structures with transformed screen coordinates.
 *      They are triggered from TranformLine which is called whenever the
 *      data or coordinates axes have changed and new screen coordinates
 *      need to be calculated.
 *
 *---------------------------------------------------------------------------
 */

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
ScaleSymbol(LineElement *elemPtr, int normalSize)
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
RemoveHead(LineElement *elemPtr, Trace *tracePtr)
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

/*
 *---------------------------------------------------------------------------
 *
 * FreeTrace --
 *
 *      Frees the memory assoicated with a trace.
 *      Note: The points and segments of the trace are freed enmass when
 *             destroying the memory poll assoicated with the element.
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
FreeTrace(Blt_Chain traces, Trace *tracePtr)
{
    if (tracePtr->link != NULL) {
        Blt_Chain_DeleteLink(traces, tracePtr->link);
    }
    if (tracePtr->fillPts != NULL) {
        Blt_Free(tracePtr->fillPts);
    }
    Blt_Free(tracePtr);
}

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
FixTraces(Blt_Chain traces)
{
    Blt_ChainLink link, next;

    for (link = Blt_Chain_FirstLink(traces); link != NULL; link = next) {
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
            /* Empty trace, remove it. */
            FreeTrace(traces, tracePtr);
        } else {
            /* Reset the number of points and the tail pointer. */
            tracePtr->numPoints = count;
            tracePtr->flags &= ~RECOUNT;
            tracePtr->tail = q;
        }
    }
}

#ifdef notdef
static void
DumpFlags(unsigned int flags)
{
    if (flags & VISIBLE) {
        fprintf(stderr, "visible ");
    }
    if (flags & KNOT) {
        fprintf(stderr, "knot ");
    }
    if (flags & SYMBOL) {
        fprintf(stderr, "symbol ");
    }
    if (flags & ACTIVE_POINT) {
        fprintf(stderr, "active ");
    }
    if (flags & XHIGH) {
        fprintf(stderr, "xhigh ");
    }
    if (flags & XLOW) {
        fprintf(stderr, "xlow ");
    }
    if (flags & XLOW) {
        fprintf(stderr, "xlow ");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DumpPoints --
 *
 *      Creates a new trace and prepends to the list of traces for this
 *      element.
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
DumpPoints(Trace *tracePtr)
{
    TracePoint *p;
    int i;

    fprintf(stderr, " element \"%s\", trace %lx: # of points = %d\n",
            tracePtr->elemPtr->obj.name, (unsigned long)tracePtr, 
            tracePtr->numPoints);
    for (i = 0, p = tracePtr->head; p != NULL; p = p->next, i++) {
        fprintf(stderr, "   point %d: x=%g y=%g index=%d flags=",
                i, p->x, p->y, p->index);
        DumpFlags(p->flags);
        fprintf(stderr, "\n");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DumpTraces --
 *
 *      Creates a new trace and prepends to the list of traces for this
 *      element.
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
DumpTraces(LineElement *elemPtr)
{
    fprintf(stderr, "element \"%s\": # of points = %ld, # of traces = %ld\n", 
            elemPtr->obj.name, (long)NUMBEROFPOINTS(elemPtr), 
            (long int)Blt_Chain_GetLength(elemPtr->traces));
}

/*
 *---------------------------------------------------------------------------
 *
 * DumpSegments --
 *
 *      Creates a new trace and prepends to the list of traces for this
 *      element.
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
DumpSegments(Trace *tracePtr)
{
    TraceSegment *s;
    int i;

    fprintf(stderr, " element \"%s\", tracePtr %lx: # of segments = %d\n",
            tracePtr->elemPtr->obj.name, (unsigned long)tracePtr, 
            tracePtr->numSegments);
    for (i = 0, s = tracePtr->segments; s != NULL; s = s->next, i++) {
        fprintf(stderr, "   segment %d: x1=%g y1=%g, x2=%g y2=%g index=%d flags=%x\n",
                i, s->x1, s->y1, s->x2, s->y2, s->index, s->flags);
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * NewTrace --
 *
 *      Creates a new trace and prepends to the list of traces for this
 *      element.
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
NewTrace(LineElement *elemPtr)
{
    Trace *tracePtr;

    tracePtr = Blt_AssertCalloc(1, sizeof(Trace));
    if (elemPtr->traces == NULL) {
        elemPtr->traces = Blt_Chain_Create();
    }
    tracePtr->link = Blt_Chain_Prepend(elemPtr->traces, tracePtr);
    tracePtr->elemPtr = elemPtr;
    tracePtr->penPtr = NORMALPEN(elemPtr);
    return tracePtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * NewPoint --
 *
 *      Creates a new point 
 *
 * Results:
 *      Returns a pointer to the new trace point.
 *
 *---------------------------------------------------------------------------
 */
INLINE static TracePoint *
NewPoint(LineElement *elemPtr, double x, double y, int index)
{
    TracePoint *p;
    Region2d exts;

    p = Blt_Pool_AllocItem(elemPtr->pointPool, sizeof(TracePoint));
    p->next = NULL;
    p->flags = 0;
    p->x = x;
    p->y = y;
    Blt_Graph_Extents(elemPtr, &exts);
    if (PointInRegion(&exts, p->x, p->y)) {
        p->flags |= VISIBLE;
    }
    p->index = index;
    return p;
}

/*
 *---------------------------------------------------------------------------
 *
 * NewSegment --
 *
 *      Creates a new segment of the trace's errorbars.
 *
 * Results:
 *      Returns a pointer to the new trace.
 *
 *---------------------------------------------------------------------------
 */
INLINE static TraceSegment *
NewSegment(LineElement *elemPtr, float x1, float y1, float x2, float y2, 
           int index, unsigned int flags)
{
    TraceSegment *s;

    s = Blt_Pool_AllocItem(elemPtr->segmentPool, sizeof(TraceSegment));
    s->x1 = x1;
    s->y1 = y1;
    s->x2 = x2;
    s->y2 = y2;
    s->index = index;
    s->flags = flags | VISIBLE;
    s->next = NULL;
    return s;
}

/*
 *---------------------------------------------------------------------------
 *
 * AddSegment --
 *
 *      Appends a line segment point to the given trace.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The trace's segment counter is incremented.
 *
 *---------------------------------------------------------------------------
 */
INLINE static void
AddSegment(Trace *tracePtr, TraceSegment *s)
{
    
    if (tracePtr->segments == NULL) {
        tracePtr->segments = s;
    } else {
        s->next = tracePtr->segments;
        tracePtr->segments = s;
    }
    tracePtr->numSegments++;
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
 *      The trace's point counter is incremented.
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
        tracePtr->tail = p;
    }
    tracePtr->numPoints++;
}

static void
ResetElement(LineElement *elemPtr) 
{
    if (elemPtr->pointPool != NULL) {
        Blt_Pool_Destroy(elemPtr->pointPool);
    }
    elemPtr->pointPool = Blt_Pool_Create(BLT_FIXED_SIZE_ITEMS);

    if (elemPtr->segmentPool != NULL) {
        Blt_Pool_Destroy(elemPtr->segmentPool);
    }
    elemPtr->segmentPool = Blt_Pool_Create(BLT_FIXED_SIZE_ITEMS);

    if (elemPtr->traces != NULL) {
        Blt_ChainLink link, next;

        for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
             link = next) {
            Trace *tracePtr;
            
            next = Blt_Chain_NextLink(link);
            tracePtr = Blt_Chain_GetValue(link);
            FreeTrace(elemPtr->traces, tracePtr);
        }
        Blt_Chain_Destroy(elemPtr->traces);
        elemPtr->traces = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * GetScreenPoints --
 *
 *      Generates a list of transformed screen coordinates from the data
 *      points.  Coordinates with Inf, -Inf, or NaN values are considered
 *      holes in the data and will create new traces.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is allocated for the list of coordinates.
 *
 *---------------------------------------------------------------------------
 */
static void
GetScreenPoints(LineElement *elemPtr)
{
    Graph *graphPtr = elemPtr->obj.graphPtr;
    Trace *tracePtr;
    TracePoint *q;
    int i, n;
    double *x, *y;

    tracePtr = NULL;
    q = NULL;
    n = NUMBEROFPOINTS(elemPtr);
    x = elemPtr->x.values;
    y = elemPtr->y.values;
    for (i = 0; i < n; i++) {
        int broken;
        int j;
        TracePoint *p;
        Point2d r;

        j = i;
        while (j < n) {
            /* Treat -inf, inf, NaN values as holes in the data. Also
             * ignore non-positive values when the axis is log scale. */
            if ((!FINITE(x[j]))||(!FINITE(y[j]))) {
                j++;
            } else if ((IsLogScale(elemPtr->axes.y)) & (y[j] <= 0.0)) {
                j++;                    
            } else if ((IsLogScale(elemPtr->axes.x)) & (x[j] <= 0.0)) {
                j++;
            } else {
                break;
            }
        }
        if (j == n) {
            break;
        }
        r = Blt_Graph_Map2D(graphPtr, x[j], y[j], &elemPtr->axes);
        p = NewPoint(elemPtr, r.x, r.y, j);
        p->flags |= KNOT;
        broken = TRUE;
        if ((i == j) && (q != NULL)) {
            broken = BROKEN_TRACE(elemPtr->penDir, p->x, q->x);
        } else {
            i = j;
        }
        if (broken) {
            if ((tracePtr == NULL) || (tracePtr->numPoints > 0)) {
                tracePtr = NewTrace(elemPtr);
            }
        }
        AppendPoint(tracePtr, p);
        q = p;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * GenerateSteps --
 *
 *      Add points to the list of coordinates for step-and-hold type
 *      smoothing.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Points are added to the list of screen coordinates.
 *
 *---------------------------------------------------------------------------
 */
static void
GenerateSteps(Trace *tracePtr)
{
    Graph *graphPtr = tracePtr->elemPtr->obj.graphPtr;
    TracePoint *q, *p;

    for (p = tracePtr->head, q = p->next; q != NULL; q = q->next) {
        TracePoint *t;
        
        /* 
         *         q
         *         |
         *  p ---- t
         */
        if (graphPtr->flags & INVERTED) {
            t = NewPoint(tracePtr->elemPtr, p->x, q->y, p->index);
        } else {
            t = NewPoint(tracePtr->elemPtr, q->x, p->y, p->index);
        }
        /* Insert the new point between the two knots. */
        t->next = q;
        p->next = t;
        tracePtr->numPoints++;
        p = q;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * GenerateSpline --
 *
 *      Computes a cubic or quadratic spline and adds extra points to the 
 *      list of coordinates for smoothing.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Points are added to the list of screen coordinates.
 *
 *---------------------------------------------------------------------------
 */
static void
GenerateSpline(Trace *tracePtr)
{
    Blt_Spline spline;
    Graph *graphPtr = tracePtr->elemPtr->obj.graphPtr;
    LineElement *elemPtr = tracePtr->elemPtr;
    Point2d *points;
    TracePoint *p, *q;
    int i;

    /* FIXME: 1) handle inverted graph. 2) automatically flip to parametric
     * spline if non-monotonic. */
    for (p = tracePtr->head, q = p->next; q != NULL; q = q->next) {
        if (q->x <= p->x) {
            return;                     /* Points are not monotonically
                                         * increasing */
        }
        p = q;
    }
    p = tracePtr->head;
    q = tracePtr->tail;
    if (((p->x > (double)graphPtr->x2)) || 
        ((q->x < (double)graphPtr->x1))) {
        return;                         /* All points are clipped. This
                                         * only works if x is monotonically
                                         * increasing. */
    }

    /*
     * The spline is computed in screen coordinates instead of data points
     * so that we can select the abscissas of the interpolated points from
     * each pixel horizontally across the plotting area.
     */
    if (graphPtr->x2 <= graphPtr->x1) {
        return;
    }
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));

    /* Populate the interpolated point array with the original
     * x-coordinates and extra interpolated x-coordinates for each
     * horizontal pixel that the line segment contains. Do this only for
     * pixels that are on screen */
    for (i = 0, p = tracePtr->head; p != NULL; p = p->next, i++) {
        /* Add the original x-coordinate */
        points[i].x = p->x;
        points[i].y = p->y;
    }
    spline = Blt_CreateSpline(points, tracePtr->numPoints, elemPtr->smooth);
    if (spline == NULL) {
        return;                         /* Can't interpolate. */
    }
    for (i = 0, p = tracePtr->head, q = p->next; q != NULL; q = q->next, i++) {
        /* Is any part of the interval (line segment) in the plotting
         * area?  */
        if ((p->flags | q->flags) & VISIBLE) {
            TracePoint *lastp;
            double x, last;
            
            /*  Interpolate segments that lie on the screen. */
            x = p->x + 1.0;
            /*
             * Since the line segment may be partially clipped on the left
             * or right side, the points to interpolate are always interior
             * to the plotting area.
             *
             *           left                       right
             *      x1----|---------------------------|---x2
             *
             * Pick the max of the starting X-coordinate and the left edge
             * and the min of the last X-coordinate and the right edge.
             */
            x = MAX(x, (double)graphPtr->x1);
            last = MIN(q->x, (double)graphPtr->x2);

            /* Add the extra x-coordinates to the interval. */
            lastp = p;
            while (x < last) {
                Point2d p1;
                TracePoint *t;

                p1 = Blt_EvaluateSpline(spline, i, x);
                t = NewPoint(elemPtr, p1.x, p1.y, p->index);
                /* Insert the new point in to line segment. */
                t->next = lastp->next; 
                lastp->next = t;
                lastp = t;
                tracePtr->numPoints++;
                x++;
            }
            assert(lastp->next == q);
        }
        p = q;
    }
#ifdef notdef
    DumpPoints(tracePtr);
#endif
    Blt_Free(points);
    Blt_FreeSpline(spline);
}

/*
 *---------------------------------------------------------------------------
 *
 * GenerateParametricSplineOld --
 *
 *      Computes a spline based upon the data points, returning a new
 *      (larger) coordinate array or points.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The temporary arrays for screen coordinates and data map are
 *      updated based upon spline.
 *
 * FIXME: Can't interpolate knots along the Y-axis.  Need to break up point
 *         array into interchangable X and Y vectors earlier. Pass extents
 *         (left/right or top/bottom) as parameters.
 *
 *---------------------------------------------------------------------------
 */
static void
GenerateParametricSplineOld(Trace *tracePtr)
{
    LineElement *elemPtr = tracePtr->elemPtr;
    Region2d exts;
    Point2d *xpoints, *ypoints;
    double *distance;
    int i, count;
    double total;
    TracePoint *p, *q;
    Blt_Spline xspline, yspline;
    int smooth;

    Blt_Graph_Extents(elemPtr, &exts);
    xspline = yspline = NULL;

    /* 
     * Populate the x2 array with both the original X-coordinates and extra
     * X-coordinates for each horizontal pixel that the line segment
     * contains.
     */
    xpoints = Blt_Malloc(tracePtr->numPoints * sizeof(Point2d));
    ypoints = Blt_Malloc(tracePtr->numPoints * sizeof(Point2d));
    distance = Blt_Malloc(tracePtr->numPoints * sizeof(double));
    if ((xpoints == NULL) || (ypoints == NULL)) {
        goto error;
    }
    p = tracePtr->head;
    ypoints[0].x = xpoints[0].x = 0;
    xpoints[0].y = p->x;
    ypoints[0].y = p->y;
    distance[0] = 0;
    count = 1;
    total = 0.0;
    for (q = p->next; q != NULL; q = q->next) {
        double d;

        /* Distance of original point to p. */
        d = hypot(q->x - p->x, q->y - p->y);
        total += d;
        xpoints[count].x = ypoints[count].x = total;
        xpoints[count].y = q->x;
        ypoints[count].y = q->y;
        distance[count] = total;
        count++;
        p = q;
    }
    smooth = elemPtr->smooth & ~SMOOTH_PARAMETRIC;
    xspline = Blt_CreateSpline(xpoints, tracePtr->numPoints, smooth);
    yspline = Blt_CreateSpline(ypoints, tracePtr->numPoints, smooth);
    if ((xspline == NULL) || (yspline == NULL)) {
        goto error;
    }
        
    for (i = 0, p = tracePtr->head, q = p->next; q != NULL; q = q->next, i++) {
        Point2d p1, p2;
        double dp, dq;
        TracePoint *lastp;

        if (((p->flags | q->flags) & VISIBLE) == 0) {
            continue;                   /* Line segment isn't visible. */
        }

        p1.x = p->x, p1.y = p->y;
        p2.x = q->x, p2.y = q->y;
        Blt_LineRectClip(&exts, &p1, &p2);
        
        /* Distance of original point to p. */
        dp = hypot(p1.x - p->x, p1.y - p->y);
        /* Distance of original point to q. */
        dq = hypot(p2.x - p->x, p2.y - p->y);

        dp += 2;
        dq -= 2;
        lastp = p;
        while(dp <= dq) {
            Point2d px, py;
            double d;
            TracePoint *t;

            d = dp + distance[i];
            /* Point is indicated by its interval and parameter t. */
            px = Blt_EvaluateSpline(xspline, i, d);
            py = Blt_EvaluateSpline(yspline, i, d);
            t = NewPoint(elemPtr, px.y, py.y, p->index);
            /* Insert the new point in to line segment. */
            t->next = lastp->next; 
            lastp->next = t;
            lastp = t;
            tracePtr->numPoints++;
            dp += 2;
        }
        p = q;
    }
 error:
    if (xpoints != NULL) {
        Blt_Free(xpoints);
    }
    if (xspline != NULL) {
        Blt_FreeSpline(xspline);
    }
    if (ypoints != NULL) {
        Blt_Free(ypoints);
    }
    if (yspline != NULL) {
        Blt_FreeSpline(yspline);
    }
    if (distance != NULL) {
        Blt_Free(distance);
    }
}

#ifdef notdef
/*
 *---------------------------------------------------------------------------
 *
 * GenerateParametricSpline --
 *
 *      Computes a spline based upon the data points, returning a new
 *      (larger) coordinate array or points.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The temporary arrays for screen coordinates and data map are updated
 *      based upon spline.
 *
 * FIXME:  Can't interpolate knots along the Y-axis.   Need to break
 *         up point array into interchangable X and Y vectors earlier. 
 *         Pass extents (left/right or top/bottom) as parameters.
 *
 *---------------------------------------------------------------------------
 */
static void
GenerateParametricCubicSpline(Trace *tracePtr)
{
    LineElement *elemPtr = tracePtr->elemPtr;
    Region2d exts;
    Point2d *points, *iPts;
    int isize, niPts;
    int result;
    int i, count;
    TracePoint *p, *q;

    Blt_Graph_Extents(elemPtr, &exts);

    /* 
     * Populate the x2 array with both the original X-coordinates and extra
     * X-coordinates for each horizontal pixel that the line segment
     * contains.
     */
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    p = tracePtr->head;
    points[0].x = p->x;
    points[0].y = p->y;
    count = 1;
    for (i = 1, q = p->next; q != NULL; q = q->next, i++) {
        Point2d p1, p2;

        points[i].x = q->x;
        points[i].y = q->y;

        p1.x = p->x, p1.y = p->y;
        p2.x = q->x, p2.y = q->y;
        count++;
        if (Blt_LineRectClip(&exts, &p1, &p2)) {
            count += (int)(hypot(p2.x - p1.x, p2.y - p1.y) * 0.5);
        }
        p = q;
    }
    isize = count;
    iPts = Blt_AssertMalloc(isize * 2 * sizeof(Point2d));

    count = 0;
    for (i = 0, p = tracePtr->head, q = p->next; q != NULL; q = q->next, i++) {
        Point2d p1, p2;

        if (((p->flags | q->flags) & VISIBLE) == 0) {
            p = q;
            continue;
        }
        p1.x = p->x, p1.y = p->y;
        p2.x = q->x, p2.y = q->y;

        /* Add the original x-coordinate */
        iPts[count].x = (double)i;
        iPts[count].y = 0.0;
        count++;

        if (Blt_LineRectClip(&exts, &p1, &p2)) {
            double dp, dq;

            /* Distance of original point to p. */
            dp = hypot(p1.x - p->x, p1.y - p->y);
            /* Distance of original point to q. */
            dq = hypot(p2.x - p->x, p2.y - p->y);
            dp += 2.0;
            while(dp <= dq) {
                /* Point is indicated by its interval and parameter t. */
                iPts[count].x = (double)i;
                iPts[count].y =  dp / dq;
                count++;
                dp += 2.0;
            }
            p = q;
        }
    }
    iPts[count].x = (double)i;
    iPts[count].y = 0.0;
    count++;
    niPts = count;
    result = FALSE;
    result = Blt_ComputeNaturalParametricSpline(points, tracePtr->numPoints, 
        &exts, FALSE, iPts, niPts);
    if (!result) {
        /* The spline interpolation failed.  We will fall back to the
         * current coordinates and do no smoothing (standard line
         * segments).  */
        elemPtr->smooth = SMOOTH_NONE;
        Blt_Free(iPts);
        return;
    } 
    for (i = 0; i < tracePtr->numPoints; i++) {
        fprintf(stderr, "original[%d] = %g,%g\n", i, points[i].x, points[i].y);
    }
    for (i = 0; i < niPts; i++) {
        fprintf(stderr, "interpolated[%d] = %g,%g\n", i, iPts[i].x, iPts[i].y);
    }
    /* Now insert points into trace. */
    for (i = 0, p = tracePtr->head, q = p->next; q != NULL; q = q->next) {
        if ((i < niPts) && (p->x == iPts[i].x) && (p->y == iPts[i].y)) {
            TracePoint *lastp;

            fprintf(stderr, "found knot %g,%g in array[%d]\n", p->x, p->y, i);
            /* Found a knot. Add points until the next knot. */
            i++;
            lastp = p;
            while ((i < niPts) && (q->x != iPts[i].x) && 
                   (q->y != iPts[i].y)) {
                TracePoint *t;
                
            fprintf(stderr, "comparing endpoint %g,%g in array[%d of %d]=%g,%g\n", 
                    q->x, q->y, i, niPts, iPts[i].x, iPts[i].y);
            i++;

                t = NewPoint(elemPtr, iPts[i].x, iPts[i].y, p->index);
                t->next = lastp->next;
                lastp->next = t;
                lastp = t;
                tracePtr->numPoints++;
                i++;
            } 
        } else {
            fprintf(stderr, "comparing point %g,%g in array[%d of %d]=%g,%g\n", 
                    p->x, p->y, i, niPts, iPts[i].x, iPts[i].y);
            i++;
        }
        p = q;
    }
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * GenerateCatromSpline --
 *
 *      Computes a catrom parametric spline.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Points are added to the list of screen coordinates.
 *
 *---------------------------------------------------------------------------
 */
static void
GenerateCatromSpline(Trace *tracePtr)
{
    Blt_Spline spline;
    Graph *graphPtr = tracePtr->elemPtr->obj.graphPtr;
    LineElement *elemPtr = tracePtr->elemPtr;
    Point2d *points;
    TracePoint *p, *q;
    Region2d exts;
    int i;

    /*
     * The spline is computed in screen coordinates instead of data points
     * so that we can select the abscissas of the interpolated points from
     * each pixel horizontally across the plotting area.
     */
    if (graphPtr->x2 <= graphPtr->x1) {
        return;                         /* No space in plotting area. */
    }
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));

    /* Populate the interpolated point array with the original
     * x-coordinates and extra interpolated x-coordinates for each
     * horizontal pixel that the line segment contains. Do this only for
     * pixels that are on screen */
    p = tracePtr->head;
    points[0].x = p->x;
    points[0].y = p->y;
    for (i = 1, p = p->next; p != NULL; p = p->next, i++) {
        /* Add the original x-coordinate */
        points[i].x = p->x;
        points[i].y = p->y;
    }
    spline = Blt_CreateCatromSpline(points, tracePtr->numPoints);
    if (spline == NULL) {
        return;                         /* Can't interpolate. */
    }
    Blt_Graph_Extents(elemPtr, &exts);
    for (i = 0, p = tracePtr->head, q = p->next; q != NULL; q = q->next, i++) {
        Point2d p1, p2;
        double d, dp, dq;
        TracePoint *lastp;

        if (((p->flags | q->flags) & VISIBLE) == 0) {
            p = q;
            continue;                   /* Line segment isn't visible. */
        }

        /* Distance of the line entire segment. */
        d  = hypot(q->x - p->x, q->y - p->y);

        p1.x = p->x, p1.y = p->y;
        p2.x = q->x, p2.y = q->y;
        Blt_LineRectClip(&exts, &p1, &p2);
        
        /* Distance from last knot to p (start of generated points). */
        dp = hypot(p1.x - p->x, p1.y - p->y);
        /* Distance from last knot to q (end of generated points). */
        dq = hypot(p2.x - p->x, p2.y - p->y);

        dp += 2;
        dq -= 2;
        lastp = p;
        while (dp <= dq) {
            Point2d p1;
            TracePoint *t;

            /* Point is indicated by its interval and parameter u which is
             * the distance [0..1] of the point on the line segment. */
            p1 = Blt_EvaluateCatromSpline(spline, i, dp / d);
            t = NewPoint(elemPtr, p1.x, p1.y, p->index);
            /* Insert the new point in to line segment. */
            t->next = lastp->next; 
            lastp->next = t;
            lastp = t;
            tracePtr->numPoints++;
            dp += 2;
            assert(t->next == q);
        }
        p = q;
    }
    Blt_Free(points);
    Blt_FreeCatromSpline(spline);
}

/*
 *---------------------------------------------------------------------------
 *
 * SmoothElement --
 *
 *      Computes a cubic or quadratic spline and adds extra points to the
 *      list of coordinates for smoothing.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Points are added to the list of screen coordinates.
 *
 *---------------------------------------------------------------------------
 */
static void
SmoothElement(LineElement *elemPtr)
{
    Blt_ChainLink link;

    FixTraces(elemPtr->traces);
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        if (tracePtr->numPoints < 2) {
            continue;
        }
        switch (elemPtr->smooth) {
        case SMOOTH_STEP:
            GenerateSteps(tracePtr);
            break;

        case SMOOTH_QUADRATIC:
        case SMOOTH_NATURAL:
            if (tracePtr->numPoints > 2) {
                GenerateSpline(tracePtr);
            }
            break;

        case SMOOTH_QUADRATIC | SMOOTH_PARAMETRIC:
        case SMOOTH_NATURAL | SMOOTH_PARAMETRIC:
            if (tracePtr->numPoints > 2) {
                GenerateParametricSplineOld(tracePtr);
            }
            break;

        case SMOOTH_CATROM:
            if (tracePtr->numPoints > 2) {
                GenerateCatromSpline(tracePtr);
            }
            break;

        default:
            break;
        }
    }
}


static double
DistanceToLineProc(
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

static double
DistanceToXProc(
    int x, int y,                       /* Test X-Y coordinate. */
    Point2d *p, 
    Point2d *q,                         /* End points of the line
                                           segment. */
    Point2d *t)                         /* (out) Point on line segment. */
{
    double dx, dy;
    double d;

    if (p->x > q->x) {
        if ((x > p->x) || (x < q->x)) {
            return DBL_MAX;             /* X-coordinate outside line
                                           segment. */
        }
    } else {
        if ((x > q->x) || (x < p->x)) {
            return DBL_MAX;             /* X-coordinate outside line
                                           segment. */
        }
    }
    dx = p->x - q->x;
    dy = p->y - q->y;
    t->x = (double)x;
    if (FABS(dx) < DBL_EPSILON) {
        double d1, d2;
        /* 
         * Same X-coordinate indicates a vertical line.  Pick the closest
         * end point.
         */
        d1 = p->y - y;
        d2 = q->y - y;
        if (FABS(d1) < FABS(d2)) {
            t->y = p->y, d = d1;
        } else {
            t->y = q->y, d = d2;
        }
    } else if (FABS(dy) < DBL_EPSILON) {
        /* Horizontal line. */
        t->y = p->y, d = p->y - y;
    } else {
        double m, b;
                
        m = dy / dx;
        b = p->y - (m * p->x);
        t->y = (x * m) + b;
        d = y - t->y;
    }
   return FABS(d);
}

static double
DistanceToYProc(
    int x, int y,                       /* Test X-Y coordinate. */
    Point2d *p, Point2d *q,             /* End points of the line segment. */
    Point2d *t)                         /* (out) Point on line segment. */
{
    double dx, dy;
    double d;

    if (p->y > q->y) {
        if ((y > p->y) || (y < q->y)) {
            return DBL_MAX;
        }
    } else {
        if ((y > q->y) || (y < p->y)) {
            return DBL_MAX;
        }
    }
    dx = p->x - q->x;
    dy = p->y - q->y;
    t->y = y;
    if (FABS(dy) < DBL_EPSILON) {
        double d1, d2;

        /* Save Y-coordinate indicates an horizontal line. Pick the closest
         * end point. */
        d1 = p->x - x;
        d2 = q->x - x;
        if (FABS(d1) < FABS(d2)) {
            t->x = p->x, d = d1;
        } else {
            t->x = q->x, d = d2;
        }
    } else if (FABS(dx) < DBL_EPSILON) {
        /* Vertical line. */
        t->x = p->x, d = p->x - x;
    } else {
        double m, b;
        
        m = dy / dx;
        b = p->y - (m * p->x);
        t->x = (y - b) / m;
        d = x - t->x;
    }
    return FABS(d);
}

/*
 *---------------------------------------------------------------------------
 *
 * NearestPoint --
 *
 *      Find the element whose data point is closest to the given screen
 *      coordinate.
 *
 * Results:
 *      If a new minimum distance is found, the information regarding
 *      it is returned via nearestPtr.
 *
 *---------------------------------------------------------------------------
 */
static void
NearestPoint(
    LineElement *elemPtr,               /* Line element to be searched. */
    NearestElement *nearestPtr)         /* Assorted information related to
                                         * searching for the nearest
                                         * point */
{
    Blt_ChainLink link;

    /*
     * Instead of testing each data point in graph coordinates, look at the
     * points of each trace (mapped screen coordinates). The advantages are
     *   1) only examine points that are visible (unclipped), and
     *   2) the computed distance is already in screen coordinates.
     */
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;

        tracePtr = Blt_Chain_GetValue(link);
        for (p = tracePtr->head; p != NULL; p = p->next) {
            double dx, dy;
            double d;

            if ((p->flags & KNOT) == 0) {
                continue;
            }
            if (!PLAYING(tracePtr, p->index)) {
                continue;
            }
            dx = (double)(p->x - nearestPtr->x);
            dy = (double)(p->y - nearestPtr->y);
            if (nearestPtr->along == NEAREST_SEARCH_XY) {
                d = hypot(dx, dy);
            } else if (nearestPtr->along == NEAREST_SEARCH_X) {
                d = dx;
            } else if (nearestPtr->along == NEAREST_SEARCH_Y) {
                d = dy;
            } else {
                /* This can't happen */
                continue;
            }
            if (d < nearestPtr->distance) {
                nearestPtr->index = p->index;
                nearestPtr->item = elemPtr;
                nearestPtr->point.x = elemPtr->x.values[nearestPtr->index];
                nearestPtr->point.y = elemPtr->y.values[nearestPtr->index];
                nearestPtr->distance = d;
            }
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NearestSegment --
 *
 *      Find the line segment closest to the given window coordinate in the
 *      element.
 *
 * Results:
 *      If a new minimum distance is found, the information regarding it is
 *      returned via searchPtr.
 *
 *---------------------------------------------------------------------------
 */
static void
NearestSegment(
    Graph *graphPtr,                    /* Graph widget record */
    LineElement *elemPtr,
    NearestElement *nearestPtr,         /* Info about closest point in
                                         * element */
    DistanceProc *distProc)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p, *q;

        tracePtr = Blt_Chain_GetValue(link);
        for (p = tracePtr->head, q = p->next; q != NULL; q = q->next) {
            Point2d p1, p2, b;
            double d;

            if (!PLAYING(tracePtr, p->index)) {
                continue;
            }
            p1.x = p->x, p1.y = p->y;
            p2.x = q->x, p2.y = q->y;
            d = (*distProc)(nearestPtr->x, nearestPtr->y, &p1, &p2, &b);
            if (d < nearestPtr->distance) {
                nearestPtr->index = p->index;
                nearestPtr->distance = d;
                nearestPtr->item = elemPtr;
                nearestPtr->point = Blt_Graph_InvMap2D(graphPtr, b.x, b.y, 
                        &elemPtr->axes);
            }
            p = q;
        }
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * NearestProc --
 *
 *      Find the closest point or line segment (if interpolated) to the
 *      given window coordinate in the line element.
 *
 * Results:
 *      Returns the distance of the closest point among other information.
 *
 *---------------------------------------------------------------------------
 */
static void
NearestProc(Graph *graphPtr, Element *basePtr, NearestElement *nearestPtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    int mode;

    mode = nearestPtr->mode;
    if (mode == NEAREST_SEARCH_AUTO) {
        LinePen *penPtr;

        penPtr = NORMALPEN(elemPtr);
        mode = NEAREST_SEARCH_POINTS;
        if ((NUMBEROFPOINTS(elemPtr) > 1) && (penPtr->traceWidth > 0)) {
            mode = NEAREST_SEARCH_TRACES;
        }
    }
    if (mode == NEAREST_SEARCH_POINTS) {
        NearestPoint(elemPtr, nearestPtr);
    } else {
        DistanceProc *distProc;
        int found;

        if (nearestPtr->along == NEAREST_SEARCH_X) {
            distProc = DistanceToXProc;
        } else if (nearestPtr->along == NEAREST_SEARCH_Y) {
            distProc = DistanceToYProc;
        } else {
            distProc = DistanceToLineProc;
        }
        NearestSegment(graphPtr, elemPtr, nearestPtr, distProc);
        found = (nearestPtr->distance <= nearestPtr->maxDistance);
        if ((!found) && (nearestPtr->along != NEAREST_SEARCH_XY)) {
            NearestPoint(elemPtr, nearestPtr);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * FindProc --
 *
 *      Find all the points within the designate circle on the screen.
 *
 * Results:
 *      Returns a list of the indices of the points that are within the
 *      search radius.
 *
 *---------------------------------------------------------------------------
 */
static Blt_Chain 
FindProc(Graph *graphPtr, Element *basePtr, int x, int y, int r)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;
    Blt_Chain chain;

    /*
     * Instead of testing each data point in graph coordinates, look at the
     * points of each trace (mapped screen coordinates). The advantages are
     *   1) only examine points that are visible (unclipped), and
     *   2) the computed distance is already in screen coordinates.
     */
    chain = Blt_Chain_Create();
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;

        tracePtr = Blt_Chain_GetValue(link);
        for (p = tracePtr->head; p != NULL; p = p->next) {
            double dx, dy;
            double d;

            if ((p->flags & KNOT) == 0) {
                continue;
            }
            if (!PLAYING(tracePtr, p->index)) {
                continue;
            }
            dx = (double)(x - p->x);
            dy = (double)(y - p->y);
            d = hypot(dx, dy);
            if (d < r) {
                Blt_Chain_Append(chain, (ClientData)((size_t)p->index));
            }
        }
    }
    return chain;
}

/*
 *---------------------------------------------------------------------------
 *
 * ExtentsProc --
 *
 *      Retrieves the range of the line element
 *
 * Results:
 *      Returns the number of data points in the element.
 *
 *---------------------------------------------------------------------------
 */
static void
ExtentsProc(Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    double xMin, xMax, yMin, yMax;
    double xPosMin, yPosMin;
    Region2d exts;
    int i;
    int np;

    exts.top = exts.left = DBL_MAX;
    exts.bottom = exts.right = -DBL_MAX;
    np = NUMBEROFPOINTS(elemPtr);
    if (np < 1) {
        return;
    } 
    xMin = yMin = xPosMin = yPosMin = DBL_MAX;
    xMax = yMax = -DBL_MAX;
    for (i = 0; i < np; i++) {
        double x, y;

        x = elemPtr->x.values[i];
        y = elemPtr->y.values[i];
        if ((!FINITE(x)) || (!FINITE(y))) {
            continue;                   /* Ignore holes in the data. */
        }
        if (x < xMin) {
            xMin = x;
        } 
        if (x > xMax) {
            xMax = x;
        }
        if ((x > 0.0) && (xPosMin > x)) {
            xPosMin = x;
        }
        if (y < yMin) {
            yMin = y;
        } 
        if (y > yMax) {
            yMax = y;
        }
        if ((y > 0.0) && (yPosMin > y)) {
            yPosMin = y;
        }
    }
    exts.right = xMax;
    if ((xMin <= 0.0) && (IsLogScale(elemPtr->axes.x))) {
        exts.left = xPosMin;
    } else {
        exts.left = xMin;
    }
    exts.bottom = yMax;
    if ((yMin <= 0.0) && (IsLogScale(elemPtr->axes.y))) {
        exts.top = yPosMin;
    } else {
        exts.top = yMin;
    }
#ifdef notdef
    /* Correct the data limits for error bars */
    if (elemPtr->xError.numValues > 0) {
        int i;
        
        np = MIN(elemPtr->xError.numValues, np);
        for (i = 0; i < np; i++) {
            double x;

            x = elemPtr->x.values[i] + elemPtr->xError.values[i];
            if (x > exts.right) {
                exts.right = x;
            }
            x = elemPtr->x.values[i] - elemPtr->xError.values[i];
            if (IsLogScale(elemPtr->axes.x)) {
                if (x < 0.0) {
                    x = -x;             /* Mirror negative values, instead of
                                         * ignoring them. */
                }
                if ((x > DBL_MIN) && (x < exts.left)) {
                    exts.left = x;
                }
            } else if (x < exts.left) {
                exts.left = x;
            }
        }                    
    } else {
        if ((elemPtr->xHigh.numValues > 0) && 
            (elemPtr->xHigh.max > exts.right)) {
            exts.right = elemPtr->xHigh.max;
        }
        if (elemPtr->xLow.numValues > 0) {
            double left;
            
            if ((elemPtr->xLow.min <= 0.0) && (IsLogScale(elemPtr->axes.x))) {
                left = Blt_Graph_FindElemValuesMinimum(&elemPtr->xLow, DBL_MIN);
            } else {
                left = elemPtr->xLow.min;
            }
            if (left < exts.left) {
                exts.left = left;
            }
        }
    }
    
    if (elemPtr->yError.numValues > 0) {
        int i;
        
        np = MIN(elemPtr->yError.numValues, np);
        for (i = 0; i < np; i++) {
            double y;

            y = elemPtr->y.values[i] + elemPtr->yError.values[i];
            if (y > exts.bottom) {
                exts.bottom = y;
            }
            y = elemPtr->y.values[i] - elemPtr->yError.values[i];
            if (IsLogScale(elemPtr->axes.y)) {
                if (y < 0.0) {
                    y = -y;             /* Mirror negative values, instead of
                                         * ignoring them. */
                }
                if ((y > DBL_MIN) && (y < exts.left)) {
                    exts.top = y;
                }
            } else if (y < exts.top) {
                exts.top = y;
            }
        }                    
    } else {
        if ((elemPtr->yHigh.numValues > 0) && 
            (elemPtr->yHigh.max > exts.bottom)) {
            exts.bottom = elemPtr->yHigh.max;
        }
        if (elemPtr->yLow.numValues > 0) {
            double top;
            
            if ((elemPtr->yLow.min <= 0.0) && (IsLogScale(elemPtr->axes.y))) {
                top = Blt_Graph_FindElemValuesMinimum(&elemPtr->yLow, DBL_MIN);
            } else {
                top = elemPtr->yLow.min;
            }
            if (top < exts.top) {
                exts.top = top;
            }
        }
    }
#endif
    if (elemPtr->axes.x->dataRange.min > exts.left) {
        elemPtr->axes.x->dataRange.min = exts.left;
    }
    if (elemPtr->axes.x->dataRange.max < exts.right) {
        elemPtr->axes.x->dataRange.max = exts.right;
    }
    if (elemPtr->axes.y->dataRange.min > exts.top) {
        elemPtr->axes.y->dataRange.min = exts.top;
    }
    if (elemPtr->axes.y->dataRange.max < exts.bottom) {
        elemPtr->axes.y->dataRange.max = exts.bottom;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * BackgroundChangedProc
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
BackgroundChangedProc(ClientData clientData)
{
    Element *elemPtr = clientData;
    Graph *graphPtr;

    graphPtr = elemPtr->obj.graphPtr;
    if (graphPtr->tkwin != NULL) {
        graphPtr->flags |= REDRAW_WORLD;
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * BrushChangedProc
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
BrushChangedProc(ClientData clientData, Blt_PaintBrush brush)
{
    Element *elemPtr = clientData;
    Graph *graphPtr;

    graphPtr = elemPtr->obj.graphPtr;
    if (graphPtr->tkwin != NULL) {
        graphPtr->flags |= REDRAW_WORLD;
        Blt_Graph_EventuallyRedraw(graphPtr);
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
 *      Configuration information such as line width, line style, color
 *      etc. get set in a new GC.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigureProc(Graph *graphPtr, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;
    LineStyle *stylePtr;

    if (ConfigurePen(graphPtr, &elemPtr->builtinPen) != TCL_OK) {
        return TCL_ERROR;
    }
    /*
     * Point to the static normal/active pens if no external pens have been
     * selected.
     */
    link = Blt_Chain_FirstLink(elemPtr->styles);
    if (link == NULL) {
        link = Blt_Chain_AllocLink(sizeof(LineStyle));
        Blt_Chain_LinkAfter(elemPtr->styles, link, NULL);
    } 
    stylePtr = Blt_Chain_GetValue(link);
    stylePtr->penPtr = NORMALPEN(elemPtr);
    if (elemPtr->areaBg != NULL) {
        Blt_Bg_SetChangedProc(elemPtr->areaBg, BackgroundChangedProc, elemPtr);
    }
    if (elemPtr->brush != NULL) {
        Blt_CreateBrushNotifier(elemPtr->brush, BrushChangedProc, elemPtr);
    }

    if (Blt_ConfigModified(elemPtr->configSpecs, "-scalesymbols", 
                           (char *)NULL)) {
        elemPtr->flags |= (MAP_PENDING | SCALE_SYMBOL);
    }
    if (Blt_ConfigModified(elemPtr->configSpecs, "-pixels", "-trace", 
        "-*data", "-smooth", "-map*", "-label", "-hide", "-x", "-y", 
        "-areabackground", (char *)NULL)) {
        elemPtr->flags |= MAP_PENDING;
    }
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * MapAreaUnderTrace --
 *
 *      Maps the polygon representing the area under the curve of each the
 *      trace. This must be done after the spline interpolation but before
 *      mapping polylines which may split the traces further.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is freed and allocated for the index array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapAreaUnderTrace(Trace *tracePtr)
{
    LineElement *elemPtr = tracePtr->elemPtr;
    Graph *graphPtr;
    int n;
    Point2d *points, *clipPts;
    Region2d exts;

    n = tracePtr->numPoints + 3;
    points = Blt_AssertMalloc(sizeof(Point2d) * n);
    graphPtr = elemPtr->obj.graphPtr;
    if (graphPtr->flags & INVERTED) {
        double xMin;
        TracePoint *p;
        int count;

        count = 0;
        xMin = (double)elemPtr->axes.y->screenMin;
        for (p = tracePtr->head; p != NULL; p = p->next) {
            points[count].x = p->x + 1;
            points[count].y = p->y;
            if (points[count].x < xMin) {
                xMin = points[count].x;
            }
            count++;
        }       
        /* Add edges to make (if necessary) the polygon fill to the bottom of
         * plotting window */
        points[count].x = xMin;
        points[count].y = points[count - 1].y;
        count++;
        points[count].x = xMin;
        points[count].y = points[0].y; 
        count++;
        points[count] = points[0];
    } else {
        double yMax;
        TracePoint *p;
        int count;

        count = 0;
        yMax = (double)elemPtr->axes.y->bottom + 2;
        for (p = tracePtr->head; p != NULL; p = p->next) {
            points[count].x = p->x + 1;
            points[count].y = p->y + 1;
            if (points[count].y > yMax) {
                yMax = points[count].y;
            }
            count++;
        }       
        /* Add edges to extend the fill polygon to the bottom of plotting
         * window */
        points[count].x = points[count - 1].x;
        points[count].y = yMax;
        count++;
        points[count].x = points[0].x; 
        points[count].y = yMax;
        count++;
        points[count] = points[0];
    }
    Blt_Graph_Extents(tracePtr->elemPtr, &exts);

    clipPts = Blt_AssertMalloc(sizeof(Point2d) * n * 3);
    n = Blt_PolyRectClip(&exts, points, n - 1, clipPts);
    Blt_Free(points);

    if (n < 3) {
        Blt_Free(clipPts);
    } else {
        tracePtr->fillPts = clipPts;
        tracePtr->numFillPts = n;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * MapAreaUnderCurve --
 *
 *      Maps the polygon representing the area under the curve of each the
 *      trace. This must be done after the spline interpolation but before
 *      mapping polylines which may split the traces further.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is freed and allocated for the index array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapAreaUnderCurve(LineElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        MapAreaUnderTrace(tracePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * MapActiveSymbols --
 *
 *      Creates an array of points of the active graph coordinates.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is freed and allocated for the active point array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapActiveSymbols(LineElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;

        tracePtr = Blt_Chain_GetValue(link);
        for (p = tracePtr->head; p != NULL; p = p->next) {
            Blt_HashEntry *hPtr;

            p->flags &= ~ACTIVE_POINT;
            hPtr = Blt_FindHashEntry(&elemPtr->activeTable,
                                     (char *)(size_t)p->index);
            if (hPtr != NULL) {
                p->flags |= ACTIVE_POINT;
            }
        }
    }
}

#ifdef notdef
/*
 *---------------------------------------------------------------------------
 *
 * ReducePoints --
 *
 *      FIXME: Fix to reduce point list.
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
ReducePoints(MapInfo *mapPtr, double tolerance)
{
    long i, numPoints;
    Point2d *screenPts, *origPts;
    long *map, *simple;

    simple    = Blt_AssertMalloc(tracePtr->numPoints * sizeof(long));
    map       = Blt_AssertMalloc(tracePtr->numPoints * sizeof(long));
    screenPts = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    origPts = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));

    numPoints = Blt_SimplifyLine(origPts, 0, tracePtr->numScreenPts - 1, 
        tolerance, simple);
    for (i = 0; i < numPoints; i++) {
        long k;

        k = simple[i];
        screenPts[i] = mapPtr->screenPts[k];
        map[i] = mapPtr->map[k];
    }
#ifdef notdef
    if (numPoints < mapPtr->numScreenPts) {
        fprintf(stderr, "reduced from %d to %d\n", mapPtr->numScreenPts,
                numPoints);
    }
#endif
    Blt_Free(mapPtr->screenPts);
    Blt_Free(mapPtr->map);
    Blt_Free(simple);
    mapPtr->screenPts = screenPts;
    mapPtr->map = map;
    mapPtr->numScreenPts = numPoints;
}
#endif

/*
 *---------------------------------------------------------------------------
 *
 * MapErrorBars --
 *
 *      Creates two arrays of points and pen indices, filled with the
 *      screen coordinates of the visible.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is freed and allocated for the index array.
 *
 *---------------------------------------------------------------------------
 */
static void
MapErrorBars(LineElement *elemPtr)
{
    Graph *graphPtr;
    Blt_ChainLink link;
    Region2d exts;

    graphPtr = elemPtr->obj.graphPtr;
    Blt_Graph_Extents(elemPtr, &exts);
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p;
        int errorCapWidth;

        tracePtr = Blt_Chain_GetValue(link);
        errorCapWidth = (tracePtr->penPtr->errorCapWidth > 0) 
            ? tracePtr->penPtr->errorCapWidth : tracePtr->penPtr->symbol.size;
        for (p = tracePtr->head; p != NULL; p = p->next) {
            double x, y;
            double xHigh, xLow, yHigh, yLow;
            int ec2;
            
            if ((p->flags & (KNOT | VISIBLE)) != (KNOT | VISIBLE)) {
                continue;               /* Error bars only at specified
                                         * points */
            }
            x = elemPtr->x.values[p->index];
            y = elemPtr->y.values[p->index];
            ec2 = errorCapWidth / 2;
            if (elemPtr->xHigh.numValues > p->index) {
                xHigh = elemPtr->xHigh.values[p->index];
            } else if (elemPtr->xError.numValues > p->index) {
                xHigh = elemPtr->x.values[p->index] + 
                    elemPtr->xError.values[p->index];
            } else {
                xHigh = Blt_NaN();
            }
            if (FINITE(xHigh)) {
                Point2d high, p1, p2;
                /* 
                 *             |      
                 *   x,y ----xhigh,y      
                 *             |          
                 */
                
                p1 = high = Blt_Graph_Map2D(graphPtr, xHigh, y, &elemPtr->axes);
                p2.x = p->x, p2.y = p->y;
                /* Stem from the low x to point x at y. */
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *stem;

                    stem = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                                  p->flags | XHIGH);
                    AddSegment(tracePtr, stem);
                }
                /* Cap from high + errorCapWith  */
                if (graphPtr->flags &  INVERTED) {
                    p1.y = p2.y = high.y;
                    p1.x = high.x-ec2;
                    p2.x = high.x+ec2;
                } else {
                    p1.x = p2.x = high.x;
                    p1.y = high.y-ec2;
                    p2.y = high.y+ec2;
                }
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *cap;

                    cap = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y,
                        p->index, p->flags | XHIGH);
                    AddSegment(tracePtr, cap);
                }
            }
            if (elemPtr->xLow.numValues > p->index) {
                xLow = elemPtr->xLow.values[p->index];
            } else if (elemPtr->xError.numValues > p->index) {
                xLow = elemPtr->x.values[p->index] - 
                    elemPtr->xError.values[p->index];
            } else {
                xLow = Blt_NaN();
            }
            if (FINITE(xLow)) {
                Point2d low, p1, p2;
                
                /* 
                 *     |      
                 *   xlow,y----x,y
                 *     |          
                 */
                p1 = low = Blt_Graph_Map2D(graphPtr, xLow, y, &elemPtr->axes);
                p2.x = p->x, p2.y = p->y;
                /* Stem from the low x to point x at y. */
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *stem;

                    stem = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                        p->flags | XLOW);
                    AddSegment(tracePtr, stem);
                }
                /* Cap from low + errorCapWith  */
                if (graphPtr->flags & INVERTED) {
                    p1.y = p2.y = low.y;
                    p1.x = low.x-ec2;
                    p2.x = low.x+ec2;
                } else {
                    p1.x = p2.x = low.x;
                    p1.y = low.y-ec2;
                    p2.y = low.y+ec2;
                }
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *cap;

                    cap = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                        p->flags | XLOW);
                    AddSegment(tracePtr, cap);
                }
            }
            if (elemPtr->yHigh.numValues > p->index) {
                yHigh = elemPtr->yHigh.values[p->index];
            } else if (elemPtr->yError.numValues > p->index) {
                yHigh = elemPtr->y.values[p->index] - 
                    elemPtr->yError.values[p->index];
            } else {
                yHigh = Blt_NaN();
            }
            if (FINITE(yHigh)) {
                Point2d high, p1, p2;
                
                /* 
                 *   --x,yhigh--
                 *        | 
                 *        |
                 *       x,y
                 */
                p1 = high = Blt_Graph_Map2D(graphPtr, x, yHigh, &elemPtr->axes);
                p2.x = p->x, p2.y = p->y;
                /* Stem from the low x to point x at y. */
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *stem;

                    stem = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                        p->flags | YHIGH);
                    AddSegment(tracePtr, stem);
                }
                if (graphPtr->flags & INVERTED) {
                    p1.x = p2.x = high.x;
                    p1.y = high.y-ec2;
                    p2.y = high.y+ec2;
                } else {
                    p1.y = p2.y = high.y;
                    p1.x = high.x-ec2;
                    p2.x = high.x+ec2;
                }
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *cap;

                    cap = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                        p->flags | YHIGH);
                    AddSegment(tracePtr, cap);
                }
            }
            if (elemPtr->yLow.numValues > p->index) {
                yLow = elemPtr->yLow.values[p->index];
            } else if (elemPtr->yError.numValues > p->index) {
                yLow = elemPtr->y.values[p->index] - 
                    elemPtr->yError.values[p->index];
            } else {
                yLow = Blt_NaN();
            }
            if (FINITE(yLow)) {
                Point2d low, p1, p2;
                /* 
                 *       x,y
                 *        | 
                 *        |
                 *    --ylow,y--
                 */
                p1 = low = Blt_Graph_Map2D(graphPtr, x, yLow, &elemPtr->axes);
                p2.x = p->x, p2.y = p->y;
                /* Stem from the low x to point x at y. */
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *stem;

                    stem = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                        p->flags | YLOW);
                    AddSegment(tracePtr, stem);
                }
                if (graphPtr->flags & INVERTED) {
                    p1.x = p2.x = low.x;
                    p1.y = low.y-ec2;
                    p2.y = low.y+ec2;
                } else {
                    p1.y = p2.y = low.y;
                    p1.x = low.x-ec2;
                    p2.x = low.x+ec2;
                }
                if (Blt_LineRectClip(&exts, &p1, &p2)) {
                    TraceSegment *cap;

                    cap = NewSegment(elemPtr, p1.x, p1.y, p2.x, p2.y, p->index,
                        p->flags | YLOW);
                    AddSegment(tracePtr, cap);
                }
            }
        }
    }
}
    
/*
 *---------------------------------------------------------------------------
 *
 * MapPolyline --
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
MapPolyline(LineElement *elemPtr, Trace *tracePtr)
{
    TracePoint *p, *q;
    Region2d exts;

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

                /* Last point is off screen.  Add the clipped end the current
                 * trace. */
                t = NewPoint(elemPtr, p2.x, p2.y, q->index);
                t->flags = VISIBLE;
                tracePtr->flags |= RECOUNT;
                tracePtr->tail = t;
                p->next = t;            /* Point t terminates the trace. */

                /* Create a new trace and attach the current chain to it. */
                newPtr = NewTrace(elemPtr);
                newPtr->flags |= RECOUNT;
                newPtr->head = newPtr->tail = q;
                newPtr->penPtr = tracePtr->penPtr;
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
                /* The replaced point is now visible but no longer a knot. */
                p->flags |= VISIBLE;
                p->flags &= ~KNOT;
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
 * MapPolylines --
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
MapPolylines(LineElement *elemPtr)
{
    Blt_ChainLink link;

    /* Step 1: Process traces by clipping them against the plot area. */
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        if ((tracePtr->numPoints < 2) || (tracePtr->penPtr->traceWidth == 0)) {
            continue;
        }
        MapPolyline(elemPtr, tracePtr);
    }
    /* Step 2: Fix traces that have been split. */
    FixTraces(elemPtr->traces);
}

static LinePen *
WeightToPen(LineElement *elemPtr, double weight)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(elemPtr->styles); link != NULL;  
         link = Blt_Chain_PrevLink(link)) {
        LineStyle *stylePtr;
        
        stylePtr = Blt_Chain_GetValue(link);
        if (stylePtr->weight.range > 0.0) {
            double norm;
            
            norm = (weight - stylePtr->weight.min) / stylePtr->weight.range;
            if (((norm - 1.0) <= DBL_EPSILON) && 
                (((1.0 - norm) - 1.0) <= DBL_EPSILON)) {
                return stylePtr->penPtr;
            }
        }
    }
    return NORMALPEN(elemPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * MapStyles --
 *
 *      Splits traces based on the pen used.  May create many more traces
 *      if the traces change pens frequently.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      New traces may be created.  Traces may be split.
 *
 *---------------------------------------------------------------------------
 */
static void
MapStyles(LineElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        TracePoint *p, *q;
        LinePen *penPtr;

        tracePtr = Blt_Chain_GetValue(link);
        /* For each point in the trace, see what pen it corresponds to. */
        p = tracePtr->head;
        
        if (elemPtr->w.numValues > p->index) {
            penPtr = WeightToPen(elemPtr,elemPtr->w.values[p->index]);
        } else {
            penPtr = NORMALPEN(elemPtr);
        }
        tracePtr->penPtr = penPtr;

        for (q = p->next; q != NULL; q = q->next) {
            LinePen *penPtr;

            if (elemPtr->w.numValues > q->index) {
                penPtr = WeightToPen(elemPtr, elemPtr->w.values[q->index]);
            } else {
                penPtr = NORMALPEN(elemPtr);
            }
            if (penPtr != tracePtr->penPtr) {
                TracePoint *t;
                /* 
                 * If the mapped style is not the current style, create a
                 * new trace of that style and break the trace.
                 */

                /* Create a copy of the current point and insert it as new
                 * end point for the current trace.  This point will not be
                 * a knot. */
                t = NewPoint(elemPtr, q->x, q->y, q->index);
                tracePtr->tail = t;
                p->next = t;            /* Point t terminates the trace. */

                /* Now create a new trace.  The first point will be the
                 * current point. The pen for the trace is the current
                 * pen. */
                tracePtr->flags |= RECOUNT;
                tracePtr = NewTrace(elemPtr);
                tracePtr->penPtr = penPtr;
                AppendPoint(tracePtr, q);
                tracePtr->flags |= RECOUNT;
            }
            p = q;
        }
    }
    /* Step 2: Fix traces that have been split. */
    FixTraces(elemPtr->traces);
}

/*
 * MapProc --
 *
 *      Converts the graph coordinates into screen coordinates representing
 *      the line element.  The screen coordinates are stored in a linked
 *      list or points representing a set of connected point (a trace).
 *      Generated points may be added to the traces because of smoothing.
 *      Points may be removed if the are off screen.  A trace may contain
 *      one or more points.
 *
 *      Originally all points are in a single list (trace).  They are
 *      processed and possibly split into new traces until each trace
 *      represents a contiguous set of on-screen points using the same line
 *      style (pen).  New traces are broken when the points go off screen
 *      or use a different line style than the previous point.
 *      
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is (re)allocated for the points.
 */
static void
MapProc(Graph *graphPtr, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    int n;

    ResetElement(elemPtr);
    n = NUMBEROFPOINTS(elemPtr);
    if (n < 1) {
        return;                         /* No data points */
    }
    GetScreenPoints(elemPtr);
    elemPtr->smooth = elemPtr->reqSmooth;
    if (n > 1) {
        /* Note to users: For scatter plots, don't turn on smoothing.  We
         * can't check if the traceWidth is 0, because we haven't mapped
         * styles yet.  But we need to smooth before the traces get split
         * by styles. */
        if (elemPtr->smooth != SMOOTH_NONE) {
            SmoothElement(elemPtr);
        }
#ifdef notdef
        if (elemPtr->rTolerance > 0.0) {
            ReducePoints(&mi, elemPtr->rTolerance);
        }
#endif
    }
    if ((elemPtr->areaBg != NULL) || (elemPtr->brush != NULL) ||
        (elemPtr->zAxisPtr != NULL)) {
        MapAreaUnderCurve(elemPtr);
    }
    /* Split traces based upon style.  The pen associated with the trace
     * determines if polylines or symbols are required, the size of the
     * errorbars and symbols, etc. */
    MapStyles(elemPtr);
    if (n > 1) {
        MapPolylines(elemPtr);
    }
    if (elemPtr->numActiveIndices >= 0) {
        MapActiveSymbols(elemPtr);
    }
    /* This has to be done last since we don't split the errorbar segments
     * when we split a trace.  */
    MapErrorBars(elemPtr);
}


static int
GradientCalcProc(ClientData clientData, int x, int y, double *valuePtr)
{
    Axis *axisPtr;
    AxisRange *rangePtr;
    Graph *graphPtr;
    LineElement *elemPtr = clientData;
    Point2d p;
    double s, min, max;
    
    graphPtr = elemPtr->obj.graphPtr;
    axisPtr = elemPtr->zAxisPtr;
    p = Blt_Graph_InvMap2D(graphPtr, x, y, &elemPtr->axes);
    if (axisPtr->obj.classId == CID_AXIS_Y) {
        s = p.y;
    } else if (axisPtr->obj.classId == CID_AXIS_X) {
        s = p.x;
    } else {
        return TCL_ERROR;
    }
    rangePtr = &axisPtr->dataRange;
    min = (DEFINED(axisPtr->paletteMin)) ? axisPtr->paletteMin : rangePtr->min;
    max = (DEFINED(axisPtr->paletteMin)) ? axisPtr->paletteMax : rangePtr->max;
    *valuePtr = (s - min) / (max - min);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PolygonToPicture --
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static Blt_Picture
PolygonToPicture(Graph *graphPtr, LineElement *elemPtr, int numPoints,
                 Point2d *points, double *xPtr, double *yPtr)
{
    Blt_PaintBrush brush;
    Blt_Picture picture;
    Point2d *vertices;
    double x1, x2, y1, y2;
    int freeBrush;
    int i;
    int w, h;
    
    /* Determine the rectangular background that contains the polygon. */
    Blt_GetPolygonBoundingBox(points, numPoints, &x1, &y1, &x2, &y2);
    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    picture = Blt_CreatePicture(w, h);
    assert(picture != NULL);
    Blt_BlankPicture(picture, 0x0);
    Blt_Picture_SetCompositeFlag(picture);
    vertices = Blt_AssertMalloc(numPoints * sizeof(Point2d));
    /* Translate the polygon */
    for (i = 0; i < numPoints; i++) {
        vertices[i].x = points[i].x - x1;
        vertices[i].y = points[i].y - y1;
    }
    freeBrush = FALSE;
    brush = NULL;
    if ((elemPtr->zAxisPtr != NULL) && (elemPtr->zAxisPtr->palette != NULL)) {
        brush = Blt_NewLinearGradientBrush();
        Blt_SetBrushOrigin(brush, -x1, -y1);
        Blt_SetLinearGradientBrushPalette(brush, elemPtr->zAxisPtr->palette);
        Blt_SetLinearGradientBrushCalcProc(brush, GradientCalcProc, elemPtr);
        freeBrush = TRUE;
    } else if (elemPtr->brush != NULL) {
        brush = elemPtr->brush;
        Blt_SetBrushArea(brush, 0, 0, w, h);
    } else if (elemPtr->areaBg != NULL) {
        brush = Blt_Bg_PaintBrush(elemPtr->areaBg);
        Blt_SetBrushArea(brush, 0, 0, w, h);
    } else {
        assert(0);
    }
    Blt_PaintPolygon(picture, numPoints, vertices, brush);
    if ((brush != NULL) && (freeBrush)) {
        Blt_FreeBrush(brush);
    }
    *xPtr = x1;
    *yPtr = y1;
    return picture;
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawGradientPolygon --
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
PaintPolygon(Graph *graphPtr, Drawable drawable, LineElement *elemPtr, 
             int numPoints, Point2d *points)
{
    Blt_Painter painter;
    Blt_Picture picture;
    int w, h;
    double x, y;

    picture = PolygonToPicture(graphPtr, elemPtr, numPoints, points, &x, &y);
    assert(picture != NULL);
    w = Blt_Picture_Width(picture);
    h = Blt_Picture_Height(picture);
    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    Blt_PaintPicture(painter, drawable, picture, 0, 0, w, h, (int)x, (int)y);
    Blt_FreePicture(picture);
}

/* 
 * DrawAreaUnderCurve --
 *
 *      Draws the polygons under the traces.
 */
static void
DrawAreaUnderCurve(Graph *graphPtr, Drawable drawable, LineElement *elemPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        if (tracePtr->numFillPts < 3) {
            continue;
        }
        PaintPolygon(graphPtr, drawable, elemPtr, tracePtr->numFillPts,
                     tracePtr->fillPts);
    }
}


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
             LinePen *penPtr)
{
    HBRUSH brush, oldBrush;
    HDC dc;
    HPEN pen, oldPen;
    POINT *points;
    TkWinDCState state;
    TracePoint *p;
    size_t numMax, numReq, count;
    GC traceGC;
    
    traceGC = penPtr->traceGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        traceGC = penPtr->disabledTraceGC;
    }

    /*  
     * If the line is wide (> 1 pixel), arbitrarily break the line in
     * sections of 100 points.  This bit of weirdness has to do with wide
     * geometric pens.  The longer the polyline, the slower it draws.  The
     * trade off is that we lose dash and cap uniformity for unbearably
     * slow polyline draws.
     */
    numReq = tracePtr->numPoints;
    numMax = 100;                       /* Default small size for polyline. */
    if (traceGC->line_width < 2) {
        numMax = Blt_MaxRequestSize(graphPtr->display, sizeof(POINT)) - 1;
    }
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    }
    points = Blt_AssertMalloc((numMax + 1) * sizeof(POINT));
    
    dc = TkWinGetDrawableDC(graphPtr->display, drawable, &state);

    /* FIXME: Add clipping region here. */

    pen = Blt_GCToPen(dc, traceGC);
    oldPen = SelectPen(dc, pen);
    brush = CreateSolidBrush(traceGC->foreground);
    oldBrush = SelectBrush(dc, brush);
    SetROP2(dc, tkpWinRopModes[traceGC->function]);

    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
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
             LinePen *penPtr)
{
    TracePoint *p;
    XPoint *points;
    size_t numMax, numReq, count;
    GC traceGC;
    
    traceGC = penPtr->traceGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        traceGC = penPtr->disabledTraceGC;
    }

    numReq = tracePtr->numPoints;
    numMax = MAX_DRAWLINES(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    points = Blt_AssertMalloc((numMax + 1) * sizeof(XPoint));
    count = 0;                          /* Counter for points */
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        points[count].x = ROUND(p->x);
        points[count].y = ROUND(p->y);
        count++;
        if (count >= numMax) {
            XDrawLines(graphPtr->display, drawable, traceGC, points, count,
                       CoordModeOrigin);
            points[0] = points[count - 1];
            count = 1;
        }
    }
    if (count > 1) {
        XDrawLines(graphPtr->display, drawable, traceGC, points, count,
                   CoordModeOrigin);
    }
    Blt_Free(points);
}
#endif /* WIN32 */

/* 
 * DrawErrorBars --
 *
 *      Draws the segments representing the parts of the the error bars.
 *      As many segments are draw as once as can fit into an X server
 *      request.
 *
 *      Errorbars are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what bars
 *      are drawn.
 */
static void 
DrawErrorBars(Graph *graphPtr, Drawable drawable, Trace *tracePtr, 
              LinePen *penPtr)
{
    XSegment *segments;
    TraceSegment *s;
    size_t numMax, numReq, count;

    numReq = tracePtr->numSegments;
    numMax = MAX_DRAWSEGMENTS(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    segments = Blt_Malloc(numMax * sizeof(XSegment));
    if (segments == NULL) {
        return;
    }
    count = 0;                          /* Counter for segments */
    tracePtr->flags |= KNOT;
    for (s = tracePtr->segments; s != NULL; s = s->next) {
        if ((s->flags & penPtr->errorFlags) == 0) {
            continue;
        }
        if ((!PLAYING(tracePtr, s->index)) ||
            (!DRAWN(tracePtr, s->flags))) {
            continue;
        }
        segments[count].x1 = (short int)ROUND(s->x1);
        segments[count].y1 = (short int)ROUND(s->y1);
        segments[count].x2 = (short int)ROUND(s->x2);
        segments[count].y2 = (short int)ROUND(s->y2);
        count++;
        if (count >= numMax) {
            XDrawSegments(graphPtr->display, drawable, penPtr->errorGC, 
                          segments, count);
            count = 0;
        }
    }
    if (count > 0) {
        XDrawSegments(graphPtr->display, drawable, penPtr->errorGC, 
                      segments, count);
    }
    tracePtr->drawFlags &= ~(YERROR | XERROR);
    Blt_Free(segments);
}

/* 
 * DrawValues --
 *
 *      Draws text of the numeric values of the point.
 *
 *      Values are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what value
 *      are drawn.
 */
static void
DrawValues(Graph *graphPtr, Drawable drawable, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    
    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[200];

        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        x = tracePtr->elemPtr->x.values[p->index];
        y = tracePtr->elemPtr->y.values[p->index];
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

/* 
 * DrawPointSymbols --
 *
 *      Draws the symbols of the trace as points.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what points
 *      are drawn.
 */
static void
DrawPointSymbols(Graph *graphPtr, Drawable drawable, Trace *tracePtr, 
                 Symbol *symbolPtr)
{
    TracePoint *p;
    XPoint *points;
    size_t numMax, numReq, count;
    GC gc;
    
    gc = (tracePtr->elemPtr->state == STATE_DISABLED)
        ? symbolPtr->disabledFillGC : symbolPtr->fillGC;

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
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        points[count].x = ROUND(p->x);
        points[count].y = ROUND(p->y);
        count++;
        if (count >= numMax) {
            XDrawPoints(graphPtr->display, drawable, gc, points, count,
                        CoordModeOrigin);
            count = 0;
        }
    }
    if (count > 0) {
        XDrawPoints(graphPtr->display, drawable, gc, points, count,
                    CoordModeOrigin);
    }
    Blt_Free(points);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawSymbols --
 *
 *      Draw the symbols centered at the each given x,y coordinate in the
 *      array of points.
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
DrawSymbols(
    Graph *graphPtr,                    /* Graph widget record */
    Drawable drawable,                  /* Pixmap or window to draw into */
    Trace *tracePtr,
    Symbol *symbolPtr)
{
    int size;

    if (tracePtr->elemPtr->reqMaxSymbols > 0) {
        TracePoint *p;
        int count;

        /* Mark the symbols that should be displayed. */
        count = 0;
        for (p = tracePtr->head; p != NULL; p = p->next) {
            if (p->flags & KNOT) {
                if ((count % tracePtr->elemPtr->reqMaxSymbols) == 0) {
                    p->flags |= SYMBOL;
                }
            }
            count++;
        }
    }
    tracePtr->drawFlags |= KNOT | VISIBLE;
    if (tracePtr->elemPtr->reqMaxSymbols > 0) {
        tracePtr->drawFlags |= SYMBOL;
    }
    if (tracePtr->elemPtr->scaleSymbols) {
        size =  ScaleSymbol(tracePtr->elemPtr, symbolPtr->size);
    } else {
        size = symbolPtr->size;
    }
    if (size < 3) {
        if (symbolPtr->fillGC != NULL) {
            DrawPointSymbols(graphPtr, drawable, tracePtr, symbolPtr);
        }
        return;
    }
    Blt_Graph_DrawSymbols(graphPtr, drawable, (ElementTrace *)tracePtr,
                          symbolPtr, size);
    tracePtr->drawFlags &= ~(KNOT | VISIBLE | SYMBOL);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawTrace --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
DrawTrace(Graph *graphPtr, Drawable drawable, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->penPtr;
    tracePtr->drawFlags = 0;

    /* Draw error bars at knots (original points). */
    if (tracePtr->numSegments > 0) {
        DrawErrorBars(graphPtr, drawable, tracePtr, penPtr);
    }
    /* Draw values at knots (original points). */
    if (penPtr->valueFlags != SHOW_NONE) {
        DrawValues(graphPtr, drawable, tracePtr, penPtr);
    }   
    if (penPtr->traceWidth > 0) {
        DrawPolyline(graphPtr, drawable, tracePtr, penPtr);
    }
    /* Draw symbols at knots (original points). */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        DrawSymbols(graphPtr, drawable, tracePtr, &penPtr->symbol);
    }
}


static void
DrawActiveTrace(Graph *graphPtr, Drawable drawable, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->elemPtr->activePenPtr;
    tracePtr->drawFlags = 0;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        DrawErrorBars(graphPtr, drawable, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        DrawValues(graphPtr, drawable, tracePtr, penPtr);
    }   
    if ((tracePtr->elemPtr->numActiveIndices < 0) && 
        (penPtr->traceWidth > 0)) {
        DrawPolyline(graphPtr, drawable, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        if (tracePtr->elemPtr->numActiveIndices >= 0) {
            /* Indicate that we only want to draw active symbols. */
            tracePtr->drawFlags |= ACTIVE_POINT;
        }
        DrawSymbols(graphPtr, drawable, tracePtr, &penPtr->symbol);
        tracePtr->drawFlags &= ~ACTIVE_POINT;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawActiveProc --
 *
 *      Draws the connected line(s) representing the element. If the line
 *      is made up of non-line symbols and the line width parameter has
 *      been set (linewidth > 0), the element will also be drawn as a line
 *      (with the linewidth requested).  The line may consist of separate
 *      line segments.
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
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    if ((elemPtr->flags & ACTIVE_PENDING) && (elemPtr->numActiveIndices >= 0)) {
        MapActiveSymbols(elemPtr);
    }
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        DrawActiveTrace(graphPtr, drawable, tracePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawNormalProc --
 *
 *      Draws the connected line(s) representing the element. If the line
 *      is made up of non-line symbols and the line width parameter has
 *      been set (linewidth > 0), the element will also be drawn as a line
 *      (with the linewidth requested).  The line may consist of separate
 *      line segments.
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
DrawNormalProc(Graph *graphPtr, Drawable drawable, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    /* Fill area under curve. Only for non-active elements. */
    if (((elemPtr->zAxisPtr != NULL) && (elemPtr->zAxisPtr->palette != NULL)) ||
        (elemPtr->brush != NULL) || (elemPtr->areaBg != NULL)) {
        DrawAreaUnderCurve(graphPtr, drawable, elemPtr);
    }
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        DrawTrace(graphPtr, drawable, tracePtr);
    }
}


static void
SetLineAttributes(Blt_Ps ps, LinePen *penPtr)
{
    /* Set the attributes of the line (color, dashes, linewidth) */
    Blt_Ps_XSetLineAttributes(ps, penPtr->traceColor,
        penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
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
ErrorBarsToPostScript(Blt_Ps ps, Trace *tracePtr, LinePen *penPtr)
{
    TraceSegment *s;

    SetLineAttributes(ps, penPtr);
    Blt_Ps_Append(ps, "% start segments\n");
    Blt_Ps_Append(ps, "newpath\n");
    for (s = tracePtr->segments; s != NULL; s = s->next) {
        if (!DRAWN(tracePtr, s->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, s->index)) {
            continue;
        }
        Blt_Ps_Format(ps, "  %g %g moveto %g %g lineto\n", 
                s->x1, s->y1, s->x2, s->y2);
        Blt_Ps_Append(ps, "DashesProc stroke\n");
    }
    Blt_Ps_Append(ps, "% end segments\n");
}

static void
ValuesToPostScript(Blt_Ps ps, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    
    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[TCL_DOUBLE_SPACE * 2 + 2];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        x = tracePtr->elemPtr->x.values[p->index];
        y = tracePtr->elemPtr->y.values[p->index];
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_Ps_DrawText(ps, string, &penPtr->valueStyle, x, y);
    }
}

static void
PolylineToPostScript(Blt_Ps ps, Trace *tracePtr, LinePen *penPtr)
{
    Point2d *points;
    TracePoint *p;
    int count;

    SetLineAttributes(ps, penPtr);
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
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
 * AreaUnderCurveToPostScript --
 *
 *      Draws the polygons under the traces.
 */
static void
AreaUnderCurveToPostScript(Blt_Ps ps, LineElement *elemPtr)
{
    Blt_ChainLink link;
    Graph *graphPtr;

    graphPtr = Blt_Ps_GetClientData(ps);
    Blt_Ps_Format(ps, "%% Area under curve for %s\n",
                  elemPtr->obj.name);
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        double x, y;
        int w, h;
        Blt_Picture picture;
        
        tracePtr = Blt_Chain_GetValue(link);
        if (tracePtr->numFillPts == 0) {
            continue;
        }
        picture = PolygonToPicture(graphPtr, elemPtr, tracePtr->numFillPts,
                                   tracePtr->fillPts, &x, &y);
        assert(picture != NULL);
        w = Blt_Picture_Width(picture);
        h = Blt_Picture_Height(picture);
        Blt_Picture_SetDisposalFlag(picture);
        Blt_Ps_Format(ps, "%% Element \"%s\" area under curve \n",
                       elemPtr->obj.name);
        Blt_Ps_Polygon(ps, tracePtr->fillPts, tracePtr->numFillPts);
        Blt_Ps_Format(ps,
                      "  gsave\n"
                      "    clip\n"
                      "    %g %g translate\n"
                      "    %d %d scale\n",
                      x, y+h, w, -h);
        Blt_Ps_DrawPicture(ps, picture);
        Blt_Ps_Append(ps, "  grestore\n");
        Blt_FreePicture(picture);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * SymbolInfoToPostScript --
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
SymbolInfoToPostScript(Blt_Ps ps, LinePen *penPtr, double size)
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

/*
 *---------------------------------------------------------------------------
 *
 * SymbolsToPostScript --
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
SymbolsToPostScript(Blt_Ps ps, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    double size;
    int symbolSize;
    int xdpi, ydpi;
    Graph *graphPtr;

    if (tracePtr->elemPtr->scaleSymbols) {
        symbolSize = ScaleSymbol(tracePtr->elemPtr, penPtr->symbol.size);
    } else {
        symbolSize = penPtr->symbol.size;
    }

    graphPtr = Blt_Ps_GetClientData(ps);
    Blt_ScreenDPI(graphPtr->tkwin, &xdpi, &ydpi);
    size = (symbolSize / (double)xdpi) * 300.0;

    SymbolInfoToPostScript(ps, penPtr, size);
    tracePtr->drawFlags |= KNOT;
    if (tracePtr->elemPtr->reqMaxSymbols > 0) {
        tracePtr->drawFlags |= SYMBOL;
    }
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
SymbolToPostScriptProc(Blt_Ps ps, double x, double y, Pen *basePenPtr,
                       int size)
{
    LinePen *penPtr = (LinePen *)basePenPtr;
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
    symbolSize = size;
    SymbolInfoToPostScript(ps, penPtr, symbolSize);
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
 * TraceToPostScript --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
TraceToPostScript(Blt_Ps ps, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->penPtr;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        ErrorBarsToPostScript(ps, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        ValuesToPostScript(ps, tracePtr, penPtr);
    }   
    /* Polyline for the trace. */
    if (penPtr->traceWidth > 0) {
        PolylineToPostScript(ps, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        SymbolsToPostScript(ps, tracePtr, penPtr);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * NormalToPostScriptProc --
 *
 *      Similar to the DrawLine procedure, prints PostScript related commands to
 *      form the connected line(s) representing the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
NormalToPostScriptProc(Graph *graphPtr, Blt_Ps ps, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    if (((elemPtr->zAxisPtr != NULL) && (elemPtr->zAxisPtr->palette != NULL)) ||
        (elemPtr->brush != NULL) || (elemPtr->areaBg != NULL)) {
        AreaUnderCurveToPostScript(ps, elemPtr);
    }
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        TraceToPostScript(ps, tracePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveTraceToPostScript --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
ActiveTraceToPostScript(Blt_Ps ps, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->elemPtr->activePenPtr;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        ErrorBarsToPostScript(ps, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        ValuesToPostScript(ps, tracePtr, penPtr);
    }   
    if ((tracePtr->elemPtr->numActiveIndices < 0) && (penPtr->traceWidth > 0)) {
        PolylineToPostScript(ps, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        if (tracePtr->elemPtr->numActiveIndices >= 0) {
            /* Indicate that we only want to draw active symbols. */
            tracePtr->drawFlags |= ACTIVE_POINT;
        }
        SymbolsToPostScript(ps, tracePtr, penPtr);
        tracePtr->drawFlags &= ~ACTIVE_POINT;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToPostScriptProc --
 *
 *      Similar to the DrawLine procedure, prints PostScript related commands to
 *      form the connected line(s) representing the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
ActiveToPostScriptProc(Graph *graphPtr, Blt_Ps ps, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        ActiveTraceToPostScript(ps, tracePtr);
    }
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
DrawSymbolProc(
    Graph *graphPtr,                    /* Graph widget record */
    Drawable drawable,                  /* Pixmap or window to draw into */
    int x, int y,                       /* Center position of symbol */
    Pen *basePenPtr,
    int size,                           /* Size of symbol. */
    ClientData clientData)             
{
    LinePen *penPtr = (LinePen *)basePenPtr;
    GC gc;
    
    gc = penPtr->traceGC;
    if (penPtr->traceWidth > 0) {
        /*
         * Draw an extra line offset by one pixel from the previous to give a
         * thicker appearance.  This is only for the legend entry.  This
         * routine is never called for drawing the actual line segments.
         */
        XDrawLine(graphPtr->display, drawable, gc, x - size, y, x + size, y);
        XDrawLine(graphPtr->display, drawable, gc, x - size, y + 1, x + size,
                  y + 1);
    }
    if (penPtr->symbol.type != SYMBOL_NONE) {
        Blt_Graph_DrawSymbol(graphPtr, drawable, &penPtr->symbol, x, y, size);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DestroyProc --
 *
 *      Release memory and resources allocated for the line element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Everything associated with the line element is freed up.
 *
 *---------------------------------------------------------------------------
 */
static void
DestroyProc(Graph *graphPtr, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;

    DestroyPen(graphPtr, &elemPtr->builtinPen);
    if (elemPtr->activePenPtr != NULL) {
        Blt_Graph_FreePen((Pen *)elemPtr->activePenPtr);
    }
    if (elemPtr->styles != NULL) {
        Blt_Graph_FreeStyles(elemPtr->styles);
        Blt_Chain_Destroy(elemPtr->styles);
    }
    if (elemPtr->pointPool != NULL) {
        Blt_Pool_Destroy(elemPtr->pointPool);
    }
    if (elemPtr->segmentPool != NULL) {
        Blt_Pool_Destroy(elemPtr->segmentPool);
    }
    if (elemPtr->traces != NULL) {
        Blt_ChainLink link, next;

        for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
             link = next) {
            Trace *tracePtr;
            
            next = Blt_Chain_NextLink(link);
            tracePtr = Blt_Chain_GetValue(link);
            FreeTrace(elemPtr->traces, tracePtr);
        }
        Blt_Chain_Destroy(elemPtr->traces);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_LineElement --
 *
 *      Allocate memory and initialize methods for the new line element.
 *
 * Results:
 *      The pointer to the newly allocated element structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the line element structure.
 *
 *---------------------------------------------------------------------------
 */

static ElementProcs lineProcs = {
    ConfigureProc,                      /* Configures the element. */
    DestroyProc,                        /* Destroys the element. */
    DrawActiveProc,                     /* Draws active element */
    DrawNormalProc,                     /* Draws normal element */
    DrawSymbolProc,                     /* Draws the element symbol. */
    ExtentsProc,                        /* Find the extents of the element's
                                         * data. */
    FindProc,                           /* Find the points within the search
                                         * radius. */
    MapProc,                            /* Compute element's screen
                                         * coordinates. */
    NearestProc,                        /* Finds the closest element/data
                                         * point */
    ActiveToPostScriptProc,             /* Prints active element. */
    NormalToPostScriptProc,             /* Prints normal element. */
    SymbolToPostScriptProc,             /* Prints the line's symbol. */
    ActiveToPdfProc,                    /* Prints active element. */
    NormalToPdfProc,                    /* Prints normal element. */
    SymbolToPdfProc,                    /* Prints the line's symbol. */
    ActiveToSvgProc,                    /* Prints active element. */
    NormalToSvgProc,                    /* Prints normal element. */
    SymbolToSvgProc,                    /* Prints the line's symbol. */
};

Element *
Blt_Graph_LineElement2(Graph *graphPtr, unsigned int id, Blt_HashEntry *hPtr)
{
    LineElement *elemPtr;

    elemPtr = Blt_AssertCalloc(1, sizeof(LineElement));
    elemPtr->procsPtr = &lineProcs;
    elemPtr->configSpecs = (id == CID_ELEM_LINE) ? lineSpecs : stripSpecs;
    elemPtr->obj.name = Blt_GetHashKey(&graphPtr->elements.nameTable, hPtr);
    Blt_Graph_SetObjectClass(&elemPtr->obj, id);
    elemPtr->flags = SCALE_SYMBOL;
    elemPtr->obj.graphPtr = graphPtr;
    /* By default an element's name and label are the same. */
    elemPtr->label = Blt_AssertStrdup(elemPtr->obj.name);
    elemPtr->penDir = PEN_BOTH_DIRECTIONS;
    elemPtr->styles = Blt_Chain_Create();
    elemPtr->reqSmooth = SMOOTH_NONE;
    elemPtr->builtinPenPtr = &elemPtr->builtinPen;
    elemPtr->builtinPen.obj.name = "builtin";
    InitPen(elemPtr->builtinPenPtr);
    elemPtr->builtinPenPtr->obj.graphPtr = graphPtr;
    elemPtr->builtinPenPtr->obj.classId = id;
    bltLineStylesOption.clientData = (ClientData)sizeof(LineStyle);
    elemPtr->hashPtr = hPtr;
    Blt_SetHashValue(hPtr, elemPtr);
    return (Element *)elemPtr;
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
SymbolInfoToPdf(Blt_Pdf pdf, LinePen *penPtr, int size)
{
    XColor *outlineColor, *fillColor, *defaultColor;

    if (penPtr->symbol.type == SYMBOL_NONE) {
        return;
    }

    /* Set line and foreground attributes */
    defaultColor = GetSymbolColors(penPtr, &fillColor, &outlineColor);

    if (penPtr->symbol.type == SYMBOL_NONE) {
        Blt_Pdf_XSetLineAttributes(pdf, defaultColor, penPtr->traceWidth + 2,
                 &penPtr->traceDashes, CapButt, JoinMiter);
    } else {
        Blt_Pdf_XSetLineWidth(pdf, penPtr->symbol.outlineWidth);
        Blt_Pdf_XSetDashes(pdf, (Blt_Dashes *)NULL);
    }

    if (fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, fillColor);
    }
    if ((outlineColor != NULL) && (penPtr->symbol.outlineWidth > 0)) {
        Blt_Pdf_SetStrokeColor(pdf, outlineColor);
    }
    if (penPtr->symbol.type == SYMBOL_IMAGE) {
        Blt_Pdf_GetTkImage(pdf, penPtr->symbol.tkImage);
    }
}


static void
SymbolToPdfProc(Blt_Pdf pdf, double x, double y, Pen *basePenPtr, int size) 
{
    LinePen *penPtr = (LinePen *)basePenPtr;
    double symbolSize;
    
    symbolSize = size;
    SymbolInfoToPdf(pdf, penPtr, symbolSize);

    if (penPtr->traceWidth > 0) {
        /* Add the sample trace line to sit underneath the symbol. */
        Blt_Pdf_SetStrokeColor(pdf, penPtr->traceColor);
        Blt_Pdf_XSetLineWidth(pdf, penPtr->symbol.outlineWidth);
        Blt_Pdf_XSetDashes(pdf, &penPtr->traceDashes);
        Blt_Pdf_Format(pdf,
                       "%% Pen is %s\n"
                       "  %g %g m %g %g l s\n",
                       penPtr->obj.name,
                       x - symbolSize, y, x + symbolSize, y);
    }
    Blt_Graph_SymbolToPdf(pdf, &penPtr->symbol, x, y, symbolSize);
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
SymbolsToPdf(Blt_Pdf pdf, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    int isize;
    Symbol *symbolPtr = &penPtr->symbol;
    int xdpi, ydpi;
    double size;
    Graph *graphPtr;

    if (tracePtr->elemPtr->scaleSymbols) {
        isize = ScaleSymbol(tracePtr->elemPtr, symbolPtr->size);
    } else {
        isize = symbolPtr->size;
    }
    tracePtr->drawFlags |= KNOT;
    
    graphPtr = Blt_Pdf_GetClientData(pdf);
    Blt_ScreenDPI(graphPtr->tkwin, &xdpi, &ydpi);
    size = (isize / (double)xdpi) * 300.0;
    SymbolInfoToPdf(pdf, penPtr, size);

    if (tracePtr->elemPtr->reqMaxSymbols > 0) {
        tracePtr->drawFlags |= SYMBOL;
    }
    Blt_Pdf_Format(pdf,
                   "%% Trace pen is %s\n",
                   penPtr->obj.name);
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        Blt_Graph_SymbolToPdf(pdf, &penPtr->symbol, (double)p->x, (double)p->y,
                              size);
    }
}


static void 
ErrorBarsToPdf(Blt_Pdf pdf, Trace *tracePtr, LinePen *penPtr)
{
    TraceSegment *s;

    Blt_Pdf_XSetLineAttributes(pdf, penPtr->traceColor,
        penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
    Blt_Pdf_Append(pdf, "% Start error bars\n");
    for (s = tracePtr->segments; s != NULL; s = s->next) {
        if (!DRAWN(tracePtr, s->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, s->index)) {
            continue;
        }
        Blt_Pdf_DrawLine(pdf, s->x1, s->y1, s->x2, s->y2);
    }
    Blt_Pdf_Append(pdf, "% End error bars\n");
}

static void
ValuesToPdf(Blt_Pdf pdf, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    
    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[TCL_DOUBLE_SPACE * 2 + 2];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        x = tracePtr->elemPtr->x.values[p->index];
        y = tracePtr->elemPtr->y.values[p->index];
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_Pdf_DrawText(pdf, string, &penPtr->valueStyle, x, y);
    }
}

static void
PolylineToPdf(Blt_Pdf pdf, Trace *tracePtr, LinePen *penPtr)
{
    Point2d *points;
    TracePoint *p;
    int count;

    Blt_Pdf_XSetLineAttributes(pdf, penPtr->traceColor,
        penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        points[count].x = p->x;
        points[count].y = p->y;
        count++;
    }
    Blt_Pdf_DrawPolyline(pdf, count, points);
    Blt_Pdf_Format(pdf, "  s\n");
    Blt_Free(points);
}


/* 
 * AreaUnderCurveToPdf --
 *
 *      Draws the polygons under the traces.
 */
static void
AreaUnderCurveToPdf(Blt_Pdf pdf, LineElement *elemPtr)
{
    Blt_ChainLink link;
    Graph *graphPtr;

    graphPtr = Blt_Pdf_GetClientData(pdf);
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        Blt_Picture picture;
        double x, y, w, h;
        int id;
        
        tracePtr = Blt_Chain_GetValue(link);
        if (tracePtr->numFillPts < 3) {
            continue;
        }
        picture = PolygonToPicture(graphPtr, elemPtr, tracePtr->numFillPts,
                                   tracePtr->fillPts, &x, &y);
        assert(picture != NULL);
        w = Blt_Picture_Width(picture);
        h = Blt_Picture_Height(picture);
        Blt_Picture_SetDisposalFlag(picture);
        id = Blt_Pdf_GetPicture(pdf, picture);
        Blt_Pdf_Format(pdf, "%% Element \"%s\" area under curve \n",
                       elemPtr->obj.name);
       Blt_Pdf_Append(pdf, "  q    % Begin image\n");
#if 0
        Blt_Pdf_Format(pdf,
                       "    0 0 0 rg\n"
                       "    %g %g %g %g re\n"
                       "    f\n",
                       x, y, w, h);
#endif
        Blt_Pdf_Format(pdf,
                       "    %g 0 0 %g %g %g cm\n"
                       "    /Im%d Do\n",
                       w, -h, x, y + h, id);
        Blt_Pdf_Append(pdf, "  Q    % End image\n");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * TraceToPdf --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
TraceToPdf(Blt_Pdf pdf, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->penPtr;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        ErrorBarsToPdf(pdf, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        ValuesToPdf(pdf, tracePtr, penPtr);
    }   
    /* Polyline for the trace. */
    if (penPtr->traceWidth > 0) {
        PolylineToPdf(pdf, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        SymbolsToPdf(pdf, tracePtr, penPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveTraceToPdf --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
ActiveTraceToPdf(Blt_Pdf pdf, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->elemPtr->activePenPtr;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        ErrorBarsToPdf(pdf, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        ValuesToPdf(pdf, tracePtr, penPtr);
    }   
    if ((tracePtr->elemPtr->numActiveIndices < 0) && (penPtr->traceWidth > 0)) {
        PolylineToPdf(pdf, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        if (tracePtr->elemPtr->numActiveIndices >= 0) {
            /* Indicate that we only want to draw active symbols. */
            tracePtr->drawFlags |= ACTIVE_POINT;
        }
        SymbolsToPdf(pdf, tracePtr, penPtr);
        tracePtr->drawFlags &= ~ACTIVE_POINT;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToPdfProc --
 *
 *      Similar to the DrawLine procedure, prints PostScript related commands to
 *      form the connected line(s) representing the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
ActiveToPdfProc(Graph *graphPtr, Blt_Pdf pdf, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        ActiveTraceToPdf(pdf, tracePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NormalToPdfProc --
 *
 *      Similar to the DrawLine procedure, prints PostScript related commands to
 *      form the connected line(s) representing the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
NormalToPdfProc(Graph *graphPtr, Blt_Pdf pdf, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    if (((elemPtr->zAxisPtr != NULL) && (elemPtr->zAxisPtr->palette != NULL)) ||
        (elemPtr->brush != NULL) || (elemPtr->areaBg != NULL)) {
        AreaUnderCurveToPdf(pdf, elemPtr);
    }
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        TraceToPdf(pdf, tracePtr);
    }
}

/* SVG procedures */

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
SymbolInfoToSvg(Blt_Svg svg, LinePen *penPtr, int size)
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
 * SymbolToSvg --
 *
 *      Draw a single symbol centered at the given x,y screen coordinate
 *      with the given size.  This routine is called by the legend to
 *      display the symbol next to the element label.
 *
 *      This differs from the plural version below in that 
 *      1. Doesn't create a definition for the symbol and 
 *      2. Draws a sample line (trace attributes) under the symbols.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolToSvgProc(Blt_Svg svg, double x, double y, Pen *basePenPtr, int size) 
{
    LinePen *penPtr = (LinePen *)basePenPtr;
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
 * SymbolsToSvg --
 *
 *      Draw symbols centered at the given x,y screen coordinate based upon
 *      the element symbol type and size.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
SymbolsToSvg(Blt_Svg svg, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    int isize;
    Symbol *symbolPtr = &penPtr->symbol;
    int id;
    
    if (tracePtr->elemPtr->scaleSymbols) {
        isize = ScaleSymbol(tracePtr->elemPtr, symbolPtr->size);
    } else {
        isize = symbolPtr->size;
    }
    tracePtr->drawFlags |= KNOT;
    
    /* Define how to draw the symbol.  */
    id = SymbolInfoToSvg(svg, penPtr, isize);

    if (tracePtr->elemPtr->reqMaxSymbols > 0) {
        tracePtr->drawFlags |= SYMBOL;
    }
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


static void 
ErrorBarsToSvg(Blt_Svg svg, Trace *tracePtr, LinePen *penPtr)
{
    TraceSegment *s;

    Blt_Svg_Append(svg, "<!-- Start error bars -->\n");
    for (s = tracePtr->segments; s != NULL; s = s->next) {
        if (!DRAWN(tracePtr, s->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, s->index)) {
            continue;
        }
        Blt_Svg_XSetLineAttributes(svg, penPtr->traceColor,
                penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
        Blt_Svg_Line(svg, s->x1, s->y1, s->x2, s->y2);
    }
    Blt_Svg_Append(svg, "<!-- % End error bars -->\n");
}

static void
ValuesToSvg(Blt_Svg svg, Trace *tracePtr, LinePen *penPtr)
{
    TracePoint *p;
    const char *fmt;
    
    fmt = penPtr->valueFormat;
    if (fmt == NULL) {
        fmt = "%g";
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        double x, y;
        char string[TCL_DOUBLE_SPACE * 2 + 2];

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        x = tracePtr->elemPtr->x.values[p->index];
        y = tracePtr->elemPtr->y.values[p->index];
        if (penPtr->valueFlags == SHOW_X) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x); 
        } else if (penPtr->valueFlags == SHOW_Y) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, y); 
        } else if (penPtr->valueFlags == SHOW_BOTH) {
            Blt_FmtString(string, TCL_DOUBLE_SPACE, fmt, x);
            strcat(string, ",");
            Blt_FmtString(string + strlen(string), TCL_DOUBLE_SPACE, fmt, y);
        }
        Blt_Svg_DrawText(svg, string, &penPtr->valueStyle, x, y);
    }
}

static void
PolylineToSvg(Blt_Svg svg, Trace *tracePtr, LinePen *penPtr)
{
    Point2d *points;
    TracePoint *p;
    int count;

    Blt_Svg_XSetLineAttributes(svg, penPtr->traceColor,
        penPtr->traceWidth, &penPtr->traceDashes, CapButt, JoinMiter);
    points = Blt_AssertMalloc(tracePtr->numPoints * sizeof(Point2d));
    count = 0;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        points[count].x = p->x;
        points[count].y = p->y;
        count++;
    }
    Blt_Svg_Polyline(svg, count, points);
    Blt_Free(points);
}


/* 
 * AreaUnderCurveToSvg --
 *
 *      Draws the polygons under the traces.
 */
static void
AreaUnderCurveToSvg(Blt_Svg svg, LineElement *elemPtr)
{
    Blt_ChainLink link;
    Graph *graphPtr;

    graphPtr = Blt_Svg_GetClientData(svg);
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;
        Blt_Picture picture;
        double x, y;
        
        tracePtr = Blt_Chain_GetValue(link);
        if (tracePtr->numFillPts < 3) {
            continue;
        }
        picture = PolygonToPicture(graphPtr, elemPtr, tracePtr->numFillPts,
                                   tracePtr->fillPts, &x, &y);
        assert(picture != NULL);
        Blt_Picture_SetDisposalFlag(picture);
        Blt_Svg_Format(svg,
                       "<g transform=\"translate(%g,%g)\">\n",
                       x, y);
        Blt_Svg_DrawPicture(svg, picture);
        Blt_Svg_Append(svg, "</g>\n");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * TraceToSvg --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
TraceToSvg(Blt_Svg svg, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->penPtr;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        ErrorBarsToSvg(svg, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        ValuesToSvg(svg, tracePtr, penPtr);
    }   
    /* Polyline for the trace. */
    if (penPtr->traceWidth > 0) {
        PolylineToSvg(svg, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        SymbolsToSvg(svg, tracePtr, penPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveTraceToSvg --
 *
 *      Draws everything associated with the element's trace. This includes
 *      the polyline, line symbols, errorbars, polygon representing the
 *      area under the curve, and values.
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
ActiveTraceToSvg(Blt_Svg svg, Trace *tracePtr)
{
    LinePen *penPtr;

    /* Set the pen to use when drawing the trace.  */
    penPtr = tracePtr->elemPtr->activePenPtr;

    /* Draw error bars at original points. */
    if (tracePtr->numSegments > 0) {
        ErrorBarsToSvg(svg, tracePtr, penPtr);
    }
    /* Draw values at original points. */
    if (penPtr->valueFlags != SHOW_NONE) {
        ValuesToSvg(svg, tracePtr, penPtr);
    }   
    if ((tracePtr->elemPtr->numActiveIndices < 0) && (penPtr->traceWidth > 0)) {
        PolylineToSvg(svg, tracePtr, penPtr);
    }
    /* Draw symbols at original points. */
    if (penPtr->symbol.type != SYMBOL_NONE) {
        if (tracePtr->elemPtr->numActiveIndices >= 0) {
            /* Indicate that we only want to draw active symbols. */
            tracePtr->drawFlags |= ACTIVE_POINT;
        }
        SymbolsToSvg(svg, tracePtr, penPtr);
        tracePtr->drawFlags &= ~ACTIVE_POINT;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToSvgProc --
 *
 *      Similar to the DrawLine procedure, prints PostScript related commands to
 *      form the connected line(s) representing the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
ActiveToSvgProc(Graph *graphPtr, Blt_Svg svg, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        ActiveTraceToSvg(svg, tracePtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * NormalToSvgProc --
 *
 *      Similar to the DrawLine procedure, prints PostScript related commands to
 *      form the connected line(s) representing the element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript pen width, dashes, and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
NormalToSvgProc(Graph *graphPtr, Blt_Svg svg, Element *basePtr)
{
    LineElement *elemPtr = (LineElement *)basePtr;
    Blt_ChainLink link;

    if (((elemPtr->zAxisPtr != NULL) && (elemPtr->zAxisPtr->palette != NULL)) ||
        (elemPtr->brush != NULL) || (elemPtr->areaBg != NULL)) {
        AreaUnderCurveToSvg(svg, elemPtr);
    }
    for (link = Blt_Chain_FirstLink(elemPtr->traces); link != NULL;
        link = Blt_Chain_NextLink(link)) {
        Trace *tracePtr;

        tracePtr = Blt_Chain_GetValue(link);
        tracePtr->drawFlags = 0;
        TraceToSvg(svg, tracePtr);
    }
}

