/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltAfm.c --
 *
 * This module implements an Adobe Font Metric File (AFM) parser for the
 * purpose of determining font metrics when generating PostScript or PDF.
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
#endif /* HAVE_CTYPE_H */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "bltAlloc.h"
#include "bltMath.h"
#include <bltHash.h>
#include <bltFont.h>
#include "blt.h"
#include "bltFont.h"
#include "bltOp.h"
#include "bltInitCmd.h"
#include "bltAfm.h"
#include "bltPs.h"

#define AFM_MAXSTATES   50
#define AFM_MAXLINE     512
#define FM(x)           Blt_Offset(Afm, x)
#define CM(x)           Blt_Offset(CharMetrics, x)
#define FTOA(x)         Blt_Dtoa(interp, (double)x)

#define AFM_THREAD_KEY "BLT AFM Command Interface"
    
/*
 * AfmCmdInterpData --
 *
 *      Structure containing global data, used on a interpreter by
 *      interpreter basis.
 *
 *      This structure holds the hash table of instances of afm fonts
 *      associated with a particular interpreter.
 */
struct _AfmCmdInterpData {
    Blt_HashTable fontTable;
    Tcl_Interp *interp;
    Tcl_Interp *afmInterp;
    double scale;
};

typedef struct _AfmCmdInterpData AfmCmdInterpData;

typedef struct _Parser Parser;

typedef int (ParseProc) (Parser *parserPtr, char *record, int offset);

typedef struct {
    const char *key;
    unsigned int numArgs;
    ParseProc *proc;
    size_t offset;
} ParserSpec;

typedef struct {
    float llx, lly, urx, ury;
} CharBBox;

typedef struct {
    float x, y;
} Point;

typedef struct {
    short int first, second;
} LigatureKey;

typedef struct {
    const char *successor;
    const char *ligature;
    short int index;
} Ligature;

typedef struct {
    CharBBox bbox;
    int index;
    const char name[32];
    int hasLigature;
    int hasKernPair;
    Point w;
    Point vVector;
    unsigned int flag;
} CharMetrics;

typedef struct {
    float x, y;
    short int first, second;
} KernPairs;

typedef struct {
    short int first, second;
} KernPairsKey;

typedef struct {
    float degree;
    float minPointSize, maxPointSize;
    float minKern, maxKern;
} TrackKern;

typedef struct {
    AfmCmdInterpData *dataPtr;
    const char *afmVersion;
    const char *familyName;
    const char *fontName;
    const char *fullName;
    const char *comment;
    const char *copyright;
    const char *notice;
    const char *weight;
    float italicAngle;
    CharBBox fontBBox;
    float underlinePosition;
    float underlineThickness;
    const char *characterSet;
    int characters;
    const char *version;
    const char *encodingScheme;
    float capHeight;
    float xHeight;
    float ascender, descender;
    int metricSets;
    Point charWidth;
    int escChar;
    int isFixedPitch;
    int isBaseFont;
    int isCIDFont;
    int isFixedV;
    int mappingScheme;
    int numCharMetrics;
    int numComposites;
    int numDirection;
    int numKernPairs;
    int numTrackKern;

    float stdHW, stdVW;
    Point vVector;
    TrackKern *trackKern;

    KernPairs *kernPairs;
    CharMetrics metrics[256+1];
    Blt_HashTable metricsTable;
    Blt_HashTable kernPairsTable;
    Blt_HashTable ligatureTable;
    Blt_HashTable symbolTable;
#ifdef notdef
    Composites *composites;
    Blt_HashTable compositeTable;
#endif
    int refCount;
    Blt_HashEntry *hashPtr;
    float pointSize;                    /* Current point size of font. */
    float pixelSize;
} Afm;

struct _Parser {
    Tcl_Channel channel;                /* Channel to AFM file. */
    Afm *afmPtr;
    jmp_buf jmpbuf; 
    Tcl_DString errors;                 /* Contains error message. */
    int numErrors;
    int argc;                           /* # arguments (word) of last
                                         * line.  */
    const char **argv;                  /* Split of last line. */
    Tcl_Obj *lastLineObjPtr;            /* Contains last line read from
                                         * file. */
    int lineNumber;
    CharMetrics *cmPtr;                 /* Pointer to current fontmetrics
                                           slot. */
    int numEntries;
};

typedef struct {
    const char *name;
    short int code;
} Symbol;


typedef struct {
    const char *alias;
    const char *fontName;
} FamilyMap;

static Symbol isoLatin1Symbols[] = {
    { "A", 65 },
    { "AE", 198 },
    { "Aacute", 193 },
    { "Acircumflex", 194 },
    { "Adieresis", 196 },
    { "Agrave", 192 },
    { "Aring", 197 },
    { "Atilde", 195 },
    { "B", 66 },
    { "C", 67 },
    { "Ccedilla", 199 },
    { "D", 68 },
    { "E", 69 },
    { "Eacute", 201 },
    { "Ecircumflex", 202 },
    { "Edieresis", 203 },
    { "Egrave", 200 },
    { "Eth", 208 },
    { "F", 70 },
    { "G", 71 },
    { "H", 72 },
    { "I", 73 },
    { "Iacute", 205 },
    { "Icircumflex", 206 },
    { "Idieresis", 207 },
    { "Igrave", 204 },
    { "J", 74 },
    { "K", 75 },
    { "L", 76 },
    { "M", 77 },
    { "N", 78 },
    { "Ntilde", 209 },
    { "O", 79 },
    { "Oacute", 211 },
    { "Ocircumflex", 212 },
    { "Odieresis", 214 },
    { "Ograve", 210 },
    { "Oslash", 216 },
    { "Otilde", 213 },
    { "P", 80 },
    { "Q", 81 },
    { "R", 82 },
    { "S", 83 },
    { "T", 84 },
    { "Thorn", 222 },
    { "U", 85 },
    { "Uacute", 218 },
    { "Ucircumflex", 219 },
    { "Udieresis", 220 },
    { "Ugrave", 217 },
    { "V", 86 },
    { "W", 87 },
    { "X", 88 },
    { "Y", 89 },
    { "Yacute", 221 },
    { "Z", 90 },
    { "a", 97 },
    { "aacute", 225 },
    { "acircumflex", 226 },
    { "acute", 180 },
    { "adieresis", 228 },
    { "ae", 230 },
    { "agrave", 224 },
    { "ampersand", 38 },
    { "aring", 229 },
    { "asciicircum", 94 },
    { "asciitilde", 126 },
    { "asterisk", 42 },
    { "at", 64 },
    { "atilde", 227 },
    { "b", 98 },
    { "backslash", 92 },
    { "bar", 124 },
    { "braceleft", 123 },
    { "braceright", 125 },
    { "bracketleft", 91 },
    { "bracketright", 93 },
    { "brokenbar", 166 },
    { "florin", 166 },
    { "c", 99 },
    { "ccedilla", 231 },
    { "cedilla", 184 },
    { "cent", 162 },
    { "colon", 58 },
    { "comma", 44 },
    { "controlACK", 6 },
    { "controlBEL", 7 },
    { "controlBS", 8 },
    { "controlCAN", 24 },
    { "controlCR", 13 },
    { "controlDC1", 17 },
    { "controlDC2", 18 },
    { "controlDC3", 19 },
    { "controlDC4", 20 },
    { "controlDEL", 127 },
    { "controlDLE", 16 },
    { "controlEM", 25 },
    { "controlENQ", 5 },
    { "controlEOT", 4 },
    { "controlESC", 27 },
    { "controlETB", 23 },
    { "controlETX", 3 },
    { "controlFF", 12 },
    { "controlFS", 28 },
    { "controlGS", 29 },
    { "controlHT", 9 },
    { "controlLF", 10 },
    { "controlNAK", 21 },
    { "controlRS", 30 },
    { "controlSI", 15 },
    { "controlSO", 14 },
    { "controlSOT", 2 },
    { "controlSTX", 1 },
    { "controlSUB", 26 },
    { "controlSYN", 22 },
    { "controlUS", 31 },
    { "controlVT", 11 },
    { "copyright", 169 },
    { "currency", 164 },
    { "fraction", 164 },
    { "d", 100 },
    { "degree", 176 },
    { "dieresis", 168 },
    { "divide", 247 },
    { "dollar", 36 },
    { "e", 101 },
    { "eacute", 233 },
    { "ecircumflex", 234 },
    { "edieresis", 235 },
    { "egrave", 232 },
    { "eight", 56 },
    { "equal", 61 },
    { "eth", 240 },
    { "exclam", 33 },
    { "exclamdown", 161 },
    { "f", 102 },
    { "five", 53 },
    { "four", 52 },
    { "g", 103 },
    { "germandbls", 223 },
    { "grave", 96 },
    { "quoteleft", 96 },
    { "greater", 62 },
    { "guillemotleft", 171 },
    { "guillemotright", 187 },
    { "h", 104 },
    { "hyphen", 45 },
    { "i", 105 },
    { "iacute", 237 },
    { "icircumflex", 238 },
    { "idieresis", 239 },
    { "igrave", 236 },
    { "j", 106 },
    { "k", 107 },
    { "l", 108 },
    { "less", 60 },
    { "logicalnot", 172 },
    { "m", 109 },
    { "macron", 175 },
    { "middot", 183 },
    { "mu", 181 },
    { "mu1", 181 },
    { "multiply", 215 },
    { "n", 110 },
    { "nbspace", 160 },
    { "nine", 57 },
    { "nonbreakingspace", 160 },
    { "ntilde", 241 },
    { "numbersign", 35 },
    { "o", 111 },
    { "oacute", 243 },
    { "ocircumflex", 244 },
    { "odieresis", 246 },
    { "ograve", 242 },
    { "one", 49 },
    { "onehalf", 189 },
    { "onequarter", 188 },
    { "onesuperior", 185 },
    { "ordfeminine", 170 },
    { "ordmasculine", 186 },
    { "oslash", 248 },
    { "otilde", 245 },
    { "overscore", 175 },
    { "p", 112 },
    { "paragraph", 182 },
    { "parenleft", 40 },
    { "parenright", 41 },
    { "percent", 37 },
    { "period", 46 },
    { "periodcentered", 183 },
    { "plus", 43 },
    { "plusminus", 177 },
    { "q", 113 },
    { "question", 63 },
    { "questiondown", 191 },
    { "quotedbl", 34 },
    { "quotesingle", 39 },
    { "quoteright", 39 },
    { "r", 114 },
    { "registered", 174 },
    { "s", 115 },
    { "section", 167 },
    { "semicolon", 59 },
    { "seven", 55 },
    { "sfthyphen", 173 },
    { "six", 54 },
    { "slash", 47 },
    { "softhyphen", 173 },
    { "space", 32 },
    { "spacehackarabic", 32 },
    { "sterling", 163 },
    { "t", 116 },
    { "thorn", 254 },
    { "three", 51 },
    { "threequarters", 190 },
    { "threesuperior", 179 },
    { "two", 50 },
    { "twosuperior", 178 },
    { "u", 117 },
    { "uacute", 250 },
    { "ucircumflex", 251 },
    { "udieresis", 252 },
    { "ugrave", 249 },
    { "underscore", 95 },
    { "v", 118 },
    { "verticalbar", 124 },
    { "w", 119 },
    { "x", 120 },
    { "y", 121 },
    { "yacute", 253 },
    { "ydieresis", 255 },
    { "yen", 165 },
    { "z", 122 },
    { "zero", 48 },
    { NULL, -1 }
};

