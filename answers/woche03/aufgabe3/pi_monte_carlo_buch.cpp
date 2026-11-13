#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <vector>

using namespace std;

// Zufallsgenerator aus Listing 3.17 im Buch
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
    int anzahl = omp_get_num_threads();
    unsigned int state = seed + id; // wie im Buch: Seed = Thread-Nummer

    int start = (long long)n * id / anzahl;
    int ende = (long long)n * (id + 1) / anzahl;

    for (int i = start; i < ende; ++i) {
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
  int n = 100000000; // Anzahl der Punkte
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

  double zeit_1_thread = 0.0;
  cout << "Threads  pi          Fehler    Zeit [s]  Speedup\n";
  for (int t : threads) {
    // 3 Wiederholungen und die beste Zeit nehmen
    double pi = 0.0;
    double run_time = 1e9;
    for (int wdh = 0; wdh < 3; wdh++) {
      double start_time = omp_get_wtime();
      pi = pi_monte_carlo(n, t, seed);
      run_time = min(run_time, omp_get_wtime() - start_time);
    }
    if (t == 1) {
      zeit_1_thread = run_time;
    }

    cout << setw(7) << t << "  " << setprecision(8) << fixed << pi << "  " << scientific << setprecision(1) << abs(pi - M_PI) << "   " << fixed
         << setprecision(4) << run_time << "    " << setprecision(2)
         << zeit_1_thread / run_time << "\n";
  }
}
