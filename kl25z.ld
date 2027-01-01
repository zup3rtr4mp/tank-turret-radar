ENTRY(Reset_Handler)
MEMORY
{
  VECTORS (rx)  : ORIGIN = 0x00000000, LENGTH = 0x400
  CONFIG  (rx)  : ORIGIN = 0x00000400, LENGTH = 0x10
  FLASH   (rx)  : ORIGIN = 0x00000410, LENGTH = 128K - 0x410
  RAM     (rwx) : ORIGIN = 0x1FFFF000, LENGTH = 16K
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS
{
  .isr_vector : { KEEP(*(.isr_vector)) } > VECTORS
  .flash_config : { KEEP(*(.flash_config)) } > CONFIG
  .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
  .ARM.exidx : { *(.ARM.exidx*) } > FLASH
  _sidata = LOADADDR(.data);
  .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
  .bss (NOLOAD) : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
}
