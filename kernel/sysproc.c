#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "pinfo.h"

extern struct proc proc[NPROC];
extern struct spinlock wait_lock;

static int
nice_weight(int nice)
{
  int weight = 1024;
  int i;

  if (nice < 0) {
    for (i = 0; i < -nice; i++)
      weight = weight * 125 / 100;
  } else {
    for (i = 0; i < nice; i++)
      weight = weight * 100 / 125;
  }
  if (weight < 1)
    weight = 1;
  return weight;
}

uint64
sys_getprocs(void)
{
  uint64 addr;
  int max;
  struct pinfo entries[8];
  struct proc *p;
  int count = 0;
  int slot = 0;

  argaddr(0, &addr);
  argint(1, &max);
  if (max < 0 || (max > 0 && addr == 0))
    return -1;

  while (slot < NPROC && count < max) {
    int batch_count = 0;
    acquire(&wait_lock);
    while (slot < NPROC && batch_count < NELEM(entries) &&
           count + batch_count < max) {
      p = &proc[slot++];
      acquire(&p->lock);
      if (p->state != UNUSED) {
        entries[batch_count].pid = p->pid;
        entries[batch_count].ppid = p->parent ? p->parent->pid : 0;
        entries[batch_count].state = p->state;
        entries[batch_count].sz = p->sz;
        safestrcpy(entries[batch_count].name, p->name,
                   sizeof(entries[batch_count].name));
        entries[batch_count].queue = p->mlfq_queue;
        entries[batch_count].wait_ticks = p->wait_ticks;
        entries[batch_count].burst_time = p->burst_time;
        entries[batch_count].confidence = p->confidence;
        batch_count++;
      }
      release(&p->lock);
    }
    release(&wait_lock);

    if (batch_count > 0) {
      uint64 offset = (uint64)count * sizeof(entries[0]);
      uint64 dst = addr + offset;
      uint64 bytes = (uint64)batch_count * sizeof(entries[0]);
      if (dst < addr || dst + bytes < dst ||
          copyout(myproc()->pagetable, myproc()->sz, dst, (char *)entries,
                  bytes) < 0)
        return -1;
      count += batch_count;
    }
  }
  return count;
}

uint64
sys_setmlfq(void)
{
  int pid, burst, confidence;
  struct proc *p;

  argint(0, &pid);
  argint(1, &burst);
  argint(2, &confidence);
  if (pid <= 0 || burst <= 0 || confidence < 0 || confidence > 100)
    return -1;

  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->pid == pid && p->state != UNUSED) {
      p->burst_time = burst;
      p->confidence = confidence;
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

uint64
sys_setnice(void)
{
  int pid;
  int nice;
  struct proc *p;

  argint(0, &pid);
  argint(1, &nice);
  if (pid <= 0 || nice < -20 || nice > 19)
    return -1;

  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->pid == pid && p->state != UNUSED) {
      p->nice = nice;
      p->weight = nice_weight(nice);
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}
