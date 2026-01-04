# Bermudan Option Pricing under SABR with Longstaff–Schwartz (LSM)

This project prices a Bermudan option under the SABR stochastic volatility model using a Monte Carlo Longstaff–Schwartz regression algorithm. It includes **unit tests**, explicit validation of boundary conditions (**Ft > 0**, **alpha_t > 0**), and a **convergence study** that writes a CSV and can generate plots.

## Quick start

### Build

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

### Run unit tests (prints diagnostics + asserts)

```bash
ctest --output-on-failure
```
or 
```bash
ctest -V
```
if you want outputs even if the test pass.

### Run one pricing example

If you wanna add detail to the execution, add
```c++
pricer.setVerbose(true)
```
to the line 31 of the `src/main.cpp` file
```bash
./main
```

### Run convergence study (writes CSV)

If you run from `build/`, run:

```bash
./run_convergence ../results
```
If you wanna add detail to the execution, change
```c++
pricer.setVerbose(false)
```
to
```c++
pricer.setVerbose(ture)
```
to true at line 55 of the `src/run_convergence.cpp`.

This will create:

- `../results/convergence.csv`

and print each run’s price, standard error, and `std_error * sqrt(N)`.

### Plot convergence (optional)

From `build/`:

```bash
python3 ../scripts/plot_convergence.py ../results/convergence.csv ../results
```

This writes plots into `results/`:

- `price_vs_N_*.png`
- `stderr_vs_N_*.png`
- `se_sqrtN_*.png`

---

## Model

We simulate the SABR dynamics:

- $dF_t = \alpha_t F_t^\beta dW_t$
- $d\alpha_t = \nu \alpha_t dZ_t$
- $\mathrm{corr}(dW_t, dZ_t) = \rho$

### Discretization and boundary conditions

The project statement asks to validate boundary conditions $F_t>0$ and $\alpha_t>0$. We enforce them by design:

- **Volatility** $\alpha_t$ uses the exact lognormal update of $d\alpha_t = \nu\alpha_t dZ_t$:
  $$
  \alpha_{t+dt} = \alpha_t\exp\big(-\tfrac12\nu^2 dt + \nu\sqrt{dt}\,Z\big)
  $$
  which guarantees $\alpha_t>0$.

- **Forward** $F_t$ uses an Euler step, then applies a small floor $\varepsilon$ to guarantee positivity:
  $$
  F_{t+dt} = \max(\varepsilon,\,F_t + \alpha_t F_t^\beta \sqrt{dt}\,Z)
  $$

This makes the boundary-condition unit test stable and meaningful.

---

## Longstaff–Schwartz algorithm

At each exercise time:

1. Compute immediate exercise payoff on each path.
2. On in-the-money paths, regress discounted continuation values onto basis functions of the state variables.
3. Exercise if payoff ≥ estimated continuation value; otherwise continue.

We store exercise statistics (fraction exercised and mean exercised $F$) to make the policy interpretable.

---

## Regression basis functions

The project statement asks to test different numbers/types of basis functions. The pricer supports:

- `POLY_F_NORM`: polynomial in $x=F/K$: $1, x, x^2, ...$
- `POLY_2D`: polynomial in $(x=F/K, y=\alpha/\alpha_0)$ with total degree ≤ `degree`
- `LAGUERRE`: Laguerre polynomials in $x=F/K$

