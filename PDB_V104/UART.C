/*  UART.C  -  4/02/03
|=========================================================================
|
|  UART.C  - Uart routines for eZ80F91 BOOT routine
|
|  Routines in this module:
|   INIT_UART()  -  initialize serial debug channel
|   if_getchar()  - return serial character (if available)
|   if_getkey()  - check if character is ready without ECHO
|   _getkey() - low level get character (no echo)
|   CHK_BRK()  -  check for ESC character from keyboard
|   gets() - input string
|   clear_screen()  -  clear debug terminal screen
|   PUTCH() - send char to terminal
|   WAIT_TX()  -  wait until TX buffer is empty
|   GETUPPERCHAR()  -  return next char from keyboard in uppercase
|
|  *** Uart 1 Routines ***
|   INIT_UART1()  -  initialize serial debug channel
|   if_getkey1()  - check if character is ready without ECHO
|   _getkey1() - low level get character (no echo)
|   LOW_PUTC1()  -  low level PUTC for IRQ mode
|   UART1_ISR()  -   UART1 interrupt service routine
|
|  These routines are setup to work in conjunction with the
|  Zilog library routines:
|    getchar()
|    printf()
|    scanf()
|    etc...
|
|  Notes:
|    putch() and getch() must be included here, otherwise linker will
|    drag in versions from library, along with whole UART drivers.
|
|=========================================================================
*/

#include <eZ80.h>
#include <ctype.h>       // isprint()
#include <stdio.h>       // printf...
#include "boot.h"

#define UART_C
#include "uart.h"     // global defines
#undef  UART_C



/*** Local Defines ***/
#define UART0_BPS             57600
#define UART0_DATA_BITS       8
#define UART0_PARITY          0
#define UART0_STOP_BITS       1
void interrupt uart0_isr(void);

#define UART1_ENB             0      // 1=enable UART1 routines
#if UART1_ENB
  #define UART1_BPS             57600
  #define UART1_DATA_BITS       8
  #define UART1_PARITY          0
  #define UART1_STOP_BITS       1
  void interrupt uart1_isr(void);
#endif

#define LCTL_DLAB            (unsigned char)0x80
#define LSR_THRE             (unsigned char)0x20
#define LSR_DR               (unsigned char)0x01
#define IER_TIE              (unsigned char)0x02  /* 1=TX Int enabled */
#define IER_RIE              (unsigned char)0x01  /* 1=RX Int enabled */
#define IIR_INTBIT           (unsigned char)0x01  /* 1=Interrupt active */
#define UART0_IVECT   0x70
#define UART1_IVECT   0x74


#define LF                   '\n'
#define CR                   '\r'

extern long SysClkFreq;

/*
|-------------------------------------------------------------------------
|   INIT_UART()  -  initialize serial debug channel
|--------------------------------------------------------------------------
*/
void init_uart(void)
{

    unsigned short int i;
    unsigned short brg;

    /*** Init UART0 for normal Host Comm ***/
    UART0_IER = 0x00;     /* disable interrupts during init */

    brg = SysClkFreq/(16 * UART0_BPS);

    /* Setup I/O ports - No handshake lines used */
    PD_ALT2 = 0x03;    /* PD0=TXD0, PD0=RXD1 */
    PD_ALT1 = 0x00;
    PD_DDR = 0xFF;     /* all inputs  */
    PD_DR = 0x00;

    UART0_LCTL |= LCTL_DLAB;   /* Enable access to Divisor Register */
    UART0_BRG_L = (brg & (unsigned short)0x00FF);
    UART0_BRG_H = (brg & (unsigned short)0xFF00) >> (unsigned short)8;
    UART0_LCTL &= ~LCTL_DLAB;

    UART0_LCTL = ((UART0_DATA_BITS-5)&3) | (((UART0_STOP_BITS-1)&1)<<2) | ((UART0_PARITY&3)<<3);
    UART0_MCTL = 0x00;  /* normal modes */
#if ACCLAIM_PLUS // new CHIP eZ80AccaimPlus!  See: TN0052 app note
    UART0_FCTL = 0x06;  /* disable FIFO, Enable TX, RX */
#else    // original CPU chip
    UART0_FCTL = 0x00;  /* disable FIFO */
#endif
    tx0_in = 0;       // FIFO head pointer
    tx0_out = 0;      // FIFO tail pointer (empty)
    tx0_busy = 0;
//    portb_img &= ~PB4_BLIP;  /* blip on */
//    PB_DR = portb_img;
    rx0_in = 0;       // FIFO head pointer
    rx0_out = 0;      // FIFO tail pointer (empty)

    /* set UART interrupt vector */
    set_vector( UART0_IVECT, uart0_isr );
    i = UART0_IIR;   /* read to clear possible pending interrupts */
    i = UART0_LSR;   /* clear possible status */
    i = UART0_RBR;   /* clear possible RX data */

    UART0_IER = IER_RIE; /* RX interrupts (TX int enabled when sending) */


}




