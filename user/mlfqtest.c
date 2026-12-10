#include "kernel/pinfo.h"
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int burst[4] = {2, 4, 8, 3};
  int confidence[4] = {50, 80, 20, 100};
  int children[4];
  int reaped[5] = {0, 0, 0, 0, 0};
  int child_count = 0;
  int failed = 0;
  uint64 deadline = uptime() + 850;

  printf("mlfqtest: starting 4 children for aging and SJF observation\n");
  for (int i = 0; i < 4; i++) {
    int pid = fork();
    if (pid == 0) {
      if (setmlfq(getpid(), burst[i], confidence[i]) < 0) {
        printf("mlfqtest: FAIL child %d could not set SJF parameters\n", i);
        exit(1);
      }
      volatile uint64 count = 0;
      while (uptime() < deadline)
        count++;
      pause(50);
      exit(0);
    }
    if (pid < 0) {
      printf("mlfqtest: FAIL fork failed\n");
      failed = 1;
      break;
    }
    children[child_count++] = pid;
  }

  if (!failed)
    pause(810);

  int ps_pid = -1;
  if (!failed) {
    ps_pid = fork();
    if (ps_pid == 0) {
      char *args[] = {"ps", 0};
      exec("ps", args);
      printf("mlfqtest: FAIL could not exec ps\n");
      exit(1);
    }
    if (ps_pid < 0) {
      printf("mlfqtest: FAIL could not fork ps reporter\n");
      failed = 1;
    }
  }

  int expected_reaps = child_count + (ps_pid > 0);
  for (int i = 0; i < expected_reaps; i++) {
    int status;
    int pid = wait(&status);
    int found = 0;
    if (ps_pid > 0 && pid == ps_pid && !reaped[4]) {
      reaped[4] = 1;
      found = 1;
    }
    for (int j = 0; j < child_count && !found; j++) {
      if (pid == children[j] && !reaped[j]) {
        reaped[j] = 1;
        found = 1;
      }
    }
    if (!found || status != 0) {
      printf("mlfqtest: FAIL unexpected/duplicate reap pid=%d status=%d\n",
             pid, status);
      failed = 1;
    }
  }

  if (failed)
    printf("mlfqtest: FAIL\n");
  else
    printf("mlfqtest: PASS; ps reporter and all %d children reaped\n",
           child_count);
  exit(failed);
}
