/*
 * Linker script for 32Blit C Applications
 * UPDATED FOR NEW ENGINE MEMORY MAP - VERSION 2
 * Builds a relocatable ELF targeted at 0x90000000 (QSPI Flash)
 */

ENTRY(game_header)

_Min_Heap_Size = 0x1000;  /* 4KB */
_Min_Stack_Size = 0x1000; /* 4KB */

MEMORY
{
  DTCMRAM (xrw)       : ORIGIN = 0x2000A000, LENGTH = 64K
  AXI_RAM_DATA (xrw)  : ORIGIN = 0x24000000, LENGTH = 362K
  AXI_RAM_LTDC (rw)   : ORIGIN = 0x2405A800, LENGTH = 150K
  AXI_RAM_FB (rw)     : ORIGIN = 0x3000FC00, LENGTH = 225K
  RAM_D2 (xrw)        : ORIGIN = 0x30000000, LENGTH = 63K
  FLASH (rx)          : ORIGIN = 0x90000000, LENGTH = 32768K
}

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    
    /* The 32Blit game header must be at the very beginning of the bin */
    KEEP(*(.game_header))
    
    *(.text)           
    *(.text*)          
    *(.glue_7)         
    *(.glue_7t)        
    
    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .got :
  {
    . = ALIGN(4);
    _gotstart = .;
    *(.got*)
    _gotend = .;
  } > FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
    _etext_rodata = .;
  } >FLASH

  .ARM.extab   : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >AXI_RAM_DATA AT> FLASH
  
  _flash_end = LOADADDR(.data) + SIZEOF(.data);

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >AXI_RAM_DATA

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >AXI_RAM_DATA

  /* Map the game's framebuffer to the engine's physical BACK BUFFER address */
  .fb (NOLOAD):
  {
    . = ALIGN(4);
    __fb_start = .;
    . = . + (320 * 240 * 2);
    __fb_end = .;
  } >AXI_RAM_FB

}