/*
|--------------------------------------------------------------
|  _getkey() - low level get character (no echo)
|
|  return next character - wait if needed
|--------------------------------------------------------------
*/
char _getkey (void)
{
    char c;

    while(rx0_in == rx0_out){};  /* wait for character ready */
    c = rx0_buf[rx0_out];
    rx0_out = (rx0_out + 1) & (RX_BUF_LEN-1);
    return(c);
}


/*
|--------------------------------------------------------------
|  if_getchar()  - return serial character (if available)
|
|  return next character if available, otherwise
|  return NULL (0);
|--------------------------------------------------------------
*/
#if 0   /* not currently used */
char if_getchar(void)
{
    char c;

    if(rx0_in != rx0_out)
        c = getchar();   /* with echo */
    else
        c = 0;  /* none ready */
    return(c);
}
#endif

/*
|--------------------------------------------------------------
|  if_getkey()  - check if character is ready without ECHO
|
|  return next character if available, otherwise
|  return NULL (0);
|  Note: This routine is not suitable for binary data
|  transfers which could received a data value of 0x00.
|--------------------------------------------------------------
*/
char if_getkey(void)
{
    char c;

    if(rx0_in != rx0_out)
        c = _getkey();   /* no echo */
    else
        c = 0;  /* none ready */
    return(c);
}


/*
|  dummy getch() is needed if scanf() or derivatives are used, otherwise
|  non-supported UART routines will be linked in.
*/
int getch(void)
{
    return(_getkey());
}
 
/*
|-----------------------------------------------------------
|   CHK_BRK()  -  check for ESC character from keyboard
|-----------------------------------------------------------
*/
char chk_brk(void)
{
    if(if_getkey() == ESC)
        return(1);
    else
        return(0);    
}
/*
|--------------------------------------------------------------
|  gets() - input string
|
|  This routine replaces the standard library version of gets().
|  This version will abort on any <ESC> or <Cntrl-C> key and
|  will leave an <ESC> character in the first string position.
|  Otherwise it works the same as the normal gets().
|
|--------------------------------------------------------------
*/
char *gets(char *s)
{
    char c;
    char *ps;

    ps = s;   /* mark beginning of string */
    while(1){
        c = _getkey();  /* no echo */
#if 1
        if(c == '\r'){
            putch('\n');   /* also echo's '\r' */
            break;
        }
#else
        if(c == '\n'){
            putch(c);
            break;
        }
#endif
        else if(c == ESC){  /* abort on <ESC> */
            s = ps;  /* dump any char's so far */
            *s++ = ESC;
            break;
        }
        else if(c == CNTL_C){
            s = ps;
            *s++ = ESC;
            break;
        }
        else if(c == '\b'){  /* BKSP */
            if(s > ps){  /* any char in string? */
                putch('\b');
                putch(' ');
                putch('\b');
                s--;
            }
            else{   /* return with just <BKSP> in buffer */
                s = ps;
                *s++ = c;
                break;
            }
        }
        else if((s-ps) >= 80) {   /* stop when full */
            break;
        }
        else{
            *s++ = c;
            putch(c);  /* echo */
        }
    }
    *s = '\0';
    if((c == ESC)||(c == CNTL_C))
        return(0);
    else
        return(s);
}


