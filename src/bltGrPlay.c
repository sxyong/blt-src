/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltGrPlay.c --
 *
 * This module implements subsets for the BLT graph widget.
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

#ifdef HAVE_LIMITS_H
  #include <limits.h>
#endif

#include "bltHash.h"
#include "bltChain.h"
#include "bltOp.h"
#include "bltBind.h"
#include "bltBg.h"
#include "bltGraph.h"
#include "bltGrElem.h"
#include "bltGrAxis.h"
#include "bltGrLegd.h"

#define DEF_SUBSET_FROM         "-1"
#define DEF_SUBSET_TO           "-1"
#define DEF_SUBSET_ENABLED      "0"

static Blt_OptionFreeProc FreeElements;
static Blt_OptionParseProc ObjToElements;
static Blt_OptionPrintProc ElementsToObj;
Blt_CustomOption elementsOption =
{
    ObjToElements, ElementsToObj, FreeElements, (ClientData)0
};

static Blt_ConfigSpec configSpecs[] =
{
    {BLT_CONFIG_BOOLEAN, "-enable", "enable", "enable", 
        DEF_SUBSET_ENABLED, Blt_Offset(DataSubset, enabled), 
        BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_INT, "-from", "from", "From", DEF_SUBSET_FROM, 
        Blt_Offset(DataSubset, from), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_INT, "-to", "to", "To", DEF_SUBSET_TO, 
        Blt_Offset(DataSubset, to), BLT_CONFIG_DONT_SET_DEFAULT},
    {BLT_CONFIG_END, NULL, NULL, NULL, NULL, 0, 0}
};


static void
EnableElements(Blt_Chain chain)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(chain); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;
        
        elemPtr = Blt_Chain_GetValue(link);
        elemPtr->flags |= SUBSET_ENABLED;
    }
}

static void
DisableElements(Blt_Chain chain)
{
    Blt_ChainLink link;
    
    for (link = Blt_Chain_FirstLink(chain); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;
        
        elemPtr = Blt_Chain_GetValue(link);
        elemPtr->flags &= ~SUBSET_ENABLED;
    }
}

