#ifndef _UAPI_LINUX_MEM_LAYOUT_H
#define _UAPI_LINUX_MEM_LAYOUT_H

#include <linux/types.h>

struct mem_layout
{
  __u64 stack_start;
  __u64 heap_start;
  __u64 mmap_start;
  __u64 text_start;
};
#endif // _UAPI_LINUX_MEM_LAYOUT_H
