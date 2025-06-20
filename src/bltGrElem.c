/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrElem.c --
 *
 * This module implements generic elements for the BLT graph widget.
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

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#include <X11/Xutil.h>
#include "bltAlloc.h"
#include "bltMath.h"
#include "bltHash.h"
#include "bltChain.h"
#include "bltOp.h"
#include "bltBind.h"
#include "bltPdfInt.h"
#include "bltPs.h"
#include "bltSvg.h"
#include "bltBg.h"
#include "tkDisplay.h"
#include "bltPicture.h"
#include "bltPainter.h"
#include "bltTags.h"
#include "bltGraph.h"
#include "bltGrElem.h"
#include "bltGrAxis.h"
#include "bltGrIsoline.h"
#include "bltGrLegd.h"
#include "bltDataTable.h"

#define GRAPH_KEY               "BLT Graph Data"

#define MAX_DRAWPOINTS(d)       Blt_MaxRequestSize(d, sizeof(XPoint))
#define MAX_DRAWLINES(d)        Blt_MaxRequestSize(d, sizeof(XPoint))
#define MAX_DRAWPOLYGON(d)      Blt_MaxRequestSize(d, sizeof(XPoint))
#define MAX_DRAWSEGMENTS(d)     Blt_MaxRequestSize(d, sizeof(XSegment))
#define MAX_DRAWRECTANGLES(d)   Blt_MaxRequestSize(d, sizeof(XRectangle))
#define MAX_DRAWARCS(d)         Blt_MaxRequestSize(d, sizeof(XArc))

#define PLAYING(t,i) \
    ((!(t)->elemPtr->obj.graphPtr->subset.enabled) || \
     (((i) >= (t)->elemPtr->obj.graphPtr->subset.t1) && \
      ((i) <= (t)->elemPtr->obj.graphPtr->subset.t2)))

#define DRAWN(t,f)     (((f) & (t)->drawFlags) == (t)->drawFlags)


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

/* Ignore elements that aren't in the display list. */
#define IGNORE_ELEMENT(e) ((e)->link == NULL)

typedef struct _Blt_Picture Pict;

typedef struct {
    BLT_TABLE table;
    int refCount;
} TableClient;

/*
 * ElementIterator --
 *
 *      Elements may be tagged with strings.  An element may have many
 *      tags.  The same tag may be used for many elements.
 *      
 */
typedef enum { 
    ITER_SINGLE, ITER_ALL, ITER_TAG, 
} IteratorType;

typedef struct _Iterator {
    Graph *graphPtr;                    /* Graph that we're iterating
                                         * over. */

    IteratorType type;                  /* Type of iteration:
                                         * ITER_TAG      By item tag.
                                         * ITER_ALL      By every item.
                                         * ITER_SINGLE   Single item: either 
                                         *               tag or name.
                                         */
    Element *elemPtr;
    const char *tagName;                /* If non-NULL, is the tag that we
                                         * are currently iterating over. */
    Blt_HashTable *tablePtr;            /* Pointer to tag hash table. */
    Blt_HashSearch cursor;              /* Search iterator for tag hash
                                         * table. */
    Blt_ChainLink link;
} ElementIterator;

static Blt_OptionParseProc ObjToAlong;
static Blt_OptionPrintProc AlongToObj;
static Blt_CustomOption alongOption =
{
    ObjToAlong, AlongToObj, NULL, (ClientData)0
};
static Blt_OptionFreeProc FreeValues;
static Blt_OptionParseProc ObjToValues;
static Blt_OptionPrintProc ValuesToObj;
Blt_CustomOption bltValuesOption =
{
    ObjToValues, ValuesToObj, FreeValues, (ClientData)0
};
static Blt_OptionFreeProc FreeValuePairs;
static Blt_OptionParseProc ObjToValuePairs;
static Blt_OptionPrintProc ValuePairsToObj;
Blt_CustomOption bltValuePairsOption =
{
    ObjToValuePairs, ValuePairsToObj, FreeValuePairs, (ClientData)0
};

static Blt_OptionFreeProc  FreeStyles;
static Blt_OptionParseProc ObjToStyles;
static Blt_OptionPrintProc StylesToObj;
Blt_CustomOption bltLineStylesOption =
{
    ObjToStyles, StylesToObj, FreeStyles, (ClientData)0,
};

Blt_CustomOption bltBarStylesOption =
{
    ObjToStyles, StylesToObj, FreeStyles, (ClientData)0,
};

static Blt_OptionFreeProc FreeTagsProc;
static Blt_OptionParseProc ObjToTags;
static Blt_OptionPrintProc TagsToObj;
Blt_CustomOption bltElementTagsOption = {
    ObjToTags, TagsToObj, FreeTagsProc, (ClientData)0
};


static Blt_OptionFreeProc FreeElementProc;
static Blt_OptionParseProc ObjToElement;
static Blt_OptionPrintProc ElementToObj;
Blt_CustomOption bltElementOption =
{
    ObjToElement, ElementToObj, FreeElementProc, (ClientData)0
};
Blt_CustomOption bltContourElementOption =
{
    ObjToElement, ElementToObj, FreeElementProc,
    (ClientData)CID_ELEM_CONTOUR
};

static Blt_OptionFreeProc FreeSymbol;
static Blt_OptionParseProc ObjToSymbol;
static Blt_OptionPrintProc SymbolToObj;
Blt_CustomOption bltElementSymbolOption =
{
    ObjToSymbol, SymbolToObj, FreeSymbol, (ClientData)0
};

#include "bltGrElem.h"

static Blt_VectorChangedProc VectorChangedProc;

static void FindRange(ElemValues *valuesPtr);
static void FreeDataValues(ElemValues *valuesPtr);

typedef int (GraphElementProc)(Graph *graphPtr, Tcl_Interp *interp, int objc, 
        Tcl_Obj *const *objv);

static Tcl_FreeProc FreeElement;
static int GetElementFromObj(Tcl_Interp *interp, Graph *graphPtr,
        Tcl_Obj *objPtr, Element **elemPtrPtr);

#define SYMBOL_MASKED   (1<<0)
#define SYMBOL_BITMAP   (1<<1)

static SymbolTable symbolTable[] = {
    { "arrow",    1, SYMBOL_ARROW,      "Ar" },
    { "circle",   2, SYMBOL_CIRCLE,     "Ci" },
    { "cross",    2, SYMBOL_CROSS,      "Cr" }, 
    { "diamond",  1, SYMBOL_DIAMOND,    "Di" }, 
    { "image",    1, SYMBOL_IMAGE,      "Im" }, 
    { "none",     1, SYMBOL_NONE,       NULL }, 
    { "hexagon",  1, SYMBOL_HEXAGON,    "He" }, 
    { "plus",     1, SYMBOL_PLUS,       "Pl" }, 
    { "scross",   2, SYMBOL_SCROSS,     "Sc" }, 
    { "splus",    2, SYMBOL_SPLUS,      "Sp" }, 
    { "square",   2, SYMBOL_SQUARE,     "Sq" }, 
    { "star",     2, SYMBOL_STAR,       "St" }, 
    { "triangle", 1, SYMBOL_TRIANGLE,   "Tr" }, 
    { NULL,       0, 0,                  NULL }, 
};


static void
FreeElement(DestroyData data)
{
    Blt_Free(data);
}


/*
 *---------------------------------------------------------------------------
 * Custom option parse and print procedures
 *---------------------------------------------------------------------------
 */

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
ImageChangedProc(
    ClientData clientData,
    int x, int y, int w, int h,         /* Not used. */
    int imageWidth, int imageHeight)    /* Not used. */
{
    Element *elemPtr;
    Graph *graphPtr;

    elemPtr = clientData;
    elemPtr->flags |= MAP_PENDING;
    graphPtr = elemPtr->obj.graphPtr;
    graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    Blt_Graph_EventuallyRedraw(graphPtr);
}

const char *
Blt_Graph_NameOfSymbol(Symbol *symbolPtr)
{
    SymbolTable *p;
    
    for (p = symbolTable; p->name != NULL; p++) {
        if (p->type == symbolPtr->type) {
            return p->name;
        }
    }
    return NULL;
}

const char *
Blt_Graph_MacroOfSymbol(Symbol *symbolPtr)
{
    SymbolTable *p;
    
    for (p = symbolTable; p->name != NULL; p++) {
        if (p->type == symbolPtr->type) {
            return p->macro;
        }
    }
    return NULL;
}

static void
DestroySymbol(Display *display, Symbol *symbolPtr)
{
    if (symbolPtr->tkImage != NULL) {
        Tk_FreeImage(symbolPtr->tkImage);
        symbolPtr->tkImage = NULL;
    }
    symbolPtr->type = SYMBOL_NONE;
}


/*ARGSUSED*/
static void
FreeSymbol(
    ClientData clientData,              /* Not used. */
    Display *display,                   /* Not used. */
    char *widgRec,
    int offset)
{
    Symbol *symbolPtr = (Symbol *)(widgRec + offset);

    DestroySymbol(display, symbolPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToSymbol --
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
ObjToSymbol(
    ClientData clientData,              /* Not used. */
    Tcl_Interp *interp,                 /* Interpreter to report results */
    Tk_Window tkwin,                    /* Not used. */
    Tcl_Obj *objPtr,                    /* String representing symbol type */
    char *widgRec,                      /* Element information record */
    int offset,                         /* Offset to field in structure */
    int flags)                          /* Not used. */
{
    Symbol *symbolPtr = (Symbol *)(widgRec + offset);
    const char *string;
    SymbolTable *p;
    int length;
    char c;

    string = Tcl_GetStringFromObj(objPtr, &length);
    if (length == 0) {
        /* Empty string means to symbol. */
        DestroySymbol(Tk_Display(tkwin), symbolPtr);
        symbolPtr->type = SYMBOL_NONE;
        return TCL_OK;
    }
    c = string[0];
    if (c == '@') {
        Tk_Image tkImage;
        Element *elemPtr = (Element *)widgRec;
        
        /* Must be an image. */
        tkImage = Tk_GetImage(interp, tkwin, string+1, ImageChangedProc, 
                elemPtr);
        if (tkImage == NULL) {
            return TCL_ERROR;
        }
        DestroySymbol(Tk_Display(tkwin), symbolPtr);
        symbolPtr->tkImage = tkImage;
        symbolPtr->type = SYMBOL_IMAGE;
        return TCL_OK;
    }

    for (p = symbolTable; p->name != NULL; p++) {
        if ((length < p->minChars) || (p->minChars == 0)) {
            continue;
        }
        if ((c == p->name[0]) && (strncmp(string, p->name, length) == 0)) {
            DestroySymbol(Tk_Display(tkwin), symbolPtr);
            symbolPtr->type = p->type;
            return TCL_OK;
        }
    }
    Tcl_AppendResult(interp, "bad symbol type \"", string, 
        "\": should be arrow, circle, cross, square, diamond, hexagon, "
        "plus, scross, splus, star, triangle, @imageName, or none",
        (char *)NULL);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * SymbolToObj --
 *
 *      Convert the symbol value into a string.
 *
 * Results:
 *      The string representing the symbol type or line style is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
SymbolToObj(
    ClientData clientData,              /* Not used. */
    Tcl_Interp *interp,
    Tk_Window tkwin,
    char *widgRec,                      /* Element information record */
    int offset,                         /* Offset to field in structure */
    int flags)                          /* Not used. */
{
    Symbol *symbolPtr = (Symbol *)(widgRec + offset);
    SymbolTable *p;

    if (symbolPtr->type == SYMBOL_IMAGE) {
        Tcl_Obj *objPtr;

        objPtr = Tcl_NewStringObj("@", 1);
        Tcl_AppendToObj(objPtr, Blt_Image_Name(symbolPtr->tkImage), -1);
        return objPtr;
    }
    for (p = symbolTable; p->name != NULL; p++) {
        if (p->type == symbolPtr->type) {
            return Tcl_NewStringObj(p->name, -1);
        }
    }
    return Tcl_NewStringObj("?unknown symbol type?", -1);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DestroyTableClients --
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
void
Blt_Graph_DestroyTableClients(Graph *graphPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;
    
    for (hPtr = Blt_FirstHashEntry(&graphPtr->dataTables, &iter);
         hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
        TableClient *clientPtr;

        clientPtr = Blt_GetHashValue(hPtr);
        if (clientPtr->table != NULL) {
            blt_table_close(clientPtr->table);
        }
        Blt_Free(clientPtr);
    }
    Blt_DeleteHashTable(&graphPtr->dataTables);
}

/*
 *---------------------------------------------------------------------------
 * Custom option parse and print procedures
 *---------------------------------------------------------------------------
 */
static int
GetPenStyleFromObj(Tcl_Interp *interp, Graph *graphPtr, Tcl_Obj *objPtr,
                   ClassId classId, PenStyle *stylePtr)
{
    Pen *penPtr;
    Tcl_Obj **objv;
    int objc;

    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    if ((objc != 1) && (objc != 3)) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "bad style entry \"", 
                        Tcl_GetString(objPtr), 
                        "\": should be \"penName\" or \"penName min max\"", 
                        (char *)NULL);
        }
        return TCL_ERROR;
    }
    if (Blt_Graph_GetPenFromObj(interp, graphPtr, objv[0], classId, &penPtr) 
        != TCL_OK) {
        return TCL_ERROR;
    }
    if (objc == 3) {
        double min, max;

        if ((Tcl_GetDoubleFromObj(interp, objv[1], &min) != TCL_OK) ||
            (Tcl_GetDoubleFromObj(interp, objv[2], &max) != TCL_OK)) {
            return TCL_ERROR;
        }
        SetWeight(stylePtr->weight, min, max);
    }
    stylePtr->penPtr = penPtr;
    return TCL_OK;
}

static void
FreeVectorSource(ElemValues *valuesPtr)
{
    if (valuesPtr->vectorSource.token != NULL) { 
        Blt_SetVectorChangedProc(valuesPtr->vectorSource.token, NULL, 
                                 NULL);
        Blt_FreeVectorToken(valuesPtr->vectorSource.token); 
        valuesPtr->vectorSource.token = NULL;
    }
}

static int
FetchVectorValues(Tcl_Interp *interp, ElemValues *valuesPtr, Blt_Vector *vector)
{
    double *array;
    int size;

    size = Blt_VecLength(vector) * sizeof(double);
    if (size == 0) {
        if (valuesPtr->values != NULL) {
            Blt_Free(valuesPtr->values);
        }
        valuesPtr->min = 0.0;
        valuesPtr->max = 1.0;
        valuesPtr->values = NULL;
        valuesPtr->numValues = 0;
        return TCL_OK;
    }
    if (valuesPtr->values == NULL) {
        array = Blt_Malloc(size);
    } else {
        array = Blt_Realloc(valuesPtr->values, size);
    }
    if (array == NULL) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "can't allocate new vector", (char *)NULL);
        }
        return TCL_ERROR;
    }
    memcpy(array, Blt_VecData(vector), size);
    valuesPtr->min = Blt_VecMin(vector);
    valuesPtr->max = Blt_VecMax(vector);
    valuesPtr->values = array;
    valuesPtr->numValues = Blt_VecLength(vector);
    /* FindRange(valuesPtr); */
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * VectorChangedProc --
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Graph is redrawn.
 *
 *---------------------------------------------------------------------------
 */
static void
VectorChangedProc(Tcl_Interp *interp, ClientData clientData, 
                  Blt_VectorNotify notify)
{
    ElemValues *valuesPtr = clientData;

    if (notify == BLT_VECTOR_NOTIFY_DESTROY) {
        FreeDataValues(valuesPtr);
    } else {
        Blt_Vector *vector;
        
        Blt_GetVectorFromToken(interp, valuesPtr->vectorSource.token, &vector);
        if (FetchVectorValues(NULL, valuesPtr, vector) != TCL_OK) {
            return;
        }
    }

    {
        Element *elemPtr = valuesPtr->elemPtr;
        Graph *graphPtr;

        graphPtr = elemPtr->obj.graphPtr;
        graphPtr->flags |= MAP_WORLD;
        elemPtr->flags |= MAP_PENDING;
        if (!IGNORE_ELEMENT(elemPtr)) {
            graphPtr->flags |= ELEMENT_CACHE_DIRTY;
            Blt_Graph_EventuallyRedraw(graphPtr);
        }
    }
}

