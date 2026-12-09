// cfstest: checks that CFS shares the CPU in proportion to the weights.
//
// Several CPU-bound children with different nice values count in a loop for
// the same time (DURATION ticks). The counters should be roughly in the ratio
// of the weights (nice 0 : nice 5 : nice 10 = 1024 : 335 : 110, i.e. about
// 3.06 : 1 between neighbours).
//
// Run it with one CPU, once per scheduler:
//   make clean; make qemu SCHEDULER=CFS CPUS=1
//   make clean; make qemu SCHEDULER=RR  CPUS=1

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define DURATION 200 // ticks every child spends counting

static int nices[] = {0, 5, 10};

int
main(void)
{
  int n = sizeof(nices) / sizeof(nices[0]);

  for (int i = 0; i < n; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("cfstest: fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      if (setnice(getpid(), nices[i]) < 0) {
        printf("cfstest: setnice(%d) failed\n", nices[i]);
        exit(1);
      }
      uint64 counter = 0;
      int end = uptime() + DURATION;
      for (;;) {
        counter++;
        // look at the clock only once in a while to keep the loop tight
        if ((counter & 1023) == 0 && uptime() >= end)
          break;
      }
      printf("nice=%d counter=%lu\n", nices[i], counter);
      exit(0);
    }
  }

  for (int i = 0; i < n; i++)
    wait(0);
  exit(0);
}
