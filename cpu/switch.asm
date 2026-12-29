section .text
global switch_context

switch_context:
  mov eax, [esp+4]
  mov edx, [esp+8]
  push ebp
  push ebx
  push esi
  push edi
  mov [eax],esp
  mov esp, edx
  pop edi
  pop esi
  pop ebx
  pop ebp
  ret

extern task_exit
global task_trampoline
task_trampoline:
  sti
  call ebx
  call task_exit