The degree is configurable, by changing 
```c ++
    struct RegressionConfig {
        BasisType basis = BasisType::POLY_F_NORM;
        int degree = 3; 
    };
```
in the LSMPricer.hpp. Or by using the method 
```c++
pricer.setRegressionConfig(cfg)
````
of the pricer.

**Stability rule:** if the number of ITM samples is smaller than the basis dimension, regression is skipped at that time step and the algorithm defaults to discounted continuation. This avoids unstable/invertible regressions.

---

## Pricing results and standard error

For each Monte Carlo run:

- `price` = mean of discounted pathwise values
- `std_dev_payoff` = sample standard deviation of discounted values
- `std_error` = `std_dev_payoff / sqrt(N)`

The convergence CSV also stores `se_sqrtN = std_error * sqrt(N)`, which should remain approximately constant as $N$ increases, demonstrating the expected $O(1/\sqrt{N})$ scaling.

---

## Unit tests and validation (matches “Testing & Validation” requirements)

- **test_random**
  - checks normal generator mean/variance
  - checks correlated normals sample correlation ≈ $\rho$

- **test_sabr**
  - checks that every simulated step satisfies $F_t>0$ and $\alpha_t>0$
  - checks consistency: if $\nu=0$, $\alpha_t$ stays constant

- **test_option**
  - checks payoff logic
  - checks exercise time → grid index mapping (crucial for LSM)

All tests print diagnostic values to stdout and still assert correctness.

---

## Convergence study

The `run_convergence` program loops over multiple values of $N$ and multiple basis configurations, writes `results/convergence.csv`, and prints each line as it runs. The plotting script generates price-vs-N and standard-error-vs-N figures.



## Parameter sensitivity study (alpha, beta, nu, rho)

To complement the convergence study, we provide a small driver that measures how the Bermudan price changes when SABR parameters are varied.

### What it runs

The program `run_sensitivity` performs:

1) **Baseline price** at the default parameters.
2) **Grid sweeps** where one parameter is varied while the others are held fixed.
3) **Local (finite-difference) sensitivities** at the baseline using **central differences** and **common random numbers** (same RNG seed for the “+” and “−” bumps) to reduce Monte Carlo noise.

### Run it (CSV output)

From `build/`:

```bash
./run_sensitivity ../results 100000 42
```

This writes:

- `../results/sensitivity.csv`

The CSV contains both the grid runs and the local finite-difference derivatives:

- `mode=GRID` rows: `param, value, price, std_error, std_dev`
- `mode=FD` rows: `param, value=h, price=dPrice/dParam` (derivative stored in the `price` column for compactness)

### Plot sensitivity (Python)

```bash
python3 ../scripts/plot_sensitivity.py ../results/sensitivity.csv ../results
```

The file `run_sensitivity.cpp` is a standalone executable that automates a reproducible “what-if” analysis of the Bermudan option price with respect to the SABR parameters, using exactly the same pricing stack as the rest of the project. It first builds a **baseline** configuration by setting `SABRSimulator::Parameters` (initial forward $F_0$, initial volatility $\alpha_0$, elasticity $\beta$, vol-of-vol $\nu$, correlation $\rho$), constructing the `BermudanOption` (strike, maturity, and exercise dates), and selecting an `LSMPricer` regression setup (basis type and polynomial degree). The program then prices this baseline with a large Monte Carlo budget (default $N=100{,}000$) to obtain a reference price and its Monte Carlo **standard error**.

Next, it performs **one-parameter grid sweeps**: for each parameter (e.g., $\alpha_0$, $\beta$, $\nu$, $\rho$), it loops over a predefined list of values, re-runs the full Longstaff–Schwartz pricing, and writes one CSV row per value so you can plot curves such as $V(\beta)$ or $V(\rho)$. Finally, it computes **local finite-difference sensitivities** around the baseline using the central-difference approximation
$$
\frac{\partial V}{\partial p} \approx \frac{V(p+h) - V(p-h)}{2h},
$$
where $h$ is a small bump size and $V(\cdot)$ is the LSM price. To reduce Monte Carlo noise in these derivatives, the bumped runs reuse the same random seed (common random numbers), so the difference $V(p+h)-V(p-h)$ cancels part of the sampling variability and produces a more stable sensitivity estimate. All baseline, sweep, and finite-difference outputs are stored in `results/sensitivity.csv` and can be visualized with `scripts/plot_sensitivity.py`.

This writes plots into `results/`:

- `sensitivity_alpha_init.png`
- `sensitivity_beta.png`
- `sensitivity_nu.png`
- `sensitivity_rho.png`
- `sensitivity_fd.png` (bar chart of local derivatives)

# bermudean_lsmc_pricer
