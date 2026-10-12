#ifndef PROTO_AVIBE_H
#define PROTO_AVIBE_H

/*
**	$Id$
**	Includes Release 50.1
**
**	Prototype/inline/pragma header file combo
**
**	(C) Copyright 2003-2005 Amiga, Inc.
**	    All Rights Reserved
*/

#ifndef AVIBE_VERSION_H
#include <avibe_version.h>
#endif

/****************************************************************************/

#ifndef __NOLIBBASE__
 #ifndef __USE_BASETYPE__
  extern struct Library * AvibeBase;
 #else
  extern struct Library * AvibeBase;
 #endif /* __USE_BASETYPE__ */
#endif /* __NOLIBBASE__ */

/****************************************************************************/

#ifdef __amigaos4__
 #include <interfaces/avibe.h>
 #ifdef __USE_INLINE__
  #include <inline4/avibe.h>
 #endif /* __USE_INLINE__ */
 #ifndef CLIB_AVIBE_PROTOS_H
  #define CLIB_AVIBE_PROTOS_H 1
 #endif /* CLIB_AVIBE_PROTOS_H */
 #ifndef __NOGLOBALIFACE__
  extern struct AvibeIFace *IAvibe;
 #endif /* __NOGLOBALIFACE__ */
#else /* __amigaos4__ */
 #ifndef CLIB_AVIBE_PROTOS_H
  #include <clib/avibe_protos.h>
 #endif /* CLIB_AVIBE_PROTOS_H */
 #if defined(__GNUC__)
  #ifndef __PPC__
   #include <inline/avibe.h>
  #else
   #include <ppcinline/avibe.h>
  #endif /* __PPC__ */
 #elif defined(__VBCC__)
  #ifndef __PPC__
   #include <inline/avibe_protos.h>
  #endif /* __PPC__ */
 #else
  #include <pragmas/avibe_pragmas.h>
 #endif /* __GNUC__ */
#endif /* __amigaos4__ */

/****************************************************************************/

#endif /* PROTO_AVIBE_H */
