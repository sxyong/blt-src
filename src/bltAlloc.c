/* -*- mode: c; c-basic-offset: 4; indent-tabs-mode: nil -*- */
/*
 * bltAlloc.c --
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
x *   WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 *   OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 *   IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#define BUILD_BLT_TCL_PROCS 1
#include "bltInt.h"
#include "tclIntDecls.h"

#ifdef HAVE_STDLIB_H
  #include <stdlib.h>
#endif /* HAVE_STDLIB_H */

#ifdef HAVE_STRING_H
  #include <string.h>
#endif /* HAVE_STRING_H */

#ifdef HAVE_MALLOC_H
  #include <malloc.h>
#endif /* HAVE_MALLOC_H */

#ifdef HAVE_MEMORY_H
  #include <memory.h>
#endif /* HAVE_MEMORY_H */

#ifndef WIN32
  #if (_TCL_VERSION < _VERSION(8,1,0)) 
    #if !HAVE_DECL_FREE
       BLT_EXTERN void free (void *);
    #endif
  #endif /* < 8.1.0 */
#endif /* WIN32 */

void *
Blt_Malloc(size_t size) 
{
    return malloc(size);
}

void
Blt_Free(const void *mem)
{
    free((void *)mem);
}

void *
Blt_Realloc(void *ptr, size_t size)
{
    return realloc(ptr, size);
}

void *
Blt_Calloc(size_t numElem, size_t elemSize)
{
    void *ptr;
    size_t size;

    size = numElem * elemSize;
    ptr = Blt_Malloc(size);
    if (ptr != NULL) {
        memset(ptr, 0, size);
    }
    return ptr;
}

void *
Blt_MallocAbortOnError(size_t size, const char *fileName, int lineNum) 
{
    void *ptr;

    ptr = Blt_Malloc(size);
    if (ptr == NULL) {
        Blt_Warn("line %d of %s: can't allocate %lu bytes of memory\n", 
                lineNum, fileName, (unsigned long)size);
        abort();
    }
    return ptr;
}

void *
Blt_CallocAbortOnError(size_t numElem, size_t elemSize, const char *fileName, 
                       int lineNum)
{
    void *ptr;
    size_t size;

    size = numElem * elemSize;
    ptr = Blt_Malloc(size);
    if (ptr == NULL) {
        Blt_Warn("line %d of %s: can't allocate %lu item(s) of "
                 "size %lu each\n", lineNum, fileName, (unsigned long)numElem, 
                (unsigned long)elemSize);
        abort();
    }
    memset(ptr, 0, size);
    return ptr;
}

void *
Blt_ReallocAbortOnError(void *ptr, size_t size, const char *fileName, 
                       int lineNum)
{
    void *ptr2;

    ptr2 = Blt_Realloc(ptr, size);
    if (ptr2 == NULL) {
        Blt_Warn("line %d of %s: can't reallocate array or size %lu bytes\n", 
                lineNum, fileName, (unsigned long)size);
        abort();
    }
    return ptr2;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Strndup --
 *
 *      Create a copy of the string of length size from heap storage.
 *
 * Results:
 *      Returns a pointer to the need string copy.
 *
 *---------------------------------------------------------------------------
 */
const char *
Blt_Strndup(const char *string, size_t size)
{
    char *ptr;

    ptr = Blt_Malloc((size + 1) * sizeof(char));
    if (ptr != NULL) {
        strncpy(ptr, string, size);
        ptr[size] = '\0';
    }
    return ptr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_Strdup --
 *
 *      Create a copy of the string from heap storage.
 *
 * Results:
 *      Returns a pointer to the need string copy.
 *
 *---------------------------------------------------------------------------
 */
const char *
Blt_Strdup(const char *string)
{
    size_t size;
    char *ptr;

    size = strlen(string) + 1;
    ptr = Blt_Malloc(size * sizeof(char));
    if (ptr != NULL) {
        strcpy(ptr, string);
    }
    return ptr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_StrdupAbortOnError --
 *
 *      Create a copy of the string from heap storage.
 *
 * Results:
 *      Returns a pointer to the need string copy.
 *
 *---------------------------------------------------------------------------
 */
const char *
Blt_StrdupAbortOnError(const char *string, const char *fileName, int lineNum)
{
    size_t size;
    char *ptr;

    size = strlen(string) + 1;
    ptr = Blt_Malloc(size * sizeof(char));
    if (ptr == NULL) {
        Blt_Warn("line %d of %s: can't allocate string of %lu bytes\n",
                lineNum, fileName, (unsigned long)size);
        abort();
    }
    strcpy(ptr, string);
    return ptr;
}

/*
 *---------------------------------------------------------------------------
 *
 * Blt_StrndupAbortOnError --
 *
 *      Create a copy of the string from heap storage.
 *
 * Results:
 *      Returns a pointer to the need string copy.
 *
 *---------------------------------------------------------------------------
 */
const char *
Blt_StrndupAbortOnError(const char *string, size_t size, const char *fileName,
                        int lineNum)
{
    char *ptr;

    ptr = Blt_Malloc((size + 1) * sizeof(char));
    if (ptr == NULL) {
        Blt_Warn("line %d of %s: can't allocate string of %lu bytes\n",
                lineNum, fileName, (unsigned long)size);
        abort();
    }
    strncpy(ptr, string, size);
    ptr[size] = '\0';
    return ptr;
}

