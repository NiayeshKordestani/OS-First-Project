#define NPROC       64                // maximum number of processes
#define NCPU        8                 // maximum number of CPUs
#define NOFILE      16                // open files per process
#define NFILE       100               // open files per system
#define NINODE      50                // maximum number of active i-nodes
#define NDEV        10                // maximum major device number
#define ROOTDEV     1                 // device number of file system root disk
#define MAXARG      32                // max exec arguments
#define MAXOPBLOCKS 10                // max # of blocks any FS op writes
#define LOGBLOCKS   (MAXOPBLOCKS * 3) // max data blocks in on-disk log
#define NBUF        (MAXOPBLOCKS * 3) // size of disk block cache
#define FSSIZE      2000              // size of file system in blocks
#define MAXPATH     128               // maximum file path name
#define USERSTACK   1                 // user stack pages

// CFS scheduler parameters (used when built with SCHEDULER=CFS)
#define NICE_MIN        -20           // smallest (most important) nice value
#define NICE_MAX        19            // largest (least important) nice value
#define NICE_0_WEIGHT   1024          // weight of nice 0
#define VRUNTIME_SCALE  1000          // vruntime is multiplied by this before
                                      // dividing by the weight (no floats)
#define CFS_PERIOD      12            // L: scheduling period, in ticks
#define CFS_MIN_GRAN    2             // min_gran: smallest time slice, in ticks
