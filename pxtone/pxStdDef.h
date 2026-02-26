#pragma once

#define pxINCLUDE_OGGVORBIS 1
#define pxINCLUDE_PT4i      1

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#ifdef  pxINCLUDE_OGGVORBIS
    #pragma comment( lib, "libogg"        )
    #pragma comment( lib, "libvorbis"     )
    #pragma comment( lib, "libvorbisfile" )
#endif

typedef unsigned char      u8 ;
typedef   signed char      s8 ;
typedef unsigned short     u16;
typedef   signed short     s16;
#ifdef _WIN32
typedef unsigned long      u32;
typedef   signed long      s32;
#else
typedef unsigned int       u32;
typedef   signed int       s32;
#endif
typedef float              f32;
typedef double             f64;
typedef int                b32;

#define _false               0
#define _true                1
#define MAX_S8BIT          127
#define MAX_S16BIT       32767
#define _DEFAULT_CH_NUM      2
#define _DEFAULT_SPS     44100
#define _DEFAULT_BPS        16

typedef struct
{
    s32  x;
    s32  y;
}
pxPOINT;
