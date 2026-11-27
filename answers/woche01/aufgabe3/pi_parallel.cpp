#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include <omp.h>

using namespace std;

double pi_parallel(int num_steps, int num_threads) {
  double width = 1.0 / double(num_steps);
  vector<double> partial_sums(num_threads, 0.0); // one partial sum per thread

  omp_set_num_threads(num_threads);
#pragma omp parallel
  {
    int id = omp_get_thread_num();
    int team_size = omp_get_num_threads();

    // range [start, end) for this thread
    int start = (long long)num_steps * id / team_size;
    int end = (long long)num_steps * (id + 1) / team_size;

    double sum = 0.0;
    for (int i = start; i < end; i++) {
      double x = (i + 0.5) * width;
      sum += 1.0 / (1.0 + x * x);
    }
    partial_sums[id] = sum; // each thread writes only once, to its own element
  }

  // add the partial sums in order after the parallel region,
  // so no atomic or critical is needed
  double sum = 0.0;
  for (double s : partial_sums) {
    sum += s;
  }
  return sum * 4 * width;
}

int main() {
  int num_steps = 100000000;
  int max_threads = omp_get_max_threads();

  // thread counts to test: 1, 2, 4, ... and finally the maximum
  vector<int> threads;
  for (int t = 1; t < max_threads; t *= 2) {
    threads.push_back(t);
  }
  threads.push_back(max_threads);

  double time_1_thread = 0.0;
  cout << "Threads  pi                   Error       Time [s]  Speedup\n";
  for (int t : threads) {
    // measure 5 times and keep the best time because single runs vary
    double pi = 0.0;
    double run_time = 1e9;
    for (int rep = 0; rep < 5; rep++) {
      double start_time = omp_get_wtime();
      pi = pi_parallel(num_steps, t);
      run_time = min(run_time, omp_get_wtime() - start_time);
    }
    if (t == 1) {
      time_1_thread = run_time;
    }

    cout << setw(7) << t << "  " << setprecision(17) << fixed << pi << "  "
         << setprecision(1) << scientific << abs(pi - M_PI) << "     "
         << setprecision(4) << fixed << run_time << "    "
         << setprecision(2) << time_1_thread / run_time << "\n";
  }
}
