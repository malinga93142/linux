#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/mbox.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/wait.h>


#define SLOTS 8

static struct msg_box ring[SLOTS];

/* head: next write, tail: next read */
static unsigned int head, tail;

static DEFINE_MUTEX(lock);

static DECLARE_WAIT_QUEUE_HEAD(readers);
static DECLARE_WAIT_QUEUE_HEAD(writers);


SYSCALL_DEFINE2(mbox_send, const char __user *, buf, size_t, len)
{
  struct msg_box m = {};

  if (len > MBOX_MSG_MAX)
  {
    return -EMSGSIZE;
  }

  if (copy_from_user(m.data, buf, len))
  {
    return -EFAULT;
  }

  m.len = len;
  m.sender = task_tgid_vnr(current);

  if (mutex_lock_interruptible(&lock))
  {
    return -ERESTARTSYS;
  }
  
  while (head - tail == SLOTS)
  {
    // full
    mutex_unlock(&lock);

    if (wait_event_interruptible(
       writers,
       READ_ONCE(head) - READ_ONCE(tail) < SLOTS
       ))
    {
      return -ERESTARTSYS;
    }
    
    if (mutex_lock_interruptible(&lock))
    {
      return -ERESTARTSYS;
    }
  }

  ring[ head % SLOTS ] = m;

  WRITE_ONCE(head, head + 1);

  mutex_unlock(&lock);
  wake_up_interruptible(&readers);
  return 0;
}

SYSCALL_DEFINE1(mbox_recv, struct msg_box __user *, out)
{
  if (mutex_lock_interruptible(&lock))
  {
    return -ERESTARTSYS;
  }

  while (head == tail)
  {
    mutex_unlock(&lock);

    if (wait_event_interruptible(
       readers,
       READ_ONCE(head) != READ_ONCE(tail)
       ))
    {
      return -ERESTARTSYS;
    }
    if (mutex_lock_interruptible(&lock))
    {
      return -ERESTARTSYS;
    }
  }
  if (copy_to_user(out, &ring[tail % SLOTS], sizeof (*out)))
  {
    // release lock before returning.
    mutex_unlock(&lock);
    return -EFAULT;
  }
  WRITE_ONCE(tail, tail + 1);
  mutex_unlock(&lock);
  wake_up_interruptible(&writers);
  return 0;
}
