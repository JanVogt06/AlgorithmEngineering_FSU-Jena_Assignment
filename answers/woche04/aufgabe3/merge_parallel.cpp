#include "parallel_merge.hpp"
#include <algorithm>
#include <functional>
#include <iomanip>
#include <iostream>
#include <parallel/algorithm>
#include <random>
#include <vector>

using namespace std;

// best time of 7 runs
template <class Merge>
double measure(Merge merge) {
  double best = 1e9;
  for (int rep = 0; rep < 7; ++rep) {
    double start = omp_get_wtime();
    merge();
    best = min(best, omp_get_wtime() - start);
  }
  return best;
}

int main() {
  const int n = 50000000;
  mt19937 re(1);
  vector<int> v1(n), v2(n);
  for (int &x : v1) x = re();
  for (int &x : v2) x = re();
  __gnu_parallel::sort(begin(v1), end(v1));
  __gnu_parallel::sort(begin(v2), end(v2));
  vector<int> expected(2 * n), out(2 * n);

  double time_std = measure([&] { std::merge(begin(v1), end(v1), begin(v2), end(v2), begin(expected)); });
  cout << fixed << setprecision(4) << "std::merge: " << time_std << " s\n";
  cout << "threads  custom [s]  speedup  gnu [s]  speedup\n";
  for (int t = 1; t <= omp_get_num_procs(); ++t) {
    double custom = measure([&] { parallel_merge(v1.data(), v2.data(), out.data(), n, n, t, less<int>()); });
    if (out != expected) cout << "merge implementation is buggy\n";
    omp_set_num_threads(t);
    double gnu = measure([&] { __gnu_parallel::merge(begin(v1), end(v1), begin(v2), end(v2), begin(out)); });
    cout << setw(7) << t << "  " << custom << "      " << setprecision(2) << time_std / custom << "     "
         << setprecision(4) << gnu << "   " << setprecision(2) << time_std / gnu << setprecision(4) << "\n";
  }
}
