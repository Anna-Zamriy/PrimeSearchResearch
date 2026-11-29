from pathlib import Path
import csv
import sys
import matplotlib.pyplot as plt


def main() -> None:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")

    with (root / "summary.csv").open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    metrics = [
        ("median_ms", "Час, мс", "time"),
        ("speedup", "Прискорення, разів", "speedup"),
        ("efficiency_pct", "Ефективність, %", "efficiency"),
    ]

    upper_bounds = sorted({int(r["upper_exclusive"]) for r in rows})

    for key, ylabel, name in metrics:
        fig, ax = plt.subplots(figsize=(7.2, 4.2))

        for u in upper_bounds:
            series = sorted(
                (r for r in rows if int(r["upper_exclusive"]) == u),
                key=lambda r: int(r["tasks"]),
            )
            tasks = [int(r["tasks"]) for r in series]
            values = [float(r[key]) for r in series]
            label = f"N ≤ {u - 1:,}".replace(",", " ")
            ax.plot(tasks, values, marker="o", label=label)

        ax.set_xscale("log", base=2)
        ax.set_xticks([1, 2, 4, 8, 16], labels=["1", "2", "4", "8", "16"])
        ax.set_xlabel("Кількість задач (1 — послідовно)")
        ax.set_ylabel(ylabel)
        ax.grid(alpha=0.25)
        ax.legend()

        fig.tight_layout()
        fig.savefig(root / f"{name}.png", dpi=220)
        plt.close(fig)

    print("Saved time.png, speedup.png, efficiency.png")


if __name__ == "__main__":
    main()