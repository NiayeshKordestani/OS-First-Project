#include "kernel/pinfo.h"
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int burst[4] = {2, 4, 8, 3};
  int confidence[4] = {50, 80, 20, 100};

  printf("mlfqtest: starting 4 children\n");
  for (int i = 0; i < 4; i++) {
    int pid = fork();
    if (pid == 0) {
      setmlfq(getpid(), burst[i], confidence[i]);
      if (i == 0) {
        pause(1620);
      } else {
        uint64 end = uptime() + 1620;
        volatile uint64 count = 0;
        while (uptime() < end)
          count++;
      }
      exit(0);
    }
  }

  pause(1620);
  char *args[] = {"ps", 0};
  exec("ps", args);
  printf("mlfqtest: ps exec failed\n");

  for (int i = 0; i < 4; i++)
    wait(0);

  printf("mlfqtest: after children exit\n");
  exit(0);
}