/*
|-------------------------------------------------------------------------
|   clear_screen()  -  clear debug terminal screen
|--------------------------------------------------------------------------
*/
#if 0  // not currently used
void clear_screen(void)
{

#if 0
    if((BYTE)config[CFG_DB_TERM_TYPE] == 1){    /* VT52 terminal (Hyperterminal) */
        putch(ESC);
        putch('H');  /* home */
        putch(ESC);
        putch('J');  /* clr screen */
    }
    else{    /* TV910/920 terminal (XTALK) */
        putch(26);   /* ^Z = home & clr screen */
    }
#else  /* Hardcoded terminal type */

    // TV910/920  terminal (XTALK)
    //  putch(26);   /* ^Z = home & clr screen */

    // VT52 terminal (Hyperterminal)
    putch(ESC);
    putch('H');  /* home */
    putch(ESC);
    putch('J');  /* clr screen */
#endif
}
#endif


/*
|-------------------------------------------------------------------------
|  PUTCH() - send char to terminal
|     expands '\n' into CR LF
|--------------------------------------------------------------------------
*/
int putch (int c)  {

    if (c == '\n')
        low_putc('\r');
    low_putc(c);
    return (c);

}


/*
|--------------------------------------------------------------------
|   LOW_PUTC()  -  low level PUTC for IRQ mode
|--------------------------------------------------------------------
*/
void low_putc(char c)
{
    if(tx0_busy){
        // if buffer is full then wait for room
        while((tx0_in+1 & (TX_BUF_LEN-1)) == tx0_out){};

        // push into FIFO
        tx0_buf[tx0_in] = c;
        tx0_in = (tx0_in+1) & (TX_BUF_LEN-1);
    }
    else{
        /* if empty then send directly (will get interrupt when done) */
        tx0_busy = 1;
//        portb_img |= PB4_BLIP;  /* blip on */
//        PB_DR = portb_img;
        UART0_THR = c;
        UART0_IER = IER_TIE+IER_RIE; /* Enable TX interrupts */
    }
}

/*
|--------------------------------------------------------------------
|   UART0_ISR()  -   UART0 interrupt service routine
|
|   This routine is executed either at the completion of
|   a TX operation or when a new character is received.
|
|   For TX interrupts, send next character from FIFO, if available.
|   For RX interrupts, grab character and store in FIFO.
|
|--------------------------------------------------------------------
*/
void interrupt uart0_isr(void)
{
    WORD  temp;
    BYTE  iir;


    while(1) {  /* service all interrupts pending */
//        portb_img |= PB7_BLIP;  /* BLIP */
//        PB_DR = portb_img;

        /* Get Interrupt ID reg to see who is calling */
        iir = UART0_IIR;
        if(iir & IIR_INTBIT)  /* any interrupts active? */
            break;  /* no - were done */

        switch(iir & 0x0E){  /* Interrupt Status Code */
            case 0x02:    /* TX Buffer Empty */
                /* Do we have more characters to send? */
                if(tx0_in != tx0_out){  /* not empty */
                    UART0_THR = tx0_buf[tx0_out];
                    tx0_out = (tx0_out + 1) & (TX_BUF_LEN-1);
                    tx0_busy = 1;
//                    portb_img |= PB4_BLIP;  /* blip on */
//                    PB_DR = portb_img;
                    UART0_IER = IER_TIE+IER_RIE; /* Enable TX interrupts */
                }
                else{  /* nothing more to send */
                    tx0_busy = 0;
//                    portb_img &= ~PB4_BLIP;  /* blip on */
//                    PB_DR = portb_img;
                    UART0_IER = IER_RIE; /* Disable TX interrupts */
                }
                break;

            case 0x04:    /* RX Data Ready */
                // push new character into FIFO
                rx0_buf[rx0_in] = UART0_RBR;

                // Advance buffer (unless already full)
                temp = (rx0_in+1) & (RX_BUF_LEN-1);
                if(temp != rx0_out)  /* equal means full */
                    rx0_in = temp;
                break;

            /* these interrupts are not currenlty used */
            case 0x00:    /* Modem Status */
            case 0x06:    /* RX Line Status */
            case 0x0A:    /* TX Complete */
            case 0x0C:    /* RX Timeout */
            default:
                break;
        }
//        portb_img &= ~PB7_BLIP;  /* BLIP */
//        PB_DR = portb_img;
    }
//    portb_img &= ~PB7_BLIP;  /* BLIP */
//    PB_DR = portb_img;
}

