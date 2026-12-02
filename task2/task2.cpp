#include <omp.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <utility>
#include <parallel/algorithm>

struct Point {
    double x, y;
};

using Hull = std::vector<int>;

long double turn(const Point& a, const Point& b, const Point& c) {
    long double bx = static_cast<long double>(b.x) - a.x;
    long double by = static_cast<long double>(b.y) - a.y;
    long double cx = static_cast<long double>(c.x) - a.x;
    long double cy = static_cast<long double>(c.y) - a.y;
    // определитель, знак определяет поворот (+ - левый, - - правый, 0 - точки на одной прямой)
    return bx * cy - by * cx;
}

int next_vertex(int i, int direction, int size) {
    return (i + direction + size) % size;
}

void tangent(const std::vector<Point>& points, const Hull& left, const Hull& right,
             int direction, int& left_pos, int& right_pos) {
    bool changed;
    do {
        changed = false;
        int next_pos = next_vertex(left_pos, direction, static_cast<int>(left.size()));
        while (next_pos != left_pos) {

            long double side = direction * turn(points[left[left_pos]], points[right[right_pos]], points[left[next_pos]]);

            if (side < 0 || (side == 0 && left[next_pos] >= left[left_pos])) {
                break;
            }
            left_pos = next_pos;
            changed = true;
            next_pos = next_vertex(left_pos, direction, static_cast<int>(left.size()));
        }

        next_pos = next_vertex(right_pos, -direction, static_cast<int>(right.size()));
        while (next_pos != right_pos) {
            long double side = direction * turn(points[left[left_pos]], points[right[right_pos]], points[right[next_pos]]);
            
            if (side < 0 || (side == 0 && right[next_pos] <= right[right_pos])) {
                break;
            }
            right_pos = next_pos;
            changed = true;
            next_pos = next_vertex(right_pos, -direction, static_cast<int>(right.size()));
        }
    } while (changed);
}

void append_arc(Hull& result, const Hull& hull, int first, int last) {
    int i = first;
    result.push_back(hull[i]);
    while (i != last) {
        i = next_vertex(i, 1, static_cast<int>(hull.size()));
        result.push_back(hull[i]);
    }
}

Hull merge_hulls(const std::vector<Point>& points, const Hull& left, const Hull& right) {
    int left_end = static_cast<int>(std::max_element(left.begin(), left.end()) - left.begin());
    int right_end = static_cast<int>(std::min_element(right.begin(), right.end()) - right.begin());
    int upper_left = left_end, upper_right = right_end;
    int lower_left = left_end, lower_right = right_end;
    tangent(points, left, right, 1, upper_left, upper_right);
    tangent(points, left, right, -1, lower_left, lower_right);

    Hull result;
    // слева берём внешнюю дугу от верхней касательной до нижней
    append_arc(result, left, upper_left, lower_left);
    // справа - от нижней касательной до верхней
    append_arc(result, right, lower_right, upper_right);
    return result;
}

Hull build_hull(const std::vector<Point>& points, int first, int last) {
    if (last - first == 1) {
        return {first};
    }
    if (last - first == 2) {
        return {first, first + 1};
    }

    int middle = first + (last - first) / 2;
    Hull left = build_hull(points, first, middle);
    Hull right = build_hull(points, middle, last);
    return merge_hulls(points, left, right);
}

Hull parallel_hull(const std::vector<Point>& points, int thread_count, int& actual_threads) {
    int n = static_cast<int>(points.size());
    const int max_blocks = 256;
    const int split_threshold = 4096;
    int blocks = 1;
    while (blocks < max_blocks && n / blocks >= split_threshold) {
        blocks *= 2;
    }
    std::vector<Hull> hulls(blocks);

    #pragma omp parallel num_threads(thread_count) default(none) shared(points, hulls, blocks, n, actual_threads)
    {
        #pragma omp master
        actual_threads = omp_get_num_threads();

        #pragma omp for schedule(static)
        for (int i = 0; i < blocks; ++i) {
            int first = static_cast<int>(1LL * i * n / blocks);
            int last = static_cast<int>(1LL * (i + 1) * n / blocks);
            hulls[i] = build_hull(points, first, last);
        }

        for (int stride = 1; stride < blocks; stride *= 2) {
            // распределение независимых пар
            #pragma omp for schedule(static)
            for (int i = 0; i < blocks / (2 * stride); ++i) {
                int left = 2 * stride * i;
                int right = left + stride;
                hulls[left] = merge_hulls(points, hulls[left], hulls[right]);
                Hull().swap(hulls[right]);
            }
        }
    }
    return std::move(hulls[0]);
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "Usage: task2 THREADS < points.txt\n");
        return 1;
    }
    char* end;
    long requested = std::strtol(argv[1], &end, 10);
    if (end == argv[1] || *end != '\0' || requested < 1 || requested >= INT_MAX) {
        std::fprintf(stderr, "THREADS must be a positive integer.\n");
        return 1;
    }

    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    if (!(std::cin >> n) || n < 1 || n > 100000000) {
        std::fprintf(stderr, "Expected 1 to 100000000 points.\n");
        return 1;
    }
    std::vector<Point> points(n);
    for (Point& point : points) {
        if (!(std::cin >> point.x >> point.y) || !std::isfinite(point.x) || !std::isfinite(point.y)) {
            std::fprintf(stderr, "Expected %d pairs of finite coordinates.\n", n);
            return 1;
        }
    }

    omp_set_dynamic(0);
    omp_set_num_threads(static_cast<int>(requested));
    double start = omp_get_wtime();
    auto by_coordinates = [](const Point& a, const Point& b) {
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    };

    __gnu_parallel::sort(points.begin(), points.end(), by_coordinates);

    double sorted = omp_get_wtime();
    int actual_threads = 0;
    Hull hull = parallel_hull(points, static_cast<int>(requested), actual_threads);
    double finished = omp_get_wtime();

    std::printf("%zu\n", hull.size());
    for (int i : hull) {
        std::printf("%.17g %.17g\n", points[i].x, points[i].y);
    }
    std::fprintf(stderr, "%d,%.9f,%.9f\n", actual_threads, finished - start, finished - sorted);
}