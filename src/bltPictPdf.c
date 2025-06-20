/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltPictPdf2.c --
 *
 * This module implements Portable Document Format (PDF) file conversion
 * routines for the picture image type in the BLT toolkit.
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
 * This module imports/exports BLT pictures to/from a PDF file.
 * Import:
 *      Requires ghostscript to do the heavy lifting of converting
 *      the input PDF into 1 or more PBM images. This routine then
 *      converts the PBM images and stores them into a single BLT
 *      picture.
 * Export: 
 *      Currently exports only 1 picture image into PDF file.  The
 *      output PDF file is not linearized or encrypted.
 */

/* TODO:
 *      o fix margin padding, default should be 0.  (translate)
 *      o handle -maxpect flag. (Scale)
 *      x fix date.
 *      x only write one image on one page.
 *      x test greyscale images.
 *      x add softmask for alpha channel.
 */
#include "bltInt.h"
#include <unistd.h>

#ifdef HAVE_STDLIB_H
  #include <stdlib.h>
#endif /* HAVE_STDLIB_H */

#ifdef HAVE_TIME_H
  #include <time.h>
#endif /* HAVE_TIME_H */

#ifdef HAVE_SYS_TIME_H
  #include <sys/time.h>
#endif

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#ifdef HAVE_UNISTD_H
  #include <unistd.h>
#endif /*HAVE_UNISTD_H*/

#ifdef HAVE_UNISTD_H
  #include <stdlib.h>
#endif /*HAVE_UNISTD_H*/

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <bltSwitch.h>
#include <bltChain.h>
#include "bltPictFmts.h"
#include "bltPdf.h"
#include "bltWait.h"

extern Tcl_AppInitProc Blt_PicturePdfInit;
extern Tcl_AppInitProc Blt_PicturePdfInit;

#define UCHAR(c)        ((unsigned char) (c))
#define ISASCII(c)      (UCHAR(c)<=0177)
#define MIN(a,b)        (((a)<(b))?(a):(b))

#define div257(t)       (((t)+((t)>>8))>>8)
#define GetBit(x)        srcRowPtr[(x>>3)] &  (0x80 >> (x&7))

#define MAXCOLORS       256
#define BUFFER_SIZE (1<<16)

enum PbmVersions {
    PBM_UNKNOWN,
    PBM_PLAIN,                          /* Monochrome: 1-bit per pixel */
    PGM_PLAIN,                          /* 8-bits per pixel */
    PPM_PLAIN,                          /* 24-bits per pixel */
    PBM_RAW,                            /* 1-bit per pixel */
    PGM_RAW,                            /* 8/16-bits per pixel */
    PPM_RAW                             /* 24/48 bits per pixel */
};
    
enum PdfObjects {
    OBJ_NULL,                           /* 0 */
    OBJ_CATALOG,                        /* 1 */
    OBJ_INFO,                           /* 2 */
    OBJ_PAGES,                          /* 3 */
    OBJ_PAGE,                           /* 4 */
    OBJ_RESOURCES,                      /* 5 */
    OBJ_CONTENT,                        /* 6 */
    OBJ_CONTENT_LENGTH,                 /* 7 */
    OBJ_IMAGE,                          /* 8 */
    OBJ_IMAGE_LENGTH,                   /* 9 */
    OBJ_SOFTMASK,                       /* 10 */
    OBJ_SOFTMASK_LENGTH,                /* 11 */
};

#define MAX_NUM_OBJS    OBJ_SOFTMASK_LENGTH
#ifdef notdef
static const char *pbmFormat[] = {
    "???", 
    "pbmplain",
    "pgmplain",
    "ppmplain",
    "pbmraw",
    "pgmraw",
    "ppmraw",
};
#endif

typedef struct {
    Tcl_Obj *dataObjPtr;
    Tcl_Obj *fileObjPtr;
    int flags;                          /* Flag. */
    Blt_Pixel fg, bg;
    Page psPage;
    int index;
} PdfExportSwitches;

typedef struct {
    Tcl_Obj *dataObjPtr;
    Tcl_Obj *fileObjPtr;
    int dpi;                            /* Dots per inch. */
    const char *paperSize;              /* Papersize. */
    int crop;
} PdfImportSwitches;

#define PDF_CROP                (1<<0)
#define EXPORT_ALPHA            (1<<1)

typedef struct {
    unsigned int width, height;         /* Dimensions of the image. */
    unsigned int bitsPerPixel;          /* # bits per pixel. */
    unsigned char *data;                /* Start of raw data */
    unsigned int bytesPerRow;
    Blt_DBuffer dbuffer;
} Pbm;


static Blt_SwitchParseProc ColorSwitchProc;
static Blt_SwitchCustom colorSwitch = {
    ColorSwitchProc, NULL, NULL, (ClientData)0
};

static Blt_SwitchParseProc PicaSwitchProc;
static Blt_SwitchCustom picaSwitch = {
    PicaSwitchProc, NULL, NULL, (ClientData)0
};

static Blt_SwitchParseProc PadSwitchProc;
static Blt_SwitchCustom padSwitch = {
    PadSwitchProc, NULL, NULL, (ClientData)0
};

