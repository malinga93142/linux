#ifndef _UAPI_LINUX_MDBG_H
#define _UAPI_LINUX_MDBG_H


#define MDBG_TRACEME 0
#define MDBG_PEEK    1
#define MDBG_POKE    2
#define MDBG_GETREGS 3
#define MDBG_SETRIP  4
#define MDBG_CONT    5
#define MDBG_STEP    6

#include <linux/types.h>


struct mdbg_regs
{
  __u64 rip, rsp, rbp, rflags;
  __u64 rax, rbx, rcx, rdx, rsi, rdi;
  __u64 r8, r9, r10, r11, r12, r13, r14, r15;
};

#endif // _UAPI_LINUX_MDBG_H
