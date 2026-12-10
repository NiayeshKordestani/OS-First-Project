#include "kernel/pinfo.h"
#include "kernel/types.h"
#include "user/user.h"

static struct pinfo *
find_pid(struct pinfo *entries, int count, int pid)
{
  for (int i = 0; i < count; i++)
    if (entries[i].pid == pid)
      return &entries[i];
  return 0;
}

int
main(void)
{
  int parent = getpid();
  int children[4];
  int reaped[4] = {0, 0, 0, 0};
  int child_count = 0;
  int failed = 0;
  struct pinfo *entries = malloc(sizeof(*entries) * 64);

  if (entries == 0) {
    printf("pstest: FAIL unable to allocate process table buffer\n");
    exit(1);
  }

  printf("pstest: parent pid=%d\n", parent);
  for (int i = 0; i < 4; i++) {
    int pid = fork();
    if (pid == 0) {
      pause(100);
      exit(0);
    }
    if (pid < 0) {
      printf("pstest: fork failed\n");
      failed = 1;
      break;
    }
    children[child_count++] = pid;
  }

  pause(10);
  int count = getprocs(entries, 3);
  if (count != 3) {
    printf("pstest: FAIL max=3 returned %d, expected 3\n", count);
    failed = 1;
  } else {
    printf("pstest: max=3 bounded result PASS\n");
  }

  count = getprocs(entries, 128);
  if (count != child_count + 3) {
    printf("pstest: FAIL max=128 returned %d entries, expected %d\n",
           count, child_count + 3);
    failed = 1;
  } else {
    for (int i = 0; i < child_count; i++) {
      struct pinfo *child = find_pid(entries, count, children[i]);
      if (child == 0 || child->ppid != parent) {
        printf("pstest: FAIL child pid=%d expected ppid=%d got %d\n",
               children[i], parent, child ? child->ppid : -1);
        failed = 1;
      }
    }
    if (!failed)
      printf("pstest: all %d child PID/PPID pairs PASS\n", child_count);
  }

  int zero_count = getprocs(entries, 0);
  int negative_count = getprocs(entries, -1);
  int invalid_buffer = getprocs((struct pinfo *)-1, 1);
  if (zero_count != 0 || negative_count != -1 || invalid_buffer != -1) {
    printf("pstest: FAIL invalid arguments (zero=%d negative=%d buffer=%d)\n",
           zero_count, negative_count, invalid_buffer);
    failed = 1;
  } else {
    printf("pstest: max=0, negative max, and invalid buffer PASS\n");
  }

  for (int i = 0; i < child_count; i++) {
    int status;
    int pid = wait(&status);
    int found = 0;
    for (int j = 0; j < child_count; j++) {
      if (pid == children[j] && !reaped[j]) {
        reaped[j] = 1;
        found = 1;
        break;
      }
    }
    if (!found || status != 0) {
      printf("pstest: FAIL unexpected/duplicate reap pid=%d status=%d\n",
             pid, status);
      failed = 1;
    }
  }

  if (failed)
    printf("pstest: FAIL\n");
  else
    printf("pstest: PASS; all children reaped\n");
  free(entries);
  exit(failed);
}