static FamilyMap familyMap[] =
{
    { "Arial",                    "Helvetica"        },
    { "AvantGarde",               "AvantGarde"       },
    { "BitstreamVeraSans",        "Helvetica"        },
    { "BitstreamVeraSansMono",    "Courier"          },
    { "BitstreamVeraSerif",       "Times"            },
    { "Bookman",                  "Bookman"          },
    { "Courier",                  "Courier"          },
    { "CourierNew",               "Courier"          },
    { "DejaVuSans",               "Helvetica"        },
    { "DejaVuSansMono",           "Courier"          },
    { "DejaVuSerif",              "Times"            },
    { "Geneva",                   "Helvetica"        },
    { "Helvetica",                "Helvetica"        },
    { "LiberationSans" ,          "Helvetica"        },
    { "Mathematica1",             "Helvetica"        },
    { "Monaco",                   "Courier"          },
    { "Monospace",                "Courier"          },
    { "NewCenturySchoolbook",     "NewCenturySchlbk" },
    { "NewYork",                  "Times"            },
    { "NimbusMonoL",              "Courier"          },
    { "NimbusRomanNo9L",          "Times"            },
    { "NimbusSansL",              "Helvetica"        },
    { "NimbusSansLCondensed",     "Helvetica"        },
    { "Palatino",                 "Palatino"         },
    { "StandardSymbolsL",         "Symbol"           },
    { "Swiss721",                 "Helvetica"        },
    { "Symbol",                   "Symbol"           },
    { "Times",                    "Times"            },
    { "TimesNewRoman",            "Times"            },
    { "TimesRoman",               "Times"            },
    { "ZapfChancery",             "ZapfChancery"     },
    { "ZapfDingbats",             "ZapfDingbats"     }
};

static int numFamilyNames = (sizeof(familyMap) / sizeof(FamilyMap));

static ParseProc ParseBBox;
static ParseProc ParseBoolean;
static ParseProc ParseCharMetricsC;
static ParseProc ParseCharMetricsCH;
static ParseProc ParseCharMetricsName;
static ParseProc ParseEndSection;
static ParseProc ParseInt;
static ParseProc ParseNumber;
static ParseProc ParsePoint;
static ParseProc ParseStartCharMetrics;
static ParseProc ParseStartComposites;
static ParseProc ParseStartDirection;
static ParseProc ParseStartFontMetrics;
static ParseProc ParseStartKernData;
static ParseProc ParseStartKernPairs;
static ParseProc ParseStartTrackKern;
static ParseProc ParseString;
static ParseProc ParseTrackKern;

static ParserSpec fontMetricsSpecs[] = {
    { "Ascender",           2, ParseNumber,           FM(ascender)           }, 
    { "CapHeight",          2, ParseNumber,           FM(capHeight)          },
    { "CharWidth",          3, ParsePoint,            FM(charWidth)          },
    { "CharacterSet",       0, ParseString,           FM(characterSet)       },
    { "Characters",         2, ParseInt,              FM(characters)         },
    { "Comment",            0, NULL,                  FM(comment)            },
    { "Copyright",          0, NULL,                  FM(copyright)          },
    { "Descender",          2, ParseNumber,           FM(descender)          },
    { "EncodingScheme",     0, ParseString,           FM(encodingScheme)     },
    { "EndFontMetrics",     1, ParseEndSection,       0                      },
    { "EscChar",            2, ParseInt,              FM(escChar)            },
    { "FamilyName",         0, ParseString,           FM(familyName)         },
    { "FontBBox",           5, ParseBBox,             FM(fontBBox)           },
    { "FontName",           0, ParseString,           FM(fontName)           },
    { "FullName",           0, ParseString,           FM(fullName)           },
    { "IsBaseFont",         2, ParseBoolean,          FM(isBaseFont)         },
    { "IsCIDFont",          2, ParseBoolean,          FM(isCIDFont)          },
    { "IsFixedPitch",       2, ParseBoolean,          FM(isFixedPitch)       },
    { "IsFixedV",           2, ParseBoolean,          FM(isFixedV)           },
    { "ItalicAngle",        2, ParseNumber,           FM(italicAngle)        },
    { "MappingScheme",      2, ParseInt,              FM(mappingScheme)      },
    { "MetricSets",         2, ParseInt,              FM(metricSets)         },
    { "Notice",             0, NULL,                  FM(notice)             },
    { "StartCharMetrics",   2, ParseStartCharMetrics, FM(numCharMetrics)     },
    { "StartComposites",    2, ParseStartComposites,  FM(numComposites)      },
    { "StartDirection",     2, ParseStartDirection,   FM(numDirection)       },
    { "StartKernData",      1, ParseStartKernData,    0                      },
    { "StdHW",              2, ParseNumber,           FM(stdHW)              },
    { "StdVW",              2, ParseNumber,           FM(stdVW)              },
    { "UnderlinePosition",  2, ParseNumber,           FM(underlinePosition)  },
    { "UnderlineThickness", 2, ParseNumber,           FM(underlineThickness) },
    { "VVector",            2, ParsePoint,            FM(vVector)            },
    { "Version",            0, ParseString,           FM(version)            },
    { "Weight",             0, ParseString,           FM(weight)             },
    { "XHeight",            2, ParseNumber,           FM(xHeight)            }
};
static int numFontMetricsSpecs = sizeof(fontMetricsSpecs) / sizeof(ParserSpec);

static ParserSpec directionSpecs[] = {
    { "CharWidth",         3, ParsePoint,      FM(charWidth)          },
    { "EndDirection",      1, ParseEndSection, 0                      },
    { "IsFixedPitch",      2, ParseBoolean,    FM(isFixedPitch)       },
    { "ItalicAngle",       2, ParseNumber,     FM(italicAngle)        },
    { "UnderlinePosition", 2, ParseNumber,     FM(underlinePosition)  },
    { "UnderlineThickness",2, ParseNumber,     FM(underlineThickness) }
};
static int numDirectionSpecs = sizeof(directionSpecs) / sizeof(ParserSpec);

static ParserSpec kernDataSpecs[] = {
    { "EndKernData",     1, ParseEndSection,      0                 },
    { "StartKernPairs",  2, ParseStartKernPairs,  FM(numKernPairs)  },
    { "StartKernPairs0", 2, ParseStartKernPairs,  FM(numKernPairs)  },
    { "StartKernPairs1", 2, ParseStartKernPairs,  FM(numKernPairs)  },
    { "StartTrackKern",  2, ParseStartTrackKern,  FM(numTrackKern)  },
};
static int numKernDataSpecs = sizeof(kernDataSpecs) / sizeof(ParserSpec);

static ParserSpec trackKernSpecs[] = {
    { "EndTrackKern",    1, ParseEndSection, 0 },
    { "TrackKern",       6, ParseTrackKern,  0 },
};
static int numTrackKernSpecs = sizeof(trackKernSpecs) / sizeof(ParserSpec);

static ParserSpec afmSpecs[] = {
    { "StartFontMetrics", 2, ParseStartFontMetrics, FM(afmVersion)  },
};
static int numAfmSpecs = sizeof(afmSpecs) / sizeof(ParserSpec);


static int ParseLine(Parser *parserPtr, ParserSpec *specs, int numSpecs, 
        ClientData clientData);

static AfmCmdInterpData *GetAfmCmdInterpData(Tcl_Interp *interp);


INLINE static double 
Points(Afm *afmPtr, double x)
{
    return (afmPtr->pointSize * afmPtr->dataPtr->scale * x) / 1000.0;
}

#ifdef notdef
INLINE static double 
Pixels(Afm *afmPtr, double x)
{
    return (afmPtr->pixelSize * afmPtr->dataPtr->scale * x) / 1000.0;
}
#endif

