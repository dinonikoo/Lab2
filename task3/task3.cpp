#include <omp.h>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

int positive_int(const char* text) {
    char* end;
    errno = 0;
    long value = std::strtol(text, &end, 10);
    if (errno || end == text || *end != '\0' || value < 1 || value > 10000) {
        return 0;
    }
    return static_cast<int>(value);
}

int main(int argc, char** argv) {
    if (argc != 6 && argc != 7) {
        std::fprintf(stderr, "Usage: task3 THREADS GRID BLOCK EPSILON BOUNDARY [FIELD.csv]\n");
        return 1;
    }
    int threads = positive_int(argv[1]);
    int n = positive_int(argv[2]);
    int block = positive_int(argv[3]);
    char* eps_end;
    char* boundary_end;
    double eps = std::strtod(argv[4], &eps_end);
    double c = std::strtod(argv[5], &boundary_end);
    if (threads == 0 || n < 3 || block == 0 || eps_end == argv[4] || *eps_end ||
        boundary_end == argv[5] || *boundary_end || !std::isfinite(eps) || eps <= 0 ||
        !std::isfinite(c)) {
        std::fprintf(stderr, "Expected positive THREADS and BLOCK, GRID 3..10000, EPSILON > 0 and finite BOUNDARY.\n");
        return 1;
    }

    double pi = std::acos(-1.0);
    double h = 1.0 / (n - 1);
    int blocks = (n - 2 + block - 1) / block;
    std::vector<double> u(n * n, c);
    std::vector<double> rhs(n * n, 0.0);
    std::vector<double> block_changes(blocks * blocks, 0.0);

    // Delta(c + sin(pi*x)*sin(pi*y)) = -2*pi*pi*sin(pi*x)*sin(pi*y).
    for (int i = 1; i < n - 1; ++i) {
        for (int j = 1; j < n - 1; ++j) {
            rhs[i * n + j] = -2.0 * pi * pi * h * h *
                             std::sin(pi * i * h) * std::sin(pi * j * h);
        }
    }

    int iterations = 0;
    int actual_threads = 0;
    const int iteration_limit = 200000;
    double max_change = 0.0;
    bool done = false;
    omp_set_dynamic(0);
    double start = omp_get_wtime();

    #pragma omp parallel num_threads(threads) default(none) shared(u, rhs, block_changes, n, block, blocks, eps, iterations, actual_threads, max_change, done, iteration_limit)
    {
        #pragma omp masked
        actual_threads = omp_get_num_threads();

        while (!done) {
            for (int diagonal = 0; diagonal < 2 * blocks - 1; ++diagonal) {
                int first = diagonal < blocks ? 0 : diagonal - blocks + 1;
                int last = diagonal < blocks ? diagonal : blocks - 1;

                #pragma omp for schedule(static)
                for (int bi = first; bi <= last; ++bi) {
                    int bj = diagonal - bi;
                    int i_end = 1 + (bi + 1) * block;
                    int j_end = 1 + (bj + 1) * block;
                    if (i_end > n - 1) i_end = n - 1;
                    if (j_end > n - 1) j_end = n - 1;
                    double change = 0.0;

                    for (int i = 1 + bi * block; i < i_end; ++i) {
                        for (int j = 1 + bj * block; j < j_end; ++j) {
                            int k = i * n + j;
                            double value = 0.25 * (u[k - n] + u[k + n] +
                                                   u[k - 1] + u[k + 1] - rhs[k]);
                            double difference = std::abs(value - u[k]);
                            if (difference > change) change = difference;
                            u[k] = value;
                        }
                    }
                    block_changes[bi * blocks + bj] = change;
                }
            }

            #pragma omp single
            {
                ++iterations;
                max_change = *std::max_element(block_changes.begin(), block_changes.end());
                done = max_change < eps || iterations == iteration_limit;
            }
        }
    }

    double seconds = omp_get_wtime() - start;
    double max_error = 0.0;
    double max_residual = 0.0;
    for (int i = 1; i < n - 1; ++i) {
        for (int j = 1; j < n - 1; ++j) {
            int k = i * n + j;
            double exact = c + std::sin(pi * i * h) * std::sin(pi * j * h);
            max_error = std::max(max_error, std::abs(u[k] - exact));
            double residual = u[k - n] + u[k + n] + u[k - 1] + u[k + 1] -
                              4.0 * u[k] - rhs[k];
            max_residual = std::max(max_residual, std::abs(residual) / (h * h));
        }
    }

    std::printf("grid,block,threads,iterations,max_change,max_error,max_residual,center,seconds\n");
    std::printf("%d,%d,%d,%d,%.12g,%.12g,%.12g,%.12g,%.9f\n", n, block,
                actual_threads, iterations, max_change, max_error, max_residual,
                u[(n / 2) * n + n / 2], seconds);
    if (max_change >= eps) {
        std::fprintf(stderr, "Iteration limit reached before convergence.\n");
        return 2;
    }
    if (argc == 7) {
        std::FILE* field = std::fopen(argv[6], "w");
        if (field == nullptr) {
            std::perror(argv[6]);
            return 1;
        }
        std::fprintf(field, "x,y,heating,temperature,increase\n");
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                int k = i * n + j;
                std::fprintf(field, "%.17g,%.17g,%.17g,%.17g,%.17g\n",
                             j * h, i * h, -rhs[k] / (h * h), u[k], u[k] - c);
            }
        }
        bool write_failed = std::ferror(field) != 0;
        if (std::fclose(field) != 0 || write_failed) {
            std::fprintf(stderr, "Could not write %s\n", argv[6]);
            return 1;
        }
    }
}
