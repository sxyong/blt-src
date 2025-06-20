/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltPage.h --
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

#ifndef _BLT_PAGE_H
#define _BLT_PAGE_H

/*
 * Page --
 *
 *      Structure contains information specific to the layout of the page
 *      for printing the graph.
 *
 */
typedef struct  {
    /* User configurable fields */
    int reqPsWidth, reqPsHeight;        /* If greater than zero, represents
                                         * the requested dimensions of the
                                         * printed graph */
    int reqPsPaperWidth;
    int reqPsPaperHeight;               /* Requested dimensions for the
                                         * PostScript page. Can constrain
                                         * the size of the graph if the
                                         * graph (plus padding) is larger
                                         * than the size of the page. */
    Blt_Pad padX, padY;                 /* Requested padding on the
                                         * exterior of the graph. This
                                         * forms the bounding box for the
                                         * page. */
    const char *colorVarName;           /* If non-NULL, is the name of a
                                         * TCL array variable containing X
                                         * to output device color
                                         * translations */
    const char *fontVarName;            /* If non-NULL, is the name of a
                                         * TCL array variable containing X
                                         * to output device font
                                         * translations */
    int level;                          /* PostScript Language level 1-3 */
    unsigned int flags;
    Tcl_Obj *cmtsObjPtr;                /* User supplied comments to be
                                         * added. */

    /* Computed fields */
    short int psLeft, psBottom;         /* Bounding box of the plot in the
                                         * page. */
    short int psRight, psTop;
    float scale;                        /* Scale of page. Set if "-maxpect"
                                         * option is set, otherwise 1.0. */

    int psPaperHeight;
    int psPaperWidth;
    Blt_Pixel bg;
} Page;

#define PS_GREYSCALE    (1<<0)
#define PS_LANDSCAPE    (1<<1)
#define PS_CENTER       (1<<3)
#define PS_MAXPECT      (1<<4)
#define PS_DECORATIONS  (1<<5)
#define PS_FOOTER       (1<<6)
#define PS_FMT_NONE     0
#define PS_FMT_MASK     (PS_FMT_WMF|PS_FMT_EPSI|PS_FMT_TIFF)
#define PS_FMT_WMF      (1<<8)
#define PS_FMT_EPSI     (1<<9)
#define PS_FMT_TIFF     (1<<10)
#define PS_EXPORT_ALPHA (1<<11)

#define PICA_MM         2.83464566929
#define PICA_INCH       72.0
#define PICA_CM         28.3464566929
#define PS_DPI          300.0

BLT_EXTERN int Blt_GetPicaFromObj(Tcl_Interp *interp, Tcl_Obj *objPtr, 
        int *picaPtr);

BLT_EXTERN int Blt_GetPicaPadFromObj(Tcl_Interp *interp, Tcl_Obj *objPtr, 
        Blt_Pad *padPtr);

/*
 * Page --
 *
 *      Structure contains information specific to the layout of the page
 *      for printing the graph.
 *
 */
typedef struct  {
    /* User configurable fields */
    int reqWidth, reqHeight;            /* If greater than zero, represents
                                         * the requested dimensions of the
                                         * printed graph. */
    unsigned int flags;
    Tcl_Obj *cmtsObjPtr;                /* User supplied comments to be
                                         * added. */

} SvgPage;


#endif /* BLT_PAGE_H */