/*ARGSUSED*/
static void
ParserError(Parser *parserPtr, ...)
{
    const char *fmt;
    char string[BUFSIZ+4];
    int length;
    va_list args;

    va_start(args, parserPtr);
    fmt = va_arg(args, char *);
    length = vsnprintf(string, BUFSIZ, fmt, args);
    if (length > BUFSIZ) {
        strcat(string, "...");
    }
    Tcl_DStringAppend(&parserPtr->errors, "line ", 5);
    Tcl_DStringAppend(&parserPtr->errors, Blt_Itoa(parserPtr->lineNumber), -1);
    Tcl_DStringAppend(&parserPtr->errors, ": ", 2);
    Tcl_DStringAppend(&parserPtr->errors, string, -1);
    Tcl_DStringAppend(&parserPtr->errors, "\n", -1);
    va_end(args);
    longjmp(parserPtr->jmpbuf, 0);
}

static int
GetNumber(Parser *parserPtr, const char *string, float *valuePtr) 
{
    char *end;
    double d;

    errno = 0;
    d = strtod(string, &end);           /* INTL: TCL source. */
    if (end == string) {
    badDouble:
        ParserError(parserPtr, "expected floating-point number but got \"%s\"",
                    string);
    }
    if (errno != 0 && (d == HUGE_VAL || d == -HUGE_VAL || d == 0)) {
        ParserError(parserPtr, "number \"%s\" is too big to represent",
                    string);
    }
    while ((*end != 0) && isspace(UCHAR(*end))) { /* INTL: ISO space. */
        end++;
    }
    if (*end != 0) {
        goto badDouble;
    }
    *valuePtr = (float)d;
    return TCL_OK;
}

static int
GetHexNumber(Parser *parserPtr, const char *string, int *valuePtr) 
{
    char *p;
    int value;

    if (*string == '<') {
        string++;
    }
    value = strtoul(string, &p, 8);
    if ((p == string) || (*p != '>')) {
        ParserError(parserPtr, "expected hex number but got \"%s\"", string);
    }
    *valuePtr = value;
    return TCL_OK;
}

static int 
GetLine(Parser *parserPtr)
{
    Tcl_SetObjLength(parserPtr->lastLineObjPtr, 0);
    while (!Tcl_Eof(parserPtr->channel)) {
        const char *p;
        int numChars;

        numChars = Tcl_GetsObj(parserPtr->channel, parserPtr->lastLineObjPtr);
        if (numChars < 0) {
            if (Tcl_Eof(parserPtr->channel)) {
                return TCL_RETURN;
            }
            ParserError(parserPtr, "error reading channel: %s\n", 
                strerror(errno));
        }
        parserPtr->lineNumber++;
        for (p = Tcl_GetString(parserPtr->lastLineObjPtr); isspace(*p); p++) {
            /* skip blanks */
        }
        if (*p == '\0') {
            continue;
        }
        return TCL_OK;
    }
    return TCL_RETURN;
}

static void 
SplitLine(Parser *parserPtr, const char *line)
{
    const char *p;
    int count;
    size_t strSize, addrSize;

    if (parserPtr->argv != NULL) {
        Blt_Free((char *)parserPtr->argv);
        parserPtr->argv = NULL;
        parserPtr->argc = 0;
    }
    /* Count # of arguments to determine what size array to allocate. */
    count = 0;
    p = line;
    while (*p != '\0') {
        while (isspace(*p)) p++;        /* Skip whitespace. */
        if (*p == '\0') {
            break;
        }
        while (!isspace(*p) && (*p != '\0')) p++;  /* Skip the word itself. */
        count++;
    }
    if (count == 0) {
        return;                         /* No arguments. */
    }
    addrSize = sizeof(char **) * (count + 1);
    strSize = p - line + 1;
    {
        char *buffer, *p;
        const char **array;

        buffer = Blt_AssertMalloc(addrSize + strSize);
        p = buffer + addrSize;
        strcpy(p, line);                /* Copy the string into the
                                         * buffer. */
        array = (const char **)buffer;
        count = 0;
        while (*p != '\0') {
            while (isspace(*p)) {
                *p++ = '\0';            /* Convert whitespace to NULs. */
            }
            if (*p == '\0') {
                break;
            }
            array[count] = p;
            while (!isspace(*p) && (*p != '\0')) p++;  
            count++;
        }
        array[count] = NULL;
        parserPtr->argv = array;
        parserPtr->argc = count;
    }
}

static int 
SplitNextLine(Parser *parserPtr)
{
    int result;

    if (parserPtr->argv != NULL) {
        Blt_Free((char *)parserPtr->argv);
        parserPtr->argv = NULL;
        parserPtr->argc = 0;
    }
    result = GetLine(parserPtr);
    if (result == TCL_OK) {
        SplitLine(parserPtr, Tcl_GetString(parserPtr->lastLineObjPtr));
        return TCL_OK;
    }
    return result;
}

/*
 *---------------------------------------------------------------------------
 *
 * LookupKeyword --
 *
 *---------------------------------------------------------------------------
 */
static ParserSpec *
LookupKeyword(ParserSpec *specs, int numSpecs, const char *string)
{
    char c;
    int high, low;

    low = 0;
    high = numSpecs - 1;
    c = string[0];
    while (low <= high) {
        ParserSpec *specPtr;
        int compare;
        int median;
        
        median = (low + high) >> 1;
        specPtr = specs + median;

        /* Test the first character */
        compare = c - specPtr->key[0];
        if (compare == 0) {
            /* Now test the entire string */
            compare = strcmp(string, specPtr->key);
        }
        if (compare < 0) {
            high = median - 1;
        } else if (compare > 0) {
            low = median + 1;
        } else {
            return specPtr;
        }
    }
    return NULL;                        /* Can't find operation */
}

static int
ParseLine(Parser *parserPtr, ParserSpec *specs, int numSpecs, 
          ClientData clientData)
{
    ParserSpec *specPtr;

    specPtr = LookupKeyword(specs, numSpecs, parserPtr->argv[0]);
    if (specPtr == NULL) {
        ParserError(parserPtr, "unknown keyword \"%s\"", parserPtr->argv[0]);
    }
    if ((specPtr->numArgs > 0) && (specPtr->numArgs != parserPtr->argc)) {
        ParserError(parserPtr, "wrong # arguments for \"%s\"", specPtr->key);
    }
    if (specPtr->proc == NULL) {
        return TCL_OK;
    }
    return (*specPtr->proc)(parserPtr, clientData, specPtr->offset);
}

static int
LookupSymbol(Afm *afmPtr, const char *symbol)
{
    Blt_HashEntry *hPtr;

    hPtr = Blt_FindHashEntry(&afmPtr->symbolTable, symbol);
    if (hPtr != NULL) {
        return (intptr_t)Blt_GetHashValue(hPtr);
    }
    /*Blt_Warn("unknown symbol \"%s\"\n", symbol);*/
    return -1;
}

static void
InitSymbolTable(Afm *afmPtr)
{
    Symbol *symPtr;

    Blt_InitHashTable(&afmPtr->symbolTable, BLT_STRING_KEYS);
    for (symPtr = isoLatin1Symbols; symPtr->name != NULL; symPtr++) {
        Blt_HashEntry *hPtr;
        int isNew;
        
        hPtr = Blt_CreateHashEntry(&afmPtr->symbolTable, symPtr->name, &isNew);
        Blt_SetHashValue(hPtr, (ClientData)(intptr_t)symPtr->code);
    }
}

static void
UpdateSymbol(Afm *afmPtr, const char *symbol, int code)
{
    Blt_HashEntry *hPtr;
    int isNew;
    
    hPtr = Blt_CreateHashEntry(&afmPtr->symbolTable, symbol, &isNew);
#ifdef notdef
    if (!isNew) {
        long oldCode;

        oldCode = (long)Blt_GetHashValue(hPtr);
        if (code != oldCode) {
            fprintf(stderr, "rewriting symbol %s with %d (was %ld)\n",
                    symbol, code, oldCode);
        }
    }
#endif
    Blt_SetHashValue(hPtr, (ClientData)(intptr_t)code);
}

static void
BuildKernPairsTable(Afm *afmPtr)
{
    KernPairs *kp, *kend;

    Blt_InitHashTable(&afmPtr->kernPairsTable, 
                      sizeof(KernPairsKey) / sizeof(int));
    for (kp = afmPtr->kernPairs, kend = kp + afmPtr->numKernPairs; kp < kend; 
         kp++) {
        KernPairsKey key;
        Blt_HashEntry *hPtr;
        int isNew;
        
        memset(&key, 0, sizeof(key));
        key.first = kp->first;
        key.second = kp->second;
        hPtr = Blt_CreateHashEntry(&afmPtr->kernPairsTable, (char *)&key, 
                &isNew);
        Blt_SetHashValue(hPtr, (ClientData)kp);
    }
}

static KernPairs *
GetKernPairs(Afm *afmPtr, int c1, int c2)
{
    KernPairsKey key;
    Blt_HashEntry *hPtr;

    key.first = c1;
    key.second = c2;
    
    hPtr = Blt_FindHashEntry(&afmPtr->kernPairsTable, (const char *)&key);
    if (hPtr == NULL) {
        return NULL;
    }
    return Blt_GetHashValue(hPtr);
}

#ifdef notdef
static KernPairs *
GetLigature(Afm *afmPtr, int c1, int c2)
{
    KernPairsKey key;
    Blt_HashEntry *hPtr;

    key.first = c1;
    key.second = c2;
    
    hPtr = Blt_FindHashEntry(&afmPtr->kernPairsTable, (const char *)&key);
    if (hPtr == NULL) {
        return NULL;
    }
    return Blt_GetHashValue(hPtr);
}


