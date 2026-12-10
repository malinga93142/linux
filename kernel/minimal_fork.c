#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/signal.h>

SYSCALL_DEFINE0(minimal_fork)
{
	 struct kernel_clone_args args = {
	 	 .exit_signal = SIGCHLD,
	 };
	 return kernel_clone(&args);
}
