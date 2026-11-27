#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <omp.h>
#include <parallel/algorithm>

// compute the average of two integers without overflow
inline int64_t average(int64_t a, int64_t b) {
    return (a & b) + ((a ^ b) >> 1);
}

// partitioning function for quicksort
inline int64_t
partition(int64_t *arr, int64_t left, int64_t right, int64_t pivot, int64_t &smallest, int64_t &biggest) {
    int64_t *left_ptr = &arr[left];
    int64_t *right_ptr = &arr[right];
    while (left_ptr < right_ptr) {
        smallest = (*left_ptr < smallest) ? *left_ptr : smallest;
        biggest = (*left_ptr > biggest) ? *left_ptr : biggest;
        if (*left_ptr > pivot) {
            --right_ptr;
            std::swap(*left_ptr, *right_ptr);
        } else {
            ++left_ptr;
        }
    }
    return left_ptr - arr;
}

inline void insertion_sort(int64_t *arr, int64_t left, int64_t right) {
    for (int64_t i = left + 1; i <= right; i++) {
        int64_t key = arr[i];
        int64_t j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            j = j - 1;
        }
        arr[j + 1] = key;
    }
}

// the core recursive quicksort function
void qs_core(int64_t *arr, int64_t left, int64_t right, const int64_t pivot) {
    if (right - left < 32) {
        insertion_sort(arr, left, right);
        return;
    }

    int64_t smallest = std::numeric_limits<int64_t>::max();
    int64_t biggest = std::numeric_limits<int64_t>::min();
    int64_t bound = partition(arr, left, right + 1, pivot, smallest, biggest);

    if (smallest == biggest)
        return;

#pragma omp task final(bound - left < 10000)
    qs_core(arr, left, bound - 1, average(smallest, pivot));
    qs_core(arr, bound, right, average(pivot, biggest));
}

// wrapper for the quicksort function
void min_max_quicksort(int64_t *arr, int64_t n, int num_threads = omp_get_max_threads()) {
#pragma omp parallel num_threads(num_threads)
#pragma omp single nowait
    qs_core(arr, 0, n - 1, n > 0 ? arr[average(0, n - 1)] : 0);
}

// class for generating random numbers
class Xoroshiro128Plus {
    uint64_t state[2]{};

    static inline uint64_t rotl(const uint64_t x, int k) {
        return (x << k) | (x >> (64 - k));
    }

public:
    explicit Xoroshiro128Plus(uint64_t seed = 0) {
        state[0] = (12345678901234567 + seed) | 0b1001000010000001000100101000000110010010100000011001001010000001ULL;
        state[1] = (98765432109876543 + seed) | 0b0100000011001100100000011001001010000000100100101000000110010010ULL;
        for(int i = 0; i < 10; i++){operator()();}
    }

    uint64_t operator()() {
        const uint64_t s0 = state[0];
        uint64_t s1 = state[1];
        const uint64_t result = s0 + s1;

        s1 ^= s0;
        state[0] = rotl(s0, 24) ^ s1 ^ (s1 << 16);
        state[1] = rotl(s1, 37);
        return result;
    }
};

bool verify_qs_correctness(int64_t size) {
    Xoroshiro128Plus generator(size);
    std::vector<int64_t> data(size);
    for (int64_t i = 0; i < size; ++i) {
        data[i] = generator();
    }
    std::vector<int64_t> data_copy = data;  // Duplicate for std::sort
    min_max_quicksort(&data[0], size);
    std::sort(data_copy.begin(), data_copy.end());
    return data == data_copy;  // check if arrays are equal
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

enum Algorithm { STD_SORT, MIN_MAX, GNU_PARALLEL };

// sorts all arrays of length n stored back to back in data, only the sorting is timed
double measure(Algorithm algorithm, const std::vector<int64_t> &data, std::vector<int64_t> &work, int64_t n) {
    std::copy(data.begin(), data.end(), work.begin());
    const int64_t count = data.size() / n;
    double start = omp_get_wtime();
    for (int64_t k = 0; k < count; ++k) {
        int64_t *arr = work.data() + k * n;
        if (algorithm == STD_SORT)
            std::sort(arr, arr + n);
        else if (algorithm == MIN_MAX)
            min_max_quicksort(arr, n);
        else
            __gnu_parallel::sort(arr, arr + n);
    }
    double time_per_array = (omp_get_wtime() - start) / count;
    for (int64_t k = 0; k < count; ++k) {
        if (!std::is_sorted(work.begin() + k * n, work.begin() + (k + 1) * n)) {
            std::cerr << "not sorted!\n";
            exit(1);
        }
    }
    return time_per_array;
}

void print_row(int64_t x, int64_t n, int runs) {
    // for small n many arrays are sorted so that the time is measurable
    const int64_t count = std::max<int64_t>(1, 2000000 / n);
    std::vector<int64_t> data(n * count), work(n * count);
    Xoroshiro128Plus generator(3);
    for (auto &d: data)
        d = (int64_t) generator();

    std::vector<double> t[3];
    for (int i = 0; i < runs; ++i)
        for (int v = 0; v < 3; ++v)
            t[v].push_back(measure((Algorithm) v, data, work, n));
    double s = median(t[0]), m = median(t[1]), g = median(t[2]);
    std::cout << x << "," << s << "," << m << "," << g << "," << s / m << "," << s / g << std::endl;
}

int main(int argc, char **argv) {
    for (int64_t size: {0, 1, 23, 133, 1777, 57462, 786453}) {
        if (!verify_qs_correctness(size)) {
            std::cerr << "min_max_quicksort is incorrect for size " << size << "!\n";
            return 1;
        }
    }
    const std::string mode = argc > 1 ? argv[1] : "";
    const int max_threads = omp_get_num_procs();
    if (mode == "threads") {
        std::cout << "threads,std,minmax,gnu,speedup_minmax,speedup_gnu\n";
        for (int t = 1; t <= max_threads; ++t) {
            omp_set_num_threads(t);
            print_row(t, 10000000, 7);
        }
    } else if (mode == "size") {
        std::cout << "n,std,minmax,gnu,speedup_minmax,speedup_gnu\n";
        omp_set_num_threads(max_threads);
        for (int64_t n: {1000, 3000, 10000, 30000, 100000, 300000, 1000000, 3000000, 10000000, 30000000, 100000000})
            print_row(n, n, n > 10000000 ? 5 : 7);
    } else {
        std::cerr << "Usage: " << argv[0] << " threads|size\n";
        return 1;
    }
}
