#!/bin/bash

EXE="./task4"
OUT_CSV="results.csv"

if [ ! -x "$EXE" ]; then
    echo "Ошибка: файл $EXE не найден!"
    exit 1
fi

S0=100
K=100
T=1.0
RATE=0.05
SIGMA=0.2

# Точки от 100 тыс. до 500 млн (помещаются в int, перекомпиляция не нужна)
SAMPLES_LIST=(100000 1000000 10000000 50000000 200000000 500000000)
# Потоки от 1 до 14
THREADS_LIST=(1 2 4 6 8 10 12 14)

echo "generator,samples,threads,price,black_scholes,abs_error,seconds,speedup,efficiency_pct" > "$OUT_CSV"

printf "%-8s | %-11s | %-7s | %-12s | %-12s | %-10s | %-14s\n" \
       "Gen" "Samples (N)" "Threads" "Time (s)" "Speedup" "Eff (%)" "Abs Error"
printf "%s\n" "-----------------------------------------------------------------------------------------"

for N in "${SAMPLES_LIST[@]}"; do
    T1_MCG59=""
    T1_SOBOL=""

    for P in "${THREADS_LIST[@]}"; do
        OUT=$($EXE "$P" "$N" "$S0" "$K" "$T" "$RATE" "$SIGMA")

        while IFS=',' read -r gen samples threads price bs err sec; do
            if [ "$threads" == "1" ]; then
                if [ "$gen" == "MCG59" ]; then
                    T1_MCG59="$sec"
                else
                    T1_SOBOL="$sec"
                fi
            fi

            if [ "$gen" == "MCG59" ]; then
                t1="$T1_MCG59"
            else
                t1="$T1_SOBOL"
            fi

            metrics=$(awk -v t1="$t1" -v tp="$sec" -v p="$threads" 'BEGIN {
                if (tp > 0) {
                    speedup = t1 / tp;
                    eff = (speedup / p) * 100.0;
                } else {
                    speedup = 0; eff = 0;
                }
                printf "%.4f,%.2f", speedup, eff;
            }')

            speedup=$(echo "$metrics" | cut -d',' -f1)
            eff=$(echo "$metrics" | cut -d',' -f2)

            echo "$gen,$samples,$threads,$price,$bs,$err,$sec,$speedup,$eff" >> "$OUT_CSV"

            printf "%-8s | %-11s | %-7s | %-12s | %-12s | %-9s%% | %-14s\n" \
                   "$gen" "$samples" "$threads" "$sec" "$speedup" "$eff" "$err"
        done < <(echo "$OUT" | tail -n +2)
    done
    printf "%s\n" "-----------------------------------------------------------------------------------------"
done

echo "Готово! Полные результаты сохранены в $OUT_CSV"