static Ligature *
NewLigature(Parser *parserPtr, int first, int second)
{
    Blt_HashEntry *hPtr;
    Ligature *ligPtr;
    int isNew;
    LigatureKey key;

    key.first = first;
    key.second = second;
    ligPtr = Blt_AssertCalloc(1, sizeof(Ligature));
    hPtr = Blt_CreateHashEntry(&parserPtr->afmPtr->ligatureTable, 
        (char *)&key, &isNew);
    Tcl_SetHashValue(hPtr, ligPtr);
    return ligPtr;
}
#endif

static Parser *
NewParser(Afm *afmPtr, const char *fileName)
{
    Parser *parserPtr;
    Tcl_Channel channel;

    channel = Tcl_OpenFileChannel(NULL, fileName, "r", 0);
    if (channel == NULL) {
        Blt_Warn("can't open AFM metrics file '%s'\n", fileName);
        return NULL;
    }
    if ((Tcl_SetChannelOption(NULL, channel, "-translation","auto")!=TCL_OK)||
        (Tcl_SetChannelOption(NULL, channel, "-eofchar", "\x1a") != TCL_OK)) {
        return NULL;
    }
    parserPtr = Blt_AssertCalloc(1, sizeof(Parser));
    parserPtr->channel = channel;
    parserPtr->afmPtr = afmPtr;
    InitSymbolTable(afmPtr);
    Tcl_DStringInit(&parserPtr->errors);
    Tcl_DStringAppend(&parserPtr->errors, "error reading \"", -1);
    Tcl_DStringAppend(&parserPtr->errors, fileName, -1);
    Tcl_DStringAppend(&parserPtr->errors, "\": ", -1);
    parserPtr->lastLineObjPtr = Tcl_NewStringObj("", 0);
    return parserPtr;
}

static void
DestroyParser(Parser *parserPtr)
{
    if (parserPtr->argv != NULL) {
        Blt_Free((char *)parserPtr->argv);
    }
    Tcl_Close(NULL, parserPtr->channel);
    Tcl_DStringFree(&parserPtr->errors);
    Tcl_DecrRefCount(parserPtr->lastLineObjPtr);
    Blt_Free(parserPtr);
}

static void
AfmDestroy(Afm *afmPtr)
{
    AfmCmdInterpData *dataPtr;

    assert(afmPtr != NULL);
    dataPtr = afmPtr->dataPtr;
    if (afmPtr->afmVersion != NULL) {
        Blt_Free((char *)afmPtr->afmVersion);
    }
    if (afmPtr->characterSet != NULL) {
        Blt_Free((char *)afmPtr->characterSet);
    }
    if (afmPtr->comment != NULL) {
        Blt_Free((char *)afmPtr->comment);
    }
    if (afmPtr->copyright != NULL) {
        Blt_Free((char *)afmPtr->copyright);
    }
    if (afmPtr->encodingScheme != NULL) {
        Blt_Free((char *)afmPtr->encodingScheme);
    }
    if (afmPtr->familyName != NULL) {
        Blt_Free((char *)afmPtr->familyName);
    }
    if (afmPtr->fontName != NULL) {
        Blt_Free((char *)afmPtr->fontName);
    }
    if (afmPtr->fullName != NULL) {
        Blt_Free((char *)afmPtr->fullName);
    }
    if (afmPtr->notice != NULL) {
        Blt_Free((char *)afmPtr->notice);
    }
    if (afmPtr->version != NULL) {
        Blt_Free((char *)afmPtr->version);
    }
    if (afmPtr->weight != NULL) {
        Blt_Free((char *)afmPtr->weight);
    }
    if (afmPtr->hashPtr != NULL) {
        Blt_DeleteHashEntry(&dataPtr->fontTable, afmPtr->hashPtr);
    }
    Blt_DeleteHashTable(&afmPtr->kernPairsTable);
    Blt_DeleteHashTable(&afmPtr->metricsTable);
    Blt_DeleteHashTable(&afmPtr->symbolTable);
    Blt_DeleteHashTable(&afmPtr->ligatureTable);
    if (afmPtr->kernPairs != NULL) {
        Blt_Free(afmPtr->kernPairs);
    }
    if (afmPtr->trackKern != NULL) {
        Blt_Free(afmPtr->trackKern);
    }
    Blt_Free((char *)afmPtr);
}

static int 
ParseEndSection(Parser *parserPtr, char *record, int offset)
{
    return TCL_CONTINUE;                /* Indicates end of section. */
}

static int
ParseCharMetricsC(Parser *parserPtr, char *record, int offset)
{
    int index;
    
    if (Tcl_GetInt(NULL, parserPtr->argv[1], &index) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    if (index == -1) {
        parserPtr->cmPtr = &parserPtr->afmPtr->metrics[256]; /* Dummy slot. */
    } else if (index < 256) {
        parserPtr->cmPtr = &parserPtr->afmPtr->metrics[index];
    } else {
        ParserError(parserPtr, "invalid charmetrics index 'C' of \"%s\"", 
                    parserPtr->argv[1]);
    }        
    parserPtr->cmPtr->index = index;
    parserPtr->numEntries++;
    return TCL_OK;
}

static int
ParseCharMetricsCH(Parser *parserPtr, char *record, int offset)
{
    int index;
     
    if (GetHexNumber(parserPtr, parserPtr->argv[1], &index) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    if (index == -1) {
        parserPtr->cmPtr = parserPtr->afmPtr->metrics + 256; /* Dummy slot. */
    } else {
        parserPtr->cmPtr = parserPtr->afmPtr->metrics + index;
    }
    parserPtr->cmPtr->index = index;
    parserPtr->numEntries++;
    return TCL_OK;
}

static int
ParseCharMetricsName(Parser *parserPtr, char *record, int offset)
{
    char *name = (char *)(record + offset);
    
    strcpy(name, parserPtr->argv[1]);
    if (parserPtr->cmPtr->index != -1) {
        UpdateSymbol(parserPtr->afmPtr, name, parserPtr->cmPtr->index);
    }
    return TCL_OK;
}

static int
ParseInt(Parser *parserPtr, char *record, int offset)
{
    int *valuePtr = (int *)(record + offset);

    if (Tcl_GetInt(NULL, parserPtr->argv[1], valuePtr) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    return TCL_OK;
}

static int
ParseBoolean(Parser *parserPtr, char *record, int offset)
{
    int *valuePtr = (int *)(record + offset);

    if (Tcl_GetBoolean(NULL, parserPtr->argv[1], valuePtr) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to boolean", 
                    parserPtr->argv[1]);
    }
    return TCL_OK;
}


static int
ParseNumber(Parser *parserPtr, char *record, int offset)
{
    float *valuePtr = (float *)(record + offset);

    return GetNumber(parserPtr, parserPtr->argv[1], valuePtr);
}


static int
ParsePoint(Parser *parserPtr, char *record, int offset)
{
    Point *pointPtr = (Point *)(record + offset);

    if ((GetNumber(parserPtr, parserPtr->argv[1], &pointPtr->x) != TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[2], &pointPtr->y) != TCL_OK)) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

static int
ParseBBox(Parser *parserPtr, char *record, int offset)
{
    CharBBox *bboxPtr = (CharBBox *)(record + offset);
    
    if ((GetNumber(parserPtr, parserPtr->argv[1], &bboxPtr->llx) != TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[2], &bboxPtr->lly) != TCL_OK) || 
        (GetNumber(parserPtr, parserPtr->argv[3], &bboxPtr->urx) != TCL_OK) || 
        (GetNumber(parserPtr, parserPtr->argv[4], &bboxPtr->ury) != TCL_OK)) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

static int
ParseString(Parser *parserPtr, char *record, int offset)
{
    char **stringPtr = (char **)(record + offset);
    const char *list;

    if (*stringPtr != NULL) {
        Blt_Free(*stringPtr);
        *stringPtr = NULL;
    }
    list = Tcl_Merge(parserPtr->argc - 1 , parserPtr->argv + 1);
    if (list == NULL) {
        ParserError(parserPtr, "can't merge \"%s\" string", 
                    parserPtr->argv[0]);
    }
    /* Copy the string from TCL memory into BLT memory. */
    *stringPtr = (char *)Blt_AssertStrdup((char *)list);
    Tcl_Free((char *)list);
    return TCL_OK;
}


static int
ParseStartComposites(Parser *parserPtr, char *record, int offset)
{
    int *valuePtr = (int *)(record + offset);
    int n;

    assert(*valuePtr == 0);
    if (Tcl_GetInt(NULL, parserPtr->argv[1], &n) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    n++;
    *valuePtr = n;
    for (;;) {
        if (SplitNextLine(parserPtr) == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartComposites");
        }
        if (strcmp(parserPtr->argv[0], "EndComposites") == 0) {
            return TCL_OK;
        }
    }
    /*notreached*/
    return TCL_ERROR;
}

static int
ParseStartDirection(Parser *parserPtr, char *record, int offset)
{
    Afm *afmPtr = (Afm *)record;
    int n;
    int result;

    if (Tcl_GetInt(NULL, parserPtr->argv[1], &n) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    do {
        if (SplitNextLine(parserPtr) == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartDirection");
        }
        result = ParseLine(parserPtr, directionSpecs, numDirectionSpecs, afmPtr);
    } while (result == TCL_OK);
    if (result == TCL_CONTINUE) {
        return TCL_OK;                  /* Found EndKernPairs */
    }
    return TCL_ERROR;
}

static int 
ParseTrackKern(Parser *parserPtr, char *record, int offset)
{
    TrackKern *tp = (TrackKern *)(record + offset);

    if ((GetNumber(parserPtr, parserPtr->argv[1], &tp->degree) != TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[2], &tp->minPointSize)!=TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[3], &tp->minKern) != TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[4], &tp->maxPointSize)!=TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[5], &tp->maxKern) != TCL_OK)) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

static int
ParseStartTrackKern(Parser *parserPtr, char *record, int offset)
{
    Afm *afmPtr = (Afm *)record;
    TrackKern *tp;
    int *valuePtr = (int *)(record + offset);
    int n;
    int result;

    assert(*valuePtr == 0);
    if (Tcl_GetInt(NULL, parserPtr->argv[1], &n) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                parserPtr->argv[1]);
    }
    n++;
    *valuePtr = n;
    afmPtr->trackKern = Blt_AssertCalloc(n, sizeof(TrackKern));
    tp = afmPtr->trackKern;
    do {
        if (SplitNextLine(parserPtr) == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartTrackKern");
        }
        result = ParseLine(parserPtr, trackKernSpecs, numTrackKernSpecs, tp);
        tp++;
    } while (result == TCL_OK);
    if (result == TCL_CONTINUE) {
        assert((tp - afmPtr->trackKern) == n);
        return TCL_OK;                  /* Found EndTrackKern */
    }
    return TCL_ERROR;
}