/*
|--------------------------------------------------------------------
|   WAIT_TX()  -  wait until TX buffer is empty
|
|   This routine will wait until all characters in the
|   transmit buffer have been sent, then return.
|--------------------------------------------------------------------
*/
void wait_tx(void){
    delay(5);     /* starting delay to allow tx_busy to get settled */
    while(tx0_busy){};  /* wait for message to send. */
}

/*
|--------------------------------------------------------------------
|   GETUPPERCHAR()  -  return next char from keyboard in uppercase
|--------------------------------------------------------------------
*/
char getupperchar(void)
{
    return(toupper(getchar()));
}


/*--------------------------------------------------------------------*/
/****************  UART1 Routines *************************************/
/*--------------------------------------------------------------------*/
#if UART1_ENB

/*
|-------------------------------------------------------------------------
|   INIT_UART1()  -  initialize serial debug channel
|--------------------------------------------------------------------------
*/
void init_uart1(void)
{

    unsigned short int i;
    unsigned short brg;

    /*** Init UART1 for Pendant Comm ***/
    UART1_IER = 0x00;     /* disable interrupts during init */

    brg = SysClkFreq/(16 * UART1_BPS);

    /* Setup I/O ports - No handshake lines used */
    PC_ALT2 = 0x03;    /* PC0=TXD0, PC0=RXD1 */
    PC_ALT1 = 0x00;
    PC_DDR = 0xFF;     /* all inputs  */
    PC_DR = 0x00;

    UART1_LCTL |= LCTL_DLAB;   /* Enable access to Divisor Register */
    UART1_BRG_L = (brg & (unsigned short)0x00FF);
    UART1_BRG_H = (brg & (unsigned short)0xFF00) >> (unsigned short)8;
    UART1_LCTL &= ~LCTL_DLAB;

    UART1_LCTL = ((UART1_DATA_BITS-5)&3) | (((UART1_STOP_BITS-1)&1)<<2) | ((UART1_PARITY&3)<<3);
    UART1_MCTL = 0x00;  /* normal modes */
#if ACCLAIM_PLUS // new CHIP eZ80AccaimPlus!  See: TN0052 app note*
    UART1_FCTL = 0x06;  /* disable FIFO, Enable TX, RX */
#else    // original CPU chip
    UART1_FCTL = 0x00;  /* disable FIFO */
#endif

    tx1_in = 0;       // FIFO head pointer
    tx1_out = 0;      // FIFO tail pointer (empty)
    tx1_busy = 0;
    rx1_in = 0;       // FIFO head pointer
    rx1_out = 0;      // FIFO tail pointer (empty)

    /* set UART interrupt vector */
    set_vector( UART1_IVECT, uart1_isr );
    i = UART1_IIR;   /* read to clear possible pending interrupts */
    i = UART1_LSR;   /* clear possible status */
    i = UART1_RBR;   /* clear possible RX data */

    UART1_IER = IER_RIE; /* RX interrupts (TX int enabled when sending) */

}

/*
|--------------------------------------------------------------
|  if_getkey1()  - check if character is ready without ECHO
|
|  return next character if available, otherwise
|  return NULL (0);
|  Note: This routine is not suitable for binary data
|  transfers which could received a data value of 0x00.
|--------------------------------------------------------------
*/
char if_getkey1(void)
{
    char c;

    if(rx1_in != rx1_out)
        c = _getkey1();   /* no echo */
    else
        c = 0;  /* none ready */
    return(c);
}

