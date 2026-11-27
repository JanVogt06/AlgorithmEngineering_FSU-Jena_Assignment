#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <vector>

using namespace std;

// random number generator from Listing 3.17 in the book
double rnd(unsigned int *seed) {
  *seed = (1140671485 * (*seed) + 12820163) % (1 << 24);
  return ((double)(*seed)) / (1 << 24);
}

double pi_monte_carlo(int n, int num_threads, unsigned int seed) {
  int counter = 0;

  omp_set_num_threads(num_threads);
#pragma omp parallel reduction(+ : counter)
  {
    int id = omp_get_thread_num();
    int team_size = omp_get_num_threads();
    unsigned int state = seed + id; // as in the book: seed = thread number

    int start = (long long)n * id / team_size;
    int end = (long long)n * (id + 1) / team_size;

    for (int i = start; i < end; ++i) {
      double x = rnd(&state);
      double y = rnd(&state);
      if (x * x + y * y <= 1.0) {
        ++counter;
      }
    }
  }

  return 4 * (double(counter) / n);
}

int main(int argc, char *argv[]) {
  int n = 100000000; // number of points
  if (argc > 1) {
    n = atoi(argv[1]);
  }
  unsigned int seed = 0;
  int max_threads = omp_get_max_threads();

  vector<int> threads;
  for (int t = 1; t < max_threads; t *= 2) {
    threads.push_back(t);
  }
  threads.push_back(max_threads);

  double time_1_thread = 0.0;
  cout << "Threads  pi          Error     Time [s]  Speedup\n";
  for (int t : threads) {
    // 3 repetitions, keep the best time
    double pi = 0.0;
    double run_time = 1e9;
    for (int rep = 0; rep < 3; rep++) {
      double start_time = omp_get_wtime();
      pi = pi_monte_carlo(n, t, seed);
      run_time = min(run_time, omp_get_wtime() - start_time);
    }
    if (t == 1) {
      time_1_thread = run_time;
    }

    cout << setw(7) << t << "  " << setprecision(8) << fixed << pi << "  " << scientific << setprecision(1) << abs(pi - M_PI) << "   " << fixed
         << setprecision(4) << run_time << "    " << setprecision(2)
         << time_1_thread / run_time << "\n";
  }
}
