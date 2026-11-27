#include <atomic>
#include <iostream>
#include <omp.h>
#include <type_traits>
#include <vector>

using namespace std;

const int slots = 4096;
const int rounds = 5000;

// value and ready are on different cache lines (128 bytes on the M3)
template <class T>
struct message {
  alignas(128) T value;
  alignas(128) T ready;
};

// Thread 0 writes value and then sets ready. Thread 1 waits for ready and reads value.
// Returns how often thread 1 saw ready == round but still an old value.
template <class T, class Load, class Store>
long count_errors(Load load_ready, Store store_ready) {
  vector<message<T>> messages(slots);
  long errors = 0;
#pragma omp parallel num_threads(2) reduction(+ : errors)
  for (int round = 1; round <= rounds; ++round) {
#pragma omp barrier
    for (int i = 0; i < slots; ++i) {
      message<T> &m = messages[i];
      if (omp_get_thread_num() == 0) {
        if constexpr (is_same<T, volatile int>::value) {
          m.value = round;
        } else {
          m.value.store(round, memory_order_relaxed);
        }
        store_ready(m.ready, round);
      } else {
        while (load_ready(m.ready) != round) {
        }
        int value;
        if constexpr (is_same<T, volatile int>::value) {
          value = m.value;
        } else {
          value = m.value.load(memory_order_relaxed);
        }
        errors += value != round;
      }
    }
  }
  return errors;
}

int main() {
  cout << "messages: " << (long)slots * rounds << "\n";
  cout << "volatile:        " << count_errors<volatile int>(
      [](volatile int &r) { return r; },
      [](volatile int &r, int x) { r = x; }) << " errors\n";
  cout << "relaxed:         " << count_errors<atomic<int>>(
      [](atomic<int> &r) { return r.load(memory_order_relaxed); },
      [](atomic<int> &r, int x) { r.store(x, memory_order_relaxed); }) << " errors\n";
  cout << "acquire/release: " << count_errors<atomic<int>>(
      [](atomic<int> &r) { return r.load(memory_order_acquire); },
      [](atomic<int> &r, int x) { r.store(x, memory_order_release); }) << " errors\n";
}