static int 
GetVectorData(Tcl_Interp *interp, ElemValues *valuesPtr, const char *vecName)
{
    Blt_Vector *vecPtr;
    VectorDataSource *srcPtr;

    srcPtr = &valuesPtr->vectorSource;
    srcPtr->token = Blt_GetVectorToken(interp, vecName);
    if (Blt_GetVectorFromToken(interp, srcPtr->token, &vecPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    if (FetchVectorValues(interp, valuesPtr, vecPtr) != TCL_OK) {
        FreeVectorSource(valuesPtr);
        return TCL_ERROR;
    }
    Blt_SetVectorChangedProc(srcPtr->token, VectorChangedProc, valuesPtr);
    valuesPtr->type = ELEM_SOURCE_VECTOR;
    return TCL_OK;
}

static int
FetchTableValues(Tcl_Interp *interp, ElemValues *valuesPtr, 
                 BLT_TABLE_COLUMN col, Tcl_Obj *objPtr)
{
    long i;
    double *array;
    BLT_TABLE table;
    BLT_TABLE_ITERATOR ri;
    BLT_TABLE_ROW row;

    table = valuesPtr->tableSource.table;
    if (objPtr != NULL) {
        if (blt_table_iterate_rows(interp, table, objPtr, &ri) != TCL_OK) {
            return TCL_ERROR;
        }
        if (ri.numEntries == 0) {
            Tcl_AppendResult(interp, "no values in tag \"", 
                Tcl_GetString(objPtr), "\"", (char *)NULL);
            return TCL_ERROR;
        }
    } else {
        blt_table_iterate_all_rows(table, &ri);
    }
    array = Blt_Malloc(sizeof(double) * ri.numEntries);
    if (array == NULL) {
        return TCL_ERROR;
    }
    i = 0;
    for (row = blt_table_first_tagged_row(&ri); row != NULL; 
         row = blt_table_next_tagged_row(&ri)) {
        array[i] = blt_table_get_double(interp, table, row, col);
        i++;
    }
    if (valuesPtr->values != NULL) {
        Blt_Free(valuesPtr->values);
    }
    valuesPtr->numValues = i;
    valuesPtr->values = array;
    FindRange(valuesPtr);
    return TCL_OK;
}

static void
FreeTableSource(ElemValues *valuesPtr)
{
    TableDataSource *srcPtr;

    srcPtr = &valuesPtr->tableSource;
    if (srcPtr->trace != NULL) {
        blt_table_delete_trace(srcPtr->table, srcPtr->trace);
    }
    if (srcPtr->notifier != NULL) {
        blt_table_delete_notifier(srcPtr->table, srcPtr->notifier);
    }
    if (srcPtr->hashPtr != NULL) {
        TableClient *clientPtr;

        clientPtr = Blt_GetHashValue(srcPtr->hashPtr);
        clientPtr->refCount--;
        if (clientPtr->refCount == 0) {
            Graph *graphPtr;

            graphPtr = valuesPtr->elemPtr->obj.graphPtr;
            if (srcPtr->table != NULL) {
                blt_table_close(srcPtr->table);
            }
            Blt_Free(clientPtr);
            Blt_DeleteHashEntry(&graphPtr->dataTables, srcPtr->hashPtr);
            srcPtr->hashPtr = NULL;
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * TableNotifyProc --
 *
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Graph is redrawn.
 *
 *---------------------------------------------------------------------------
 */
static int
TableNotifyProc(ClientData clientData, BLT_TABLE_NOTIFY_EVENT *eventPtr)
{
    ElemValues *valuesPtr = clientData;
    Element *elemPtr;
    Graph *graphPtr;

    elemPtr = valuesPtr->elemPtr;
    graphPtr = elemPtr->obj.graphPtr;
    if ((eventPtr->type == TABLE_NOTIFY_COLUMNS_DELETED) || 
        (FetchTableValues(graphPtr->interp, valuesPtr, 
                eventPtr->column, NULL)) != TCL_OK) {
        FreeTableSource(valuesPtr);
        return TCL_ERROR;
    } 
    /* Always redraw the element. */
    graphPtr->flags |= RESET_AXES;
    elemPtr->flags |= MAP_PENDING;
    if (!IGNORE_ELEMENT(elemPtr)) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
    return TCL_OK;
}
 
/*
 *---------------------------------------------------------------------------
 *
 * TableTraceProc --
 *
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Graph is redrawn.
 *
 *---------------------------------------------------------------------------
 */
static int
TableTraceProc(ClientData clientData, BLT_TABLE_TRACE_EVENT *eventPtr)
{
    ElemValues *valuesPtr = clientData;
    Element *elemPtr;
    Graph *graphPtr;

    elemPtr = valuesPtr->elemPtr;
    graphPtr = elemPtr->obj.graphPtr;
    assert((BLT_TABLE_COLUMN)eventPtr->column == valuesPtr->tableSource.column);
    if (FetchTableValues(eventPtr->interp, valuesPtr, eventPtr->column, NULL) 
        != TCL_OK) {
        FreeTableSource(valuesPtr);
        return TCL_ERROR;
    }
    graphPtr->flags |= RESET_AXES;
    elemPtr->flags |= MAP_PENDING;
    if (!IGNORE_ELEMENT(elemPtr)) {
        graphPtr->flags |= ELEMENT_CACHE_DIRTY;
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
    return TCL_OK;
}

static int
GetTableData(Tcl_Interp *interp, ElemValues *valuesPtr, int objc, 
             Tcl_Obj **objv)
{
    TableDataSource *srcPtr;
    TableClient *clientPtr;
    int isNew;
    Graph *graphPtr;
    Tcl_Obj *tagObjPtr;

    memset(&valuesPtr->tableSource, 0, sizeof(TableDataSource));
    srcPtr = &valuesPtr->tableSource;
    graphPtr = valuesPtr->elemPtr->obj.graphPtr;
    /* See if the graph is already using this table. */
    srcPtr->hashPtr = Blt_CreateHashEntry(&graphPtr->dataTables, 
        Tcl_GetString(objv[0]), &isNew);
    if (isNew) {
        if (blt_table_open(interp, Tcl_GetString(objv[0]), &srcPtr->table) 
            != TCL_OK) {
            return TCL_ERROR;
        }
        clientPtr = Blt_AssertMalloc(sizeof(TableClient));
        clientPtr->table = srcPtr->table;
        clientPtr->refCount = 1;
        Blt_SetHashValue(srcPtr->hashPtr, clientPtr);
    } else {
        clientPtr = Blt_GetHashValue(srcPtr->hashPtr);
        srcPtr->table = clientPtr->table;
        clientPtr->refCount++;
    }
    srcPtr->column = blt_table_get_column(interp, srcPtr->table, objv[1]);
    if (srcPtr->column == NULL) {
        goto error;
    }
    tagObjPtr = (objc == 3) ? objv[2] : NULL;
    if (FetchTableValues(interp, valuesPtr, srcPtr->column, tagObjPtr) 
        != TCL_OK) {
        goto error;
    }
    srcPtr->notifier = blt_table_create_column_notifier(interp, srcPtr->table, 
        srcPtr->column, TABLE_NOTIFY_WHENIDLE | TABLE_NOTIFY_COLUMN_CHANGED, 
        TableNotifyProc, 
        (BLT_TABLE_NOTIFIER_DELETE_PROC *)NULL, valuesPtr);
    srcPtr->trace = blt_table_create_column_trace(srcPtr->table, srcPtr->column,
        (TABLE_TRACE_WHENIDLE | TABLE_TRACE_WCU), TableTraceProc,
        (BLT_TABLE_TRACE_DELETE_PROC *)NULL, valuesPtr);
    valuesPtr->type = ELEM_SOURCE_TABLE;
    return TCL_OK;
 error:
    FreeTableSource(valuesPtr);
    return TCL_ERROR;
}

static int
ParseValues(Tcl_Interp *interp, Tcl_Obj *objPtr, int *numValuesPtr,
            double **arrayPtr)
{
    int objc;
    Tcl_Obj **objv;

    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    *arrayPtr = NULL;
    *numValuesPtr = 0;
    if (objc > 0) {
        double *array;
        double *p;
        int i;

        array = Blt_Malloc(sizeof(double) * objc);
        if (array == NULL) {
            Tcl_AppendResult(interp, "can't allocate new vector", (char *)NULL);
            return TCL_ERROR;
        }
        for (p = array, i = 0; i < objc; i++, p++) {
            if (Blt_ExprDoubleFromObj(interp, objv[i], p) != TCL_OK) {
                Blt_Free(array);
                return TCL_ERROR;
            }
        }
        *arrayPtr = array;
        *numValuesPtr = objc;
    }
    return TCL_OK;
}

static void
FreeDataValues(ElemValues *valuesPtr)
{
    switch (valuesPtr->type) {
    case ELEM_SOURCE_VECTOR: 
        FreeVectorSource(valuesPtr);    break;
    case ELEM_SOURCE_TABLE:
        FreeTableSource(valuesPtr);     break;
    case ELEM_SOURCE_VALUES:
                                        break;
    }
    if (valuesPtr->values != NULL) {
        Blt_Free(valuesPtr->values);
    }
    valuesPtr->values = NULL;
    valuesPtr->numValues = 0;
    valuesPtr->type = ELEM_SOURCE_VALUES;
}

/*
 *---------------------------------------------------------------------------
 *
 * FindRange --
 *
 *      Find the minimum, positive minimum, and maximum values in a given
 *      vector and store the results in the vector structure.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Minimum, positive minimum, and maximum values are stored in the
 *      vector.
 *
 *---------------------------------------------------------------------------
 */
static void
FindRange(ElemValues *valuesPtr)
{
    int i;
    double *x;
    double min, max;

    if ((valuesPtr->numValues < 1) || (valuesPtr->values == NULL)) {
        return;                 /* This shouldn't ever happen. */
    }
    x = valuesPtr->values;

    min = DBL_MAX, max = -DBL_MAX;
    for (i = 0; i < valuesPtr->numValues; i++) {
        if (FINITE(x[i])) {
            min = max = x[i];
            break;
        }
    }
    /*  Initialize values to track the vector range */
    for (/* empty */; i < valuesPtr->numValues; i++) {
        if (FINITE(x[i])) {
            if (x[i] < min) {
                min = x[i];
            } else if (x[i] > max) {
                max = x[i];
            }
        }
    }
    valuesPtr->min = min, valuesPtr->max = max;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_FindElemValuesMinimum --
 *
 *      Find the minimum, positive minimum, and maximum values in a given
 *      vector and store the results in the vector structure.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Minimum, positive minimum, and maximum values are stored in the
 *      vector.
 *
 *---------------------------------------------------------------------------
 */
double
Blt_Graph_FindElemValuesMinimum(ElemValues *valuesPtr, double minLimit)
{
    int i;
    double min;

    min = DBL_MAX;
    for (i = 0; i < valuesPtr->numValues; i++) {
        double x;

        x = valuesPtr->values[i];
        if (x < 0.0) {
            /* What do you do about negative values when using log
             * scale values seems like a grey area.  Mirror. */
            x = -x;
        }
        if ((x > minLimit) && (min > x)) {
            min = x;
        }
    }
    if (min == DBL_MAX) {
        min = minLimit;
    }
    return min;
}

/*ARGSUSED*/
static void
FreeValues(
    ClientData clientData,      /* Not used. */
    Display *display,           /* Not used. */
    char *widgRec,
    int offset)
{
    ElemValues *valuesPtr = (ElemValues *)(widgRec + offset);

    FreeDataValues(valuesPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToValues --
 *
 *      Given a TCL list of numeric expression representing the element
 *      values, convert into an array of double precision values. In addition,
 *      the minimum and maximum values are saved.  Since elastic values are
 *      allow (values which translate to the min/max of the graph), we must
 *      try to get the non-elastic minimum and maximum.
 *
 * Results:
 *      The return value is a standard TCL result.  The vector is passed
 *      back via the valuesPtr.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToValues(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    ElemValues *valuesPtr = (ElemValues *)(widgRec + offset);
    Element *elemPtr = (Element *)widgRec;
    Tcl_Obj **objv;
    int objc;
    int result;
    const char *string;

    valuesPtr->elemPtr = elemPtr;
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    elemPtr->flags |= MAP_PENDING;

    /* Release the current data sources. */
    FreeDataValues(valuesPtr);
    if (objc == 0) {
        return TCL_OK;                  /* Empty list of values. */
    }
    string = Tcl_GetString(objv[0]);
    if ((objc == 1) && (Blt_VectorExists2(interp, string))) {
        result = GetVectorData(interp, valuesPtr, string);
    } else if (((objc == 2) || (objc == 3)) && 
               (blt_table_exists(interp, string))) {
        result = GetTableData(interp, valuesPtr, objc, objv);
    } else {
        double *values;
        int numValues;

        result = ParseValues(interp, objPtr, &numValues, &values);
        if (result != TCL_OK) {
            return TCL_ERROR;           /* Can't parse the values as numbers. */
        }
        FreeDataValues(valuesPtr);
        if (numValues > 0) {
            valuesPtr->values = values;
        }
        valuesPtr->numValues = numValues;
        FindRange(valuesPtr);
        valuesPtr->type = ELEM_SOURCE_VALUES;
    }
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * ValuesToObj --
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
ValuesToObj(
    ClientData clientData,      /* Not used. */
    Tcl_Interp *interp,
    Tk_Window tkwin,            /* Not used. */
    char *widgRec,              /* Element record */
    int offset,                 /* Offset to field in structure */
    int flags)                  /* Not used. */
{
    ElemValues *valuesPtr = (ElemValues *)(widgRec + offset);

    switch (valuesPtr->type) {
    case ELEM_SOURCE_VECTOR:
        {
            const char *vecName;
            
            vecName = Blt_NameOfVectorFromToken(valuesPtr->vectorSource.token);
            return Tcl_NewStringObj(vecName, -1);
        }
    case ELEM_SOURCE_TABLE:
        {
            Tcl_Obj *listObjPtr;
            const char *tableName;
            long i;
            
            listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
            tableName = blt_table_name(valuesPtr->tableSource.table);
            Tcl_ListObjAppendElement(interp, listObjPtr, 
                Tcl_NewStringObj(tableName, -1));
            
            i = blt_table_column_index(valuesPtr->tableSource.table,
                                       valuesPtr->tableSource.column);
            Tcl_ListObjAppendElement(interp, listObjPtr, Tcl_NewLongObj(i));
            return listObjPtr;
        }
    case ELEM_SOURCE_VALUES:
        {
            Tcl_Obj *listObjPtr;
            double *vp, *vend; 
            
            listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
            for (vp = valuesPtr->values, vend = vp + valuesPtr->numValues; 
                 vp < vend; vp++) {
                Tcl_ListObjAppendElement(interp, listObjPtr, 
                                         Tcl_NewDoubleObj(*vp));
            }
            return listObjPtr;
        }
    default:
        abort();
    }
    return Tcl_NewStringObj("", 0);
}

/*ARGSUSED*/
static void
FreeValuePairs(
    ClientData clientData,      /* Not used. */
    Display *display,           /* Not used. */
    char *widgRec,
    int offset)                 /* Not used. */
{
    Element *elemPtr = (Element *)widgRec;

    FreeDataValues(&elemPtr->x);
    FreeDataValues(&elemPtr->y);
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToValuePairs --
 *
 *      This procedure is like ObjToValues except that it interprets
 *      the list of numeric expressions as X Y coordinate pairs.  The
 *      minimum and maximum for both the X and Y vectors are
 *      determined.
 *
 * Results:
 *      The return value is a standard TCL result.  The vectors are
 *      passed back via the widget record (elemPtr).
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToValuePairs(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
                Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Element *elemPtr = (Element *)widgRec;
    double *values;
    int numValues;
    int newSize;

    if (ParseValues(interp, objPtr, &numValues, &values) != TCL_OK) {
        return TCL_ERROR;
    }
    if (numValues & 1) {
        Tcl_AppendResult(interp, "odd number of data points", (char *)NULL);
        Blt_Free(values);
        return TCL_ERROR;
    }
    numValues /= 2;
    newSize = numValues * sizeof(double);
    FreeDataValues(&elemPtr->x);        /* Release the current data sources. */
    FreeDataValues(&elemPtr->y);
    if (newSize > 0) {
        double *p;
        int i;

        elemPtr->x.values = Blt_AssertMalloc(newSize);
        elemPtr->y.values = Blt_AssertMalloc(newSize);
        elemPtr->x.numValues = elemPtr->y.numValues = numValues;
        for (p = values, i = 0; i < numValues; i++) {
            elemPtr->x.values[i] = *p++;
            elemPtr->y.values[i] = *p++;
        }
        Blt_Free(values);
        FindRange(&elemPtr->x);
        FindRange(&elemPtr->y);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ValuePairsToObj --
 *
 *      Convert pairs of floating point values in the X and Y arrays
 *      into a TCL list.
 *
 * Results:
 *      The return value is a string (TCL list).
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
ValuePairsToObj(
    ClientData clientData,      /* Not used. */
    Tcl_Interp *interp,
    Tk_Window tkwin,            /* Not used. */
    char *widgRec,              /* Element information record */
    int offset,                 /* Not used. */
    int flags)                  /* Not used. */
{
    Element *elemPtr = (Element *)widgRec;
    Tcl_Obj *listObjPtr;
    int i;
    int length;

    length = NUMBEROFPOINTS(elemPtr);
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (i = 0; i < length; i++) {
        Tcl_ListObjAppendElement(interp, listObjPtr, 
                                 Tcl_NewDoubleObj(elemPtr->x.values[i]));
        Tcl_ListObjAppendElement(interp, listObjPtr, 
                                 Tcl_NewDoubleObj(elemPtr->y.values[i]));
    }
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToAlong --
 *
 *      Given a TCL list of numeric expression representing the element
 *      values, convert into an array of double precision values. In
 *      addition, the minimum and maximum values are saved.  Since
 *      elastic values are allow (values which translate to the
 *      min/max of the graph), we must try to get the non-elastic
 *      minimum and maximum.
 *
 * Results:
 *      The return value is a standard TCL result.  The vector is passed
 *      back via the valuesPtr.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToAlong(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
           Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    int *searchPtr = (int *)(widgRec + offset);
    char *string;

    string = Tcl_GetString(objPtr);
    if ((string[0] == 'x') && (string[1] == '\0')) {
        *searchPtr = NEAREST_SEARCH_X;
    } else if ((string[0] == 'y') && (string[1] == '\0')) { 
        *searchPtr = NEAREST_SEARCH_Y;
    } else if ((string[0] == 'b') && (strcmp(string, "both") == 0)) {
        *searchPtr = NEAREST_SEARCH_XY;
    } else {
        Tcl_AppendResult(interp, "bad along value \"", string, "\"",
                         (char *)NULL);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * AlongToObj --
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
AlongToObj(
    ClientData clientData,      /* Not used. */
    Tcl_Interp *interp,         /* Not used. */
    Tk_Window tkwin,            /* Not used. */
    char *widgRec,              /* Widget record */
    int offset,                 /* Offset to field in structure */
    int flags)                  /* Not used. */
{
    int search = *(int *)(widgRec + offset);
    Tcl_Obj *objPtr;

    switch (search) {
    case NEAREST_SEARCH_X:
        objPtr = Tcl_NewStringObj("x", 1);
        break;
    case NEAREST_SEARCH_Y:
        objPtr = Tcl_NewStringObj("y", 1);
        break;
    case NEAREST_SEARCH_XY:
        objPtr = Tcl_NewStringObj("both", 4);
        break;
    default:
        objPtr = Tcl_NewStringObj("unknown along value", 4);
        break;
    }
    return objPtr;
}

void
Blt_Graph_FreeStyles(Blt_Chain styles)
{
    Blt_ChainLink link;

    /* Skip the first slot. It contains the built-in "normal" pen of
     * the element.  */
    link = Blt_Chain_FirstLink(styles);
    if (link != NULL) {
        Blt_ChainLink next;

        for (link = Blt_Chain_NextLink(link); link != NULL; link = next) {
            PenStyle *stylePtr;

            next = Blt_Chain_NextLink(link);
            stylePtr = Blt_Chain_GetValue(link);
            Blt_Graph_FreePen(stylePtr->penPtr);
            Blt_Chain_DeleteLink(styles, link);
        }
    }
}

/*ARGSUSED*/
static void
FreeStyles(
    ClientData clientData,      /* Not used. */
    Display *display,           /* Not used. */
    char *widgRec,
    int offset)
{
    Blt_Chain styles = *(Blt_Chain *)(widgRec + offset);

    Blt_Graph_FreeStyles(styles);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_ObjToStyles --
 *
 *      Parse the list of style names.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToStyles(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
            Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Blt_Chain styles = *(Blt_Chain *)(widgRec + offset);
    Blt_ChainLink link;
    Element *elemPtr = (Element *)(widgRec);
    PenStyle *stylePtr;
    Tcl_Obj **objv;
    int objc;
    int i;
    size_t size = (size_t)clientData;


    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    /* Reserve the first entry for the "normal" pen. We'll set the
     * style later */
    Blt_Graph_FreeStyles(styles);
    link = Blt_Chain_FirstLink(styles);
    if (link == NULL) {
        link = Blt_Chain_AllocLink(size);
        Blt_Chain_LinkAfter(styles, link, NULL);
    }
    stylePtr = Blt_Chain_GetValue(link);
    stylePtr->penPtr = elemPtr->normalPenPtr;
    for (i = 0; i < objc; i++) {
        link = Blt_Chain_AllocLink(size);
        stylePtr = Blt_Chain_GetValue(link);
        stylePtr->weight.min = (double)i;
        stylePtr->weight.max = (double)i + 1.0;
        stylePtr->weight.range = 1.0;
        if (GetPenStyleFromObj(interp, elemPtr->obj.graphPtr, objv[i], 
                elemPtr->obj.classId, (PenStyle *)stylePtr) != TCL_OK) {
            Blt_Graph_FreeStyles(styles);
            return TCL_ERROR;
        }
        Blt_Chain_LinkAfter(styles, link, NULL);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * StylesToObj --
 *
 *      Convert the style information into a Tcl_Obj.
 *
 * Results:
 *      The string representing the style information is returned.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
StylesToObj(
    ClientData clientData,      /* Not used. */
    Tcl_Interp *interp,
    Tk_Window tkwin,            /* Not used. */
    char *widgRec,              /* Element information record */
    int offset,                 /* Offset to field in structure */
    int flags)                  /* Not used. */
{
    Blt_Chain styles = *(Blt_Chain *)(widgRec + offset);
    Blt_ChainLink link;
    Tcl_Obj *listObjPtr;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    link = Blt_Chain_FirstLink(styles);
    if (link != NULL) {
        /* Skip the first style (it's the default) */
        for (link = Blt_Chain_NextLink(link); link != NULL; 
             link = Blt_Chain_NextLink(link)) {
            PenStyle *stylePtr;
            Tcl_Obj *subListObjPtr;

            stylePtr = Blt_Chain_GetValue(link);
            subListObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
            Tcl_ListObjAppendElement(interp, subListObjPtr, 
                Tcl_NewStringObj(stylePtr->penPtr->obj.name, -1));
            Tcl_ListObjAppendElement(interp, subListObjPtr, 
                                     Tcl_NewDoubleObj(stylePtr->weight.min));
            Tcl_ListObjAppendElement(interp, subListObjPtr, 
                                     Tcl_NewDoubleObj(stylePtr->weight.max));
            Tcl_ListObjAppendElement(interp, listObjPtr, subListObjPtr);
        }
    }
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * SetTag --
 *
 *      Associates a tag with a given element.  Individual element tags are
 *      stored in hash tables keyed by the tag name.  Each table is in turn
 *      stored in a hash table keyed by the element pointer.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      A tag is stored for a particular element.
 *
 *---------------------------------------------------------------------------
 */
static int
SetTag(Tcl_Interp *interp, Element *elemPtr, const char *tagName)
{
    Graph *graphPtr;
    int64_t dummy;
    
    if (strcmp(tagName, "all") == 0) {
        return TCL_OK;                  /* Don't need to create reserved
                                         * tag. */
    }
    if (tagName[0] == '\0') {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "tag \"", tagName, "\" can't be empty", 
                (char *)NULL);
        }
        return TCL_ERROR;
    }
    if (tagName[0] == '-') {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "tag \"", tagName, 
                "\" can't start with a '-'", (char *)NULL);
        }
        return TCL_ERROR;
    }
    if (Blt_GetInt64(NULL, (char *)tagName, &dummy) == TCL_OK) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "tag \"", tagName, "\" can't be a number",
                             (char *)NULL);
        }
        return TCL_ERROR;
    }
    graphPtr = elemPtr->obj.graphPtr;
    Blt_Tags_AddItemToTag(&graphPtr->elements.tags, tagName, elemPtr);
    return TCL_OK;
}

/*ARGSUSED*/
static void
FreeTagsProc(ClientData clientData, Display *display, char *widgRec, int offset)
{
    Graph *graphPtr;
    Element *elemPtr = (Element *)widgRec;

    graphPtr = elemPtr->obj.graphPtr;
    Blt_Tags_ClearTagsFromItem(&graphPtr->elements.tags, elemPtr);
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
    Element *elemPtr = (Element *)widgRec;
    int i;
    const char *string;
    int objc;
    Tcl_Obj **objv;

    graphPtr = elemPtr->obj.graphPtr;
    Blt_Tags_ClearTagsFromItem(&graphPtr->elements.tags, elemPtr);
    string = Tcl_GetString(objPtr);
    if ((string[0] == '\0') && (flags & BLT_CONFIG_NULL_OK)) {
        return TCL_OK;
    }
    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    for (i = 0; i < objc; i++) {
        SetTag(interp, elemPtr, Tcl_GetString(objv[i]));
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagsToObj --
 *
 *      Returns the tags associated with the element.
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
    Element *elemPtr = (Element *)widgRec;
    Tcl_Obj *listObjPtr;

    graphPtr = elemPtr->obj.graphPtr;
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    Blt_Tags_AppendTagsToObj(&graphPtr->elements.tags,  elemPtr, listObjPtr);
    return listObjPtr;
}

/*ARGSUSED*/
static void
FreeElementProc(ClientData clientData, Display *display, char *widgRec,
                int offset)
{
    Element **elemPtrPtr = (Element **)(widgRec + offset);

    *elemPtrPtr = NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToElement --
 *
 *      This procedure is like ObjToValues except that it interprets
 *      the list of numeric expressions as X Y coordinate pairs.  The
 *      minimum and maximum for both the X and Y vectors are
 *      determined.
 *
 * Results:
 *      The return value is a standard TCL result.  The vectors are
 *      passed back via the widget record (elemPtr).
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToElement(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
             Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Element **elemPtrPtr = (Element **)(widgRec + offset);
    Element *elemPtr;
    GraphObject *graphObjPtr = (GraphObject *)widgRec;
    Graph *graphPtr;
    ClassId classId = (ClassId)(intptr_t)clientData; /* Element type. */

    graphPtr = graphObjPtr->graphPtr;
    if (GetElementFromObj(interp, graphPtr, objPtr, &elemPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    if ((classId != CID_NONE) && (elemPtr->obj.classId != classId)) {
        Tcl_AppendResult(interp, "element \"", elemPtr->obj.name, 
                "\" is the wrong type (is \"", 
                Blt_Graph_ClassName(elemPtr->obj.classId), "\"", ", wanted \"", 
                Blt_Graph_ClassName(classId), "\")", (char *)NULL);
        return TCL_ERROR;
    }
    *elemPtrPtr = elemPtr;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ValuePairsToObj --
 *
 *      Convert pairs of floating point values in the X and Y arrays
 *      into a TCL list.
 *
 * Results:
 *      The return value is a string (TCL list).
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
ElementToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
             char *widgRec, int offset, int flags)
{
    Element *elemPtr = *(Element **)(widgRec + offset);
    Tcl_Obj *objPtr;
    
    if (elemPtr != NULL) {
        objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
    } else {
        objPtr = Tcl_NewStringObj("", -1);
    }
    return objPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_StyleMap --
 *
 *      Creates an array of style indices and fills it based on the weight
 *      of each data point.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory is freed and allocated for the index array.
 *
 *---------------------------------------------------------------------------
 */

PenStyle **
Blt_Graph_StyleMap(Element *elemPtr)
{
    int i;
    int numWeights;                     /* Number of weights to be examined.
                                         * If there are more data points than
                                         * weights, they will default to the
                                         * normal pen. */
    PenStyle **dataToStyle;             /* Directory of styles.  Each array
                                         * element represents the style for *
                                         * the data point at that index */
    Blt_ChainLink link;
    PenStyle *stylePtr;
    double *w;                          /* Weight vector */
    int numPoints;

    numPoints = NUMBEROFPOINTS(elemPtr);
    numWeights = MIN(elemPtr->w.numValues, numPoints);
    w = elemPtr->w.values;
    link = Blt_Chain_FirstLink(elemPtr->styles);
    stylePtr = Blt_Chain_GetValue(link);

    /* 
     * Create a style mapping array (data point index to style), initialized
     * to the default style.
     */
    dataToStyle = Blt_AssertMalloc(numPoints * sizeof(PenStyle *));
    for (i = 0; i < numPoints; i++) {
        dataToStyle[i] = stylePtr;
    }

    for (i = 0; i < numWeights; i++) {
        for (link = Blt_Chain_LastLink(elemPtr->styles); link != NULL; 
             link = Blt_Chain_PrevLink(link)) {
            stylePtr = Blt_Chain_GetValue(link);

            if (stylePtr->weight.range > 0.0) {
                double norm;

                norm = (w[i] - stylePtr->weight.min) / stylePtr->weight.range;
                if (((norm - 1.0) <= DBL_EPSILON) && 
                    (((1.0 - norm) - 1.0) <= DBL_EPSILON)) {
                    dataToStyle[i] = stylePtr;
                    break;              /* Done: found range that matches. */
                }
            }
        }
    }
    return dataToStyle;
}

/*
 *---------------------------------------------------------------------------
 *
 * NextTaggedElement --
 *
 *      Returns the next element derived from the given tag.
 *
 * Results:
 *      Returns the pointer to the next element in the iterator.  If 
 *      no more elements are available, then NULL is returned.
 *
 *---------------------------------------------------------------------------
 */
static Element *
NextTaggedElement(ElementIterator *iterPtr)
{
    switch (iterPtr->type) {
    case ITER_TAG:
        if (iterPtr->link != NULL) {
            Element *elemPtr;
            
            elemPtr = Blt_Chain_GetValue(iterPtr->link);
            iterPtr->link = Blt_Chain_NextLink(iterPtr->link);
            return elemPtr;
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
 * FirstTaggedElement --
 *
 *      Returns the first element derived from the given tag.
 *
 * Results:
 *      Returns the first element in the sequence.  If no more elements are in
 *      the list, then NULL is returned.
 *
 *---------------------------------------------------------------------------
 */
static Element *
FirstTaggedElement(ElementIterator *iterPtr)
{
    switch (iterPtr->type) {
    case ITER_TAG:
        if (iterPtr->link != NULL) {
            Element *elemPtr;
            
            elemPtr = Blt_Chain_GetValue(iterPtr->link);
            iterPtr->link = Blt_Chain_NextLink(iterPtr->link);
            return elemPtr;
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
    case ITER_SINGLE:
        return iterPtr->elemPtr;
    } 
    return NULL;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetElementByName --
 *
 *      Find the element represented the given name, returning a pointer to
 *      its data structure via elemPtrPtr.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static int
GetElementByName(Tcl_Interp *interp, Graph *graphPtr, const char *name, 
                 Element **elemPtrPtr)
{
    Blt_HashEntry *hPtr;

    hPtr = Blt_FindHashEntry(&graphPtr->elements.nameTable, name);
    if (hPtr == NULL) {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "can't find element \"", name,
                "\" in \"", Tk_PathName(graphPtr->tkwin), "\"", (char *)NULL);
        }
        return TCL_ERROR;
    }
    *elemPtrPtr = Blt_GetHashValue(hPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetElementIterator --
 *
 *      Converts a string representing one or more elements into an iterator.  
 *      The string in one of the following forms:
 *
 *       string         Name of element.
 *       tag            All elements having the tag.
 *       @x,y           Element nearest to the specified X-Y screen coordinates.
 *       "active"       All active elements.
 *       "all"          All elements.
 *       "current"      Currently selected element.
 *      "name:string"   Element named "string".
 *      "tag:string"    Elements tagged by "string".
 *      "label:pattern" Elements with label matching "pattern".
 *      
 * Results:
 *      If the string is successfully converted, TCL_OK is returned.  The
 *      pointer to the element is returned via elemPtrPtr.  Otherwise, 
 *      TCL_ERROR is returned and an error message is left in interpreter's 
 *      result field.
 *
 *---------------------------------------------------------------------------
 */
static int
GetElementIterator(Tcl_Interp *interp, Graph *graphPtr, Tcl_Obj *objPtr,
               ElementIterator *iterPtr)
{
    Element *elemPtr;
    Blt_Chain chain;
    const char *string;
    char c;
    int numBytes;
    int length;

    iterPtr->graphPtr = graphPtr;
    iterPtr->type = ITER_SINGLE;
    iterPtr->link = NULL;
    iterPtr->tagName = Tcl_GetStringFromObj(objPtr, &numBytes);
    iterPtr->elemPtr = NULL;

    string = Tcl_GetStringFromObj(objPtr, &length);
    c = string[0];
    elemPtr = NULL;
    if (c == '\0') {
        elemPtr = NULL;
    } 
    if ((c == 'a') && (strcmp(iterPtr->tagName, "all") == 0)) {
        iterPtr->type  = ITER_ALL;
        iterPtr->tablePtr = &graphPtr->elements.nameTable;
    } else if ((c == 'c') && (strcmp(string, "current") == 0)) {
        GraphObject *objPtr;

        objPtr = Blt_GetCurrentItem(graphPtr->bindTable);
        /* Report only on elements. */
        if ((objPtr != NULL) && (!objPtr->isDeleted) &&
            (objPtr->classId & CID_ELEM_MASK)) {
            iterPtr->type = ITER_SINGLE;
            iterPtr->elemPtr = (Element *)objPtr;
        }
    } else if ((c == 'n') && (length > 5) && 
               (strncmp(string, "name:", 5) == 0)) {
        if (GetElementByName(interp, graphPtr, string + 5, &elemPtr) != TCL_OK){
            if (interp != NULL) {
                Tcl_AppendResult(interp, "can't find an element named \"", 
                        string + 5, "\" in \"", Tk_PathName(graphPtr->tkwin), 
                        "\"", (char *)NULL);
            }
            return TCL_ERROR;
        }
        iterPtr->type = ITER_SINGLE;
        iterPtr->elemPtr = elemPtr;
    } else if ((c == 't') && (length > 4) && 
               (strncmp(string, "tag:", 4) == 0)) {
        Blt_Chain chain;

        chain = Blt_Tags_GetItemList(&graphPtr->elements.tags, string + 4);
        if (chain == NULL) {
            return TCL_OK;
        }
        iterPtr->tagName = string + 4;
        iterPtr->link = Blt_Chain_FirstLink(chain);
        iterPtr->type = ITER_TAG;
    } else if (GetElementByName(NULL, graphPtr, string, &elemPtr) == TCL_OK) {
        iterPtr->type = ITER_SINGLE;
        iterPtr->elemPtr = elemPtr;
    } else if ((chain = Blt_Tags_GetItemList(&graphPtr->elements.tags, string)) 
               != NULL) {
        iterPtr->tagName = string;
        iterPtr->link = Blt_Chain_FirstLink(chain);
        iterPtr->type = ITER_TAG;
    } else {
        if (interp != NULL) {
            Tcl_AppendResult(interp, "can't find element name or tag \"", 
                string, "\" in \"", Tk_PathName(graphPtr->tkwin), "\"", 
                             (char *)NULL);
        }
        return TCL_ERROR;
    }   
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetElementFromObj --
 *
 *      Gets the element associated the given index, tag, or label.  This
 *      routine is used when you want only one tab.  It's an error if more
 *      than one tab is specified (e.g. "all" tag).  It's also an error if
 *      the tag is empty (no tabs are currently tagged).
 *
 *---------------------------------------------------------------------------
 */
static int 
GetElementFromObj(Tcl_Interp *interp, Graph *graphPtr, Tcl_Obj *objPtr,
                  Element **elemPtrPtr)
{
    ElementIterator iter;
    Element *firstPtr;

    if (GetElementIterator(interp, graphPtr, objPtr, &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    firstPtr = FirstTaggedElement(&iter);
    if (firstPtr != NULL) {
        Element *nextPtr;

        nextPtr = NextTaggedElement(&iter);
        if (nextPtr != NULL) {
            if (interp != NULL) {
                Tcl_AppendResult(interp, "multiple elements specified by \"", 
                        Tcl_GetString(objPtr), "\"", (char *)NULL);
            }
            return TCL_ERROR;
        }
    }
    *elemPtrPtr = firstPtr;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetIndex --
 *
 *      Given a string representing the index of a pair of x,y coordinates,
 *      return the numeric index.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static int
GetIndex(Tcl_Interp *interp, Element *elemPtr, Tcl_Obj *objPtr, int *indexPtr)
{
    const char *string;

    string = Tcl_GetString(objPtr);
    if ((*string == 'e') && (strcmp("end", string) == 0)) {
        *indexPtr = NUMBEROFPOINTS(elemPtr) - 1;
    } else if (Blt_ExprIntFromObj(interp, objPtr, indexPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_GetElement --
 *
 *      Find the element represented the given name, returning a pointer to
 *      its data structure via elemPtrPtr.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Graph_GetElement(Tcl_Interp *interp, Graph *graphPtr, Tcl_Obj *objPtr, 
               Element **elemPtrPtr)
{
    return GetElementFromObj(interp, graphPtr, objPtr, elemPtrPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * DestroyElement --
 *
 *      Add a new element to the graph.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static void
DestroyElement(Element *elemPtr)
{
    Graph *graphPtr = elemPtr->obj.graphPtr;

    elemPtr->obj.isDeleted = TRUE;        /* Mark it as deleted. */

    /* Remove the element for the graph's hash table of elements */
    if (elemPtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&graphPtr->elements.nameTable, elemPtr->hashPtr);
    }
    /* Remove it also from the element display list */
    if (elemPtr->link != NULL) {
        Blt_Chain_DeleteLink(graphPtr->elements.displayList, elemPtr->link);
    }
    Blt_Tags_ClearTagsFromItem(&graphPtr->elements.tags, elemPtr);
    Blt_DeleteBindings(graphPtr->bindTable, elemPtr);
    Blt_Graph_RemoveLegendElement(graphPtr, elemPtr);
    Blt_DeleteHashTable(&elemPtr->activeTable);
    Blt_FreeOptions(elemPtr->configSpecs, (char *)elemPtr,graphPtr->display, 0);
    /*
     * Call the element's own destructor to release the memory and resources
     * allocated for it.
     */
    (*elemPtr->procsPtr->destroyProc) (graphPtr, elemPtr);
    if (elemPtr->label != NULL) {
        Blt_Free(elemPtr->label);
    }
    Tcl_EventuallyFree(elemPtr, FreeElement);
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateElement --
 *
 *      Add a new element to the graph.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static int
CreateElement(Graph *graphPtr, Tcl_Interp *interp, int objc, 
              Tcl_Obj *const *objv, ClassId classId)
{
    Element *elemPtr;
    Blt_HashEntry *hPtr;
    int isNew;
    const char *string, *prefix;

    switch (classId) {
    case CID_ELEM_BAR:
        prefix = "bar";         break;
    case CID_ELEM_STRIP:
        prefix = "strip";       break;
    case CID_ELEM_LINE:
        prefix = "line";        break;
    case CID_ELEM_CONTOUR:
        prefix = "contour";     break;
    default:
        Tcl_AppendResult(interp, "unknown element type (", Blt_Itoa(classId),
                         ")", (char *)NULL);
        return TCL_ERROR;
    }
    string = Tcl_GetString(objv[3]);
    if (string[0] == '-') {
        int i;

        for (i = 1; i < INT_MAX; i++) {
            char ident[200];
            int isNew;

            /* Generate an element name. */
            Blt_FmtString(ident, 200, "%s%d", prefix, i);
            hPtr = Blt_CreateHashEntry(&graphPtr->elements.nameTable, ident, 
                &isNew);
            if (isNew) {
                break;
            }
        }
        assert(i < INT_MAX);
    } else {
        hPtr = Blt_CreateHashEntry(&graphPtr->elements.nameTable, string, 
                                   &isNew);
        if (!isNew) {
            Tcl_AppendResult(interp, "element \"", string, 
                "\" already exists in \"", Tcl_GetString(objv[0]), 
                "\"", (char *)NULL);
            return TCL_ERROR;
        }
        objv++, objc--;
    }
    switch (classId) {
    case CID_ELEM_BAR:
        elemPtr = Blt_Graph_BarElement(graphPtr, hPtr);
        break;
    case CID_ELEM_STRIP:
    case CID_ELEM_LINE:
        /* Stripcharts are line graphs with different options. */       
#ifdef OLDLINES
        elemPtr = Blt_Graph_LineElement(graphPtr, classId, hPtr);
#else
        elemPtr = Blt_Graph_LineElement2(graphPtr, classId, hPtr);
#endif
        break;
    case CID_ELEM_CONTOUR:
        elemPtr = Blt_Graph_ContourElement(graphPtr, classId, hPtr);
        break;
    default:
        return TCL_ERROR;
    }
    Blt_InitHashTable(&elemPtr->activeTable, BLT_ONE_WORD_KEYS);
    elemPtr->numActiveIndices = -1;
    /* Establish the default configuration options first. */
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
        elemPtr->obj.name, "Element", elemPtr->configSpecs, 0, NULL,
        (char *)elemPtr, 0) != TCL_OK) {
        DestroyElement(elemPtr);
        return TCL_ERROR;
    }
    /* Then let the user configuration options override. */
    if (Blt_ConfigureComponentFromObj(interp, graphPtr->tkwin, 
        elemPtr->obj.name, "Element", elemPtr->configSpecs, objc-3, objv+3,
        (char *)elemPtr, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        DestroyElement(elemPtr);
        return TCL_ERROR;
    }
    if ((*elemPtr->procsPtr->configProc) (graphPtr, elemPtr) != TCL_OK) {
        DestroyElement(elemPtr);
        return TCL_ERROR;
    }
    elemPtr->link = Blt_Chain_Append(graphPtr->elements.displayList, elemPtr);
    graphPtr->flags |= ELEMENT_CACHE_DIRTY;
    Blt_Graph_EventuallyRedraw(graphPtr);
    elemPtr->flags |= MAP_PENDING;
    graphPtr->flags |= RESET_AXES;
    Tcl_SetStringObj(Tcl_GetObjResult(interp), elemPtr->obj.name, -1);
    return TCL_OK;
}

void
Blt_Graph_DestroyElementTags(Graph *graphPtr)
{
    Blt_Tags_Reset(&graphPtr->elements.tags);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_DestroyElements --
 *
 *      Removes all the graph's elements. This routine is called when the
 *      graph is destroyed.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Memory allocated for the graph's elements is freed.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_DestroyElements(Graph *graphPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;

    for (hPtr = Blt_FirstHashEntry(&graphPtr->elements.nameTable, &iter);
         hPtr != NULL;  hPtr = Blt_NextHashEntry(&iter)) {
        Element *elemPtr;

        elemPtr = Blt_GetHashValue(hPtr);
        elemPtr->hashPtr = NULL;
        DestroyElement(elemPtr);
    }
}

void
Blt_Graph_ConfigureElements(Graph *graphPtr)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_FirstLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        (*elemPtr->procsPtr->configProc) (graphPtr, elemPtr);
    }
}

void
Blt_Graph_MapElements(Graph *graphPtr)
{
    Blt_ChainLink link;

    if (graphPtr->mode != BARS_INFRONT) {
        Blt_Graph_ResetBarGroups(graphPtr);
    }
    for (link = Blt_Chain_FirstLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (IGNORE_ELEMENT(elemPtr)) {
            continue;
        }
        if ((graphPtr->flags & FULL_MAP) || (elemPtr->flags & MAP_PENDING)) {
            (*elemPtr->procsPtr->mapProc) (graphPtr, elemPtr);
            elemPtr->flags &= ~MAP_PENDING;
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DrawElements --
 *
 *      Calls the individual element drawing routines for each element.
 *
 * Results:
 *      None
 *
 * Side Effects:
 *      Elements are drawn into the drawable (pixmap) which will eventually be
 *      displayed in the graph window.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_DrawElements(Graph *graphPtr, Drawable drawable)
{
    Blt_ChainLink link;

    /* Draw with respect to the stacking order. */
    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if ((elemPtr->state == STATE_DISABLED) && 
            ((elemPtr->flags & HIDDEN) == 0)) {
            (*elemPtr->procsPtr->drawNormalProc)(graphPtr, drawable, elemPtr);
        }
    }
    /* Draw with respect to the stacking order. */
    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->state == STATE_DISABLED) {
            continue;
        }
        if ((elemPtr->flags & HIDDEN) == 0) {
            (*elemPtr->procsPtr->drawNormalProc)(graphPtr, drawable, elemPtr);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DrawActiveElements --
 *
 *      Calls the individual element drawing routines to display the active
 *      colors for each element.
 *
 * Results:
 *      None
 *
 * Side Effects:
 *      Elements are drawn into the drawable (pixmap) which will eventually be
 *      displayed in the graph window.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_DrawActiveElements(Graph *graphPtr, Drawable drawable)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if ((elemPtr->flags & (HIDDEN|ACTIVE)) == ACTIVE) {
            (*elemPtr->procsPtr->drawActiveProc)(graphPtr, drawable, elemPtr);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ElementsToPostScript --
 *
 *      Generates PostScript output for each graph element in the element
 *      display list.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_ElementsToPostScript(Graph *graphPtr, Blt_Ps ps)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->flags & HIDDEN) {
            continue;
        }
        /* Comment the PostScript to indicate the start of the element */
        Blt_Ps_Format(ps, "\n%% Element \"%s\"\n\n", elemPtr->obj.name);
        (*elemPtr->procsPtr->psPrintNormalProc) (graphPtr, ps, elemPtr);
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ActiveElementsToPostScript --
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_ActiveElementsToPostScript( Graph *graphPtr, Blt_Ps ps)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if ((elemPtr->flags & (HIDDEN|ACTIVE)) == ACTIVE) {
            Blt_Ps_Format(ps, "\n%% Active Element \"%s\"\n\n", 
                elemPtr->obj.name);
            (*elemPtr->procsPtr->psPrintActiveProc)(graphPtr, ps, elemPtr);
        }
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ElementsToPdf --
 *
 *      Prints graph element in the display list.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_ElementsToPdf(Graph *graphPtr, Blt_Pdf pdf)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->procsPtr->pdfPrintNormalProc == NULL)  {
            continue;
        }
        if (elemPtr->flags & HIDDEN) {
            continue;
        }
        /* Comment the PostScript to indicate the start of the element */
        Blt_Pdf_Format(pdf, "\n%% Element \"%s\"\n\n", elemPtr->obj.name);
        (*elemPtr->procsPtr->pdfPrintNormalProc)(graphPtr, pdf, elemPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ActiveElementsToPdf --
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_ActiveElementsToPdf(Graph *graphPtr, Blt_Pdf pdf)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->procsPtr->pdfPrintActiveProc == NULL) {
            continue;
        }
        if ((elemPtr->flags & (HIDDEN|ACTIVE)) == ACTIVE) {
            Blt_Pdf_Format(pdf, "\n%% Active Element \"%s\"\n\n", 
                elemPtr->obj.name);
            (*elemPtr->procsPtr->pdfPrintActiveProc)(graphPtr, pdf, elemPtr);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ElementsToSvg --
 *
 *      Prints graph element in the display list.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_ElementsToSvg(Graph *graphPtr, Blt_Svg svg)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->procsPtr->svgPrintNormalProc == NULL)  {
            continue;
        }
        if (elemPtr->flags & HIDDEN) {
            continue;
        }
        /* Comment the PostScript to indicate the start of the element */
        Blt_Svg_Format(svg, "<!-- Element \"%s\" -->\n\n", elemPtr->obj.name);
        (*elemPtr->procsPtr->svgPrintNormalProc)(graphPtr, svg, elemPtr);
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ActiveElementsToSvg --
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_ActiveElementsToSvg(Graph *graphPtr, Blt_Svg svg)
{
    Blt_ChainLink link;

    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->procsPtr->svgPrintActiveProc == NULL) {
            continue;
        }
        if ((elemPtr->flags & (HIDDEN|ACTIVE)) == ACTIVE) {
            Blt_Svg_Format(svg, "\n%% Active Element \"%s\"\n\n", 
                elemPtr->obj.name);
            (*elemPtr->procsPtr->svgPrintActiveProc)(graphPtr, svg, elemPtr);
        }
    }
}


/*
 *---------------------------------------------------------------------------
 *
 * ActiveClearOp --
 *
 *      Clears the active indices for the named element.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element active clear $elem
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ActiveClearOp(ClientData clientData, Tcl_Interp *interp, int objc,
              Tcl_Obj *const *objv)
{
    Element *elemPtr;
    ElementIterator iter;
    Graph *graphPtr = clientData;

    if (GetElementIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
         elemPtr = NextTaggedElement(&iter)) {
        elemPtr->flags &= ~(ACTIVE | ACTIVE_PENDING);
        Blt_DeleteHashTable(&elemPtr->activeTable);
        Blt_InitHashTable(&elemPtr->activeTable, BLT_ONE_WORD_KEYS);
        elemPtr->numActiveIndices = 0;
        elemPtr->flags |= (ACTIVE | ACTIVE_PENDING);
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveIndicesOp --
 *
 *      Returns the indices off all the active points in the element.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element active indices $elem
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ActiveIndicesOp(ClientData clientData, Tcl_Interp *interp, int objc,
                Tcl_Obj *const *objv)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;
    Element *elemPtr;
    Graph *graphPtr = clientData;
    Tcl_Obj *listObjPtr;

    if (GetElementFromObj(interp, graphPtr, objv[4], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (hPtr = Blt_FirstHashEntry(&elemPtr->activeTable, &iter); hPtr != NULL;
         hPtr = Blt_NextHashEntry(&iter)) {
        size_t lindex;

        lindex = (size_t)Blt_GetHashValue(hPtr);
        Tcl_ListObjAppendElement(interp, listObjPtr, Tcl_NewWideIntObj(lindex));
    }
    Tcl_SetObjResult(interp, listObjPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveSetOp --
 *
 *      Activates the points of the designated indices in the element.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element active set $elem ?indices...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ActiveSetOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Element *elemPtr;
    Graph *graphPtr = clientData;
    int i;

    if (GetElementFromObj(interp, graphPtr, objv[4], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    for (i = 5; i < objc; i++) {
        int index;
        Blt_HashEntry *hPtr;
        int isNew;

        if (GetIndex(interp, elemPtr, objv[i], &index) != TCL_OK) {
            return TCL_ERROR;
        }
        hPtr = Blt_CreateHashEntry(&elemPtr->activeTable,
                                   (char *)(intptr_t)index, &isNew);
        if (hPtr == NULL) {
            Tcl_AppendResult(interp, "can't set index \"", 
                Tcl_GetString(objv[i]), "\" to active", (char *)NULL);
            return TCL_ERROR;
        }
        Blt_SetHashValue(hPtr, (intptr_t)index);
    }
    elemPtr->flags |= (ACTIVE | ACTIVE_PENDING);
    elemPtr->numActiveIndices = elemPtr->activeTable.numEntries;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveToggleOp --
 *
 *      Toggle the activation of the points of the designated indices in 
 *      the element.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element active toggle $elem ?indices...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ActiveToggleOp(ClientData clientData, Tcl_Interp *interp, int objc,
               Tcl_Obj *const *objv)
{
    Element *elemPtr;
    Graph *graphPtr = clientData;
    int i;

    if (GetElementFromObj(interp, graphPtr, objv[4], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    for (i = 5; i < objc; i++) {
        int index;
        Blt_HashEntry *hPtr;
        int isNew;

        if (GetIndex(interp, elemPtr, objv[i], &index) != TCL_OK) {
            return TCL_ERROR;
        }
        hPtr = Blt_CreateHashEntry(&elemPtr->activeTable,
                                   (char *)(intptr_t)index, &isNew);
        if (hPtr == NULL) {
            Tcl_AppendResult(interp, "can't set index \"", 
                Tcl_GetString(objv[i]), "\" to active", (char *)NULL);
            return TCL_ERROR;
        }
        if (!isNew) {
            Blt_DeleteHashEntry(&elemPtr->activeTable, hPtr);
        } else {
            Blt_SetHashValue(hPtr, (intptr_t)index);
        }
    }
    elemPtr->flags |= (ACTIVE | ACTIVE_PENDING);
    elemPtr->numActiveIndices = elemPtr->activeTable.numEntries;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveUnsetOp --
 *
 *      Activates the points of the designated indices in the element.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element active unset $elem ?indices...?
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ActiveUnsetOp(ClientData clientData, Tcl_Interp *interp, int objc,
              Tcl_Obj *const *objv)
{
    Element *elemPtr;
    Graph *graphPtr = clientData;
    int i;

    if (GetElementFromObj(interp, graphPtr, objv[4], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    for (i = 5; i < objc; i++) {
        int index;
        Blt_HashEntry *hPtr;

        if (GetIndex(interp, elemPtr, objv[i], &index) != TCL_OK) {
            return TCL_ERROR;
        }
        hPtr = Blt_FindHashEntry(&elemPtr->activeTable,
                                 (char *)(intptr_t)index);
        if (hPtr == NULL) {
            continue;
        }
        Blt_DeleteHashEntry(&elemPtr->activeTable, hPtr);
    }
    elemPtr->flags |= (ACTIVE | ACTIVE_PENDING);
    elemPtr->numActiveIndices = elemPtr->activeTable.numEntries;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ActiveOp --
 *
 *      Marks data points of elements (given by their index) as active.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element active set $elem $indices
 *      pathName element active unset $elem $indices
 *      pathName element active clear $elem
 *      pathName element active indices $elem
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec activeOps[] =
{
    {"clear",        1, ActiveClearOp,     5, 5, "elemName",},
    {"indices",      1, ActiveIndicesOp,   5, 5, "elemName",},
    {"set",          1, ActiveSetOp,       5, 0, "elemName ?indices...?",},
    {"toggle",       1, ActiveToggleOp,    5, 0, "elemName ?indices...?",},
    {"unset",        1, ActiveUnsetOp,     5, 0, "elemName ?indices...?",},
};
static int numActiveOps = sizeof(activeOps) / sizeof(Blt_OpSpec);

static int
ActiveOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numActiveOps, activeOps, BLT_OP_ARG3, 
        objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc) (clientData, interp, objc, objv);
}

/*
 *---------------------------------------------------------------------------
 *
 * ActivateOp --
 *
 *      Marks data points of elements (given by their index) as active.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element activate
 *      pathName element activate $elem 
 *      pathName element activate $elem $indices
 *
 *---------------------------------------------------------------------------
 */
static int
ActivateOp(ClientData clientData, Tcl_Interp *interp, int objc,
           Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;

    if (objc == 3) {
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;
        Tcl_Obj *listObjPtr;

        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
        /* List all the currently active elements */
        for (hPtr = Blt_FirstHashEntry(&graphPtr->elements.nameTable, &iter);
             hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
            Element *elemPtr;       

            elemPtr = Blt_GetHashValue(hPtr);
            if (elemPtr->flags & ACTIVE) {
                Tcl_ListObjAppendElement(interp, listObjPtr, 
                        Tcl_NewStringObj(elemPtr->obj.name, -1));
            }
        }
        Tcl_SetObjResult(interp, listObjPtr);
        return TCL_OK;
    } else if (objc == 4) {
        Element *elemPtr;
        ElementIterator iter;

        if (GetElementIterator(NULL, graphPtr, objv[3], &iter) != TCL_OK) {
            return TCL_OK;              /* Can't find named tag or element.
                                         * Just ignore the request. */
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            Blt_DeleteHashTable(&elemPtr->activeTable);
            Blt_InitHashTable(&elemPtr->activeTable, BLT_ONE_WORD_KEYS);
            elemPtr->numActiveIndices = -1;
            elemPtr->flags |= ACTIVE | ACTIVE_PENDING;
            Blt_Graph_EventuallyRedraw(graphPtr);
        }
    } else if (objc > 4) {
        int i;
        int numIndices;
        Element *elemPtr;

        if (Blt_Graph_GetElement(NULL, graphPtr, objv[3], &elemPtr) != TCL_OK) {
            return TCL_OK;              /* Can't find named tag or element.
                                         * Just ignore the request. */
        }
        for (i = 4; i < objc; i++) {
            int index, isNew;
            Blt_HashEntry *hPtr;

            if (GetIndex(interp, elemPtr, objv[i], &index) != TCL_OK) {
                return TCL_ERROR;
            }
            hPtr = Blt_CreateHashEntry(&elemPtr->activeTable,
                                       (char *)(intptr_t)index, &isNew);
            if (hPtr == NULL) {
                Tcl_AppendResult(interp, "can't set index \"", 
                        Tcl_GetString(objv[i]), "\" to active", (char *)NULL);
                return TCL_ERROR;
            }
        }
        numIndices = elemPtr->activeTable.numEntries;
        elemPtr->numActiveIndices = numIndices;
        elemPtr->flags |= ACTIVE | ACTIVE_PENDING;
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
    return TCL_OK;
}

ClientData
Blt_Graph_MakeElementTag(Graph *graphPtr, const char *tagName)
{
    Blt_HashEntry *hPtr;
    int isNew;

    hPtr = Blt_CreateHashEntry(&graphPtr->elements.bindTagTable, tagName, 
        &isNew);
    return Blt_GetHashKey(&graphPtr->elements.bindTagTable, hPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * BindOp --
 *
 *      pathName element bind elemName sequence command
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
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;
        Tcl_Obj *listObjPtr;

        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
        for (hPtr = Blt_FirstHashEntry(&graphPtr->elements.bindTagTable, &iter);
             hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
            const char *tagName;
            Tcl_Obj *objPtr;

            tagName = Blt_GetHashKey(&graphPtr->elements.bindTagTable, hPtr);
            objPtr = Tcl_NewStringObj(tagName, -1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
        Tcl_SetObjResult(interp, listObjPtr);
        return TCL_OK;
    }
    return Blt_ConfigureBindingsFromObj(interp, graphPtr->bindTable,
        Blt_Graph_MakeElementTag(graphPtr, Tcl_GetString(objv[3])), 
        objc - 4, objv + 4);
}

/*
 *---------------------------------------------------------------------------
 *
 * CreateOp --
 *
 *      Add a new element to the graph (using the default type of the graph).
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
static int
CreateOp(Graph *graphPtr, Tcl_Interp *interp, int objc, Tcl_Obj *const *objv,
         ClassId classId)
{
    return CreateElement(graphPtr, interp, objc, objv, classId);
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
    Element *elemPtr;
    Graph *graphPtr = clientData;

    if (GetElementFromObj(interp, graphPtr, objv[3], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    if (Blt_ConfigureValueFromObj(interp, graphPtr->tkwin, elemPtr->configSpecs,
        (char *)elemPtr, objv[4], 0) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * NearestOp --
 *
 *      Find the element nearest to the specified screen coordinates.
 *      Options:
 *      -halo           Consider points only with this maximum distance
 *                      from the picked coordinate.
 *      -interpolate    Find nearest point along element traces, not just
 *                      data points.
 *      -along
 *      -all            Return the elements and points of every point 
 *                      within the halo.
 *
 * Results:
 *      A standard TCL result. If an element could be found within the halo
 *      distance, the interpreter result is "1", otherwise "0".  If a nearest
 *      element exists, the designated TCL array variable will be set with the
 *      following information:
 *
 *      1) the element name,
 *      2) the index of the nearest point,
 *      3) the distance (in screen coordinates) from the picked X-Y
 *         coordinate and the nearest point,
 *      4) the X coordinate (graph coordinate) of the nearest point,
 *      5) and the Y-coordinate.
 *
 *      pathName element nearest x y ?switches? ?element...?
 *      
 *---------------------------------------------------------------------------
 */

static Blt_ConfigSpec nearestSpecs[] = {
    {BLT_CONFIG_CUSTOM, "-along", (char *)NULL, (char *)NULL,
        (char *)NULL, Blt_Offset(NearestElement, along), 0, &alongOption},
    {BLT_CONFIG_PIXELS_NNEG, "-halo", (char *)NULL, (char *)NULL,
        (char *)NULL, Blt_Offset(NearestElement, halo), 0},
    {BLT_CONFIG_BOOLEAN, "-interpolate", (char *)NULL, (char *)NULL,
        (char *)NULL, Blt_Offset(NearestElement, mode), 0 }, 
    {BLT_CONFIG_END, (char *)NULL, (char *)NULL, (char *)NULL,
        (char *)NULL, 0, 0}
};

static int
NearestOp(ClientData clientData, Tcl_Interp *interp, int objc,
          Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    NearestElement nearest;
    const char *string;
    int i, x, y;

    if (graphPtr->flags & RESET_AXES) {
        Blt_Graph_ResetAxes(graphPtr);
    }
    if (Tcl_GetIntFromObj(interp, objv[3], &x) != TCL_OK) {
        Tcl_AddErrorInfo(interp, "\n    (bad window x-coordinate)");
        return TCL_ERROR;
    }
    if (Tcl_GetIntFromObj(interp, objv[4], &y) != TCL_OK) {
        Tcl_AddErrorInfo(interp, "\n    (bad window y-coordinate)");
        return TCL_ERROR;
    }
    for (i = 5; i < objc; i += 2) {     /* Count switches-value pairs */
        string = Tcl_GetString(objv[i]);
        if ((string[0] != '-') || 
            ((string[1] == '-') && (string[2] == '\0'))) {
            break;
        }
    }
    if (i > objc) {
        i = objc;
    }

    memset(&nearest, 0, sizeof(NearestElement));
    nearest.mode = NEAREST_SEARCH_POINTS;
    nearest.halo = graphPtr->halo;
    nearest.along = NEAREST_SEARCH_XY;
    nearest.x = x;
    nearest.y = y;

    if (Blt_ConfigureWidgetFromObj(interp, graphPtr->tkwin, nearestSpecs, i - 5,
        objv + 5, (char *)&nearest, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        return TCL_ERROR;               /* Error occurred processing an
                                         * option. */
    }
    if (i < objc) {
        string = Tcl_GetString(objv[i]);
        if (string[0] == '-') {
            i++;                        /* Skip "--" */
        }
    }
    nearest.maxDistance = nearest.halo;
    nearest.distance = nearest.maxDistance + 1;

    if (i < objc) {
        for ( /* empty */ ; i < objc; i++) {
            ElementIterator iter;
            Element *elemPtr;

            if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK){
                return TCL_ERROR;
            }
            for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
                 elemPtr = NextTaggedElement(&iter)) {
                if (IGNORE_ELEMENT(elemPtr)) {
                    continue;
                }
                if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
                    continue;
                }
                (*elemPtr->procsPtr->nearestProc) (graphPtr, elemPtr, &nearest);
            }
        }
    } else {
        Blt_ChainLink link;
        /* 
         * Find the nearest point from the set of displayed elements,
         * searching the display list from back to front.  That way if the
         * points from two different elements overlay each other exactly, the
         * last one picked will be the topmost.
         */
        for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
             link != NULL; link = Blt_Chain_PrevLink(link)) {
            Element *elemPtr;

            elemPtr = Blt_Chain_GetValue(link);
            if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
                continue;
            }
            (*elemPtr->procsPtr->nearestProc)(graphPtr, elemPtr, &nearest);
        }
    }
    if (nearest.distance <= nearest.maxDistance) {
        Tcl_Obj *objPtr, *listObjPtr;
        Element *elemPtr;

        /* Return a list of name value pairs. */
        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);

        elemPtr = nearest.item;
        /* Name of nearest element. */
        objPtr = Tcl_NewStringObj("name", 4);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1); 
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);

        /* Index of nearest data point in element.  */
        objPtr = Tcl_NewStringObj("index", 5);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        objPtr = Tcl_NewIntObj(nearest.index);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
                
        /* X-coordindate of nearest data point. */
        objPtr = Tcl_NewStringObj("x", 1);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(nearest.point.x);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);

        /* Y-coordindate of nearest data point. */
        objPtr = Tcl_NewStringObj("y", 1);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(nearest.point.y);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
                
        /* Distance to nearest point. */
        objPtr = Tcl_NewStringObj("dist", 4);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(nearest.distance);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
                
        Tcl_SetObjResult(interp, listObjPtr);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ClosestOp --
 *
 *      Find the element nearest to the specified screen coordinates.
 *      Options:
 *      -halo           Consider points only with this maximum distance
 *                      from the picked coordinate.
 *      -interpolate    Find nearest point along element traces, not just
 *                      data points.
 *      -along
 *      -all            Return the elements and points of every point 
 *                      within the halo.
 *
 * Results:
 *      A standard TCL result. If an element could be found within the halo
 *      distance, the interpreter result is "1", otherwise "0".  If a nearest
 *      element exists, the designated TCL array variable will be set with the
 *      following information:
 *
 *      1) the element name,
 *      2) the index of the nearest point,
 *      3) the distance (in screen coordinates) from the picked X-Y
 *         coordinate and the nearest point,
 *      4) the X coordinate (graph coordinate) of the nearest point,
 *      5) and the Y-coordinate.
 *
 *      pathName element closest x y varName ?switches? elements
 *      
 *---------------------------------------------------------------------------
 */

static int
ClosestOp(ClientData clientData, Tcl_Interp *interp, int objc,
          Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    NearestElement nearest;
    const char *string;
    const char *varName;
    int i, x, y;

    if (graphPtr->flags & RESET_AXES) {
        Blt_Graph_ResetAxes(graphPtr);
    }
    if (Tcl_GetIntFromObj(interp, objv[3], &x) != TCL_OK) {
        Tcl_AddErrorInfo(interp, "\n    (bad window x-coordinate)");
        return TCL_ERROR;
    }
    if (Tcl_GetIntFromObj(interp, objv[4], &y) != TCL_OK) {
        Tcl_AddErrorInfo(interp, "\n    (bad window y-coordinate)");
        return TCL_ERROR;
    }
    varName = Tcl_GetString(objv[5]);
    for (i = 6; i < objc; i += 2) {     /* Count switches-value pairs */
        string = Tcl_GetString(objv[i]);
        if ((string[0] != '-') || 
            ((string[1] == '-') && (string[2] == '\0'))) {
            break;
        }
    }
    if (i > objc) {
        i = objc;
    }

    memset(&nearest, 0, sizeof(NearestElement));
    nearest.mode = NEAREST_SEARCH_POINTS;
    nearest.halo = graphPtr->halo;
    nearest.along = NEAREST_SEARCH_XY;
    nearest.x = x;
    nearest.y = y;

    if (Blt_ConfigureWidgetFromObj(interp, graphPtr->tkwin, nearestSpecs, i - 6,
        objv + 6, (char *)&nearest, BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        return TCL_ERROR;               /* Error occurred processing an
                                         * option. */
    }
    if (i < objc) {
        string = Tcl_GetString(objv[i]);
        if (string[0] == '-') {
            i++;                        /* Skip "--" */
        }
    }
    nearest.maxDistance = nearest.halo;
    nearest.distance = nearest.maxDistance + 1;

    if (i < objc) {
        for ( /* empty */ ; i < objc; i++) {
            ElementIterator iter;
            Element *elemPtr;

            if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK){
                return TCL_ERROR;
            }
            for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
                 elemPtr = NextTaggedElement(&iter)) {

                if (IGNORE_ELEMENT(elemPtr)) {
                    continue;
                }
                if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
                    continue;
                }
                (*elemPtr->procsPtr->nearestProc) (graphPtr, elemPtr, &nearest);
            }
        }
    } else {
        Blt_ChainLink link;

        /* 
         * Find the nearest point from the set of displayed elements,
         * searching the display list from back to front.  That way if the
         * points from two different elements overlay each other exactly, the
         * last one picked will be the topmost.
         */
        for (link = Blt_Chain_LastLink(graphPtr->elements.displayList); 
             link != NULL; link = Blt_Chain_PrevLink(link)) {
            Element *elemPtr;

            elemPtr = Blt_Chain_GetValue(link);
            if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
                continue;
            }
            (*elemPtr->procsPtr->nearestProc)(graphPtr, elemPtr, &nearest);
        }
    }
    if (nearest.distance <= nearest.maxDistance) {
        Tcl_Obj *objPtr;
        int flags = TCL_LEAVE_ERR_MSG;
        Element *elemPtr;
        /*
         *  Return an array of 5 elements
         */
        elemPtr = nearest.item;
        objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
        if (Tcl_SetVar2Ex(interp, varName, "name", objPtr, flags) == NULL) {
            return TCL_ERROR;
        }
        objPtr = Tcl_NewIntObj(nearest.index);
        if (Tcl_SetVar2Ex(interp, varName, "index", objPtr, flags) == NULL) {
            return TCL_ERROR;
        }
        objPtr = Tcl_NewDoubleObj(nearest.point.x);
        if (Tcl_SetVar2Ex(interp, varName, "x", objPtr, flags) == NULL) {
            return TCL_ERROR;
        }
        objPtr = Tcl_NewDoubleObj(nearest.point.y);
        if (Tcl_SetVar2Ex(interp, varName, "y", objPtr, flags) == NULL) {
            return TCL_ERROR;
        }
        objPtr = Tcl_NewDoubleObj(nearest.distance);
        if (Tcl_SetVar2Ex(interp, varName, "dist", objPtr, flags) == NULL) {
            return TCL_ERROR;
        }
        Tcl_SetBooleanObj(Tcl_GetObjResult(interp), 1);
    } else {
        int flags = TCL_LEAVE_ERR_MSG;
        if (Tcl_SetVar2(interp, varName, "name", "", flags) == NULL) {
            return TCL_ERROR;
        }
        Tcl_SetBooleanObj(Tcl_GetObjResult(interp), 0);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureOp --
 *
 *      Sets the element specifications by the given the command line
 *      arguments and calls the element specification configuration
 *      routine. If zero or one command line options are given, only
 *      information about the option(s) is returned in interp->result.  If the
 *      element configuration has changed and the element is currently
 *      displayed, the axis limits are updated and recomputed.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *      Graph will be redrawn to reflect the new display list.
 *
 *      $g element configure $elem ?value options?
 *---------------------------------------------------------------------------
 */
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Element *elemPtr;
    ElementIterator iter;
    Graph *graphPtr = clientData;

    /* Figure out where the option value pairs begin */
    if (objc == 4) {
        if (GetElementFromObj(interp, graphPtr, objv[3], &elemPtr) != TCL_OK) {
            return TCL_ERROR;           /* Can't find named element */
        }
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, 
                elemPtr->configSpecs, (char *)elemPtr, (Tcl_Obj *)NULL, 
                BLT_CONFIG_OBJV_ONLY);
    } else if (objc == 5) {
        if (GetElementFromObj(interp, graphPtr, objv[3], &elemPtr) != TCL_OK) {
            return TCL_ERROR;           /* Can't find named element */
        }
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, 
                elemPtr->configSpecs, (char *)elemPtr, objv[4], 
                BLT_CONFIG_OBJV_ONLY);

    } 
    if (GetElementIterator(interp, graphPtr, objv[3], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
         elemPtr = NextTaggedElement(&iter)) {

        if (Blt_ConfigureWidgetFromObj(interp, graphPtr->tkwin, 
                elemPtr->configSpecs, objc - 4, objv + 4, (char *)elemPtr, 
                BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
            return TCL_ERROR;
        }
        if ((*elemPtr->procsPtr->configProc) (graphPtr, elemPtr) != TCL_OK) {
            return TCL_ERROR;           /* Failed to configure element */
        }
        if (Blt_ConfigModified(elemPtr->configSpecs, "-hide", (char *)NULL)) {
            graphPtr->flags |= RESET_AXES;
            elemPtr->flags |= MAP_PENDING;
        }
        /* If data points or axes have changed, reset the axes (may affect
         * autoscaling) and recalculate the screen points of the element. */

        if (Blt_ConfigModified(elemPtr->configSpecs, "-*data", "-map*", "-x",
                "-y", (char *)NULL)) {
            graphPtr->flags |= RESET_WORLD;
            elemPtr->flags |= MAP_PENDING;
        }
        /* The new label may change the size of the legend */
        if (Blt_ConfigModified(elemPtr->configSpecs, "-label", (char *)NULL)) {
            graphPtr->flags |= (MAP_WORLD | REDRAW_WORLD);
        }
            elemPtr->flags |= MAP_PENDING;
    }
    /* Update the pixmap if any configuration option changed */
    graphPtr->flags |= ELEMENT_CACHE_DIRTY | REDRAW_WORLD;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CutlineOp --
 *
 *      Computes the intersections of a cutline and the triangular mesh and
 *      their corresponding z-values.  The cutline is defined by 4 numbers
 *      (x1, y1, x2, y2) that are the screen coordinates of the cutline.
 *      The relative distance of the intersection along the cutline and the
 *      z-value at that intersection are saved to the given x and y
 *      vectors.
 *
 *      pathName element cutline elemName x1 y1 x2 y2 xVector yVector
 *
 *---------------------------------------------------------------------------
 */
static int
CutlineOp(ClientData clientData, Tcl_Interp *interp, int objc, 
              Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Blt_Vector *xv, *yv;
    Element *elemPtr;
    Segment2d cutline;

    if (Blt_Graph_GetElement(interp, graphPtr, objv[3], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    if (elemPtr->obj.classId != CID_ELEM_CONTOUR) {
        Tcl_AppendResult(interp, "element \"", Tcl_GetString(objv[3]), "\"",
                         " must be contour element", (char *)NULL);
        return TCL_ERROR;
    }
    if ((Tcl_GetDoubleFromObj(interp, objv[4], &cutline.p.x) != TCL_OK) ||
        (Tcl_GetDoubleFromObj(interp, objv[5], &cutline.p.y) != TCL_OK) ||
        (Tcl_GetDoubleFromObj(interp, objv[6], &cutline.q.x) != TCL_OK) ||
        (Tcl_GetDoubleFromObj(interp, objv[7], &cutline.q.y) != TCL_OK)) {
        return TCL_ERROR;               /* Bad coordinates. */
    }
    if ((Blt_GetVectorFromObj(interp, objv[8], &xv) != TCL_OK) ||
        (Blt_GetVectorFromObj(interp, objv[9], &yv) != TCL_OK))  {
        return TCL_ERROR;               /* Unknown vectors. */
    }
    Blt_Graph_ContourCutline(elemPtr, &cutline,  xv, yv);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DeactivateOp --
 *
 *      Clears the active bit for the named elements.
 *
 * Results:
 *      Returns TCL_OK if no errors occurred.
 *
 *      pathName element deactivate elem1 elem2 elem3...
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
DeactivateOp(ClientData clientData, Tcl_Interp *interp, int objc,
             Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    int i;

    for (i = 3; i < objc; i++) {
        Element *elemPtr;
        ElementIterator iter;

        if (GetElementIterator(NULL, graphPtr, objv[i], &iter) != TCL_OK) {
            continue;                   /* Can't find named tag or element.
                                         * Just ignore the request. */
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            elemPtr->flags &= ~(ACTIVE | ACTIVE_PENDING);
            if (elemPtr->activeTable.numEntries > 0) {
                Blt_DeleteHashTable(&elemPtr->activeTable);
                Blt_InitHashTable(&elemPtr->activeTable, BLT_ONE_WORD_KEYS);
            }
            elemPtr->numActiveIndices = -1;
        }
    }
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * DeleteOp --
 *
 *      Delete the named elements from the graph.
 *
 * Results:
 *      TCL_ERROR is returned if any of the named elements can not be found.
 *      Otherwise TCL_OK is returned;
 *
 * Side Effects:
 *      If the element is currently displayed, the plotting area of the graph
 *      is redrawn. Memory and resources allocated by the elements are
 *      released.
 *
 *      $g element delete tagOrName...
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
DeleteOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch cursor;
    Blt_HashTable selected;
    Graph *graphPtr = clientData;
    int i;

    Blt_InitHashTable(&selected, BLT_ONE_WORD_KEYS);
    for (i = 3; i < objc; i++) {
        Element *elemPtr;
        ElementIterator iter;

        if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK) {
            Blt_DeleteHashTable(&selected);
            return TCL_ERROR;
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            int isNew;
            Blt_HashEntry *hPtr;

            hPtr = Blt_CreateHashEntry(&selected, (char *)elemPtr, &isNew);
            Blt_SetHashValue(hPtr, elemPtr);
        }
    }
    for (hPtr = Blt_FirstHashEntry(&selected, &cursor); hPtr != NULL;
         hPtr = Blt_NextHashEntry(&cursor)) {
        Element *elemPtr;

        elemPtr = Blt_GetHashValue(hPtr);
        DestroyElement(elemPtr);
        graphPtr->flags |= RESET_WORLD;
        Blt_Graph_EventuallyRedraw(graphPtr);
    }
    Blt_DeleteHashTable(&selected);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ExistsOp --
 *
 *      Indicates if the named element exists in the graph.
 *
 * Results:
 *      The return value is a standard TCL result.  The interpreter result
 *      will contain "1" or "0".
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static int
ExistsOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Blt_HashEntry *hPtr;
    Graph *graphPtr = clientData;
    const char *name;

    name = Tcl_GetString(objv[3]);
    hPtr = Blt_FindHashEntry(&graphPtr->elements.nameTable, name);
    Tcl_SetBooleanObj(Tcl_GetObjResult(interp), (hPtr != NULL));
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * FindOp --
 *
 *      Indicates if the named element exists in the graph.
 *
 * Results:
 *      The return value is a standard TCL result.  The interpreter result
 *      will contain "1" or "0".
 *
 *      pathName element find $elem x1 y1 x2 y2
 *      pathName element find $elem xCenter yCenter radius
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static int
FindOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Element *elemPtr;
    Graph *graphPtr = clientData;

    if (Blt_Graph_GetElement(interp, graphPtr, objv[3], &elemPtr) != TCL_OK) {
        return TCL_ERROR;               /* Can't find named element */
    }
    if (objc == 7) {
        Blt_Chain chain;
        Blt_ChainLink link;
        Tcl_Obj *listObjPtr;
        int x, y, r;

        if ((Tcl_GetIntFromObj(interp, objv[4], &x) != TCL_OK) ||
            (Tcl_GetIntFromObj(interp, objv[5], &y) != TCL_OK) ||
            (Tcl_GetIntFromObj(interp, objv[6], &r) != TCL_OK)) {
            return TCL_ERROR;
        }
        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
        chain = (*elemPtr->procsPtr->findProc)(graphPtr, elemPtr, x, y, r);
        for (link = Blt_Chain_FirstLink(chain); link != NULL; 
             link = Blt_Chain_NextLink(link)) {
            size_t i;

            i = (size_t)Blt_Chain_GetValue(link);
            Tcl_ListObjAppendElement(interp, listObjPtr, Tcl_NewWideIntObj(i));
        }
        Blt_Chain_Destroy(chain);
        Tcl_SetObjResult(interp, listObjPtr);
    } else if (objc == 8) {
        int numPoints;
        int i;
        Tcl_Obj *listObjPtr;
        double *x, *y;
        double x1, x2, y1, y2, tmp;

        if ((Tcl_GetDoubleFromObj(interp, objv[4], &x1) != TCL_OK) ||
            (Tcl_GetDoubleFromObj(interp, objv[5], &y1) != TCL_OK) ||
            (Tcl_GetDoubleFromObj(interp, objv[6], &x2) != TCL_OK) ||
            (Tcl_GetDoubleFromObj(interp, objv[7], &y2) != TCL_OK)) {
            return TCL_ERROR;
        }
        if (x1 > x2) {
            tmp = x1, x1 = x2, x2 = tmp;
        }
        if (y1 > y2) {
            tmp = y1, y1 = y2, y2 = tmp;
        }
        numPoints = NUMBEROFPOINTS(elemPtr);
        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
        x = elemPtr->x.values;
        y = elemPtr->y.values;
        for (i = 0; i < numPoints; i++) {
            if ((!FINITE(x[i])) || (!FINITE(y[i]))) {
                continue;
            }
            if ((x[i] < x1) || (x[i] > x2) || (y[i] < y1) || (y[i] > y2)) {
                continue;
            }
            Tcl_ListObjAppendElement(interp, listObjPtr, Tcl_NewIntObj(i));
        }
        Tcl_SetObjResult(interp, listObjPtr);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * GetOp --
 *
 *      Returns the name of the picked element (using the element bind
 *      operation).  Right now, the only name accepted is "current".
 *
 * Results:
 *      A standard TCL result.  The interpreter result will contain the name
 *      of the element.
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
        /* Report only on elements. */
        if ((objPtr != NULL) && (!objPtr->isDeleted) &&
            (objPtr->classId & CID_ELEM_MASK)) {
            Tcl_SetStringObj(Tcl_GetObjResult(interp), objPtr->name, -1);
        }
    }
    return TCL_OK;
}

static Tcl_Obj *
DisplayListObj(Graph *graphPtr)
{
    Tcl_Obj *listObjPtr;
    Blt_ChainLink link;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (link = Blt_Chain_FirstLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;
        Tcl_Obj *objPtr;

        elemPtr = Blt_Chain_GetValue(link);
        objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
        Tcl_ListObjAppendElement(graphPtr->interp, listObjPtr, objPtr);
    }
    return listObjPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * LowerOp --
 *
 *      Lowers one or more elements by reordering them the bottom of the
 *      display list.
 *
 *      pathName element lower ?elemName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
LowerOp(ClientData clientData, Tcl_Interp *interp, int objc,
        Tcl_Obj *const *objv)
{
    Blt_Chain chain;
    Blt_ChainLink link, next;
    Blt_HashTable selected;
    Graph *graphPtr = clientData;
    int i;

    Blt_InitHashTable(&selected, BLT_ONE_WORD_KEYS);
    chain = Blt_Chain_Create();

    /* Step 1:  Take the named elements out of the display list and put
     *          them into temporary list. Use a hash table to collect only
     *          the unique elements. */
    for (i = 3; i < objc; i++) {
        Element *elemPtr;
        ElementIterator iter;

        if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK) {
            Blt_DeleteHashTable(&selected);
            return TCL_ERROR;
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            int isNew;

            Blt_CreateHashEntry(&selected, (char *)elemPtr, &isNew);
            if (isNew) {
                Blt_Chain_UnlinkLink(graphPtr->elements.displayList, 
                                     elemPtr->link); 
                Blt_Chain_LinkAfter(chain, elemPtr->link, NULL); 
            }
        }
    }
    Blt_DeleteHashTable(&selected);
    /* Step 2:  Append the list of the named elements to the end of the
     *          display list, lowering them. */
    for (link = Blt_Chain_FirstLink(chain); link != NULL; link = next) {
        next = Blt_Chain_NextLink(link);
        Blt_Chain_UnlinkLink(chain, link); 
        Blt_Chain_LinkAfter(graphPtr->elements.displayList, link, NULL); 
    }   
    Blt_Chain_Destroy(chain);
    Tcl_SetObjResult(interp, DisplayListObj(graphPtr));
    graphPtr->flags |= RESET_WORLD;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * NamesOp --
 *
 *      Returns the names of the elements is the graph matching one of more
 *      patterns provided.  If no pattern arguments are given, then all
 *      element names will be returned.
 *
 * Results:
 *      The return value is a standard TCL result. The interpreter result will
 *      contain a TCL list of the element names.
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
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;

        for (hPtr = Blt_FirstHashEntry(&graphPtr->elements.nameTable, &iter);
             hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
            Element *elemPtr;
            Tcl_Obj *objPtr;

            elemPtr = Blt_GetHashValue(hPtr);
            objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
    } else {
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;

        for (hPtr = Blt_FirstHashEntry(&graphPtr->elements.nameTable, &iter);
             hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
            Element *elemPtr;
            int i;

            elemPtr = Blt_GetHashValue(hPtr);
            for (i = 3; i < objc; i++) {
                if (Tcl_StringMatch(elemPtr->obj.name,Tcl_GetString(objv[i]))) {
                    Tcl_Obj *objPtr;

                    objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
                    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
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
 * RaiseOp --
 *
 *      Raises one or more elements by reordering them within the display
 *      list.
 *
 *      pathName element raise ?elemName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
RaiseOp(ClientData clientData, Tcl_Interp *interp, int objc,
        Tcl_Obj *const *objv)
{
    Blt_Chain chain;
    Blt_ChainLink link, prev;
    Blt_HashTable selected;
    Graph *graphPtr = clientData;
    int i;

    Blt_InitHashTable(&selected, BLT_ONE_WORD_KEYS);
    chain = Blt_Chain_Create();

    /* Step 1:  Take the named elements out of the display list and put
     *          them into temporary list. Use a hash table to collect only
     *          the unique elements. */
    for (i = 3; i < objc; i++) {
        Element *elemPtr;
        ElementIterator iter;

        if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK) {
            Blt_DeleteHashTable(&selected);
            return TCL_ERROR;
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            int isNew;

            Blt_CreateHashEntry(&selected, (char *)elemPtr, &isNew);
            if (isNew) {
                Blt_Chain_UnlinkLink(graphPtr->elements.displayList, 
                                     elemPtr->link); 
                Blt_Chain_LinkAfter(chain, elemPtr->link, NULL); 
            }
        }
    }
    Blt_DeleteHashTable(&selected);
    /* Step 2:  Prepend each element of the list of the named elements to
     *          the beginning of the display list, raising them. */
    for (link = Blt_Chain_LastLink(chain); link != NULL; link = prev) {
        prev = Blt_Chain_PrevLink(link);
        Blt_Chain_UnlinkLink(chain, link); 
        Blt_Chain_LinkBefore(graphPtr->elements.displayList, link, NULL); 
    }   
    Blt_Chain_Destroy(chain);
    Tcl_SetObjResult(interp, DisplayListObj(graphPtr));
    graphPtr->flags |= RESET_WORLD;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ShowOp --
 *
 *      Map one of more elements. Queries or resets the element display list.
 *
 * Results:
 *      The return value is a standard TCL result. The interpreter result will
 *      contain the new display list of element names.
 *
 *---------------------------------------------------------------------------
 */
static int
ShowOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Blt_Chain chain;
    Blt_ChainLink link;
    Blt_HashTable selected;
    Graph *graphPtr = clientData;
    Tcl_Obj **elem;
    int i, n;
    
    if (objc == 3) {
        Tcl_SetObjResult(interp, DisplayListObj(graphPtr));
        return TCL_OK;
    }
    /* Map the named elements */
    if (Tcl_ListObjGetElements(interp, objv[3], &n, &elem) != TCL_OK) {
        return TCL_ERROR;
    }
    /* Collect the named elements into a list. */
    chain = Blt_Chain_Create();
    Blt_InitHashTable(&selected, BLT_ONE_WORD_KEYS);
    for (i = 0; i < n; i++) {
        Element *elemPtr;
        ElementIterator iter;
        
        if (GetElementIterator(interp, graphPtr, elem[i], &iter) != TCL_OK){
            goto error;
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            int isNew;
            
            Blt_CreateHashEntry(&selected, (char *)elemPtr, &isNew);
            if (isNew) {
                Blt_Chain_Append(chain, elemPtr);
            }
        }
    }
    Blt_DeleteHashTable(&selected);
    /* Start by unmapping the currently displayed elements (remove them
     * from the display list).  */
    for (link = Blt_Chain_FirstLink(graphPtr->elements.displayList); 
         link != NULL; link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;
        
        elemPtr = Blt_Chain_GetValue(link);
        elemPtr->link = NULL;
    }
    Blt_Chain_Destroy(graphPtr->elements.displayList);
    graphPtr->elements.displayList = chain;
    /* Now add the elements to the display list.  */
    for (link = Blt_Chain_FirstLink(chain); link != NULL; 
         link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;
        
        elemPtr = Blt_Chain_GetValue(link);
        elemPtr->link = link;
    }
    graphPtr->flags |= RESET_WORLD;
    Blt_Graph_EventuallyRedraw(graphPtr);
    Tcl_SetObjResult(interp, DisplayListObj(graphPtr));
    return TCL_OK;
 error:
    Blt_DeleteHashTable(&selected);
    Blt_Chain_Destroy(chain);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagAddOp --
 *
 *      pathName element tag add tagName elem1 elem2 elem2 elem4
 *
 *---------------------------------------------------------------------------
 */
static int
TagAddOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *tag;

    tag = Tcl_GetString(objv[4]);
    if (strcmp(tag, "all") == 0) {
        Tcl_AppendResult(interp, "can't add reserved tag \"", tag, "\"", 
                         (char *)NULL);
        return TCL_ERROR;
    }
    if (objc == 5) {
        /* No elements specified.  Just add the tag. */
        Blt_Tags_AddTag(&graphPtr->elements.tags, tag);
    } else {
        int i;

        for (i = 5; i < objc; i++) {
            Element *elemPtr;
            ElementIterator iter;
            
            if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK){
                return TCL_ERROR;
            }
            for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
                 elemPtr = NextTaggedElement(&iter)) {
                Blt_Tags_AddItemToTag(&graphPtr->elements.tags, tag, elemPtr);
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
 *      pathName element tag delete tagName tab1 tab2 tab3
 *
 *---------------------------------------------------------------------------
 */
static int
TagDeleteOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    const char *tag;
    int i;

    tag = Tcl_GetString(objv[4]);
    if (strcmp(tag, "all") == 0) {
        Tcl_AppendResult(interp, "can't delete reserved tag \"", tag, "\"", 
                         (char *)NULL);
        return TCL_ERROR;
    }
    for (i = 4; i < objc; i++) {
        Element *elemPtr;
        ElementIterator iter;
        
        if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK){
            return TCL_ERROR;
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            Blt_Tags_RemoveItemFromTag(&graphPtr->elements.tags, tag, elemPtr);
        }
    }
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * TagExistsOp --
 *
 *      Returns the existence of the one or more tags in the given node.  If
 *      the node has any the tags, true is return in the interpreter.
 *
 *      pathName element tag exists elem tag1 tag2 tag3...
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
TagExistsOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    ElementIterator iter;
    Graph *graphPtr = clientData;
    int i;

    if (GetElementIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (i = 5; i < objc; i++) {
        const char *tag;
        Element *elemPtr;

        tag = Tcl_GetString(objv[i]);
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            if (Blt_Tags_ItemHasTag(&graphPtr->elements.tags, elemPtr, tag)) {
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
 *      Removes the given tags from all tabs.
 *
 *      pathName element tag forget tag1 tag2 tag3...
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
        const char *tag;

        tag = Tcl_GetString(objv[i]);
        Blt_Tags_ForgetTag(&graphPtr->elements.tags, tag);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagGetOp --
 *
 *      Returns tag names for a given node.  If one of more pattern arguments
 *      are provided, then only those matching tags are returned.
 *
 *      .t element tag get elem pat1 pat2...
 *
 *---------------------------------------------------------------------------
 */
static int
TagGetOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    Element *elemPtr; 
    ElementIterator iter;
    Graph *graphPtr = clientData;
    Tcl_Obj *listObjPtr;

    if (GetElementIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
    for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
         elemPtr = NextTaggedElement(&iter)) {
        if (objc == 5) {
            Blt_Tags_AppendTagsToObj(&graphPtr->elements.tags, elemPtr, 
                listObjPtr);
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
                Blt_Tags_AppendTagsToChain(&graphPtr->elements.tags, elemPtr, 
                        chain);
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
 *      Returns the names of all the tags in the graph.  If one of more
 *      element arguments are provided, then only the tags found in those
 *      elements are returned.
 *
 *      pathName element tag names elem elem elem...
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
        Blt_Tags_AppendAllTagsToObj(&graphPtr->elements.tags, listObjPtr);
    } else {
        Blt_HashTable selected;
        int i;

        Blt_InitHashTable(&selected, BLT_STRING_KEYS);
        for (i = 4; i < objc; i++) {
            ElementIterator iter;
            Element *elemPtr;

            if (GetElementIterator(interp, graphPtr, objv[i], &iter) != TCL_OK){
                goto error;
            }
            for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
                 elemPtr = NextTaggedElement(&iter)) {
                Blt_ChainLink link;
                Blt_Chain chain;

                chain = Blt_Chain_Create();
                Blt_Tags_AppendTagsToChain(&graphPtr->elements.tags, elemPtr, 
                        chain);
                for (link = Blt_Chain_FirstLink(chain); link != NULL; 
                     link = Blt_Chain_NextLink(link)) {
                    const char *tag;
                    int isNew;

                    tag = Blt_Chain_GetValue(link);
                    Blt_CreateHashEntry(&selected, tag, &isNew);
                }
                Blt_Chain_Destroy(chain);
            }
        }
        {
            Blt_HashEntry *hPtr;
            Blt_HashSearch hiter;

            for (hPtr = Blt_FirstHashEntry(&selected, &hiter); hPtr != NULL;
                 hPtr = Blt_NextHashEntry(&hiter)) {
                objPtr = Tcl_NewStringObj(Blt_GetHashKey(&selected, hPtr), -1);
                Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
            }
        }
        Blt_DeleteHashTable(&selected);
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
 * TagSearchOp --
 *
 *      Returns the names of element associated with the given tags.  The
 *      name returned will represent the union of tabs for all the given
 *      tags.
 *
 *      pathName element tag search tag1 tag2 tag3...
 *
 *---------------------------------------------------------------------------
 */
static int
TagSearchOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Blt_HashTable selected;
    Graph *graphPtr = clientData;
    int i;
        
    Blt_InitHashTable(&selected, BLT_ONE_WORD_KEYS);
    for (i = 4; i < objc; i++) {
        const char *tag;

        tag = Tcl_GetString(objv[i]);
        if (strcmp(tag, "all") == 0) {
            break;
        } else {
            Blt_Chain chain;

            chain = Blt_Tags_GetItemList(&graphPtr->elements.tags, tag);
            if (chain != NULL) {
                Blt_ChainLink link;

                for (link = Blt_Chain_FirstLink(chain); link != NULL; 
                     link = Blt_Chain_NextLink(link)) {
                    Element *elemPtr;
                    int isNew;
                    
                    elemPtr = Blt_Chain_GetValue(link);
                    Blt_CreateHashEntry(&selected, (char *)elemPtr, &isNew);
                }
            }
            continue;
        }
        Tcl_AppendResult(interp, "can't find a tag \"", tag, "\"",
                         (char *)NULL);
        goto error;
    }
    {
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;
        Tcl_Obj *listObjPtr;

        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **) NULL);
        for (hPtr = Blt_FirstHashEntry(&selected, &iter); hPtr != NULL; 
             hPtr = Blt_NextHashEntry(&iter)) {
            Element *elemPtr;
            Tcl_Obj *objPtr;

            elemPtr = (Element *)Blt_GetHashKey(&selected, hPtr);
            objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
        Tcl_SetObjResult(interp, listObjPtr);
    }
    Blt_DeleteHashTable(&selected);
    return TCL_OK;

 error:
    Blt_DeleteHashTable(&selected);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagSetOp --
 *
 *      Sets one or more tags for a given tab.  Tag names can't start with a
 *      digit (to distinquish them from node ids) and can't be a reserved tag
 *      ("all").
 *
 *      .t element tag set elem tag1 tag2...
 *
 *---------------------------------------------------------------------------
 */
static int
TagSetOp(ClientData clientData, Tcl_Interp *interp, int objc,
         Tcl_Obj *const *objv)
{
    ElementIterator iter;
    Graph *graphPtr = clientData;
    int i;

    if (GetElementIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (i = 5; i < objc; i++) {
        const char *tag;
        Element *elemPtr;

        tag = Tcl_GetString(objv[i]);
        if (strcmp(tag, "all") == 0) {
            Tcl_AppendResult(interp, "can't add reserved tag \"", tag, "\"",
                             (char *)NULL);     
            return TCL_ERROR;
        }
        for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
             elemPtr = NextTaggedElement(&iter)) {
            Blt_Tags_AddItemToTag(&graphPtr->elements.tags, tag, elemPtr);
        }    
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * TagUnsetOp --
 *
 *      Removes one or more tags from a given element. If a tag doesn't exist 
 *      or is a reserved tag ("all"), nothing will be done and no error
 *      message will be returned.
 *
 *      pathName element tag unset elem tag1 tag2...
 *
 *---------------------------------------------------------------------------
 */
static int
TagUnsetOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Element *elemPtr;
    ElementIterator iter;
    Graph *graphPtr = clientData;

    if (GetElementIterator(interp, graphPtr, objv[4], &iter) != TCL_OK) {
        return TCL_ERROR;
    }
    for (elemPtr = FirstTaggedElement(&iter); elemPtr != NULL; 
         elemPtr = NextTaggedElement(&iter)) {
        int i;

        for (i = 5; i < objc; i++) {
            const char *tag;

            tag = Tcl_GetString(objv[i]);
            Blt_Tags_RemoveItemFromTag(&graphPtr->elements.tags, tag, elemPtr);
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
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec tagOps[] =
{
    {"add",      1, TagAddOp,      5, 0, "tag ?elemName ...?",},
    {"delete",   1, TagDeleteOp,   5, 0, "elemName ?tag ...?",},
    {"exists",   1, TagExistsOp,   5, 0, "elemName ?tag ...?",},
    {"forget",   1, TagForgetOp,   4, 0, "?tag ...?",},
    {"get",      1, TagGetOp,      5, 0, "elemName ?pattern ...?",},
    {"names",    1, TagNamesOp,    4, 0, "?elemName ...?",},
    {"search",   3, TagSearchOp,   4, 0, "?tag ...?",},
    {"set",      3, TagSetOp,      5, 0, "elemName ?tag ...?",},
    {"unset",    1, TagUnsetOp,    5, 0, "elemName ?tag ...?",},
};

static int numTagOps = sizeof(tagOps) / sizeof(Blt_OpSpec);

static int
TagOp(ClientData clientData, Tcl_Interp *interp, int objc,
      Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;
    int result;

    proc = Blt_GetOpFromObj(interp, numTagOps, tagOps, BLT_OP_ARG2,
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
 *      Returns the type of the element of an element.
 *
 * Results:
 *      A standard TCL result. Returns the type of the element in
 *      interp->result. If the identifier given doesn't represent an
 *      element, then an error message is left in interp->result.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
TypeOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Element *elemPtr;
    Graph *graphPtr = clientData;
    const char *string;

    if (GetElementFromObj(interp, graphPtr, objv[3], &elemPtr) != TCL_OK) {
        return TCL_ERROR;       /* Can't find named element */
    }
    switch (elemPtr->obj.classId) {
    case CID_ELEM_BAR:          
        string = "bar";         break;
    case CID_ELEM_CONTOUR:      
        string = "contour";     break;
    case CID_ELEM_LINE:         
        string = "line";        break;
    case CID_ELEM_STRIP:        
        string = "strip";       break;
    default:                    
        string = "???";         break;
    }
    Tcl_SetStringObj(Tcl_GetObjResult(interp), string, -1);
    return TCL_OK;
}

/*
 * Global routines:
 */
static Blt_OpSpec elemOps[] = {
    {"activate",   6, ActivateOp,    3, 0, "?elemName? ?index...?"},
    {"active",     6, ActiveOp,      2, 0, "args"},
    {"bind",       1, BindOp,        3, 6, "elemName sequence command"},
    {"cget",       2, CgetOp,        5, 5, "elemName option"},
    {"closest",    2, ClosestOp,     6, 0,
        "x y varName ?option value ...? ?elemName ...?"},
    {"configure",  2, ConfigureOp,   4, 0, "elemName ?elemName...? ?option value ...?"},
    {"create",     2, CreateOp,      4, 0, "elemName ?option value ...?"},
    {"cutline",    2, CutlineOp,     10, 10, "elemName x1 y1 x2 y2 xVecName yVecName"},
    {"deactivate", 3, DeactivateOp,  3, 0, "?elemName ...?"},
    {"delete",     3, DeleteOp,      3, 0, "?elemName ...?"},
    {"exists",     1, ExistsOp,      4, 4, "elemName"},
    {"find",       1, FindOp,        7, 8, "elemName x1 y1 x2 y2"},
    {"get",        1, GetOp,         4, 4, "elemName"},
    {"lower",      1, LowerOp,       3, 0, "?elemName ...?"},
    {"names",      2, NamesOp,       3, 0, "?pattern ...?"},
    {"nearest",    2, NearestOp,     5, 0,
        "x y ?option value ...? ?elemName?..."},
    {"raise",      1, RaiseOp,       3, 0, "?elemName ...?"},
    {"show",       1, ShowOp,        3, 4, "?elemList?"},
    {"tag",        2, TagOp,         2, 0, "args"},
    {"type",       2, TypeOp,        4, 4, "elemName"},
};
static int numElemOps = sizeof(elemOps) / sizeof(Blt_OpSpec);

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_ElementOp --
 *
 *      This procedure is invoked to process the TCL command that
 *      corresponds to a widget managed by this module.  See the user
 *      documentation for details on what it does.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side effects:
 *      See the user documentation.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Graph_ElementOp(Graph *graphPtr, Tcl_Interp *interp, int objc,
              Tcl_Obj *const *objv, ClassId classId)
{
    void *ptr;
    int result;

    ptr = Blt_GetOpFromObj(interp, numElemOps, elemOps, BLT_OP_ARG2, 
        objc, objv, 0);
    if (ptr == NULL) {
        return TCL_ERROR;
    }
    if (ptr == CreateOp) {
        result = CreateOp(graphPtr, interp, objc, objv, classId);
    } else {
        Tcl_ObjCmdProc *proc;
        
        proc = ptr;
        result = (*proc) (graphPtr, interp, objc, objv);
    }
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_Extents --
 *
 *      Generates a bounding box representing the plotting area of the
 *      graph. This data structure is used to clip the points and line
 *      segments of the line element.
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
void
Blt_Graph_Extents(void *ptr, Region2d *r)
{
    Element *elemPtr = (Element *)ptr;
    Graph *graphPtr;
    Axis *x, *y;

    graphPtr = elemPtr->obj.graphPtr;
    if (graphPtr->flags & INVERTED) {
        y = elemPtr->axes.x;
        x = elemPtr->axes.y;
    } else {
        x = elemPtr->axes.x;

        y = elemPtr->axes.y;
    }
    r->left   = (double)x->screenMin;
    r->top    = (double)y->screenMin;
    r->right  = (double)(x->screenMin + x->screenRange);
    r->bottom = (double)(y->screenMin + y->screenRange);
}

Element *
Blt_Graph_NearestElement(Graph *graphPtr, int x, int y)
{
    NearestElement nearest;
    Blt_ChainLink link;

    memset(&nearest, 0, sizeof(NearestElement));
    nearest.along = NEAREST_SEARCH_XY;
    nearest.maxDistance = graphPtr->halo;
    nearest.distance = nearest.maxDistance + 1;
    nearest.x = x;
    nearest.y = y;
    nearest.mode = NEAREST_SEARCH_AUTO;
    
    for (link = Blt_Chain_LastLink(graphPtr->elements.displayList);
         link != NULL; link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if (elemPtr->flags & (HIDDEN|MAP_PENDING)) {
            continue;
        }
        (*elemPtr->procsPtr->nearestProc)(graphPtr, elemPtr, &nearest);
    }
    if (nearest.distance <= nearest.maxDistance) {
        return nearest.item;         /* Found an element within the minimum
                                      * halo distance. */
    }
    return NULL;
}

#ifdef WIN32

/* 
 * DrawCircleSymbols --
 *
 *      Draws the symbols of the trace as circles.  The outlines of circles
 *      are drawn after circles are filled.  This is speed tradeoff: drawn
 *      many circles at once, or drawn one symbol at a time.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what circles
 *      are drawn.
 *
 */
static void
DrawCircleSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                  Symbol *symbolPtr, int size)
{
    HBRUSH brush, oldBrush;
    HPEN pen, oldPen;
    HDC dc;
    TkWinDCState state;
    int r;
    TracePoint *p;
    GC fillGC, outlineGC;
    
    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }
    r = (int)ceil(size * 0.5);
    if (drawable == None) {
        return;                         /* Huh? */
    }
    if ((fillGC == NULL) && (symbolPtr->outlineWidth == 0)) {
        return;
    }
    dc = TkWinGetDrawableDC(graphPtr->display, drawable, &state);
    /* SetROP2(dc, tkpWinRopModes[symbolPtr->fillGC->function]); */
    if (symbolPtr->fillGC != NULL) {
        brush = CreateSolidBrush(fillGC->foreground);
    } else {
        brush = GetStockBrush(NULL_BRUSH);
    }
    if (symbolPtr->outlineWidth > 0) {
        pen = Blt_GCToPen(dc, outlineGC);
    } else {
        pen = GetStockPen(NULL_PEN);
    }
    oldPen = SelectPen(dc, pen);
    oldBrush = SelectBrush(dc, brush);
    for (p = tracePtr->head; p != NULL; p = p->next) {
        int rx, ry;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        rx = ROUND(p->x);
        ry = ROUND(p->y);
        Ellipse(dc, rx - r, ry - r, rx + r + 1, ry + r + 1);
    }
    DeleteBrush(SelectBrush(dc, oldBrush));
    DeletePen(SelectPen(dc, oldPen));
    TkWinReleaseDrawableDC(drawable, dc, &state);
}

#else

/* 
 * DrawCircleSymbols --
 *
 *      Draws the symbols of the trace as circles.  The outlines of circles
 *      are drawn after circles are filled.  This is speed tradeoff: draw
 *      many circles at once, or drawn one symbol at a time.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what circles
 *      are drawn.
 *
 */
static void
DrawCircleSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                  Symbol *symbolPtr, int size)
{
    XArc *arcs;
    TracePoint *p;
    int r, s;
    size_t numMax, numReq, count;
    GC fillGC, outlineGC;
    
    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }

    numReq = tracePtr->numPoints;
    numMax = MAX_DRAWARCS(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    }
    arcs = Blt_Malloc(numMax * sizeof(XArc));
    if (arcs == NULL) {
        return;
    }
    r = (int)ceil(size * 0.5);
    s = r + r;
    count = 0;                          /* Counter for arcs. */
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        arcs[count].x = ROUND(p->x - r);
        arcs[count].y = ROUND(p->y - r);
        arcs[count].width = (unsigned short)s;
        arcs[count].height = (unsigned short)s;
        arcs[count].angle1 = 0;
        arcs[count].angle2 = 23040;
        count++;
        if (count >= numMax) {
            if (symbolPtr->fillGC != NULL) {
                XFillArcs(graphPtr->display, drawable, fillGC, arcs, count);
            }
            if (symbolPtr->outlineWidth > 0) {
                XDrawArcs(graphPtr->display, drawable, outlineGC, arcs, count);
            }
            count = 0;
        }
    }
    if (count > 0) {
        if (symbolPtr->fillGC != NULL) {
            XFillArcs(graphPtr->display, drawable, fillGC, arcs, count);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawArcs(graphPtr->display, drawable, outlineGC, arcs, count);
        }
    }
    Blt_Free(arcs);
}

#endif

/* 
 * DrawSquareSymbols --
 *
 *      Draws the symbols of the trace as squares.  The outlines of squares
 *      are drawn after squares are filled.  This is speed tradeoff: draw
 *      many squares at once, or drawn one symbol at a time.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what squares
 *      are drawn.
 *
 */
static void
DrawSquareSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                  Symbol *symbolPtr, int size)
{
    XRectangle *rectangles;
    TracePoint *p;
    size_t numMax, numReq, count;
    double r, o, a;
    int s;
    GC fillGC, outlineGC;
    
    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }

    numReq = tracePtr->numPoints;
    numMax = MAX_DRAWRECTANGLES(graphPtr->display);
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    } 
    rectangles = Blt_Malloc(numMax * sizeof(XRectangle));
    if (rectangles == NULL) {
        return;
    }

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    s = ROUND(a + o);
    
    count = 0;                          /* Counter for rectangles. */
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        rectangles[count].x = ROUND(p->x - o);
        rectangles[count].y = ROUND(p->y - o);
        rectangles[count].width = s;
        rectangles[count].height = s;
        count++;
        if (count >= numMax) {
            if (fillGC != NULL) {
                XFillRectangles(graphPtr->display, drawable, fillGC,
                                rectangles, count);
            }
            if (symbolPtr->outlineWidth > 0) {
                XDrawRectangles(graphPtr->display, drawable, outlineGC,
                                rectangles, count);
            }
            count = 0;
        }
    }
    if (count > 0) {
        if (symbolPtr->fillGC != NULL) {
            XFillRectangles(graphPtr->display, drawable, fillGC, rectangles,
                            count);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawRectangles(graphPtr->display, drawable, outlineGC, rectangles,
                            count);
        }
    }
    Blt_Free(rectangles);
}

/* 
 * DrawSkinnyCrossPlusSymbols --
 *
 *      Draws the symbols of the trace as single line crosses or pluses.  
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what symbols
 *      are drawn.
 */
static void
DrawSkinnyCrossPlusSymbols(Graph *graphPtr, Drawable drawable,
                           ElementTrace *tracePtr, Symbol *symbolPtr, int size)
{
    TracePoint *p;
    XPoint pattern[4];                  /* Template for polygon symbols */
    XSegment *segments;
    size_t numMax, numReq, count;
    int r;
    GC outlineGC;
    
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        outlineGC = symbolPtr->disabledOutlineGC;
    }

    /* Two line segments for each point in the trace. */
    numReq = tracePtr->numPoints * 2;
    /* Limit the size of the segment array to the maximum request size of
     * the X11 server. */
    numMax = MAX_DRAWSEGMENTS(graphPtr->display);
    numMax &= ~0x1;             /* Max # segments must be even. */
    if ((numMax == 0) || (numMax > numReq)) {
        numMax = numReq;
    }
    segments = Blt_Malloc(numMax * sizeof(XSegment));
    if (segments == NULL) {
        return;
    }
    r = (int)(size * 0.5);
    if (symbolPtr->type == SYMBOL_SCROSS) {
        int o;
        
        o = (int)ROUND((double)r * COS45);
        pattern[3].y = pattern[2].x = pattern[0].x = pattern[0].y = -o;
        pattern[3].x = pattern[2].y = pattern[1].y = pattern[1].x = o;
        pattern[3].y -= 1;
        pattern[3].x += 1;
        pattern[1].x += 1;
        pattern[1].y += 1;
    } else {
        pattern[0].y = pattern[1].y = pattern[2].x = pattern[3].x = 0;
        pattern[0].x = pattern[2].y = -r;
        pattern[1].x = pattern[3].y = r;
    }
    count = 0;                          /* Counter for segments. */
    for (p = tracePtr->head; p != NULL; p = p->next) {
        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        segments[count].x1 = ROUND(pattern[0].x + p->x);
        segments[count].y1 = ROUND(pattern[0].y + p->y);
        segments[count].x2 = ROUND(pattern[1].x + p->x);
        segments[count].y2 = ROUND(pattern[1].y + p->y);
    count++;
        segments[count].x1 = ROUND(pattern[2].x + p->x);
        segments[count].y1 = ROUND(pattern[2].y + p->y);
        segments[count].x2 = ROUND(pattern[3].x + p->x);
        segments[count].y2 = ROUND(pattern[3].y + p->y);
        count++;
        if (count >= numMax) {
            XDrawSegments(graphPtr->display, drawable, outlineGC, segments,
                          count);
            count = 0;
        }
    }
    if (count > 0) {
        XDrawSegments(graphPtr->display, drawable, outlineGC, segments, count);
    }
    Blt_Free(segments);
}

static void
TrianglePattern(double r, Point2d *pattern)
{
    double o, a;

    a = r * COS30;
    o = r * SIN30;
    r = ROUND(r);
    a = ROUND(a);
    o = ROUND(o);
        
    /*
     *
     *                      The triangle symbol is a closed polygon
     *           0,3         of 3 points. The diagram to the left
     *                      represents the positions of the points
     *           x,y        which are computed below. The extra
     *                      (fourth) point connects the first and
     *      2           1   last points.
     *
     */
    pattern[3].x = pattern[0].x = 0;
    pattern[3].y = pattern[0].y = -r;
    pattern[1].x = a;
    pattern[2].y = pattern[1].y = o;
    pattern[2].x = -a;
}

static void
ArrowPattern(double r, Point2d *pattern)
{
    double o, a;

    a = r * COS30;
    o = r * SIN30;
    r = ROUND(r);
    a = ROUND(a);
    o = ROUND(o);
        
    /*
     *
     *                      The triangle symbol is a closed polygon
     *           0,3         of 3 points. The diagram to the left
     *                      represents the positions of the points
     *           x,y        which are computed below. The extra
     *                      (fourth) point connects the first and
     *      2           1   last points.
     *
     */
    
    pattern[3].x = pattern[0].x = 0;
    pattern[3].y = pattern[0].y = r;
    pattern[1].x = a;
    pattern[2].y = pattern[1].y = -o;
    pattern[2].x = -a;
}

static void
DiamondPattern(double r, Point2d *pattern)
{
    /*
     *
     *                      The diamond symbol is a closed polygon
     *            1         of 4 points. The diagram to the left
     *                      represents the positions of the points
     *       0,4 x,y  2     which are computed below. The extra
     *                      (fifth) point connects the first and
     *            3         last points.
     *
     */
    pattern[1].y = pattern[0].x = -r;
    pattern[2].y = pattern[3].x = pattern[0].y = pattern[1].x = 0;
    pattern[3].y = pattern[2].x = r;
}
    
static void
PlusPattern(double r, Point2d *pattern)
{
    double s, o;
    double cosTheta, theta;

    s = r * 0.2;
    cosTheta = s / r;
    theta = acos(cosTheta);
    o = r * sin(theta);
    
    r = ROUND(r);
    s = ROUND(s);
    o = ROUND(o);
    
    /*
     *
     *          2   3       The plus/cross symbol is a closed polygon
     *                      of 12 points. The diagram to the left
     *    0,12  1   4    5  represents the positions of the points
     *           x,y        which are computed below. The extra
     *     11  10   7    6  (thirteenth) point connects the first and
     *                      last points.
     *          9   8
     */
    pattern[0].x = pattern[11].x = pattern[12].x = -o;
    pattern[2].x = pattern[1].x = pattern[10].x = pattern[9].x = -s;
    pattern[3].x = pattern[4].x = pattern[7].x = pattern[8].x = s;
    pattern[5].x = pattern[6].x = o;
    pattern[2].y = pattern[3].y = -o;
    pattern[0].y = pattern[1].y = pattern[4].y = pattern[5].y =
        pattern[12].y = -s;
    pattern[11].y = pattern[10].y = pattern[7].y = pattern[6].y = s;
    pattern[9].y = pattern[8].y = o;

}

static void
DrawCrossPlusSymbols(Graph *graphPtr, Drawable drawable,
                     ElementTrace *tracePtr, Symbol *symbolPtr, int size)
{
    TracePoint *p;
    XPoint polygon[13];
    Point2d pattern[13];
    GC fillGC, outlineGC;
    double r;
    
    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }
    r = size * 0.5;
    PlusPattern(r, pattern);
    if (symbolPtr->type == SYMBOL_CROSS) {
        int i;

        /* For the cross symbol, rotate the points by 45 degrees. */
        for (i = 0; i < 12; i++) {
            double dx, dy;
            
            dx = (double)pattern[i].x * M_SQRT1_2;
            dy = (double)pattern[i].y * M_SQRT1_2;
            pattern[i].x = ROUND(dx - dy);
            pattern[i].y = ROUND(dx + dy);
        }
        pattern[12] = pattern[0];
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        int rx, ry;
        int i;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        rx = ROUND(p->x);
        ry = ROUND(p->y);
        for (i = 0; i < 13; i++) {
            polygon[i].x = pattern[i].x + rx;
            polygon[i].y = pattern[i].y + ry;
        }
        if (symbolPtr->fillGC != NULL) {
            XFillPolygon(graphPtr->display, drawable, fillGC, polygon, 13,
                         Complex, CoordModeOrigin);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawLines(graphPtr->display, drawable, outlineGC, polygon, 13,
                       CoordModeOrigin);
        }
    }
}

static void
HexagonPattern(double r, Point2d *pattern)
{
    double o, a;

    /* 
     *                a    b
     *
     *             g           c    
     *
     *                e    d 
     */

    o = SIN30 * r; 
   a = COS30 * r;
    pattern[0].x = -o;  pattern[0].y = -a;
    pattern[1].x =  o;  pattern[1].y = -a;
    pattern[2].x =  r;  pattern[2].y =  0;
    pattern[3].x =  o;  pattern[3].y =  a;
    pattern[4].x = -o;  pattern[4].y =  a;
    pattern[5].x = -r;  pattern[5].y =  0;
    pattern[6] = pattern[0];
}

static void
DrawHexagonSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                   Symbol *symbolPtr, int size)
{
    Point2d pattern[7];
    TracePoint *p;
    GC fillGC, outlineGC;
    double r;

    r = size * 0.5;
    HexagonPattern(r, pattern);

    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        XPoint polygon[7];
        int i;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        for (i = 0; i < 7; i++) {
            polygon[i].x = ROUND(pattern[i].x + p->x);
            polygon[i].y = ROUND(pattern[i].y + p->y);
        }
        if (symbolPtr->fillGC != NULL) {
            XFillPolygon(graphPtr->display, drawable, fillGC, polygon, 6,
                         Complex, CoordModeOrigin);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawLines(graphPtr->display, drawable, outlineGC, polygon, 7,
                       CoordModeOrigin);
        }
    }
}

static void
StarPattern(double r, Point2d *pattern)
{
    double la ,ld, lb, lc, nf, an, ae, ag, as, se;

    /* 
     *                  b
     *
     *                     
     *       j      k   l   c       d
     * 
     *                  a   m  
     *             i    s     e
     *
     *                  g
     *
     *          h       n       f   
     */
    la = COS72 * r;
    ld = SIN72 * r;
    lb = r - la;
    lc = TAN18 * lb;  
    nf = SIN36 * r;
    an = COS36 * r;
    ae = ag = 2*lc;
    as = COS72 * ae;
    se = SIN72 * ae;

    pattern[0].x = -ld; pattern[0].y = -la;
    pattern[1].x = -lc; pattern[1].y = -la;
    pattern[2].x = 0;   pattern[2].y = -r;
    pattern[3].x = lc;  pattern[3].y = -la;
    pattern[4].x = ld;  pattern[4].y = -la;
    pattern[5].x = se;  pattern[5].y = as;
    pattern[6].x = nf;  pattern[6].y = an;
    pattern[7].x = 0;   pattern[7].y = ag;
    pattern[8].x = -nf; pattern[8].y = an;
    pattern[9].x = -se; pattern[9].y = as;
    pattern[10].x = -ld; pattern[10].y = -la;
}

static void
DrawStarSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                Symbol *symbolPtr, int size)
{
    Point2d pattern[11];
    TracePoint *p;
    GC fillGC, outlineGC;
    double r;

    r = size * 0.5;
    StarPattern(r, pattern);

    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }
    for (p = tracePtr->head; p != NULL; p = p->next) {
        XPoint polygon[11];
        int i;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        for (i = 0; i < 11; i++) {
            polygon[i].x = ROUND(pattern[i].x + p->x);
            polygon[i].y = ROUND(pattern[i].y + p->y);
        }
        if (symbolPtr->fillGC != NULL) {
            XFillPolygon(graphPtr->display, drawable, fillGC, polygon, 10,
                         Complex, CoordModeOrigin);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawLines(graphPtr->display, drawable, outlineGC, polygon, 11,
                       CoordModeOrigin);
        }
    }
}

static void
DrawArrowTriangleSymbols(Graph *graphPtr, Drawable drawable,
                         ElementTrace *tracePtr, Symbol *symbolPtr, int size)
{
    Point2d pattern[4];
    TracePoint *p;
    GC fillGC, outlineGC;
    double r;

    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }

    /*
     *
     *                      The triangle symbol is a closed polygon
     *           0,3        of 3 points. The diagram to the left
     *                      represents the positions of the points
     *           x,y        which are computed below. The extra
     *                      (fourth) point connects the first and
     *      2           1   last points.
     *
     */
    r = size * 0.5;
    if (symbolPtr->type == SYMBOL_ARROW) {
        ArrowPattern(r, pattern);
    } else {
        TrianglePattern(r, pattern);
    }
    pattern[3] = pattern[0];
    for (p = tracePtr->head; p != NULL; p = p->next) {
        XPoint polygon[4];
        int i;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        for (i = 0; i < 4; i++) {
            polygon[i].x = ROUND(pattern[i].x + p->x);
            polygon[i].y = ROUND(pattern[i].y + p->y);
        }
        if (symbolPtr->fillGC != NULL) {
            XFillPolygon(graphPtr->display, drawable, fillGC, polygon, 4,
                         Complex, CoordModeOrigin);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawLines(graphPtr->display, drawable, outlineGC, polygon, 4,
                       CoordModeOrigin);
        }
    }
}


static void
DrawDiamondSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                   Symbol *symbolPtr, int size)
{
    TracePoint *p;
    Point2d pattern[5];
    GC fillGC, outlineGC;
    double r;
    
    fillGC = symbolPtr->fillGC;
    outlineGC = symbolPtr->outlineGC;
    if (tracePtr->elemPtr->state == STATE_DISABLED) {
        fillGC = symbolPtr->disabledFillGC;
        outlineGC = symbolPtr->disabledOutlineGC;
    }
    r = size * 0.5;
    DiamondPattern(r, pattern);
    pattern[4] = pattern[0];
    for (p = tracePtr->head; p != NULL; p = p->next) {
        XPoint polygon[5];
        int i;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        for (i = 0; i < 5; i++) {
            polygon[i].x = ROUND(pattern[i].x + p->x);
            polygon[i].y = ROUND(pattern[i].y + p->y);
        }
        if (symbolPtr->fillGC != NULL) {
            XFillPolygon(graphPtr->display, drawable, fillGC, polygon, 5,
                         Complex, CoordModeOrigin);
        }
        if (symbolPtr->outlineWidth > 0) {
            XDrawLines(graphPtr->display, drawable, outlineGC, polygon, 5,
                       CoordModeOrigin);
        }
    } 
}

static void
ChangeColors(Pict *srcPtr, XColor *bgColor, XColor *fgColor) 
{
    Blt_Pixel fg, bg;
    int y;
    Blt_Pixel *srcRowPtr;
    
    fg.u32 = Blt_XColorToPixel(fgColor);
    bg.u32 = Blt_XColorToPixel(bgColor);

    if (srcPtr->flags & BLT_PIC_PREMULT_COLORS) {
        Blt_UnmultiplyColors(srcPtr);
    }
    srcRowPtr = srcPtr->bits;
    for (y = 0; y < srcPtr->height; y++) {
        Blt_Pixel *sp, *send;
        
        for (sp = srcRowPtr, send = sp + srcPtr->width; sp < send; sp++) {
            if (sp->Alpha == 0x0) {
                continue;
            }
            if (sp->Red == 0x00) {
                sp->u32 = fg.u32;
            } else {
                sp->u32 = bg.u32;
            }
        }
        srcRowPtr += srcPtr->pixelsPerRow;
    }
}
    
static void
DrawImageSymbols(Graph *graphPtr, Drawable drawable, ElementTrace *tracePtr, 
                 Symbol *symbolPtr, int size)
{
    int w, h;
    int dx, dy;
    TracePoint *p;
    Pict *srcPtr, *iconPtr;
    Blt_Painter painter;
    double xScale, yScale, scale, s;
    /* Set line and foreground attributes */

    srcPtr = Blt_GetPictureFromTkImage(graphPtr->interp, symbolPtr->tkImage);
    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    if (srcPtr->flags & BLT_PIC_BITMAP) {
        Pict *destPtr;

        if (srcPtr->flags & BLT_PIC_DISPOSABLE) {
            destPtr = srcPtr;
        } else {
            destPtr = Blt_ClonePicture(srcPtr);
            destPtr->flags |= BLT_PIC_DISPOSABLE;
        }
        if (tracePtr->elemPtr->state == STATE_DISABLED) {
           ChangeColors(destPtr, tracePtr->penPtr->disabledColor,
                        tracePtr->penPtr->disabledColor);
        } else {
            ChangeColors(destPtr, symbolPtr->fillColor,
                         symbolPtr->outlineColor);
        }
        srcPtr = destPtr;
    } 
    s = (double)size;
    xScale = s / srcPtr->width;
    yScale = s / srcPtr->height;
    scale = MIN(xScale, yScale);
    w = (int)ROUND(srcPtr->width * scale);
    h = (int)ROUND(srcPtr->height * scale);
    w |= 1;
    h |= 1;
    iconPtr = Blt_CreatePicture(w, h);
    Blt_ResamplePicture(iconPtr, srcPtr, bltBoxFilter, bltBoxFilter);
    if (Blt_Picture_IsDisposable(srcPtr)) {
        Blt_FreePicture(srcPtr);
    }
    srcPtr = iconPtr;
    dx = srcPtr->width / 2;
    dy = srcPtr->height / 2;
    for (p = tracePtr->head; p != NULL; p = p->next) {
        int x, y;

        if (!DRAWN(tracePtr, p->flags)) {
            continue;
        }
        if (!PLAYING(tracePtr, p->index)) {
            continue;
        }
        x = ROUND(p->x) - dx;
        y = ROUND(p->y) - dy;
        Blt_PaintPicture(painter, drawable, srcPtr, 0, 0, srcPtr->width,
                         srcPtr->height, x, y);
    }
    Blt_FreePicture(iconPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DrawSymbols --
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
void
Blt_Graph_DrawSymbols(Graph *graphPtr, Drawable drawable,
                      ElementTrace *tracePtr, Symbol *symbolPtr, double size)
{
    switch (symbolPtr->type) {
    case SYMBOL_NONE:
        break;
        
    case SYMBOL_SQUARE:
        DrawSquareSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    case SYMBOL_CIRCLE:
        DrawCircleSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;

    case SYMBOL_STAR:
        DrawStarSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    case SYMBOL_SPLUS:
    case SYMBOL_SCROSS:
        DrawSkinnyCrossPlusSymbols(graphPtr, drawable, tracePtr, symbolPtr,
                                   size);
        break;
        
    case SYMBOL_PLUS:
    case SYMBOL_CROSS:
        DrawCrossPlusSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    case SYMBOL_DIAMOND:
        DrawDiamondSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    case SYMBOL_HEXAGON:
        DrawHexagonSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    case SYMBOL_TRIANGLE:
    case SYMBOL_ARROW:
        DrawArrowTriangleSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    case SYMBOL_IMAGE:
        DrawImageSymbols(graphPtr, drawable, tracePtr, symbolPtr, size);
        break;
        
    }
}

#ifdef WIN32
/* 
 *---------------------------------------------------------------------------
 *
 * DrawCircleSymbol --
 *
 *      Draws a circle symbol centered at x, y.  The outlines of circles
 *      are drawn after circles are filled.  This is speed tradeoff: draw
 *      many circles at once, or drawn one symbol at a time.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what circles
 *      are drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawCircleSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                 int x, int y, int size)
{
    HBRUSH brush, oldBrush;
    HPEN pen, oldPen;
    HDC dc;
    TkWinDCState state;
    int r;

    r = (int)ceil(size * 0.5);
    if (drawable == None) {
        return;                         /* Huh? */
    }
    if ((symbolPtr->fillGC == NULL) && 
        (symbolPtr->outlineWidth == 0)) {
        return;
    }
    dc = TkWinGetDrawableDC(graphPtr->display, drawable, &state);
    /* SetROP2(dc, tkpWinRopModes[symbolPtr->fillGC->function]); */
    if (symbolPtr->fillGC != NULL) {
        brush = CreateSolidBrush(symbolPtr->fillGC->foreground);
    } else {
        brush = GetStockBrush(NULL_BRUSH);
    }
    if (symbolPtr->outlineWidth > 0) {
        pen = Blt_GCToPen(dc, symbolPtr->outlineGC);
    } else {
        pen = GetStockPen(NULL_PEN);
    }
    oldPen = SelectPen(dc, pen);
    oldBrush = SelectBrush(dc, brush);
    Ellipse(dc, x - r, y - r, x + r + 1, y + r + 1);
    DeleteBrush(SelectBrush(dc, oldBrush));
    DeletePen(SelectPen(dc, oldPen));
    TkWinReleaseDrawableDC(drawable, dc, &state);
}

#else

/* 
 *---------------------------------------------------------------------------
 *
 * DrawCircleSymbol --
 *
 *      Draws a circle symbol centered at x, y.  The outlines of circles
 *      are drawn after circles are filled.  This is speed tradeoff: draw
 *      many circles at once, or drawn one symbol at a time.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what circles
 *      are drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawCircleSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                 int x, int y, int size)
{
    int r, s;

    r = (int)ceil(size * 0.5);
    s = r + r;
    if (symbolPtr->fillGC != NULL) {
        XFillArc(graphPtr->display, drawable, symbolPtr->fillGC, 
                  x - r, y - r,  s,  s, 0, 23040);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawArc(graphPtr->display, drawable, symbolPtr->outlineGC, 
                  x - r, y - r,  s,  s, 0, 23040);
    }
}

#endif  /* WIN32 */

/* 
 *---------------------------------------------------------------------------
 *
 * DrawSquareSymbol --
 *
 *      Draws a square plus symbol centered at x, y.  The outlines of
 *      squares are drawn after squares are filled.  This is speed
 *      tradeoff: draw many squares at once, or drawn one symbol at a time.
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what squares
 *      are drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawSquareSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                 int x, int y, int size)
{
    int r, s, a;

    r = size * 0.5;
    a = r * COS45;
    s = a + a;
    s = ROUND(s);
    a = ROUND(a);
    if (symbolPtr->fillGC != NULL) {
        XFillRectangle(graphPtr->display, drawable, symbolPtr->fillGC, 
                        x - a, y - a,  s, s);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawRectangle(graphPtr->display, drawable, symbolPtr->outlineGC, 
                        x - a, y - a,  s, s);
    }
}

/* 
 *---------------------------------------------------------------------------
 *
 * DrawSkinnyCrossPlusSymbol --
 *
 *      Draws a single line cross or plus symbol centered at x, y. 
 *
 *      Symbols are only drawn at the knots of the trace (i.e. original
 *      points, not generated).  The "play" function can limit what symbols
 *      are drawn.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawSkinnyCrossPlusSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr,
                          int x, int y, int size)
{
    int r;

    r = (int)ceil((size+1) * 0.5);
    if (symbolPtr->type == SYMBOL_SCROSS) {
        int s;
        
        s = ROUND((double)r * COS45);
        XDrawLine(graphPtr->display, drawable, symbolPtr->outlineGC,
                  x - s, y - s, x + s + 1, y + s + 1);
        XDrawLine(graphPtr->display, drawable, symbolPtr->outlineGC,
                  x - s, y + s, x + s + 1, y - s - 1);
    } else {
        XDrawLine(graphPtr->display, drawable, symbolPtr->outlineGC,
                  x, y - r, x, y + r);
        XDrawLine(graphPtr->display, drawable, symbolPtr->outlineGC,
                  x - r, y, x + r, y);
    }
}

/* 
 *---------------------------------------------------------------------------
 *
 * DrawCrossPlusSymbol --
 *
 *      Draws a cross or plus symbol centered at x, y. 
 *
 *---------------------------------------------------------------------------
 */
static void
DrawCrossPlusSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                    int x, int y, int size)
{
    Point2d pattern[13];
    XPoint polygon[13];
    double r;

    r = size * 0.5;
    PlusPattern(r, pattern);
    if (symbolPtr->type == SYMBOL_CROSS) {
        int i;

        /* For the cross symbol, rotate the points by 45 degrees. */
        for (i = 0; i < 12; i++) {
            double dx, dy;
            
            dx = pattern[i].x * M_SQRT1_2;
            dy = pattern[i].y * M_SQRT1_2;
            polygon[i].x = ROUND(dx - dy) + x;
            polygon[i].y = ROUND(dx + dy) + y;
        }
    } else {
        int i;

        for (i = 0; i < 12; i++) {
            polygon[i].x = ROUND(pattern[i].x + x);
            polygon[i].y = ROUND(pattern[i].y + y);
        }
    }        
    polygon[12] = polygon[0];
    if (symbolPtr->fillGC != NULL) {
        XFillPolygon(graphPtr->display, drawable, symbolPtr->fillGC, 
             polygon, 13, Complex, CoordModeOrigin);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawLines(graphPtr->display, drawable, symbolPtr->outlineGC, 
           polygon, 13, CoordModeOrigin);
    }
}

static void
DrawStarSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
               int x, int y, int size)
{
    XPoint polygon[11];
    int i;
    Point2d pattern[11];
    double r;

    r = size * 0.5;
    StarPattern(r, pattern);
    for (i = 0; i < 11; i++) {
        polygon[i].x = ROUND(pattern[i].x + x);
        polygon[i].y = ROUND(pattern[i].y + y);
    }
    if (symbolPtr->fillGC != NULL) {
        XFillPolygon(graphPtr->display, drawable, symbolPtr->fillGC, polygon,
                     10, Complex, CoordModeOrigin);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawLines(graphPtr->display, drawable, symbolPtr->outlineGC, polygon,
                   11, CoordModeOrigin);
    }
}

static void
DrawHexagonSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                   int x, int y, int size)
{
    XPoint polygon[7];
    int i;
    Point2d pattern[7];
    double r;

    r = size * 0.5;
    HexagonPattern(r, pattern);
    for (i = 0; i < 7; i++) {
        polygon[i].x = ROUND(pattern[i].x + x);
        polygon[i].y = ROUND(pattern[i].y + y);
    }
    if (symbolPtr->fillGC != NULL) {
        XFillPolygon(graphPtr->display, drawable, symbolPtr->fillGC, polygon,
                     6, Complex, CoordModeOrigin);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawLines(graphPtr->display, drawable, symbolPtr->outlineGC, polygon,
                   7, CoordModeOrigin);
    }
}

/* 
 *---------------------------------------------------------------------------
 *
 * DrawArrowTriangleSymbol --
 *
 *      Draws the a triangle or arrow symbol centered at x, y.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawArrowTriangleSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                        int x, int y, int size)
{
    Point2d pattern[4];
    XPoint polygon[4];
    int i;
    double r;

    r = size * 0.5;
    if (symbolPtr->type == SYMBOL_ARROW) {
        ArrowPattern(r, pattern);
    } else {
        TrianglePattern(r, pattern);
    }
    pattern[3] = pattern[0];
    for (i = 0; i < 4; i++) {
        polygon[i].x = ROUND(pattern[i].x + x);
        polygon[i].y = ROUND(pattern[i].y + y);
    }
    if (symbolPtr->fillGC != NULL) {
        XFillPolygon(graphPtr->display, drawable, symbolPtr->fillGC, 
                     polygon, 4, Complex, CoordModeOrigin);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawLines(graphPtr->display, drawable, symbolPtr->outlineGC, 
                   polygon, 4, CoordModeOrigin);
    }
}

/* 
 *---------------------------------------------------------------------------
 *
 * DrawDiamondSymbol --
 *
 *      Draws a diamond symbol centered at x, y.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawDiamondSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                  int x, int y, int size)
{
    XPoint polygon[5];
    Point2d pattern[5];
    int i;
    double r;

    r = size * 0.5;
    DiamondPattern(r, pattern);
    pattern[4] = pattern[0];
    for (i = 0; i < 5; i++) {
        polygon[i].x = ROUND(pattern[i].x + x);
        polygon[i].y = ROUND(pattern[i].y + y);
    }
    if (symbolPtr->fillGC != NULL) {
        XFillPolygon(graphPtr->display, drawable, symbolPtr->fillGC, 
                     polygon, 5, Complex, CoordModeOrigin);
    }
    if (symbolPtr->outlineWidth > 0) {
        XDrawLines(graphPtr->display, drawable, symbolPtr->outlineGC, 
                   polygon, 5, CoordModeOrigin);
    }
}

/* 
 *---------------------------------------------------------------------------
 *
 * DrawImageSymbol --
 *
 *      Draws the image symbol centered at x, y.
 *
 *---------------------------------------------------------------------------
 */
static void
DrawImageSymbol(Graph *graphPtr, Drawable drawable, Symbol *symbolPtr, 
                int x, int y, int size)
{
    int w, h;
    Pict *srcPtr, *iconPtr;
    Blt_Painter painter;
    double xScale, yScale, scale, s;
    
    srcPtr = Blt_GetPictureFromTkImage(graphPtr->interp, symbolPtr->tkImage);
    if (srcPtr->flags & BLT_PIC_BITMAP) {
        Pict *destPtr;

        if (srcPtr->flags & BLT_PIC_DISPOSABLE) {
            destPtr = srcPtr;
        } else {
            destPtr = Blt_ClonePicture(srcPtr);
            destPtr->flags |= BLT_PIC_DISPOSABLE;
        }
        ChangeColors(destPtr, symbolPtr->fillColor, symbolPtr->outlineColor);
        srcPtr = destPtr;
    } 
    s = (double)size;
    xScale = s / srcPtr->width;
    yScale = s / srcPtr->height;
    scale = MIN(xScale, yScale);
    w = (int)ROUND(srcPtr->width * scale);
    h = (int)ROUND(srcPtr->height * scale);
    w |= 1;
    h |= 1;
    iconPtr = Blt_CreatePicture(w, h);
    Blt_ResamplePicture(iconPtr, srcPtr, bltBoxFilter, bltBoxFilter);
    if (Blt_Picture_IsDisposable(srcPtr)) {
        Blt_FreePicture(srcPtr);
    }
    srcPtr = iconPtr;
    x -= srcPtr->width / 2;
    y -= srcPtr->height / 2;
    painter = Blt_GetPainter(graphPtr->tkwin, 1.0);
    Blt_PaintPicture(painter, drawable, srcPtr, 0, 0, srcPtr->width,
                     srcPtr->height, x, y);
    Blt_FreePicture(srcPtr);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DrawSymbol --
 *
 *      Draw the symbol centered at the each given x,y coordinate in the
 *      array of points.
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_DrawSymbol(
    Graph *graphPtr,                    /* Graph widget record */
    Drawable drawable,                  /* Pixmap or window to draw into */
    Symbol *symbolPtr, 
    int x, int y, int size)
{
    switch (symbolPtr->type) {
    case SYMBOL_NONE:
        break;
        
    case SYMBOL_SQUARE:
        DrawSquareSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
        
    case SYMBOL_CIRCLE:
        DrawCircleSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
        
    case SYMBOL_STAR:
        DrawStarSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;

    case SYMBOL_HEXAGON:
        DrawHexagonSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;

    case SYMBOL_SPLUS:
    case SYMBOL_SCROSS:
        DrawSkinnyCrossPlusSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
        
    case SYMBOL_PLUS:
    case SYMBOL_CROSS:
        DrawCrossPlusSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
        
    case SYMBOL_DIAMOND:
        DrawDiamondSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
        
    case SYMBOL_TRIANGLE:
    case SYMBOL_ARROW:
        DrawArrowTriangleSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
        
    case SYMBOL_IMAGE:
        DrawImageSymbol(graphPtr, drawable, symbolPtr, x, y, size);
        break;
    }
}

/* PDF Symbol routines. */

static void
SkinnyCrossSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                       double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    size = a + o;
    
    /* 
     *       0.   .2
     *
     *       3.   .1
     */
    Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n"
                   "  %g %g l\n"
                   "  s\n"
                   "  %g %g m\n"
                   "  %g %g l\n"
                   "  s\n",
                   x - o, y - o,
                   x + o, y + o,
                   x - o, y + o,
                   x + o, y - o); 
}

static void
SkinnyPlusSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                      double size)
{
    double r;

    r = size * 0.5;
    
    /* 
     *          0
     *       2     3
     *          1
     */
    Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
    Blt_Pdf_Format(pdf,
                   "  %g %g m\n"
                   "  %g %g l\n"
                   "  s\n"
                   "  %g %g m\n"
                   "  %g %g l\n"
                   "  s\n",
                   x, y - r,
                   x, y + r,
                   x - r, y,
                   x + r, y);

}

                   
/*
 *    -l,-l        l,-l
 *          2   3		The plus/cross symbol is a
 *				closed polygon of 12 points.
 *      0   1   4    5          The diagram to the left
 *           x,y		represents the positions of
 *     11  10   7    6          the points which are computed
 *				below.
 *          9   8
 *   -l,l           l,l
 */
static void
PlusSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y, double size)
{
    Point2d pattern[13];
    int i;
    double r;

    r = size * 0.5;
    PlusPattern(r, pattern);
    for (i = 0; i < 13; i++) {
        pattern[i].x += x;
        pattern[i].y += y;
    }
    if (symbolPtr->fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
        Blt_Pdf_Polyline(pdf, 13, pattern);
        Blt_Pdf_Format(pdf,
                       "  b\n");
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
        Blt_Pdf_Polyline(pdf, 13, pattern);
        Blt_Pdf_Format(pdf,
                       "  s\n");
    }
}    

static void
CrossSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                 double size)
{
    Blt_Pdf_Format(pdf,
                   "  q\n"
                   "    1 0 0 1 %g %g cm\n"
                   "    0.7071 0.7071 -0.7071 0.7071 0 0 cm\n",
                   x, y);
    PlusSymbolToPdf(pdf, symbolPtr, 0, 0, size);
    Blt_Pdf_Format(pdf,
                   "  Q\n");
}    

static void
SquareSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                  double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    size = a + o;
    
    if (symbolPtr->fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
        Blt_Pdf_Rectangle(pdf, x-a, y-o, a+a, o+o);
        Blt_Pdf_Format(pdf,
                       "  f\n");
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
        Blt_Pdf_Rectangle(pdf, x-a, y-o, a+a, o+o);
        Blt_Pdf_Format(pdf,
                       "  s\n");
    }
}
   
static void
DiamondSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                   double size)
{
    Blt_Pdf_Format(pdf,
                   "  q\n"
                   "    1 0 0 1 %g %g cm\n"
                   "    0.7071 0.7071 -0.7071 0.7071 0 0 cm\n",
                   x, y);
    SquareSymbolToPdf(pdf, symbolPtr, 0, 0, size);
    Blt_Pdf_Format(pdf,
                   "  Q\n");
}
   
static void
ArrowTriangleSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                    double size)
{
    Point2d pattern[4];
    int i;
    double r;

    r = size * 0.5;
    if (symbolPtr->type == SYMBOL_ARROW) {
        ArrowPattern(r, pattern);
    } else {
        TrianglePattern(r, pattern);
    }
    pattern[3] = pattern[0];
        
    for (i = 0; i < 4; i++) {
        pattern[i].x += x;
        pattern[i].y += y;
    }
    if (symbolPtr->fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
        Blt_Pdf_Polyline(pdf, 4, pattern);
        Blt_Pdf_Format(pdf,
                       "  f\n");
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
        Blt_Pdf_Polyline(pdf, 4, pattern);
        Blt_Pdf_Format(pdf,
                       "  s\n");
    }
}

static void
CircleSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double cx, double cy,
                  double s)
{
    double r;

    r = s * 0.5;
    if (symbolPtr->fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
        Blt_Pdf_FillCircle(pdf,  cx, cy, r);
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
        Blt_Pdf_DrawCircle(pdf,  cx, cy, r);
    }
}

static void
ImageSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                 double size)
{
    int id;
    int xdpi, ydpi;
    Graph *graphPtr;
    double w, h, r;
    int flags;
    
    graphPtr = Blt_Pdf_GetClientData(pdf);
    Blt_ScreenDPI(graphPtr->tkwin, &xdpi, &ydpi);
    /* FIXME: Assuming square image. */
    r = size * 0.5;
    w = h = size;
    id = Blt_Pdf_GetImageId(pdf, symbolPtr->tkImage);
    Blt_Pdf_Format(pdf,
                   "  q\n"
                   "    %g 0 0 %g %g %g cm\n",
                   w, -h, x - r, y + r);

    flags = Blt_Pdf_GetImageFlags(pdf, symbolPtr->tkImage);
    if (flags & XOBJECT_BITMAP) {
        if ((flags & XOBJECT_MASKED) && (symbolPtr->fillColor != NULL)) {
            Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
            Blt_Pdf_Format(pdf, 
                           "/Imm%d Do\n",
                           id);
        }
        if (symbolPtr->outlineColor != NULL) {
            Blt_Pdf_SetFillColor(pdf, symbolPtr->outlineColor);
            Blt_Pdf_Format(pdf, 
                           "/Im%d Do\n",
                           id);
        }
    } else {
        Blt_Pdf_Format(pdf,
                       "    /Im%d Do\n",
                       id);
    }
    Blt_Pdf_Append(pdf,
                   "  Q\n");
}

static void
StarSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y, double size)
{
    Point2d pattern[11];
    double r;
    int i;
    
    r = size * 0.5;
    StarPattern(r, pattern);
    for (i = 0; i < 11; i++) {
        pattern[i].x += x;
        pattern[i].y += y;
    }
    if (symbolPtr->fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
        Blt_Pdf_Polyline(pdf, 10, pattern);
        Blt_Pdf_Append(pdf, "  f\n");
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
        Blt_Pdf_Polyline(pdf, 10, pattern);
        Blt_Pdf_Append(pdf, "  s\n");
    }
}

static void
HexagonSymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                    double size)
{
    Point2d pattern[7];
    double r;
    int i;
    
    r = size * 0.5;
    HexagonPattern(r, pattern);
    for (i = 0; i < 7; i++) {
        pattern[i].x += x;
        pattern[i].y += y;
    }
    if (symbolPtr->fillColor != NULL) {
        Blt_Pdf_SetFillColor(pdf, symbolPtr->fillColor);
        Blt_Pdf_Polyline(pdf, 6, pattern);
        Blt_Pdf_Append(pdf, "  f\n");
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Pdf_SetStrokeColor(pdf, symbolPtr->outlineColor);
        Blt_Pdf_Polyline(pdf, 7, pattern);
        Blt_Pdf_Append(pdf, "  s\n");
    }
}

void
Blt_Graph_SymbolToPdf(Blt_Pdf pdf, Symbol *symbolPtr, double x, double y,
                      double size)
{
    Blt_Pdf_Format(pdf, "%%     Symbol is %s (%g)\n",
                   Blt_Graph_NameOfSymbol(symbolPtr), size);
    switch (symbolPtr->type) {
    case SYMBOL_ARROW:
    case SYMBOL_TRIANGLE:
        ArrowTriangleSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_CIRCLE:
        CircleSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_CROSS:
        CrossSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_DIAMOND:
        DiamondSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_IMAGE:
        ImageSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_PLUS:
        PlusSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_SCROSS:
        SkinnyCrossSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_SPLUS:
        SkinnyPlusSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_SQUARE:
        SquareSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_HEXAGON:
        HexagonSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    case SYMBOL_STAR:
        StarSymbolToPdf(pdf, symbolPtr, x, y, size);
        break;
    default:
        break;
    }
}

/* Postscript Symbol routines. */

static void
SkinnyCrossSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    size = a + o;
    
    /* 
     *       0.   .2
     *
     *       3.   .1
     */
    Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
    Blt_Ps_Format(ps,
                   "%g %g moveto\n"
                   "%g %g lineto\n"
                   "stroke\n"
                   "%g %g moveto\n"
                   "%g %g lineto\n"
                   "stroke\n",
                   -o, -o,
                   o,  o,
                   -o, o,
                   o, -o); 
}

static void
SkinnyPlusSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    double r;

    r = size * 0.5;
    
    /* 
     *          0
     *       2     3
     *          1
     */
    Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
    Blt_Ps_Format(ps,
                   "0 %g moveto\n"
                   "0 %g lineto\n"
                   "stroke\n"
                   "%g 0 moveto\n"
                   "%g 0 lineto\n"
                   "stroke\n",
                   -r, r, -r, r);

}

                   
/*
 *    -l,-l        l,-l
 *          2   3		The plus/cross symbol is a
 *				closed polygon of 12 points.
 *      0   1   4    5          The diagram to the left
 *           x,y		represents the positions of
 *     11  10   7    6          the points which are computed
 *				below.
 *          9   8
 *   -l,l           l,l
 */
static void
PlusSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Point2d pattern[13];
    double r;

    r = size * 0.5;
    PlusPattern(r, pattern);
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_Polyline(ps, 13, pattern);
        Blt_Ps_Format(ps,
                       "fill\n");
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_Polyline(ps, 13, pattern);
        Blt_Ps_Format(ps,
                      "stroke\n");
    }
}    

static void
CrossSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  45 rotate\n");
    PlusSymbolToPostScript(ps, symbolPtr, size);
    Blt_Ps_Format(ps,
                  "grestore\n");
}    

