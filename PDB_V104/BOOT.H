/*
|=============================================================
|   BOOT.H   -   Defines for BOOT
|
|=============================================================
*/

/* Standard includes */
#include <eZ80.h>          /* registers etc */
#include <defines.h>       /* standard data types etc */


#define TRUE         1
#define FALSE        0

/* 24-bit integer types to go along with others in basetypes.h */
typedef unsigned int   UINT24;
typedef signed int     INT24;


/*  Version numbers follow form of:  x.yy 
 |      x = major version:  0..9
 |      y = minor version: 00..99
 */
#define Version_Name   "PDU_BOOT_Loader"
#define Version_Major  0x01
#define Version_Minor  0x04
#define Version_Year     8    /* base year 2000 */
#define Version_Month    4    /* April */
#define Version_Day      4


// *** Common Defines **

#if !defined(min)
  #define MAX(a,b) (((a) > (b)) ? (a) : (b))
  #define MIN(a,b) (((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
#endif


#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif

/*** Memory PEEK and POKE macros ***/
#define  peekb(addr)     (*(BYTE *)addr)
#define  peekw(addr)     (*(WORD *)addr)
#define  pokeb(addr, val)    (*(BYTE *)addr = val)
#define  pokew(addr, val)    (*(WORD *)addr = val)

//  *** Global Values ***
//  These values are owned by TM.C module and
//  are "extern" to other modules.
//
#if defined(BOOT_C)
  #define  _EXTRN_            // inside CAMP.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

/*** add global values here ***/
_EXTRN_ BYTE porta_img;  /* current image of Port B outputs */
  #define  PA0_RSW0_N            0x01     //PA0  in: Rotatary Select Switch, bit 0
  #define  PA1_RSW1_N            0x02     //PA1  in: Rotatary Select Switch, bit 1
  #define  PA2_RSW2_N            0x04     //PA2  in: Rotatary Select Switch, bit 2
  #define  PA3_RSW3_N            0x08     //PA3  in: Rotatary Select Switch, bit 3
  #define  PA4_BLINK_LED_N       0x10     //PA4 out: BLINK LED, 0=on 
  #define  PA5_COMM_LED_N        0x20     //PA5 out: COMM LED, 0=on 
  #define  PA6_ST1_LED_N         0x40     //PA6 out: ST1 LED, 0=on
  #define  PA7_ST2_LED_N         0x80     //PA7 out: ST2 LED, 0=on


/*** prototypes for routines in VECTORS24.ASM ***/
extern void set_vector(unsigned short vector,void (*hndlr)(void));

void delay(int dly);
void clr_load_cnt(void);

#undef _EXTRN_       

/* end BOOT.H */
