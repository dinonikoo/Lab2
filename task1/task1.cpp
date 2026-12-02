#include <omp.h>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

int positive_int(const char* text) {
    char* end;
    errno = 0;
    long value = std::strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value < 1 || value > INT_MAX) {
        return 0;
    }
    return static_cast<int>(value);
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "Usage: task1 THREADS SAMPLES\n");
        return 1;
    }

    int thread_count = positive_int(argv[1]);
    int n = positive_int(argv[2]);
    if (thread_count == 0 || n == 0) {
        std::fprintf(stderr, "THREADS and SAMPLES must be positive integers.\n");
        return 1;
    }

    int hits = 0;
    int actual_threads = 0;
    omp_set_dynamic(0);
    double start = omp_get_wtime();

    #pragma omp parallel num_threads(thread_count) default(none) shared(n, actual_threads) reduction(+:hits)
    {
        int my_rank = omp_get_thread_num();
        std::seed_seq seed{2026, my_rank};
        std::mt19937 generator(seed);
        std::uniform_real_distribution<double> coordinate(-1.0, 1.0);

        #pragma omp master
        actual_threads = omp_get_num_threads();

        #pragma omp for schedule(static)
        for (int i = 0; i < n; ++i) {
            double x = coordinate(generator);
            double y = coordinate(generator);
            if (x * x + y * y <= 1.0) {
                ++hits;
            }
        }
    }

    double elapsed = omp_get_wtime() - start;
    double pi = 4.0 * hits / n;
    std::printf("samples,threads,hits,pi,abs_error,seconds\n");
    std::printf("%d,%d,%d,%.12f,%.12f,%.12f\n",
                n, actual_threads, hits, pi, std::abs(pi - std::acos(-1.0)), elapsed);
    return 0;
}
