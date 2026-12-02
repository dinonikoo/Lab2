#!/usr/bin/env bash
set -euo pipefail

BIN="./task2"
INPUT="points_15m.txt"
OUT_CSV="results15m.csv"

THREADS_LIST=(1 2 4 8 10 12 14)
RUNS=5

if [[ ! -x "$BIN" ]]; then
    echo "Не найден исполняемый файл" >&2
    exit 1
fi

if [[ ! -f "$INPUT" ]]; then
    echo "Не найден файл с точками" >&2
    exit 1
fi

echo "threads,total_time_s,hull_time_s,total_speedup,hull_speedup,total_efficiency,hull_efficiency" > "$OUT_CSV"

printf "\n%-8s | %-13s | %-13s | %-11s | %-11s | %-11s | %-11s\n" \
    "Потоки" "Общее T (с)" "Оболочка T(с)" "Ускор.(общ)" "Ускор.(обол)" "Эффект.(общ)" "Эффект.(обол)"
printf -- "---------+---------------+---------------+-------------+-------------+-------------+-------------\n"

t1_total=""
t1_hull=""

for p in "${THREADS_LIST[@]}"; do
    sum_total=0
    sum_hull=0

    for ((r=1; r<=RUNS; r++)); do
        metrics=$("$BIN" "$p" < "$INPUT" 2>&1 >/dev/null)

        IFS=',' read -r actual_p t_tot t_hull <<< "$metrics"

        sum_total=$(awk -v a="$sum_total" -v b="$t_tot" 'BEGIN {printf "%.9f", a + b}')
        sum_hull=$(awk -v a="$sum_hull" -v b="$t_hull" 'BEGIN {printf "%.9f", a + b}')
    done

    avg_total=$(awk -v s="$sum_total" -v n="$RUNS" 'BEGIN {printf "%.9f", s / n}')
    avg_hull=$(awk -v s="$sum_hull" -v n="$RUNS" 'BEGIN {printf "%.9f", s / n}')

    if [[ "$p" -eq 1 ]]; then
        t1_total="$avg_total"
        t1_hull="$avg_hull"
    fi

    stats=$(awk -v p="$p" \
                -v t1_tot="$t1_total" -v tp_tot="$avg_total" \
                -v t1_h="$t1_hull"   -v tp_h="$avg_hull" '
        BEGIN {
            s_tot = t1_tot / tp_tot
            s_h   = t1_h   / tp_h
            e_tot = s_tot  / p
            e_h   = s_h    / p
            printf "%.4f %.4f %.4f %.4f", s_tot, s_h, e_tot, e_h
        }')
    read -r s_total s_hull e_total e_hull <<< "$stats"

    printf "%-8d | %-13.6f | %-13.6f | %-11.2f | %-11.2f | %-10.1f%% | %-10.1f%%\n" \
        "$p" "$avg_total" "$avg_hull" "$s_total" "$s_hull" \
        "$(awk -v e="$e_total" 'BEGIN {print e*100}')" \
        "$(awk -v e="$e_hull" 'BEGIN {print e*100}')"

    echo "$p,$avg_total,$avg_hull,$s_total,$s_hull,$e_total,$e_hull" >> "$OUT_CSV"
done

echo -e "\nРезультаты сохранены в $OUT_CSV"