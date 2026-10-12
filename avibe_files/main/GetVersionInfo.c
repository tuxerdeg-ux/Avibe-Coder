/*
 *  $VER: GetVersionInfo.c $Revision$ (12-Oct-2026)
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

/****** avibe/main/GetVersionInfo ******************************************
*
*   NAME
*      GetVersionInfo -- Description
*
*   SYNOPSIS
*      BOOL GetVersionInfo(struct AvibeVersionInfo * info, ULONG structSize);
*
*   FUNCTION
*
*   INPUTS
*       info -
*       structSize -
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

BOOL _avibe_GetVersionInfo(struct AvibeIFace *Self,
       struct AvibeVersionInfo * info,
       ULONG structSize)
{
    /* Write me. Really, I dare you! */
    ((struct ExecIFace *)((*(struct ExecBase **)4)->MainInterface))->DebugPrintF(
		"Function avibe::GetVersionInfo not implemented\n");
    return (BOOL)0;

}
