#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include <linux/uaccess.h>
#include <uapi/linux/mem_layout.h>

SYSCALL_DEFINE1(get_mem_layout, struct mem_layout __user *, out)
{
  struct mm_struct *mm = current->mm;
  if (!mm)
    return -EINVAL;
  struct mem_layout l;
  mmap_read_lock(mm);
  l.stack_start = mm->start_stack;
  l.heap_start  = mm->start_brk;
  l.mmap_start  = mm->mmap_base;
  l.text_start  = mm->start_code;
  mmap_read_unlock(mm);
  if (copy_to_user(out, &l, sizeof(l)))
    return -EFAULT;
  return 0;
}
