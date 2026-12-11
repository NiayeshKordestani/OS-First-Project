#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int nices[3] = {-5, 0, 5};
  int children[3];
  int failed = 0;

  if (setnice(999, 0) != -1 ||
      setnice(getpid(), -21) != -1 ||
      setnice(getpid(), 20) != -1) {
    printf("cfstest: FAIL setnice invalid argument validation\n");
    failed = 1;
  }

  printf("cfstest: starting 3 CPU-bound children\n");
  for (int i = 0; i < 3; i++) {
    int pid = fork();
    if (pid == 0) {
      if (setnice(getpid(), nices[i]) < 0) {
        printf("cfstest: FAIL setnice pid=%d nice=%d\n",
               getpid(), nices[i]);
        exit(1);
      }
      uint64 start = uptime();
      volatile uint64 count = 0;
      while (uptime() - start < 100)
        count++;
      printf("cfstest: nice=%d counter=%lud\n", nices[i], (uint64)count);
      exit(0);
    }
    if (pid < 0) {
      printf("cfstest: FAIL fork\n");
      failed = 1;
      break;
    }
    children[i] = pid;
  }

  for (int i = 0; i < 3; i++) {
    int status;
    int pid = wait(&status);
    int found = 0;
    for (int j = 0; j < 3; j++) {
      if (pid == children[j]) {
        found = 1;
        break;
      }
    }
    if (!found || status != 0) {
      printf("cfstest: FAIL reap pid=%d status=%d\n", pid, status);
      failed = 1;
    }
  }

  if (failed)
    printf("cfstest: FAIL\n");
  else
    printf("cfstest: PASS; 3 children reaped\n");
  exit(failed);
}
