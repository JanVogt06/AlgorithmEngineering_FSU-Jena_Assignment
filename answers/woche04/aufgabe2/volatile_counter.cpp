#include <atomic>
#include <iostream>
#include <omp.h>

using namespace std;

int main() {
  const int steps = 1000000;
  volatile int volatile_counter = 0;
  atomic<int> atomic_counter(0);

#pragma omp parallel num_threads(4)
  for (int i = 0; i < steps; ++i) {
    volatile_counter = volatile_counter + 1;
  }

#pragma omp parallel num_threads(4)
  for (int i = 0; i < steps; ++i) {
    ++atomic_counter;
  }

  cout << "expected: " << 4 * steps << "\n";
  cout << "volatile: " << volatile_counter << "\n";
  cout << "atomic:   " << atomic_counter << "\n";
}
