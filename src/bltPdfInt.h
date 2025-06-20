/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltPdfInt.h --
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

#ifndef _BLT_PDF_INT_H
#define _BLT_PDF_INT_H

#include "bltPdf.h"

#define PDF_MAX_OBJECTS         256

#define XOBJECT_IMAGE   (1<<0)          /* 1 */
#define XOBJECT_PICTURE (1<<1)          /* 2 */
#define XOBJECT_BITMAP  (1<<2)          /* 4 */
#define XOBJECT_MASKED  (1<<3)          /* 8 */
#define XOBJECT_SMASK   (1<<4)          /* 16 */

struct _Blt_Pdf {
    ClientData clientData;              /* One word of data passed. */
    Tcl_Interp *interp;                 /* Interpreter to report errors
                                         * to. */
    Blt_DBuffer dbuffer;                /* Dynamic buffer used to hold the
                                         * generated PDF. */ 
    Blt_HashTable fontTable;            /* Table of Type 1 fonts used.
                                         * Keyed by the PostScript font
                                         * name, contains the Font name
                                         * identifier. */
    Blt_Chain fonts;
    Blt_HashTable patternTable;         /* Table of stipple pattern
                                         * bitmaps. Keyed by the pixmap,
                                         * contains a pointer to a
                                         * StipplePattern structure. */
    Blt_Chain patterns;
    Blt_HashTable imageTable;           /* Table of Tk images. Keyed by the
                                         * image pointer, contains image
                                         * name identifier. */
    Blt_Chain images;
    Blt_HashTable extGStateTable;       /* Table of ExtGSStates. Keyed by the
                                         * image pointer, contains gsstate
                                         * name identifier. */
    Blt_Chain extGStates;
    Blt_HashTable colorSpaceTable;      /* Table of colorspace names. 
                                         * Keyed by the color space name, 
                                         * contains image
                                         * name identifier. */
    Blt_Chain colorSpaces;
    Page *pagePtr;                      /* Pointer to page object. */

    int *xref;                          /* Array of offsets for each
                                         * object created. */
    int numObjects;                    /* Number of objects created. */
    int numAllocatedObjects;           /* Number of slots in xref array. */
    int startOffset, finishOffset;
    const char *producer;
    Tk_Window tkwin;
    
#define POSTSCRIPT_BUFSIZ       ((BUFSIZ*2)-1)
    /*
     * Utility space for building strings.  Currently used to create
     * PostScript output for the "postscript" command.
     */
    char scratchArr[POSTSCRIPT_BUFSIZ+1];
};

typedef struct _Blt_Pdf Pdf;

#endif /* BLT_PDF_INT_H */
