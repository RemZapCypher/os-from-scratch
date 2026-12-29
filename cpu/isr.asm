extern isr_handler
global isr_table

%macro ISR_NOERR 1
isr%1:
  push dword 0
  push dword %1
  jmp isr_common
%endmacro
%macro ISR_ERR 1
isr%1:
  push dword %1
  jmp isr_common
%endmacro

section .text
%assign i 0
%rep 48
  %if i = 8 || (i >= 10 && i <= 14) || i = 17 || i = 21 || i = 29 || i = 30
    ISR_ERR i
  %else
    ISR_NOERR i
  %endif
  %assign i i+1
%endrep

isr_common:
  pusha
  xor eax, eax
  mov ax, ds
  push eax
  mov ax, 0x10
  mov ds, ax
  mov es, ax
  cld
  push esp
  call isr_handler
  add esp, 4
  pop eax
  mov ds, ax
  mov es, ax
  popa
  add esp, 8
  iret

section .rodata
isr_table:
%assign i 0
%rep 48
    dd isr%+i
  %assign i i+1
%endrep