static Blt_SwitchSpec exportSwitches[] = 
{
    {BLT_SWITCH_BITS_NOARG, "-alpha", "", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.flags),   0, PS_EXPORT_ALPHA},
    {BLT_SWITCH_CUSTOM,  "-background",         "color", (char *)NULL,
        Blt_Offset(PdfExportSwitches, bg),         0, 0, &colorSwitch},
    {BLT_SWITCH_LISTOBJ, "-comments", "{key value...}", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.cmtsObjPtr),
        BLT_SWITCH_NULL_OK},
    {BLT_SWITCH_OBJ,     "-data",       "varName", (char *)NULL,
        Blt_Offset(PdfExportSwitches, dataObjPtr),  0},
    {BLT_SWITCH_OBJ,     "-file",       "fileName", (char *)NULL,
        Blt_Offset(PdfExportSwitches, fileObjPtr),  0},
    {BLT_SWITCH_CUSTOM,  "-foreground",         "color", (char *)NULL,
        Blt_Offset(PdfExportSwitches, fg),         0, 0, &colorSwitch},
    {BLT_SWITCH_CUSTOM, "-height", "pica", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.reqPsHeight), 0, 0, &picaSwitch},
    {BLT_SWITCH_INT_NNEG, "-index", "int", (char *)NULL,
        Blt_Offset(PdfExportSwitches, index), 0},
    {BLT_SWITCH_BITS_NOARG, "-landscape",  "", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.flags), 0, PS_LANDSCAPE},
    {BLT_SWITCH_BITS_NOARG, "-maxpect", "maxpect", "Maxpect",
        Blt_Offset(PdfExportSwitches, psPage.flags), 0, PS_MAXPECT},
    {BLT_SWITCH_CUSTOM, "-width", "pica", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.reqPsWidth), 0, 0, &picaSwitch},
    {BLT_SWITCH_CUSTOM,  "-padx",       "pad", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.padX),  0, 0, &padSwitch},
    {BLT_SWITCH_CUSTOM,  "-pady",       "pad", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.padY),  0, 0, &padSwitch},
    {BLT_SWITCH_CUSTOM,  "-paperheight","pica", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.reqPsPaperHeight), 0, 0,
        &picaSwitch},
    {BLT_SWITCH_CUSTOM,  "-paperwidth", "pica", (char *)NULL,
        Blt_Offset(PdfExportSwitches, psPage.reqPsPaperWidth), 0, 0,
        &picaSwitch},
    {BLT_SWITCH_END}
};

static Blt_SwitchSpec importSwitches[] =
{
    {BLT_SWITCH_OBJ,     "-data",       "data", (char *)NULL,
        Blt_Offset(PdfImportSwitches, dataObjPtr),  0},
    {BLT_SWITCH_INT,      "-dpi",       "number", (char *)NULL,
        Blt_Offset(PdfImportSwitches, dpi), 0},
    {BLT_SWITCH_OBJ,     "-file",       "fileName", (char *)NULL,
        Blt_Offset(PdfImportSwitches, fileObjPtr),  0},
    {BLT_SWITCH_BITS_NOARG,  "-nocrop",    "", (char *)NULL,
        Blt_Offset(PdfImportSwitches, crop), 0, FALSE},
    {BLT_SWITCH_STRING,  "-papersize",  "string", (char *)NULL,
        Blt_Offset(PdfImportSwitches, paperSize),   0},
    {BLT_SWITCH_END}
};

DLLEXPORT extern Tcl_AppInitProc Blt_PicturePdfInit;
DLLEXPORT extern Tcl_AppInitProc Blt_PicturePdfSafeInit;

#ifdef WIN32

typedef HANDLE Pipe;

typedef struct {
    DWORD pid;
    HANDLE hProcess;
} ProcessId;

#else
typedef int Pipe;
typedef pid_t ProcessId;
#endif

#ifdef WIN32
  #define kill                    KillProcess
  #define waitpid                 WaitProcess
#endif  /* WIN32 */

#define TRUE    1
#define FALSE   0

typedef struct _Blt_Picture Picture;

#ifdef HAVE_CTYPE_H
  #include <ctype.h>
#endif /* HAVE_CTYPE_H */

/*#ifdef WIN32*/
extern char *strptime(const char *buf, const char *fmt, struct tm *tm);
/*#endif*/

/*
 *---------------------------------------------------------------------------
 *
 * ColorSwitchProc --
 *
 *      Convert a Tcl_Obj representing a Blt_Pixel color.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *---------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
ColorSwitchProc(ClientData clientData, Tcl_Interp *interp,
                const char *switchName, Tcl_Obj *objPtr, char *record,
                int offset, int flags)  
{
    Blt_Pixel *pixelPtr = (Blt_Pixel *)(record + offset);
    const char *string;

    string = Tcl_GetString(objPtr);
    if (string[0] == '\0') {
        pixelPtr->u32 = 0x00;
        return TCL_OK;
    }
    if (Blt_GetPixelFromObj(interp, objPtr, pixelPtr) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 * Parse the lines that define the dimensions of the bitmap, plus the first
 * line that defines the bitmap data (it declares the name of a data
 * variable but doesn't include any actual data).  These lines look
 * something like the following:
 *
 *              #define foo_width 16
 *              #define foo_height 16
 *              #define foo_x_hot 3
 *              #define foo_y_hot 3
 *              static char foo_bits[] = {
 *
 * The x_hot and y_hot lines may or may not be present.  It's important to
 * check for "char" in the last line, in order to reject old X10-style
 * bitmaps that used shorts.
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
 *--------------------------------------------------------------------------
 *
 * PicaSwitchProc --
 *
 *      Convert a Tcl_Obj list of 2 or 4 numbers into representing a bounding
 *      box structure.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *--------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
PicaSwitchProc(ClientData clientData, Tcl_Interp *interp,
               const char *switchName, Tcl_Obj *objPtr, char *record,
               int offset, int flags)  
{
    int *picaPtr = (int *)(record + offset);
    
    return Blt_GetPicaFromObj(interp, objPtr, picaPtr);
}

/*
 *--------------------------------------------------------------------------
 *
 * PadSwitchProc --
 *
 *      Convert a Tcl_Obj list of 2 or 4 numbers into representing a
 *      bounding box structure.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 *--------------------------------------------------------------------------
 */