static void
SquareSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    size = a + o;
    
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_Rectangle(ps, -a, -o, a+a, o+o);
        Blt_Ps_Format(ps,
                       "fill\n");
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_Rectangle(ps, -a, -o, a+a, o+o);
        Blt_Ps_Format(ps,
                       "stroke\n");
    }
}
   
static void
DiamondSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Blt_Ps_Format(ps,
                  "gsave\n"
                  "  45 rotate\n");
    SquareSymbolToPostScript(ps, symbolPtr, size);
    Blt_Ps_Format(ps,
                  "grestore\n");
}
   
static void
TriangleSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS30;
    o = r * SIN30;
    
    /* 
     *          0
     *          |
     *      2   |   1
     *      --------- b
     *          h
     */     
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_Format(ps,
                       "newpath\n"
                       "  0 %g moveto\n"       /* top */
                       "  %g %g lineto\n"       /* right */
                       "  %g %g lineto\n"       /* left */
                       "closepath\n"
                       "fill\n",
                       -r,              /* 0 */
                       a, o,            /* 1 */
                       -a, o);          /* 2 */
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_Format(ps,
                       "newpath\n"       /* top */
                       "  0 %g moveto\n"       /* top */
                       "  %g %g lineto\n"       /* right */
                       "  %g %g lineto\n"       /* left */
                       "closepath\n"
                       "stroke\n",
                       -r,              /* 0 */
                       a, o,            /* 1 */
                       -a, o);          /* 2 */
    }
}


