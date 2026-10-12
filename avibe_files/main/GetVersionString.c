/*
 *  $VER: GetVersionString.c $Revision$ (12-Oct-2026)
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

/****** avibe/main/GetVersionString ******************************************
*
*   NAME
*      GetVersionString -- Description
*
*   SYNOPSIS
*      CONST_STRPTR GetVersionString(void);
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

CONST_STRPTR _avibe_GetVersionString(struct AvibeIFace *Self)
{
    /* Write me. Really, I dare you! */
    ((struct ExecIFace *)((*(struct ExecBase **)4)->MainInterface))->DebugPrintF(
		"Function avibe::GetVersionString not implemented\n");
    return (CONST_STRPTR)0;

}