/*ARGSUSED*/
static int
PadSwitchProc(ClientData clientData, Tcl_Interp *interp, const char *switchName,
              Tcl_Obj *objPtr, char *record, int offset, int flags)  
{
    Blt_Pad *padPtr = (Blt_Pad *)(record + offset);
    
    return Blt_GetPicaPadFromObj(interp, objPtr, padPtr);
}


static char *
PbmComment(char *bp) 
{
    char *p;

    p = bp;
    if (*p == '#') {
        /* Find end of comment line. */
        while((*p != '\n') && (*p != '\0')) {
            p++;
        }
    }
    return p;
}

INLINE static int 
PbmGetShort(unsigned char *bp) {
    return (bp[0] << 8) + bp[1];
}

static Picture *
PbmRawData(Pbm *pbmPtr)
{
    Picture *destPtr;

    destPtr = Blt_CreatePicture(pbmPtr->width, pbmPtr->height);
    switch (pbmPtr->bitsPerPixel) {
    case 1: 
        {
            /* Monochrome */
            Blt_Pixel *destRowPtr;
            unsigned int y;
            unsigned char *srcRowPtr;
            
            srcRowPtr = pbmPtr->data;
            destRowPtr = destPtr->bits;
            for (y = 0; y < pbmPtr->height; y++) {
                unsigned int x;
                Blt_Pixel *dp;
                
                dp = destRowPtr;
                for (x = 0; x < pbmPtr->width; x++) {
                    dp->Red = dp->Green = dp->Blue = (GetBit(x)) ? 0xFF : 0;
                    dp->Alpha = ALPHA_OPAQUE;
                    dp++;
                }
                srcRowPtr += pbmPtr->bytesPerRow;
                destRowPtr += destPtr->pixelsPerRow;
            }
            break;
        }
    case 8: 
        {
            /* Greyscale (1 byte)  */
            Blt_Pixel *destRowPtr;
            unsigned int y;
            unsigned char *srcRowPtr;
            
            srcRowPtr = pbmPtr->data;
            destRowPtr = destPtr->bits;
            for (y = 0; y < pbmPtr->height; y++) {
                unsigned char *sp;
                Blt_Pixel *dp, *dend;
                
                sp = srcRowPtr;
                for (dp = destRowPtr, dend = dp + destPtr->width; dp < dend;
                     sp++, dp++) {
                    dp->Red = dp->Green = dp->Blue = *sp;
                    dp->Alpha = ALPHA_OPAQUE;
                }
                srcRowPtr += pbmPtr->bytesPerRow;
                destRowPtr += destPtr->pixelsPerRow;
            }
            break;
        }
    case 16: 
        { 
            /* Greyscale (2 bytes)  */
            Blt_Pixel *destRowPtr;
            unsigned int y;
            unsigned char *srcRowPtr;
            
            srcRowPtr = pbmPtr->data;
            destRowPtr = destPtr->bits;
            for (y = 0; y < pbmPtr->height; y++) {
                unsigned char *sp;
                Blt_Pixel *dp, *dend;
                
                sp = srcRowPtr;
                for (dp = destRowPtr, dend = dp + destPtr->width; dp < dend;
                     sp += 2, dp++) {
                    unsigned int value;
                    
                    value = PbmGetShort(sp);
                    dp->Red = dp->Green = dp->Blue = div257(value);
                    dp->Alpha = ALPHA_OPAQUE;
                }
                srcRowPtr += pbmPtr->bytesPerRow;
                destRowPtr += destPtr->pixelsPerRow;
            }
            break;
        }
    case 24: 
        { 
            /* Color (1 byte per color component) */
            Blt_Pixel *destRowPtr;
            unsigned int y;
            unsigned char *srcRowPtr;
            
            srcRowPtr = pbmPtr->data;
            destRowPtr = destPtr->bits;
            for (y = 0; y < pbmPtr->height; y++) {
                unsigned char *sp;
                Blt_Pixel *dp, *dend;
                
                sp = srcRowPtr;
                for (dp = destRowPtr, dend = dp + destPtr->width; dp < dend;
                     sp += 3, dp++) {
                    dp->Red   = sp[0];
                    dp->Green = sp[1];
                    dp->Blue  = sp[2];
                    dp->Alpha = ALPHA_OPAQUE;
                }
                srcRowPtr += pbmPtr->bytesPerRow;
                destRowPtr += destPtr->pixelsPerRow;
            }
            break;
        }
    case 48: 
        {
            /* Color (2 bytes per color component) */
            Blt_Pixel *destRowPtr;
            unsigned int y;
            unsigned char *srcRowPtr;
            
            srcRowPtr = pbmPtr->data;
            destRowPtr = destPtr->bits;
            for (y = 0; y < pbmPtr->height; y++) {
                unsigned char *sp;
                Blt_Pixel *dp, *dend;
                
                sp = srcRowPtr;
                for (dp = destRowPtr, dend = dp + destPtr->width; dp < dend;
                     sp += 6, dp++) {
                    unsigned int r, g, b;
                    
                    r = PbmGetShort(sp);
                    g = PbmGetShort(sp+2);
                    b = PbmGetShort(sp+4);
                    dp->Red   = div257(r);
                    dp->Green = div257(g);
                    dp->Blue  = div257(b);
                    dp->Alpha = ALPHA_OPAQUE;
                }
                srcRowPtr += pbmPtr->bytesPerRow;
                destRowPtr += destPtr->pixelsPerRow;
            }
            break;
        }
    }
    Blt_DBuffer_SetPointer(pbmPtr->dbuffer, pbmPtr->data + 
                           (pbmPtr->height * pbmPtr->bytesPerRow));
    destPtr->flags &= ~BLT_PIC_UNINITIALIZED;
    return destPtr;
}