/*ARGSUSED*/
static void
FreeElements(ClientData clientData, Display *display, char *widgRec,
             int offset)
{
    Blt_Chain *chainPtr = (Blt_Chain *)(widgRec + offset);

    if (*chainPtr != NULL) {
        DisableElements(*chainPtr);
        Blt_Chain_Destroy(*chainPtr);
        *chainPtr = NULL;
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * ObjToElements --
 *
 *      Converts a TCL list of element names into a chain of Element 
 *      pointers.  This is used to define a subset of elements that
 *      have a subset displayed.
 *
 * Results:
 *      The return value is a standard TCL result.  
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ObjToElements(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
              Tcl_Obj *objPtr, char *widgRec, int offset, int flags)
{
    Blt_Chain *chainPtr = (Blt_Chain *)(widgRec + offset);
    Graph *graphPtr = clientData;
    Tcl_Obj **objv;
    int objc;
    Blt_Chain chain;

    if (Tcl_ListObjGetElements(interp, objPtr, &objc, &objv) != TCL_OK) {
        return TCL_ERROR;
    }
    chain = NULL;
    if (objc > 0) {
        int i;

        chain = Blt_Chain_Create();
        for (i = 0; i < objc; i++) {
            Element *elemPtr;
            
            if (Blt_Graph_GetElement(interp, graphPtr, objPtr, &elemPtr) != TCL_OK) {
                Blt_Chain_Destroy(chain);
                return TCL_ERROR;
            }
            Blt_Chain_Append(chain, elemPtr);
        }
    }
    FreeElements(clientData, graphPtr->display, widgRec, offset);
    *chainPtr = chain;
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * ElementsToObj --
 *
 *      Converts the chain of Element pointers to a TCL list of element
 *      names.
 *
 * Results:
 *      The return value is a string (TCL list).
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static Tcl_Obj *
ElementsToObj(ClientData clientData, Tcl_Interp *interp, Tk_Window tkwin,
              char *widgRec, int offset, int flags)
{
    Blt_Chain *chainPtr = (Blt_Chain *)(widgRec + offset);
    Tcl_Obj *listObjPtr;
    Blt_ChainLink link;

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (link = Blt_Chain_FirstLink(*chainPtr); link != NULL;
         link = Blt_Chain_NextLink(link)) {
        Element *elemPtr;
        Tcl_Obj *objPtr;

        elemPtr = Blt_Chain_GetValue(link);
        objPtr = Tcl_NewStringObj(elemPtr->obj.name, -1);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    }
    return listObjPtr;
}

static int
ConfigureDataSubset(Graph *graphPtr, Tcl_Interp *interp, int objc, 
                  Tcl_Obj *const *objv, int flags)
{
    DataSubset *subsetPtr = &graphPtr->subset;
    
    if (Blt_ConfigureWidgetFromObj(interp, graphPtr->tkwin, configSpecs, 
        objc, objv, (char *)subsetPtr, flags) != TCL_OK) {
        return TCL_ERROR;
    }
    if (subsetPtr->enabled) {
        if (subsetPtr->elements != NULL) {
            DisableElements(graphPtr->elements.displayList);
            EnableElements(subsetPtr->elements);
        } else {
            EnableElements(graphPtr->elements.displayList);
        }
    } else {
        DisableElements(graphPtr->elements.displayList);
    }
    if (subsetPtr->from > subsetPtr->to) {
        subsetPtr->t1 = subsetPtr->to;
        subsetPtr->t2 = subsetPtr->from;
    } else {
        subsetPtr->t1 = subsetPtr->from;
        subsetPtr->t2 = subsetPtr->to;
    }
    if (subsetPtr->t2 < 0) {
        subsetPtr->t2 = UINT_MAX;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_DestroyDataSubset --
 *
 * Results:
 *      None
 *
 *---------------------------------------------------------------------------
 */
void
Blt_Graph_DestroyDataSubset(Graph *graphPtr)
{
    DataSubset *subsetPtr = &graphPtr->subset;

    Blt_FreeOptions(configSpecs, (char *)subsetPtr, graphPtr->display, 0);
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_CreateDataSubset --
 *
 *      Initializes the playback structure used to replay graphs.
 *
 * Results:
 *      Returns TCL_ERROR if the play structure can't be created,
 *      otherwise TCL_OK.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Graph_CreateDataSubset(Graph *graphPtr)
{
    DataSubset *subsetPtr;

    subsetPtr = &graphPtr->subset;
    subsetPtr->from = -1;
    subsetPtr->to = -1;
    subsetPtr->elements = NULL;
    if (ConfigureDataSubset(graphPtr, graphPtr->interp, 0, NULL, 0) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * CgetOp --
 *
 *      Queries configuration attributes of the playback.
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static int
CgetOp(ClientData clientData, Tcl_Interp *interp, int objc,
       Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    DataSubset *subsetPtr = &graphPtr->subset;
    
    return Blt_ConfigureValueFromObj(interp, graphPtr->tkwin, configSpecs,
            (char *)subsetPtr, objv[3], 0);
}

/*
 *---------------------------------------------------------------------------
 *
 * ConfigureOp --
 *
 *      Queries or resets configuration attributes of the playback.
 *
 * Results:
 *      A standard TCL result.
 *
 * Side Effects:
 *      DataSubset options are reset.
 *
 *---------------------------------------------------------------------------
 */
static int
ConfigureOp(ClientData clientData, Tcl_Interp *interp, int objc,
            Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    DataSubset *subsetPtr = &graphPtr->subset;

    if (objc == 3) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)subsetPtr, (Tcl_Obj *)NULL, 0);
    } else if (objc == 4) {
        return Blt_ConfigureInfoFromObj(interp, graphPtr->tkwin, configSpecs,
                (char *)subsetPtr, objv[3], 0);
    }
    if (ConfigureDataSubset(graphPtr, interp, objc - 3, objv + 3, 
        BLT_CONFIG_OBJV_ONLY) != TCL_OK) {
        return TCL_ERROR;
    }
    graphPtr->flags |= REDRAW_WORLD | ELEMENT_CACHE_DIRTY;
    Blt_Graph_EventuallyRedraw(graphPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * MaxPointsOp --
 *
 *      Returns the maximum number of points of the selected elements
 *      (designated by the -elements option).  This is a convenience
 *      function to determine the limit of the data point indices.  
 *
 * Results:
 *      A standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static int
MaxPointsOp(ClientData clientData, Tcl_Interp *interp, int objc,
          Tcl_Obj *const *objv)
{
    Graph *graphPtr = clientData;
    Blt_ChainLink link;
    Blt_Chain chain;
    DataSubset *subsetPtr = &graphPtr->subset;
    int maxNumPts;

    maxNumPts = 0;
    if (subsetPtr->elements != NULL) {
        chain = subsetPtr->elements;
    } else {
        chain = graphPtr->elements.displayList;
    }
    for (link = Blt_Chain_LastLink(chain); link != NULL;
         link = Blt_Chain_PrevLink(link)) {
        Element *elemPtr;

        elemPtr = Blt_Chain_GetValue(link);
        if ((elemPtr->flags & HIDDEN) == 0) {
            int length;

            length = NUMBEROFPOINTS(elemPtr);
            if (length > maxNumPts) {
                maxNumPts = length;
            }
        }
    }
    Tcl_SetIntObj(Tcl_GetObjResult(interp), maxNumPts);
    return TCL_OK;
}

static Blt_OpSpec subsetOps[] =
{
    {"cget",      2, CgetOp,      4, 4, "option",},
    {"configure", 2, ConfigureOp, 3, 0, "?options...?",},
    {"maxpoints", 1, MaxPointsOp, 3, 3, "",},
};
static int numSubsetOps = sizeof(subsetOps) / sizeof(Blt_OpSpec);

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Graph_SubsetOp --
 *
 *      Used to configure the data subset.  
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *      .g subset configure -from 0 -to 10
 *
 *---------------------------------------------------------------------------
 */
int
Blt_Graph_SubsetOp(ClientData clientData, Tcl_Interp *interp, int objc,
               Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numSubsetOps, subsetOps, BLT_OP_ARG2, 
        objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc) (clientData, interp, objc, objv);
}
