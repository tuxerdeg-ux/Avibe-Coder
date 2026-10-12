/*
 *  $VER: Release.c $Revision$ (12-Oct-2026)
 *
 *  This file is part of avibe.
 *
 *  (C) Copyright 2026 Christian Foltin
 *      All rights reserved
 *
 * $Id$
 *
 * $Log$
 *
 *
 */


#include <exec/exec.h>
#include <proto/exec.h>
#include <dos/dos.h>
#include <avibe_version.h>
#include <proto/avibe.h>
#include <stdarg.h>

/****** avibe/main/Release ******************************************
*
*   NAME
*      Release -- Description
*
*   SYNOPSIS
*      ULONG Release(void);
*
*   FUNCTION
*
*   INPUTS
*
*   RESULT
*       The result ...
*
*   EXAMPLE
*
*   NOTES
*
*   BUGS
*
*   SEE ALSO
*
*****************************************************************************
*
*/

ULONG _avibe_Release(struct AvibeIFace *Self)
{
    /* Write me. Really, I dare you! */
    ((struct ExecIFace *)((*(struct ExecBase **)4)->MainInterface))->DebugPrintF(
		"Function avibe::Release not implemented\n");
    return (ULONG)0;

}
