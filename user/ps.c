#include "kernel/pinfo.h"
#include "kernel/types.h"
#include "user/user.h"

static char *
state_name(int state)
{
  switch (state) {
  case 1:
    return "USED";
  case 2:
    return "SLEEPING";
  case 3:
    return "RUNNABLE";
  case 4:
    return "RUNNING";
  case 5:
    return "ZOMBIE";
  default:
    return "UNUSED";
  }
}

int
main(void)
{
  struct pinfo entries[64];
  int count = getprocs(entries, 64);

  if (count < 0) {
    printf("ps: getprocs failed\n");
    exit(1);
  }

  printf("PID PPID STATE SIZE NAME QUEUE WAIT BURST CONF\n");
  for (int i = 0; i < count; i++) {
    printf("%d %d %s %d %s %d %d %d %d\n",
           entries[i].pid, entries[i].ppid,
           state_name(entries[i].state), (int)entries[i].sz,
           entries[i].name, entries[i].queue, entries[i].wait_ticks,
           entries[i].burst_time, entries[i].confidence);
  }
  exit(0);
}
