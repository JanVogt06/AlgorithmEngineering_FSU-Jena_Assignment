#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int neighbors(char **plane, int size, int i, int j) {
  int n = 0;
  for (int di = -1; di <= 1; di++) {
    for (int dj = -1; dj <= 1; dj++) {
      if (di == 0 && dj == 0) {
        continue;
      }
      int ni = i + di;
      int nj = j + dj;
      if (ni >= 0 && ni < size && nj >= 0 && nj < size) {
        n += plane[ni][nj];
      }
    }
  }
  return n;
}

char **new_plane(int size) {
  char **plane = malloc(size * sizeof(char *));
  for (int i = 0; i < size; i++) {
    plane[i] = calloc(size, sizeof(char));
  }
  return plane;
}

int main(int argc, char *argv[]) {
  if (argc < 3) {
    printf("Usage: %s size gens\n", argv[0]);
    return 1;
  }
  int size = atoi(argv[1]);
  int gens = atoi(argv[2]);

  char **plane = new_plane(size);
  char **aux_plane = new_plane(size);
  srand(1);
  for (int i = 0; i < size; i++) {
    for (int j = 0; j < size; j++) {
      plane[i][j] = rand() % 4 == 0;
    }
  }

  double start = omp_get_wtime();
#pragma omp parallel
  while (gens > 0) {
#pragma omp for collapse(2)
    for (int i = 0; i < size; i++)
      for (int j = 0; j < size; j++) {
        int neighs = neighbors(plane, size, i, j);
        switch (plane[i][j]) {
        case 0: aux_plane[i][j] = (neighs == 3);
          break;
        case 1: aux_plane[i][j] = (neighs == 2) || (neighs == 3);
          break;
        }
      }
#pragma omp single
    {
      char **tmp_plane = aux_plane; aux_plane = plane; plane = tmp_plane;
      gens--;
    }
  }
  double run_time = omp_get_wtime() - start;

  long alive = 0;
  for (int i = 0; i < size; i++) {
    for (int j = 0; j < size; j++) {
      alive += plane[i][j];
    }
  }
  printf("size %d: %.4f s, living cells at the end: %ld\n", size, run_time, alive);
  return 0;
}
