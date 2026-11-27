#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

long fib(int n) { return (n < 2 ? 1 : fib(n - 1) + fib(n - 2)); }

int main(int argc, char *argv[]) {
  int n = 45;
  if (argc > 1) {
    n = atoi(argv[1]);
  }
  double start = omp_get_wtime();
#pragma omp parallel
  {
    int t = omp_get_thread_num();
    long f = fib(n + t);
    printf("%d: %ld after %.3f s\n", t, f, omp_get_wtime() - start);
  }
  return 0;
}
