#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <random>
#include <vector>

using namespace std;

// Parallel version of the Monte Carlo program (slide 21).
// Each thread gets its own random number generator, otherwise the threads
// would share one (data race and identical random numbers).
double pi_monte_carlo(int n, int num_threads, unsigned int seed) {
  int counter = 0;

  omp_set_num_threads(num_threads);
#pragma omp parallel reduction(+ : counter)
  {
    int id = omp_get_thread_num();
    int team_size = omp_get_num_threads();

    // Build the seed from seed and thread id. Using seed + id does not work well
    // because seeds 0 and 1 give the same numbers with default_random_engine
    // (see seed_test.cpp from week 1)
    seed_seq seq{seed, (unsigned int)id};
    default_random_engine re{seq};
    uniform_real_distribution<double> zero_to_one{0.0, 1.0};

    // each thread generates its share of the n points
    int start = (long long)n * id / team_size;
    int end = (long long)n * (id + 1) / team_size;

    for (int i = start; i < end; ++i) {
      auto x = zero_to_one(re);
      auto y = zero_to_one(re);
      if (x * x + y * y <= 1.0) {
        ++counter; // reduction gives each thread its own copy of counter
      }
    }
  } // the copies of counter are added up here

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
