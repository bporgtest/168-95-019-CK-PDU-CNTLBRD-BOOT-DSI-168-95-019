/*
|-----------------------------------------
|   INFO.H - defines for INFO.C
|-----------------------------------------
*/

// *** Global Values ***
// Values defined here are owned by INFO.C module and
// are "extern" to other modules.
//
#ifdef  INFO_C
  #define   _EXTRN_          // inside INFO.C
#else
  #define   _EXTRN_  extern  // all other modules
#endif

/* Total size of INFO block.
|  eZ80F91 has 512 byte information page in FLASH memory.
*/
#define   INFO_SIZE    512

/*  Shadow RAM array.   NV data is first copied to here, then
|   edited in RAM.  Finally entire block is written back to
|   FLASH.   Note: Flash must be written in 256 byte blocks.
*/
_EXTRN_  BYTE info_data[INFO_SIZE];
_EXTRN_  WORD info_cksum;        /* calculated checksum */
_EXTRN_  BYTE info_cksum_ok;     /* checksum status: 0=bad, 1=OK */


/* Info Page Usage */
/*** All locations are application specific, except cksum ***/
#define   INFO_CKSUM               510    //CHSUM, len=2



/*** Function Prototypes ***/

void info_menu(void);
void info_init(void);
void info_blk_read(
    WORD addr,    /* NV addr 0..511 */
    WORD nbytes,  /* Number of bytes to read 0..512 */
    BYTE *buf     /* Ptr to buffer to store data */
    );
void info_save(void);
void info_erase(void);
BYTE info_chk(void);
#undef  _EXTRN_

/* end INFO.H */


