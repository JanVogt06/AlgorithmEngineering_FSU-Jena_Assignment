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

// Punkte in der großen Kardioide und im Kreis links daneben gehören sicher zur
// Mandelbrotmenge, dort würde compute_pixel sowieso 255 liefern
bool sicher_drin(int x, int y) {
  double cr = -2.0 + x * (3.0 / width);
  double ci = (y - (height - 1) / 2.0) * (3.0 / width);
  double q = (cr - 0.25) * (cr - 0.25) + ci * ci;
  if (q * (q + (cr - 0.25)) <= 0.25 * ci * ci) {
    return true;
  }
  return (cr + 1.0) * (cr + 1.0) + ci * ci <= 0.0625;
}

int main(int argc, char *argv[]) {
  bool symmetrie = argc > 1 ? atoi(argv[1]) : true;
  bool kardioide = argc > 2 ? atoi(argv[2]) : true;

  const string image_name = "mandelbrot.pgm";
  remove(image_name.c_str());
  const double start = omp_get_wtime();

  // 1. alle Pixel parallel in den Speicher rechnen
  vector<unsigned char> pixel((size_t)width * height);
  int zeilen = symmetrie ? (height + 1) / 2 : height;
#pragma omp parallel for schedule(dynamic)
  for (int i = 0; i < zeilen; i++) {
    for (int j = 0; j < width; j++) {
      int wert = (kardioide && sicher_drin(j, i)) ? 255 : compute_pixel(j, i);
      pixel[(size_t)i * width + j] = wert;
      if (symmetrie) {
        // das Bild ist an der reellen Achse gespiegelt
        pixel[(size_t)(height - 1 - i) * width + j] = wert;
      }
    }
  }
  const double rechnen = omp_get_wtime() - start;

  // 2. jede Zeile parallel in Text umwandeln
  vector<string> text(height);
#pragma omp parallel for schedule(dynamic)
  for (int i = 0; i < height; i++) {
    string &zeile = text[i];
    zeile.reserve(width * 4);
    for (int j = 0; j < width; j++) {
      int wert = pixel[(size_t)i * width + j];
      if (wert >= 100) {
        zeile += char('0' + wert / 100);
      }
      if (wert >= 10) {
        zeile += char('0' + wert / 10 % 10);
      }
      zeile += char('0' + wert % 10);
      zeile += '\n';
    }
  }

  // 3. alles nacheinander in die Datei schreiben
  ofstream image(image_name, ios::binary);
  if (image.is_open()) {
    image << "P2\n" << width << " " << height << " 255\n";
    for (int i = 0; i < height; i++) {
      image.write(text[i].data(), text[i].size());
    }
    image.close();
  } else {
    cout << "Could not open the file!";
  }
  cout << omp_get_wtime() - start << " seconds (davon rechnen: " << rechnen << ")" << endl;
}