static Blt_Picture
PbmToPicture(Tcl_Interp *interp, Blt_DBuffer dbuffer)
{
    char *bp, *p;
    int isRaw;
    int version;
    size_t size, want;
    unsigned char *start;
    Pbm pbm;

    size = Blt_DBuffer_BytesLeft(dbuffer);
    start = Blt_DBuffer_Pointer(dbuffer);
    if (size < 14) {
        Tcl_AppendResult(interp, "can't read PBM bitmap: short file", 
                         (char *)NULL);
        return NULL;
    }
    bp = (char *)start;
    if ((bp[0] != 'P') || (bp[1] < '1') || (bp[1] > '6')) {
        Tcl_AppendResult(interp, "unknown PBM bitmap header", (char *)NULL);
        return NULL;
    }
    version = bp[1] - '0';
    isRaw = (version > 2);
    switch(version) {   
    case PBM_PLAIN:                     /* P2 */
    case PBM_RAW:                       /* P5 */
        pbm.bitsPerPixel = 8;
        break;
    case PGM_PLAIN:                     /* P1 */
    case PGM_RAW:                       /* P4 */
        pbm.bitsPerPixel = 1;
        break;
    case PPM_PLAIN:                     /* P3 */
    case PPM_RAW:                       /* P6 */
        pbm.bitsPerPixel = 24;
        break;
    default:
        Tcl_AppendResult(interp, "unknown PBM version \"", Blt_Itoa(version),
                         "\"", (char *)NULL);
        return NULL;
    }
    if (!isspace(bp[2])) {
        Tcl_AppendResult(interp, "no white space after version in pbm header", 
                         (char *)NULL);
        return NULL;
    }
    p = bp + 3;
    if (*p == '#') {
        p = PbmComment(p);
    }
    pbm.width = strtoul(p, &p, 10);
    if (pbm.width == 0) {
        Tcl_AppendResult(interp, "bad width specification ", bp+3, "", 
                         (char *)NULL);
        return NULL;
    }
    if (!isspace(*p)) {
        Tcl_AppendResult(interp, "no white space after width in pbm header", 
                (char *)NULL);
        return NULL;
    }
    p++;
    if (*p == '#') {
        p = PbmComment(p);
    }
    pbm.height = strtoul(p, &p, 10);
    if (pbm.height == 0) {
        Tcl_AppendResult(interp, "bad height specification", (char *)NULL);
        return NULL;
    }
    if (!isspace(*p)) {
        Tcl_AppendResult(interp, "no white space after height in header", 
                         (char *)NULL);
        return NULL;
    }
    p++;
    if (*p == '#') {
        p = PbmComment(p);
    }
    if (pbm.bitsPerPixel != 1) {
        unsigned int maxval;            /* Maximum intensity allowed. */

        maxval = strtoul(p, &p, 10);
        if (maxval == 0) {
            Tcl_AppendResult(interp, "bad maxval specification", (char *)NULL);
            return NULL;
        }
        if (!isspace(*p)) {
            Tcl_AppendResult(interp, "no white space after maxval pbm header", 
                             (char *)NULL);
            return NULL;
        }
        p++;
        if (*p == '#') {
            p = PbmComment(p);
        }
        if (maxval >= USHRT_MAX) {
            Tcl_AppendResult(interp, "invalid maxval specification", 
                             (char *)NULL);
            return NULL;
        }
        if (maxval > 255) {
            pbm.bitsPerPixel <<= 1;     /* 16-bit greyscale or 48 bit
                                         * color. */
        }
    }
    pbm.data = (unsigned char *)p;
    pbm.dbuffer = dbuffer;
    pbm.bytesPerRow = ((pbm.bitsPerPixel * pbm.width) + 7) / 8;
    want = (pbm.data - start) + pbm.height * pbm.bytesPerRow;
    if ((isRaw) && (want > Blt_DBuffer_BytesLeft(dbuffer))) {
        Tcl_AppendResult(interp, "short pbm file", (char *)NULL);
        return NULL;
    }       
    if (!isRaw) {
        Tcl_AppendResult(interp, "expected raw pbm file", (char *)NULL);
        return NULL;
    }
    return PbmRawData(&pbm);
}

#ifdef WIN32

typedef struct {
    HANDLE hFile;
    Blt_DBuffer dbuffer;
    int lastError;
} PdfWriter;


/*
 *---------------------------------------------------------------------------
 *
 * WriteBufferProc --
 *
 *      This function runs in a separate thread and write the data buffer
 *      as input to the ghostscript process.
 *
 * Results:
 *      None.
 *
 * Side effects:
 *      Writes the buffer (PDF file) to the ghostscript standard input file
 *      descriptor.
 *
 *---------------------------------------------------------------------------
 */
