#include <omp.h>
#include <stdio.h>
int main() {
  int gens = 2000000;
  volatile int x = 0;
  double start = omp_get_wtime();
  while (gens-- > 0) {
#pragma omp parallel for collapse(2)
    for (int i = 0; i < 10; i++)
      for (int j = 0; j < 10; j++) { x; }
  }
  printf("%.4f s\n", omp_get_wtime() - start);
}
