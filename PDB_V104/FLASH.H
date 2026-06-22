/*
|-----------------------------------------
|   FLASH.H - defines for FLASH.C
|-----------------------------------------
*/

// *** Global Values ***
// Values defined here are owned by FLASH.C module and
// are "extern" to other modules.
//
#ifdef  FLASH_C
  #define   _EXTRN_          // inside FLASH.C
#else
  #define   _EXTRN_  extern  // all other modules
#endif


//
//  External flash is configured as a 512Kbyte block from 0x100000 to 0x17FFFF.  
//  Note: AT49BV162 device is actually 2Megx8, but only 512K is currently used.
//


#define AT_FLASH_BASE      0x100000          // Start of external FLASH code area
#define AT_FLASH_END       0x17FFFF          // End of FLASH code area
#define AT_FLASH_CHKSUM_L  (FLASH_END-1)     // Location of LOW checksum byte
#define AT_FLASH_CHKSUM_H  (FLASH_END)       // Locationof HIGH checksum byte


/* AT49BV161A command Codes */
#define FLASH_CODE_AA       0xAA
#define FLASH_CODE_55       0x55
#define ID_IN_CODE_90       0x90
#define ID_OUT_CODE_F0      0xF0


#define CMD_READ_ARRAY      0x00F0
#define CMD_UNLOCK1         0x00AA
#define CMD_UNLOCK2         0x0055
#define CMD_ERASE_SETUP     0x0080
#define CMD_ERASE_CONFIRM   0x0030
#define CMD_PROGRAM         0x00A0
#define CMD_UNLOCK_BYPASS   0x0020


#define AT49BV162_MASK_BITS  (0xFF0000)   //ignore lower address bits during cmd operations.

#define BIT_ERASE_DONE      (( UINT8 ) 0x80)
#define BIT_RDY_MASK        (( UINT8 ) 0x80)
#define BIT_PROGRAM_ERROR   (( UINT8 ) 0x20)
#define BIT_TIMEOUT         0x80000000 /* our flag */

#define FLASH_IO3           ((UINT8 ) 0x08)
#define FLASH_IO5           ((UINT8 ) 0x20)

#define READY    1
#define ERR      2
#define TMO      4

#define ATM_ID_BV162A     0xC0    /* AT49BV162A */
#define ATM_ID_BV162AT    0xC2    /* AT49BV162AT */
#define ATMEL_MAN_CODE    0x1F    

_EXTRN_  WORD at_lock_key;         /* 0xAA55=unlocked, else locked */
_EXTRN_  BYTE at_flash_cksum_ok;   /* 1=checksum OK */
_EXTRN_  BYTE at_flash_found;        /* 1=external AT flash app found */

/* Info Page Usage */
/*** All locations are application specific, except cksum ***/
#define   INFO_CKSUM               510    //CHSUM, len=2



/*** Function Prototypes ***/
void AT_flash_init(void);
void AT_flash_menu(void);
void AT_flash_show_id(void);
void AT_flash_erase(void);
void AT_flash_write(UINT24 addr, BYTE val);
BYTE AT_flash_unlocked(void);
BYTE AT_flash_unlock(void);
BYTE AT_flash_lock(void);
BYTE AT_flash_verify_cksum(void);
void AT_flash_set_cksum(void);
BYTE AT_flash_chk(void);
void AT_flash_run_app(void);


#undef  _EXTRN_

/* end INFO.H */


