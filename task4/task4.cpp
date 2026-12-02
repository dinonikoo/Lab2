#include <omp.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mkl.h>

double normal_cdf(double z) {
    return 0.5 * std::erfc(-z / std::sqrt(2.0));
}

double simulate(bool use_sobol, int n, int threads, double stock, double discounted_strike,
                double spread, double exact, double& seconds) {
    double sum = 0.0;
    double drift = -0.5 * spread * spread;
    double start = omp_get_wtime();

    #pragma omp parallel num_threads(threads) reduction(+:sum)
    {
        int rank = omp_get_thread_num();
        int count = omp_get_num_threads();
        int first = static_cast<int>(1LL * n * rank / count);
        int last = static_cast<int>(1LL * n * (rank + 1) / count);

        if (first < last) {
            VSLStreamStatePtr stream = nullptr;
            vslNewStream(&stream, use_sobol ? VSL_BRNG_SOBOL : VSL_BRNG_MCG59, use_sobol ? 1 : 2027);
            if (first != 0) {
                vslSkipAheadStream(stream, first);
            }

            const int batch_size = 4096;
            double prices[batch_size];

            for (int i = first; i < last; i += batch_size) {
                int batch = std::min(batch_size, last - i);
                vdRngLognormal(VSL_RNG_METHOD_LOGNORMAL_ICDF, stream, batch,
                               prices, drift, spread, 0.0, stock);
                for (int j = 0; j < batch; ++j) {
                    if (prices[j] > discounted_strike) {
                        sum += prices[j] - discounted_strike;
                    }
                }
            }
            vslDeleteStream(&stream);
        }
    }

    seconds = omp_get_wtime() - start;
    return (spread == 0.0) ? exact : sum / n;
}

int main(int argc, char** argv) {
    if (argc != 8) {
        std::fprintf(stderr, "Use ./task4 THREADS SAMPLES S0 K T RATE SIGMA\n");
        return 1;
    }

    int threads = std::atoi(argv[1]);
    int n = std::atoi(argv[2]);
    double stock = std::atof(argv[3]);
    double strike = std::atof(argv[4]);
    double time = std::atof(argv[5]);
    double rate = std::atof(argv[6]);
    double sigma = std::atof(argv[7]);

    if (threads <= 0 || n <= 0 || stock <= 0.0 || strike <= 0.0 || time < 0.0 || sigma < 0.0) {
        std::fprintf(stderr, "Invalid parameters!");
        return 1;
    }

    double spread = sigma * std::sqrt(time);
    double rate_time = rate * time;
    double discounted_strike = strike * std::exp(-rate_time);

    double exact = std::max(stock - discounted_strike, 0.0);
    if (spread > 0.0) {
        double d1 = (std::log(stock / strike) + rate_time) / spread + 0.5 * spread;
        exact = std::max(0.0, stock * normal_cdf(d1) - discounted_strike * normal_cdf(d1 - spread));
    }

    omp_set_dynamic(0);
    std::printf("generator,samples,threads,price,black_scholes,abs_error,seconds\n");

    for (int method = 0; method < 2; ++method) {
        double seconds = 0.0;
        simulate(method == 1, threads, threads, stock, discounted_strike, spread, exact, seconds);
        double price = simulate(method == 1, n, threads, stock, discounted_strike, spread, exact, seconds);

        std::printf("%s,%d,%d,%.15g,%.15g,%.15g,%.9f\n",
                    method == 0 ? "MCG59" : "Sobol", n, threads, price, exact, std::abs(price - exact), seconds);
    }
}
