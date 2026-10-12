/*
 *  $VER: Obtain.c $Revision$ (12-Oct-2026)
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

/****** avibe/main/Obtain ******************************************
*
*   NAME
*      Obtain -- Description
*
*   SYNOPSIS
*      ULONG Obtain(void);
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

ULONG _avibe_Obtain(struct AvibeIFace *Self)
{
    /* Write me. Really, I dare you! */
    ((struct ExecIFace *)((*(struct ExecBase **)4)->MainInterface))->DebugPrintF(
		"Function avibe::Obtain not implemented\n");
    return (ULONG)0;

}
