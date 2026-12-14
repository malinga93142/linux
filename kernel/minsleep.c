#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/spinlock.h>


static DEFINE_SPINLOCK(lock);
static struct task_struct *sleeper;


SYSCALL_DEFINE0(minimal_sleep)
{
  long ret = 0;
  spin_lock(&lock);

  if (sleeper)
  {
    spin_unlock(&lock);
    return -EBUSY;
  }
  sleeper = current;
  for (;;)
  {
    set_current_state(TASK_INTERRUPTIBLE);
    if (sleeper != current) // when sleeping thread is not current thread sched by scheduler
    {
      break;
    }
    if (signal_pending(sleeper))
    {
      sleeper = NULL;
      ret = -ERESTARTSYS;
      break;
    }
    spin_unlock(&lock);
    schedule();
    spin_lock(&lock);
  }
  __set_current_state(TASK_RUNNING);
  spin_unlock(&lock);
  return ret;
}

SYSCALL_DEFINE0(minimal_wake)
{
  long ret = -ESRCH;
  spin_lock(&lock);
  if (sleeper)
  {
    wake_up_process(sleeper);
    sleeper = NULL;
    ret = 0;
  }
  spin_unlock(&lock);
  return ret;
}
