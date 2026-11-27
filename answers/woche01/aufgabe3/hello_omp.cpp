// slide 14, OpenMP version
#include <iostream>

int main() {
#pragma omp parallel num_threads(4)
  { std::cout << "Hello World!" << std::endl; }
}
