/*
 * Avibe Coder - Version API
 * Copyright 2026 Christian Foltin
 */

#include <exec/types.h>
#include <interfaces/avibe.h>
#include <avibe_lib_version.h>

#define AVIBE_LIBRARY_VERSION   1
#define AVIBE_LIBRARY_REVISION  0
#define AVIBE_INTERFACE_VERSION 1

static const char avibe_VersionString[] =
    "avibe.library 1.0\n"
    "Copyright 2026 Christian Foltin";

static const char avibe_Copyright[] =
    "Copyright 2026 Christian Foltin";

ULONG _avibe_GetVersion(struct AvibeIFace *Self)
{
    (void)Self;
    return AVIBE_LIBRARY_VERSION;
}

CONST_STRPTR _avibe_GetVersionString(struct AvibeIFace *Self)
{
    (void)Self;
    return avibe_VersionString;
}

BOOL _avibe_GetVersionInfo(struct AvibeIFace *Self,
                           struct AvibeVersionInfo *info,
                           ULONG structSize)
{
    (void)Self;

    if (info == NULL)
        return FALSE;

    if (structSize < sizeof(struct AvibeVersionInfo))
        return FALSE;

    info->avi_StructSize = sizeof(struct AvibeVersionInfo);
    info->avi_LibraryVersion = AVIBE_LIBRARY_VERSION;
    info->avi_LibraryRevision = AVIBE_LIBRARY_REVISION;
    info->avi_APIMajor = AVIBE_API_MAJOR;
    info->avi_APIMinor = AVIBE_API_MINOR;
    info->avi_InterfaceName = "main";
    info->avi_InterfaceVersion = AVIBE_INTERFACE_VERSION;
    info->avi_ABIVersion = AVIBE_ABI_VERSION;
    info->avi_LibraryName = "avibe.library";
    info->avi_VersionString = avibe_VersionString;
    info->avi_Copyright = avibe_Copyright;

    return TRUE;
}