/*
|--------------------------------------------------------------
|  _getkey1() - low level get character (no echo)
|
|  return next character - wait if needed
|--------------------------------------------------------------
*/
char _getkey1 (void)
{
    char c;

    while(rx1_in == rx1_out){};  /* wait for character ready */
    c = rx1_buf[rx1_out];
    rx1_out = (rx1_out + 1) & (RX_BUF_LEN-1);
    return(c);
}



/*
|--------------------------------------------------------------------
|   LOW_PUTC1()  -  low level PUTC for IRQ mode
|--------------------------------------------------------------------
*/
void low_putc1(char c)
{
    if(tx1_busy){
        // if buffer is full then wait for room
        while((tx1_in+1 & (TX_BUF_LEN-1)) == tx1_out){};

        // push into FIFO
        tx1_buf[tx1_in] = c;
        tx1_in = (tx1_in+1) & (TX_BUF_LEN-1);
    }
    else{
        /* if empty then send directly (will get interrupt when done) */
        tx1_busy = 1;
//        portb_img |= PB4_BLIP;  /* blip on */
//        PB_DR = portb_img;
        UART1_THR = c;
        UART1_IER = IER_TIE+IER_RIE; /* Enable TX interrupts */
    }
}


/*
|--------------------------------------------------------------------
|   UART1_ISR()  -   UART1 interrupt service routine
|
|   This routine is executed either at the completion of
|   a TX operation or when a new character is received.
|
|   For TX interrupts, send next character from FIFO, if available.
|   For RX interrupts, grab character and store in FIFO.
|
|--------------------------------------------------------------------
*/
void interrupt uart1_isr(void)
{
    WORD  temp;
    BYTE  iir;


    while(1) {  /* service all interrupts pending */
//        portb_img |= PB7_BLIP;  /* BLIP */
//        PB_DR = portb_img;

        /* Get Interrupt ID reg to see who is calling */
        iir = UART1_IIR;
        if(iir & IIR_INTBIT)  /* any interrupts active? */
            break;  /* no - were done */

        switch(iir & 0x0E){  /* Interrupt Status Code */
            case 0x02:    /* TX Buffer Empty */
                /* Do we have more characters to send? */
                if(tx1_in != tx1_out){  /* not empty */
                    UART1_THR = tx1_buf[tx1_out];
                    tx1_out = (tx1_out + 1) & (TX_BUF_LEN-1);
                    tx1_busy = 1;
//                    portb_img |= PB4_BLIP;  /* blip on */
//                    PB_DR = portb_img;
                    UART1_IER = IER_TIE+IER_RIE; /* Enable TX interrupts */
                }
                else{  /* nothing more to send */
                    tx1_busy = 0;
//                    portb_img &= ~PB4_BLIP;  /* blip on */
//                    PB_DR = portb_img;
                    UART1_IER = IER_RIE; /* Disable TX interrupts */
                }
                break;

            case 0x04:    /* RX Data Ready */
                // push new character into FIFO
                rx1_buf[rx1_in] = UART1_RBR;

                // Advance buffer (unless already full)
                temp = (rx1_in+1) & (RX_BUF_LEN-1);
                if(temp != rx1_out)  /* equal means full */
                    rx1_in = temp;
                break;

            /* these interrupts are not currenlty used */
            case 0x00:    /* Modem Status */
            case 0x06:    /* RX Line Status */
            case 0x0A:    /* TX Complete */
            case 0x0C:    /* RX Timeout */
            default:
                break;
        }
//        portb_img &= ~PB7_BLIP;  /* BLIP */
//        PB_DR = portb_img;
    }
//    portb_img &= ~PB7_BLIP;  /* BLIP */
//    PB_DR = portb_img;
}
#endif  // if UART1_ENB


/* end uart.c */
