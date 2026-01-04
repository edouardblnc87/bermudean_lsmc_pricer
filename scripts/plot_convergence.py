import sys
import pandas as pd
import matplotlib.pyplot as plt


def main():
    csv_path = sys.argv[1] if len(sys.argv) > 1 else "../results/convergence.csv"
    outdir = sys.argv[2] if len(sys.argv) > 2 else "../results"

    df = pd.read_csv(csv_path)

    # Price vs N
    for (basis, degree), g in df.groupby(["basis", "degree"]):
        g = g.sort_values("N")
        plt.figure()
        plt.plot(g["N"], g["price"], marker="o")
        # plt.xscale("log")
        plt.xlabel("N (paths, log scale)")
        plt.ylabel("Price")
        plt.title(f"Price vs N - {basis} deg={degree}")
        plt.grid(True)
        plt.tight_layout()
        plt.savefig(f"{outdir}/price_vs_N_{basis}_deg{degree}.png")
        plt.close()

    # Std error vs N
    for (basis, degree), g in df.groupby(["basis", "degree"]):
        g = g.sort_values("N")
        plt.figure()
        plt.plot(g["N"], g["std_error"], marker="o")
        # plt.xscale("log")
        # plt.yscale("log")
        plt.xlabel("N (paths, log scale)")
        plt.ylabel("Std error (log scale)")
        plt.title(f"Std error vs N - {basis} deg={degree}")
        plt.grid(True, which="both")
        plt.tight_layout()
        plt.savefig(f"{outdir}/stderr_vs_N_{basis}_deg{degree}.png")
        plt.close()

    #  O(1/sqrt(N))
    for (basis, degree), g in df.groupby(["basis", "degree"]):
        g = g.sort_values("N")
        plt.figure()
        plt.plot(g["N"], g["se_sqrtN"], marker="o")
        # plt.xscale("log")
        plt.xlabel("N (paths, log scale)")
        plt.ylabel("std_error * sqrt(N)")
        plt.title(f"Check O(1/sqrt(N)) - {basis} deg={degree}")
        plt.grid(True)
        plt.tight_layout()
        plt.savefig(f"{outdir}/se_sqrtN_{basis}_deg{degree}.png")
        plt.close()

    print(f"Wrote plots into: {outdir}")


if __name__ == "__main__":
    main()
