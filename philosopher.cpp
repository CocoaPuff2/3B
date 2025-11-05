#include <pthread.h> // pthread
#include <stdio.h>
#include <stdlib.h>   // atoi( )
#include <unistd.h>   // sleep( )
#include <sys/time.h> // gettimeofday
#include <iostream>   // cout

#define PHILOSOPHERS 5
#define MEALS 3

using namespace std;

// Allows each philosopher to pick up and put down her left/right chopsticks
// through a monitor solution.
// You need to implement the logic of the textbook figure 7.7 here, using
// pthread_mutex_init/lock/unlock and pthread_cond_init/wait/signal
class Table2 {
public:
  Table2( ) {
    // initialize by yourself
    pthread_mutex_init(&lock, NULL);

    // condition variables (each philosopher)
      for (int i = 0; i < PHILOSOPHERS; i++) {
         pthread_cond_init(&self[i], NULL);
      }

    // all philosopher THINK at first
    for (int i = 0; i < PHILOSOPHERS; i++) {
        state[i] = THINKING;
    }

  }
  void pickup( int i ) {
    // enter critical section
    pthread_mutex_lock(&lock);
    // Philosopher wants to eat
    state[i] = HUNGRY;
    test(i); // try picking up chopsticks
    while(state[i] != EATING ) { // wait until chopsticks are available
        pthread_cond_wait(&self[i], &lock);
    }
    pthread_mutex_unlock(&lock); //  leave critical section
    cout << "philosopher[" << i << "] picked up chopsticks" << endl;
  }

  void putdown( int i ) {
    // enter critical section
    pthread_mutex_lock(&lock);
    state[i] = THINKING; //  done eating, put down chopsticks
    test((i + PHILOSOPHERS - 1) % PHILOSOPHERS); // left neighbor check
      test((i + 1) % PHILOSOPHERS); // right neighbor check
    pthread_mutex_unlock(&lock); // leave critical section
    cout << "philosopher[" << i << "] put down chopsticks" << endl;
  }

private:
  enum { THINKING, HUNGRY, EATING } state[PHILOSOPHERS];
  pthread_mutex_t lock;
  pthread_cond_t self[PHILOSOPHERS];

  void test( int i ) {
    int left = (i + PHILOSOPHERS - 1) % PHILOSOPHERS;
    int right =  (i + 1) % PHILOSOPHERS;

    // check if philosopher i can start eating
    // state[i] = HUNGRY (philosopher i wants to eat)
    // state[left] != EATING" (the philosopher to the left is not eating)
    // state[right] != EATING" (the philosopher to the right is not eating)
    if (state[i] == HUNGRY && state[left] != EATING && state[right] != EATING) {
        // philosopher i can eat now
        state[i] = EATING;
        // wake up philosopher i if WAITING, sends signal to condition variable
        // that is associated with philosopher i, letting it proceed
        // from pthread_cond_wait()
        pthread_cond_signal(&self[i]);
    }
  }
};

// Allows each philosopher to lock the entire table before picking up her
// chopsticks and unlock the table after putting down the chopsticks. The
// logic is correct but has no concurrency, (i.e., runs slowest).
// You need to complete this table lock/unlock.
class Table1 {
public:
  Table1( ) {
    // initialize the mutex lock
    pthread_mutex_init(&table_lock, NULL);
  }
  void pickup( int i ) {
    // lock the entire table before chopsticks are picked up
    pthread_mutex_lock(&table_lock);
    cout << "philosopher[" << i << "] picked up chopsticks" << endl;
  }

  void putdown( int i ) {
    cout << "philosopher[" << i << "] put down chopsticks" << endl;
    // unlock so others can pick up chopsticks
    pthread_mutex_unlock(&table_lock);
  }

private:
  // define a mutex lock
  pthread_mutex_t table_lock;
};

// Allows each philosopher to pick up and put down her left/right chopsticks
// without checking their availability. The logic is wrong but runs fastest
class Table0 {
public:
  void pickup( int i ) {
    cout << "philosopher[" << i << "] picked up chopsticks" << endl;
  }

  void putdown( int i ) {
    cout << "philosopher[" << i << "] put down chopsticks" << endl;
  }
};

static Table2 table2;
static Table1 table1;
static Table0 table0;

static int table_id = 0;

// Run as an independent pthread and performs three eating cycles at a
// specific table, 0, 1, or 2. Note MEALS = 3
void *philosopher( void *arg ) {
  int id = *(int *)arg;
  
  for ( int i = 0; i < MEALS; i++ ) {
    switch( table_id ) {
    case 0:
      table0.pickup( id );
      sleep( 1 );
      table0.putdown( id );
      break;
    case 1:
      table1.pickup( id );
      sleep( 1 );
      table1.putdown( id );
      break;
    case 2:
      table2.pickup( id );
      sleep( 1 );
      table2.putdown( id );
    break;
    }
  }
  return NULL;
}

// Receives 0, 1, or 2 as the 1st argument, which means the table #; launches 5
// philosopher threads as passing the table #; waits for their completions; and
// prints out the elapsed time. Note PHILOSOPHERS = 5
int main( int argc, char** argv ) {
  pthread_t threads[PHILOSOPHERS];
  pthread_attr_t attr;
  int id[PHILOSOPHERS];
  table_id = atoi( argv[1] );

  pthread_attr_init(&attr);
  
  struct timeval start_time, end_time;
  gettimeofday( &start_time, NULL );
  for ( int i = 0; i < PHILOSOPHERS; i++ ) {
    id[i] = i;
    pthread_create( &threads[i], &attr, philosopher, (void *)&id[i] );
  }

  for ( int i = 0; i < PHILOSOPHERS; i++ )
    pthread_join( threads[i], NULL );
  gettimeofday( &end_time, NULL );

  sleep( 1 );
  cout << "time = " << ( end_time.tv_sec - start_time.tv_sec ) * 1000000 + ( end_time.tv_usec - start_time.tv_usec ) << endl;

  return 0;
}