static void
ArrowSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS30;
    o = r * SIN30;

    /* 
     *          h
     *      --------- b
     *      2   |   1
     *          |
     *          0
     */     
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_Format(ps,
                      "newpath\n"      /* bottom */
                      "  %g %g moveto\n"      /* bottom */
                      "  %g %g lineto\n"      /* left */
                      "  %g %g lineto\n"      /* right */
                      "closepath\n"
                      "fill\n",
                      0.0, r,           /* 0 */
                      a, -o,          /* 1 */
                      -a, -o);        /* 2 */
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_Format(ps,
                       "newpath\n"      /* bottom */
                       "  %g %g moveto\n"      /* bottom */
                       "  %g %g lineto\n"      /* left */
                       "  %g %g lineto\n"      /* right */
                       "closepath\n"
                       "stroke\n",
                       0.0, r,           /* 0 */
                       a, -o,          /* 1 */
                       -a, -o);        /* 2 */
    }
}

static void
CircleSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double s)
{
    double r;

    r = s * 0.5;
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_DrawCircle(ps, 0.0, 0.0, r);
        Blt_Ps_Append(ps,
                      "fill\n");
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_DrawCircle(ps, 0.0, 0.0, r);
        Blt_Ps_Append(ps,
                      "stroke\n");
    }
}

