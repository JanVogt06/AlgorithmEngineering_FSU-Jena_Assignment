// Measures the program from slides 9/10 for different distances (PAD)
// between the counters of the threads. Usage: ./false_sharing_test PAD
#include <cstdlib>
#include <iostream>
#include <omp.h>

using namespace std;

int main(int argc, char *argv[]) {
  const int threads = 4;
  int pad = 1;
  if (argc > 1) {
    pad = atoi(argv[1]);
  }

  // align the array to a cache line (128 bytes on the M3)
  alignas(128) static volatile long arr[threads * 64] = {};

  double start_time = omp_get_wtime();
#pragma omp parallel num_threads(threads)
  {
    const int thread_id = omp_get_thread_num();
    for (long i = 0; i < 1000000000; ++i) {
      arr[thread_id * pad] = arr[thread_id * pad] + 1;
    }
  }
  double run_time = omp_get_wtime() - start_time;

  // distance between the counters in bytes
  cout << "PAD " << pad << " (" << pad * sizeof(long) << " bytes apart): " << run_time
       << " seconds\n";
}
