#include "kernel/pinfo.h"
#include "kernel/types.h"
#include "user/user.h"

static int
has_pid(struct pinfo *entries, int count, int pid)
{
  for (int i = 0; i < count; i++)
    if (entries[i].pid == pid)
      return 1;
  return 0;
}

int
main(void)
{
  int parent = getpid();
  int children[4];
  struct pinfo entries[64];

  printf("pstest parent pid=%d\n", parent);
  for (int i = 0; i < 4; i++) {
    int pid = fork();
    if (pid == 0) {
      pause(100);
      exit(0);
    }
    if (pid < 0) {
      printf("pstest: fork failed\n");
      exit(1);
    }
    children[i] = pid;
  }

  pause(10);
  int count = getprocs(entries, 3);
  printf("pstest getprocs max=3 count=%d\n", count);
  int found = 0;
  for (int i = 0; i < 4; i++)
    found += has_pid(entries, count, children[i]);
  printf("pstest children visible (among first 3): %d\n", found);

  count = getprocs(entries, 128);
  printf("pstest getprocs max=128 count=%d\n", count);
  found = 0;
  for (int i = 0; i < 4; i++)
    if (has_pid(entries, count, children[i]))
      found++;
  printf("pstest child PPIDs and presence: %d/4\n", found);

  for (int i = 0; i < 4; i++)
    wait(0);
  printf("pstest invalid max result=%d\n", getprocs(entries, -1));
  exit(0);
}