static int 
ParseKP(Parser *parserPtr, char *record, int offset)
{
    KernPairs *pairPtr = (KernPairs *)(record + offset);

    pairPtr->first = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[1]);
    pairPtr->second = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[2]);
    if ((GetNumber(parserPtr, parserPtr->argv[3], &pairPtr->x) != TCL_OK) ||
        (GetNumber(parserPtr, parserPtr->argv[4], &pairPtr->y) != TCL_OK)) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

static int 
ParseKPH(Parser *parserPtr, char *record, int offset)
{
    KernPairs *pairPtr = (KernPairs *)(record + offset);
    int x, y;

    pairPtr->first = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[1]);
    pairPtr->second = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[2]);
    if ((GetHexNumber(parserPtr, parserPtr->argv[3], &x) != TCL_OK) ||
        (GetHexNumber(parserPtr, parserPtr->argv[4], &y) != TCL_OK)) {
        return TCL_ERROR;
    }
    pairPtr->x = (float)x;
    pairPtr->y = (float)y;
    return TCL_OK;
}

static int 
ParseKPX(Parser *parserPtr, char *record, int offset)
{
    KernPairs *pairPtr = (KernPairs *)(record + offset);

    pairPtr->first = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[1]);
    pairPtr->second = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[2]);
    if (GetNumber(parserPtr, parserPtr->argv[3], &pairPtr->x) != TCL_OK) {
        return TCL_ERROR;
    }
    pairPtr->y = 0;
    return TCL_OK;
}

static int 
ParseKPY(Parser *parserPtr, char *record, int offset)
{
    KernPairs *pairPtr = (KernPairs *)(record + offset);

    pairPtr->first = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[1]);
    pairPtr->second = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[2]);
    if (GetNumber(parserPtr, parserPtr->argv[3], &pairPtr->y) != TCL_OK) {
        return TCL_ERROR;
    }
    pairPtr->x = 0;
    return TCL_OK;
}

static ParserSpec kernPairsSpecs[] = {
    { "EndKernPairs",   1, ParseEndSection, 0 },
    { "KP",             5, ParseKP,         0 },
    { "KPH",            5, ParseKPH,        0 },
    { "KPX",            4, ParseKPX,        0 },
    { "KPY",            4, ParseKPY,        0 },
};
static int numKernPairsSpecs = sizeof(kernPairsSpecs) / sizeof(ParserSpec);