static void
ImageSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Graph *graphPtr;
    Pict *srcPtr;
    double w, h;
    
    graphPtr = Blt_Ps_GetClientData(ps);
    Blt_Ps_Append(ps, "gsave\n");
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_Append(ps, "/Bg {\n    ");
        Blt_Ps_XSetBackground(ps, symbolPtr->fillColor);
        Blt_Ps_Append(ps, "} def\n");
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Ps_Append(ps, "/Fg {\n    ");
        Blt_Ps_XSetBackground(ps, symbolPtr->outlineColor);
        Blt_Ps_Append(ps, "} def\n");
    }
    srcPtr = Blt_GetPictureFromTkImage(graphPtr->interp, symbolPtr->tkImage);

    w = h = size;
    Blt_Ps_Format(ps,
                  "  %g %g translate\n"
                  "  %g %g scale\n",
                  -w * 0.5,
                  h * 0.5,
                  w, -h);
    Blt_Ps_DrawPicture(ps, srcPtr);

    if (Blt_Picture_IsDisposable(srcPtr)) {
        Blt_FreePicture(srcPtr);
    }
    Blt_Ps_Append(ps, "grestore\n");
}

static void
StarSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Point2d pattern[11];
    double r;
    
    r = size * 0.5;
    StarPattern(r, pattern);
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_Polyline(ps, 10, pattern);
        Blt_Ps_Append(ps,
                      "closepath\n"
                      "fill\n");
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_Polyline(ps, 10, pattern);
        Blt_Ps_Append(ps,
                      "closepath\n"
                      "stroke\n");
    }
}

