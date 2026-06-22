/*
|==============================================================================
|  INFO.C  - INFO Page routines for BOOT
|
|  Config Menu Routines.  These routines provide a mechanism for
|  non-volatile storage and control of configuration items.
|  They implement a non-volatile memory system using the internal
|  512 Byte FLASH memory information page on the Zilog eZ80F91 processor.
|
|  These routines support run time reading and writting of these locations,
|  as well as utility routines to load defaults, low level editor and
|  a high level interactive configuration manager.
|
|  The 512 bytes of FLASH memory in the eZ80F91 device's
|  information page is used for this storage.
|
|  Routines in this module:
|    NV_INIT()  -  Initialize NV system
|    NV_BLK_READ()  -  Read Block of NV bytes into array
|    NV_SAVE()  -  Save nv_data[] array into FLASH memory
|    NV_ERASE()  -  erase INFO Page 
|    NV_CHK()  -  verify CKSUM matches
|    X_NV_CMD()  -  NV Utility menu shell command
|    NV_CMD_SETUP()  -  add NV Utility CMD to shell menu
|    NV_CFG_ENTER()  -  interactive entry of CONFIG parameters
|    NV_FMT_VAL()  -  format value for printing according to format type
|    NV_STORE_VAL()  -  store value to RAM and nv_data[]
|    NV_CFG_INIT()  -  initialize CFG RAM parameters from NV RAM
|    NV_CFG_DEF_LOAD()  -  Load Defaults into NV RAM
|    MAC2STR - format MAC address into printable string 
|    MASK2STR - format subnet MASK into printable string 
|    SHW_BOOT_CFG -  show PDU Boot Config parameters
|==============================================================================
*/

#include <eZ80.h>
#include <stdio.h>       // printf...
#include <ctype.h>       // isprint()
#include "boot.h"
#include "uart.h"    

#define INFO_C
#include "info.h"     // global defines
#undef  INFO_C


/*
|--------------------------------------------------
|    INFO_MENU() -  INFO Page command menu
|--------------------------------------------------
*/
void info_menu(void)
{
    char c;
    WORD addr;
    WORD wtemp;
    int itemp;
    int stat;
    BYTE update_flag;

    /* Setup FLASH registers and copy data into RAM */
    info_init();

    printf("\nINFO Page Cmds,  1=Edit, 2=Erase, 3=Chksum, 4=ZeroFill: ");
    c = getchar();  /* get character (if available) */
    if(c == (char)'1'){   /* interactive Edit */
        addr = 0;
        update_flag = 0;
        while(1){
            printf("\nEnter INFO Page Addr (0..%d): ", INFO_SIZE-1);
            gets(sbuf);
            if(sbuf[0] == ESC){
                printf(" <esc>\n");   
                break;
            }
            stat = sscanf(sbuf, "%u", &wtemp);
            if(stat == 1){
                addr = wtemp;
                if(addr > INFO_SIZE)
                    addr = INFO_SIZE-1;
            }
            while(1){
                itemp = info_data[addr];
                printf("INFO addr:%3d data:% 4d [%02Xh] ",
                    addr, itemp, itemp);

                /* allow entry in any format */
                gets(sbuf);
                if(sbuf[0] == ESC){
                    printf(" <esc>\n");   
                    break;
                }
                else if(sbuf[0] == '\b'){
                    if(addr > 0)
                        addr--;
                    else
                        addr = INFO_SIZE-1;
                    printf("\n");
                }
                else{
                    stat = sscanf(sbuf, "%i", &itemp);
                    if(stat == 1){
                        if(itemp > 255)
                            itemp = 255;
                        else if(itemp < 0)
                            itemp = 0;
                        info_data[addr] = (BYTE)itemp;
                        update_flag = 1;
                    }
                    else {   /* '\n' */
                        addr++;
                        if(addr > INFO_SIZE-1)
                            addr = 0;
                    }
                }
            }
        }
        if(update_flag){
            info_save();
        }
    }
    else if(c == (char)'2'){  /* Erase */
        printf("\nOK to Erase entire INFO Page (Y/N)? ");
        c = getupperchar();
        if(c == 'Y'){
            info_erase();  
        }
    }
    else if(c == (char)'3'){   /* Checksum */
        if(info_chk() == 0){  /* BAD checksum? */
            printf("\nWrite new checksum (Y/N)?");
            c = getupperchar();
            if(c == 'Y')
                info_save();
        }
    }
    else if(c == (char)'4'){
        printf("\nOK to ZERO entire INFO array (Y/N)? ");
        c = getupperchar();
        if(c == 'Y'){
            for(addr=0; addr<INFO_SIZE-2; addr++){
                printf("\nZeroing INFO Array...");
                for(addr=0; addr<INFO_SIZE; addr++)
                    info_data[addr] = 0;
                info_save();  /* copy to FLASH sector */
            }
        }
    }
    /* else do nothing */
    printf("\n");
}