static int
ParseStartKernPairs(Parser *parserPtr, char *record, int offset)
{
    Afm *afmPtr = (Afm *)record;
    int *valuePtr = (int *)(record + offset);
    int n;
    int result;
    KernPairs *kp;

    assert(*valuePtr == 0);
    if (Tcl_GetInt(NULL, parserPtr->argv[1], &n) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    n++;
    *valuePtr = n;
    afmPtr->kernPairs = Blt_AssertCalloc(n, sizeof(KernPairs));
    kp = afmPtr->kernPairs;
    do {
        if (SplitNextLine(parserPtr) == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartKernPairs");
        }
        result = ParseLine(parserPtr, kernPairsSpecs, numKernPairsSpecs, kp);
        kp++;
    } while (result == TCL_OK);
    if (result == TCL_CONTINUE) {
        assert((kp - afmPtr->kernPairs) == *valuePtr);
        return TCL_OK;                  /* Found EndKernPairs */
    }
    return TCL_ERROR;
}


static int
ParseStartKernData(Parser *parserPtr, char *record, int offset)
{
    Afm *afmPtr = (Afm *)record;
    int result;

    do {
        if (SplitNextLine(parserPtr) == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartKernPairs");
        }
        result = ParseLine(parserPtr, kernDataSpecs, numKernDataSpecs, afmPtr);
    } while (result == TCL_OK);
    if (result == TCL_CONTINUE) {
        return TCL_OK;                  /* Found EndKernData */
    }
    return TCL_ERROR;
}


static int
ParseLigature(Parser *parserPtr, char *record, int offset)
{
#ifdef notdef
    CharMetrics *cmPtr = (CharMetrics *)record;
    int successor;

    cmPtr->ligature = TRUE;
    successor = LookupSymbol(parserPtr->afmPtr, parserPtr->argv[1]);
    ligPtr = NewLigature(cmPtr->index, successor);
    ligPtr->name = Blt_AssertStrdup(parserPtr->argv[2]);
#endif
    return TCL_OK;
}

static ParserSpec charMetricsSpecs[] = {
    { "B",              5, ParseBBox,       CM(bbox)        },
    { "C",              2, ParseCharMetricsC,  CM(index)       },
    { "CH",             2, ParseCharMetricsCH, CM(index)       },
    { "EndCharMetrics", 1, ParseEndSection, 0               },
    { "L",              3, ParseLigature,   CM(hasLigature) },
    { "N",              2, ParseCharMetricsName, CM(name)        },
    { "VV",             3, ParsePoint,      CM(vVector)     },
    { "W",              3, ParsePoint,      CM(w)           },
    { "W0",             3, ParsePoint,      CM(w)           },
    { "W1",             3, ParsePoint,      CM(w)           },
    { "W0X",            2, ParseNumber,     CM(w.x)         },
    { "W0Y",            2, ParseNumber,     CM(w.y)         },
    { "W1X",            2, ParseNumber,     CM(w.x)         },
    { "W1Y",            2, ParseNumber,     CM(w.y)         },
    { "WX",             2, ParseNumber,     CM(w.x)         },
    { "WY",             2, ParseNumber,     CM(w.y)         }
};
static int numCharMetricsSpecs = sizeof(charMetricsSpecs) / sizeof(ParserSpec);

static int
ParseStartCharMetrics(Parser *parserPtr, char *record, int offset)
{
    Afm *afmPtr = (Afm *)record;
    int *valuePtr = (int *)(record + offset);
    int i, numEntries;

    assert(*valuePtr == 0);
    if (Tcl_GetInt(NULL, parserPtr->argv[1], &numEntries) != TCL_OK) {
        ParserError(parserPtr, "can't convert \"%s\" to integer", 
                    parserPtr->argv[1]);
    }
    *valuePtr = numEntries;
#ifdef notdef
    fprintf(stderr, "numEntries=%d valuePtr=%p (%d) num=(%d)\n",
            numEntries, valuePtr, *valuePtr, afmPtr->numCharMetrics);
#endif
    for (i = 0; i < 256; i++) {
        afmPtr->metrics[i].index = -1;
    }
    parserPtr->numEntries = 0;
    for (;;) {
        int result;
        CharMetrics cm;
        const char *p;

        result = GetLine(parserPtr);
        if (result == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartCharMetrics");
        }
        memset(&cm, 0, sizeof(CharMetrics));
        for (p = strtok(Tcl_GetString(parserPtr->lastLineObjPtr), ";");
            p != NULL; p = strtok(NULL, ";")) {
            SplitLine(parserPtr, p);
            if (parserPtr->argc == 0) {
                continue;
            }
            result = ParseLine(parserPtr, charMetricsSpecs, numCharMetricsSpecs,
                               parserPtr->cmPtr);
            if (result != TCL_OK) {
                break;
            }
        }
        if (result == TCL_ERROR) {
            return TCL_ERROR;
        }
        if (result == TCL_CONTINUE) {
#ifdef notdef
            fprintf(stderr, "count=%d, numEntries=%d valuePtr=%p (%d) num=%d\n",
                    parserPtr->numEntries, numEntries, valuePtr, *valuePtr,
                    afmPtr->numCharMetrics);
#endif
            assert(parserPtr->numEntries == numEntries);
            return TCL_OK;              /* Found EndCharMetrics */
        }
    }
    return TCL_ERROR;
}

static int 
ParseStartFontMetrics(Parser *parserPtr, char *record, int offset)
{
    Afm *afmPtr = (Afm *)record;
    const char **versionPtr = (const char **)(record + offset);
    int result;

    assert(*versionPtr == NULL);
    *versionPtr = Blt_AssertStrdup(parserPtr->argv[1]);
    do {
        if (SplitNextLine(parserPtr) == TCL_RETURN) {
            ParserError(parserPtr, "unexpected EOF in StartFontMetrics");
        }
        result = ParseLine(parserPtr, fontMetricsSpecs, numFontMetricsSpecs,
                           afmPtr);
    } while (result == TCL_OK);
    if (result == TCL_CONTINUE) {
        return TCL_OK;                  /* Found EndFontMetrics */
    }
    return TCL_ERROR;
}

static Afm *
AfmParseFile(Tcl_Interp *interp, const char *fileName)
{
    Afm *afmPtr;
    Parser *parserPtr;
    int result;

    afmPtr = Blt_AssertCalloc(1, sizeof(Afm));
    afmPtr->dataPtr = GetAfmCmdInterpData(interp);
    parserPtr = NewParser(afmPtr, fileName);
    if (parserPtr == NULL) {
        Blt_Free(afmPtr);
        return NULL;
    }
    /* Set up jump for errors. */
    if (setjmp(parserPtr->jmpbuf)) {
        Blt_Warn("%s\n", Tcl_DStringValue(&parserPtr->errors));
        DestroyParser(parserPtr);
        AfmDestroy(afmPtr);
        return NULL;
    }
    for (;;) {
        result = SplitNextLine(parserPtr);
        if (result == TCL_RETURN) {
            break;
        }
        result = ParseLine(parserPtr, afmSpecs, numAfmSpecs, afmPtr);
    }
    DestroyParser(parserPtr);
    if (result != TCL_RETURN) {
        AfmDestroy(afmPtr);
        return NULL;
    }
    BuildKernPairsTable(afmPtr);
    return afmPtr;
}

static void
DestroyAfmObjects(AfmCmdInterpData *dataPtr)
{
    Blt_HashEntry *hPtr;
    Blt_HashSearch iter;

    for (hPtr = Blt_FirstHashEntry(&dataPtr->fontTable, &iter); hPtr != NULL;
         hPtr = Blt_NextHashEntry(&iter)) {
        Afm *afmPtr;

        afmPtr = Blt_GetHashValue(hPtr);
        afmPtr->hashPtr = NULL;         /* Hash table and its entries will
                                         * be destroyed later. */
        AfmDestroy(afmPtr);
    }
}

static Afm *
AfmGetMetrics(Tcl_Interp *interp, const char *psFontName) 
{
    Afm *afmPtr;
    Blt_HashEntry *hPtr;
    int isNew;
    AfmCmdInterpData *dataPtr;
    
    dataPtr = GetAfmCmdInterpData(interp);
    hPtr = Blt_CreateHashEntry(&dataPtr->fontTable, psFontName, &isNew);
    if (isNew) {
        const char *path;
        Tcl_DString ds;

        path = Tcl_GetVar(interp, "blt_library", TCL_GLOBAL_ONLY);
        if (path == NULL) {
            Tcl_AppendResult(interp, "can't find \"blt_library\" variable", 
                             (char *)NULL);
            Blt_DeleteHashEntry(&dataPtr->fontTable, hPtr);
            return NULL;
        }
        Tcl_DStringInit(&ds);
        Tcl_DStringAppend(&ds, path, -1);
        Tcl_DStringAppend(&ds, "/afm/", 5);
        Tcl_DStringAppend(&ds, psFontName, -1);
        Tcl_DStringAppend(&ds, ".afm", 4);
        afmPtr = AfmParseFile(interp, Tcl_DStringValue(&ds));
        Tcl_DStringFree(&ds);
        if (afmPtr == NULL) {
            Blt_DeleteHashEntry(&dataPtr->fontTable, hPtr);
            return NULL;
        }
        Blt_SetHashValue(hPtr, afmPtr);
        afmPtr->hashPtr = hPtr;
    } else {
        afmPtr = Blt_GetHashValue(hPtr);
    }
    return afmPtr;
}

static Afm *
AfmGetMetricsFromFont(Blt_Font font) 
{
    Afm *afmPtr;
    Tcl_DString ds;
    Tcl_Interp *interp;
    double pointSize, pixelSize;

    Tcl_DStringInit(&ds);
    pointSize = Blt_Font_PostscriptName(font, &ds);
    pointSize = Blt_Font_PointSize(font);
    pixelSize = Blt_Font_PixelSize(font);
    interp = Blt_Font_GetInterp(font);
    afmPtr = AfmGetMetrics(interp, Tcl_DStringValue(&ds));
    Tcl_DStringFree(&ds);
    if (afmPtr != NULL) {
        afmPtr->pointSize = pointSize;
        afmPtr->pixelSize = pixelSize;
        return afmPtr;
    }
    return NULL;
}    



#ifdef notdef
static int
AfmStringWidthOp(ClientData clientData, Tcl_Interp *interp, int objc, 
                 Tcl_Obj *const *objv)
{
    Afm *afmPtr;

    afmPtr = AfmParseFile(interp, Tcl_GetString(objv[2]));
    if (afmPtr == NULL) {
        return TCL_ERROR;
    }
    return TCL_OK;
}
#endif

int 
Blt_Afm_SetDotsPerInch(Tcl_Interp *interp, int dpi) 
{
    AfmCmdInterpData *dataPtr;
    
    dataPtr = GetAfmCmdInterpData(interp);
    dataPtr->scale = (double)dpi / 72.0;
    return TCL_OK;
}

int 
Blt_Afm_GetMetrics(Blt_Font font, Blt_FontMetrics *fmPtr) 
{
    Afm *afmPtr;

    afmPtr = AfmGetMetricsFromFont(font);
    if (afmPtr == NULL) {
        return TCL_ERROR;
    }
    fmPtr->ascent    = Points(afmPtr, afmPtr->ascender);
    fmPtr->capHeight = Points(afmPtr, afmPtr->capHeight);
    fmPtr->descent   = Points(afmPtr, -afmPtr->descender);
    fmPtr->linespace = Points(afmPtr, afmPtr->ascender - afmPtr->descender);
    return TCL_OK;
}

int 
Blt_Afm_TextWidth(Blt_Font font, const char *string, int numBytes) 
{
    Afm *afmPtr;
    const char *p, *pend;
    float width;
    double w;
    
    afmPtr = AfmGetMetricsFromFont(font);
    if (afmPtr == NULL) {
        Blt_Warn("can't get font metrics for font '%s'\n", 
                 Blt_Font_Name(font));
        return 0;
    }
    width = 0;
    for (p = string, pend = string + numBytes; p < pend; /*empty*/) {
        CharMetrics *cmPtr;
        Tcl_UniChar ch;

        p += Tcl_UtfToUniChar(p, &ch);
        /* Font metrics table is only 256 entries (PostScript is 8-bit). */
        if (ch > 255) {
            continue;
        }
        cmPtr = afmPtr->metrics + ch;
        if (cmPtr->index < 0) {
            continue;                   /* Ignore characters with a valid
                                         * index. */
        }
        width += cmPtr->w.x;
    }
    {
        /* Kerning */
        unsigned char c1;
        Tcl_UniChar ch;

        p = string;
        p += Tcl_UtfToUniChar(string, &ch);
        c1 = (unsigned char)(ch & 0xff);
        while (p < pend) {
            unsigned char c2;

            p += Tcl_UtfToUniChar(p, &ch);
            c2 = (unsigned char)(ch & 0xff);
            if (afmPtr->metrics[c1].hasKernPair) {
                KernPairs *kp;
                
                kp = GetKernPairs(afmPtr, c1, c2);
                width += kp->x;
            }
            c1 = c2;
        }
    }
    w = Points(afmPtr, width);
    return ROUND(w);
}

void 
Blt_Afm_SetPrinting(Tcl_Interp *interp, int state)
{
    AfmCmdInterpData *dataPtr;
    
    dataPtr = GetAfmCmdInterpData(interp);
    dataPtr->afmInterp = ((state) && (interp != NULL)) ? interp : NULL;
}

int
Blt_Afm_IsPrinting(Tcl_Interp *interp)
{
    AfmCmdInterpData *dataPtr;
    
    dataPtr = GetAfmCmdInterpData(interp);
    return (dataPtr->afmInterp != NULL);
}
const char *
Blt_Afm_GetPostscriptFamily(const char *family) 
{
    FamilyMap *fp, *fend;
    char *dp;
    const char *sp;
    char *familyName;

    if (strncasecmp(family, "itc ", 4) == 0) {
        family += 4;
    }
    /* Make a copy of the family with the spaces removed. */
    familyName = Blt_AssertMalloc(strlen(family) + 1);
    for (sp = family, dp = familyName; *sp != '\0'; sp++) {
        if (!isspace(*sp)) {
            *dp = *sp;
            dp++;
        }
    }
    *dp = '\0';
    for (fp = familyMap, fend = fp + numFamilyNames; fp < fend; fp++) {
        if (strcasecmp(fp->alias, familyName) == 0) {
            Blt_Free(familyName);
            return fp->fontName;
        }
    }
    Blt_Free(familyName);
    return NULL;
}

void
Blt_Afm_GetPostscriptName(const char *family, int flags, 
                           Tcl_DString *resultPtr)
{
    const char *familyName, *weightName, *slantName;
    int len;

    len = Tcl_DStringLength(resultPtr);

    familyName = Blt_Afm_GetPostscriptFamily(family);
    if (familyName == NULL) {
        Tcl_UniChar ch;
        char *src, *dest;
        int upper;

        /*
         * Inline, capitalize the first letter of each word, lowercase the
         * rest of the letters in each word, and then take out the spaces
         * between the words.  This may make the DString shorter, which is
         * safe to do.
         */
        Tcl_DStringAppend(resultPtr, family, -1);
        src = dest = Tcl_DStringValue(resultPtr) + len;
        upper = TRUE;
        while (*src != '\0') {
            while (isspace(*src)) { /* INTL: ISO space */
                src++;
                upper = TRUE;
            }
            src += Tcl_UtfToUniChar(src, &ch);
            if (upper) {
                ch = Tcl_UniCharToUpper(ch);
                upper = FALSE;
            } else {
                ch = Tcl_UniCharToLower(ch);
            }
            dest += Tcl_UniCharToUtf(ch, dest);
        }
        *dest = '\0';
        Tcl_DStringSetLength(resultPtr, dest - Tcl_DStringValue(resultPtr));
        familyName = Tcl_DStringValue(resultPtr) + len;
    }
    if (familyName != Tcl_DStringValue(resultPtr) + len) {
        Tcl_DStringAppend(resultPtr, familyName, -1);
        familyName = Tcl_DStringValue(resultPtr) + len;
    }
    if (strcasecmp(familyName, "NewCenturySchoolbook") == 0) {
        Tcl_DStringSetLength(resultPtr, len);
        Tcl_DStringAppend(resultPtr, "NewCenturySchlbk", -1);
        familyName = Tcl_DStringValue(resultPtr) + len;
    }

    /* Get the string to use for the weight. */
    weightName = NULL;
    if (flags & FONT_BOLD) {
        if ((strcmp(familyName, "Bookman") == 0) || 
            (strcmp(familyName, "AvantGarde") == 0)) {
            weightName = "Demi";
        } else {
            weightName = "Bold";
        }
    } else {
        if (strcmp(familyName, "Bookman") == 0) {
            weightName = "Light";
        } else if (strcmp(familyName, "AvantGarde") == 0) {
            weightName = "Book";
        } else if (strcmp(familyName, "ZapfChancery") == 0) {
            weightName = "Medium";
        }
    }

    /* Get the string to use for the slant. */
    slantName = NULL;
    if (flags & FONT_ITALIC) {
        if ((strcmp(familyName, "Helvetica") == 0) || 
            (strcmp(familyName, "Courier") == 0) || 
            (strcmp(familyName, "AvantGarde") == 0)) {
            slantName = "Oblique";
        } else {
            slantName = "Italic";
        }
    }

    /*
     * The string "Roman" needs to be added to some fonts that are not bold
     * and not italic.
     */
    if ((slantName == NULL) && (weightName == NULL)) {
        if ((strcmp(familyName, "Times") == 0) || 
            (strcmp(familyName, "NewCenturySchlbk") == 0) || 
            (strcmp(familyName, "Palatino") == 0)) {
            Tcl_DStringAppend(resultPtr, "-Roman", -1);
        }
    } else {
        Tcl_DStringAppend(resultPtr, "-", -1);
        if (weightName != NULL) {
            Tcl_DStringAppend(resultPtr, weightName, -1);
        }
        if (slantName != NULL) {
            Tcl_DStringAppend(resultPtr, slantName, -1);
        }
    }
}

/*
 *---------------------------------------------------------------------------
 *
 * FontmapOp --
 *
 *      Returns the mapping of known font families to PostScript families.
 *
 *      blt::afm fontmap ?arrayName?
 *
 *---------------------------------------------------------------------------
 */
static int
FontmapOp(ClientData clientData, Tcl_Interp *interp, int objc, 
          Tcl_Obj *const *objv)
{
    if (objc == 3) {
        FamilyMap *fp, *fend;

        for (fp = familyMap, fend = fp + numFamilyNames; fp < fend; fp++) {
            Tcl_Obj *nameObjPtr,  *valueObjPtr;
            
            nameObjPtr = Tcl_NewStringObj(fp->alias, -1);
            valueObjPtr = Tcl_NewStringObj(fp->fontName, -1);
            Tcl_ObjSetVar2(interp, objv[2], nameObjPtr, valueObjPtr, 0);
        }
    } else {
        Tcl_Obj *listObjPtr;
        FamilyMap *fp, *fend;

        listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
        for (fp = familyMap, fend = fp + numFamilyNames; fp < fend; fp++) {
            Tcl_Obj *objPtr;
            
            objPtr = Tcl_NewStringObj(fp->alias, -1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
            objPtr = Tcl_NewStringObj(fp->fontName, -1);
            Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        }
        Tcl_SetObjResult(interp, listObjPtr);
    }
    return TCL_OK;
}


/*
 *---------------------------------------------------------------------------
 *
 * MetricsOp --
 *
 *     Loads an AFM file.
 *
 *      blt::afm metrics fontName ?option?
 *
 *---------------------------------------------------------------------------
 */
static int
MetricsOp(ClientData clientData, Tcl_Interp *interp, int objc, 
          Tcl_Obj *const *objv)
{
    Afm *afmPtr;
    Blt_Font font;
    Tcl_Obj *valueObjPtr, *objPtr, *listObjPtr;
    int linespace;
    
    font  = Blt_GetFontFromObj(interp, Tk_MainWindow(interp), objv[2]);
    if (font == NULL) {
        return TCL_ERROR;
    }
    afmPtr = AfmGetMetricsFromFont(font);
    if (afmPtr == NULL) {
        goto error;
    }
    if (objc == 4) {
        char c;
        const char *string;
        int length;

        string = Tcl_GetStringFromObj(objv[3], &length);
        c = 0;
        if (length > 1) {
            c = string[1];
        }
        if ((c == 'a') && (strcmp(string, "-ascender") == 0)) {
            valueObjPtr = Tcl_NewDoubleObj(Points(afmPtr, afmPtr->ascender));
        } else if ((c == 'd') && (strcmp(string, "-descender") == 0)) {
            valueObjPtr = Tcl_NewDoubleObj(Points(afmPtr, afmPtr->descender));
        } else if ((c == 'l') && (strcmp(string, "-linespace") == 0)) {
            linespace = afmPtr->ascender - afmPtr->descender;
            valueObjPtr = Tcl_NewDoubleObj(Points(afmPtr, linespace));
        } else {
            Tcl_AppendResult(interp, "bad option \"", string, "\""
                             " must be -ascender, -descender, or -linespace",
                             (char *)NULL);
            goto error;
        }
        Tcl_SetObjResult(interp, valueObjPtr);
        return TCL_OK;
    }                             
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    objPtr = Tcl_NewStringObj("-ascender", -1);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    valueObjPtr = Tcl_NewDoubleObj(Points(afmPtr, afmPtr->ascender));
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);

    objPtr = Tcl_NewStringObj("-descender", -1);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    valueObjPtr = Tcl_NewDoubleObj(Points(afmPtr, afmPtr->descender));
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);

    objPtr = Tcl_NewStringObj("-linespace", -1);
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
    linespace = afmPtr->ascender - afmPtr->descender;
    valueObjPtr = Tcl_NewDoubleObj(Points(afmPtr, linespace));
    Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);

    Tcl_SetObjResult(interp, listObjPtr);
    Blt_Font_Free(font);
    return TCL_OK;
 error:
    Blt_Font_Free(font);
    return TCL_ERROR;
}