static void
HexagonSymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Point2d pattern[7];
    double r;
    
    r = size * 0.5;
    HexagonPattern(r, pattern);
    if (symbolPtr->fillColor != NULL) {
        Blt_Ps_SetFillColor(ps, symbolPtr->fillColor);
        Blt_Ps_Polyline(ps, 6, pattern);
        Blt_Ps_Append(ps, "  fill\n");
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Ps_SetStrokeColor(ps, symbolPtr->outlineColor);
        Blt_Ps_Polyline(ps, 7, pattern);
        Blt_Ps_Append(ps,
                      "closepath\n"
                      "stroke\n");
    }
}

void
Blt_Graph_SymbolToPostScript(Blt_Ps ps, Symbol *symbolPtr, double size)
{
    Blt_Ps_Format(ps, "%% Symbol is %s (%g)\n",
                   Blt_Graph_NameOfSymbol(symbolPtr), size);
    switch (symbolPtr->type) {
    case SYMBOL_ARROW:
        ArrowSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_CIRCLE:
        CircleSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_CROSS:
        CrossSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_DIAMOND:
        DiamondSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_IMAGE:
        ImageSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_PLUS:
        PlusSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_SCROSS:
        SkinnyCrossSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_SPLUS:
        SkinnyPlusSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_SQUARE:
        SquareSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_TRIANGLE:
        TriangleSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_HEXAGON:
        HexagonSymbolToPostScript(ps, symbolPtr, size);
        break;
    case SYMBOL_STAR:
        StarSymbolToPostScript(ps, symbolPtr, size);
        break;
    default:
        break;
    }
}