static DWORD WINAPI
WriteBufferProc(void *clientData)
{
    PdfWriter *writerPtr = clientData;
    const unsigned char *bp;
    int bytesLeft;
    HANDLE hFile;
    DWORD count;

    hFile = writerPtr->hFile;
    bp = Blt_DBuffer_Bytes(writerPtr->dbuffer);
    for (bytesLeft = Blt_DBuffer_Length(writerPtr->dbuffer); bytesLeft > 0;
         bytesLeft -= count) {
        if (!WriteFile(hFile, bp, bytesLeft, &count, NULL)) {
            writerPtr->lastError = GetLastError();
            break;
        }
        bp += count;
    }
    Blt_DBuffer_Destroy(writerPtr->dbuffer);
    CloseHandle(hFile);
    if (bytesLeft > 0) {
        ExitThread(1);
    }
    ExitThread(0);
    /* NOTREACHED */
    return 0;
}

static PdfWriter writer;

static HANDLE
WriteToGhostscript(Tcl_Interp *interp, void *filePtr, Blt_DBuffer dbuffer)
{
    HANDLE hThread;
    ClientData clientData;
    DWORD id;
    
    writer.dbuffer = Blt_DBuffer_Create();
    Blt_DBuffer_Init(writer.dbuffer);
    /* Copy the input to a new buffer. */
    Blt_DBuffer_Concat(writer.dbuffer, dbuffer);
    writer.hFile = filePtr;
    writer.lastError = 0;
    clientData = &writer;
    hThread = CreateThread(
        NULL,                           /* Security attributes */
        8000,                           /* Initial stack size. */
        WriteBufferProc,                /* Address of thread routine */
        clientData,                     /* One-word of data passed to
                                         * routine. */
        0,                              /* Creation flags */
        &id);                           /* (out) Will contain Id of new
                                         * thread. */
    return hThread;
}


static int
ReadFromGhostscript(Tcl_Interp *interp, Pipe pipe, Blt_DBuffer dbuffer)
{
    DWORD numBytes;
    HANDLE hFile = pipe;
    int result;

    Blt_DBuffer_Reset(dbuffer);
    numBytes = 0;
    for (;;) {
        DWORD numRead;
        unsigned char *bp;

        bp = Blt_DBuffer_Extend(dbuffer, BUFFER_SIZE);
        if (!ReadFile(hFile, (char *)bp, BUFFER_SIZE, &numRead, NULL)) {
            DWORD err;

            err = GetLastError();
            if ((err != ERROR_BROKEN_PIPE) && (err != ERROR_HANDLE_EOF)) {
                Tcl_AppendResult(interp, "error reading from ghostscript: ",
                                 Blt_LastError(), (char *)NULL);
                result = TCL_ERROR;
                break;
            }
        }
        if (numRead == 0) {
            result = TCL_OK;
            break;                      /* EOF */
        }
        numBytes += numRead;
        Blt_DBuffer_SetLength(dbuffer, numBytes);
    }
    Blt_DBuffer_SetLength(dbuffer, numBytes);
    CloseHandle(hFile);
    return result;
}

#else  /* WIN32 */

static pid_t
WriteToGhostscript(Tcl_Interp *interp, Pipe pipe, Blt_DBuffer dbuffer)
{
    pid_t child;
    int fd = pipe;
    
    child = fork();
    if (child == -1) {
        Tcl_AppendResult(interp, "can't fork process: ", Tcl_PosixError(interp),
                         (char *)NULL);
        return 0;
    } else if (child > 0) {
        close(fd);
        return child;
    } else {
        const unsigned char *bytes;
        size_t numBytes;
        ssize_t numWritten;

        bytes = Blt_DBuffer_Bytes(dbuffer);
        numBytes = Blt_DBuffer_Length(dbuffer);
        numWritten = write(fd, bytes, numBytes);
        close(fd);
        if (numWritten != numBytes) {
            exit(1);
        }
        exit(0);
    }
}

static int
ReadFromGhostscript(Tcl_Interp *interp, Pipe pipe, Blt_DBuffer dbuffer)
{
    int numBytes;
    int fd = pipe;
    
    Blt_DBuffer_Reset(dbuffer);
    numBytes = 0;
    for (;;) {
        char *bp;
        int numRead;

        bp = (char *)Blt_DBuffer_Extend(dbuffer, BUFFER_SIZE);
        numRead = read(fd, bp, BUFFER_SIZE);
        if (numRead == 0) {
            break;              /* EOF */
        } else if (numRead < 0) {
            Tcl_AppendResult(interp, "error reading from ghostscript: ",
                             Tcl_PosixError(interp), (char *)NULL);
            return TCL_ERROR;
        }

        numBytes += numRead;
        Blt_DBuffer_SetLength(dbuffer, numBytes);
    }
    Blt_DBuffer_SetLength(dbuffer, numBytes);
    close(fd);
    return TCL_OK;
}

#endif  /* WIN32 */

