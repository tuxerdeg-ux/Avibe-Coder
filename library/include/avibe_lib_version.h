#ifndef AVIBE_LIB_VERSION_H
#define AVIBE_LIB_VERSION_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

/*
 * Public version information for Avibe Coder.
 * All version numbers are independent.
 */
#define AVIBE_API_MAJOR 1
#define AVIBE_API_MINOR 2
#define AVIBE_ABI_VERSION 1

struct AvibeVersionInfo
{
    ULONG avi_StructSize;

    ULONG avi_LibraryVersion;
    ULONG avi_LibraryRevision;

    ULONG avi_APIMajor;
    ULONG avi_APIMinor;

    CONST_STRPTR avi_InterfaceName;
    ULONG avi_InterfaceVersion;

    ULONG avi_ABIVersion;

    CONST_STRPTR avi_LibraryName;
    CONST_STRPTR avi_VersionString;
    CONST_STRPTR avi_Copyright;
};

#endif /* AVIBE_LIB_VERSION_H */
