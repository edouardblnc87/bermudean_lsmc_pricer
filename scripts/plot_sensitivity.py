import sys
import pandas as pd
import matplotlib.pyplot as plt


def main():
    csv_path = sys.argv[1] if len(sys.argv) > 1 else "../results/sensitivity.csv"
    outdir = sys.argv[2] if len(sys.argv) > 2 else "../results"

    df = pd.read_csv(csv_path)

    #  GRID: price vs parameter value
    grid = df[df["mode"] == "GRID"].copy()
    if not grid.empty:
        for param, g in grid.groupby("param"):
            g = g.sort_values("value")
            plt.figure()
            plt.plot(g["value"], g["price"], marker="o")
            plt.xlabel(param)
            plt.ylabel("Price")
            plt.title(f"Sensitivity - {param} (GRID)")
            plt.grid(True)
            plt.tight_layout()
            plt.savefig(f"{outdir}/sensitivity_{param}.png")
            plt.close()

    #  FD: bar chart of local derivatives ---
    fd = df[df["mode"] == "FD"].copy()
    if not fd.empty:
        plt.figure()
        plt.bar(fd["param"], fd["price"])
        plt.ylabel("dPrice/dParam (central diff)")
        plt.title("Local sensitivities at baseline")
        plt.grid(True, axis="y")
        plt.tight_layout()
        plt.savefig(f"{outdir}/sensitivity_fd.png")
        plt.close()

    print(f"Wrote plots into: {outdir}")

if __name__ == "__main__":
    main()
