import random
import subprocess
import sys
import numpy as np
import matplotlib.pyplot as plt

# python3 plot.py <потоки> [файл_или_кол-во_точек] [seed]
threads = int(sys.argv[1]) if len(sys.argv) > 1 else 4
arg2 = sys.argv[2] if len(sys.argv) > 2 else "300"
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 42

try:
    # если файл
    with open(arg2, "r", encoding="utf-8") as f:
        nums = f.read().split()
    n = int(nums[0])
    points = [(float(nums[1 + 2 * i]), float(nums[2 + 2 * i])) for i in range(n)]
except OSError:
    # генерируем кол-во точек с указанным сидом
    n = int(arg2)
    rng = random.Random(seed)
    points = [(rng.gauss(0, 1.5), rng.gauss(0, 1.5)) for _ in range(n)]

inp = f"{len(points)}\n" + "\n".join(f"{x} {y}" for x, y in points) + "\n"
res = subprocess.run(["./task2", str(threads)], input=inp, text=True, capture_output=True, check=True)
lines = res.stdout.strip().splitlines()
m = int(lines[0])
hull = np.array([[float(v) for v in line.split()] for line in lines[1 : 1 + m]])

pts = np.array(points)
plt.figure(figsize=(6, 6))
plt.scatter(pts[:, 0], pts[:, 1], s=12)
closed = np.vstack([hull, hull[0]])
plt.plot(closed[:, 0], closed[:, 1], "r-", lw=2)
plt.scatter(hull[:, 0], hull[:, 1], color="r", s=30)
plt.axis("equal")
plt.savefig("hull.png", dpi=150)
print(f"Готово! Вершин: {m}, сохранено в hull.png")