/*
|----------------------------------------------------------------
|   INFO_INIT()  -  Initialize INFO data
|
|   This routine must be called once at system startup to
|   read the FLASH info page block and copy to RAM variables.
|----------------------------------------------------------------
*/
void info_init(void){

    /* Setup FLASH control registers */
    FLASH_KEY = 0xB6;
    FLASH_KEY = 0x49;
    FLASH_PROT = 0xFF;  /* Enable write/erase protection on all blocks */

    FLASH_KEY = 0xB6;
    FLASH_KEY = 0x49;
    FLASH_FDIV = 0xFF;  /* flash divisor setup for 50Mhz clock */

    FLASH_IRQ = 0x00;   /* disable interrupts */
    FLASH_PGCTL = 0x00;  /* no erase cmds */

    /* Copy Flash Inforamtion page to shadow RAM */
    info_blk_read(0, INFO_SIZE, info_data);

    /* verify checksum */
    info_chk();
}


/*
|----------------------------------------------------------------
|   INFO_BLK_READ()  -  Read Block of INFO bytes into array
|----------------------------------------------------------------
*/
void info_blk_read(
    WORD addr,    /* INFO addr 0..511 */
    WORD nbytes,  /* Number of bytes to read 0..512 */
    BYTE *buf     /* Ptr to buffer to store data */
    )
{

    FLASH_PAGE = 0x80;  /* Select Info Page */
    FLASH_ROW = (addr >> 8) & 0x01;
    FLASH_COL = addr & 0x00FF;

    while(nbytes){
        *buf++ = FLASH_DATA;   /* FLASH addr registers auto-increment each read */
        nbytes--;
    }
}

/*
|----------------------------------------------------------------
|   INFO_SAVE()  -  Save info_data[] array into INFO FLASH memory
|----------------------------------------------------------------
*/
void info_save(void)
{
    BYTE *mptr;
    WORD addr;
    BYTE btemp;
    WORD  cksum;

    FLASH_KEY = 0xB6;
    FLASH_KEY = 0x49;
    FLASH_PROT = 0x00;  /* unprotect all blocks */

    FLASH_PAGE = 0x80;  /* Select Info Page */
    FLASH_ROW = 0x00;
    FLASH_COL = 0x00;   /* start at location 0, will autoincrement each write */

    btemp = FLASH_IRQ;
//    dev_printf(dev, "\nFLASH_IRQ: %02X", (int)btemp);

    /* Calculate new CHKSUM - store in last two bytes */
    cksum = 0;
    mptr = info_data;
    for(addr=0; addr<510; addr++)
        cksum += *mptr++;
    info_data[510] = cksum & 0x00FF;
    info_data[511] = (cksum >> 8);
    info_cksum_ok = 1;

    DI();   /* ensure interrupts are OFF during flashing */
    FLASH_PGCTL = 0x02;   /* Erase entire Info Page */
    mptr = info_data;
//    PB_DR = portb_img | 0x80;  /* BLIP PB7 high */
    FLASH_PGCTL = 0x00;  /* Disable ROW Program mode */
    for(addr=0; addr<512; addr++)
        FLASH_DATA = *mptr++;
//    PB_DR = portb_img;   /* BLIP PB7 low */
    btemp = FLASH_IRQ;
    EI();  /* OK for interrupts again */

    FLASH_PROT = 0xFF;  /* Re-Enable write/erase protection on all blocks */

    if(btemp != 0x20)  /* 0x20 stat means DONE, no errors */
        printf("\nINFO Save Error: FLASH_IRQ: %02X", (int)btemp);
    printf("\nINFO_Save Complete. Cksum: %04Xh", cksum);
}

/*
|----------------------------------------------------------------
|   INFO_ERASE()  -  erase INFO Page 
|----------------------------------------------------------------
*/
void info_erase(void)
{
    FLASH_KEY = 0xB6;
    FLASH_KEY = 0x49;
    FLASH_PROT = 0x00;  /* unprotect all blocks */

    FLASH_PAGE = 0x80;  /* Select Info Page */
    FLASH_ROW = 0x00;
    FLASH_COL = 0x00;   /* start at location 0, will autoincrement each write */

    FLASH_PGCTL = 0x02;   /* Erase entire Info Page */
    FLASH_PROT = 0xFF;  /* Re-Enable write/erase protection on all blocks */

    /* copy values into nv_data[] array */
    info_blk_read(0, INFO_SIZE, info_data);
    printf("\nINFO Page Erase Complete. ");
}



/*
|----------------------------------------------------------------
|   INFO_CHK()  -  verify CKSUM matches
|----------------------------------------------------------------
*/
BYTE info_chk(void)
{
    WORD wtemp;
    WORD addr;

    wtemp = 0;
    for(addr=0; addr<INFO_SIZE-2;addr++)
        wtemp += info_data[addr];
    info_cksum = wtemp;  /* store in global */
    wtemp = info_data[INFO_SIZE-2] | (((WORD)info_data[INFO_SIZE-1])<<8);
    printf("\nINFO Checksum: %04Xh", info_cksum);
    if(info_cksum != wtemp){
        info_cksum_ok = 0;
        printf(" BAD - should be:%04Xh\n", wtemp);
    }
    else{
        info_cksum_ok = 1;
        printf(" OK\n");
    }
    return(info_cksum_ok);
}




