#ifndef _UAPI_LINUX_MBOX_H
#define _UAPI_LINUX_MBOX_H
/*
 * @author Malinga RK
 */
#include <linux/types.h>

#define MBOX_MSG_MAX 128

struct msg_box
{
  __s32 sender;
  __u32 len;
  char data[MBOX_MSG_MAX];
};
#endif // _UAPI_LINUX_MBOX_H