static int
PdfToPbm(Tcl_Interp *interp, const char *fileName, Blt_DBuffer dbuffer,
         PdfImportSwitches *switchesPtr)
{
    Pipe inPipe, outPipe;               /* File descriptors for ghostscript
                                         * subprocess. */
    char string1[200];
    char string2[200];
    int numPids;
    Blt_Pid *pids;
    int result;
    const char *args[] = {
        "gs",                           /* Ghostscript command */
        "-dEPSCrop",                    /* (optional) crop page to bbox  */
        "-dSAFER",                      /*  */
        "-q",                           /* Quiet mode.  No GS messages.  */
        "-sDEVICE=ppmraw",              /* Format is PPM raw */
        "-dBATCH",                      /* Batch mode. No "quit" necessary. */
        "-sPAPERSIZE=letter",           /* (optional) Specify paper size. */
        "-r100x100",                    /* (optional) Specify DPI of screen */
        "-dNOPAUSE",                    /*  */
        "-sOutputFile=-",               /* Output file is stdout. */
        "-",
        NULL
    };

    args[1] = (switchesPtr->crop) ? "-dEPSCrop" : "-dSAFER";
    {
        Tk_Window tkwin;
        int xdpi, ydpi;

        tkwin = Tk_MainWindow(interp);
        if (switchesPtr->dpi > 0) {
            xdpi = ydpi = switchesPtr->dpi;
        } else {
            Blt_ScreenDPI(tkwin, &xdpi, &ydpi);
        }
        sprintf(string1, "-r%dx%d", xdpi, ydpi);
        args[7] = string1;
    }
    if (switchesPtr->paperSize != NULL) {
        sprintf(string2, "-sPAPERSIZE=%s", switchesPtr->paperSize);
        args[6] = string2;
    }
    {
        int i;
        Tcl_Obj *objv[11];
        int objc = 11;
        const char **p;

        for (i = 0, p = args; *p != NULL; p++, i++) {
            objv[i] = Tcl_NewStringObj(*p, -1);
            Tcl_IncrRefCount(objv[i]);
        }
        numPids = Blt_CreatePipeline(interp, objc, objv, &pids, &inPipe,
                &outPipe, (int *)NULL, NULL);
        for (i = 0; i < objc; i++) {
            Tcl_DecrRefCount(objv[i]);
        }
    }
    if (numPids < 0) {
        return TCL_ERROR;
    }
    Blt_DetachPids(numPids, pids);
    Blt_Free(pids);
#ifdef WIN32
    {
        HANDLE hThread;
        
        hThread = WriteToGhostscript(interp, inPipe, dbuffer);
        if (hThread == NULL) {
            return TCL_ERROR;
        }
        result = ReadFromGhostscript(interp, outPipe, dbuffer);
        CloseHandle(hThread);
    }
#else
    {
        pid_t child;

        child = WriteToGhostscript(interp, inPipe, dbuffer);
        if (child == 0) {
            return TCL_ERROR;
        }
        result = ReadFromGhostscript(interp, outPipe, dbuffer);
    }
#endif
    Tcl_ReapDetachedProcs();
#ifdef notdef
    Blt_DBuffer_WriteFile(interp, dbuffer, "junk.ppm");
#endif
    if (result != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

static Blt_Chain
PdfToPicture(Tcl_Interp *interp, const char *fileName, Blt_DBuffer dbuffer,
             PdfImportSwitches *switchesPtr)
{
    Blt_Chain chain;

    if (PdfToPbm(interp, fileName, dbuffer, switchesPtr) != TCL_OK) {
        return NULL;
    }
    /* Can be more than one image in buffer. Save each picture in a list. */
    chain = Blt_Chain_Create();
    while (Blt_DBuffer_BytesLeft(dbuffer) > 0) {
        Blt_Picture picture;

        picture = PbmToPicture(interp, dbuffer);
        if (picture == NULL) {
            Blt_Chain_Destroy(chain);
            return NULL;
        }
        Blt_Chain_Append(chain, picture);
    }
    return chain;
}

static const char *
PixelToPdf(Blt_Pixel color)
{
    static char buf[200];

    sprintf(buf, "%g %g %g",
            ((double)(color.Red) / 255.0),
            ((double)(color.Green) / 255.0),
            ((double)(color.Blue) / 255.0));
    return buf;
}

/*
 *---------------------------------------------------------------------------
 *
 * PictureToPdf --
 *
 *      Generates the PDF code representing the picture.  The picture
 *      may be a bitmap, greyscale, color image.
 *
 * Results:
 *      The return value is a standard TCL result.
 *
 * Side Effects:
 *      The PDF code for the picture will be appended to the buffer.
 *
 *---------------------------------------------------------------------------
 */
static int 
PictureToPdf(Tcl_Interp *interp, Picture *srcPtr, Blt_Pdf pdf, 
             PdfExportSwitches *exportPtr)
{
    Page *pagePtr;
    int id, imageId;
    int w, h;
    
    pagePtr = Blt_Pdf_GetPage(pdf);
    Blt_Pdf_ComputePageLayout(pagePtr, Tk_MainWindow(interp),
                               srcPtr->width, srcPtr->height);
    Blt_Pdf_Start(pdf);
    /* Content object.  */
    id = Blt_Pdf_NextObjectId(pdf);
    Blt_Pdf_Format(pdf, 
                   "%d 0 obj\n"
                   "<<\n"
                   "  /Length %d 0 R\n"
                   ">>\n"
                   "stream\n",
                   id, id+1);
    Blt_Pdf_SetStreamStart(pdf);

#ifdef notdef
    Blt_Pdf_Rectangle(pdf, pagePtr->psLeft, pagePtr->psBottom,
                     pagePtr->psRight - pagePtr->psLeft,
                     pagePtr->psTop - pagePtr->psBottom);
#endif
    Blt_Pdf_Format(pdf,
                   "%% Set origin to lower-left of image\n"
                   "1 0 0 1 %d %d cm\n",
                   pagePtr->psLeft, pagePtr->psBottom);

    h = pagePtr->psTop - pagePtr->psBottom; 
    w = pagePtr->psRight - pagePtr->psLeft;

    if (pagePtr->flags & PS_LANDSCAPE) {
        int tmp;

        Blt_Pdf_Format(pdf,
                      "%% Landscape orientation\n"
                      "1 0 0 1 %g %g cm\n"
                      "0 -1 1 0 0 0 cm\n"
                      "1 0 0 1 %g %g cm\n",
                       w * 0.5, h * 0.5,
                      -h * 0.5, -w * 0.5);
        tmp = w, w = h, h = tmp;
    }
    imageId = Blt_Pdf_GetPicture(pdf, srcPtr);
    if (srcPtr->flags & BLT_PIC_BITMASK) {
    Blt_Pdf_Format(pdf, 
                   "%d 0 0 %d 0 0 cm\n",  /* Scale */
                   w,  h);
        Blt_Pdf_Format(pdf, 
                       "%s rg\n"
                       "/Imm%d Do\n",
                       PixelToPdf(exportPtr->bg), imageId);
        Blt_Pdf_Format(pdf, 
                       "%s rg\n"
                       "/Im%d Do\n",
                       PixelToPdf(exportPtr->fg), imageId);
    } else {
        Blt_Pdf_Format(pdf, 
                       "%d 0 0 %d 0 0 cm\n",  /* Scale */
                       w,  h);
        Blt_Pdf_Format(pdf, 
                       "%s rg\n"
                       "/Im%d Do\n",
                       PixelToPdf(exportPtr->fg), imageId);
    }
    Blt_Pdf_SetStreamFinish(pdf);
    Blt_Pdf_Append(pdf, 
                   "endstream\n"
                   "endobj\n\n");
    
    /* Length of content stream. */
    id = Blt_Pdf_NextObjectId(pdf);
    Blt_Pdf_Format(pdf, 
                   "%d 0 obj\n" 
                   "  %ld\n"
                   "endobj\n\n", 
                   id, Blt_Pdf_StreamLength(pdf));
    
    Blt_Pdf_Finish(pdf);
    return TCL_OK;
}

static int 
IsPdf(Blt_DBuffer dbuffer)
{
    unsigned char *bp;

    Blt_DBuffer_Rewind(dbuffer);
    if (Blt_DBuffer_BytesLeft(dbuffer) < 4) {
        return FALSE;
    }
    bp = Blt_DBuffer_Pointer(dbuffer);
    return (strncmp("%PDF", (char *)bp, 4) == 0);
}

static Blt_Chain
ReadPdf(Tcl_Interp *interp, const char *fileName, Blt_DBuffer dbuffer)
{
    Blt_Chain chain;
    PdfImportSwitches switches;

    memset(&switches, 0, sizeof(switches));
    switches.crop = TRUE;
    chain = PdfToPicture(interp, fileName, dbuffer, &switches);
    Blt_FreeSwitches(importSwitches, (char *)&switches, 0);
    return chain;
}

static int
WritePdf(Tcl_Interp *interp, Blt_Picture picture, Blt_DBuffer dbuffer,
         unsigned int flags)
{
    Blt_Pdf pdf;
    PdfExportSwitches switches;
    int result;
    
    /* Default export switch settings. */
    memset(&switches, 0, sizeof(switches));
    switches.bg.u32 = 0xFFFFFFFF;           /* Default bgcolor is white. */
    switches.fg.u32 = 0xFF000000;           /* Default fgcolor is black. */
    switches.psPage.reqPsPaperHeight = 792; /* 11 inches */
    switches.psPage.reqPsPaperWidth = 612;  /* 8.5 inches */
    switches.psPage.padX.side1 = 72;
    switches.psPage.padX.side2 = 72;
    switches.psPage.padY.side1 = 72;
    switches.psPage.padY.side2 = 72;
    switches.psPage.flags = PS_CENTER;
    switches.flags = flags;
    pdf = Blt_Pdf_Create(interp, "Picture Writer", &switches.psPage, dbuffer);
    result = PictureToPdf(interp, picture, pdf, &switches);
    Blt_Pdf_Destroy(pdf);
    return result;
}

static Blt_Chain
ImportPdf(Tcl_Interp *interp, int objc, Tcl_Obj *const *objv, 
          const char **fileNamePtr)
{
    Blt_Chain chain;
    Blt_DBuffer dbuffer;
    PdfImportSwitches switches;
    const char *string;

    memset(&switches, 0, sizeof(switches));
    switches.crop = TRUE;
    if (Blt_ParseSwitches(interp, importSwitches, objc - 3, objv + 3, 
        &switches, BLT_SWITCH_DEFAULTS) < 0) {
        return NULL;
    }
    if ((switches.dataObjPtr != NULL) && (switches.fileObjPtr != NULL)) {
        Tcl_AppendResult(interp, "more than one import source: ",
                "use only one -file or -data flag", (char *)NULL);
        return NULL;
    }
    chain = NULL;
    dbuffer = Blt_DBuffer_Create();
    if (switches.dataObjPtr != NULL) {
        int numBytes;

        string = Tcl_GetStringFromObj(switches.dataObjPtr, &numBytes);
        Blt_DBuffer_AppendData(dbuffer, (unsigned char *)string, numBytes);
        string = "data buffer";
        *fileNamePtr = NULL;
    } else if (switches.fileObjPtr != NULL) {
        string = Tcl_GetString(switches.fileObjPtr);
        if (Blt_DBuffer_ReadFile(interp, dbuffer, string) != TCL_OK) {
            Blt_DBuffer_Destroy(dbuffer);
            return NULL;
        }
        *fileNamePtr = string;
    } else {
        Tcl_AppendResult(interp, "must specify either -file or -data switch",
                (char *)NULL);
        goto error;
    }
    chain = PdfToPicture(interp, string, dbuffer, &switches);
 error:
    Blt_DBuffer_Destroy(dbuffer);
    Blt_FreeSwitches(importSwitches, (char *)&switches, 0);
    return chain;
}

static int
ExportPdf(Tcl_Interp *interp, int index, Blt_Chain chain, int objc,
          Tcl_Obj *const *objv)
{
    PdfExportSwitches switches;
    Blt_Pdf pdf;
    int result;
    Blt_Picture picture;
    Blt_DBuffer dbuffer;
    
    result = TCL_ERROR;
    memset(&switches, 0, sizeof(switches));
    switches.bg.u32 = 0xFFFFFFFF;           /* Default bgcolor is white. */
    switches.fg.u32 = 0xFF000000;           /* Default fgcolor is black. */
    switches.psPage.reqPsPaperHeight = 792; /* 11 inches */
    switches.psPage.reqPsPaperWidth = 612;  /* 8.5 inches */
    switches.psPage.padX.side1 = 72;
    switches.psPage.padX.side2 = 72;
    switches.psPage.padY.side1 = 72;
    switches.psPage.padY.side2 = 72;
    switches.psPage.flags = PS_CENTER;
    if (Blt_ParseSwitches(interp, exportSwitches, objc - 3, objv + 3, 
        &switches, BLT_SWITCH_DEFAULTS) < 0) {
        Blt_FreeSwitches(exportSwitches, (char *)&switches, 0);
        return TCL_ERROR;
    }
    if ((switches.dataObjPtr != NULL) && (switches.fileObjPtr != NULL)) {
        Tcl_AppendResult(interp, "more than one export destination: ",
                "use only one -file or -data switch", (char *)NULL);
        Blt_FreeSwitches(exportSwitches, (char *)&switches, 0);
        return TCL_ERROR;
    }
    picture = Blt_GetNthPicture(chain, switches.index);
    dbuffer = Blt_DBuffer_Create();
    pdf = Blt_Pdf_Create(interp, "Picture Exporter", &switches.psPage, dbuffer);
    if (PictureToPdf(interp, picture, pdf, &switches) != TCL_OK) {
        Tcl_AppendResult(interp, "can't convert \"", 
                Tcl_GetString(objv[2]), "\"", (char *)NULL);
        goto error;
    }
    if (switches.fileObjPtr != NULL) {
        char *fileName;

        fileName = Tcl_GetString(switches.fileObjPtr);
        result = Blt_DBuffer_WriteFile(interp, dbuffer, fileName);
    } else if (switches.dataObjPtr != NULL) {
        Tcl_Obj *objPtr;

        objPtr = Blt_DBuffer_ByteArrayObj(dbuffer);
        result = (objPtr == NULL) ? TCL_ERROR : TCL_OK;
        if (objPtr != NULL) {
            Tcl_SetObjResult(interp, objPtr);
        }
    } else {
        Tcl_Obj *objPtr;

        objPtr = Blt_DBuffer_EncodeBase64ToObj(dbuffer);
        result = (objPtr == NULL) ? TCL_ERROR : TCL_OK;
        if (objPtr != NULL) {
            Tcl_SetObjResult(interp, objPtr);
        }
    }  
 error:
    Blt_FreeSwitches(exportSwitches, (char *)&switches, 0);
    Blt_Pdf_Destroy(pdf);
    Blt_DBuffer_Destroy(dbuffer);
    return result;
}

int 
Blt_PicturePdfInit(Tcl_Interp *interp)
{
#ifdef USE_TCL_STUBS
    if (Tcl_InitStubs(interp, TCL_VERSION_COMPILED, PKG_ANY) == NULL) {
        return TCL_ERROR;
    };
#endif
#ifdef USE_TK_STUBS
    if (Tk_InitStubs(interp, TCL_VERSION_COMPILED, PKG_ANY) == NULL) {
        return TCL_ERROR;
    };
#endif
#ifdef USE_BLT_STUBS
    if (Blt_InitTclPackageStubs(interp, BLT_VERSION, PKG_EXACT) == NULL) {
        return TCL_ERROR;
    };
    if (Blt_InitTkPackageStubs(interp, BLT_VERSION, PKG_EXACT) == NULL) {
        return TCL_ERROR;
    };
#endif    
    if (Tcl_PkgRequire(interp, "blt_tk", BLT_VERSION, PKG_EXACT) == NULL) {
        return TCL_ERROR;
    }
    if (Tcl_PkgProvide(interp, "blt_picture_pdf", BLT_VERSION) != TCL_OK) {
        return TCL_ERROR;
    }
    return Blt_PictureRegisterFormat(interp,
        "pdf",                          /* Name of format. */
        IsPdf,                          /* Discovery routine. */
        ReadPdf,                        /* Read procedure. */
        WritePdf,                       /* Write procedure. */
        ImportPdf,                      /* Import procedure. */
        ExportPdf);                     /* Export procedure. */
}

int 
Blt_PicturePdfSafeInit(Tcl_Interp *interp) 
{
    return Blt_PicturePdfInit(interp);
}
