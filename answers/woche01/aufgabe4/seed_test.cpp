// checks whether different seeds give different numbers with default_random_engine
#include <iostream>
#include <random>

int main() {
  for (unsigned int seed = 0; seed < 3; seed++) {
    std::default_random_engine re{seed};
    std::cout << "seed " << seed << ":";
    for (int i = 0; i < 4; i++) {
      std::cout << " " << re();
    }
    std::cout << "\n";
  }
}