/*
 *---------------------------------------------------------------------------
 *
 * LoadOp --
 *
 *     Loads an AFM file.
 *
 *      blt::afm load ?fileName ...?
 *
 *---------------------------------------------------------------------------
 */
static int
LoadOp(ClientData clientData, Tcl_Interp *interp, int objc, 
       Tcl_Obj *const *objv)
{
    Afm *afmPtr;

    afmPtr = AfmParseFile(interp, Tcl_GetString(objv[2]));
    if (afmPtr == NULL) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

static int
InfoOp(ClientData clientData, Tcl_Interp *interp, int objc, 
       Tcl_Obj *const *objv)
{
    Afm *afmPtr;
    const char *fileName;
    int i;
    Tcl_Obj *listObjPtr, *nameObjPtr, *valueObjPtr;

    fileName = Tcl_GetString(objv[2]);
    afmPtr = AfmParseFile(interp, fileName);
    if (afmPtr == NULL) {
        return TCL_ERROR;
    }
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    if (afmPtr->familyName != NULL) {
        nameObjPtr = Tcl_NewStringObj("familyName", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->familyName, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->fontName != NULL) {
        nameObjPtr = Tcl_NewStringObj("fontName", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->fontName, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->fullName != NULL) {
        nameObjPtr = Tcl_NewStringObj("fullName", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->fullName, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->version != NULL) {
        nameObjPtr = Tcl_NewStringObj("version", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->version, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->weight != NULL) {
        nameObjPtr = Tcl_NewStringObj("weight", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->weight, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->comment != NULL) {
        nameObjPtr = Tcl_NewStringObj("comment", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->comment, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->notice != NULL) {
        nameObjPtr = Tcl_NewStringObj("notice", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->notice, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->characterSet != NULL) {
        nameObjPtr = Tcl_NewStringObj("characterSet", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->characterSet, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    if (afmPtr->encodingScheme != NULL) {
        nameObjPtr = Tcl_NewStringObj("encodingScheme", -1);
        valueObjPtr = Tcl_NewStringObj(afmPtr->encodingScheme, -1);
        Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);
    }
    nameObjPtr = Tcl_NewStringObj("underlinePosition", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->underlinePosition);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("underlineThickness", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->underlineThickness);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("italicAngle", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->italicAngle);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("capHeight", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->capHeight);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("xHeight", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->xHeight);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("ascender", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->ascender);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("descender", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->descender);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("isFixedPitch", -1);
    valueObjPtr = Tcl_NewBooleanObj(afmPtr->isFixedPitch);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("isBaseFont", -1);
    valueObjPtr = Tcl_NewBooleanObj(afmPtr->isBaseFont);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("isCIDFont", -1);
    valueObjPtr = Tcl_NewBooleanObj(afmPtr->isCIDFont);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("isFixedV", -1);
    valueObjPtr = Tcl_NewBooleanObj(afmPtr->isFixedV);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("numCharMetrics", -1);
    valueObjPtr = Tcl_NewIntObj(afmPtr->numCharMetrics);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("numComposites", -1);
    valueObjPtr = Tcl_NewIntObj(afmPtr->numComposites);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("numDirection", -1);
    valueObjPtr = Tcl_NewIntObj(afmPtr->numDirection);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("numKernPairs", -1);
    valueObjPtr = Tcl_NewIntObj(afmPtr->numKernPairs);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("numTrackKern", -1);
    valueObjPtr = Tcl_NewIntObj(afmPtr->numTrackKern);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("escChar", -1);
    valueObjPtr = Tcl_NewIntObj(afmPtr->escChar);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("vVectorX", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->vVector.x);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("vVectorY", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->vVector.y);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("stdHW", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->stdHW);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    nameObjPtr = Tcl_NewStringObj("stdVW", -1);
    valueObjPtr = Tcl_NewDoubleObj(afmPtr->stdVW);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, valueObjPtr, 0);

    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    for (i = 0; i < 256; i++) {
        CharMetrics *cmPtr;
        Tcl_Obj *subListObjPtr, *objPtr;

        cmPtr = afmPtr->metrics + i;
        if ((cmPtr->index < 0) || (cmPtr->hasLigature)) {
            continue;
        }
        objPtr = Tcl_NewIntObj(cmPtr->index);
        Tcl_ListObjAppendElement(interp, listObjPtr, objPtr);
        subListObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);

        objPtr = Tcl_NewStringObj("index", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewIntObj(cmPtr->index);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        objPtr = Tcl_NewStringObj("x", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewIntObj(cmPtr->w.x);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        objPtr = Tcl_NewStringObj("y", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewIntObj(cmPtr->w.y);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        if (afmPtr->metrics[i].name[0] != '\0') {
#ifdef notdef
            int code;
            code = LookupSymbol(afmPtr, afmPtr->metrics[i].name);
            if (code != afmPtr->metrics[i].index) {
                fprintf(stderr, "index=%d, code=%d, name=%s\n", 
                        afmPtr->metrics[i].index, code, 
                        afmPtr->metrics[i].name);
            }
#endif
            objPtr = Tcl_NewStringObj("name", -1);
            Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
            objPtr = Tcl_NewStringObj(cmPtr->name, -1);
            Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        }
        objPtr = Tcl_NewStringObj("llx", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(cmPtr->bbox.llx);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        objPtr = Tcl_NewStringObj("lly", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(cmPtr->bbox.lly);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        objPtr = Tcl_NewStringObj("urx", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(cmPtr->bbox.urx);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        objPtr = Tcl_NewStringObj("ury", -1);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);
        objPtr = Tcl_NewDoubleObj(cmPtr->bbox.ury);
        Tcl_ListObjAppendElement(interp, subListObjPtr, objPtr);

        Tcl_ListObjAppendElement(interp, listObjPtr, subListObjPtr);
    }
    nameObjPtr = Tcl_NewStringObj("charMetrics", -1);
    Tcl_ObjSetVar2(interp, objv[3], nameObjPtr, listObjPtr, 0);
    AfmDestroy(afmPtr);
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * NamesOp --
 *
 *      Returns the names of the AFM fonts used.
 *
 *      blt::afm names ?pattern ...?
 *
 *---------------------------------------------------------------------------
 */
static int
NamesOp(ClientData clientData, Tcl_Interp *interp, int objc, 
         Tcl_Obj *const *objv)
{
    AfmCmdInterpData *dataPtr = clientData;
    Tcl_Obj *listObjPtr;
    
    listObjPtr = Tcl_NewListObj(0, (Tcl_Obj **)NULL);
    if (objc == 2) {
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;

        for (hPtr = Blt_FirstHashEntry(&dataPtr->fontTable, &iter);
             hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
            const char *fontName;
            
            fontName = Blt_GetHashKey(&dataPtr->fontTable, hPtr);
            Tcl_ListObjAppendElement(interp, listObjPtr,
                                     Tcl_NewStringObj(fontName, -1));
        }
    } else {
        Blt_HashEntry *hPtr;
        Blt_HashSearch iter;

        for (hPtr = Blt_FirstHashEntry(&dataPtr->fontTable, &iter); 
             hPtr != NULL; hPtr = Blt_NextHashEntry(&iter)) {
            const char *fontName;
            int i;

            for (i = 2; i < objc; i++) {
                const char *pattern;

                pattern = Tcl_GetString(objv[i]);
                fontName = Blt_GetHashKey(&dataPtr->fontTable, hPtr);
                if (Tcl_StringMatch(fontName, pattern)) {
                    Tcl_ListObjAppendElement(interp, listObjPtr,
                        Tcl_NewStringObj(fontName, -1));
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
 * PsNameOp --
 *
 *      Returns the PostScript name of the font family.
 *
 *      blt::afm psname familyName
 *
 *---------------------------------------------------------------------------
 */
static int
PsNameOp(ClientData clientData, Tcl_Interp *interp, int objc, 
         Tcl_Obj *const *objv)
{
    const char *familyName;
    
    familyName = Blt_Afm_GetPostscriptFamily(Tcl_GetString(objv[2]));
    if (familyName != NULL) {
        Tcl_SetStringObj(Tcl_GetObjResult(interp), familyName, -1);
    }
    return TCL_OK;
}

/*
 *---------------------------------------------------------------------------
 *
 * AfmCmd --
 *
 *      blt::afm actual fontName
 *      blt::afm fontmap ?arrayName?
 *      blt::afm measure fontName string
 *      blt::afm metrics fontName ?option?
 *      blt::afm names pattern
 *
 *---------------------------------------------------------------------------
 */
static Blt_OpSpec afmOps[] =
{
#ifdef notdef
    {"actual",      1, ActualOp,        3, 3,  "fontName",},
    {"isprinting",  1, IsPrintingOp,    2, 3,  "?state?",},
    {"measure",     3, MeasureOp,       4, 4,  "fontName string",},
#endif
    {"dump",        1, InfoOp,          4, 4, "fileName arrayName",},
    {"fontmap",     1, FontmapOp,       2, 3,  "?arrayName?",},
    {"load",        1, LoadOp,          3, 3, "fileName",},
    {"metrics",     3, MetricsOp,       3, 4,  "fontName ?option?",},
    {"names",       1, NamesOp,         2, 0,  "?pattern ...?",},
    {"psfamily",    1, PsNameOp,        3, 3,  "familyName",},
};

static int numAfmOps = sizeof(afmOps) / sizeof(Blt_OpSpec);

static int
AfmCmd(ClientData clientData, Tcl_Interp *interp, int objc, 
        Tcl_Obj *const *objv)
{
    Tcl_ObjCmdProc *proc;

    proc = Blt_GetOpFromObj(interp, numAfmOps, afmOps, BLT_OP_ARG1, 
        objc, objv, 0);
    if (proc == NULL) {
        return TCL_ERROR;
    }
    return (*proc) (clientData, interp, objc, objv);
}

/*
 *---------------------------------------------------------------------------
 *
 * AfmInterpDeleteProc --
 *
 *      This is called when the interpreter registering the "afm" command
 *      is deleted.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Removes the hash table managing all font names.
 *
 *---------------------------------------------------------------------------
 */
/* ARGSUSED */
static void
AfmInterpDeleteProc(ClientData clientData, Tcl_Interp *interp)
{
    AfmCmdInterpData *dataPtr = clientData;

    /* All table instances should already have been destroyed when their
     * respective TCL commands were deleted. */
    DestroyAfmObjects(dataPtr);
    Blt_DeleteHashTable(&dataPtr->fontTable);
    Tcl_DeleteAssocData(interp, AFM_THREAD_KEY);
    Blt_Free(dataPtr);
}

/*
 *
 * GetAfmCmdInterpData --
 *
 */
static AfmCmdInterpData *
GetAfmCmdInterpData(Tcl_Interp *interp)
{
    AfmCmdInterpData *dataPtr;
    Tcl_InterpDeleteProc *proc;

    dataPtr = (AfmCmdInterpData *)
        Tcl_GetAssocData(interp, AFM_THREAD_KEY, &proc);
    if (dataPtr == NULL) {
        dataPtr = Blt_AssertCalloc(1, sizeof(AfmCmdInterpData));
        dataPtr->interp = interp;
        dataPtr->scale = PICA_TO_PS_DEVICE;
        Tcl_SetAssocData(interp, AFM_THREAD_KEY, AfmInterpDeleteProc, 
                dataPtr);
        Blt_InitHashTable(&dataPtr->fontTable, BLT_STRING_KEYS);
    }
    return dataPtr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_AfmCmdInitProc --
 *
 *      This procedure is invoked to initialize the "afm" command.
 *
 * Results:
 *      None.
 *
 * Side Effects:
 *      Creates the new command and adds a new entry into a global Tcl
 *      associative array.
 *
 *---------------------------------------------------------------------------
 */
int
Blt_AfmCmdInitProc(Tcl_Interp *interp)
{
    static Blt_CmdSpec cmdSpec = { "afm", AfmCmd, };

    cmdSpec.clientData = GetAfmCmdInterpData(interp);
    if (Blt_InitCmd(interp, "::blt", &cmdSpec) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_OK;
}
