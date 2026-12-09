#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  int pid = getpid();

  printf("Testing setnice for current process (pid=%d)\n", pid);

  printf("nice=0: %d\n", setnice(pid, 0));
  printf("nice=-20: %d\n", setnice(pid, -20));
  printf("nice=19: %d\n", setnice(pid, 19));

  printf("nice=20 (invalid): %d\n", setnice(pid, 20));
  printf("nice=-21 (invalid): %d\n", setnice(pid, -21));

  printf("pid=-1 (invalid): %d\n", setnice(-1, 0));
  printf("pid=9999 (nonexistent): %d\n", setnice(9999, 0));

  exit(0);
}
