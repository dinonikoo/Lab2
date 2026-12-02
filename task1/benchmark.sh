#!/bin/bash

# Настройки теста
EXEC="./task1"
SAMPLES=500000000
THREADS=(1 2 4 6 8 10)
RUNS=5

if [ ! -f "$EXEC" ]; then
    echo "Ошибка: исполняемый файл $EXEC не найден"
    echo "Команда для компиляции: g++ -O3 -fopenmp task1.cpp -o task1"
    exit 1
fi

echo "================================================================================"
echo "Параметры теста: Точек (SAMPLES) = $SAMPLES"
echo "Число повторений: $RUNS запусков для каждого числа потоков"
echo "================================================================================"
printf "%-10s | %-18s | %-15s | %-15s\n" "Потоки" "Среднее время (с)" "Ускорение (S)" "Эффективность (E)"
echo "--------------------------------------------------------------------------------"

time_1=0

for t in "${THREADS[@]}"; do
    total_time=0
    
    for ((i=1; i<=RUNS; i++)); do
        time_val=$($EXEC "$t" "$SAMPLES" 2>/dev/null | tail -n 1 | awk -F',' '{print $6}')
        
        if [ -z "$time_val" ]; then
            echo "Ошибка при выполнении $EXEC на потоках: $t"
            exit 1
        fi
        
        total_time=$(awk "BEGIN {print $total_time + $time_val}")
    done
    
    avg_time=$(awk "BEGIN {printf \"%.6f\", $total_time / $RUNS}")
    
    if [ "$t" -eq "${THREADS[0]}" ]; then
        time_1=$avg_time
        speedup="1.000000"
        efficiency="1.000000"
    else
        speedup=$(awk "BEGIN {printf \"%.6f\", $time_1 / $avg_time}")
        efficiency=$(awk "BEGIN {printf \"%.6f\", $speedup / $t}")
    fi
    
    printf "%-10s | %-18s | %-15s | %-15s\n" "$t" "$avg_time" "$speedup" "$efficiency"
done

echo "--------------------------------------------------------------------------------"