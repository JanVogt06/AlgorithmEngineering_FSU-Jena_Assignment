#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

using namespace std;

const int width = 3000;
const int height = 2000;

int compute_pixel(int x, int y) {
  double cr = -2.0 + x * (3.0 / width);
  double ci = (y - (height - 1) / 2.0) * (3.0 / width);
  double zr = 0.0;
  double zi = 0.0;
  int iterations = 0;
  while (zr * zr + zi * zi <= 4.0 && iterations < 255) {
    double tmp = zr * zr - zi * zi + cr;
    zi = 2.0 * zr * zi + ci;
    zr = tmp;
    iterations++;
  }
  return iterations;
}

// points in the main cardioid and in the circle to its left are always part of
// the Mandelbrot set, compute_pixel would return 255 for them anyway
bool surely_inside(int x, int y) {
  double cr = -2.0 + x * (3.0 / width);
  double ci = (y - (height - 1) / 2.0) * (3.0 / width);
  double q = (cr - 0.25) * (cr - 0.25) + ci * ci;
  if (q * (q + (cr - 0.25)) <= 0.25 * ci * ci) {
    return true;
  }
  return (cr + 1.0) * (cr + 1.0) + ci * ci <= 0.0625;
}

int main(int argc, char *argv[]) {
  bool symmetry = argc > 1 ? atoi(argv[1]) : true;
  bool cardioid = argc > 2 ? atoi(argv[2]) : true;

  const string image_name = "mandelbrot.pgm";
  remove(image_name.c_str());
  const double start = omp_get_wtime();

  // 1. compute all pixels in parallel into memory
  vector<unsigned char> pixel((size_t)width * height);
  int rows = symmetry ? (height + 1) / 2 : height;
#pragma omp parallel for schedule(dynamic)
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < width; j++) {
      int value = (cardioid && surely_inside(j, i)) ? 255 : compute_pixel(j, i);
      pixel[(size_t)i * width + j] = value;
      if (symmetry) {
        // the image is mirrored at the real axis
        pixel[(size_t)(height - 1 - i) * width + j] = value;
      }
    }
  }
  const double compute_time = omp_get_wtime() - start;

  // 2. convert each row to a string in parallel
  vector<string> lines(height);
#pragma omp parallel for schedule(dynamic)
  for (int i = 0; i < height; i++) {
    string &line = lines[i];
    line.reserve(width * 4);
    for (int j = 0; j < width; j++) {
      int value = pixel[(size_t)i * width + j];
      if (value >= 100) {
        line += char('0' + value / 100);
      }
      if (value >= 10) {
        line += char('0' + value / 10 % 10);
      }
      line += char('0' + value % 10);
      line += '\n';
    }
  }

  // 3. write everything to the file in order
  ofstream image(image_name, ios::binary);
  if (image.is_open()) {
    image << "P2\n" << width << " " << height << " 255\n";
    for (int i = 0; i < height; i++) {
      image.write(lines[i].data(), lines[i].size());
    }
    image.close();
  } else {
    cout << "Could not open the file!";
  }
  cout << omp_get_wtime() - start << " seconds (computing: " << compute_time << ")" << endl;
}
