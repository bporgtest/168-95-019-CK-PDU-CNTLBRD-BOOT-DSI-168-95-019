/*  UART.H   -  include file for UART.C  */



//  *** Global Values ***
//  These values are owned by UART.C module and
//  are "extern" to other modules.
//
#ifdef UART_C
  #define  _EXTRN_            // inside UART.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

#define  ACCLAIM_PLUS   1     // 0=Old CPU chip, 1=New CPU Chip

/*** Global string buffer generally useful with UART routines ***/
#define  SBUFLEN    80
_EXTRN_ char sbuf[SBUFLEN];


/* UART buffers for interrupt routines */
#define  TX_BUF_LEN   256      /* size of TX buffer - must be power of 2 */
#define  RX_BUF_LEN   512      /* size of RX buffer - must be power of 2 */
_EXTRN_ volatile char  tx0_buf[TX_BUF_LEN];
_EXTRN_ volatile char  rx0_buf[RX_BUF_LEN];
_EXTRN_ volatile WORD  rx0_in, rx0_out;   /* head, tail ptrs to buffer */
_EXTRN_ volatile WORD  tx0_in, tx0_out;   /* head, tail ptrs to buffer */
_EXTRN_ volatile BYTE  tx0_busy;         /* 1=TX currently busy */

/* Uart 1 values */
_EXTRN_ volatile char  tx1_buf[TX_BUF_LEN];
_EXTRN_ volatile char  rx1_buf[RX_BUF_LEN];
_EXTRN_ volatile WORD  rx1_in, rx1_out;   /* head, tail ptrs to buffer */
_EXTRN_ volatile WORD  tx1_in, tx1_out;   /* head, tail ptrs to buffer */
_EXTRN_ volatile BYTE  tx1_busy;         /* 1=TX currently busy */


//  *** Function Prototypes ***
void init_uart(void);
int putchar (int c);
void clear_screen(void);
char *gets(char *s);
// int  getchar(void);
char _getkey(void);
char if_getchar(void);
char if_getkey(void);
void wait_tx(void);
int putch (int c);
void low_putc(char c);
char getupperchar(void);


void init_uart1(void);
char if_getkey1(void);
char _getkey1(void);
void low_putc1(char c);
char chk_brk(void);

//   *** Useful Defines ***
#define  ESC      0x1B
#define  CNTL_A   ('A' - 0x40)
#define  CNTL_C   ('C' - 0x40)
#define  CNTL_R   ('R' - 0x40)
#define  CNTL_S   ('S' - 0x40)
#define  CNTL_X   ('X' - 0x40)


#undef _EXTRN_
