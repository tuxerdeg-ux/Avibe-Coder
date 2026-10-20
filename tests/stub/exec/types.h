/* Minimale Typen fuer Tests auf dem Entwicklungsrechner. */
#ifndef STUB_EXEC_TYPES_H
#define STUB_EXEC_TYPES_H
#include <stddef.h>
#include <stdint.h>
#define EXEC_TYPES_H
typedef uint8_t UBYTE;
typedef int32_t LONG;
typedef uint32_t ULONG;
typedef uint16_t UWORD;
typedef int BOOL;
typedef char *STRPTR;
typedef const char *CONST_STRPTR;
#define TRUE 1
#define FALSE 0
#endif
