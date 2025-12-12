#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
 
#define NULL 0
#define READER_ITERS 50
#define WRITER_ITERS 100
 
typedef struct {
  int value;        // shared "database" value
  int readercount;  // number of active readers
  sem_t mutex;      // protects readercount
  sem_t wrt;        // writers' lock (and readers' first/last lock)
} rw_t;
 
rw_t *rw;
 
void
reader(void)
{
  /* implement your semaphore logic for reader */
  int i;
 
  for (i = 0; i < READER_ITERS; i++) {
    // entry section
    sem_wait(&rw->mutex);               // protect readercount
    rw->readercount++;
    if (rw->readercount == 1) {
      // first reader blocks writers
      sem_wait(&rw->wrt);
    }
    sem_post(&rw->mutex);               // release readercount lock
 
    // critical section: read shared value
    int v = rw->value;
    printf("reader %d read %d\n", getpid(), v);
 
    // exit section
    sem_wait(&rw->mutex);
    rw->readercount--;
    if (rw->readercount == 0) {
      // last reader lets writers proceed
      sem_post(&rw->wrt);
    }
    sem_post(&rw->mutex);
  }
 
  // important: don't fall back into main()
  exit(0);
}
 
void
writer(void)
{
  /* implement your semaphore logic for writer */
  int i;
 
  for (i = 0; i < WRITER_ITERS; i++) {
    // writers need exclusive access
    sem_wait(&rw->wrt);
 
    rw->value++;                         // critical section
    printf("writer %d wrote %d\n", getpid(), rw->value);
 
    sem_post(&rw->wrt);
  }
 
  // important: don't fall back into main()
  exit(0);
 }
//}
 
int
main(int argc, char *argv[])
{
  if (argc != 3) {
    printf("usage: %s <nreaders> <nwriters>\n", argv[0]);
    exit(0);
  }
 
  int nreaders = atoi(argv[1]);
  int nwriters = atoi(argv[2]);
  int i;
 
  rw = (rw_t *) mmap(NULL, sizeof(rw_t),
                     PROT_READ | PROT_WRITE,
                     MAP_ANONYMOUS | MAP_SHARED, -1, 0);
  if (rw == (void *)-1 || rw == NULL) {
    printf("rw-sem: mmap failed\n");
    exit(1);
  }
 
  // initialize shared state
  rw->value = 0;
  rw->readercount = 0;
  sem_init(&rw->mutex, 1, 1);
  sem_init(&rw->wrt,   1, 1);
 
  // fork readers
  for (i = 0; i < nreaders; i++) {
    if (!fork()) {
      reader();
    }
  }
 
  // fork writers
  for (i = 0; i < nwriters; i++) {
    if (!fork()) {
      writer();
    }
  }
 
  // wait for all children
  for (i = 0; i < nreaders + nwriters; i++)
    wait(0);
 
  // check final value
  int final = rw->value;
  int expected = nwriters * WRITER_ITERS;
  printf("rw-sem: final value = %d, expected = %d\n", final, expected);
 
  // cleanup
  sem_destroy(&rw->mutex);
  sem_destroy(&rw->wrt);
  munmap(rw, sizeof(rw_t));
 
  exit(0);
}