/* SVG Symbol routines. */

static void
SkinnyCrossSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    size = a + o;
    
    /* 
     *       0.   .2
     *
     *       3.   .1
     */
    Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    Blt_Svg_Format(svg,
                   "<path d=\"M %g %g L %g %g M %g %g L %g %g\"\n"
                   "%s\n"
                   "/>\n",
                   -o, -o, o,  o,
                   -o,  o, o, -o,
                   Blt_Svg_GetAttributes(svg)); 
    Blt_Svg_ResetAttributes(svg);
}

static void
SkinnyPlusSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    double r;

    r = size * 0.5;
    
    /* 
     *          0
     *       2     3
     *          1
     */
    Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    Blt_Svg_XSetLineWidth(svg, symbolPtr->outlineWidth);
    Blt_Svg_Format(svg,
                   "<path d=\"M 0 %g L 0 %g M %g L %g 0\""
                   "%s\n"
                   "/>\n",
                   -r, r, -r, r,
                   Blt_Svg_GetAttributes(svg)); 
    Blt_Svg_ResetAttributes(svg);
}

                   
/*
 *    -l,-l        l,-l
 *          2   3		The plus/cross symbol is a
 *				closed polygon of 12 points.
 *      0   1   4    5          The diagram to the left
 *           x,y		represents the positions of
 *     11  10   7    6          the points which are computed
 *				below.
 *          9   8
 *   -l,l           l,l
 */
