/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrMarker.c --
 *
 * This module implements markers for the BLT graph widget.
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

#ifdef HAVE_CTYPE_H
  #include <ctype.h>
#endif  /* HAVE_CTYPE_H */

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#include "bltAlloc.h"
#include "bltMath.h"
#include "bltHash.h"
#include "bltChain.h"
#include "bltBind.h"
#include "bltOp.h"
#include "bltBg.h"
#include "bltPicture.h"
#include "bltPdf.h"
#include "bltPs.h"
#include "bltSvg.h"
#include "bltImage.h"
#include "bltBitmap.h"
#include "bltPainter.h"
#include "bltGraph.h"
#include "bltGrAxis.h"
#include "bltGrLegd.h"
#include "bltGrElem.h"

#define MAX_OUTLINE_POINTS      12

/* Map graph coordinates to normalized coordinates [0..1] */
#define NORMALIZE(A,x)  (((x) - (A)->tickRange.min) * (A)->tickRange.scale)
#define DEBUG 0

#define DEF_MARKER_ARROWS       "none"
#define DEF_MARKER_ARROWSHAPE   "8 10 3"
#define DEF_MARKER_ANCHOR       "center"
#define DEF_MARKER_ANGLE        "0.0"
#define DEF_MARKER_BACKGROUND   RGB_WHITE
#define DEF_MARKER_BITMAP       (char *)NULL
#define DEF_MARKER_CAP_STYLE    "butt"
#define DEF_MARKER_COORDS       (char *)NULL
#define DEF_MARKER_DASHES       (char *)NULL
#define DEF_MARKER_DASH_OFFSET  "0"
#define DEF_MARKER_ELEMENT      (char *)NULL
#define DEF_MARKER_FILL_COLOR   RGB_RED
#define DEF_MARKER_FONT         STD_FONT
#define DEF_MARKER_FOREGROUND   RGB_BLACK
#define DEF_MARKER_GAP_COLOR    RGB_PINK
#define DEF_MARKER_HEIGHT       "0"
#define DEF_MARKER_HIDE         "no"
#define DEF_MARKER_JOIN_STYLE   "miter"
#define DEF_MARKER_JUSTIFY      "left"
#define DEF_MARKER_LINE_WIDTH   "1"
#define DEF_MARKER_MAP_X        "x"
#define DEF_MARKER_MAP_Y        "y"
#define DEF_MARKER_NAME         (char *)NULL
#define DEF_MARKER_OUTLINE_COLOR RGB_BLACK
#define DEF_MARKER_PAD          "4"
#define DEF_MARKER_SCALE        "1.0"
#define DEF_MARKER_STATE        "normal"
#define DEF_MARKER_STIPPLE      (char *)NULL
#define DEF_MARKER_STIPPLE_COLOR    RGB_BLACK
#define DEF_MARKER_OFFDASH_COLOR   (char *)NULL
#define DEF_MARKER_TEXT         (char *)NULL
#define DEF_MARKER_UNDER        "no"
#define DEF_MARKER_WIDTH        "0"
#define DEF_MARKER_WINDOW       (char *)NULL
#define DEF_MARKER_XOR          "no"
#define DEF_MARKER_X_OFFSET     "0"
#define DEF_MARKER_Y_OFFSET     "0"

#define DEF_TEXT_TAGS           "Text all"
#define DEF_IMAGE_TAGS          "Image all"
#define DEF_OVAL_TAGS           "Oval all"
#define DEF_WINDOW_TAGS         "Window all"
#define DEF_POLYGON_TAGS        "Polygon all"
#define DEF_RECTANGLE_TAGS      "Rectangle all"
#define DEF_LINE_TAGS           "Line all"

static Blt_OptionParseProc ObjToArrows;
static Blt_OptionPrintProc ArrowsToObj;
static Blt_CustomOption arrowsOption = {
    ObjToArrows, ArrowsToObj, NULL, (ClientData)0
};

static Blt_OptionParseProc ObjToArrowShape;
static Blt_OptionPrintProc ArrowShapeToObj;
static Blt_CustomOption arrowShapeOption = {
    ObjToArrowShape, ArrowShapeToObj, NULL, (ClientData)0
};

static Blt_OptionParseProc ObjToCoords;
static Blt_OptionPrintProc CoordsToObj;
static Blt_OptionFreeProc CoordsFreeProc;
static Blt_CustomOption coordsOption = {
    ObjToCoords, CoordsToObj, CoordsFreeProc, (ClientData)0
};

static Blt_OptionParseProc ObjToPictImage;
static Blt_OptionPrintProc PictImageToObj;
static Blt_OptionFreeProc PictImageFreeProc;
static Blt_CustomOption pictImageOption = {
    ObjToPictImage, PictImageToObj, PictImageFreeProc, (ClientData)0
};

BLT_EXTERN Blt_CustomOption bltXAxisOption;
BLT_EXTERN Blt_CustomOption bltYAxisOption;

static Blt_OptionFreeProc FreeTagsProc;
static Blt_OptionParseProc ObjToTags;
static Blt_OptionPrintProc TagsToObj;
static Blt_CustomOption tagsOption = {
    ObjToTags, TagsToObj, FreeTagsProc, (ClientData)0
};

typedef Marker *(MarkerCreateProc)(void);
typedef void    (MarkerDrawProc)(Marker *markerPtr, Drawable drawable);
typedef void    (MarkerFreeProc)(Marker *markerPtr);
typedef int     (MarkerConfigProc)(Marker *markerPtr);
typedef void    (MarkerMapProc)(Marker *markerPtr);
typedef void    (MarkerToPostScriptProc)(Marker *markerPtr, Blt_Ps ps);
typedef void    (MarkerToPdfProc)(Marker *markerPtr, Blt_Pdf pdf);
typedef void    (MarkerToSvgProc)(Marker *markerPtr, Blt_Svg svg);
typedef int     (MarkerPointProc)(Marker *markerPtr, Point2d *samplePtr);
typedef int     (MarkerAreaProc)(Marker *markerPtr, Region2d *rgnPtr, 
                                   int enclosed);

typedef struct {
    Blt_ConfigSpec   *configSpecs;      /* Marker configuration
                                         * specifications */
    MarkerConfigProc *configProc;       /* Configuration routine. */
    MarkerDrawProc   *drawProc;         /* Drawing routine. */
    MarkerFreeProc   *freeProc;
    MarkerMapProc    *mapProc;
    MarkerPointProc  *pointProc;
    MarkerAreaProc   *regionProc;
    MarkerToPostScriptProc *psProc;
    MarkerToPdfProc  *pdfProc;
    MarkerToSvgProc  *svgProc;
}  MarkerClass;

/*
 * MarkerIterator --
 *
 *      Tabs may be tagged with strings.  A tab may have many tags.  The
 *      same tag may be used for many tabs.
 *      
 */
typedef enum { 
    ITER_SINGLE, ITER_ALL, ITER_TAG, 
} IteratorType;

typedef struct _MarkerIterator {
    Graph *graphPtr;                    /* Element that we're iterating
                                         * over. */
    IteratorType type;                  /* Type of iteration:
                                         * ITER_TAG      By item tag.
                                         * ITER_ALL      By every item.
                                         * ITER_SINGLE   Single item: either 
                                         *               tag or index.
                                         */

    Marker *startPtr;                   /* Starting item.  Starting point
                                         * of search, saved if iterator is
                                         * reused.  Used for ITER_ALL and
                                         * ITER_SINGLE searches. */
    Marker *endPtr;                     /* Ending item (inclusive). */
    Marker *nextPtr;                    /* Next item. */
    /* For tag-based searches. */
    const char *tagName;                /* If non-NULL, is the tag that we
                                         * are currently iterating over. */
    Blt_HashTable *tablePtr;            /* Pointer to tag hash table. */
    Blt_HashSearch cursor;              /* Search iterator for tag hash
                                         * table. */
    Blt_ChainLink link;
} MarkerIterator;


/*
 *---------------------------------------------------------------------------
 *
 * Marker --
 *
 *      Structure defining the generic marker.  In C++ parlance this would
 *      be the base class from which all markers are derived.
 *
 *      This structure corresponds with the specific types of markers.
 *      Don't change this structure without changing the individual marker
 *      structures of each type below.
 *
 * -------------------------------------------------------------------------- 
 */
struct _Marker {
    GraphObject obj;                       /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;
};

/*              fill                    outline 
 * Image        NA                      NA
 * Line         Dash off                solid of dash
 * Polygon      interior (stipple?)     outline (dashes?)
 * Rectangle    interior (stipple?)     outline (dashes?)
 * Text         background or empty.    text color.
 * Window       NA                      NA
 * Oval         interior (stipple?)     outline (dashes?)
 * 
 */

/*
 *---------------------------------------------------------------------------
 *
 * ImageMarker --
 *
 *      Reads a Tk image, converts it to a picture image.  The image
 *      may be scale or rotated.  Save polygon representing marker to
 *      use for point and area tests.
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                       /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker. */
    int numWorldPts;                    /* # of points in above array. */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                           position */
    int state;

    /* Image marker specific fields */

    XColor *fillColor;
    XColor *outlineColor;
    Tk_Image tkImage;                   /* Tk image to be displayed. */
    Tk_Anchor anchor;                   /* Indicates how to translate the
                                         * given marker position. */
    Point2d anchorPt;                   /* Translated anchor point.  */
    Point2d destAnchorPt;               /* Translated anchor point.  */
    float angle;                        /* Angle to rotate picture */

    int width, height;                  /* Dimensions of the possibly
                                         * scaled image. */
    Blt_Painter painter;
    Blt_Picture srcPict;                /* Source picture. */
    int pictX, pictY;                   /*  */
    Blt_Picture destPict;               /* Possibly rotated/scale/cropped
                                         * picture to be display. */
    float rotWidth, rotHeight;
    float x, y;
    GC gc;
    Point2d outlinePts[5];              /* Polygon representing the
                                         * background of the image. */
} ImageMarker;

