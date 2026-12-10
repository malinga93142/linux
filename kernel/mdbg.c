#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/sched/task_stack.h>
#include <linux/sched/mm.h>
#include <linux/sched/coredump.h>
#include <linux/sched/exec_state.h>
#include <linux/mm.h>
#include <linux/uaccess.h>
#include <linux/mdbg.h>
#include <asm/processor-flags.h>

#define MDBG_F_TRACED 1
#define MDBG_F_EXEC   2

static bool is_my_child(struct task_struct *p)
{
	 bool ok;
	 rcu_read_lock();
	 ok = same_thread_group(rcu_dereference(p->real_parent), current);
	 rcu_read_unlock();
	 return ok;
}

static bool is_dumpable(struct task_struct *p)
{
// 	 struct mm_struct *mm = get_task_mm(p);
// 	 bool ok;
// 
// 	 if (!mm)
// 	   return false;
// 	 ok = get_dumpable(mm) == TASK_DUMPABLE_OWNER;
// 	 mmput(mm);
// 	 return ok;
  return task_exec_state_get_dumpable(p) == TASK_DUMPABLE_OWNER;
}

static int check_target(struct task_struct *p)
{
	 if (!is_my_child(p) || !is_dumpable(p))
	   return -EPERM;
	 if (!wait_task_inactive(p, TASK_STOPPED))
	   return -EBUSY;
	 return 0;
}

static struct task_struct *get_stopped(pid_t pid)
{
	 struct task_struct *p = find_get_task_by_vpid(pid);
	 int err;

	 if (!p)
	   return ERR_PTR(-ESRCH);
	 err = check_target(p);
	 if (err)
	 {
	 	 put_task_struct(p);
	 	 return ERR_PTR(err);
	 }
	 return p;
}


static long mdbg_traceme(void)
{
  current->mdbg = MDBG_F_TRACED | MDBG_F_EXEC;
  return 0;
}

static long mdbg_peek(struct task_struct *p, unsigned long addr,
  unsigned long __user *out)
{
  unsigned long word;
	 if (access_process_vm(p, addr, &word, sizeof(word), FOLL_FORCE)
	     != sizeof (word))
	 {
	 	 return -EIO;
	 }
	 return put_user(word, out);
}


static long mdbg_poke(struct task_struct *p, unsigned long addr, unsigned long word)
{
	 if (access_process_vm(p, addr, &word, sizeof(word), FOLL_FORCE | FOLL_WRITE)
	     != sizeof (word))
	 {
	 	 return -EIO;
	 }
	 return 0;
}

static void fill_regs(struct mdbg_regs *r, const struct pt_regs *s)
{
	 *r = (struct mdbg_regs){
	 	.rip = s->ip, .rsp = s->sp, .rbp = s->bp, .rflags = s->flags,
	 	.rax = s->ax, .rbx = s->bx, .rcx = s->cx, .rdx = s->dx,
	 	.rsi = s->si, .rdi = s->di,
	 	.r8  = s->r8, .r9  = s->r9, .r10 = s->r10, .r11 = s->r11,
	 	.r12 = s->r12,.r13 = s->r13,.r14 = s->r14, .r15 = s->r15,
	 };
}

static long mdbg_getregs(struct task_struct *p, struct mdbg_regs __user *out)
{
	 struct mdbg_regs r;
	 fill_regs(&r, task_pt_regs(p));
	 return copy_to_user(out, &r, sizeof(r)) ? -EFAULT: 0;
}

static long mdbg_setrip(struct task_struct *p, unsigned long rip)
{
	 task_pt_regs(p)->ip = rip;
	 return 0;
}

static long mdbg_cont(struct task_struct *p)
{
	 return send_sig(SIGCONT, p, 0);
}


static long mdbg_step(struct task_struct *p)
{
	 task_pt_regs(p)->flags |= X86_EFLAGS_TF;
	 return mdbg_cont(p);
}


static long mdbg_on_target(long request, struct task_struct *p,
  unsigned long addr, unsigned long data)
{
  switch(request)
  {
    case MDBG_PEEK:
      return mdbg_peek(p, addr, (unsigned long __user*)data);
    case MDBG_POKE:
      return mdbg_poke(p, addr, data);
    case MDBG_GETREGS:
      return mdbg_getregs(p, (struct mdbg_regs __user *)data);
    case MDBG_SETRIP:
      return mdbg_setrip(p, data);
    case MDBG_CONT:
      return mdbg_cont(p);
    case MDBG_STEP:
      return mdbg_step(p);
    default:
      return -EINVAL;
  }
}


SYSCALL_DEFINE4(mdbg, long, request, pid_t, pid,
  unsigned long, addr, unsigned long, data)
{
	 struct task_struct *p;
	 long ret;

	 if (request == MDBG_TRACEME)
	   return mdbg_traceme();
	 p = get_stopped(pid);
	 if (IS_ERR(p))
	   return PTR_ERR(p);
	 ret = mdbg_on_target(request, p, addr, data);
	 put_task_struct(p);
	 return ret;
}