static void
PlusSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Point2d pattern[13];
    double r;

    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    r = size * 0.5;
    PlusPattern(r, pattern);
    Blt_Svg_Polygon(svg, 13, pattern);
}    

static void
CrossSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Blt_Svg_Format(svg,
                   "<g transform=\"rotate(45)\" %s>\n",
                   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
    PlusSymbolToSvg(svg, symbolPtr, size);
    Blt_Svg_Format(svg,
                  "</g>\n");
}    

static void
SquareSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS45;
    o = r * SIN45;
    size = a + o;
    
    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    Blt_Svg_Rectangle(svg, -a, -o, a+a, o+o);
}
   
static void
DiamondSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Blt_Svg_Format(svg,
                   "<g transform=\"rotate(45)\" %s>\n",
                   Blt_Svg_GetAttributes(svg));
    Blt_Svg_ResetAttributes(svg);
    SquareSymbolToSvg(svg, symbolPtr, size);
    Blt_Svg_Format(svg,
                  "</g>\n");
}
   
static void
TriangleSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS30;
    o = r * SIN30;
    
    /* 
     *          0
     *          |
     *      2   |   1
     *      --------- b
     *          h
     */     
    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    Blt_Svg_Format(svg,
                   "<path d=\"M 0 %g L %g %g L %g %g Z\"\n"
                   "%s\n"
                   "/>\n",
                   -r,              /* 0 */
                   a, o,            /* 1 */
                   -a, o,           /* 2 */
                   Blt_Svg_GetAttributes(svg)); 
    Blt_Svg_ResetAttributes(svg);
    
}


static void
ArrowSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    double r, o, a;

    r = size * 0.5;
    a = r * COS30;
    o = r * SIN30;

    /* 
     *          h
     *      --------- b
     *      2   |   1
     *          |
     *          0
     */     
    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    Blt_Svg_Format(svg,
                   "<path d=\"M %g %g L %g %g L %g %g Z\"\n"
                   "%s\n"
                   "/>\n",
                   0.0, r,              /* 0 */
                   a, -o,               /* 1 */
                   -a, -o,              /* 2 */
                   Blt_Svg_GetAttributes(svg)); 
    Blt_Svg_ResetAttributes(svg);
}

static void
CircleSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double s)
{
    double r;

    r = s * 0.5;
    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineColor != NULL) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    Blt_Svg_Circle(svg, 0.0, 0.0, r);
}

static void
ImageSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Graph *graphPtr;
    Pict *srcPtr;
    double w, h;
    double xs, ys, s;
    
    graphPtr = Blt_Svg_GetClientData(svg);
    srcPtr = Blt_GetPictureFromTkImage(graphPtr->interp, symbolPtr->tkImage);
    if (srcPtr->flags & BLT_PIC_BITMAP) {
        Blt_Picture colorized;
        
        colorized = Blt_ClonePicture(srcPtr);
        Blt_ChangeBitmapColors(colorized, symbolPtr->fillColor,
                                symbolPtr->outlineColor);
        if (Blt_Picture_IsDisposable(srcPtr)) {
            Blt_FreePicture(srcPtr);
        }
        srcPtr = colorized;
    }

    xs = size / (double)srcPtr->width;
    ys = size / (double)srcPtr->height;
    s = MIN(xs,ys);
    w = srcPtr->width * s;
    h = srcPtr->height * s;
    Blt_Svg_Format(svg,
                   "<g transform=\"translate(%g,%g) scale(%g,%g)\"\n"
                   "%s\n"
                   ">\n",
                   w * -0.5, h * -0.5,
                   s, s,
                   Blt_Svg_GetAttributes(svg));
    Blt_Svg_DrawPicture(svg, srcPtr);
    Blt_Svg_Append(svg, "</g>\n");
    if (Blt_Picture_IsDisposable(srcPtr)) {
        Blt_FreePicture(srcPtr);
    }
}

static void
StarSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Point2d pattern[11];
    double r;
    
    r = size * 0.5;
    StarPattern(r, pattern);
    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    Blt_Svg_Polygon(svg, 10, pattern);
}

static void
HexagonSymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Point2d pattern[7];
    double r;
    
    r = size * 0.5;
    HexagonPattern(r, pattern);
    if (symbolPtr->fillColor != NULL) {
        Blt_Svg_SetFillColor(svg, symbolPtr->fillColor);
    }
    if (symbolPtr->outlineWidth > 0) {
        Blt_Svg_SetStrokeColor(svg, symbolPtr->outlineColor);
    }
    Blt_Svg_Polygon(svg, 6, pattern);
}

void
Blt_Graph_SymbolToSvg(Blt_Svg svg, Symbol *symbolPtr, double size)
{
    Blt_Svg_Format(svg, "<!-- Symbol is %s (%g) -->\n",
                   Blt_Graph_NameOfSymbol(symbolPtr), size);
    switch (symbolPtr->type) {
    case SYMBOL_ARROW:
        ArrowSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_CIRCLE:
        CircleSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_CROSS:
        CrossSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_DIAMOND:
        DiamondSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_IMAGE:
        ImageSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_PLUS:
        PlusSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_SCROSS:
        SkinnyCrossSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_SPLUS:
        SkinnyPlusSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_SQUARE:
        SquareSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_TRIANGLE:
        TriangleSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_HEXAGON:
        HexagonSymbolToSvg(svg, symbolPtr, size);
        break;
    case SYMBOL_STAR:
        StarSymbolToSvg(svg, symbolPtr, size);
        break;
    default:
        break;
    }
}
