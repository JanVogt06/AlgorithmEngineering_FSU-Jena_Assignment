#include "parallel_merge.hpp"
#include <cstring>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

using namespace std;

inline void merge(const int *__restrict__ a, const int *__restrict__ b, int *__restrict__ c,
                  const int a_size, const int b_size, const int c_size) {
  int idx_a = 0;
  int idx_b = 0;
  for (int i = 0; i < c_size; ++i) {
    if (idx_a == a_size) {
      c[i] = b[idx_b++];
    } else if (idx_b == b_size) {
      c[i] = a[idx_a++];
    } else {
      c[i] = (a[idx_a] < b[idx_b]) ? a[idx_a++] : b[idx_b++];
    }
  }
}

void insertion_sort(int *arr, int n) {
  for (int i = 1; i < n; ++i) {
    int key = arr[i];
    int j = i - 1;
    for (; j >= 0 && arr[j] > key; --j) {
      arr[j + 1] = arr[j];
    }
    arr[j + 1] = key;
  }
}

// step 0: version from the slides
void merge_sort_naive(int *arr, int n) {
  if (n > 1) {
    const int size_a = n / 2;
    const int size_b = n - size_a;
    merge_sort_naive(arr, size_a);
    merge_sort_naive(arr + size_a, size_b);
    int *c = new int[n];
    merge(arr, arr + size_a, c, size_a, size_b, n);
    memcpy(arr, c, sizeof(int) * n);
    delete[] c;
  }
}

// step 1: insertion sort for small n
void merge_sort_insertion(int *arr, int n) {
  if (n <= 32) {
    insertion_sort(arr, n);
    return;
  }
  const int size_a = n / 2;
  const int size_b = n - size_a;
  merge_sort_insertion(arr, size_a);
  merge_sort_insertion(arr + size_a, size_b);
  int *c = new int[n];
  merge(arr, arr + size_a, c, size_a, size_b, n);
  memcpy(arr, c, sizeof(int) * n);
  delete[] c;
}

// step 2: one buffer for the whole sort and no copying back
// The sorted result ends up in buffer if to_buffer is true, otherwise in arr.
void merge_sort_buffer(int *arr, int *buffer, int n, bool to_buffer) {
  if (n <= 32) {
    insertion_sort(arr, n);
    if (to_buffer) {
      memcpy(buffer, arr, sizeof(int) * n);
    }
    return;
  }
  const int size_a = n / 2;
  merge_sort_buffer(arr, buffer, size_a, !to_buffer);
  merge_sort_buffer(arr + size_a, buffer + size_a, n - size_a, !to_buffer);
  int *from = to_buffer ? arr : buffer;
  int *to = to_buffer ? buffer : arr;
  merge(from, from + size_a, to, size_a, n - size_a, n);
}

// step 3: tasks for the recursive calls
// step 4: additionally merge in parallel (parallel_merge = true)
void merge_sort_tasks(int *arr, int *buffer, int n, bool to_buffer, bool parallel_merge) {
  if (n <= 10000) {
    merge_sort_buffer(arr, buffer, n, to_buffer);
    return;
  }
  const int size_a = n / 2;
#pragma omp task
  merge_sort_tasks(arr, buffer, size_a, !to_buffer, parallel_merge);
  merge_sort_tasks(arr + size_a, buffer + size_a, n - size_a, !to_buffer, parallel_merge);
#pragma omp taskwait
  int *from = to_buffer ? arr : buffer;
  int *to = to_buffer ? buffer : arr;
  if (parallel_merge) {
#pragma omp taskgroup
    merge_dac(from, from + size_a, 0, size_a - 1, 0, n - size_a - 1, to, 0, less<int>());
  } else {
    merge(from, from + size_a, to, size_a, n - size_a, n);
  }
}

void merge_sort_run(int *arr, int n, bool parallel_merge) {
  unique_ptr<int[]> buffer(new int[n]); // not initialized
#pragma omp parallel
#pragma omp single nowait
  merge_sort_tasks(arr, buffer.get(), n, false, parallel_merge);
}

double time_naive = 0.0;

template <class Sort>
void test(const string &name, const vector<int> &data, const vector<int> &expected, int runs, Sort sort) {
  double best = 1e9;
  for (int rep = 0; rep < runs; ++rep) {
    vector<int> v = data;
    double start = omp_get_wtime();
    sort(v);
    best = min(best, omp_get_wtime() - start);
    if (v != expected) {
      cout << "sort implementation is buggy\n";
    }
  }
  if (time_naive == 0.0) {
    time_naive = best;
  }
  cout << left << setw(28) << name << fixed << setprecision(3) << best << " s   speedup "
       << setprecision(1) << time_naive / best << endl;
}

int main(int argc, char *argv[]) {
  const int n = argc > 1 ? atoi(argv[1]) : 100000000;
  mt19937 re(1);
  vector<int> data(n);
  for (int &x : data) {
    x = re();
  }
  vector<int> expected = data;
  sort(begin(expected), end(expected));

  test("naive", data, expected, 3, [&](vector<int> &v) { merge_sort_naive(v.data(), n); });
  test("+ insertion sort", data, expected, 3, [&](vector<int> &v) { merge_sort_insertion(v.data(), n); });
  test("+ one buffer, no copying", data, expected, 3, [&](vector<int> &v) {
    unique_ptr<int[]> buffer(new int[n]);
    merge_sort_buffer(v.data(), buffer.get(), n, false);
  });
  test("+ tasks", data, expected, 5, [&](vector<int> &v) { merge_sort_run(v.data(), n, false); });
  test("+ parallel merge", data, expected, 5, [&](vector<int> &v) { merge_sort_run(v.data(), n, true); });
  test("std::sort", data, expected, 3, [&](vector<int> &v) { sort(begin(v), end(v)); });
}
