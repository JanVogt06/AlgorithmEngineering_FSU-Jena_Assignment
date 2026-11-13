#include <cstdio>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <string>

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

int main() { // generate mandelbrot pgm (portable graymap)
  const string image_name = "mandelbrot.pgm";
  remove(image_name.c_str()); // remove file from disk
  const double start = omp_get_wtime();
  ofstream image(image_name); // file output stream
  if (image.is_open()) {
    image << "P2\n" << width << " " << height << " 255\n"; // pgm header
    for (int i = 0; i < height; i++) {
      for (int j = 0; j < width; j++) {
        image << compute_pixel(j, i) << "\n"; // write pixel value
      }
    }
    image.close(); // close file output stream
  } else {
    cout << "Could not open the file!";
  }
  cout << omp_get_wtime() - start << " seconds" << endl;
}