static Blt_ConfigSpec imageConfigSpecs[] =
{
    {BLT_CONFIG_ANCHOR, "-anchor", "anchor", "Anchor", DEF_MARKER_ANCHOR, 
        Blt_Offset(ImageMarker, anchor), 0},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(ImageMarker, worldPts), BLT_CONFIG_NULL_OK, &coordsOption},
    {BLT_CONFIG_STRING, "-element", "element", "Element", DEF_MARKER_ELEMENT, 
        Blt_Offset(ImageMarker, elemName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fill", "fill", "Fill", (char *)NULL,
        Blt_Offset(ImageMarker, fillColor), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE,      
        Blt_Offset(ImageMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_CUSTOM, "-image", "image", "Image", (char *)NULL, 
        Blt_Offset(ImageMarker, srcPict), BLT_CONFIG_NULL_OK, &pictImageOption},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(ImageMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(ImageMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(ImageMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-outline", "outline", "Outline", DEF_MARKER_OUTLINE_COLOR,
        Blt_Offset(ImageMarker, outlineColor), 0},
    {BLT_CONFIG_FLOAT, "-rotate", "rotate", "Rotate", DEF_MARKER_ANGLE, 
        Blt_Offset(ImageMarker, angle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(ImageMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_IMAGE_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(ImageMarker, drawUnder), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(ImageMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(ImageMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc         ConfigureImageMarkerProc;
static MarkerCreateProc         CreateImageMarkerProc;
static MarkerDrawProc           DrawImageMarkerProc;
static MarkerFreeProc           FreeImageMarkerProc;
static MarkerMapProc            MapImageMarkerProc;
static MarkerPointProc          PointInImageMarkerProc;
static MarkerToPostScriptProc   ImageMarkerToPostScriptProc;
static MarkerToPdfProc          ImageMarkerToPdfProc;
static MarkerToSvgProc          ImageMarkerToSvgProc;
static MarkerAreaProc           AreaInImageMarkerProc;

static MarkerClass imageMarkerClass = {
    imageConfigSpecs,
    ConfigureImageMarkerProc,
    DrawImageMarkerProc,
    FreeImageMarkerProc,
    MapImageMarkerProc,
    PointInImageMarkerProc,
    AreaInImageMarkerProc,
    ImageMarkerToPostScriptProc,
    ImageMarkerToPdfProc,
    ImageMarkerToSvgProc,
};

/*
 *---------------------------------------------------------------------------
 *
 * LineMarker --
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                    /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker. */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;

    /* Line marker specific fields */
    unsigned int arrowFlags;         

    XColor *fillColor;
    XColor *outlineColor;               /* Foreground and background
                                         * colors */
    int lineWidth;                      /* Line width. */
    int capStyle;                       /* Cap style. */
    int joinStyle;                      /* Join style.*/
    Blt_Dashes dashes;                  /* Dash list values (max 11) */
    GC gc;                              /* Private graphic context */
    Segment2d *segments;                /* Malloc'ed array of points.
                                         * Represents individual line
                                         * segments (2 points per segment)
                                         * comprising the mapped line.  The
                                         * segments may not necessarily be
                                         * connected after clipping. */
    int numSegments;                    /* # segments in the above array. */
    int xor;
    GC xorGC;
    GC arrowGC;                         /* Graphics context for drawing
                                         * arrowheads. */
    Point2d firstArrow[6];              /* Polygon for arrowhead drawn for
                                         * the first coordinate in the line
                                         * marker. */
    Point2d lastArrow[6];               /* Polygon for arrowhead drawn for
                                         * the last coordinate in the line
                                         * marker. */
    float arrowShapeA;                  /* Distance from tip of arrowhead 
                                         * to center. */
    float arrowShapeB;                  /* Distance from tip of arrowhead
                                         * to trailing point, measured
                                         * along shaft. */
    float arrowShapeC;                  /* Distance of trailing points from
                                         * outside edge of shaft. */
    int fastRedraw;
} LineMarker;

#define ARROWS_NONE  (0)
#define ARROWS_FIRST (1<<28)
#define ARROWS_LAST  (1<<29)
#define ARROWS_BOTH  (ARROWS_FIRST|ARROWS_LAST)
#define ARROWS_MASK  (ARROWS_FIRST|ARROWS_LAST)

static Blt_ConfigSpec lineConfigSpecs[] =
{
    {BLT_CONFIG_CUSTOM, "-arrows", "arrows", "Arrows", DEF_MARKER_ARROWS, 
        Blt_Offset(LineMarker, arrowFlags), BLT_CONFIG_DONT_SET_DEFAULT,
        &arrowsOption},
    {BLT_CONFIG_CUSTOM, "-arrowshape", "arrowShape", "ArrowShape",
        DEF_MARKER_ARROWSHAPE, 0, BLT_CONFIG_DONT_SET_DEFAULT,
        &arrowShapeOption},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CAP_STYLE, "-cap", "cap", "Cap", DEF_MARKER_CAP_STYLE, 
        Blt_Offset(LineMarker, capStyle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(LineMarker, worldPts), BLT_CONFIG_NULL_OK, &coordsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_MARKER_DASHES, 
        Blt_Offset(LineMarker, dashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_NNEG, "-dashoffset", "dashOffset", "DashOffset",
        DEF_MARKER_DASH_OFFSET, Blt_Offset(LineMarker, dashes.offset),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STRING, "-element", "element", "Element", DEF_MARKER_ELEMENT, 
        Blt_Offset(LineMarker, elemName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fill", "fill", "Fill", DEF_MARKER_FILL_COLOR, 
        Blt_Offset(LineMarker, fillColor), 0},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE, 
        Blt_Offset(LineMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_JOIN_STYLE, "-join", "join", "Join", DEF_MARKER_JOIN_STYLE, 
        Blt_Offset(LineMarker, joinStyle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_MARKER_LINE_WIDTH, Blt_Offset(LineMarker, lineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(LineMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(LineMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(LineMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-outline", "outline", "Outline",
        DEF_MARKER_OUTLINE_COLOR, Blt_Offset(LineMarker, outlineColor),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(LineMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_LINE_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(LineMarker, drawUnder), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(LineMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BOOLEAN, "-xor", "xor", "Xor", DEF_MARKER_XOR, 
        Blt_Offset(LineMarker, xor), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(LineMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc ConfigureLineMarkerProc;
static MarkerCreateProc CreateLineMarkerProc;
static MarkerDrawProc DrawLineMarkerProc;
static MarkerFreeProc FreeLineMarkerProc;
static MarkerMapProc MapLineMarkerProc;
static MarkerPointProc PointInLineMarkerProc;
static MarkerToPostScriptProc LineMarkerToPostScriptProc;
static MarkerToPdfProc LineMarkerToPdfProc;
static MarkerToSvgProc LineMarkerToSvgProc;
static MarkerAreaProc AreaInLineMarkerProc;

static MarkerClass lineMarkerClass = {
    lineConfigSpecs,
    ConfigureLineMarkerProc,
    DrawLineMarkerProc,
    FreeLineMarkerProc,
    MapLineMarkerProc,
    PointInLineMarkerProc,
    AreaInLineMarkerProc,
    LineMarkerToPostScriptProc,
    LineMarkerToPdfProc,
    LineMarkerToSvgProc,
};

/*
 *---------------------------------------------------------------------------
 *
 * OvalMarker --
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                    /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker. */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;

    /* Oval marker specific fields */
    XColor *outlineColor;
    XColor *offDashColor;
    XColor *fillColor;
    XColor *stippleColor;
    Pixmap stipple;                     /* Stipple pattern to fill the
                                         * oval. */
    int lineWidth;                      /* Width of oval outline. */
    int joinStyle;
    Blt_Dashes dashes;                  /* List of dash values.  Indicates
                                         * how to draw the dashed line.  If
                                         * no dash values are provided, or
                                         * the first value is zero, then
                                         * the line is drawn solid. */
    GC outlineGC;                       /* Graphics context to draw the
                                         * outline of the oval. */
    GC fillGC;                          /* Graphics context to draw the
                                         * filled oval. */
    GC stippleGC;                       /* Graphics context to draw the
                                         * filled oval. */
    Point2d corner1;
    Point2d corner2;
    
    Point2d fillPts[2];                 /* Array of points used
                                         * to draw the filled
                                         * oval. These points may form a
                                         * degenerate oval after
                                         * clipping. */
    Segment2d outlineSegments[4];       /* Array of points.  Represents
                                         * individual line segments (2
                                         * points per segment) comprising
                                         * the outline of the oval.
                                         * The segments may not necessarily
                                         * be closed or connected after
                                         * clipping. */
    int numOutlineSegments;
    int xor;
    GC xorGC;
    int fastRedraw;
} OvalMarker;

static Blt_ConfigSpec ovalConfigSpecs[] =
{
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(OvalMarker, worldPts), BLT_CONFIG_NULL_OK,
        &coordsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_MARKER_DASHES, 
        Blt_Offset(OvalMarker, dashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_NNEG, "-dashoffset", "dashOffset", "DashOffset",
        DEF_MARKER_DASH_OFFSET, Blt_Offset(OvalMarker, dashes.offset),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STRING, "-element", "element", "Element", DEF_MARKER_ELEMENT, 
        Blt_Offset(OvalMarker, elemName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fill", "fill", "Fill", DEF_MARKER_FILL_COLOR, 
        Blt_Offset(OvalMarker, fillColor), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE, 
        Blt_Offset(OvalMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_JOIN_STYLE, "-join", "join", "Join", DEF_MARKER_JOIN_STYLE, 
        Blt_Offset(OvalMarker, joinStyle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_MARKER_LINE_WIDTH, Blt_Offset(OvalMarker, lineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(OvalMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(OvalMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(OvalMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-outline", "outline", "Outline", 
        DEF_MARKER_OUTLINE_COLOR, Blt_Offset(OvalMarker, outlineColor),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(OvalMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMAP, "-stipple", "stipple", "Stipple", DEF_MARKER_STIPPLE, 
        Blt_Offset(OvalMarker, stipple), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-stipplecolor", "stippleColor", "StippleColor",
        DEF_MARKER_STIPPLE_COLOR, Blt_Offset(OvalMarker, stippleColor), 0},
    {BLT_CONFIG_COLOR, "-offdashcolor", "offDashColor", "OffDashColor",
        DEF_MARKER_OFFDASH_COLOR, Blt_Offset(OvalMarker, offDashColor),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_OVAL_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(OvalMarker, drawUnder), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(OvalMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BOOLEAN, "-xor", "xor", "Xor", DEF_MARKER_XOR, 
        Blt_Offset(OvalMarker, xor), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(OvalMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc ConfigureOvalMarkerProc;
static MarkerCreateProc CreateOvalMarkerProc;
static MarkerDrawProc DrawOvalMarkerProc;
static MarkerFreeProc FreeOvalMarkerProc;
static MarkerMapProc MapOvalMarkerProc;
static MarkerPointProc PointInOvalMarkerProc;
static MarkerToPostScriptProc OvalMarkerToPostScriptProc;
static MarkerToPdfProc OvalMarkerToPdfProc;
static MarkerToSvgProc OvalMarkerToSvgProc;
static MarkerAreaProc AreaInOvalMarkerProc;

static MarkerClass ovalMarkerClass = {
    ovalConfigSpecs,
    ConfigureOvalMarkerProc,
    DrawOvalMarkerProc,
    FreeOvalMarkerProc,
    MapOvalMarkerProc,
    PointInOvalMarkerProc,
    AreaInOvalMarkerProc,
    OvalMarkerToPostScriptProc,
    OvalMarkerToPdfProc,
    OvalMarkerToSvgProc,
};

/*
 *---------------------------------------------------------------------------
 *
 * PolygonMarker --
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                    /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker. */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;

    /* Polygon marker specific fields */
    Point2d *screenPts;                 /* Array of points representing the
                                         * polygon in screen
                                         * coordinates. It's not used for
                                         * drawing, but to generate the
                                         * outlinePts and fillPts arrays
                                         * that are the coordinates of the
                                         * possibly clipped outline and
                                         * filled polygon. */
    XColor *fillColor;
    XColor *outlineColor;
    XColor *offDashColor;
    XColor *stippleColor;
    Pixmap stipple;                     /* Stipple pattern to fill the
                                         * polygon. */
    int lineWidth;                      /* Width of polygon outline. */
    int joinStyle;
    Blt_Dashes dashes;                  /* List of dash values.  Indicates
                                         * how to draw the dashed line.  If
                                         * no dash values are provided, or
                                         * the first value is zero, then
                                         * the line is drawn solid. */
    GC outlineGC;                       /* Graphics context to draw the
                                         * outline of the polygon. */
    GC fillGC;                          /* Graphics context to draw the
                                         * filled polygon. */
    GC stippleGC;                       /* Graphics context to draw the
                                         * stipple filled polygon. */
    Point2d *fillPts;                   /* Malloc'ed array of points used
                                         * to draw the filled
                                         * polygon. These points may form a
                                         * degenerate polygon after
                                         * clipping. */
    int numFillPts;                     /* # points in the above array. */
    Segment2d *outlineSegments;         /* Malloc'ed array of segments.
                                         * Represents individual line
                                         * segments (2 points per segment)
                                         * comprising the outline of the
                                         * polygon.  The segments may not
                                         * necessarily be closed or
                                         * connected after clipping. */
    int numOutlineSegments;             /* # segments in the above array. */
    int xor;
    int xorGC;
    int fastRedraw;
} PolygonMarker;

static Blt_ConfigSpec polygonConfigSpecs[] =
{
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(PolygonMarker, worldPts), BLT_CONFIG_NULL_OK, &coordsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_MARKER_DASHES, 
        Blt_Offset(PolygonMarker, dashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_NNEG, "-dashoffset", "dashOffset", "DashOffset",
        DEF_MARKER_DASH_OFFSET, Blt_Offset(PolygonMarker, dashes.offset),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STRING, "-element", "element", "Element", DEF_MARKER_ELEMENT, 
        Blt_Offset(PolygonMarker, elemName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fill", "fill", "Fill", DEF_MARKER_FILL_COLOR, 
        Blt_Offset(PolygonMarker, fillColor), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE, 
        Blt_Offset(PolygonMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_JOIN_STYLE, "-join", "join", "Join", DEF_MARKER_JOIN_STYLE, 
        Blt_Offset(PolygonMarker, joinStyle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_MARKER_LINE_WIDTH, Blt_Offset(PolygonMarker, lineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(PolygonMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(PolygonMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(PolygonMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-outline", "outline", "Outline", 
        DEF_MARKER_OUTLINE_COLOR, Blt_Offset(PolygonMarker, outlineColor),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(PolygonMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMAP, "-stipple", "stipple", "Stipple", DEF_MARKER_STIPPLE, 
        Blt_Offset(PolygonMarker, stipple), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-stipplecolor", "stippleColor", "StippleColor",
        DEF_MARKER_STIPPLE_COLOR, Blt_Offset(PolygonMarker, stippleColor), 0},
    {BLT_CONFIG_COLOR, "-offdashcolor", "offDashColor", "OffDashColor",
        DEF_MARKER_OFFDASH_COLOR, Blt_Offset(PolygonMarker, offDashColor),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_POLYGON_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(PolygonMarker, drawUnder), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(PolygonMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BOOLEAN, "-xor", "xor", "Xor", DEF_MARKER_XOR, 
        Blt_Offset(PolygonMarker, xor), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(PolygonMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc ConfigurePolygonMarkerProc;
static MarkerCreateProc CreatePolygonMarkerProc;
static MarkerDrawProc DrawPolygonMarkerProc;
static MarkerFreeProc FreePolygonMarkerProc;
static MarkerMapProc MapPolygonMarkerProc;
static MarkerPointProc PointInPolygonMarkerProc;
static MarkerToPostScriptProc PolygonMarkerToPostScriptProc;
static MarkerToPdfProc PolygonMarkerToPdfProc;
static MarkerToSvgProc PolygonMarkerToSvgProc;
static MarkerAreaProc AreaInPolygonMarkerProc;

static MarkerClass polygonMarkerClass = {
    polygonConfigSpecs,
    ConfigurePolygonMarkerProc,
    DrawPolygonMarkerProc,
    FreePolygonMarkerProc,
    MapPolygonMarkerProc,
    PointInPolygonMarkerProc,
    AreaInPolygonMarkerProc,
    PolygonMarkerToPostScriptProc,
    PolygonMarkerToPdfProc,
    PolygonMarkerToSvgProc,
};

/*
 *---------------------------------------------------------------------------
 *
 * RectangleMarker --
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                    /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker. */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;

    /* Rectangle marker specific fields */
    XColor *outlineColor;
    XColor *offDashColor;
    XColor *fillColor;
    XColor *stippleColor;
    Pixmap stipple;                     /* Stipple pattern to fill the
                                         * rectangle. */
    int lineWidth;                      /* Width of rectangle outline. */
    int joinStyle;
    Blt_Dashes dashes;                  /* List of dash values.  Indicates
                                         * how to draw the dashed line.  If
                                         * no dash values are provided, or
                                         * the first value is zero, then
                                         * the line is drawn solid. */
    GC outlineGC;                       /* Graphics context to draw the
                                         * outline of the rectangle. */
    GC fillGC;                          /* Graphics context to draw the
                                         * filled rectangle. */
    GC stippleGC;                       /* Graphics context to draw the
                                         * filled rectangle. */
    Point2d corner1;
    Point2d corner2;
    
    Point2d fillPts[2];                 /* Array of points used
                                         * to draw the filled
                                         * rectangle. These points may form a
                                         * degenerate rectangle after
                                         * clipping. */
    Segment2d outlineSegments[4];       /* Array of points.  Represents
                                         * individual line segments (2
                                         * points per segment) comprising
                                         * the outline of the rectangle.
                                         * The segments may not necessarily
                                         * be closed or connected after
                                         * clipping. */
    int numOutlineSegments;
    int xor;
    GC xorGC;
    int fastRedraw;
} RectangleMarker;

static Blt_ConfigSpec rectangleConfigSpecs[] =
{
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(RectangleMarker, worldPts), BLT_CONFIG_NULL_OK,
        &coordsOption},
    {BLT_CONFIG_DASHES, "-dashes", "dashes", "Dashes", DEF_MARKER_DASHES, 
        Blt_Offset(RectangleMarker, dashes), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_NNEG, "-dashoffset", "dashOffset", "DashOffset",
        DEF_MARKER_DASH_OFFSET, Blt_Offset(RectangleMarker, dashes.offset),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STRING, "-element", "element", "Element", DEF_MARKER_ELEMENT, 
        Blt_Offset(RectangleMarker, elemName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fill", "fill", "Fill", DEF_MARKER_FILL_COLOR, 
        Blt_Offset(RectangleMarker, fillColor), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE, 
        Blt_Offset(RectangleMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_JOIN_STYLE, "-join", "join", "Join", DEF_MARKER_JOIN_STYLE, 
        Blt_Offset(RectangleMarker, joinStyle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_NNEG, "-linewidth", "lineWidth", "LineWidth",
        DEF_MARKER_LINE_WIDTH, Blt_Offset(RectangleMarker, lineWidth),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(RectangleMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(RectangleMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(RectangleMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-outline", "outline", "Outline", 
        DEF_MARKER_OUTLINE_COLOR, Blt_Offset(RectangleMarker, outlineColor),
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(RectangleMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMAP, "-stipple", "stipple", "Stipple", DEF_MARKER_STIPPLE, 
        Blt_Offset(RectangleMarker, stipple), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-stipplecolor", "stippleColor", "StippleColor",
        DEF_MARKER_STIPPLE_COLOR, Blt_Offset(RectangleMarker, stippleColor), 0},
    {BLT_CONFIG_COLOR, "-offdashcolor", "offDashColor", "OffDashColor",
        DEF_MARKER_OFFDASH_COLOR, Blt_Offset(RectangleMarker, offDashColor),
        BLT_CONFIG_NULL_OK | BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_RECTANGLE_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(RectangleMarker, drawUnder), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(RectangleMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BOOLEAN, "-xor", "xor", "Xor", DEF_MARKER_XOR, 
        Blt_Offset(RectangleMarker, xor), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(RectangleMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc ConfigureRectangleMarkerProc;
static MarkerCreateProc CreateRectangleMarkerProc;
static MarkerDrawProc DrawRectangleMarkerProc;
static MarkerFreeProc FreeRectangleMarkerProc;
static MarkerMapProc MapRectangleMarkerProc;
static MarkerPointProc PointInRectangleMarkerProc;
static MarkerToPostScriptProc RectangleMarkerToPostScriptProc;
static MarkerToPdfProc RectangleMarkerToPdfProc;
static MarkerToSvgProc RectangleMarkerToSvgProc;
static MarkerAreaProc AreaInRectangleMarkerProc;

static MarkerClass rectangleMarkerClass = {
    rectangleConfigSpecs,
    ConfigureRectangleMarkerProc,
    DrawRectangleMarkerProc,
    FreeRectangleMarkerProc,
    MapRectangleMarkerProc,
    PointInRectangleMarkerProc,
    AreaInRectangleMarkerProc,
    RectangleMarkerToPostScriptProc,
    RectangleMarkerToPdfProc,
    RectangleMarkerToSvgProc,
};


/*
 *---------------------------------------------------------------------------
 *
 * TextMarker --
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                    /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker. */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;

    /* Text marker specific fields */
#ifdef notdef
    const char *textVarName;            /* Name of variable (malloc'ed) or
                                         * NULL. If non-NULL, graph
                                         * displays the contents of this
                                         * variable. */
#endif
    const char *string;                 /* Text string to be display.  The
                                         * string make contain newlines. */
    Tk_Anchor anchor;                   /* Indicates how to translate the
                                         * given marker position. */
    Point2d anchorPt;                   /* Translated anchor point. */
    int width, height;                  /* Dimension of bounding box. */
    TextStyle style;                    /* Text attributes (font, fg, anchor,
                                         * etc) */
    Point2d outlinePts[5];
    XColor *fillColor;
    GC fillGC;
} TextMarker;


static Blt_ConfigSpec textConfigSpecs[] =
{
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_ANCHOR, "-anchor", "anchor", "Anchor", DEF_MARKER_ANCHOR, 
        Blt_Offset(TextMarker, anchor), 0},
    {BLT_CONFIG_COLOR, "-background", "background", "MarkerBackground",
        (char *)NULL, Blt_Offset(TextMarker, fillColor), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-bg", "background"},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(TextMarker, worldPts), BLT_CONFIG_NULL_OK, 
        &coordsOption},
    {BLT_CONFIG_STRING, "-element", "element", "Element",
        DEF_MARKER_ELEMENT, Blt_Offset(TextMarker, elemName), 
        BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-fg", "foreground"},
    {BLT_CONFIG_SYNONYM, "-fill", "background"},
    {BLT_CONFIG_FONT, "-font", "font", "Font",  DEF_MARKER_FONT, 
        Blt_Offset(TextMarker, style.font), 0},
    {BLT_CONFIG_COLOR, "-foreground", "foreground", "Foreground",
        DEF_MARKER_FOREGROUND, Blt_Offset(TextMarker, style.color), 0},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE, 
        Blt_Offset(TextMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT, 
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_JUSTIFY, "-justify", "justify", "Justify",
        DEF_MARKER_JUSTIFY, Blt_Offset(TextMarker, style.justify),
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(TextMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(TextMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(TextMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_SYNONYM, "-outline", "foreground"},
    {BLT_CONFIG_PAD, "-padx", "padX", "PadX", DEF_MARKER_PAD, 
        Blt_Offset(TextMarker, style.padX), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PAD, "-pady", "padY", "PadY", DEF_MARKER_PAD, 
        Blt_Offset(TextMarker, style.padY), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_FLOAT, "-rotate", "rotate", "Rotate", DEF_MARKER_ANGLE, 
        Blt_Offset(TextMarker, style.angle), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(TextMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_TEXT_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_STRING, "-text", "text", "Text", DEF_MARKER_TEXT, 
        Blt_Offset(TextMarker, string), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(TextMarker, drawUnder), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(TextMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(TextMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc ConfigureTextMarkerProc;
static MarkerCreateProc CreateTextMarkerProc;
static MarkerDrawProc DrawTextMarkerProc;
static MarkerFreeProc FreeTextMarkerProc;
static MarkerMapProc MapTextMarkerProc;
static MarkerPointProc PointInTextMarkerProc;
static MarkerToPostScriptProc TextMarkerToPostScriptProc;
static MarkerToPdfProc TextMarkerToPdfProc;
static MarkerToSvgProc TextMarkerToSvgProc;
static MarkerAreaProc AreaInTextMarkerProc;

static MarkerClass textMarkerClass = {
    textConfigSpecs,
    ConfigureTextMarkerProc,
    DrawTextMarkerProc,
    FreeTextMarkerProc,
    MapTextMarkerProc,
    PointInTextMarkerProc,
    AreaInTextMarkerProc,
    TextMarkerToPostScriptProc,
    TextMarkerToPdfProc,
    TextMarkerToSvgProc
};

/*
 *---------------------------------------------------------------------------
 *
 * WindowMarker --
 *
 *---------------------------------------------------------------------------
 */
typedef struct {
    GraphObject obj;                    /* Must be first field in
                                         * marker. */
    MarkerClass *classPtr;
    Blt_HashEntry *hashPtr;
    Blt_ChainLink link;
    const char *elemName;               /* Element associated with
                                         * marker. Let's you link a marker
                                         * to an element. The marker is
                                         * drawn only if the element is
                                         * also visible. */
    Axis2d axes;
    Point2d *worldPts;                  /* Coordinate array to position
                                         * marker */
    int numWorldPts;                    /* # of points in above array */
    int drawUnder;                      /* If non-zero, draw the marker
                                         * underneath any elements. This
                                         * can be a performance penalty
                                         * because the graph must be redraw
                                         * entirely each time the marker is
                                         * redrawn. */
    int offScreen;                      /* Indicates if the marker is
                                         * totally clipped by the plotting
                                         * area. */
    unsigned int flags;         
    int xOffset, yOffset;               /* Pixel offset from graph
                                         * position */
    int state;

    /* Window marker specific fields */
    const char *childName;              /* Name of child widget. */
    Tk_Window child;                    /* Window to display. */
    int reqWidth, reqHeight;            /* If non-zero, this overrides the
                                         * size requested by the child
                                         * widget. */
    Tk_Anchor anchor;                   /* Indicates how to translate the
                                         * given marker position. */
    Point2d anchorPt;                   /* Translated anchor point. */
    int width, height;                  /* Current size of the child
                                         * window. */

    XColor *fillColor;
} WindowMarker;

static Blt_ConfigSpec windowConfigSpecs[] =
{
    {BLT_CONFIG_ANCHOR, "-anchor", "anchor", "Anchor", DEF_MARKER_ANCHOR, 
        Blt_Offset(WindowMarker, anchor), 0},
    {BLT_CONFIG_SYNONYM, "-bindtags", "tags"},
    {BLT_CONFIG_CUSTOM, "-coords", "coords", "Coords", DEF_MARKER_COORDS, 
        Blt_Offset(WindowMarker, worldPts), BLT_CONFIG_NULL_OK, 
        &coordsOption},
    {BLT_CONFIG_STRING, "-element", "element", "Element", DEF_MARKER_ELEMENT, 
        Blt_Offset(WindowMarker, elemName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_COLOR, "-fill", "fill", "Fill", (char *)NULL, 
        Blt_Offset(WindowMarker, fillColor), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS_POS, "-height", "height", "Height", DEF_MARKER_HEIGHT, 
        Blt_Offset(WindowMarker, reqHeight), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_BITMASK, "-hide", "hide", "Hide", DEF_MARKER_HIDE, 
        Blt_Offset(WindowMarker, flags), BLT_CONFIG_DONT_SET_DEFAULT,
        (Blt_CustomOption *)HIDDEN},
    {BLT_CONFIG_CUSTOM, "-mapx", "mapX", "MapX", DEF_MARKER_MAP_X, 
        Blt_Offset(WindowMarker, axes.x), 0, &bltXAxisOption},
    {BLT_CONFIG_CUSTOM, "-mapy", "mapY", "MapY", DEF_MARKER_MAP_Y, 
        Blt_Offset(WindowMarker, axes.y), 0, &bltYAxisOption},
    {BLT_CONFIG_STRING, "-name", (char *)NULL, (char *)NULL, DEF_MARKER_NAME, 
        Blt_Offset(WindowMarker, obj.name), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_STATE, "-state", "state", "State", DEF_MARKER_STATE, 
        Blt_Offset(WindowMarker, state), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_CUSTOM, "-tags", "tags", "Tags", DEF_WINDOW_TAGS, 0,
        BLT_CONFIG_NULL_OK, &tagsOption},
    {BLT_CONFIG_BOOLEAN, "-under", "under", "Under", DEF_MARKER_UNDER, 
        Blt_Offset(WindowMarker, drawUnder), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS_POS, "-width", "width", "Width", DEF_MARKER_WIDTH, 
        Blt_Offset(WindowMarker, reqWidth), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_STRING, "-window", "window", "Window", DEF_MARKER_WINDOW, 
        Blt_Offset(WindowMarker, childName), BLT_CONFIG_NULL_OK},
    {BLT_CONFIG_PIXELS, "-xoffset", "xOffset", "XOffset", DEF_MARKER_X_OFFSET, 
        Blt_Offset(WindowMarker, xOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_PIXELS, "-yoffset", "yOffset", "YOffset", DEF_MARKER_Y_OFFSET, 
        Blt_Offset(WindowMarker, yOffset), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};

static MarkerConfigProc ConfigureWindowMarkerProc;
static MarkerCreateProc CreateWindowMarkerProc;
static MarkerDrawProc DrawWindowMarkerProc;
static MarkerFreeProc FreeWindowMarkerProc;
static MarkerMapProc MapWindowMarkerProc;
static MarkerPointProc PointInWindowMarkerProc;
static MarkerToPostScriptProc WindowMarkerToPostScriptProc;
static MarkerToPdfProc WindowMarkerToPdfProc;
static MarkerToSvgProc WindowMarkerToSvgProc;
static MarkerAreaProc AreaInWindowMarkerProc;

static MarkerClass windowMarkerClass = {
    windowConfigSpecs,
    ConfigureWindowMarkerProc,
    DrawWindowMarkerProc,
    FreeWindowMarkerProc,
    MapWindowMarkerProc,
    PointInWindowMarkerProc,
    AreaInWindowMarkerProc,
    WindowMarkerToPostScriptProc,
    WindowMarkerToPdfProc,
    WindowMarkerToSvgProc,
};

static Tk_ImageChangedProc ImageChangedProc;
static Tcl_FreeProc FreeMarker;

#define SWAP(a,b)       { double tmp; tmp = a, a = b, b = tmp; }


/*
 *---------------------------------------------------------------------------
 *
 * NextTaggedMarker --
 *
 *      Returns the next marker derived from the given tag.
 *
 * Results:
 *      Returns the pointer to the next marker in the iterator.  If no more
 *      markers are available, then NULL is returned.
 *
 *---------------------------------------------------------------------------
 */
static Marker *
NextTaggedMarker(MarkerIterator *iterPtr)
{
    switch (iterPtr->type) {
    case ITER_TAG:
        if (iterPtr->link != NULL) {
            Marker *markerPtr;
            
            markerPtr = Blt_Chain_GetValue(iterPtr->link);
            iterPtr->link = Blt_Chain_NextLink(iterPtr->link);
            return markerPtr;
        }
        break;

    case ITER_ALL:
        {
            Blt_HashEntry *hPtr;
            
            hPtr = Blt_NextHashEntry(&iterPtr->cursor); 
            if (hPtr != NULL) {
                return Blt_GetHashValue(hPtr);
            }
            break;
        }

    default:
        break;
    }   
    return NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * FirstTaggedMarker --
 *
 *      Returns the first isoline derived from the given tag.
 *
 * Results:
 *      Returns the first isoline in the sequence.  If no more isolines are in
 *      the list, then NULL is returned.
 *
 *---------------------------------------------------------------------------
 */
static Marker *
FirstTaggedMarker(MarkerIterator *iterPtr)
{
    switch (iterPtr->type) {
    case ITER_TAG:
        if (iterPtr->link != NULL) {
            Marker *markerPtr;
            
            markerPtr = Blt_Chain_GetValue(iterPtr->link);
            iterPtr->link = Blt_Chain_NextLink(iterPtr->link);
            return markerPtr;
        }
        break;
    case ITER_ALL:
        {
            Blt_HashEntry *hPtr;
            
            hPtr = Blt_FirstHashEntry(iterPtr->tablePtr, &iterPtr->cursor);
            if (hPtr != NULL) {
                return Blt_GetHashValue(hPtr);
            }
        }
        break;

    case ITER_SINGLE:
        return iterPtr->startPtr;
    } 
    return NULL;
}

static int
GetMarkerFromObj(Tcl_Interp *interp, Graph *graphPtr, Tcl_Obj *objPtr,
                 Marker **markerPtrPtr)
{
    Blt_HashEntry *hPtr;
    const char *string;

    string = Tcl_GetString(objPtr);
    hPtr = Blt_FindHashEntry(&graphPtr->markers.nameTable, string);
    if (hPtr != NULL) {
        *markerPtrPtr = Blt_GetHashValue(hPtr);
        return TCL_OK;
    }
    if (interp != NULL) {
        Tcl_AppendResult(interp, "can't find marker \"", string, 
             "\" in \"", Tk_PathName(graphPtr->tkwin), (char *)NULL);
    }
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetMarkerIterator --
 *
 *      Converts a string representing a tab index into an tab pointer.  The
 *      index may be in one of the following forms:
 *
 *       "all"          All isolines.
 *       name           Name of the isoline.
 *       tag            Tag associated with isolines.
 *
 *---------------------------------------------------------------------------
 */
static int
GetMarkerIterator(Tcl_Interp *interp, Graph *graphPtr, Tcl_Obj *objPtr,
                  MarkerIterator *iterPtr)
{
    Marker *markerPtr;
    Blt_Chain chain;
    const char *string;
    char c;
    int numBytes, length;

    iterPtr->type = ITER_SINGLE;
    iterPtr->tagName = Tcl_GetStringFromObj(objPtr, &numBytes);
    iterPtr->link = NULL;
    iterPtr->nextPtr = NULL;
    iterPtr->startPtr = iterPtr->endPtr = NULL;

    string = Tcl_GetStringFromObj(objPtr, &length);
    c = string[0];
    if ((c == 'a') && (strcmp(iterPtr->tagName, "all") == 0)) {
        iterPtr->type  = ITER_ALL;
        iterPtr->tablePtr = &graphPtr->markers.nameTable;
    } else if (GetMarkerFromObj(NULL, graphPtr, objPtr, &markerPtr) == TCL_OK) {
        iterPtr->startPtr = iterPtr->endPtr = markerPtr;
        iterPtr->type = ITER_SINGLE;
    } else if ((chain = Blt_Tags_GetItemList(&graphPtr->markers.tags, string)) 
               != NULL) {
        iterPtr->tagName = string;
        iterPtr->link = Blt_Chain_FirstLink(chain);
        iterPtr->type = ITER_TAG;
    } else {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "can't find marker name or tag \"", 
                string, "\" in \"", Tk_PathName(graphPtr->tkwin), 
                "\"", (char *)NULL);
        }
        return TCL_ERROR;
    }   
    return TCL_OK;
}



static int
RenameMarker(Graph *graphPtr, Marker *markerPtr, const char *oldName, 
             const char *newName)
{
    int isNew;
    Blt_HashEntry *hPtr;

    /* Rename the marker only if no marker already exists by that name */
    hPtr = Blt_CreateHashEntry(&graphPtr->markers.nameTable, newName, &isNew);
    if (!isNew) {
        Tcl_AppendResult(graphPtr->interp, "can't rename marker: \"", newName,
            "\" already exists", (char *)NULL);
        return TCL_ERROR;
    }
    markerPtr->obj.name = Blt_AssertStrdup(newName);
    markerPtr->hashPtr = hPtr;
    Blt_SetHashValue(hPtr, (char *)markerPtr);

    /* Delete the old hash entry */
    hPtr = Blt_FindHashEntry(&graphPtr->markers.nameTable, oldName);
    Blt_DeleteHashEntry(&graphPtr->markers.nameTable, hPtr);
    if (oldName != NULL) {
        Blt_Free(oldName);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeMarker --
 *
 *      Finally free the memory allocated for the marker itself.  At this
 *      point we've freed all the resources associated with the marker and
 *      marked it deleted. No one should be used the structure except to
 *      examine the delete flag.
 *
 *      With the marker removed from the marker list and hashtable, there
 *      should be no way for a command to use the marker.  The only thing
 *      to worry about are event callbacks from picked objects.  They
 *      should be checking the deleted flag.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeMarker(DestroyData data)
{
    Blt_Free(data);
}

/*
 *---------------------------------------------------------------------------
 *
 * BoxesDontOverlap --
 *
 *      Tests if the bounding box of a marker overlaps the plotting area in
 *      any way.  If so, the marker will be drawn.  Just do a min/max test
 *      on the extents of both boxes.
 *
 *      Note: It's assumed that the extents of the bounding box lie within
 *            the area.  So for a 10x10 rectangle, bottom and left would be
 *            9.
 *
 * Results:
 *      Returns 0 is the marker is visible in the plotting area, and 1
 *      otherwise (marker is off screen).
 *
 *---------------------------------------------------------------------------
 */
static int
BoxesDontOverlap(Graph *graphPtr, Region2d *rgnPtr)
{
    assert(rgnPtr->right >= rgnPtr->left);
    assert(rgnPtr->bottom >= rgnPtr->top);
    assert(graphPtr->x2 >= graphPtr->x1);
    assert(graphPtr->y2 >= graphPtr->y1);

    return (((double)graphPtr->x2 < rgnPtr->left) ||
            ((double)graphPtr->y2 < rgnPtr->top) ||
            (rgnPtr->right < (double)graphPtr->x1) ||
            (rgnPtr->bottom < (double)graphPtr->y1));
}

/*
 *---------------------------------------------------------------------------
 *
 * BoxesDontOverlap --
 *
 *      Tests if the bounding box of a marker overlaps the plotting area in
 *      any way.  If so, the marker will be drawn.  Just do a min/max test
 *      on the extents of both boxes.
 *
 *      Note: It's assumed that the extents of the bounding box lie within
 *            the area.  So for a 10x10 rectangle, bottom and left would be
 *            9.
 *
 * Results:
 *      Returns 0 is the marker is visible in the plotting area, and 1
 *      otherwise (marker is off screen).
 *
 *---------------------------------------------------------------------------
 */
static int
BoxesDontOverlap2(Graph *graphPtr, double x, double y, double w, double h)
{
    return (((double)graphPtr->x2 < x) || ((double)graphPtr->y2 < y) ||
            ((x + w) < (double)graphPtr->x1) || ((y + h) < (double)graphPtr->y1));
}

/*
 *---------------------------------------------------------------------------
 *
 * GetCoordinate --
 *
 *      Convert the expression string into a floating point value. The *
 *      only reason we use this routine instead of Blt_ExprDouble is to *
 *      handle "elastic" bounds.  That is, convert the strings "-Inf", *
 *      "Inf" into -(DBL_MAX) and DBL_MAX respectively.
 *
 * Results:
 *      The return value is a standard TCL result.  The value of the
 *      expression is passed back via valuePtr.
 *
 *---------------------------------------------------------------------------
 */
static int
GetCoordinate(
    Tcl_Interp *interp,                 /* Interpreter to return results */
    Tcl_Obj *objPtr,                    /* Numeric expression string to
                                         * parse */
    double *valuePtr)                   /* Real-valued result of
                                         * expression */
{
    char c;
    const char *expr;
    
    expr = Tcl_GetString(objPtr);
    c = expr[0];
    if ((c == 'I') && (strcmp(expr, "Inf") == 0)) {
        *valuePtr = DBL_MAX;            /* Elastic upper bound */
    } else if ((c == '-') && (expr[1] == 'I') && (strcmp(expr, "-Inf") == 0)) {
        *valuePtr = -DBL_MAX;           /* Elastic lower bound */
    } else if ((c == '+') && (expr[1] == 'I') && (strcmp(expr, "+Inf") == 0)) {
        *valuePtr = DBL_MAX;            /* Elastic upper bound */
    } else if (Blt_GetDoubleFromObj(interp, objPtr, valuePtr) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * PrintCoordinate --
 *
 *      Convert the floating point value into its string representation.
 *      The only reason this routine is used in instead of sprintf, is to
 *      handle the "elastic" bounds.  That is, convert the values DBL_MAX
 *      and -(DBL_MAX) into "+Inf" and "-Inf" respectively.
 *
 * Results:
 *      The return value is a standard TCL result.  The string of the
 *      expression is passed back via string.
 *
 *-------------------------------------------------------------------------- 
 */
static Tcl_Obj *
PrintCoordinate(double x)
{
    if (x == DBL_MAX) {
        return Tcl_NewStringObj("+Inf", -1);
    } else if (x == -DBL_MAX) {
        return Tcl_NewStringObj("-Inf", -1);
    } else {
        return Tcl_NewDoubleObj(x);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ParseCoordinates --
 *
 *      The TCL coordinate list is converted to their floating point
 *      values. It will then replace the current marker coordinates.
 *
 *      Since different marker types require different number of
 *      coordinates this must be checked here.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side effects:
 *      If the marker coordinates are reset, the graph is eventually
 *      redrawn with at the new marker coordinates.
 *
 *---------------------------------------------------------------------------
 */
static int
ParseCoordinates(Tcl_Interp *interp, Marker *markerPtr, int objc,
                 Tcl_Obj *const *objv)
{
    int numWorldPts;
    int minArgs, maxArgs;
    Point2d *worldPts;

    if (objc == 0) {
        return TCL_OK;
    }
    if (objc & 1) {
        Tcl_AppendResult(interp, "odd number of marker coordinates specified",
            (char *)NULL);
        return TCL_ERROR;
    }
    switch (markerPtr->obj.classId) {
    case CID_MARKER_LINE:
        minArgs = 4, maxArgs = 0;
        break;
    case CID_MARKER_POLYGON:
        minArgs = 6, maxArgs = 0;
        break;
    case CID_MARKER_OVAL:
    case CID_MARKER_RECTANGLE:
        minArgs = 4, maxArgs = 4;
        break;
    case CID_MARKER_WINDOW:
    case CID_MARKER_TEXT:
        minArgs = 2, maxArgs = 2;
        break;
    case CID_MARKER_IMAGE:
        minArgs = 2, maxArgs = 4;
        break;
    default:
        Tcl_AppendResult(interp, "unknown marker type", (char *)NULL);
        return TCL_ERROR;
    }

    if (objc < minArgs) {
        Tcl_AppendResult(interp, "too few marker coordinates specified",
            (char *)NULL);
        return TCL_ERROR;
    }
    if ((maxArgs > 0) && (objc > maxArgs)) {
        Tcl_AppendResult(interp, "too many marker coordinates specified",
            (char *)NULL);
        return TCL_ERROR;
    }
    numWorldPts = objc / 2;
    worldPts = Blt_Malloc(numWorldPts * sizeof(Point2d));
    if (worldPts == NULL) {
        Tcl_AppendResult(interp, "can't allocate new coordinate array",
            (char *)NULL);
        return TCL_ERROR;
    }

    {
        Point2d *pp;
        int i;

        pp = worldPts;
        for (i = 0; i < objc; i += 2) {
            double x, y;
            
            if ((GetCoordinate(interp, objv[i], &x) != TCL_OK) ||
                (GetCoordinate(interp, objv[i + 1], &y) != TCL_OK)) {
                Blt_Free(worldPts);
                return TCL_ERROR;
            }
            pp->x = x, pp->y = y, pp++;
        }
    }
    /* Don't free the old coordinate array until we've parsed the new
     * coordinates without errors.  */
    if (markerPtr->worldPts != NULL) {
        Blt_Free(markerPtr->worldPts);
    }
    markerPtr->worldPts = worldPts;
    markerPtr->numWorldPts = numWorldPts;
    markerPtr->flags |= MAP_PENDING;
    markerPtr->obj.graphPtr->flags |= MAP_PENDING;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToArrows --
 *
 *      Converts the string representing the arrows into a bit mask.
 *
 * -------------------------------------------------------------------------- 
 */
/*ARGSUSED*/
static int
ObjToArrows(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    char c;
    const char *string;
    int length;
    unsigned int *flagsPtr = (unsigned int *)(widgRec + offset);
    unsigned int mask;

    string = Tcl_GetStringFromObj(objPtr, &length);
    c = string[0];
    
    if ((c == 'n') && (strncmp(string, "none", length) == 0)) {
        mask = 0;
    } else if ((c == 'f') && (strncmp(string, "first", length) == 0)) {
        mask = ARROWS_FIRST;
    } else if ((c == 'l') && (strncmp(string, "last", length) == 0)) {
        mask = ARROWS_LAST;
    } else if ((c == 'b') && (strncmp(string, "both", length) == 0)) {
        mask = ARROWS_LAST | ARROWS_FIRST;
    } else {
        Tcl_AppendResult(interp, "invalid arrows value \"", string,
                "\" must be first, last, both or none", (char *)NULL);
        return TCL_ERROR;
    }
    *flagsPtr &= ~ARROWS_MASK;
    *flagsPtr |= mask;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ArrowsToObj --
 *
 *      Convert the arrows bit flags a string.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
ArrowsToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            char *widgRec, int offset, int flags)
{
    unsigned int *flagsPtr = (unsigned int *)(widgRec + offset);
    Tcl_Obj *objPtr;
    
    objPtr = NULL; /* Suppress compiler warning. */
    switch (*flagsPtr & ARROWS_MASK) {
    case ARROWS_FIRST:
        objPtr = Tcl_NewStringObj("first", 5);  break;
    case ARROWS_LAST:
        objPtr = Tcl_NewStringObj("last", 4);   break;
    case ARROWS_BOTH:
        objPtr = Tcl_NewStringObj("both", 4);   break;
    case ARROWS_NONE:
        objPtr = Tcl_NewStringObj("none", 4);   break;
    }
    return objPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToArrowShape --
 *
 *      Converts the TCL list of 3 numbers.
 *
 * -------------------------------------------------------------------------- 
 */
/*ARGSUSED*/
static int
ObjToArrowShape(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Tcl_Obj **objv;
    int objc;
    double arrowShape[3];
    LineMarker *lmPtr = (LineMarker *)(widgRec);
    int i;
    
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    if (objc != 3) {
        Tcl_AppendResult(interp, "bad arrow shape \"", Tcl_GetString(objPtr),
                "\": must be list of three numbers", NULL);
    }
    
    for (i = 0; i < objc; i++) {
        if (Blt_GetDoublePixelsFromObj(interp, tkwin, objv[i], PIXELS_POS,
                arrowShape + i) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    lmPtr->arrowShapeA = arrowShape[0];
    lmPtr->arrowShapeB = arrowShape[1];
    lmPtr->arrowShapeC = arrowShape[2];
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ArrowShapeToObj --
 *
 *      Convert the arrow shape value to a string.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
ArrowShapeToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                char *widgRec, int offset, int flags)
{
    LineMarker *lmPtr = (LineMarker *)(widgRec);
    Tcl_Obj *objPtr, *listObjPtr;
    
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    objPtr = Tcl_NewDoubleObj(lmPtr->arrowShapeA);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    objPtr = Tcl_NewDoubleObj(lmPtr->arrowShapeB);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    objPtr = Tcl_NewDoubleObj(lmPtr->arrowShapeC);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    return listObjPtr;
}


/*ARGSUSED*/
static void
CoordsFreeProc(ClientData clientData, Display *display, char *widgRec,
               int offset)
{
    Marker *markerPtr = (Marker *)widgRec;
    Point2d **pointsPtr = (Point2d **)(widgRec + offset);

    if (*pointsPtr != NULL) {
        Blt_Free(*pointsPtr);
        *pointsPtr = NULL;
    }
    markerPtr->numWorldPts = 0;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToCoords --
 *
 *      Given a TCL list of numeric expression representing the element
 *      values, convert into an array of floating point values. In
 *      addition, the minimum and maximum values are saved.  Since elastic
 *      values are allow (values which translate to the min/max of the
 *      graph), we must try to get the non-elastic minimum and maximum.
 *
 * Results:
 *      The return value is a standard TCL result.  The vector is passed
 *      back via the vecPtr.
 *
 * -------------------------------------------------------------------------- 
 */
/*ARGSUSED*/
static int
ObjToCoords(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Marker *markerPtr = (Marker *)widgRec;
    Tcl_Obj **objv;
    int objc;

    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    if (objc == 0) {
        return TCL_OK;
    }
    return ParseCoordinates(interp, markerPtr, objc, objv);
}

/*
 *---------------------------------------------------------------------------
 *
 * CoordsToObj --
 *
 *      Convert the vector of floating point values into a TCL list.
 *
 * Results:
 *      The string representation of the vector is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
CoordsToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            char *widgRec, int offset, int flags)
{
    Marker *markerPtr = (Marker *)widgRec;
    Tcl_Obj *listObjPtr;
    Point2d *pp, *pend;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (pp = markerPtr->worldPts, pend = pp + markerPtr->numWorldPts; 
        pp < pend; pp++) {
        Tcl_ListObjAppendElement(interp, listObjPtr, PrintCoordinate(pp->x));
        Tcl_ListObjAppendElement(interp, listObjPtr, PrintCoordinate(pp->y));
    }
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageChangedProc
 *
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
ImageChangedProc(ClientData clientData, int x, int y, int w, int h,
                 int imageWidth, int imageHeight)       
{
    Graph *graphPtr;
    ImageMarker *imPtr = clientData;

    graphPtr = imPtr->obj.graphPtr;
    if (imPtr->srcPict != NULL) {
        Blt_FreePicture(imPtr->srcPict);
    }
    imPtr->srcPict = NULL;
    if (Blt_Image_IsDeleted(imPtr->tkImage)) {
        Tk_FreeImage(imPtr->tkImage);
        imPtr->tkImage = NULL;
        return;
    }
    imPtr->srcPict = Blt_GetPictureFromTkImage(graphPtr->interp, imPtr->tkImage);
    graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    imPtr->flags |= MAP_PENDING;
    Blt_Graph_EventuallyRedraw(graphPtr);
}

/*ARGSUSED*/
static void
PictImageFreeProc(ClientData clientData, Display *display, char *widgRec,
                  int offset)
{
    ImageMarker *imPtr = (ImageMarker *)widgRec;

    if (imPtr->srcPict != NULL) {
        Blt_FreePicture(imPtr->srcPict);
    }
    imPtr->srcPict = NULL;
    if (imPtr->tkImage != NULL) {
        Tk_FreeImage(imPtr->tkImage);
    }
    imPtr->tkImage = NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToPictImage --
 *
 *      Given an image name, get the Tk image associated with it.
 *
 * Results:
 *      The return value is a standard TCL result.  
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToPictImage(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               Tcl_Obj *objPtr, char *widgRec, int offset, int flags)       
{
    Blt_Picture *pictPtr = (Blt_Picture *)(widgRec + offset);
    Graph *graphPtr;
    ImageMarker *imPtr = (ImageMarker *)widgRec;
    Tk_Image tkImage;
    const char *name;

    name = Tcl_GetString(objPtr);
    tkImage = Tk_GetImage(interp, tkwin, name, ImageChangedProc, imPtr);
    if (tkImage == NULL) {
        return TCL_ERROR;
    }
    if (*pictPtr != NULL) {
        Blt_FreePicture(*pictPtr);
    }
    if (imPtr->tkImage != NULL) {
        Tk_FreeImage(imPtr->tkImage);
    }
    *pictPtr = NULL;
    imPtr->tkImage = tkImage;
    graphPtr = imPtr->obj.graphPtr;
    *pictPtr = Blt_GetPictureFromTkImage(graphPtr->interp, tkImage);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * PictImageToObj --
 *
 *      Convert the image name into a string Tcl_Obj.
 *
 * Results:
 *      The string representation of the image is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
PictImageToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
               char *widgRec, int offset, int flags)        
{
    ImageMarker *imPtr = (ImageMarker *)(widgRec);
    
    if (imPtr->tkImage == NULL) {
        return Tcl_NewStringObj("", -1);
    }
    return Tcl_NewStringObj(Blt_Image_Name(imPtr->tkImage), -1);
}

INLINE static int
IsElementHidden(Marker *markerPtr)
{
    Blt_HashEntry *hPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    /* Look up the named element and see if it's hidden */
    hPtr = Blt_FindHashEntry(&graphPtr->elements.nameTable, 
        markerPtr->elemName);
    if (hPtr != NULL) {
        Element *elemPtr;
        
        elemPtr = Blt_GetHashValue(hPtr);
        if ((elemPtr->link == NULL) || (elemPtr->flags & HIDDEN)) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
 *---------------------------------------------------------------------------
 *
 * SetTag --
 *
 *      Associates a tag with a given row.  Individual row tags are stored
 *      in hash tables keyed by the tag name.  Each table is in turn stored
 *      in a hash table keyed by the row location.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      A tag is stored for a particular marker.
 *
 *---------------------------------------------------------------------------
 */
static int
SetTag(Tcl_Interp *interp, Marker *markerPtr, Tcl_Obj *objPtr)
{
    Graph *graphPtr;
    const char *string;
    char c;
    
    string = Tcl_GetString(objPtr);
    c = string[0];
    if ((c == 'a') && (strcmp(string, "all") == 0)) {
        return TCL_OK;                  /* Don't need to create reserved
                                         * tag. */
    }
    if (c == '\0') {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "tag \"", string, "\" can't be empty", 
                (char *)NULL);
        }
        return TCL_ERROR;
    }
    if (c == '-') {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "tag \"", string, 
                "\" can't start with a '-'", (char *)NULL);
        }
        return TCL_ERROR;
    }
    if ((isdigit(c)) && (Blt_ObjIsInteger(objPtr))) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "tag \"", string, "\" can't be a number",
                             (char *)NULL);
        }
        return TCL_ERROR;
    }
    graphPtr = markerPtr->obj.graphPtr;
    Blt_Tags_AddItemToTag(&graphPtr->markers.tags, string, markerPtr);
    return TCL_OK;
}

/*ARGSUSED*/
static void
FreeTagsProc(ClientData clientData, Display *display, char *widgRec, int offset)
{
    Graph *graphPtr;
    Marker *markerPtr = (Marker *)widgRec;

    graphPtr = markerPtr->obj.graphPtr;
    Blt_Tags_ClearTagsFromItem(&graphPtr->markers.tags, markerPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToTags --
 *
 *      Convert the string representation of a list of tags.
 *
 * Results:
 *      The return value is a standard TCL result.  The tags are
 *      save in the widget.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToTags(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin, 
          Tcl_Obj *objPtr, char *widgRec, int offset, int flags)  
{
    Graph *graphPtr;
    Marker *markerPtr = (Marker *)widgRec;
    int i;
    const char *string;
    int objc;
    Tcl_Obj **objv;

    graphPtr = markerPtr->obj.graphPtr;
    Blt_Tags_ClearTagsFromItem(&graphPtr->markers.tags, markerPtr);
    string = Tcl_GetString(objPtr);
    if ((string[0] == '\0') && (flags & BLT_CONFIG_NULL_OK)) {
        return TCL_OK;
    }
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    for (i = 0; i < objc; i++) {
        SetTag(interp, markerPtr, objv[i]);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagsToObj --
 *
 *      Returns the tags associated with the marker.
 *
 * Results:
 *      The names representing the tags are returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
TagsToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
          char *widgRec, int offset, int flags)  
{
    Graph *graphPtr;
    Marker *markerPtr = (Marker *)widgRec;
    Tcl_Obj *listObjPtr;

    graphPtr = markerPtr->obj.graphPtr;
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    Blt_Tags_AppendTagsToObj(&graphPtr->markers.tags,  markerPtr, listObjPtr);
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * HMap --
 *
 *      Maps the given graph coordinate value to its axis, returning a
 *      window position.  This is a slight variation on the normal Blt_HMap
 *      routine.  It treats -Inf as the minimum axis value and Inf as the
 *      maximum.
 *
 * Results:
 *      Returns a floating point number representing the window coordinate
 *      position on the given axis.
 *
 * -------------------------------------------------------------------------- 
 */
static double
HMap(Axis *axisPtr, double x)
{
    if (x == DBL_MAX) {
        x = 1.0;
    } else if (x == -DBL_MAX) {
        x = 0.0;
    } else {
        if (IsLogScale(axisPtr)) {
            if (x > 0.0) {
                x = log10(x);
            } else if (x < 0.0) {
                x = 0.0;
            }
        }
        x = NORMALIZE(axisPtr, x);
    }
    if (axisPtr->decreasing) {
        x = 1.0 - x;
    }
    /* Horizontal transformation */
    return (x * axisPtr->screenRange + axisPtr->screenMin);
}

/*
 *---------------------------------------------------------------------------
 *
 * VMap --
 *
 *      Map the given graph coordinate value to its axis, returning a
 *      window position.  This is a slight variation on the normal Blt_VMap
 *      routine.  It treats -Inf as the minimum axis value and Inf as the
 *      maximum.
 *
 * Results:
 *      Returns a double precision number representing the window
 *      coordinate position on the given axis.
 *
 *---------------------------------------------------------------------------
 */
static double
VMap(Axis *axisPtr, double y)
{
    if (y == DBL_MAX) {
        y = 1.0;
    } else if (y == -DBL_MAX) {
        y = 0.0;
    } else {
        if (IsLogScale(axisPtr)) {
            if (y > 0.0) {
                y = log10(y);
            } else if (y < 0.0) {
                y = 0.0;
            }
        }
        y = NORMALIZE(axisPtr, y);
    }
    if (axisPtr->decreasing) {
        y = 1.0 - y;
    }
    /* Vertical transformation. */
    return (((1.0 - y) * axisPtr->screenRange) + axisPtr->screenMin);
}

/*
 *---------------------------------------------------------------------------
 *
 * GraphExtents --
 *
 *      Generates a bounding box representing the plotting area of the
 *      graph. This data structure is used to clip the points and line
 *      segments of markers.
 *
 *      The clip region is the plotting area plus such arbitrary extra
 *      space.  The reason we clip with a bounding box larger than the plot
 *      area is so that symbols will be drawn even if their center point
 *      isn't in the plotting area.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      The bounding box is filled with the dimensions of the plotting
 *      area.
 *
 *---------------------------------------------------------------------------
 */
static void
GraphExtents(Marker *markerPtr, Region2d *r)
{
    Graph *graphPtr;
    Axis *x, *y;

    graphPtr = markerPtr->obj.graphPtr;
    if (graphPtr->flags & INVERTED) {
        y = markerPtr->axes.x;
        x = markerPtr->axes.y;
    } else {
        x = markerPtr->axes.x;
        y = markerPtr->axes.y;
    }
    r->left   = (double)x->screenMin;
    r->top    = (double)y->screenMin;
    r->right  = (double)(x->screenMin + x->screenRange);
    r->bottom = (double)(y->screenMin + y->screenRange);
}

/*
 *---------------------------------------------------------------------------
 *
 * MapPoint --
 *
 *      Maps the given graph x,y coordinate values to a window position.
 *
 * Results:
 *      Returns a XPoint structure containing the window coordinates of the
 *      given graph x,y coordinate.
 *
 *---------------------------------------------------------------------------
 */
static Point2d
MapPoint(
    Point2d *pointPtr,                  /* Graph X-Y coordinate. */
    Axis2d *axesPtr)                    /* Specifies which axes to use */
{
    Point2d result;
    Graph *graphPtr = axesPtr->y->obj.graphPtr;

    if (graphPtr->flags & INVERTED) {
        result.x = HMap(axesPtr->y, pointPtr->y);
        result.y = VMap(axesPtr->x, pointPtr->x);
    } else {
        result.x = HMap(axesPtr->x, pointPtr->x);
        result.y = VMap(axesPtr->y, pointPtr->y);
    }
    return result;                      /* Result is screen coordinate. */
}

static Marker *
CreateMarker(Graph *graphPtr, const char *name, ClassId classId)
{    
    Marker *markerPtr;

    /* Create the new marker based upon the given type */
    switch (classId) {
    case CID_MARKER_IMAGE:
        markerPtr = CreateImageMarkerProc();          break;
    case CID_MARKER_LINE:
        markerPtr = CreateLineMarkerProc();           break;
    case CID_MARKER_OVAL:
        markerPtr = CreateOvalMarkerProc();           break;
    case CID_MARKER_POLYGON:
        markerPtr = CreatePolygonMarkerProc();        break;
    case CID_MARKER_RECTANGLE:
        markerPtr = CreateRectangleMarkerProc();      break;
    case CID_MARKER_TEXT:
        markerPtr = CreateTextMarkerProc();           break;
    case CID_MARKER_WINDOW:
        markerPtr = CreateWindowMarkerProc();         break;
    default:
        return NULL;
    }
    markerPtr->obj.graphPtr = graphPtr;
    markerPtr->drawUnder = FALSE;
    markerPtr->flags |= MAP_PENDING;
    markerPtr->obj.name = Blt_AssertStrdup(name);
    Blt_Graph_SetObjectClass(&markerPtr->obj, classId);
    graphPtr->flags |= MAP_PENDING;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return markerPtr;
}


/*
 *---------------------------------------------------------------------------
 *
 * DestroyMarker --
 *
 *      Free the resources allocated for the marker but not the marker
 *      itself.  Also mark it as deleted. No one should be using the
 *      structure except to examine the delete flag.
 *
 *      When the marker is removed from the marker list and hashtable,
 *      there will be no way to select the marker from a command.  The only
 *      thing to worry about are event callbacks from picked objects and
 *      they should be checking the deleted flag.
 *
 *---------------------------------------------------------------------------
 */
static void
DestroyMarker(Marker *markerPtr)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;

    markerPtr->obj.isDeleted = TRUE;    /* Mark it as deleted. */

    if (markerPtr->drawUnder) {
        /* If the marker to be deleted is currently displayed below the
         * elements, then backing store needs to be repaired. */
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    Blt_Tags_ClearTagsFromItem(&graphPtr->markers.tags, markerPtr);
    /* 
     * Call the marker's type-specific deallocation routine. We do it first
     * while all the marker fields are still valid.
     */
    (*markerPtr->classPtr->freeProc)(markerPtr);

    /* Dump any bindings that might be registered for the marker. */
    Blt_DeleteBindings(graphPtr->bindTable, markerPtr);

    /* Release all the X resources associated with the marker. */
    Blt_FreeOptions(markerPtr->classPtr->configSpecs, (char *)markerPtr,
        graphPtr->display, 0);

    if (markerPtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&graphPtr->markers.nameTable, 
                            markerPtr->hashPtr);
    }
    if (markerPtr->link != NULL) {
        Blt_Chain_DeleteLink(graphPtr->markers.displayList, markerPtr->link);
    }
    if (markerPtr->obj.name != NULL) {
        Blt_Free(markerPtr->obj.name);
    }
    Tcl_EventuallyFree(markerPtr, FreeMarker);
}

static void
ComputeCropRegion(Graph *graphPtr, double w, double h, double cx, double cy,
                     double xscale, double yscale, Box2i *bboxPtr)
{
    double x1, y1, x2, y2;              /* Coordinates of viewport relative
                                         * to the center of the picture. */
    double ix1, iy1, ix2, iy2;          /* Coordinates of the image.  */
    
#ifdef DEBUGCROP
    fprintf(stderr, "ComputeCropRegion: w=%g h=%g cx=%g cy=%g xs=%g ys=%g\n",
            w, h, cx, cy, xscale, yscale);
#endif
    /* Make coordinates of both image and viewport relative to the center
     * of the image. The center is 0,0.  */
    ix1 = (w * -0.5);
    iy1 = (h * -0.5);
    ix2 = (w * 0.5);
    iy2 = (h * 0.5);
    /* Set coordinates of viewport and reverse the scale. */
    x1 = (graphPtr->x1 - cx) / xscale;
    y1 = (graphPtr->y1 - cy) / yscale;
    x2 = (graphPtr->x2 - cx) / xscale;
    y2 = (graphPtr->y2 - cy) / yscale;

#ifdef DEBUGCROP
    fprintf(stderr, "image before clip: %g %g %g %g (%g x %g)\n",
            ix1, iy1, ix2, iy2, ix2 - ix1, iy2 - iy1);
    fprintf(stderr, "viewport: %d %d %d %d (%d x %d)\n", graphPtr->x1,
            graphPtr->y1, graphPtr->x2, graphPtr->y2,
            graphPtr->x2 - graphPtr->x1,
            graphPtr->y2 - graphPtr->x1);
    fprintf(stderr, "before viewport: %g %g %g %g\n", graphPtr->x1-cx,
            graphPtr->y1-cy, graphPtr->x2-cx, graphPtr->y2-cy);
    fprintf(stderr, "after viewport: %g %g %g %g\n", x1, y1, x2, y2);
#endif
    /* Clip */
    if (ix1 < x1) {
        ix1 = x1;                       /* Image starts before the left
                                         * edge of viewport. */
    }
    if (iy1 < y1) {
        iy1 = y1;                       /* Image starts before the top edge
                                         * of viewport. */
    }
    if (ix2 > x2) {
        ix2 = x2;                       /* Image ends after the right edge
                                         * of viewport. */
    }
    if (iy2 > y2) {
        iy2 = y2;                       /* Image ends after the bottom edge
                                         * of viewport. */
    }
#ifdef DEBUGCROP
    fprintf(stderr, "after clip: %g %g %g %g\n", ix1, iy1, ix2, iy2);
#endif
    ix1 += (w * 0.5);
    iy1 += (h * 0.5);
    ix2 += (w * 0.5);
    iy2 += (h * 0.5);
    bboxPtr->x1 = (int)ceil(ix1);
    bboxPtr->y1 = (int)ceil(iy1);
    bboxPtr->x2 = (int)ceil(ix2);
    bboxPtr->y2 = (int)ceil(iy2);
#ifdef DEBUGCROP
    fprintf(stderr, "picture coords: %g %g %g %g (%g x %g)\n",
            ix1, iy1, ix2, iy2, ix2 - ix1, iy2 - iy1),
    fprintf(stderr, "picture coords: %d %d %d %d (%d x %d)\n",
            bboxPtr->x1, bboxPtr->y1, bboxPtr->x2, bboxPtr->y2,
            bboxPtr->x2 - bboxPtr->x1,
            bboxPtr->y2 - bboxPtr->y1);
#endif
}       

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureImageMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a image
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as image pixmap, colors, rotation,
 *      etc. get set for markerPtr; old resources get freed, if there were
 *      any.  The marker is eventually redisplayed.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureImageMarkerProc(Marker *markerPtr)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;
    Blt_Painter painter;
    GC newGC;

    newGC = Tk_GetGC(graphPtr->tkwin, 0L, (XGCValues *)NULL);
    if (imPtr->gc != NULL) {
        Tk_FreeGC(graphPtr->display, imPtr->gc);
    }
    imPtr->gc = newGC;

    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    if (imPtr->painter != NULL) {
        Blt_FreePainter(painter);
    }
    imPtr->painter = painter;
    if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                "-anchor", "-coords", "-image", "-map*", "-rotate", "-*offset",
                (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
    if (markerPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}


static int
GetImageCoords(ImageMarker *imPtr, double *xPtr, double *yPtr,
               double *wPtr, double *hPtr)
{
    Point2d c1, c2, anchorPt;           /* Two corners of image. */
    double x, y, w, h;

    w = (double)Blt_Picture_Width(imPtr->srcPict);
    h = (double)Blt_Picture_Height(imPtr->srcPict);
    if ((w == 0.0) || (h == 0.0)) {
        imPtr->offScreen = TRUE;
        return 0;                       /* Empty image. */
    }

    c1 = MapPoint(imPtr->worldPts, &imPtr->axes);
    if (imPtr->numWorldPts > 1) {
        double hold;

        c2 = MapPoint(imPtr->worldPts + 1, &imPtr->axes);
        /* Flip the corners if necessary */
        if (c1.x > c2.x) {
            hold = c1.x, c1.x = c2.x, c2.x = hold;
        }
        if (c1.y > c2.y) {
            hold = c1.y, c1.y = c2.y, c2.y = hold;
        }
    } else {
        c2.x = c1.x + w - 1;
        c2.y = c1.y + h - 1;
    }

    w = (int)(c2.x - c1.x) + 1;
    h = (int)(c2.y - c1.y) + 1;
    
    if (imPtr->numWorldPts == 1) {
        anchorPt = Blt_AnchorPoint(c1.x, c1.y, w, h, imPtr->anchor);
    } else {
        anchorPt = c1;
    }
    x = anchorPt.x + imPtr->xOffset;
    y = anchorPt.y + imPtr->yOffset;
    *xPtr = x;
    *yPtr = y;
    *wPtr = w;
    *hPtr = h;
    return 1;
}


/*
 *---------------------------------------------------------------------------
 *
 * MapImageMarkerProc --
 *
 *      This procedure gets called each time the layout of the graph
 *      changes.  The x, y window coordinates of the image marker are saved
 *      in the marker structure.
 *
 *      In addition, if no background color was specified, the
 *      GCTileStipXOrigin and GCTileStipYOrigin attributes will not set in
 *      the private GC.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Window coordinates are saved and if no background color was set,
 *      the GC stipple origins are changed to calculated window
 *      coordinates.
 *
 *
 *      Rotate  scale   clip
 *      no      no      no      done
 *      yes     no      no      done
 *      no     yes      no      done
 *      yes    yes      no      done  (clipping already done in pdf/ps)
 *      no      no      yes     done
 *      yes     no      yes     done
 *      yes    yes      yes
 *
 *---------------------------------------------------------------------------
 */
static void
MapImageMarkerProc(Marker *markerPtr)
{
    Blt_Picture picture;
    Graph *graphPtr;
    ImageMarker *imPtr;
    Point2d anchorPt, destAnchorPt;
    Point2d c1, c2;                     /* Two corners representing the
                                         * size of the image. */
    double rw, rh;                      /* Size of rotated image.  */
    double xScale, yScale;              /* Scale factors for image. */
    int i;
    int iw, ih;                         /* Size of original image. */
    int newWidth, newHeight;
    double cx, cy;                      /* Center of rotated/scaled image. */
    Box2i bbox;
    int w, h;
    Blt_Picture original;
    
    imPtr = (ImageMarker *)markerPtr;
    if (imPtr->srcPict == NULL) {
        return;
    }
    if (imPtr->destPict != NULL) {
        if (imPtr->destPict != imPtr->srcPict) { 
            Blt_FreePicture(imPtr->destPict);
        }
        imPtr->destPict = NULL;
    }
    original = picture = imPtr->srcPict;
    iw = Blt_Picture_Width(picture);
    ih = Blt_Picture_Height(picture);
    if ((iw == 0) || (ih == 0)) {
        markerPtr->offScreen = TRUE;
        return;                         /* Empty image. */
    }
    Blt_GetBoundingBox((double)iw, (double)ih, -imPtr->angle, &rw, &rh,
                       imPtr->outlinePts);
    imPtr->outlinePts[4] = imPtr->outlinePts[0];
    
    rw = ceil(rw);
    rh = ceil(rh);
    
    imPtr->rotWidth = rw;
    imPtr->rotHeight = rh;

    graphPtr = markerPtr->obj.graphPtr;
    c1 = MapPoint(markerPtr->worldPts, &markerPtr->axes);
    if (markerPtr->numWorldPts > 1) {
        double hold;

        c2 = MapPoint(markerPtr->worldPts + 1, &markerPtr->axes);
        /* Flip the corners if necessary */
        if (c1.x > c2.x) {
            hold = c1.x, c1.x = c2.x, c2.x = hold;
        }
        if (c1.y > c2.y) {
            hold = c1.y, c1.y = c2.y, c2.y = hold;
        }
        anchorPt = c1;
        newWidth = (int)(c2.x - c1.x) + 1;
        newHeight = (int)(c2.y - c1.y) + 1;
        xScale = (c2.x - c1.x) / rw;
        yScale = (c2.y - c1.y) / rh;
    } else {
        c2.x = c1.x + rw - 1;
        c2.y = c1.y + rh - 1;
        anchorPt = Blt_AnchorPoint(c1.x, c1.y, rw, rh, imPtr->anchor);
        xScale = yScale = 1.0;
        newWidth = (int)rw;
        newHeight = (int)rh;
    }

    anchorPt.x += markerPtr->xOffset;
    anchorPt.y += markerPtr->yOffset;
    destAnchorPt = anchorPt;

    /* Check if the image sits at least partially in the plot area. */
    markerPtr->offScreen = BoxesDontOverlap2(graphPtr, anchorPt.x, anchorPt.y,
                                             newWidth, newHeight);
    if (markerPtr->offScreen) {
        return;                         /* Image marker is completely
                                         * offscreen. */
    }
    
    /* Compute center of rotated image. */
    cx = anchorPt.x + newWidth * 0.5;
    cy = anchorPt.y + newHeight * 0.5;

    if (Blt_Picture_IsBitmap(imPtr->srcPict)) {
        Blt_Picture colorized;

        colorized = Blt_ClonePicture(picture);
        Blt_ChangeBitmapColors(colorized, imPtr->fillColor, imPtr->outlineColor);
        if (picture != original) {
            Blt_FreePicture(picture);
        }
        picture = colorized;
    }

    /* Step 1. Rotate the image (if necessary). */
    if (imPtr->angle != 0.0) {
        Blt_Picture rotated;
        
        rotated = Blt_RotatePictureByShear(picture, imPtr->angle);
        if (picture != original) {
            Blt_FreePicture(picture);
        }
        picture = rotated;
    }

#ifdef DEBUGCROP
    fprintf(stderr, "Before crop bbox x1=0 y1=0 x2=%d y2=%d rw=%g rh=%g angle=%g\n",
            newWidth, newHeight, rw, rh, imPtr->angle);
#endif
    ComputeCropRegion(graphPtr, (double)Blt_Picture_Width(picture),
        (double)Blt_Picture_Height(picture), cx, cy, xScale, yScale, &bbox);

#ifdef DEBUGCROP
    fprintf(stderr, "After crop bbox x1=%d y1=%d x2=%d y2=%d\n",
            bbox.x1, bbox.y1, bbox.x2, bbox.y2);
#endif
    w = bbox.x2 - bbox.x1;
    h = bbox.y2 - bbox.y1;

    /* Check if the image sits at least partially in the plot area. */
    if ((w <= 0) || (h <= 0)) {
        markerPtr->offScreen = TRUE;
        if (picture != imPtr->srcPict) {
            Blt_FreePicture(picture);
        }
        return;
    }

    /* Step 2. Crop the image (if necessary). */
    if ((bbox.x1 > 0) || (bbox.y1 > 0) || (bbox.x2 < rw) || (bbox.y2 < rh)) {
        Blt_Picture subarea;
        
#ifdef DEBUGCROP
        fprintf(stderr, "Making subarea w=%d h=%d pw=%d ph=%d\n", w, h,
                Blt_Picture_Width(picture), Blt_Picture_Height(picture));
#endif
        subarea = Blt_CreatePicture(w, h);
        Blt_CopyArea(subarea, picture, bbox.x1, bbox.y1, w, h, 0, 0);
        if (picture != original) {
            Blt_FreePicture(picture);
        }
        picture = subarea;
        if (bbox.x1 > 0) {
            destAnchorPt.x = graphPtr->x1;
        }
        if (bbox.y1 > 0) {
            destAnchorPt.y = graphPtr->y1;
        }
    } 

    /* Step 3. Scale the image (if necessary) */
    if ((xScale != 1.0) || (yScale != 1.0)) {
        Blt_Picture resized;
        int w, h;
        Blt_ResampleFilter xFilter, yFilter;
        
        w = (int)ceil(Blt_Picture_Width(picture)  * xScale);
        h = (int)ceil(Blt_Picture_Height(picture) * yScale);
        if ((w <= 0) || (h <= 0)) {
            markerPtr->offScreen = TRUE;
            if (picture != original) {
                Blt_FreePicture(picture);
            }
            return;
        }
#ifdef DEBUGCROP
        fprintf(stderr, "Making scaled w=%d h=%d pw=%d ph=%d xs=%g ys=%f\n",
                w, h, Blt_Picture_Width(picture), Blt_Picture_Height(picture),
                xScale, yScale);
#endif
        resized = Blt_CreatePicture(w, h);
        xFilter = (xScale < 1.0) ? bltBoxFilter : bltMitchellFilter;
        yFilter = (yScale < 1.0) ? bltBoxFilter : bltMitchellFilter;
        Blt_ResamplePicture(resized, picture, xFilter, yFilter);
        if (picture != original) {
            Blt_FreePicture(picture);
        }
        picture = resized;
    }
    for (i = 0; i < 5; i++) {
        imPtr->outlinePts[i].x = (imPtr->outlinePts[i].x * xScale) + cx;
        imPtr->outlinePts[i].y = (imPtr->outlinePts[i].y * yScale) + cy;
    }
    imPtr->anchorPt = anchorPt;
    imPtr->destAnchorPt = destAnchorPt;
    imPtr->destPict = picture;
}

/*
 *---------------------------------------------------------------------------
 *
 * PointInImageMarkerProc --
 *
 *      Indicates if the given point is over the image marker.  The area
 *      of the window is the rectangle.
 *
 * Results:
 *      Returns 1 is the point is over the window marker, 0 otherwise.
 *
 *---------------------------------------------------------------------------
 */
static int
PointInImageMarkerProc(Marker *markerPtr, Point2d *samplePtr)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
        
    if (imPtr->srcPict == NULL) {
        return FALSE;
    }
    return Blt_PointInPolygon(samplePtr, imPtr->outlinePts, 5);
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaInImageMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInImageMarkerProc(Marker *markerPtr, Region2d *rgnPtr, int enclosed)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;

    if (imPtr->srcPict == NULL) {
        return FALSE;
    }
    return Blt_PolygonInRegion(imPtr->outlinePts, 5, rgnPtr, enclosed);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawImageMarkerProc --
 *
 *      This procedure is invoked to draw a image marker.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      GC stipple origins are changed to current window coordinates.
 *      Commands are output to X to draw the marker in its current mode.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawImageMarkerProc(Marker *markerPtr, Drawable drawable)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
    
    if (imPtr->destPict != NULL) {
        double x, y;
        int w, h;
        
        x = imPtr->destAnchorPt.x; 
        y = imPtr->destAnchorPt.y; 
        w = Blt_Picture_Width(imPtr->destPict);
        h = Blt_Picture_Height(imPtr->destPict);
        Blt_PaintPicture(imPtr->painter, drawable, imPtr->destPict, 
                         0, 0, w, h, (int)x, (int)y);
    }
#ifdef notdef
    {
        int i;
        XPoint polygon[4];

        for (i = 0; i < 4; i++) {
            polygon[i].x = imPtr->outlinePts[i].x;
            polygon[i].y = imPtr->outlinePts[i].y;
        }
        XFillPolygon(imPtr->obj.graphPtr->display, drawable, imPtr->gc,
                     polygon, 4, Convex, CoordModeOrigin);
    }
#endif
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageMarkerToPostScriptProc --
 *
 *      This procedure is invoked to print a image marker.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
ImageMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
    Point2d center;
    double iw, ih;
    double rw, rh;
    double x, y, w, h;
    
    if (imPtr->srcPict == NULL) {
        return;
    }
    if (!GetImageCoords(imPtr, &x, &y, &w, &h)) {
        return;
    }
    iw  = Blt_Picture_Width(imPtr->srcPict);
    ih  = Blt_Picture_Height(imPtr->srcPict);
    rw = w;
    rh = h;
    if (imPtr->numWorldPts == 1) {
        int xdpi, ydpi;
        Graph *graphPtr;

        Blt_GetBoundingBox(iw, ih, imPtr->angle, &rw, &rh, NULL);
        graphPtr = Blt_Ps_GetClientData(ps);
        Blt_ScreenDPI(graphPtr->tkwin, &xdpi, &ydpi);
        iw = (w / (double)xdpi) * 300.0;
        ih = (h / (double)ydpi) * 300.0;
    }

    center.x = x + (w * 0.5);
    center.y = y + (h * 0.5);

    if (Blt_Picture_IsBitmap(imPtr->srcPict)) {
        Blt_Ps_Append(ps, "/Bg {");
        if (imPtr->fillColor != NULL) {
            Blt_Ps_XSetBackground(ps, imPtr->fillColor);
        }
        Blt_Ps_Append(ps, "} def\n");
        Blt_Ps_Append(ps, "/Fg {");
        if (imPtr->outlineColor != NULL) {
            Blt_Ps_XSetForeground(ps, imPtr->outlineColor);
        }
        Blt_Ps_Append(ps, "} def\n");
        if ((!Blt_Picture_IsMasked(imPtr->srcPict)) &&
            (imPtr->fillColor != NULL)) {
            Blt_Ps_Polygon(ps, imPtr->outlinePts, 5);
            Blt_Ps_Append(ps, "Bg fill \n");
        }
    }

    /*
     * Move the origin to the center of the scaled bitmap. 
     * Then scale the image to fit the region.
     */
    Blt_Ps_Format(ps,
                  "gsave    %% Begin image\n"
                  /* Origin is center of image. */
                  "  %g %g translate\n"
                  "  %g %g scale\n",
                  center.x, center.y,
                  rw  / imPtr->rotWidth, rh / imPtr->rotHeight);

    if (imPtr->angle != 0.0) {
        Blt_Ps_Format(ps,
                      "  %f rotate\n",
                      -imPtr->angle);
    }

    /* Move back to the start of source image. */
    Blt_Ps_Format(ps,
                   "  %g %g translate\n", 
                   -(iw * 0.5), -(ih * 0.5));

    if (imPtr->fillColor != NULL) {
        Blt_Ps_Rectangle(ps, 0.0, 0.0, iw, ih);
        Blt_Ps_Format(ps, 
                      "/Bg\n"
                      "fill\n");
    }

    Blt_Ps_Format(ps,
                  "  0 %g translate\n"
                  "  %g %g scale\n",
                  ih, iw, -ih);
    Blt_Ps_DrawPicture(ps, imPtr->srcPict);
    Blt_Ps_Format(ps,
                  "grestore\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageMarkerToPdfProc --
 *
 *      This procedure is invoked to print an image marker.
 *
 *      We'll let PDF do all the transformations scaling/rotating or
 *      of the source picture.  Don't care about scale.  Assume PDF
 *      will clip effectively.
 *
 *---------------------------------------------------------------------------
 */
static void
ImageMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
    int id;
    double x, y, w, h;
    double iw, ih;
    double cx, cy;
    double rw, rh;

    if (imPtr->srcPict == NULL) {
        return;
    }
    if (!GetImageCoords(imPtr, &x, &y, &w, &h)) {
        return;
    }
    
    iw  = Blt_Picture_Width(imPtr->srcPict);
    ih  = Blt_Picture_Height(imPtr->srcPict);
    rw = w;
    rh = h;
    if (imPtr->numWorldPts == 1) {
        Graph *graphPtr;
        int xdpi, ydpi;

        Blt_GetBoundingBox(iw, ih, imPtr->angle, &rw, &rh, NULL);
        graphPtr = Blt_Pdf_GetClientData(pdf);
        Blt_ScreenDPI(graphPtr->tkwin, &xdpi, &ydpi);
        iw = (w / (double)xdpi) * 300.0;
        ih = (h / (double)ydpi) * 300.0;
    }

    cx = x + (w * 0.5);
    cy = y + (h * 0.5);


    /*
     * Move the origin to the center of the scaled bitmap. 
     * Then scale the image to fit the region.
     */
    Blt_Pdf_Format(pdf,
                   "  q    %% Begin image\n"
                   /* Origin is center of image. */
                   "    %g 0 0 %g %g %g cm\n",
                   rw  / imPtr->rotWidth, rh / imPtr->rotHeight,
                   cx, cy);
                       
    if (imPtr->angle != 0.0) {
        double cosTheta, sinTheta, radians;
        
        radians = -imPtr->angle * DEG2RAD;
        cosTheta = cos(radians), sinTheta = sin(radians);
        Blt_Pdf_Format(pdf,
                       "    %% Rotate image by %g degrees\n"
                       "    %f %f %f %f 0 0 cm\n" ,
                       imPtr->angle, 
                       cosTheta, sinTheta, -sinTheta, cosTheta);
    }

    /* Move back to the start of source image. */
    Blt_Pdf_Format(pdf,
                   "    1 0 0 1 %g %g cm\n", 
                   -(iw * 0.5), -(ih * 0.5));

    id = Blt_Pdf_GetPicture(pdf, imPtr->srcPict);
    if (Blt_Picture_IsBitmap(imPtr->srcPict)) {
        if (imPtr->fillColor != NULL) {
            Blt_Pdf_SetFillColor(pdf, imPtr->fillColor);
            if (Blt_Picture_IsMasked(imPtr->srcPict)) {
                Blt_Pdf_Format(pdf, 
                               "    /Imm%d Do\n",
                               id);
            } else {
                Blt_Pdf_Format(pdf,
                               "    0 0 %g %g re\n"
                               "    f\n",
                               iw, ih);
            }
        }
        Blt_Pdf_SetFillColor(pdf, imPtr->outlineColor);
        Blt_Pdf_Format(pdf,
                       "    %g 0 0 %g 0 %g cm\n"
                       "    /Im%d Do\n",
                       iw, -ih, ih, id);
    } else {
        Blt_Pdf_Format(pdf,
                       "    %g 0 0 %g 0 %g cm\n"
                       "    /Im%d Do\n",
                       iw, -ih, ih, id);
    }
    Blt_Pdf_Append(pdf, "  Q    % End image\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * ImageMarkerToSvgProc --
 *
 *      This procedure is invoked to print a image marker.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
ImageMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
    Point2d center;
    double iw, ih;
    double rw, rh;
    double x, y, w, h;
    Blt_Picture picture;

    if (imPtr->srcPict == NULL) {
        return;
    }
    if (!GetImageCoords(imPtr, &x, &y, &w, &h)) {
        return;
    }
    iw  = Blt_Picture_Width(imPtr->srcPict);
    ih  = Blt_Picture_Height(imPtr->srcPict);
    rw = w;
    rh = h;
    center.x = x + (w * 0.5);
    center.y = y + (h * 0.5);

    picture = imPtr->srcPict;
    if (Blt_Picture_IsBitmap(imPtr->srcPict)) {
        Blt_Picture colorized;

        colorized = Blt_ClonePicture(imPtr->srcPict);
        Blt_ChangeBitmapColors(colorized, imPtr->fillColor,
                               imPtr->outlineColor);
        picture = colorized;
    }

    /*
     * Move the origin to the center of the scaled bitmap. 
     * Then scale the image to fit the region.
     */
    Blt_Svg_Format(svg,
                   "<g transform=\"\n"
                   "   translate(%g,%g)\n"
                   "   scale(%g,%g)\n"
                   "   rotate(%f)\n"
                   "   translate(%g,%g)\">\n",
                   center.x, center.y,
                   rw  / imPtr->rotWidth, rh / imPtr->rotHeight,
                   -imPtr->angle,
                   -(iw * 0.5), -(ih * 0.5));
    Blt_Svg_DrawPicture(svg, picture);
    Blt_Svg_Format(svg,
                  "</g>\n");
    if (picture != imPtr->srcPict) {
        Blt_FreePicture(picture);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * FreeImageMarkerProc --
 *
 *      Destroys the structure containing the attributes of the image
 *      marker.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Image attributes (GCs, colors, image, etc) get destroyed.  Memory
 *      is released, X resources are freed, and the graph is redrawn.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeImageMarkerProc(Marker *markerPtr)
{
    ImageMarker *imPtr = (ImageMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (imPtr->painter != NULL) {
        Blt_FreePainter(imPtr->painter);
    }
    if ((imPtr->destPict != NULL) && (imPtr->destPict != imPtr->srcPict)) { 
        Blt_FreePicture(imPtr->destPict);
    }
    if (imPtr->gc != NULL) {
        Tk_FreeGC(graphPtr->display, imPtr->gc);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateImageMarkerProc --
 *
 *      Allocate memory and initialize methods for the new image marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the image marker structure.
 *
 *---------------------------------------------------------------------------
 */
static Marker *
CreateImageMarkerProc(void)
{
    ImageMarker *imPtr;

    imPtr = Blt_AssertCalloc(1, sizeof(ImageMarker));
    imPtr->classPtr = &imageMarkerClass;
    return (Marker *)imPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureTextMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a text
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as text string, colors, font,
 *      etc. get set for markerPtr; old resources get freed, if there were
 *      any.  The marker is eventually redisplayed.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureTextMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    TextMarker *tmPtr = (TextMarker *)markerPtr;
    GC newGC;

    tmPtr->style.angle = (float)FMOD(tmPtr->style.angle, 360.0);
    if (tmPtr->style.angle < 0.0f) {
        tmPtr->style.angle += 360.0f;
    }
    newGC = NULL;
    if (tmPtr->fillColor != NULL) {
        unsigned long gcMask;
        XGCValues gcValues;
    
        gcMask = GCForeground;
        gcValues.foreground = tmPtr->fillColor->pixel;
        newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    }
    if (tmPtr->fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, tmPtr->fillGC);
    }
    tmPtr->fillGC = newGC;

    /* Reasons for re-map.
     * font, text, coords, mapx, mapy, padx, pady, rotate, xoffset, yoffset*/
    if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                "-font", "-text", "-coords", "-map*", "-pad*", "-rotate",
                "-*offset", (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
    if (markerPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapTextMarkerProc --
 *
 *      Calculate the layout position for a text marker.  Positional
 *      information is saved in the marker.  If the text is rotated, a
 *      bitmap containing the text is created.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      If no background color has been specified, the GC stipple origins
 *      are changed to current window coordinates. For both rotated and
 *      non-rotated text, if any old bitmap is leftover, it is freed.
 *
 *---------------------------------------------------------------------------
 */
static void
MapTextMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    TextMarker *tmPtr = (TextMarker *)markerPtr;
    Region2d extents;
    Point2d anchorPt;
    int i;
    unsigned int w, h;
    double rw, rh;

    tmPtr->width = tmPtr->height = 0;
    if (tmPtr->string == NULL) {
        return;
    }
    Blt_Ts_GetExtents(&tmPtr->style, tmPtr->string, &w, &h);
    Blt_GetBoundingBox((double)w, (double)h, tmPtr->style.angle, &rw, &rh, 
                tmPtr->outlinePts);
    tmPtr->width = ROUND(rw);
    tmPtr->height = ROUND(rh);
    anchorPt = MapPoint(markerPtr->worldPts, &markerPtr->axes);
    anchorPt = Blt_AnchorPoint(anchorPt.x, anchorPt.y, (double)(tmPtr->width), 
        (double)(tmPtr->height), tmPtr->anchor);
    anchorPt.x += markerPtr->xOffset;
    anchorPt.y += markerPtr->yOffset;

    for (i = 0; i < 4; i++) {
        tmPtr->outlinePts[i].x += (rw * 0.5) + anchorPt.x;
        tmPtr->outlinePts[i].y += (rh * 0.5) + anchorPt.y;
    }
    tmPtr->outlinePts[4] = tmPtr->outlinePts[0];
    /*
     * Determine the bounding box of the text and test to see if it is at
     * least partially contained within the plotting area.
     */
    extents.left = anchorPt.x;
    extents.top = anchorPt.y;
    extents.right = anchorPt.x + tmPtr->width - 1;
    extents.bottom = anchorPt.y + tmPtr->height - 1;
    markerPtr->offScreen = BoxesDontOverlap(graphPtr, &extents);
    tmPtr->anchorPt = anchorPt;

}

static int
PointInTextMarkerProc(Marker *markerPtr, Point2d *samplePtr)
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;
 
    if (tmPtr->string == NULL) {
        return 0;
    }
    return Blt_PointInPolygon(samplePtr, tmPtr->outlinePts, 5);

} 

/*
 *---------------------------------------------------------------------------
 *
 * AreaInTextMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInTextMarkerProc(Marker *markerPtr, Region2d *rgnPtr, int enclosed)
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;

    if (markerPtr->numWorldPts < 1) {
        return FALSE;
    }
    return Blt_PolygonInRegion(tmPtr->outlinePts, 4, rgnPtr, enclosed);
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawTextMarkerProc --
 *
 *      Draws the text marker on the graph.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Commands are output to X to draw the marker in its current mode.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawTextMarkerProc(Marker *markerPtr, Drawable drawable) 
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (tmPtr->string == NULL) {
        return;
    }
    if (tmPtr->fillGC != NULL) {
        XPoint points[5];
        int i;

        for (i = 0; i < 4; i++) {
            points[i].x = (int)tmPtr->outlinePts[i].x;
            points[i].y = (int)tmPtr->outlinePts[i].y;
        }
        XFillPolygon(graphPtr->display, drawable, tmPtr->fillGC,
                     points, 4, Convex, CoordModeOrigin);
    }
    if (tmPtr->style.color != NULL) {
        Blt_Ts_DrawText(graphPtr->tkwin, drawable, tmPtr->string, -1,
            &tmPtr->style, (int)tmPtr->anchorPt.x, (int)tmPtr->anchorPt.y);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * TextMarkerToPostScriptProc --
 *
 *      Outputs PostScript commands to draw a text marker at a given x,y
 *      coordinate, rotation, anchor, and font.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript font and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
TextMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;

    if (tmPtr->string == NULL) {
        return;
    }
    if (tmPtr->fillGC != NULL) {
        Blt_Ps_XSetBackground(ps, tmPtr->fillColor);
        Blt_Ps_FillPolygon(ps, 4, tmPtr->outlinePts);
    }
    Blt_Ps_DrawText(ps, tmPtr->string, &tmPtr->style, tmPtr->anchorPt.x, 
        tmPtr->anchorPt.y);
}

/*
 *---------------------------------------------------------------------------
 *
 * TextMarkerToPdfProc --
 *
 *      Outputs PDF commands to draw a text marker at a given x,y
 *      coordinate, rotation, anchor, and font.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      PostScript font and color settings are changed.
 *
 *---------------------------------------------------------------------------
 */
static void
TextMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;

    if (tmPtr->string == NULL) {
        return;
    }
    if (tmPtr->fillGC != NULL) {
        Blt_Pdf_SetFillColor(pdf, tmPtr->fillColor);
        Blt_Pdf_Polygon(pdf, 4, tmPtr->outlinePts);
        Blt_Pdf_Append(pdf, "f\n");
    }
    Blt_Pdf_DrawText(pdf, tmPtr->string, &tmPtr->style, tmPtr->anchorPt.x, 
        tmPtr->anchorPt.y);
}

/*
 *---------------------------------------------------------------------------
 *
 * TextMarkerToSvgProc --
 *
 *      Outputs SVG commands to draw a text marker at a given x,y
 *      coordinate, rotation, anchor, and font.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
TextMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;

    if (tmPtr->string == NULL) {
        return;
    }
    if (tmPtr->fillGC != NULL) {
        Blt_Svg_SetFillColor(svg, tmPtr->fillColor);
        Blt_Svg_Polygon(svg, 4, tmPtr->outlinePts);
    }
    Blt_Svg_DrawText(svg, tmPtr->string, &tmPtr->style, tmPtr->anchorPt.x, 
        tmPtr->anchorPt.y);
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeTextMarkerProc --
 *
 *      Destroys the structure containing the attributes of the text
 *      marker.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Text attributes (GCs, colors, stipple, font, etc) get destroyed.
 *      Memory is released, X resources are freed, and the graph is
 *      redrawn.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeTextMarkerProc(Marker *markerPtr)
{
    TextMarker *tmPtr = (TextMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    Blt_Ts_FreeStyle(graphPtr->display, &tmPtr->style);
}

/*
 *---------------------------------------------------------------------------

 * CreateTextMarkerProc --
 *
 *      Allocate memory and initialize methods for the new text marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the text marker structure.
 *
 *---------------------------------------------------------------------------
 */
static Marker *
CreateTextMarkerProc(void)
{
    TextMarker *tmPtr;

    tmPtr = Blt_AssertCalloc(1, sizeof(TextMarker));
    tmPtr->classPtr = &textMarkerClass;
    Blt_Ts_InitStyle(tmPtr->style);
    tmPtr->style.anchor = TK_ANCHOR_NW;
    tmPtr->style.padLeft = tmPtr->style.padRight = 0;
    tmPtr->style.padTop = tmPtr->style.padBottom = 0;
    return (Marker *)tmPtr;
}

static Tk_EventProc ChildEventProc;
static Tk_GeomRequestProc ChildGeometryProc;
static Tk_GeomLostSlaveProc ChildCustodyProc;
static Tk_GeomMgr winMarkerMgrInfo =
{
    (char *)"graph",                    /* Name of geometry manager used by
                                         * winfo */
    ChildGeometryProc,                  /* Procedure to for new geometry
                                         * requests. */
    ChildCustodyProc,                   /* Procedure when window is taken
                                         * away. */
};

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureWindowMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a window
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as window pathname, placement,
 *      etc. get set for markerPtr; old resources get freed, if there were
 *      any.  The marker is eventually redisplayed.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureWindowMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;
    Tk_Window tkwin;

    if (wmPtr->childName == NULL) {
        return TCL_OK;
    }
    tkwin = Tk_NameToWindow(graphPtr->interp, wmPtr->childName, 
            graphPtr->tkwin);
    if (tkwin == NULL) {
        return TCL_ERROR;
    }
    if (Tk_Parent(tkwin) != graphPtr->tkwin) {
        Tcl_AppendResult(graphPtr->interp, "\"", wmPtr->childName,
            "\" is not a child of \"", Tk_PathName(graphPtr->tkwin), "\"",
            (char *)NULL);
        return TCL_ERROR;
    }
    if (tkwin != wmPtr->child) {
        if (wmPtr->child != NULL) {
            Tk_DeleteEventHandler(wmPtr->child, StructureNotifyMask,
                ChildEventProc, wmPtr);
            Tk_ManageGeometry(wmPtr->child, (Tk_GeomMgr *) 0, (ClientData)0);
            Tk_UnmapWindow(wmPtr->child);
        }
        Tk_CreateEventHandler(tkwin, StructureNotifyMask, ChildEventProc, 
                wmPtr);
        Tk_ManageGeometry(tkwin, &winMarkerMgrInfo, wmPtr);
    }
    wmPtr->child = tkwin;
    if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                           "-anchor", "-coords", "-height", "-map*",
                           "-*offset", "-width", (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
    if (markerPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapWindowMarkerProc --
 *
 *      Calculate the layout position for a window marker.  Positional
 *      information is saved in the marker.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MapWindowMarkerProc(Marker *markerPtr)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;
    Point2d anchorPt;
    Region2d extents;
    int width, height;

    if (wmPtr->child == (Tk_Window)NULL) {
        return;
    }
    anchorPt = MapPoint(markerPtr->worldPts, &markerPtr->axes);

    width = Tk_ReqWidth(wmPtr->child);
    height = Tk_ReqHeight(wmPtr->child);
    if (wmPtr->reqWidth > 0) {
        width = wmPtr->reqWidth;
    }
    if (wmPtr->reqHeight > 0) {
        height = wmPtr->reqHeight;
    }
    wmPtr->anchorPt = Blt_AnchorPoint(anchorPt.x, anchorPt.y, (double)width, 
        (double)height, wmPtr->anchor);
    wmPtr->anchorPt.x += markerPtr->xOffset;
    wmPtr->anchorPt.y += markerPtr->yOffset;
    wmPtr->width = width;
    wmPtr->height = height;

    /*
     * Determine the bounding box of the window and test to see if it is at
     * least partially contained within the plotting area.
     */
    extents.left = wmPtr->anchorPt.x;
    extents.top = wmPtr->anchorPt.y;
    extents.right = wmPtr->anchorPt.x + wmPtr->width;
    extents.bottom = wmPtr->anchorPt.y + wmPtr->height;
    markerPtr->offScreen = BoxesDontOverlap(graphPtr, &extents);
    if (wmPtr->offScreen) {
        if (Tk_IsMapped(wmPtr->child)) {
            Tk_UnmapWindow(wmPtr->child);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * PointInWindowMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
PointInWindowMarkerProc(Marker *markerPtr, Point2d *samplePtr)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;

    return ((samplePtr->x >= wmPtr->anchorPt.x) && 
            (samplePtr->x < (wmPtr->anchorPt.x + wmPtr->width)) &&
            (samplePtr->y >= wmPtr->anchorPt.y) && 
            (samplePtr->y < (wmPtr->anchorPt.y + wmPtr->height)));
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaInWindowMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInWindowMarkerProc(Marker *markerPtr, Region2d *rgnPtr, int enclosed)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;

    if (markerPtr->numWorldPts < 1) {
        return FALSE;
    }
    if (enclosed) {
        return ((wmPtr->anchorPt.x >= rgnPtr->left) &&
                (wmPtr->anchorPt.y >= rgnPtr->top) && 
                ((wmPtr->anchorPt.x + wmPtr->width) <= rgnPtr->right) &&
                ((wmPtr->anchorPt.y + wmPtr->height) <= rgnPtr->bottom));
    }
    return !((wmPtr->anchorPt.x >= rgnPtr->right) ||
             (wmPtr->anchorPt.y >= rgnPtr->bottom) ||
             ((wmPtr->anchorPt.x + wmPtr->width) <= rgnPtr->left) ||
             ((wmPtr->anchorPt.y + wmPtr->height) <= rgnPtr->top));
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawWindowMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static void
DrawWindowMarkerProc(Marker *markerPtr, Drawable drawable)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;

    if (wmPtr->child == NULL) {
        return;
    }
    if ((wmPtr->height != Tk_Height(wmPtr->child)) ||
        (wmPtr->width != Tk_Width(wmPtr->child)) ||
        ((int)wmPtr->anchorPt.x != Tk_X(wmPtr->child)) ||
        ((int)wmPtr->anchorPt.y != Tk_Y(wmPtr->child))) {
        Tk_MoveResizeWindow(wmPtr->child, (int)wmPtr->anchorPt.x, 
            (int)wmPtr->anchorPt.y, wmPtr->width, wmPtr->height);
    }
    if (!Tk_IsMapped(wmPtr->child)) {
        Tk_MapWindow(wmPtr->child);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * WindowMarkerToPostScriptProc --
 *
 *---------------------------------------------------------------------------
 */
static void
WindowMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;
    int xdpi, ydpi;
    double s;
    Blt_Picture picture;
    Point2d center;
    
    if (wmPtr->child == NULL) {
        return;
    }
    center.x = wmPtr->anchorPt.x + (wmPtr->width  * 0.5); 
    center.y = wmPtr->anchorPt.y + (wmPtr->height * 0.5); 
    
    if (!Tk_IsMapped(wmPtr->child)) {
        /* Can't grab window image so paint the window area grey */
        Blt_Ps_Format(ps, 
                      "%% Window \"%s\" isn't mapped\n",
                      Tk_PathName(wmPtr->child));
        goto error;
    }
    picture = Blt_DrawableToPicture(wmPtr->child, Tk_WindowId(wmPtr->child),
        0, 0, Tk_Width(wmPtr->child), Tk_Height(wmPtr->child), GAMMA);
    if (picture == NULL) {
        /* Can't grab window image so paint the window area grey */
        Blt_Ps_Format(ps, 
                      "%% Can't grab window \"%s\"\n",
                      Tk_PathName(wmPtr->child));
        goto error;
    }
    Blt_ScreenDPI(wmPtr->child, &xdpi, &ydpi);
    
    s = 300.0 / xdpi;
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  %g %g translate\n"
                  "  %g %g scale\n"
                  "  %g %g translate\n"
                  "  %d %d scale\n",
                  center.x, center.y,
                  s, s,
                  -wmPtr->width * 0.5, -wmPtr->height * 0.5 + wmPtr->height,
                  wmPtr->width, -wmPtr->height);
    Blt_Ps_DrawPicture(ps, picture);
    Blt_Ps_Format(ps,
                  "grestore\n");
    Blt_FreePicture(picture);
    return;
 error:
    Blt_Ps_Append(ps, "  0.5 0.5 0.5 setrgbcolor\n");
    Blt_Ps_Rectangle(ps, center.x, center.y, (double)Tk_Width(wmPtr->child),
                      (double)Tk_Height(wmPtr->child));
    Blt_Ps_Append(ps, "  fill\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * WindowMarkerToPdfProc --
 *
 *---------------------------------------------------------------------------
 */
static void
WindowMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;
    int id;
    int xdpi, ydpi;
    Point2d center;
    double x, y, w, h;
    Blt_Picture picture;
    
    if (wmPtr->child == NULL) {
        return;
    }

    center.x = wmPtr->anchorPt.x + (wmPtr->width  * 0.5); 
    center.y = wmPtr->anchorPt.y + (wmPtr->height * 0.5); 
    x = wmPtr->anchorPt.x;
    y = wmPtr->anchorPt.y;

    if (!Tk_IsMapped(wmPtr->child)) {
        /* Can't grab window image so paint the window area grey */
        Blt_Pdf_Format(pdf, "%% Window \"%s\" isn't mapped\n",
                       Tk_PathName(wmPtr->child));
        goto error;
    }
    picture = Blt_DrawableToPicture(wmPtr->child, Tk_WindowId(wmPtr->child),
        0, 0, Tk_Width(wmPtr->child), Tk_Height(wmPtr->child), GAMMA);
    if (picture == NULL) {
        /* Can't grab window image so paint the window area grey */
        Blt_Pdf_Format(pdf, "%% Can't grab window \"%s\"\n",
                       Tk_PathName(wmPtr->child));
        goto error;
    }
    Blt_ScreenDPI(wmPtr->child, &xdpi, &ydpi);
    w = (wmPtr->width / (double)xdpi) * 300.0;
    h = (wmPtr->height / (double)ydpi) * 300.0;

    Blt_Picture_SetDisposalFlag(picture);
    Blt_Pdf_Append(pdf, "  q    % Begin image\n");
    id = Blt_Pdf_GetPicture(pdf, picture);
    Blt_Pdf_Format(pdf,
                   "    %g 0 0 %g %g %g cm\n"
                   "    /Im%d Do\n",
                   w, -h, 
                   center.x - (w * 0.5), 
                   center.y + (h * 0.5), id);
    Blt_Pdf_Append(pdf, "  Q    % End image\n");
    return;
 error:
    Blt_Pdf_Append(pdf, "  0.5 0.5 0.5 rg\n");
    Blt_Pdf_Rectangle(pdf, x, y, (double)Tk_Width(wmPtr->child),
                      (double)Tk_Height(wmPtr->child));
    Blt_Pdf_Append(pdf, "  f\n");
}

/*
 *---------------------------------------------------------------------------
 *
 * WindowMarkerToSvgProc --
 *
 *---------------------------------------------------------------------------
 */
static void
WindowMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;
    Blt_Picture picture;
    Blt_Pixel grey;
    Point2d center;
    
    if (wmPtr->child == NULL) {
        return;
    }
    center.x = wmPtr->anchorPt.x + (wmPtr->width  * 0.5); 
    center.y = wmPtr->anchorPt.y + (wmPtr->height * 0.5); 
    
    if (!Tk_IsMapped(wmPtr->child)) {
        /* Can't grab window image so paint the window area grey */
        Blt_Svg_Format(svg, 
                      "<!-- Window \"%s\" isn't mapped -->\n",
                      Tk_PathName(wmPtr->child));
        goto error;
    }
    picture = Blt_DrawableToPicture(wmPtr->child, Tk_WindowId(wmPtr->child),
        0, 0, Tk_Width(wmPtr->child), Tk_Height(wmPtr->child), GAMMA);
    if (picture == NULL) {
        /* Can't grab window image so paint the window area grey */
        Blt_Svg_Format(svg, 
                      "<!-- Can't grab window \"%s\" -->\n",
                      Tk_PathName(wmPtr->child));
        goto error;
    }
    Blt_Svg_Format(svg,
                   "<g transform=\"translate(%g,%g)\">\n",
                   center.x - (wmPtr->width * 0.5),
                   center.y - (wmPtr->height * 0.5));
    Blt_Svg_DrawPicture(svg, picture);
    Blt_Svg_Format(svg,
                  "</g>\n");
    Blt_FreePicture(picture);
    return;
 error:
    grey.Red = grey.Green = grey.Blue = 0x80;
    Blt_Svg_FormatAttribute(svg, "  fill=\"%s\"\n",
                            Blt_Svg_PixelToSvg(svg, &grey));
    Blt_Svg_Rectangle(svg, center.x, center.y, (double)Tk_Width(wmPtr->child),
                      (double)Tk_Height(wmPtr->child));
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeWindowMarkerProc --
 *
 *      Destroys the structure containing the attributes of the window
 *      marker.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Window is destroyed and removed from the screen.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeWindowMarkerProc(Marker *markerPtr)
{
    WindowMarker *wmPtr = (WindowMarker *)markerPtr;

    if (wmPtr->child != NULL) {
        Tk_DeleteEventHandler(wmPtr->child, StructureNotifyMask,
            ChildEventProc, wmPtr);
        Tk_ManageGeometry(wmPtr->child, (Tk_GeomMgr *) 0, (ClientData)0);
        Tk_DestroyWindow(wmPtr->child);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateWindowMarkerProc --
 *
 *      Allocate memory and initialize methods for the new window marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the window marker structure.
 *
 *---------------------------------------------------------------------------
 */
static Marker *
CreateWindowMarkerProc(void)
{
    WindowMarker *wmPtr;

    wmPtr = Blt_AssertCalloc(1, sizeof(WindowMarker));
    wmPtr->classPtr = &windowMarkerClass;
    return (Marker *)wmPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ChildEventProc --
 *
 *      This procedure is invoked whenever StructureNotify events occur for
 *      a window that's managed as part of a graph window marker. This
 *      procedure's only purpose is to clean up when windows are deleted.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      The window is disassociated from the window item when it is
 *      deleted.
 *
 *---------------------------------------------------------------------------
 */
static void
ChildEventProc(ClientData clientData, XEvent *eventPtr)
{
    WindowMarker *wmPtr = clientData;

    if (eventPtr->type == DestroyNotify) {
        wmPtr->child = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ChildGeometryProc --
 *
 *      This procedure is invoked whenever a window that's associated with
 *      a window item changes its requested dimensions.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      The size and location on the window of the window may change,
 *      depending on the options specified for the window item.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
ChildGeometryProc(ClientData clientData, Tk_Window tkwin)
{
    WindowMarker *wmPtr = clientData;

    if (wmPtr->reqWidth == 0) {
        wmPtr->width = Tk_ReqWidth(tkwin);
    }
    if (wmPtr->reqHeight == 0) {
        wmPtr->height = Tk_ReqHeight(tkwin);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ChildCustodyProc --
 *
 *      This procedure is invoked when an embedded window has been stolen
 *      by another geometry manager.  The information and memory associated
 *      with the widget is released.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Arranges for the graph to be redrawn without the embedded widget at
 *      the next idle point.
 *
 *---------------------------------------------------------------------------
 */
 /* ARGSUSED */
static void
ChildCustodyProc(ClientData clientData, Tk_Window tkwin)
{
    Marker *markerPtr = clientData;
    Graph *graphPtr;

    graphPtr = markerPtr->obj.graphPtr;
    DestroyMarker(markerPtr);
    /*
     * Not really needed. We should get an Expose event when the child
     * window is unmapped.
     */
    Blt_Graph_EventuallyRedraw(graphPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeLineMarkerProc --
 *
 *      Destroys the structure and attributes of a line marker.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Line attributes (GCs, colors, stipple, etc) get released.  Memory is
 *      deallocated, X resources are freed.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeLineMarkerProc(Marker *markerPtr)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (lmPtr->gc != NULL) {
        Blt_FreePrivateGC(graphPtr->display, lmPtr->gc);
    }
    if (lmPtr->segments != NULL) {
        Blt_Free(lmPtr->segments);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * CreateLineMarkerProc --
 *
 *      Allocate memory and initialize methods for a new line marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the line marker structure.
 *
 *---------------------------------------------------------------------------
 */
static Marker *
CreateLineMarkerProc(void)
{
    LineMarker *lmPtr;

    lmPtr = Blt_AssertCalloc(1, sizeof(LineMarker));
    lmPtr->classPtr = &lineMarkerClass;
    lmPtr->xor = FALSE;
    lmPtr->capStyle = CapButt;
    lmPtr->joinStyle = JoinMiter;
    lmPtr->arrowShapeA = (float)8.0;
    lmPtr->arrowShapeB = (float)10.0;
    lmPtr->arrowShapeC = (float)3.0;
    return (Marker *)lmPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapArrows --
 *
 *      If arrowheads have been requested for a line, this procedure makes
 *      arrangements for the arrowheads.
 *
 *
 *                      x
 *                      
 *                     xxx
 *                  x       x
 *
 *---------------------------------------------------------------------------
 */
static void
MapArrows(LineMarker *lmPtr, Point2d *outlinePts)
{
    double fracHeight;                  /* Line width as fraction of
                                         * arrowhead width. */
    double backup;                      /* Distance to backup end points so
                                         * the line ends in the middle of
                                         * the arrowhead. */
    double shapeA, shapeB, shapeC;      /* Adjusted coordinates (see
                                         * explanation below). */
    double width;

    if (lmPtr->numWorldPts <2) {
        return;
    }

    width = lmPtr->lineWidth;
    /*
     * The code below makes a tiny increase in the shape parameters for the
     * line.  This is a bit of a hack, but it seems to result in displays
     * that more closely approximate the specified parameters.  Without the
     * adjustment, the arrows come out smaller than expected.
     */

    shapeA = lmPtr->arrowShapeA + 0.001;
    shapeB = lmPtr->arrowShapeB + 0.001;
    shapeC = lmPtr->arrowShapeC + width/2.0 + 0.001;

    /*
     * If there's an arrowhead on the first point of the line, compute its
     * polygon and adjust the first point of the line so that the line
     * doesn't stick out past the leading edge of the arrowhead.
     */
    fracHeight = (width/2.0)/shapeC;
    backup = fracHeight*shapeB + shapeA*(1.0 - fracHeight)/2.0;
    if (lmPtr->arrowFlags & ARROWS_FIRST) {
        Point2d *points, p, q;
        double dx, dy, length, sinTheta, cosTheta, temp;
        double vertX, vertY;                /* Position of arrowhead vertex. */

        points = lmPtr->firstArrow;
        p = outlinePts[0];
        q = outlinePts[1];
        points[0].x = points[5].x = p.x;
        points[0].y = points[5].y = p.y;
        dx = points[0].x - q.x;
        dy = points[0].y - q.y;
        length = hypot(dx, dy);
        if (length == 0) {
            sinTheta = cosTheta = 0.0;
        } else {
            sinTheta = dy/length;
            cosTheta = dx/length;
        }
        vertX = points[0].x - shapeA*cosTheta;
        vertY = points[0].y - shapeA*sinTheta;
        temp = shapeC*sinTheta;
        points[1].x = points[0].x - shapeB*cosTheta + temp;
        points[4].x = points[1].x - 2*temp;
        temp = shapeC*cosTheta;
        points[1].y = points[0].y - shapeB*sinTheta - temp;
        points[4].y = points[1].y + 2*temp;
        points[2].x = points[1].x*fracHeight + vertX*(1.0-fracHeight);
        points[2].y = points[1].y*fracHeight + vertY*(1.0-fracHeight);
        points[3].x = points[4].x*fracHeight + vertX*(1.0-fracHeight);
        points[3].y = points[4].y*fracHeight + vertY*(1.0-fracHeight);

        /*
         * Polygon done.  Now move the first point towards the second so
         * that the corners at the end of the line are inside the
         * arrowhead.
         */

        outlinePts[0].x = points[0].x - backup*cosTheta;
        outlinePts[0].y = points[0].y - backup*sinTheta;
    }

    /*
     * Similar arrowhead calculation for the last point of the line.
     */

    if (lmPtr->arrowFlags & ARROWS_LAST) {
        double dx, dy, length, sinTheta, cosTheta, temp;
        int last;
        Point2d *points, p, q;
        double vertX, vertY;                /* Position of arrowhead vertex. */
        
        last = lmPtr->numWorldPts - 1;
        p = outlinePts[last];
        q = outlinePts[last-1];
        points = lmPtr->lastArrow;
        points[0].x = points[5].x = p.x;
        points[0].y = points[5].y = p.y;
        dx = points[0].x - q.x;
        dy = points[0].y - q.y;

        length = hypot(dx, dy);
        if (length == 0) {
            sinTheta = cosTheta = 0.0;
        } else {
            sinTheta = dy/length;
            cosTheta = dx/length;
        }

        vertX = points[0].x - shapeA*cosTheta;
        vertY = points[0].y - shapeA*sinTheta;
        temp = shapeC*sinTheta;
        points[1].x = points[0].x - shapeB*cosTheta + temp;
        points[4].x = points[1].x - 2*temp;
        temp = shapeC*cosTheta;
        points[1].y = points[0].y - shapeB*sinTheta - temp;
        points[4].y = points[1].y + 2*temp;
        points[2].x = points[1].x*fracHeight + vertX*(1.0-fracHeight);
        points[2].y = points[1].y*fracHeight + vertY*(1.0-fracHeight);
        points[3].x = points[4].x*fracHeight + vertX*(1.0-fracHeight);
        points[3].y = points[4].y*fracHeight + vertY*(1.0-fracHeight);
        outlinePts[last].x = points[0].x - backup*cosTheta;
        outlinePts[last].y = points[0].y - backup*sinTheta;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * MapLineMarkerProc --
 *
 *      Calculate the layout position for a line marker.  Positional
 *      information is saved in the marker.  The line positions are stored
 *      in an array of points (malloc'ed).
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MapLineMarkerProc(Marker *markerPtr)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;
    Segment2d *segments, *segPtr;
    Point2d p, q;
    Region2d extents;
    Point2d *outlinePts;
    int i;

    lmPtr->numSegments = 0;
    if (lmPtr->segments != NULL) {
        Blt_Free(lmPtr->segments);
    }
    if (markerPtr->numWorldPts < 2) {
        return;                         /* Too few points */
    }
    GraphExtents(markerPtr, &extents);

    outlinePts = Blt_AssertMalloc(markerPtr->numWorldPts * sizeof(Point2d));
    for (i = 0; i < markerPtr->numWorldPts; i++) {
        outlinePts[i] = MapPoint(lmPtr->worldPts + i, &lmPtr->axes);
        outlinePts[i].x += markerPtr->xOffset;
        outlinePts[i].y += markerPtr->yOffset;
    }
    MapArrows(lmPtr, outlinePts);
    /* 
     * Allow twice the number of world coordinates. The line will
     * represented as series of line segments, not one continous polyline.
     * This is because clipping against the plot area may chop the line
     * into several disconnected segments.
     */
    segments = Blt_AssertMalloc(markerPtr->numWorldPts * sizeof(Segment2d));
    p = outlinePts[0];
    segPtr = segments;
    for (i = 1; i < markerPtr->numWorldPts; i++) {
        q = outlinePts[i];
        if (Blt_LineRectClip(&extents, &p, &q)) {
            segPtr->p = p;
            segPtr->q = q;
            segPtr++;
        }
        p = q;
    }
    Blt_Free(outlinePts);
    lmPtr->numSegments = segPtr - segments;
    lmPtr->segments = segments;
    markerPtr->offScreen = (lmPtr->numSegments == 0);
}

static int
PointInLineMarkerProc(Marker *markerPtr, Point2d *samplePtr)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;

    return Blt_PointInSegments(samplePtr, lmPtr->segments, lmPtr->numSegments, 
           (double)markerPtr->obj.graphPtr->halo);
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaInLineMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInLineMarkerProc(Marker *markerPtr, Region2d *rgnPtr, int enclosed)
{
    if (markerPtr->numWorldPts < 2) {
        return FALSE;
    }
    if (enclosed) {
        Point2d *pp, *pend;

        for (pp = markerPtr->worldPts, pend = pp + markerPtr->numWorldPts; 
             pp < pend; pp++) {
            Point2d p;

            p = MapPoint(pp, &markerPtr->axes);
            if ((p.x < rgnPtr->left) && (p.x > rgnPtr->right) &&
                (p.y < rgnPtr->top) && (p.y > rgnPtr->bottom)) {
                return FALSE;
            }
        }
        return TRUE;                    /* All points inside bounding
                                         * box. */
    } else {
        int count;
        Point2d *pp, *pend;

        count = 0;
        for (pp = markerPtr->worldPts, pend = pp + (markerPtr->numWorldPts-1); 
                pp < pend; pp++) {
            Point2d p, q;

            p = MapPoint(pp, &markerPtr->axes);
            q = MapPoint(pp + 1, &markerPtr->axes);
            if (Blt_LineRectClip(rgnPtr, &p, &q)) {
                count++;
            }
        }
        return (count > 0);             /* At least 1 segment passes
                                         * through region. */
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawLineMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static void
DrawLineMarkerProc(Marker *markerPtr, Drawable drawable)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (lmPtr->numSegments > 0) {
        Blt_DrawSegments2d(graphPtr->display, drawable, lmPtr->gc, 
                lmPtr->segments, lmPtr->numSegments);
    }
    if (lmPtr->arrowFlags & ARROWS_FIRST) {
        XPoint points[6];
        int i;

        for (i = 0; i < 6; i++) {
            points[i].x = lmPtr->firstArrow[i].x;
            points[i].y = lmPtr->firstArrow[i].y;
        }
        XFillPolygon(graphPtr->display, drawable, lmPtr->gc, points, 
                6, Complex, CoordModeOrigin);
    }
    if (lmPtr->arrowFlags & ARROWS_LAST) {
        XPoint points[6];
        int i;

        for (i = 0; i < 6; i++) {
            points[i].x = lmPtr->lastArrow[i].x;
            points[i].y = lmPtr->lastArrow[i].y;
        }
        XFillPolygon(graphPtr->display, drawable, lmPtr->gc, points, 
                6, Complex, CoordModeOrigin);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureLineMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a line
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as line width, colors, dashes,
 *      etc. get set for markerPtr; old resources get freed, if there were
 *      any.  The marker is eventually redisplayed.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ConfigureLineMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    LineMarker *lmPtr = (LineMarker *)markerPtr;
    GC newGC;
    XGCValues gcValues;
    unsigned long gcMask;
    Drawable drawable;

    drawable = Tk_WindowId(graphPtr->tkwin);
    if ((lmPtr->fastRedraw) && (lmPtr->gc != NULL) && (drawable != None)) {
        /* This effectively erases the old line,*/
        DrawLineMarkerProc(markerPtr, drawable);
    }

    lmPtr->fastRedraw = ((lmPtr->xor) && 
                         (lmPtr->outlineColor == NULL));
    newGC = NULL;
    if (lmPtr->fillColor != NULL) {
        unsigned long bgPixel, fgPixel;
        
        if (graphPtr->plotBg == NULL) {
            /* The graph's color option may not have been set yet */
            bgPixel = WhitePixelOfScreen(Tk_Screen(graphPtr->tkwin));
        } else {
            bgPixel = Blt_Bg_BorderColor(graphPtr->plotBg)->pixel;
        }
        fgPixel = lmPtr->fillColor->pixel;
        gcMask = (GCLineWidth | GCLineStyle | GCForeground | GCBackground |
                  GCCapStyle | GCJoinStyle);
        gcValues.foreground = fgPixel;
        gcValues.background = bgPixel;
        gcValues.cap_style = lmPtr->capStyle;
        gcValues.join_style = lmPtr->joinStyle;
        gcValues.line_style = LineSolid;
        gcValues.dash_offset = 0;
        gcValues.line_width = LineWidth(lmPtr->lineWidth);
        if (lmPtr->outlineColor != NULL) {
             gcValues.background = lmPtr->outlineColor->pixel;
        } else if (lmPtr->xor) {
            gcMask |= GCFunction;
            gcValues.function = GXxor;
            gcValues.foreground = fgPixel ^ bgPixel;
         }
        if (LineIsDashed(lmPtr->dashes)) {
            gcValues.line_style = (lmPtr->outlineColor == NULL)
                ? LineOnOffDash : LineDoubleDash;
        }
        newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
        if (LineIsDashed(lmPtr->dashes)) {
            Blt_SetDashes(graphPtr->display, newGC, &lmPtr->dashes);
        }
    }
    if (lmPtr->gc != NULL) {
        Blt_FreePrivateGC(graphPtr->display, lmPtr->gc);
    }
    lmPtr->gc = newGC;
    
    if ((lmPtr->fastRedraw) && ((graphPtr->flags & RESET_AXES) == 0)) {
        MapLineMarkerProc(markerPtr);
        DrawLineMarkerProc(markerPtr, drawable);
        return TCL_OK;
    }
    lmPtr->fastRedraw = FALSE;
    if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                           "-arrows", "-arrowshape", "-coords",
                           "-linewidth", "-map*", "-*offset", (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
    lmPtr->flags |= MAP_PENDING;
    if (lmPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    graphPtr->flags |= MAP_PENDING;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * LineMarkerToPostScriptProc --
 *
 *      Prints postscript commands to display the connect line.  Dashed
 *      lines need to be handled specially, especially if a background
 *      color is designated.
 *
 * Results:
 *      None.
 *
 * Side effects:
  *     PostScript output commands are saved in the interpreter
 *      (infoPtr->interp) result field.
 *
 *---------------------------------------------------------------------------
 */
static void
LineMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;

    if (lmPtr->numSegments > 0) {

        Blt_Ps_XSetLineAttributes(ps, lmPtr->fillColor, 
                lmPtr->lineWidth, &lmPtr->dashes, lmPtr->capStyle,
                lmPtr->joinStyle);

        if ((LineIsDashed(lmPtr->dashes)) && (lmPtr->outlineColor != NULL)) {
            Blt_Ps_Append(ps, "/DashesProc {\n  gsave\n    ");
            Blt_Ps_XSetBackground(ps, lmPtr->outlineColor);
            Blt_Ps_Append(ps, "    ");
            Blt_Ps_XSetDashes(ps, (Blt_Dashes *)NULL);
            Blt_Ps_VarAppend(ps,
                             "stroke\n",
                             "  grestore\n",
                             "} def\n", (char *)NULL);
        } else {
            Blt_Ps_Append(ps, "/DashesProc {} def\n");
        }
        Blt_Ps_DrawSegments2d(ps, lmPtr->numSegments, lmPtr->segments);
    }
    if (lmPtr->arrowFlags & ARROWS_FIRST) {
        Blt_Ps_Polygon(ps, lmPtr->firstArrow, 6);
        Blt_Ps_Append(ps, "  fill\n");
    }
    if (lmPtr->arrowFlags & ARROWS_LAST) {
        Blt_Ps_Polygon(ps, lmPtr->lastArrow, 6);
        Blt_Ps_Append(ps, "  fill\n");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * LineMarkerToPdfProc --
 *
 *      Prints PDF commands to display the connect line.  Dashed lines need
 *      to be handled specially, especially if a background color is
 *      designated.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
LineMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;

    if (lmPtr->numSegments > 0) {

        Blt_Pdf_XSetLineAttributes(pdf, lmPtr->fillColor, 
                lmPtr->lineWidth, &lmPtr->dashes, lmPtr->capStyle,
                lmPtr->joinStyle);
        Blt_Pdf_DrawSegments2d(pdf, lmPtr->numSegments, lmPtr->segments);

        if ((LineIsDashed(lmPtr->dashes)) && (lmPtr->outlineColor != NULL)) {
            Blt_Pdf_SetFillColor(pdf, lmPtr->outlineColor);
            Blt_Pdf_Append(pdf, "    ");
            Blt_Pdf_XSetDashes(pdf, (Blt_Dashes *)NULL);
            Blt_Pdf_DrawSegments2d(pdf, lmPtr->numSegments, lmPtr->segments);
        }
    }
    if (lmPtr->arrowFlags & ARROWS_FIRST) {
        Blt_Pdf_Polygon(pdf, 6, lmPtr->firstArrow);
        Blt_Pdf_Append(pdf, "  b\n");
    }
    if (lmPtr->arrowFlags & ARROWS_LAST) {
        Blt_Pdf_Polygon(pdf, 6, lmPtr->lastArrow);
        Blt_Pdf_Append(pdf, "  b\n");
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * LineMarkerToSvg --
 *
 *      Prints SVG commands to display the connect line.  Dashed lines need
 *      to be handled specially, especially if a background color is
 *      designated.
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
LineMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    LineMarker *lmPtr = (LineMarker *)markerPtr;

    if (lmPtr->numSegments > 0) {
        Blt_Svg_XSetLineAttributes(svg, lmPtr->fillColor, 
                lmPtr->lineWidth, &lmPtr->dashes, lmPtr->capStyle,
                lmPtr->joinStyle);
        Blt_Svg_DrawSegments2d(svg, lmPtr->numSegments, lmPtr->segments);

        if ((LineIsDashed(lmPtr->dashes)) && (lmPtr->outlineColor != NULL)) {
            Blt_Svg_SetStrokeColor(svg, lmPtr->outlineColor);
            Blt_Svg_XSetDashes(svg, (Blt_Dashes *)NULL);
            Blt_Svg_DrawSegments2d(svg, lmPtr->numSegments, lmPtr->segments);
        }
    }
    if (lmPtr->arrowFlags & ARROWS_FIRST) {
        Blt_Svg_SetFillColor(svg, lmPtr->fillColor);
        Blt_Svg_Polygon(svg, 6, lmPtr->firstArrow);
    }
    if (lmPtr->arrowFlags & ARROWS_LAST) {
        Blt_Svg_SetFillColor(svg, lmPtr->fillColor);
        Blt_Svg_Polygon(svg, 6, lmPtr->lastArrow);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * FreePolygonMarkerProc --
 *
 *      Release memory and resources allocated for the polygon element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Everything associated with the polygon element is freed up.
 *
 *---------------------------------------------------------------------------
 */
static void
FreePolygonMarkerProc(Marker *markerPtr)
{
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (pmPtr->fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, pmPtr->fillGC);
    }
    if (pmPtr->outlineGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, pmPtr->outlineGC);
    }
    if (pmPtr->stippleGC != NULL) {
        Tk_FreeGC(graphPtr->display, pmPtr->stippleGC);
    }
    if (pmPtr->fillPts != NULL) {
        Blt_Free(pmPtr->fillPts);
    }
    if (pmPtr->outlineSegments != NULL) {
        Blt_Free(pmPtr->outlineSegments);
    }
    if (pmPtr->screenPts != NULL) {
        Blt_Free(pmPtr->screenPts);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * CreatePolygonMarkerProc --
 *
 *      Allocate memory and initialize methods for the new polygon marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the polygon marker structure.
 *
 * -------------------------------------------------------------------------- 
 */
static Marker *
CreatePolygonMarkerProc(void)
{
    PolygonMarker *pmPtr;

    pmPtr = Blt_AssertCalloc(1, sizeof(PolygonMarker));
    pmPtr->classPtr = &polygonMarkerClass;
    pmPtr->joinStyle = JoinMiter;
    return (Marker *)pmPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigurePolygonMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a polygon
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as polygon color, dashes,
 *      fillstyle, etc. get set for markerPtr; old resources get freed, if
 *      there were any.  The marker is eventually redisplayed.
 *
 * -------------------------------------------------------------------------- 
 */
/*ARGSUSED*/
static int
ConfigurePolygonMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;
    GC newGC;
    XGCValues gcValues;
    unsigned long gcMask;
    Drawable drawable;

    drawable = Tk_WindowId(graphPtr->tkwin);

     if ((pmPtr->fastRedraw) && (pmPtr->outlineGC != None)) {
        /* This effectively erases the old rectangle,*/
         DrawPolygonMarkerProc(markerPtr, drawable);
     }

     pmPtr->fastRedraw = ((pmPtr->xor) &&
                          (pmPtr->fillColor == NULL) &&
                          (pmPtr->offDashColor == NULL) &&
                          (pmPtr->stipple == None));

    newGC = NULL;
     if (pmPtr->outlineColor != NULL) {
         unsigned long bgPixel, fgPixel;
         
         if (graphPtr->plotBg == NULL) {
             /* The graph's color option may not have been set yet */
             bgPixel = WhitePixelOfScreen(Tk_Screen(graphPtr->tkwin));
         } else {
             bgPixel = Blt_Bg_BorderColor(graphPtr->plotBg)->pixel;
         }
         fgPixel = pmPtr->outlineColor->pixel;
         gcMask = (GCLineWidth | GCLineStyle | GCForeground | GCBackground |
                   GCJoinStyle);
         gcValues.foreground = fgPixel;
         gcValues.background = bgPixel;
         gcValues.join_style = pmPtr->joinStyle;
         gcValues.line_style = LineSolid;
         gcValues.dash_offset = 0;
         gcValues.line_width = LineWidth(pmPtr->lineWidth);
         if (pmPtr->offDashColor != NULL) {
             gcValues.background = pmPtr->offDashColor->pixel;
         } else if (pmPtr->xor) {
             gcMask |= GCFunction;
             gcValues.function = GXxor;
             gcValues.foreground = fgPixel ^ bgPixel;
         }
         if (LineIsDashed(pmPtr->dashes)) {
             gcValues.line_style = (pmPtr->offDashColor == NULL)
                 ? LineOnOffDash : LineDoubleDash;
         }
         newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
         if (LineIsDashed(pmPtr->dashes)) {
             Blt_SetDashes(graphPtr->display, newGC, &pmPtr->dashes);
         }
     }
     if (pmPtr->outlineGC != NULL) {
         Blt_FreePrivateGC(graphPtr->display, pmPtr->outlineGC);
     }
     pmPtr->outlineGC = newGC;
     
     newGC = NULL;
     if (pmPtr->fillColor != NULL) {
         gcMask = GCForeground;
         gcValues.foreground = pmPtr->fillColor->pixel;
         newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
     }
     if (pmPtr->fillGC != NULL) {
         Tk_FreeGC(graphPtr->display, pmPtr->fillGC);
     }
     pmPtr->fillGC = newGC;
     
     newGC = NULL;
     if (pmPtr->stipple != None) {
         gcMask = (GCStipple | GCFillStyle | GCForeground);
         gcValues.background = None;
         gcValues.foreground = pmPtr->stippleColor->pixel;
         gcValues.stipple = pmPtr->stipple;
         gcValues.fill_style = FillStippled;
         newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
     }
     if (pmPtr->stippleGC != NULL) {
         Tk_FreeGC(graphPtr->display, pmPtr->stippleGC);
     }
     pmPtr->stippleGC = newGC;
     
     if ((pmPtr->fastRedraw) && !(graphPtr->flags & RESET_AXES)) {
         MapPolygonMarkerProc(markerPtr);
         DrawPolygonMarkerProc(markerPtr, drawable);
         return TCL_OK;
     }
     pmPtr->fastRedraw = FALSE;
     if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                           "-coords", "-linewidth", "-map*", "-*offset",
                            (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
     if (pmPtr->drawUnder) {
         graphPtr->flags |= ELEMENT_CACHE_DIRTY;
     }
     graphPtr->flags |= RESET_WORLD;
     Blt_Graph_EventuallyRedraw(graphPtr);
     return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapPolygonMarkerProc --
 *
 *      Calculate the layout position for a polygon marker.  Positional
 *      information is saved in the polygon in an array of points
 *      (malloc'ed).
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MapPolygonMarkerProc(Marker *markerPtr)
{
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;
    Point2d *screenPts;
    Region2d extents;
    int numScreenPts;

    if (pmPtr->outlineSegments != NULL) {
        Blt_Free(pmPtr->outlineSegments);
        pmPtr->outlineSegments = NULL;
        pmPtr->numOutlineSegments = 0;
    }
    if (pmPtr->fillPts != NULL) {
        Blt_Free(pmPtr->fillPts);
        pmPtr->fillPts = NULL;
        pmPtr->numFillPts = 0;
    }
    if (pmPtr->screenPts != NULL) {
        Blt_Free(pmPtr->screenPts);
        pmPtr->screenPts = NULL;
    }
    if (markerPtr->numWorldPts < 3) {
        return;                         /* Too few points */
    }

    /* 
     * Allocate and fill a temporary array to hold the screen coordinates of
     * the polygon.
     */
    numScreenPts = markerPtr->numWorldPts + 1;
    screenPts = Blt_AssertMalloc((numScreenPts + 1) * sizeof(Point2d));
    {
        Point2d *sp, *dp, *send;

        dp = screenPts;
        for (sp = markerPtr->worldPts, send = sp + markerPtr->numWorldPts; 
             sp < send; sp++) {
            *dp = MapPoint(sp, &markerPtr->axes);
            dp->x += markerPtr->xOffset;
            dp->y += markerPtr->yOffset;
            dp++;
        }
        *dp = screenPts[0];
    }
    GraphExtents(markerPtr, &extents);
    markerPtr->offScreen = TRUE;
    {
        Point2d *fillPts;
        int n;

        fillPts = Blt_AssertMalloc(sizeof(Point2d) * numScreenPts * 3);
        n = Blt_PolyRectClip(&extents, screenPts, markerPtr->numWorldPts,
                fillPts);
        if (n < 3) { 
            Blt_Free(fillPts);
        } else {
            pmPtr->numFillPts = n;
            pmPtr->fillPts = fillPts;
            markerPtr->offScreen = FALSE;
        }
    }
    if ((pmPtr->outlineColor != NULL) && (pmPtr->lineWidth > 0)) { 
        Segment2d *outlineSegments;
        Segment2d *segPtr;
        Point2d *sp, *send;

        /* 
         * Generate line segments representing the polygon outline.  The
         * resulting outline may or may not be closed due to viewport
         * clipping.
         */
        outlineSegments = Blt_Malloc(numScreenPts * sizeof(Segment2d));
        if (outlineSegments == NULL) {
            return;                     /* Can't allocate point array */
        }
        /* 
         * Note that this assumes that the point array contains an extra
         * point that closes the polygon.
         */
        segPtr = outlineSegments;
        for (sp = screenPts, send = sp + (numScreenPts - 1); sp < send; sp++) {
            segPtr->p = sp[0];
            segPtr->q = sp[1];
            if (Blt_LineRectClip(&extents, &segPtr->p, &segPtr->q)) {
                segPtr++;
            }
        }
        pmPtr->numOutlineSegments = segPtr - outlineSegments;
        pmPtr->outlineSegments = outlineSegments;
        if (pmPtr->numOutlineSegments > 0) {
            markerPtr->offScreen = FALSE;
        }
    }
    pmPtr->screenPts = screenPts;
}

#ifdef notdef

static int
GradientCalcProc(ClientData clientData, int x, int y, double *valuePtr)
{
    Graph *graphPtr;
    PolygonMarker *markerPtr = clientData;
    double value;
    Point2d point;
    AxisRange *rangePtr;
    
    /* 
     * Compute length of the difference in the y direction.
     * Find the vertical segment of the polygon that intersects 
     * y y 
     */
    graphPtr = elemPtr->obj.graphPtr;
    point = Blt_Graph_InvMap2D(graphPtr, x, y, &elemPtr->axes);
    rangePtr = &elemPtr->zAxisPtr->dataRange;
    if (elemPtr->zAxisPtr->obj.classId == CID_AXIS_Y) {
        value = point.y;
    } else if (elemPtr->zAxisPtr->obj.classId == CID_AXIS_X) {
        value = point.x;
    } else {
        return TCL_ERROR;
    }
    *valuePtr = (value - rangePtr->min) / rangePtr->range;
    return TCL_OK;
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
DrawGradientPolygon(Graph *graphPtr, Drawable drawable,
                    PolygonMarker *markerPtr, int n, XPoint *points)
{
    Blt_PaintBrush brush;
    Blt_Painter painter;
    Blt_Picture bg;
    Point2d *vertices;
    int i;
    int w, h;
    int x1, x2, y1, y2;

    if (n < 3) {
        return;                         /* Not enough points for polygon */
    }
    if (markerPtr->palette == NULL) {
        return;                         /* No palette defined. */
    }
    /* Grab the rectangular background that covers the polygon. */
    GetPolygonBBox(points, n, &x1, &x2, &y1, &y2);
    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    bg = Blt_CreatePicture(w, h);
    if (bg == NULL) {
        return;                         /* Background is obscured. */
    }
    Blt_BlankPicture(bg, 0x0);
    vertices = Blt_AssertMalloc(n * sizeof(Point2d));
    /* Translate the polygon */
    for (i = 0; i < n; i++) {
        vertices[i].x = points[i].x - x1;
        vertices[i].y = points[i].y - y1;
    }
    brush = Blt_NewLinearGradientBrush();
    Blt_SetBrushOrigin(brush, -x1, -y1);
    Blt_SetLinearGradientBrushPalette(brush, markerPtr->palette);
    Blt_SetLinearGradientBrushCalcProc(brush, GradientCalcProc, markerPtr);
    Blt_PaintPolygon(bg, n, vertices, brush);
    Blt_FreeBrush(brush);
    Blt_Free(vertices);
    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    Blt_PaintPicture(painter, drawable, bg, 0, 0, w, h, x1, y1);
    Blt_FreePicture(bg);
}
#endif

static void
DrawPolygonMarkerProc(Marker *markerPtr, Drawable drawable)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;

    /* Draw polygon fill region */
    if (pmPtr->numFillPts > 0) {
        XPoint *dp, *points;
        Point2d *sp, *send;
        
        points = Blt_Malloc(pmPtr->numFillPts * sizeof(XPoint));
        if (points == NULL) {
            return;
        }
        dp = points;
        for (sp = pmPtr->fillPts, send = sp + pmPtr->numFillPts; sp < send; 
             sp++) {
            dp->x = (short int)sp->x;
            dp->y = (short int)sp->y;
            dp++;
        }
        if (pmPtr->fillColor != NULL) {
            XFillPolygon(graphPtr->display, drawable, pmPtr->fillGC, points, 
                         pmPtr->numFillPts, Complex, CoordModeOrigin);
        }
        if (pmPtr->stipple != None) {
            XFillPolygon(graphPtr->display, drawable, pmPtr->stippleGC, points, 
                         pmPtr->numFillPts, Complex, CoordModeOrigin);
        }
        Blt_Free(points);
    }
    /* and then the outline */
    if ((pmPtr->numOutlineSegments > 0) && (pmPtr->lineWidth > 0) && 
        (pmPtr->outlineColor != NULL)) {
        Blt_DrawSegments2d(graphPtr->display, drawable, pmPtr->outlineGC,
            pmPtr->outlineSegments, pmPtr->numOutlineSegments);
    }
}


static void
PolygonMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;

    /*
     * Options:  fg bg
     *                      Draw outline only.
     *           x          Draw solid or stipple.
     *           x  x       Draw solid or stipple.
     */
    
    /* Create a path to use for both the polygon and its outline. */
    Blt_Ps_Polyline(ps, pmPtr->numFillPts, pmPtr->fillPts);
    
    /* If the background fill color was specified, draw the polygon in
     * a solid fashion with that color.  */
    if (pmPtr->fillColor != NULL) {
        Blt_Ps_XSetBackground(ps, pmPtr->fillColor);
        Blt_Ps_Append(ps, "gsave fill grestore\n");
    }
    if (pmPtr->stipple != None) {
        Blt_Ps_XSetForeground(ps, pmPtr->stippleColor);
        Blt_Ps_StippleFill(ps, graphPtr->display, pmPtr->stipple);
    }
    /* Draw the outline in the foreground color.  */
    if ((pmPtr->lineWidth > 0) && (pmPtr->outlineColor != NULL)) {

        /*  Set up the line attributes.  */
        Blt_Ps_XSetLineAttributes(ps, pmPtr->outlineColor,
            pmPtr->lineWidth, &pmPtr->dashes, CapButt, pmPtr->joinStyle);

        /*  
         * Define on-the-fly a PostScript macro "DashesProc" that will be
         * executed for each call to the Polygon drawing routine.  If the
         * line isn't dashed, simply make this an empty definition.
         */
        if ((pmPtr->offDashColor != NULL) && (LineIsDashed(pmPtr->dashes))) {
            Blt_Ps_Append(ps, "/DashesProc {\ngsave\n    ");
            Blt_Ps_XSetBackground(ps, pmPtr->offDashColor);
            Blt_Ps_Append(ps, "    ");
            Blt_Ps_XSetDashes(ps, (Blt_Dashes *)NULL);
            Blt_Ps_Append(ps, "stroke\n  grestore\n} def\n");
        } else {
            Blt_Ps_Append(ps, "/DashesProc {} def\n");
        }
        Blt_Ps_DrawSegments2d(ps, pmPtr->numOutlineSegments,
                              pmPtr->outlineSegments);
    }
}

/* 
 *     Fill color Outline color   Stipple
 *     fg   bg    fg  bg
 *     no   no    no  no          no              Invisible
 *     no   no    no  no          yes             Invisible
 *     yes  no    no  no          no              Solid, no outline.
 *     yes  no    no  no          yes             Stipple see thru, no outline.
 *     yes  yes   no  no          no              Solid, no outline.
 *     yes  yes   no  no          yes             Stipple 2 colors, no outline.
 *     yes  yes   yes no          no              Solid + outline (dashed)
 *     yes  yes   yes no          yes             Stipple 2 color + outline 
 *                                                (dashed)
 *     yes  yes   yes yes         no              Solid + outline (2 color)
 *     yes  yes   yes yes         yes             Stipple 2 color + 2 color line
 */     
static void
PolygonMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;

    if ((pmPtr->fillColor == NULL) && (pmPtr->outlineColor == NULL)) {
        return;                         /* Invisible marker. */
    }
    if (pmPtr->fillColor != NULL) {
        Blt_Pdf_Append(pdf, "% Polygon marker filled background\n");
        /* Solid fill background. */
        Blt_Pdf_SetFillColor(pdf, pmPtr->fillColor);
        Blt_Pdf_Polyline(pdf, pmPtr->numFillPts, pmPtr->fillPts);
        Blt_Pdf_Append(pdf, "f\n");
    }
    if (pmPtr->stipple != None) {
        Blt_Pdf_Append(pdf, "% Polygon marker filled foreground\n");
        Blt_Pdf_SetStipple(pdf, graphPtr->display, pmPtr->stipple,
                           pmPtr->stippleColor);
        Blt_Pdf_Polyline(pdf, pmPtr->numFillPts, pmPtr->fillPts);
        Blt_Pdf_Append(pdf, "  b\n");
    }
    /* Draw the outline in the foreground color.  */
    if ((pmPtr->lineWidth > 0) && (pmPtr->numOutlineSegments > 0)) {
        Blt_Pdf_Append(pdf, "% Polygon marker outline\n");
        Blt_Pdf_XSetLineWidth(pdf, pmPtr->lineWidth);
        Blt_Pdf_XSetJoinStyle(pdf, pmPtr->joinStyle);
        if (pmPtr->offDashColor != NULL) {
            Blt_Pdf_SetStrokeColor(pdf, pmPtr->offDashColor);
            Blt_Pdf_XSetDashes(pdf, NULL);
            Blt_Pdf_DrawSegments2d(pdf, pmPtr->numOutlineSegments,
                pmPtr->outlineSegments);
            Blt_Pdf_Format(pdf, "  s\n");
        }
        if (pmPtr->outlineColor != NULL) {
            Blt_Pdf_SetStrokeColor(pdf, pmPtr->outlineColor);
            Blt_Pdf_XSetDashes(pdf, &pmPtr->dashes);
            Blt_Pdf_DrawSegments2d(pdf, pmPtr->numOutlineSegments,
                pmPtr->outlineSegments);
            Blt_Pdf_Format(pdf, "  s\n");
        }            
    }
}

/* 
 *     Fill color Outline color   Stipple
 *     fg   bg    fg  bg
 *     no   no    no  no          no              Invisible
 *     no   no    no  no          yes             Invisible
 *     yes  no    no  no          no              Solid, no outline.
 *     yes  no    no  no          yes             Stipple see thru, no outline.
 *     yes  yes   no  no          no              Solid, no outline.
 *     yes  yes   no  no          yes             Stipple 2 colors, no outline.
 *     yes  yes   yes no          no              Solid + outline (dashed)
 *     yes  yes   yes no          yes             Stipple 2 color + outline 
 *                                                (dashed)
 *     yes  yes   yes yes         no              Solid + outline (2 color)
 *     yes  yes   yes yes         yes             Stipple 2 color + 2 color line
 */     
static void
PolygonMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;

    if ((pmPtr->fillColor == NULL) && (pmPtr->outlineColor == NULL)) {
        return;                         /* Invisible marker. */
    }
    if (pmPtr->fillColor != NULL) {
        Blt_Svg_Append(svg, "<!-- Polygon marker filled background -->\n");
        /* Solid fill background. */
        Blt_Svg_SetFillColor(svg, pmPtr->fillColor);
        Blt_Svg_Polygon(svg, pmPtr->numFillPts, pmPtr->fillPts);
    }
    if (pmPtr->stipple != None) {
        double x1, y1, x2, y2;
        
        Blt_Svg_Append(svg, "<!-- Polygon marker filled foreground -->\n");
        Blt_GetPolygonBoundingBox(pmPtr->fillPts, pmPtr->numFillPts, &x1, &y1,
                &x2, &y2);
        Blt_Svg_SetFillColor(svg, pmPtr->stippleColor);
        Blt_Svg_SetStipple(svg, graphPtr->display, pmPtr->stipple,
                           x1, y1, x2-x2, y2-y1);
        Blt_Svg_Polygon(svg, pmPtr->numFillPts, pmPtr->fillPts);
    }
    /* Draw the outline in the foreground color.  */
    if ((pmPtr->lineWidth > 0) && (pmPtr->numOutlineSegments > 0)) {
        Blt_Svg_Append(svg, "<!-- Polygon marker outline -->\n");
        Blt_Svg_XSetLineWidth(svg, pmPtr->lineWidth);
        Blt_Svg_XSetJoinStyle(svg, pmPtr->joinStyle);
        if (pmPtr->offDashColor != NULL) {
            Blt_Svg_SetStrokeColor(svg, pmPtr->offDashColor);
            Blt_Svg_XSetDashes(svg, NULL);
            Blt_Svg_DrawSegments2d(svg, pmPtr->numOutlineSegments,
                pmPtr->outlineSegments);
        }
        if (pmPtr->outlineColor != NULL) {
            Blt_Svg_SetStrokeColor(svg, pmPtr->outlineColor);
            Blt_Svg_XSetDashes(svg, &pmPtr->dashes);
            Blt_Svg_DrawSegments2d(svg, pmPtr->numOutlineSegments,
                pmPtr->outlineSegments);
        }            
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * PointInPolygonMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
PointInPolygonMarkerProc(Marker *markerPtr, Point2d *samplePtr)
{
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;

    if ((markerPtr->numWorldPts >= 3) && (pmPtr->screenPts != NULL)) {
        return Blt_PointInPolygon(samplePtr, pmPtr->screenPts, 
                markerPtr->numWorldPts + 1);
    }
    return FALSE;
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaInPolygonMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInPolygonMarkerProc(Marker *markerPtr, Region2d *regionPtr, int enclosed)
{
    PolygonMarker *pmPtr = (PolygonMarker *)markerPtr;
    
    if ((markerPtr->numWorldPts >= 3) && (pmPtr->screenPts != NULL)) {
        return Blt_PolygonInRegion(pmPtr->screenPts, markerPtr->numWorldPts, 
                regionPtr, enclosed);
    }
    return FALSE;
}


/*
 *---------------------------------------------------------------------------
 *
 * FreeRectangleMarkerProc --
 *
 *      Release memory and resources allocated for the rectangle element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Everything associated with the rectangle element is freed up.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeRectangleMarkerProc(Marker *markerPtr)
{
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (rmPtr->fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, rmPtr->fillGC);
    }
    if (rmPtr->outlineGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, rmPtr->outlineGC);
    }
    if (rmPtr->stippleGC != NULL) {
        Tk_FreeGC(graphPtr->display, rmPtr->stippleGC);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateRectangleMarkerProc --
 *
 *      Allocate memory and initialize methods for the new rectangle marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the rectangle marker structure.
 *
 * -------------------------------------------------------------------------- 
 */
static Marker *
CreateRectangleMarkerProc(void)
{
    RectangleMarker *rmPtr;

    rmPtr = Blt_AssertCalloc(1, sizeof(RectangleMarker));
    rmPtr->classPtr = &rectangleMarkerClass;
    rmPtr->joinStyle = JoinMiter;
    return (Marker *)rmPtr;
}

static void
DrawRectangleMarker(Marker *markerPtr, Drawable drawable)
{
    Graph *graphPtr;
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;

    if ((rmPtr->numWorldPts != 2) && (rmPtr->offScreen)) {
        return;
    }
    graphPtr = rmPtr->obj.graphPtr;
    if ((rmPtr->numOutlineSegments > 0) && (rmPtr->lineWidth > 0) && 
        (rmPtr->outlineColor != NULL)) {
        Blt_DrawSegments2d(graphPtr->display, drawable, rmPtr->outlineGC,
            rmPtr->outlineSegments, rmPtr->numOutlineSegments);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureRectangleMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a rectangle
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as rectangle color, dashes,
 *      fillstyle, etc. get set for markerPtr; old resources get freed, if
 *      there were any.  The marker is eventually redisplayed.
 *
 * -------------------------------------------------------------------------- 
 */
/*ARGSUSED*/
static int
ConfigureRectangleMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr;
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;
    GC newGC;
    XGCValues gcValues;
    unsigned long gcMask;
    Drawable drawable;
    
    graphPtr = rmPtr->obj.graphPtr;
    drawable = Tk_WindowId(graphPtr->tkwin);

    if ((rmPtr->fastRedraw) && (rmPtr->outlineGC != None)) {
        /* This effectively erases the old rectangle,*/
        DrawRectangleMarker(markerPtr, drawable);
    }

    rmPtr->fastRedraw = ((rmPtr->xor) &&
                         (rmPtr->fillColor == NULL) &&
                         (rmPtr->offDashColor == NULL) &&
                         (rmPtr->stipple == None));

    newGC = NULL;
    if (rmPtr->outlineColor != NULL) {
        unsigned long bgPixel, fgPixel;

        if (graphPtr->plotBg == NULL) {
            /* The graph's color option may not have been set yet */
            bgPixel = WhitePixelOfScreen(Tk_Screen(graphPtr->tkwin));
        } else {
            bgPixel = Blt_Bg_BorderColor(graphPtr->plotBg)->pixel;
        }
        fgPixel = rmPtr->outlineColor->pixel;
        gcMask = (GCForeground | GCBackground | GCLineWidth |
                  GCLineStyle | GCJoinStyle);
        gcValues.background = bgPixel;
        gcValues.foreground = fgPixel;
        if (rmPtr->offDashColor != NULL) {
            gcValues.background = rmPtr->offDashColor->pixel;
        } else if (rmPtr->xor) {
            gcMask |= GCFunction;
            gcValues.function = GXxor;
            gcValues.background = bgPixel;
            gcValues.foreground = fgPixel ^ bgPixel;
        }
        gcValues.join_style = rmPtr->joinStyle;
        gcValues.line_style = LineSolid;
        gcValues.dash_offset = 0;
        gcValues.line_width = LineWidth(rmPtr->lineWidth);
        if (LineIsDashed(rmPtr->dashes)) {
            gcValues.line_style = (rmPtr->offDashColor == NULL)
                ? LineOnOffDash : LineDoubleDash;
        }
        newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
        if (LineIsDashed(rmPtr->dashes)) {
            Blt_SetDashes(graphPtr->display, newGC, &rmPtr->dashes);
        }
    }
    if (rmPtr->outlineGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, rmPtr->outlineGC);
    }
    rmPtr->outlineGC = newGC;

    newGC = NULL;
    if (rmPtr->fillColor != NULL) {
        gcMask = GCForeground;
        gcValues.foreground = rmPtr->fillColor->pixel;
        newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    }
    if (rmPtr->fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, rmPtr->fillGC);
    }
    rmPtr->fillGC = newGC;

    newGC = NULL;
    if (rmPtr->stipple != None) {
        gcMask = (GCStipple | GCFillStyle| GCForeground);
        gcValues.background = None;
        gcValues.foreground = rmPtr->stippleColor->pixel;
        gcValues.stipple = rmPtr->stipple;
        gcValues.fill_style = FillStippled;
        newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    }
    if (rmPtr->stippleGC != NULL) {
        Tk_FreeGC(graphPtr->display, rmPtr->stippleGC);
    }
    rmPtr->stippleGC = newGC;

    if ((rmPtr->fastRedraw) && ((graphPtr->flags & RESET_AXES) == 0)) {
        MapRectangleMarkerProc(markerPtr);
        DrawRectangleMarker(markerPtr, drawable);
        return TCL_OK;
    }
    if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                           "-coords", "-linewidth", "-map*", "-*offset",
                           (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
    rmPtr->flags |= MAP_PENDING;
    if (rmPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    graphPtr->flags |= MAP_PENDING;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapRectangleMarkerProc --
 *
 *      Calculate the layout position for a rectangle marker.  Positional
 *      information is saved in the rectangle in an array of points
 *      (malloc'ed).
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MapRectangleMarkerProc(Marker *markerPtr)
{
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;
    Region2d extents;

    if (rmPtr->numWorldPts != 2) {
        return;                         /* Too few points */
    }
    rmPtr->corner1 = MapPoint(rmPtr->worldPts,     &rmPtr->axes);
    rmPtr->corner2 = MapPoint(rmPtr->worldPts + 1, &rmPtr->axes);

    if (rmPtr->corner1.x > rmPtr->corner2.x) {
        SWAP(rmPtr->corner1.x, rmPtr->corner2.x);
    }
    if (rmPtr->corner1.y > rmPtr->corner2.y) {
        SWAP(rmPtr->corner1.y, rmPtr->corner2.y);
    }
    GraphExtents(markerPtr, &extents);

    rmPtr->offScreen = FALSE;
    if (rmPtr->lineWidth > 0) { 
        Segment2d *s;

        s = rmPtr->outlineSegments;
        /* AB x1, y1 --> x1, y2 */
        s->p.x = rmPtr->corner1.x;
        s->p.y = rmPtr->corner1.y;
        s->q.x = rmPtr->corner1.x;
        s->q.y = rmPtr->corner2.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        /* BC x1, y2 --> x2, y2 */
        s->p.x = rmPtr->corner1.x;
        s->p.y = rmPtr->corner2.y;
        s->q.x = rmPtr->corner2.x;
        s->q.y = rmPtr->corner2.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        /* CD x2, y2 --> x2, y1 */
        s->p.x = rmPtr->corner2.x;
        s->p.y = rmPtr->corner2.y;
        s->q.x = rmPtr->corner2.x;
        s->q.y = rmPtr->corner1.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        /* DA x2, y1 --> x1, y1 */
        s->p.x = rmPtr->corner2.x;
        s->p.y = rmPtr->corner1.y;
        s->q.x = rmPtr->corner1.x;
        s->q.y = rmPtr->corner1.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        rmPtr->numOutlineSegments = s - rmPtr->outlineSegments;
        if (rmPtr->numOutlineSegments > 0) {
            rmPtr->offScreen = FALSE;
        }
    }
    if (rmPtr->corner1.x < extents.left) {
        rmPtr->corner1.x = extents.left;
    }
    if (rmPtr->corner2.x > extents.right) {
        rmPtr->corner2.x = extents.right;
    }
    if (rmPtr->corner1.y < extents.top) {
        rmPtr->corner1.y = extents.top;
    }
    if (rmPtr->corner2.y > extents.bottom) {
        rmPtr->corner2.y = extents.bottom;
    }
    rmPtr->fillPts[0] = rmPtr->corner1;
    rmPtr->fillPts[1] = rmPtr->corner2;
}

#ifdef notdef

static int
GradientCalcProc(ClientData clientData, int x, int y, double *valuePtr)
{
    Graph *graphPtr;
    RectangleMarker *rmPtr = clientData;
    double value;
    Point2d point;
    AxisRange *rangePtr;
    
    /* 
     * Compute length of the difference in the y direction.
     * Find the vertical segment of the rectangle that intersects 
     * y y 
     */
    graphPtr = elemPtr->obj.graphPtr;
    point = Blt_Graph_InvMap2D(graphPtr, x, y, &elemPtr->axes);
    rangePtr = &elemPtr->zAxisPtr->dataRange;
    if (elemPtr->zAxisPtr->obj.classId == CID_AXIS_Y) {
        value = point.y;
    } else if (elemPtr->zAxisPtr->obj.classId == CID_AXIS_X) {
        value = point.x;
    } else {
        return TCL_ERROR;
    }
    *valuePtr = (value - rangePtr->min) / rangePtr->range;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawGradientRectangle --
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawGradientRectangle(Graph *graphPtr, Drawable drawable,
                    RectangleMarker *rmPtr, int n, XPoint *points)
{
    Blt_PaintBrush brush;
    Blt_Painter painter;
    Blt_Picture bg;
    Point2f *vertices;
    int i;
    int w, h;
    int x1, x2, y1, y2;

    if (n < 3) {
        return;                         /* Not enough points for rectangle */
    }
    if (rmPtr->palette == NULL) {
        return;                         /* No palette defined. */
    }
    /* Grab the rectangular background that covers the rectangle. */
    GetRectangleBBox(points, n, &x1, &x2, &y1, &y2);
    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    bg = Blt_CreatePicture(w, h);
    if (bg == NULL) {
        return;                         /* Background is obscured. */
    }
    Blt_BlankPicture(bg, 0x0);
    vertices = Blt_AssertMalloc(n * sizeof(Point2f));
    /* Translate the rectangle */
    for (i = 0; i < n; i++) {
        vertices[i].x = (float)(points[i].x - x1);
        vertices[i].y = (float)(points[i].y - y1);
    }
    
    brush = Blt_NewLinearGradientBrush();
    Blt_SetBrushOrigin(brush, -x1, -y1);
    Blt_SetLinearGradientBrushPalette(brush, rmPtr->palette);
    Blt_SetLinearGradientBrushCalcProc(brush, GradientCalcProc, rmPtr);
    Blt_PaintRectangle(bg, n, vertices, brush);
    Blt_FreeBrush(brush);
    Blt_Free(vertices);
    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    Blt_PaintPicture(painter, drawable, bg, 0, 0, w, h, x1, y1);
    Blt_FreePicture(bg);
}
#endif


static void
DrawRectangleMarkerProc(Marker *markerPtr, Drawable drawable)
{
    Graph *graphPtr;
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;
    int x, y, w, h;

    if (rmPtr->numWorldPts != 2) {
        return;
    }
    graphPtr = rmPtr->obj.graphPtr;
        
    x = (int)rmPtr->fillPts[0].x;
    y = (int)rmPtr->fillPts[0].y;
    w = (int)(rmPtr->fillPts[1].x - rmPtr->fillPts[0].x);
    h = (int)(rmPtr->fillPts[1].y - rmPtr->fillPts[0].y);

    if ((w > 0) && (h > 0)) {
        if (rmPtr->fillColor != NULL) {
            XFillRectangle(graphPtr->display, drawable, rmPtr->fillGC,
                           x, y, w, h);
        }
        if (rmPtr->stipple != None) {
            XFillRectangle(graphPtr->display, drawable, rmPtr->stippleGC,
                           x, y, w, h);
        }
    }
    if ((rmPtr->numOutlineSegments > 0) && (rmPtr->lineWidth > 0) && 
        (rmPtr->outlineColor != NULL)) {
        Blt_DrawSegments2d(graphPtr->display, drawable, rmPtr->outlineGC,
            rmPtr->outlineSegments, rmPtr->numOutlineSegments);
    }
}

static void
RectangleMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;

    if ((rmPtr->numWorldPts != 2) || (rmPtr->offScreen)) {
        return;
    }
    /*
     * Options:  fg bg
     *                      Draw outline only.
     *           x          Draw solid or stipple.
     *           x  x       Draw solid or stipple.
     */
    
    /* Create a path to use for both the rectangle and its outline. */
    Blt_Ps_Rectangle2(ps, rmPtr->fillPts[0].x, rmPtr->fillPts[0].y,
                      rmPtr->fillPts[1].x, rmPtr->fillPts[1].y);
    
    if (rmPtr->fillColor != NULL) {
        /* If the background fill color was specified, draw the rectangle
         * in a solid fashion with that color.  */
        Blt_Ps_XSetBackground(ps, rmPtr->fillColor);
        Blt_Ps_Append(ps, "gsave fill grestore\n");
    }
    if (rmPtr->stipple != None) {
        Blt_Ps_XSetForeground(ps, rmPtr->stippleColor);
        Blt_Ps_StippleFill(ps, graphPtr->display, rmPtr->stipple);
    }

    /* Draw the outline in the foreground color.  */
    if ((rmPtr->lineWidth > 0) && (rmPtr->outlineColor != NULL)) {

        /*  Set up the line attributes.  */
        Blt_Ps_XSetLineAttributes(ps, rmPtr->outlineColor,
            rmPtr->lineWidth, &rmPtr->dashes, CapButt, rmPtr->joinStyle);

        /*  
         * Define on-the-fly a PostScript macro "DashesProc" that will be
         * executed for each call to the Rectangle drawing routine.  If the
         * line isn't dashed, simply make this an empty definition.
         */
        if ((rmPtr->offDashColor != NULL) &&
            (LineIsDashed(rmPtr->dashes))) {
            Blt_Ps_Append(ps, "/DashesProc {\ngsave\n    ");
            Blt_Ps_XSetBackground(ps, rmPtr->offDashColor);
            Blt_Ps_Append(ps, "    ");
            Blt_Ps_XSetDashes(ps, (Blt_Dashes *)NULL);
            Blt_Ps_Append(ps, "stroke\n  grestore\n} def\n");
        } else {
            Blt_Ps_Append(ps, "/DashesProc {} def\n");
        }
        Blt_Ps_DrawSegments2d(ps, rmPtr->numOutlineSegments,
                rmPtr->outlineSegments);
    }
}

static void
RectangleMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;

    if ((rmPtr->numWorldPts != 2) || (rmPtr->offScreen)) {
        return;                         /* Invisible marker. */
    }
    if (rmPtr->fillColor != NULL) {
        Blt_Pdf_Append(pdf, "% Rectangle marker filled background\n");
        /* Solid fill background. */
        Blt_Pdf_SetFillColor(pdf, rmPtr->fillColor);
        Blt_Pdf_Rectangle(pdf, (double)rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[0].y,
                          (double)rmPtr->fillPts[1].x - rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[1].y - rmPtr->fillPts[0].y);
        Blt_Pdf_Append(pdf, "  f\n");
    }
    if (rmPtr->stipple != None) {
        Blt_Pdf_Append(pdf, "% Rectangle marker filled foreground\n");
        Blt_Pdf_SetStipple(pdf, graphPtr->display,
                           rmPtr->stipple, rmPtr->stippleColor);
        Blt_Pdf_Rectangle(pdf, (double)rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[0].y,
                          (double)rmPtr->fillPts[1].x - rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[1].y - rmPtr->fillPts[0].y);
        Blt_Pdf_Append(pdf, "  b\n");
    }
    /* Draw the outline in the foreground color.  */
    if ((rmPtr->lineWidth > 0) && (rmPtr->numOutlineSegments > 0)) {
        Blt_Pdf_Append(pdf, "% Rectangle marker outline\n");
        Blt_Pdf_XSetLineWidth(pdf, rmPtr->lineWidth);
        Blt_Pdf_XSetJoinStyle(pdf, rmPtr->joinStyle);
        if (rmPtr->offDashColor != NULL) {
            Blt_Pdf_SetStrokeColor(pdf, rmPtr->offDashColor);
            Blt_Pdf_XSetDashes(pdf, NULL);
            Blt_Pdf_DrawSegments2d(pdf, rmPtr->numOutlineSegments,
                rmPtr->outlineSegments);
        }
        if (rmPtr->outlineColor != NULL) {
            Blt_Pdf_SetStrokeColor(pdf, rmPtr->outlineColor);
            Blt_Pdf_XSetDashes(pdf, &rmPtr->dashes);
            Blt_Pdf_DrawSegments2d(pdf, rmPtr->numOutlineSegments,
                rmPtr->outlineSegments);
        }            
    }
}

static void
RectangleMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;

    if ((rmPtr->numWorldPts != 2) || (rmPtr->offScreen)) {
        return;                         /* Invisible marker. */
    }
    if (rmPtr->fillColor != NULL) {
        Blt_Svg_Append(svg, "<!-- Rectangle marker filled background -->\n");
        /* Solid fill background. */
        Blt_Svg_SetFillColor(svg, rmPtr->fillColor);
        Blt_Svg_Rectangle(svg, (double)rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[0].y,
                          (double)rmPtr->fillPts[1].x - rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[1].y - rmPtr->fillPts[0].y);
    }
    if (rmPtr->stipple != None) {
        Blt_Svg_Append(svg, "<!-- Rectangle marker filled foreground-->\n");
        Blt_Svg_SetFillColor(svg, rmPtr->stippleColor);
        Blt_Svg_SetStipple(svg, graphPtr->display, rmPtr->stipple, 
                          (double)rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[0].y,
                          (double)rmPtr->fillPts[1].x - rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[1].y - rmPtr->fillPts[0].y);
        Blt_Svg_Rectangle(svg, (double)rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[0].y,
                          (double)rmPtr->fillPts[1].x - rmPtr->fillPts[0].x,
                          (double)rmPtr->fillPts[1].y - rmPtr->fillPts[0].y);
    }
    /* Draw the outline in the foreground color.  */
    if ((rmPtr->lineWidth > 0) && (rmPtr->numOutlineSegments > 0)) {
        Blt_Svg_Append(svg, "<!-- Rectangle marker outline -->\n");
        Blt_Svg_XSetLineWidth(svg, rmPtr->lineWidth);
        Blt_Svg_XSetJoinStyle(svg, rmPtr->joinStyle);
        if (rmPtr->offDashColor != NULL) {
            Blt_Svg_SetStrokeColor(svg, rmPtr->offDashColor);
            Blt_Svg_XSetDashes(svg, NULL);
            Blt_Svg_DrawSegments2d(svg, rmPtr->numOutlineSegments,
                rmPtr->outlineSegments);
        }
        if (rmPtr->outlineColor != NULL) {
            Blt_Svg_SetStrokeColor(svg, rmPtr->outlineColor);
            Blt_Svg_XSetDashes(svg, &rmPtr->dashes);
            Blt_Svg_DrawSegments2d(svg, rmPtr->numOutlineSegments,
                rmPtr->outlineSegments);
        }            
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * PointInRectangleMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
PointInRectangleMarkerProc(Marker *markerPtr, Point2d *p)
{
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;

    return ((p->x >= rmPtr->corner1.x) && (p->x < rmPtr->corner2.x) &&
            (p->y >= rmPtr->corner1.y) && (p->y < rmPtr->corner2.y));
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaInRectangleMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInRectangleMarkerProc(Marker *markerPtr, Region2d *rgnPtr, int enclosed)
{
    RectangleMarker *rmPtr = (RectangleMarker *)markerPtr;
    
    if (enclosed) {
        return ((rmPtr->corner1.x >= rgnPtr->left) &&
                (rmPtr->corner2.x < rgnPtr->right) &&
                (rmPtr->corner1.y >= rgnPtr->top) &&
                (rmPtr->corner2.y < rgnPtr->bottom));
    } else {
        return ((rmPtr->corner1.x >= rgnPtr->right) ||
                (rmPtr->corner2.x < rgnPtr->left) ||
                (rmPtr->corner1.y >= rgnPtr->bottom) ||
                (rmPtr->corner2.y < rgnPtr->top));
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * FreeOvalMarkerProc --
 *
 *      Release memory and resources allocated for the oval element.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Everything associated with the oval element is freed up.
 *
 *---------------------------------------------------------------------------
 */
static void
FreeOvalMarkerProc(Marker *markerPtr)
{
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    Graph *graphPtr = markerPtr->obj.graphPtr;

    if (omPtr->fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, omPtr->fillGC);
    }
    if (omPtr->outlineGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, omPtr->outlineGC);
    }
    if (omPtr->stippleGC != NULL) {
        Tk_FreeGC(graphPtr->display, omPtr->stippleGC);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateOvalMarkerProc --
 *
 *      Allocate memory and initialize methods for the new oval marker.
 *
 * Results:
 *      The pointer to the newly allocated marker structure is returned.
 *
 * Side effects:
 *      Memory is allocated for the oval marker structure.
 *
 * -------------------------------------------------------------------------- 
 */
static Marker *
CreateOvalMarkerProc(void)
{
    OvalMarker *omPtr;

    omPtr = Blt_AssertCalloc(1, sizeof(OvalMarker));
    omPtr->classPtr = &ovalMarkerClass;
    omPtr->joinStyle = JoinMiter;
    return (Marker *)omPtr;
}

static void
DrawOvalMarkerOutline(Marker *markerPtr, Drawable drawable)
{
    OvalMarker *omPtr = (OvalMarker *)markerPtr;

    if ((omPtr->numWorldPts != 2) || (omPtr->offScreen)) {
        return;
    }
    if ((omPtr->lineWidth > 0) && (omPtr->outlineColor != NULL)) {
        Graph *graphPtr;
        int x, y, w, h;

        graphPtr = omPtr->obj.graphPtr;
        x = (int)omPtr->fillPts[0].x;
        y = (int)omPtr->fillPts[0].y;
        w = (int)(omPtr->fillPts[1].x - omPtr->fillPts[0].x);
        h = (int)(omPtr->fillPts[1].y - omPtr->fillPts[0].y);
        XDrawArc(graphPtr->display, drawable, omPtr->outlineGC, x, y, w, h,
                 0, 23040);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureOvalMarkerProc --
 *
 *      This procedure is called to process an objv/objc list, plus the Tk
 *      option database, in order to configure (or reconfigure) a oval
 *      marker.
 *
 * Results:
 *      A standard TCL result.  If TCL_ERROR is returned, then
 *      interp->result contains an error message.
 *
 * Side effects:
 *      Configuration information, such as oval color, dashes,
 *      fillstyle, etc. get set for markerPtr; old resources get freed, if
 *      there were any.  The marker is eventually redisplayed.
 *
 * -------------------------------------------------------------------------- 
 */
/*ARGSUSED*/
static int
ConfigureOvalMarkerProc(Marker *markerPtr)
{
    Graph *graphPtr;
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    GC newGC;
    XGCValues gcValues;
    unsigned long gcMask;
    Drawable drawable;
    
    graphPtr = omPtr->obj.graphPtr;
    drawable = Tk_WindowId(graphPtr->tkwin);

    if ((omPtr->fastRedraw) && (omPtr->outlineGC != None)) {
        /* This effectively erases the old oval,*/
        DrawOvalMarkerOutline(markerPtr, drawable);
    }

    omPtr->fastRedraw = ((omPtr->xor) &&
                         (omPtr->fillColor == NULL) &&
                         (omPtr->offDashColor == NULL) &&
                         (omPtr->stipple == None));

    newGC = NULL;
    if (omPtr->outlineColor != NULL) {
        unsigned long bgPixel, fgPixel;

        if (graphPtr->plotBg == NULL) {
            /* The graph's color option may not have been set yet */
            bgPixel = WhitePixelOfScreen(Tk_Screen(graphPtr->tkwin));
        } else {
            bgPixel = Blt_Bg_BorderColor(graphPtr->plotBg)->pixel;
        }
        fgPixel = omPtr->outlineColor->pixel;
        gcMask = (GCForeground | GCBackground | GCLineWidth |
                  GCLineStyle | GCJoinStyle);
        gcValues.background = bgPixel;
        gcValues.foreground = fgPixel;
        if (omPtr->offDashColor != NULL) {
            gcValues.background = omPtr->offDashColor->pixel;
        } else if (omPtr->xor) {
            gcMask |= GCFunction;
            gcValues.function = GXxor;
            gcValues.background = bgPixel;
            gcValues.foreground = fgPixel ^ bgPixel;
        }
        gcValues.join_style = omPtr->joinStyle;
        gcValues.line_style = LineSolid;
        gcValues.dash_offset = 0;
        gcValues.line_width = LineWidth(omPtr->lineWidth);
        if (LineIsDashed(omPtr->dashes)) {
            gcValues.line_style = (omPtr->offDashColor == NULL)
                ? LineOnOffDash : LineDoubleDash;
        }
        newGC = Blt_GetPrivateGC(graphPtr->tkwin, gcMask, &gcValues);
        if (LineIsDashed(omPtr->dashes)) {
            Blt_SetDashes(graphPtr->display, newGC, &omPtr->dashes);
        }
    }
    if (omPtr->outlineGC != NULL) {
        Blt_FreePrivateGC(graphPtr->display, omPtr->outlineGC);
    }
    omPtr->outlineGC = newGC;

    newGC = NULL;
    if (omPtr->fillColor != NULL) {
        gcMask = GCForeground;
        gcValues.foreground = omPtr->fillColor->pixel;
        newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    }
    if (omPtr->fillGC != NULL) {
        Tk_FreeGC(graphPtr->display, omPtr->fillGC);
    }
    omPtr->fillGC = newGC;

    newGC = NULL;
    if (omPtr->stipple != None) {
        gcMask = (GCStipple | GCFillStyle | GCForeground);
        gcValues.background = None;
        gcValues.foreground = omPtr->stippleColor->pixel;
        gcValues.stipple = omPtr->stipple;
        gcValues.fill_style = FillStippled;
        newGC = Tk_GetGC(graphPtr->tkwin, gcMask, &gcValues);
    }
    if (omPtr->stippleGC != NULL) {
        Tk_FreeGC(graphPtr->display, omPtr->stippleGC);
    }
    omPtr->stippleGC = newGC;

    if ((omPtr->fastRedraw) && ((graphPtr->flags & RESET_AXES) == 0)) {
        MapOvalMarkerProc(markerPtr);
        DrawOvalMarkerOutline(markerPtr, drawable);
        return TCL_OK;
    }
    omPtr->fastRedraw = FALSE;
    if (Blt_ConfigModified(markerPtr->classPtr->configSpecs,
                           "-coords", "-linewidth", "-map*", "-*offset",
                           (char *)NULL)) {
        markerPtr->flags |= MAP_PENDING;
    }
    if (omPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    graphPtr->flags |= RESET_WORLD;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MapOvalMarkerProc --
 *
 *      Calculate the layout position for a oval marker.  Positional
 *      information is saved in the oval in an array of points
 *      (malloc'ed).
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
MapOvalMarkerProc(Marker *markerPtr)
{
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    Region2d extents;

    if (omPtr->numWorldPts != 2) {
        return;                         /* Too few points */
    }
    omPtr->corner1 = MapPoint(omPtr->worldPts,     &omPtr->axes);
    omPtr->corner2 = MapPoint(omPtr->worldPts + 1, &omPtr->axes);

    if (omPtr->corner1.x > omPtr->corner2.x) {
        SWAP(omPtr->corner1.x, omPtr->corner2.x);
    }
    if (omPtr->corner1.y > omPtr->corner2.y) {
        SWAP(omPtr->corner1.y, omPtr->corner2.y);
    }
    GraphExtents(markerPtr, &extents);

    omPtr->offScreen = FALSE;
    if (omPtr->lineWidth > 0) { 
        Segment2d *s;

        s = omPtr->outlineSegments;
        /* AB x1, y1 --> x1, y2 */
        s->p.x = omPtr->corner1.x;
        s->p.y = omPtr->corner1.y;
        s->q.x = omPtr->corner1.x;
        s->q.y = omPtr->corner2.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        /* BC x1, y2 --> x2, y2 */
        s->p.x = omPtr->corner1.x;
        s->p.y = omPtr->corner2.y;
        s->q.x = omPtr->corner2.x;
        s->q.y = omPtr->corner2.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        /* CD x2, y2 --> x2, y1 */
        s->p.x = omPtr->corner2.x;
        s->p.y = omPtr->corner2.y;
        s->q.x = omPtr->corner2.x;
        s->q.y = omPtr->corner1.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        /* DA x2, y1 --> x1, y1 */
        s->p.x = omPtr->corner2.x;
        s->p.y = omPtr->corner1.y;
        s->q.x = omPtr->corner1.x;
        s->q.y = omPtr->corner1.y;
        if (Blt_LineRectClip(&extents, &s->p, &s->q)) {
            s++;
        }
        omPtr->numOutlineSegments = s - omPtr->outlineSegments;
        if (omPtr->numOutlineSegments > 0) {
            omPtr->offScreen = FALSE;
        }
    }
    if (omPtr->corner1.x < extents.left) {
        omPtr->corner1.x = extents.left;
    }
    if (omPtr->corner2.x > extents.right) {
        omPtr->corner2.x = extents.right;
    }
    if (omPtr->corner1.y < extents.top) {
        omPtr->corner1.y = extents.top;
    }
    if (omPtr->corner2.y > extents.bottom) {
        omPtr->corner2.y = extents.bottom;
    }
    omPtr->fillPts[0] = omPtr->corner1;
    omPtr->fillPts[1] = omPtr->corner2;
}

#ifdef notdef

static int
GradientCalcProc(ClientData clientData, int x, int y, double *valuePtr)
{
    Graph *graphPtr;
    OvalMarker *omPtr = clientData;
    double value;
    Point2d point;
    AxisRange *rangePtr;
    
    /* 
     * Compute length of the difference in the y direction.
     * Find the vertical segment of the oval that intersects 
     * y y 
     */
    graphPtr = elemPtr->obj.graphPtr;
    point = Blt_Graph_InvMap2D(graphPtr, x, y, &elemPtr->axes);
    rangePtr = &elemPtr->zAxisPtr->dataRange;
    if (elemPtr->zAxisPtr->obj.classId == CID_AXIS_Y) {
        value = point.y;
    } else if (elemPtr->zAxisPtr->obj.classId == CID_AXIS_X) {
        value = point.x;
    } else {
        return TCL_ERROR;
    }
    *valuePtr = (value - rangePtr->min) / rangePtr->range;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DrawGradientOval --
 *
 * Results:
 *      None.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawGradientOval(Graph *graphPtr, Drawable drawable,
                    OvalMarker *omPtr, int n, XPoint *points)
{
    Blt_PaintBrush brush;
    Blt_Painter painter;
    Blt_Picture bg;
    Point2f *vertices;
    int i;
    int w, h;
    int x1, x2, y1, y2;

    if (n < 3) {
        return;                         /* Not enough points for oval */
    }
    if (omPtr->palette == NULL) {
        return;                         /* No palette defined. */
    }
    /* Grab the rectangular background that covers the oval. */
    GetOvalBBox(points, n, &x1, &x2, &y1, &y2);
    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    bg = Blt_CreatePicture(w, h);
    if (bg == NULL) {
        return;                         /* Background is obscured. */
    }
    Blt_BlankPicture(bg, 0x0);
    vertices = Blt_AssertMalloc(n * sizeof(Point2f));
    /* Translate the oval */
    for (i = 0; i < n; i++) {
        vertices[i].x = (float)(points[i].x - x1);
        vertices[i].y = (float)(points[i].y - y1);
    }
    
    brush = Blt_NewLinearGradientBrush();
    Blt_SetBrushOrigin(brush, -x1, -y1);
    Blt_SetLinearGradientBrushPalette(brush, omPtr->palette);
    Blt_SetLinearGradientBrushCalcProc(brush, GradientCalcProc, omPtr);
    Blt_PaintOval(bg, n, vertices, brush);
    Blt_FreeBrush(brush);
    Blt_Free(vertices);
    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    Blt_PaintPicture(painter, drawable, bg, 0, 0, w, h, x1, y1);
    Blt_FreePicture(bg);
}
#endif

static void
DrawOvalMarkerProc(Marker *markerPtr, Drawable drawable)
{
    Graph *graphPtr;
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    int x, y, w, h;

    if (omPtr->numWorldPts != 2) {
        return;
    }
    graphPtr = omPtr->obj.graphPtr;
        
    x = (int)omPtr->fillPts[0].x;
    y = (int)omPtr->fillPts[0].y;
    w = (int)(omPtr->fillPts[1].x - omPtr->fillPts[0].x);
    h = (int)(omPtr->fillPts[1].y - omPtr->fillPts[0].y);

    if ((w > 0) && (h > 0)) {
        if (omPtr->fillColor != NULL) {
            XFillArc(graphPtr->display, drawable, omPtr->fillGC, x, y, w, h,
                     0, 23040);
        }
        if (omPtr->stipple != None) {
            XFillArc(graphPtr->display, drawable, omPtr->stippleGC, x, y, w, h,
                     0, 23040);
        }
    }
    if ((omPtr->lineWidth > 0) && (omPtr->outlineColor != NULL)) {
        XDrawArc(graphPtr->display, drawable, omPtr->outlineGC, x, y, w, h,
                 0, 23040);
    }
}

static void
OvalMarkerToPostScriptProc(Marker *markerPtr, Blt_Ps ps)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    double x, y, w, h;

    if ((omPtr->numWorldPts != 2) || (omPtr->offScreen)) {
        return;
    }
    /*
     * Options:  fg bg
     *                      Draw outline only.
     *           x          Draw solid or stipple.
     *           x  x       Draw solid or stipple.
     */
    
    w = (omPtr->fillPts[1].x - omPtr->fillPts[0].x);
    h = (omPtr->fillPts[1].y - omPtr->fillPts[0].y);
    x = omPtr->fillPts[0].x + (w * 0.5);
    y = omPtr->fillPts[0].y + (h * 0.5);
    /* Create a path to use for both the oval and its outline. */
    Blt_Ps_Append(ps, "gsave\n");
    Blt_Ps_DrawOval(ps, x, y, w, h);
    
    if (omPtr->fillColor != NULL) {
        /* If the background fill color was specified, draw the oval
         * in a solid fashion with that color.  */
        Blt_Ps_XSetBackground(ps, omPtr->fillColor);
        Blt_Ps_Append(ps, "  gsave fill grestore\n");
    }
    if (omPtr->stipple != None) {
        Blt_Ps_XSetForeground(ps, omPtr->stippleColor);
        Blt_Ps_StippleFill(ps, graphPtr->display, omPtr->stipple);
    }

    /* Draw the outline in the foreground color.  */
    if ((omPtr->lineWidth > 0) && (omPtr->outlineColor != NULL)) {

        /*  Set up the line attributes.  */
        Blt_Ps_XSetForeground(ps, omPtr->outlineColor);
        Blt_Ps_XSetLineWidth(ps, omPtr->lineWidth);
        Blt_Ps_XSetDashes(ps, &omPtr->dashes);

        if ((omPtr->offDashColor != NULL) &&
            (LineIsDashed(omPtr->dashes))) {
            Blt_Ps_Append(ps, "  gsave stroke grestore\n");
            Blt_Ps_XSetBackground(ps, omPtr->offDashColor);
            Blt_Ps_Append(ps, "    ");
            Blt_Ps_XSetDashes(ps, (Blt_Dashes *)NULL);
        }
        Blt_Ps_Append(ps, "  stroke\n");
    }
    Blt_Ps_Append(ps, "grestore\n");
}

static void
OvalMarkerToPdfProc(Marker *markerPtr, Blt_Pdf pdf)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    double x, y, w, h;
    
    if ((omPtr->numWorldPts != 2) || (omPtr->offScreen)) {
        return;                         /* Invisible marker. */
    }
    w = (omPtr->fillPts[1].x - omPtr->fillPts[0].x);
    h = (omPtr->fillPts[1].y - omPtr->fillPts[0].y);
    x = omPtr->fillPts[0].x + (w * 0.5);
    y = omPtr->fillPts[0].y + (h * 0.5);
    if (omPtr->fillColor != NULL) {
        Blt_Pdf_Append(pdf, "% Oval marker filled background\n");
        /* Solid fill background. */
        Blt_Pdf_SetFillColor(pdf, omPtr->fillColor);
        Blt_Pdf_FillOval(pdf, x, y, w, h);
        Blt_Pdf_Append(pdf, "  b\n");
    }
    if (omPtr->stipple != None) {
        Blt_Pdf_Append(pdf, "% Oval marker filled foreground\n");
        Blt_Pdf_SetStipple(pdf, graphPtr->display,
                           omPtr->stipple, omPtr->stippleColor);
        Blt_Pdf_FillOval(pdf, x, y, w, h);
        Blt_Pdf_Append(pdf, "  b\n");
    }
    if ((omPtr->lineWidth > 0) && (omPtr->outlineColor != NULL)) {
        Blt_Pdf_Append(pdf, "% Oval marker outline\n");
        Blt_Pdf_XSetLineWidth(pdf, omPtr->lineWidth);
        Blt_Pdf_XSetJoinStyle(pdf, omPtr->joinStyle);
        if (omPtr->offDashColor != NULL) {
            Blt_Pdf_SetStrokeColor(pdf, omPtr->offDashColor);
            Blt_Pdf_XSetDashes(pdf, NULL);
            Blt_Pdf_DrawOval(pdf, x, y, w, h);
        }
        if (omPtr->outlineColor != NULL) {
            Blt_Pdf_SetStrokeColor(pdf, omPtr->outlineColor);
            Blt_Pdf_XSetDashes(pdf, &omPtr->dashes);
            Blt_Pdf_DrawOval(pdf, x, y, w, h);
        }            
    }
}

static void
OvalMarkerToSvgProc(Marker *markerPtr, Blt_Svg svg)
{
    Graph *graphPtr = markerPtr->obj.graphPtr;
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    double x, y, w, h;
    
    if ((omPtr->numWorldPts != 2) || (omPtr->offScreen)) {
        return;                         /* Invisible marker. */
    }
    w = (omPtr->fillPts[1].x - omPtr->fillPts[0].x);
    h = (omPtr->fillPts[1].y - omPtr->fillPts[0].y);
    x = omPtr->fillPts[0].x + (w * 0.5);
    y = omPtr->fillPts[0].y + (h * 0.5);
    if (omPtr->fillColor != NULL) {
        Blt_Svg_Append(svg, "<!-- Oval marker filled background -->\n");
        /* Solid fill background. */
        Blt_Svg_SetFillColor(svg, omPtr->fillColor);
        Blt_Svg_Oval(svg, x, y, w, h);
    }
    if (omPtr->stipple != None) {
        Blt_Svg_Append(svg, "<!-- Oval marker filled foreground -->\n");
        Blt_Svg_SetFillColor(svg, omPtr->stippleColor);
        Blt_Svg_SetStipple(svg, graphPtr->display, omPtr->stipple,
                           omPtr->fillPts[0].x, omPtr->fillPts[0].y,
                           (omPtr->fillPts[1].x - omPtr->fillPts[0].x),
                           (omPtr->fillPts[1].y - omPtr->fillPts[0].y));
        Blt_Svg_Oval(svg, x, y, w, h);
    }
    if ((omPtr->lineWidth > 0) && (omPtr->outlineColor != NULL)) {
        Blt_Svg_Append(svg, "<!-- Oval marker outline -->\n");
        Blt_Svg_XSetLineWidth(svg, omPtr->lineWidth);
        Blt_Svg_XSetJoinStyle(svg, omPtr->joinStyle);
        if (omPtr->offDashColor != NULL) {
            Blt_Svg_SetFillColor(svg, NULL);
            Blt_Svg_SetStrokeColor(svg, omPtr->offDashColor);
            Blt_Svg_XSetDashes(svg, NULL);
            Blt_Svg_Oval(svg, x, y, w, h);
        }
        if (omPtr->outlineColor != NULL) {
            Blt_Svg_SetFillColor(svg, NULL);
            Blt_Svg_SetStrokeColor(svg, omPtr->outlineColor);
            Blt_Svg_XSetDashes(svg, &omPtr->dashes);
            Blt_Svg_Oval(svg, x, y, w, h);
        }            
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * PointInOvalMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
PointInOvalMarkerProc(Marker *markerPtr, Point2d *p)
{
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    double x, y, w, h, r, d;
    Point2d s, center;
    
    x = omPtr->fillPts[0].x;
    y = omPtr->fillPts[0].y;
    w = omPtr->fillPts[1].x - omPtr->fillPts[0].x;
    h = omPtr->fillPts[1].y - omPtr->fillPts[0].y;

    /* Find the center the oval. */
    center.x = x + (w * 0.5);
    center.y = y + (h * 0.5);

    /* Translate the sample point to the center. */
    s.x = p->x - center.x;
    s.y = p->y - center.y;

    /* Scale the x or y coordinate to make the axes equal.  */
    if (w > h) {
        s.x *= h / w;
        r = h * 0.5;
    } else {
        s.y *= w / h;
        r = w * 0.5;
    }
    /* If the hypotenuse of the point is greater than the radius we're
     * outside of the oval. */
    d = hypot(s.x, s.y);
    if (d > r) {
        return FALSE;
    }
    return TRUE;
}

/*
 *---------------------------------------------------------------------------
 *
 * AreaInOvalMarkerProc --
 *
 *---------------------------------------------------------------------------
 */
static int
AreaInOvalMarkerProc(Marker *markerPtr, Region2d *rgnPtr, int enclosed)
{
    OvalMarker *omPtr = (OvalMarker *)markerPtr;
    double x1, y1, x2, y2, w, h, r;
    Point2d center, c1, c2;

    x1 = omPtr->fillPts[0].x;
    y1 = omPtr->fillPts[0].y;
    x2 = omPtr->fillPts[1].x;
    y2 = omPtr->fillPts[1].y;

    if (((rgnPtr->left > x2) || (rgnPtr->right  < x1) ||
         (rgnPtr->top  < y1) || (rgnPtr->bottom > y2))) {
        return FALSE;                   /* No overlap in bounding boxes. */
    }
    w = x2 - x1;
    h = y2 - y1;
    
    /* Find the center the oval. */
    center.x = x1 + (w * 0.5);
    center.y = y1 + (h * 0.5);

    /* Translate the opposite corners of the region to the center of the
     * oval. */
    c1.x = rgnPtr->left   - center.x;
    c1.y = rgnPtr->top    - center.y;
    c2.x = rgnPtr->right  - center.x;
    c2.y = rgnPtr->bottom - center.y;
            
    /* Scale the x or y coordinate to make the axes equal.  */
    if (w > h) {
        c1.x *= h / w;
        c2.x *= h / w;
        r = h * 0.5;
    } else {
        c1.y *= w / h;
        c2.y *= w / h;
        r = w * 0.5;
    }

    if (enclosed) {
        double d;

        /* Both corners must be inside the oval. */
        d = hypot(c1.x, c1.y);
        if (d > r) {
            return FALSE;
        }
        d = hypot(c2.x, c2.y);
        if (d > r) {
            return FALSE;
        }
    } else {
        Point2d p;
        double d;

        /* Overlap test. */
        p.x = MAX(c1.x, MIN(0.0, c2.x));
        p.y = MAX(c1.y, MIN(0.0, c2.y));
        d = hypot(p.x, p.y);
        if (d > r) {
            return FALSE;
        }
    }
    return TRUE;
}


/*
 *---------------------------------------------------------------------------
 *
 * NamesOp --
 *
 *      Returns a list of marker identifiers in interp->result;
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static int
NamesOp(ClientData clientData, Tcl_Interp *interp, int objc,
        Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Tcl_Obj *listObjPtr;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    if (objc == 3) {
        Blt_ChainLink link;

        for (link = Blt_Chain_FirstLink(graphPtr->markers.displayList); 
             link != NULL; link = Blt_Chain_NextLink(link)) {
            Marker *markerPtr;

            markerPtr = Blt_Chain_GetValue(link);
            Tcl_ListObjAppendElement(interp, listObjPtr,
                Tcl_NewStringObj(markerPtr->obj.name, -1));
        }
    } else {
        Blt_ChainLink link;

        for (link = Blt_Chain_FirstLink(graphPtr->markers.displayList); 
             link != NULL; link = Blt_Chain_NextLink(link)) {
            Marker *markerPtr;
            int i;

            markerPtr = Blt_Chain_GetValue(link);
            for (i = 3; i < objc; i++) {
                const char *pattern;

                pattern = Tcl_GetString(objv[i]);
                if (Tcl_StringMatch(markerPtr->obj.name, pattern)) {
                    Tcl_ListObjAppendElement(interp, listObjPtr,
                        Tcl_NewStringObj(markerPtr->obj.name, -1));
                    break;
                }
            }
        }
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * BindOp --
 *
 *      .g element bind elemName sequence command
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
BindOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;

    if (objc == 3) {
        Blt_HashEntry *hp;
        Blt_HashSearch iter;
        Tcl_Obj *listObjPtr;

        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
        for (hp = Blt_FirstHashEntry(&graphPtr->markers.bindTagTable, &iter);
            hp != NULL; hp = Blt_NextHashEntry(&iter)) {
            const char *tag;
            Tcl_Obj *objPtr;

            tag = Blt_GetHashKey(&graphPtr->markers.bindTagTable, hp);
            objPtr = Tcl_NewStringObj(tag, -1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
        Tcl_SetObjResult(interp, listObjPtr);
        return TCL_OK;
    }
    return Blt_ConfigureBindingsFromObj(interp, graphPtr->bindTable,
        Blt_Graph_MakeMarkerTag(graphPtr, Tcl_GetString(objv[3])),
        objc - 4, objv + 4);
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
    Marker *markerPtr;

    if (GetMarkerFromObj(interp, graphPtr, objv[3], &markerPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    if (Blt_ConfigureValueFromObj(interp, graphPtr->tkwin, 
        markerPtr->classPtr->configSpecs, (char *)markerPtr, objv[4], 0) 
        != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureOp --
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *
 *      pathName marker configure markerName ?option arg?
 *---------------------------------------------------------------------------
 */
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Marker *markerPtr;
    MarkerIterator iter;

    if (objc == 4) {
        if (GetMarkerFromObj(interp, graphPtr, objv[3], &markerPtr) != TCL_OK) {
            return TCL_ERROR;
        }
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin,
            markerPtr->classPtr->configSpecs, (char *)markerPtr,
            (Tcl_Obj *)NULL, 0);
    } else if (objc == 5) {
        if (GetMarkerFromObj(interp, graphPtr, objv[3], &markerPtr) != TCL_OK) {
            return TCL_ERROR;
        }
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin,
            markerPtr->classPtr->configSpecs, (char *)markerPtr, objv[4], 0);
    }
            
    if (GetMarkerIterator(interp, graphPtr, objv[3], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
         markerPtr = NextTaggedMarker(&iter)) {
        const char *oldName;
        int under;
        
        /* Save the old marker name. */
        oldName = markerPtr->obj.name;
        under = markerPtr->drawUnder;
        if (Blt_ConfigureWidgetFromObj(interp, graphPtr->tkwin,
                markerPtr->classPtr->configSpecs, objc - 4, objv + 4,
                (char *)markerPtr, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
            return TCL_ERROR;
        }
        if (oldName != markerPtr->obj.name) {
            if (RenameMarker(graphPtr, markerPtr, oldName, markerPtr->obj.name)
                != TCL_OK) {
                markerPtr->obj.name = oldName;
                return TCL_ERROR;
            }
        }
        if ((*markerPtr->classPtr->configProc) (markerPtr) != TCL_OK) {
            return TCL_ERROR;
        }
        if (markerPtr->drawUnder != under) {
            graphPtr->flags |= ELEMENT_CACHE_DIRTY;
        }
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateOp --
 *
 *      This procedure creates and initializes a new marker.
 *
 * Results:
 *      The return value is a pointer to a structure describing the new
 *      element.  If an error occurred, then the return value is NULL and
 *      an error message is left in interp->result.
 *
 * Side effects:
 *      Memory is allocated, etc.
 *
 *      pathName marker create typeName 
 *---------------------------------------------------------------------------
 */
static int
CreateOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Marker *markerPtr;
    Blt_HashEntry *hPtr;
    int isNew;
    ClassId classId;
    int i;
    const char *name;
    char ident[200];
    const char *string;
    char c;

    string = Tcl_GetString(objv[3]);
    c = string[0];
    /* Create the new marker based upon the given type */
    if ((c == 't') && (strcmp(string, "text") == 0)) {
        classId = CID_MARKER_TEXT;
    } else if ((c == 'i') && (strcmp(string, "image") == 0)) {
        classId = CID_MARKER_IMAGE;
    } else if ((c == 'l') && (strcmp(string, "line") == 0)) {
        classId = CID_MARKER_LINE;
    } else if ((c == 'o') && (strcmp(string, "oval") == 0)) {
        classId = CID_MARKER_OVAL;
    } else if ((c == 'p') && (strcmp(string, "polygon") == 0)) {
        classId = CID_MARKER_POLYGON;
    } else if ((c == 'r') && (strcmp(string, "rectangle") == 0)) {
        classId = CID_MARKER_RECTANGLE;
    } else if ((c == 'w') && (strcmp(string, "window") == 0)) {
        classId = CID_MARKER_WINDOW;
    } else {
        Tcl_AppendResult(interp, "unknown marker type \"", string,
        "\": should be bitmap, image, line, oval, polygon, rectangle, text, "
                "or window", (char *)NULL);
        return TCL_ERROR;
    }
    /* Scan for "-name" option. We need it for the component name */
    name = NULL;
    for (i = 4; i < objc; i += 2) {
        int length;
        const char *string;

        string = Tcl_GetStringFromObj(objv[i], &length);
        if ((length > 1) && (strncmp(string, "-name", length) == 0)) {
            name = Tcl_GetString(objv[i + 1]);
            break;
        }
    }
    /* If no name was given for the marker, make up one. */
    if (name == NULL) {
        Blt_FmtString(ident, 200, "marker%d", graphPtr->nextMarkerId++);
        name = ident;
    } else if (name[0] == '-') {
        Tcl_AppendResult(interp, "name of marker \"", name, 
                "\" can't start with a '-'", (char *)NULL);
        return TCL_ERROR;
    }
    markerPtr = CreateMarker(graphPtr, name, classId);
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, name, 
                markerPtr->obj.className, markerPtr->classPtr->configSpecs, 
                objc - 4, objv + 4, (char *)markerPtr, 0) != TCL_OK) {
        DestroyMarker(markerPtr);
        return TCL_ERROR;
    }
    if ((*markerPtr->classPtr->configProc) (markerPtr) != TCL_OK) {
        DestroyMarker(markerPtr);
        return TCL_ERROR;
    }
    hPtr = Blt_CreateHashEntry(&graphPtr->markers.nameTable, name, &isNew);
    if (!isNew) {
        Marker *oldPtr;
        /*
         * Marker by the same name already exists.  Delete the old marker
         * and it's list entry.  But save the hash entry.
         */
        oldPtr = Blt_GetHashValue(hPtr);
        oldPtr->hashPtr = NULL;
        DestroyMarker(oldPtr);
    }
    Blt_SetHashValue(hPtr, markerPtr);
    markerPtr->hashPtr = hPtr;
    /* Unlike elements, new markers are drawn on top of old markers. */
    markerPtr->link =
        Blt_Chain_Prepend(graphPtr->markers.displayList,markerPtr); 
    if (markerPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    Blt_Graph_EventuallyRedraw(graphPtr);
    Tcl_SetStringObj(Tcl_GetObjResult(interp), name, -1);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DeleteOp --
 *
 *      Deletes the marker given by markerId.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *      Graph will be redrawn to reflect the new display list.
 *
 *      pathName marker delete ?markerName ...?
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
DeleteOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Blt_HashTable delTable;
    Graph *graphPtr = clientData;
    int i;

    Blt_InitHashTable(&delTable, BLT_ONE_WORD_KEYS);
    for (i = 3; i < objc; i++) {
        MarkerIterator iter;
        Marker *markerPtr;
            
        if (GetMarkerIterator(NULL, graphPtr, objv[i], &iter) != TCL_OK) {
            continue;
        }
        for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
             markerPtr = NextTaggedMarker(&iter)) {
            Blt_HashEntry *hPtr;
            int isNew;

            hPtr = Blt_CreateHashEntry(&delTable, markerPtr, &isNew);
            Blt_SetHashValue(hPtr, markerPtr);

        }
    }
    if (delTable.numEntries > 0) {
        Blt_HashSearch iter;
        Blt_HashEntry *hPtr;

        for (hPtr = Blt_FirstHashEntry(&delTable, &iter); hPtr != NULL;
             hPtr = Blt_NextHashEntry(&iter)) {
            Marker *markerPtr;

            markerPtr = Blt_GetHashValue(hPtr);
            DestroyMarker(markerPtr);
        }
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
    Blt_DeleteHashTable(&delTable);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetOp --
 *
 *      Find the legend entry from the given argument.  The argument can be
 *      either a screen position "@x,y" or the name of an element.
 *
 *      I don't know how useful it is to test with the name of an element.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side Effects:
 *      Graph will be redrawn to reflect the new legend attributes.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
GetOp(ClientData clientData, Tcl_Interp *interp, int objc,
      Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *string;

    string = Tcl_GetString(objv[3]);
    if ((string[0] == 'c') && (strcmp(string, "current") == 0)) {
        GraphObject *objPtr;

        objPtr = Blt_GetCurrentItem(graphPtr->bindTable);
        if ((objPtr == NULL) || (objPtr->isDeleted)) {
            return TCL_OK;              /* No marker is currently picked or
                                         * the current marker has been
                                         * destroyed. */
        }
        if (objPtr->classId & CID_MARKER_MASK) {
            Tcl_SetStringObj(Tcl_GetObjResult(interp), objPtr->name, -1);
        }
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * RelinkOp --
 *
 *      Reorders the marker (given by the first name) before/after the
 *      another marker (given by the second name) in the marker display
 *      list.  If no second name is given, the marker is placed at the
 *      beginning/end of the list.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side Effects:
 *      Graph will be redrawn to reflect the new display list.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
RelinkOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Blt_ChainLink link, place;
    Marker *markerPtr;
    const char *string;

    /* Find the marker to be raised or lowered. */
    if (GetMarkerFromObj(interp, graphPtr, objv[3], &markerPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    /* Right now it's assumed that all markers are always in the display
     * list. */
    link = markerPtr->link;
    Blt_Chain_UnlinkLink(graphPtr->markers.displayList, markerPtr->link);

    place = NULL;
    if (objc == 5) {
        if (GetMarkerFromObj(interp, graphPtr, objv[4], &markerPtr) != TCL_OK) {
            return TCL_ERROR;
        }
        place = markerPtr->link;
    }

    /* Link the marker at its new position. */
    string = Tcl_GetString(objv[2]);
    if ((string[0] == 'l') || (string[0] == 'a')) { /* Lower/after */
        Blt_Chain_LinkAfter(graphPtr->markers.displayList, link, place);
    } else if ((string[0] == 'r') || (string[0] == 'b')) { /* Raise/before */
        Blt_Chain_LinkBefore(graphPtr->markers.displayList, link, place);
    }
    if (markerPtr->drawUnder) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    }
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * FindOp --
 *
 *      Returns if marker by a given ID currently exists.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
FindOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Blt_ChainLink link;
    Region2d extents;
    const char *string;
    int enclosed;
    int left, right, top, bottom;
    int mode;

#define FIND_ENCLOSED    (1<<0)
#define FIND_OVERLAPPING (1<<1)
    string = Tcl_GetString(objv[3]);
    if (strcmp(string, "enclosed") == 0) {
        mode = FIND_ENCLOSED;
    } else if (strcmp(string, "overlapping") == 0) {
        mode = FIND_OVERLAPPING;
    } else {
        Tcl_AppendResult(interp, "bad search type \"", string, 
                ": should be \"enclosed\", or \"overlapping\"", (char *)NULL);
        return TCL_ERROR;
    }

    if ((Tcl_GetIntFromObj(interp, objv[4], &left) != TCL_OK) ||
        (Tcl_GetIntFromObj(interp, objv[5], &top) != TCL_OK) ||
        (Tcl_GetIntFromObj(interp, objv[6], &right) != TCL_OK) ||
        (Tcl_GetIntFromObj(interp, objv[7], &bottom) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (left < right) {
        extents.left = (double)left;
        extents.right = (double)right;
    } else {
        extents.left = (double)right;
        extents.right = (double)left;
    }
    if (top < bottom) {
        extents.top = (double)top;
        extents.bottom = (double)bottom;
    } else {
        extents.top = (double)bottom;
        extents.bottom = (double)top;
    }
    enclosed = (mode == FIND_ENCLOSED);
    for (link = Blt_Chain_FirstLink(graphPtr->markers.displayList);
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        if (markerPtr->flags & HIDDEN) {
            continue;
        }
        if ((markerPtr->elemName != NULL) && (IsElementHidden(markerPtr))) {
            continue;
        }
        if ((*markerPtr->classPtr->regionProc)(markerPtr, &extents, enclosed)) {
            Tcl_Obj *objPtr;

            objPtr = Tcl_GetObjResult(interp);
            Tcl_SetStringObj(objPtr, markerPtr->obj.name, -1);
            return TCL_OK;
        }
    }
    Tcl_SetStringObj(Tcl_GetObjResult(interp), "", -1);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ExistsOp --
 *
 *      Returns if marker by a given ID currently exists.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ExistsOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Blt_HashEntry *hPtr;
    const char *name;

    name = Tcl_GetString(objv[3]);
    hPtr = Blt_FindHashEntry(&graphPtr->markers.nameTable, name);
    Tcl_SetBooleanObj(Tcl_GetObjResult(interp), (hPtr != NULL));
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagAddOp --
 *
 *      pathName marker tag add tag ?markerName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
TagAddOp(ClientData clientData, Tcl_Interp *interp, int objc, 
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *string;
    char c;

    string = Tcl_GetString(objv[4]);
    c = string[0];
    if ((isdigit(c)) && (Blt_ObjIsInteger(objv[4]))) {
        Tcl_AppendResult(interp, "bad tag \"", string, 
                 "\": can't be a number", (char *)NULL);
        return TCL_ERROR;
    }
    if ((c == 'a') && (strcmp(string, "all") == 0)) {
        Tcl_AppendResult(interp, "can't add reserved tag \"", string, "\"", 
                         (char *)NULL);
        return TCL_ERROR;
    }
    if (objc == 5) {
        /* No nodes specified.  Just add the tag. */
        Blt_Tags_AddTag(&graphPtr->markers.tags, string);
    } else {
        int i;

        for (i = 5; i < objc; i++) {
            Marker *markerPtr;
            MarkerIterator iter;
            
            if (GetMarkerIterator(interp, graphPtr, objv[i], &iter) != TCL_OK) {
                return TCL_ERROR;
            }
            for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
                 markerPtr = NextTaggedMarker(&iter)) {
                Blt_Tags_AddItemToTag(&graphPtr->markers.tags, string, markerPtr);
            }
        }
    }
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * TagDeleteOp --
 *
 *      pathName marker tag delete tagName ?markerName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
TagDeleteOp(ClientData clientData, Tcl_Interp *interp, int objc, 
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *string;
    char c;
    int i;

    string = Tcl_GetString(objv[4]);
    c = string[0];
    if ((isdigit(c)) && (Blt_ObjIsInteger(objv[4]))) {
        Tcl_AppendResult(interp, "bad tag \"", string, 
                 "\": can't be a number", (char *)NULL);
        return TCL_ERROR;
    }
    if ((c == 'a') && (strcmp(string, "all") == 0)) {
        Tcl_AppendResult(interp, "can't delete reserved tag \"", string, "\"", 
                         (char *)NULL);
        return TCL_ERROR;
    }
    for (i = 5; i < objc; i++) {
        Marker *markerPtr;
        MarkerIterator iter;
        
        if (GetMarkerIterator(interp, graphPtr, objv[i], &iter) != TCL_OK) {
            return TCL_ERROR;
        }
        for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
             markerPtr = NextTaggedMarker(&iter)) {
            Blt_Tags_RemoveItemFromTag(&graphPtr->markers.tags, string, markerPtr);
        }
    }
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * TagExistsOp --
 *
 *      Returns the existence of the one or more tags in the given node.
 *      If the node has any the tags, true is return in the interpreter.
 *
 *      pathName marker tag exists markerName ?tag ...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
TagExistsOp(ClientData clientData, Tcl_Interp *interp, int objc, 
            Tcl_Obj *const *objv)
{
    MarkerIterator iter;
    Graph *graphPtr = clientData;
    int i;

    if (GetMarkerIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (i = 5; i < objc; i++) {
        Marker *markerPtr;
        const char *tag;

        tag = Tcl_GetString(objv[i]);
        for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
             markerPtr = NextTaggedMarker(&iter)) {
            if (Blt_Tags_ItemHasTag(&graphPtr->markers.tags, markerPtr, tag)) {
                Tcl_SetBooleanObj(Tcl_GetObjResult(interp), TRUE);
                return TCL_OK;
            }
        }
    }
    Tcl_SetBooleanObj(Tcl_GetObjResult(interp), FALSE);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagForgetOp --
 *
 *      Removes the given tags from all markers.
 *
 *      pathNames marker tag forget ?tag ...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
TagForgetOp(ClientData clientData, Tcl_Interp *interp, int objc, 
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    int i;

    for (i = 4; i < objc; i++) {
        const char *string;
        char c;
        
        string = Tcl_GetString(objv[i]);
        c = string[0];
        if ((isdigit(c)) && (Blt_ObjIsInteger(objv[i]))) {
            Tcl_AppendResult(interp, "bad tag \"", string, 
                             "\": can't be a number", (char *)NULL);
            return TCL_ERROR;
        }
        Blt_Tags_ForgetTag(&graphPtr->markers.tags, string);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagGetOp --
 *
 *      Returns tag names for a given node.  If one of more pattern
 *      arguments are provided, then only those matching tags are returned.
 *
 *      pathName marker tag get markerName ?pattern ...?
 *
 *---------------------------------------------------------------------------
 */
static int
TagGetOp(ClientData clientData, Tcl_Interp *interp, int objc, 
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Marker *markerPtr; 
    MarkerIterator iter;
    Tcl_Obj *listObjPtr;

    if (GetMarkerIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
         markerPtr = NextTaggedMarker(&iter)) {
        if (objc == 5) {
            Blt_Tags_AppendTagsToObj(&graphPtr->markers.tags, markerPtr, listObjPtr);
            Tcl_ListObjAppendElement(interp, listObjPtr, 
                                     Tcl_NewStringObj("all", 3));
        } else {
            int i;
            
            /* Check if we need to add the special tags "all" */
            for (i = 5; i < objc; i++) {
                const char *pattern;

                pattern = Tcl_GetString(objv[i]);
                if (Tcl_StringMatch("all", pattern)) {
                    Tcl_Obj *objPtr;

                    objPtr = Tcl_NewStringObj("all", 3);
                    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
                    break;
                }
            }
            /* Now process any standard tags. */
            for (i = 5; i < objc; i++) {
                Blt_ChainLink link;
                const char *pattern;
                Blt_Chain chain;

                chain = Blt_Chain_Create();
                Blt_Tags_AppendTagsToChain(&graphPtr->markers.tags, markerPtr, chain);
                pattern = Tcl_GetString(objv[i]);
                for (link = Blt_Chain_FirstLink(chain); link != NULL; 
                     link = Blt_Chain_NextLink(link)) {
                    const char *tag;
                    Tcl_Obj *objPtr;

                    tag = (const char *)Blt_Chain_GetValue(link);
                    if (!Tcl_StringMatch(tag, pattern)) {
                        continue;
                    }
                    objPtr = Tcl_NewStringObj(tag, -1);
                    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
                }
                Blt_Chain_Destroy(chain);
            }
        }    
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagNamesOp --
 *
 *      Returns the names of all the tags in the markerset.  If one of more
 *      node arguments are provided, then only the tags found in those
 *      nodes are returned.
 *
 *      pathName marker tag names ?markerName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
TagNamesOp(ClientData clientData, Tcl_Interp *interp, int objc, 
           Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Tcl_Obj *listObjPtr, *objPtr;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    objPtr = Tcl_NewStringObj("all", -1);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    if (objc == 4) {
        Blt_Tags_AppendAllTagsToObj(&graphPtr->markers.tags, listObjPtr);
    } else {
        Blt_HashTable uniqTable;
        int i;

        Blt_InitHashTable(&uniqTable, BLT_STRING_KEYS);
        for (i = 4; i < objc; i++) {
            MarkerIterator iter;
            Marker *markerPtr;

            if (GetMarkerIterator(interp, graphPtr, objPtr, &iter) != TCL_OK) {
                goto error;
            }
            for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
                 markerPtr = NextTaggedMarker(&iter)) {
                Blt_ChainLink link;
                Blt_Chain chain;

                chain = Blt_Chain_Create();
                Blt_Tags_AppendTagsToChain(&graphPtr->markers.tags, markerPtr, chain);
                for (link = Blt_Chain_FirstLink(chain); link != NULL; 
                     link = Blt_Chain_NextLink(link)) {
                    const char *tag;
                    int isNew;

                    tag = Blt_Chain_GetValue(link);
                    Blt_CreateHashEntry(&uniqTable, tag, &isNew);
                }
                Blt_Chain_Destroy(chain);
            }
        }
        {
            Blt_HashEntry *hPtr;
            Blt_HashSearch hiter;

            for (hPtr = Blt_FirstHashEntry(&uniqTable, &hiter); hPtr != NULL;
                 hPtr = Blt_NextHashEntry(&hiter)) {
                objPtr = Tcl_NewStringObj(Blt_GetHashKey(&uniqTable, hPtr), -1);
                Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
            }
        }
        Blt_DeleteHashTable(&uniqTable);
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
 error:
    Tcl_DecrRefCount(listObjPtr);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagSetOp --
 *
 *      Sets one or more tags for a given marker.  Tag names can't start
 *      with a digit (to distinquish them from node ids) and can't be a
 *      reserved tag ("all").
 *
 *      pathName marker tag set markerName ?tag ...?
 *
 *---------------------------------------------------------------------------
 */
static int
TagSetOp(ClientData clientData, Tcl_Interp *interp, int objc, 
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    int i;
    MarkerIterator iter;

    if (GetMarkerIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (i = 5; i < objc; i++) {
        Marker *markerPtr;
        char c;
        const char *string;

        string = Tcl_GetString(objv[i]);
        c = string[0];
        if ((isdigit(c)) && (Blt_ObjIsInteger(objv[i]))) {
            Tcl_AppendResult(interp, "bad tag \"", string, 
                             "\": can't be a number", (char *)NULL);
            return TCL_ERROR;
        }
        if ((c == 'a') && (strcmp(string, "all") == 0)) {
            Tcl_AppendResult(interp, "can't add reserved tag \"", string, "\"",
                             (char *)NULL);     
            return TCL_ERROR;
        }
        for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
             markerPtr = NextTaggedMarker(&iter)) {
            Blt_Tags_AddItemToTag(&graphPtr->markers.tags, string, markerPtr);
        }    
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagUnsetOp --
 *
 *      Removes one or more tags from a given marker. If a tag doesn't
 *      exist or is a reserved tag ("all"), nothing will be done and no
 *      error message will be returned.
 *
 *      pathName marker tag unset markerName ?tag ...?
 *
 *---------------------------------------------------------------------------
 */
static int
TagUnsetOp(ClientData clientData, Tcl_Interp *interp, int objc, 
           Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Marker *markerPtr;
    MarkerIterator iter;

    if (GetMarkerIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (markerPtr = FirstTaggedMarker(&iter); markerPtr != NULL; 
         markerPtr = NextTaggedMarker(&iter)) {
        int i;

        for (i = 5; i < objc; i++) {
            const char *tag;

            tag = Tcl_GetString(objv[i]);
            Blt_Tags_RemoveItemFromTag(&graphPtr->markers.tags, tag, markerPtr);
        }    
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagOp --
 *
 *      This procedure is invoked to process tag operations.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side Effects:
 *      See the user documentation.
 *
 *      pathName marker tag op args
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec tagOps[] =
{
    {"add",     1, TagAddOp,      3, 0, "tagName ?markerName ...?",},
    {"delete",  1, TagDeleteOp,   3, 0, "?markerName ...?",},
    {"exists",  1, TagExistsOp,   5, 0, "markerName  ?tag ...?",},
    {"forget",  1, TagForgetOp,   4, 0, "?tag ...?",},
    {"get",     1, TagGetOp,      5, 0, "markerName ?pattern ...?",},
    {"names",   1, TagNamesOp,    4, 0, "?markerName ...?",},
    {"set",     1, TagSetOp,      5, 0, "markerName ?tag ...?",},
    {"unset",   1, TagUnsetOp,    5, 0, "markerName ?tag ...?",},
};

static int numTagOps = sizeof(tagOps) / sizeof(Blt_OpSpec);

static int
TagOp(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numTagOps, tagOps, BLT_OP_ARG3,
        objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    result = (*proc)(clientData, interp, objc, objv);
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * TypeOp --
 *
 *      Returns a symbolic name for the type of the marker whose ID is
 *      given.
 *
 * Results:
 *      A standard TCL result. interp->result will contain the symbolic
 *      type of the marker.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
TypeOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Marker *markerPtr;
    const char *type;

    if (GetMarkerFromObj(interp, graphPtr, objv[3], &markerPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    switch (markerPtr->obj.classId) {
    case CID_MARKER_IMAGE:
        type = "image";         break;
    case CID_MARKER_LINE:
        type = "line";          break;
    case CID_MARKER_OVAL:
        type = "oval";          break;
    case CID_MARKER_POLYGON:
        type = "polygon";       break;
    case CID_MARKER_RECTANGLE:
        type = "rectangle";     break;
    case CID_MARKER_TEXT:
        type = "text";          break;
    case CID_MARKER_WINDOW:
        type = "window";        break;
    default:
        type = "???";           break;
    }
    Tcl_SetStringObj(Tcl_GetObjResult(interp), type, -1);
    return TCL_OK;
}

/* Public routines */

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_MarkerOp --
 *
 *      This procedure is the handler for marker operations. 
 *
 * Results:
 *      A standard TCL result.
 *
 * Side effects:
 *      See the user documentation.
 *
 *---------------------------------------------------------------------------
 */

static Blt_OpSpec markerOps[] =
{
    {"after",     1, RelinkOp, 4, 5, "markerName ?afterName?",},
    {"before",    1, RelinkOp, 4, 5, "markerName ?beforeName?",},
    {"bind",      1, BindOp,   3, 6, "bindTag sequence command",},
    {"cget",      2, CgetOp,   5, 5, "markerName option",},
    {"configure", 2, ConfigureOp, 4, 0,"markerName ?option value ...?",},
    {"create",    2, CreateOp, 4, 0, "markerType ?option value ...?",},
    {"delete",    1, DeleteOp, 3, 0, "?markerName ...?",},
    {"exists",    1, ExistsOp, 4, 4, "markerName",},
    {"find",      1, FindOp,   8, 8, "enclosed|overlapping x1 y1 x2 y2",},
    {"get",       1, GetOp,    4, 4, "markerName",},
    {"lower",     1, RelinkOp, 4, 5, "markerName ?afterName?",},
    {"names",     1, NamesOp,  3, 0, "?pattern ...?",},
    {"raise",     1, RelinkOp, 4, 5, "markerName ?beforeName?",},
    {"tag",       2, TagOp,    3, 0, "args...",},
    {"type",      2, TypeOp,   4, 4, "markerName",},
};
static int numMarkerOps = sizeof(markerOps) / sizeof(Blt_OpSpec);

/*ARGSUSED*/
int
Blt_Graph_MarkerOp(ClientData clientData, Tcl_Interp *interp, int objc, 
             Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numMarkerOps, markerOps, BLT_OP_ARG2, 
        objc, objv,0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    result = (*proc)(clientData, interp, objc, objv);
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_MarkersToPdf --
 *
 *      This is routine called to print markers.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_MarkersToPdf(Graph *graphPtr, Blt_Pdf pdf, int under)
{
    Blt_ChainLink link;

    Blt_Pdf_Format(pdf, "%% Markers (under=%d)\n", under);
    for (link = Blt_Chain_LastLink(graphPtr->markers.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        if ((markerPtr->classPtr->pdfProc == NULL) || 
            (markerPtr->numWorldPts == 0)) {
            continue;
        }
        if (markerPtr->drawUnder != under) {
            continue;
        }
        if (markerPtr->flags & HIDDEN) {
            continue;
        }
        if ((markerPtr->elemName != NULL) && (IsElementHidden(markerPtr))) {
            continue;
        }
        Blt_Pdf_Format(pdf,
                       "\n"
                       "%% Marker \"%s\" is a %s.\n",
                       markerPtr->obj.name, markerPtr->obj.className);

        (*markerPtr->classPtr->pdfProc) (markerPtr, pdf);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_MarkersToPostScript --
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_MarkersToPostScript(Graph *graphPtr, Blt_Ps ps, int under)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->markers.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        if ((markerPtr->classPtr->psProc == NULL) || 
            (markerPtr->numWorldPts == 0)) {
            continue;
        }
        if (markerPtr->drawUnder != under) {
            continue;
        }
        if (markerPtr->flags & HIDDEN) {
            continue;
        }
        if ((markerPtr->elemName != NULL) && (IsElementHidden(markerPtr))) {
            continue;
        }
        Blt_Ps_VarAppend(ps, "\n% Marker \"", markerPtr->obj.name, 
                "\" is a ", markerPtr->obj.className, ".\n", (char *)NULL);
        (*markerPtr->classPtr->psProc) (markerPtr, ps);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_MarkersToSvg --
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_MarkersToSvg(Graph *graphPtr, Blt_Svg svg, int under)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->markers.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        if ((markerPtr->classPtr->svgProc == NULL) ||
            (markerPtr->numWorldPts == 0)) {
            continue;
        }
        if (markerPtr->drawUnder != under) {
            continue;
        }
        if (markerPtr->flags & HIDDEN) {
            continue;
        }
        if ((markerPtr->elemName != NULL) && (IsElementHidden(markerPtr))) {
            continue;
        }
        Blt_Svg_Format(svg, "<!-- Marker \"%s\" is a %s -->\n",
                       markerPtr->obj.name,
                       markerPtr->obj.className);
        (*markerPtr->classPtr->svgProc) (markerPtr, svg);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DrawMarkers --
 *
 *      Calls the individual drawing routines (based on marker type) for
 *      each marker in the display list.
 *
 *      A marker will not be drawn if
 *
 *      1) An element linked to the marker (indicated by elemName) is
 *         currently hidden.
 *
 *      2) No coordinates have been specified for the marker.
 *
 *      3) The marker is requesting to be drawn at a different level
 *         (above/below the elements) from the current mode.
 *
 *      4) The marker is configured as hidden (-hide option).
 *
 *      5) The marker isn't visible in the current viewport (i.e. clipped).
 *
 * Results:
 *      None
 *
 * Side Effects:
 *      Markers are drawn into the drawable (pixmap) which will eventually
 *      be displayed in the graph window.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_DrawMarkers(Graph *graphPtr, Drawable drawable, int under)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->markers.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);

        if ((markerPtr->numWorldPts == 0) || 
            (markerPtr->drawUnder != under) ||
            (markerPtr->offScreen) ||
            (markerPtr->flags & HIDDEN)) {
            continue;
        }
        if ((markerPtr->elemName != NULL) && (IsElementHidden(markerPtr))) {
            continue;
        }
        (*markerPtr->classPtr->drawProc) (markerPtr, drawable);
    }
}

void
Blt_Graph_ConfigureMarkers(Graph *graphPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(graphPtr->markers.displayList); 
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        (*markerPtr->classPtr->configProc) (markerPtr);
    }
}

void
Blt_Graph_MapMarkers(Graph *graphPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(graphPtr->markers.displayList); 
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        if ((markerPtr->numWorldPts > 0) &&
            ((markerPtr->flags & HIDDEN) == 0) &&
            ((graphPtr->flags & FULL_MAP) ||
             (markerPtr->flags & MAP_PENDING))) {
            (*markerPtr->classPtr->mapProc) (markerPtr);
        }
        markerPtr->flags &= ~MAP_PENDING;
    }
}

void
Blt_Graph_DestroyMarkers(Graph *graphPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;

    for (hPtr = Blt_FirstHashEntry(&graphPtr->markers.nameTable, &iter); 
         hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
        Marker *markerPtr;

        markerPtr = Blt_GetHashValue(hPtr);
        markerPtr->hashPtr = NULL;
        DestroyMarker(markerPtr);
    }
}

Marker *
Blt_Graph_NearestMarker(
    Graph *graphPtr,
    int x, int y,                       /* Screen coordinates */
    int under)
{
    Blt_ChainLink link;
    Point2d point;

    point.x = (double)x;
    point.y = (double)y;
    for (link = Blt_Chain_FirstLink(graphPtr->markers.displayList);
        link != NULL; link = Blt_Chain_NextLink(link)) {
        Marker *markerPtr;

        markerPtr = Blt_Chain_GetValue(link);
        if ((markerPtr->numWorldPts == 0) ||
            (markerPtr->flags & (HIDDEN|MAP_PENDING))) {
            continue;                   /* Don't consider markers that are
                                         * pending to be mapped. Even if
                                         * the marker has already been
                                         * mapped, the coordinates could be
                                         * invalid now.  Better to pick no
                                         * marker than the wrong marker. */
        }
        if ((markerPtr->elemName != NULL) && (IsElementHidden(markerPtr))) {
            continue;
        }
        if ((markerPtr->drawUnder == under) && 
            (markerPtr->state == STATE_NORMAL)) {
            if ((*markerPtr->classPtr->pointProc) (markerPtr, &point)) {
                return markerPtr;
            }
        }
    }
    return NULL;
}

ClientData
Blt_Graph_MakeMarkerTag(Graph *graphPtr, const char *tagName)
{
    Blt_HashEntry *hPtr;
    int isNew;

    assert(tagName != NULL);
    hPtr = Blt_CreateHashEntry(&graphPtr->markers.bindTagTable, tagName, 
        &isNew);
    return Blt_GetHashKey(&graphPtr->markers.bindTagTable, hPtr);
}


