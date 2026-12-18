# Parallel DES Password Cracker (OpenMP)

Shared-memory parallel dictionary attack against traditional salted UNIX DES (`crypt_r`) password hashes, implemented in **C++17** with **OpenMP** and benchmarked on the `rockyou.txt` dataset.

## Repository Structure

```text
.
├── CMakeLists.txt              # CMake build configuration (Release & Sanitizer profiles)
├── main.cpp                    # Benchmark harness (strong/weak scaling & scheduling suites)
├── sequential_algorithm.h/.cpp # Single-threaded baseline search using crypt_r
├── parallel_algorithm.h/.cpp   # OpenMP parallel search with early exit
├── scripts/
│   ├── plot_results.py         # Generates plots from benchmark CSV outputs
│   └── requirements.txt        # Python dependencies for plotting
└── .gitignore                  # Excludes build artifacts, IDE files, and rockyou.txt
```

Running the benchmark executable writes three CSV files into the current working directory:
- `strong_scaling_results.csv`
- `weak_scaling_results.csv`
- `scheduling_results.csv`

## Prerequisites

- **OS:** Linux (tested on Ubuntu 22.04 LTS under WSL2)
- **Compiler:** C++17-compatible compiler with OpenMP support (e.g., Clang/LLVM with `libomp`, or GCC)
- **Build System:** CMake >= 3.22.1
- **Libraries:** POSIX `libcrypt` development headers (`crypt.h` / `-lcrypt`; on Debian/Ubuntu: `libcrypt-dev`)
- **Optional (Sanitizers):** `lld` linker (`-fuse-ld=lld` is enabled when `-DSANITIZE` is specified)
- **Optional (Plotting):** Python 3 with the packages listed in `scripts/requirements.txt` (`numpy>=1.24`, `pandas>=2.0`, `matplotlib>=3.7`)

## Dataset Setup

The `rockyou.txt` wordlist is **not** included in this repository (ignored via `.gitignore`).

1. Obtain `rockyou.txt` from a public security research source (e.g., Kaggle or SecLists).
2. Place `rockyou.txt` in the **working directory** from which you launch the executable (for example, in the repository root if running `./build/des-cracker`).

The program loads all entries into memory (`reserve(15,000,000)`) before any timed region begins.

## Build Instructions

### Release Build (Benchmarking)

```bash
cmake -B build
cmake --build build -j
```

### Sanitizer Build (Correctness / Race Detection)

Pass `-DSANITIZE` with `thread`, `address`, or `undefined`:

```bash
cmake -B build-tsan -DSANITIZE=thread
cmake --build build-tsan -j
```

> **Note (WSL2):** Running ThreadSanitizer under WSL2 may require lowering ASLR mmap entropy (`sudo sysctl vm.mmap_rnd_bits=28`) and ignoring uninstrumented OpenMP runtime libraries (`TSAN_OPTIONS="ignore_noninstrumented_modules=1"`).

## Running Benchmarks & Generating Plots

### 1. Run the Benchmark Suite

From the directory containing `rockyou.txt`:

```bash
./build/des-cracker
```

The harness sequentially executes:
1. Sequential baseline & Strong Scaling sweep
2. Weak Scaling sweep
3. OpenMP scheduling policies comparison

and saves aggregated metrics (`Target,Threads,Mean,Min,Max,StDev`) to the three CSV files.

### 2. Generate Plots

```bash
pip install -r scripts/requirements.txt
python3 scripts/plot_results.py \
  --strong strong_scaling_results.csv \
  --weak weak_scaling_results.csv \
  --sched scheduling_results.csv \
  --outdir plots
```

This generates `strong_scaling.png`, `weak_scaling.png`, and `scheduling_comparison.png` inside `plots/`.

## Experimental Parameters

All parameters are configured in `main.cpp`, `sequential_algorithm.cpp`, and `parallel_algorithm.cpp`:

| Parameter | Value(s) | Description |
| :--- | :--- | :--- |
| Salt | `"ab"` | Fixed 2-character DES salt (known *a priori*) |
| Runs per configuration | `7` (`2` warm-up + `5` timed) | First `2` discarded; last `5` timed via `omp_get_wtime()` |
| Thread counts (`p`) | `1, 2, 4, 8, 10, 12, 16, 32` | Sweeps up to oversubscription beyond 12 logical threads |
| Strong scaling targets (`L`) | `1,000,000`, `7,000,000`, `14,000,000` | Adjusted forward if needed to avoid 8-byte DES prefix collisions |
| Scaling OpenMP schedule | `omp_sched_dynamic`, chunk `1000` | Set via `omp_set_schedule()` with `schedule(runtime)` |
| Weak scaling target (`L(p)`) | `400,000 * p` | Constant nominal workload per thread (collision-free) |
| Scheduling sweep threads | `10` | Fixed at physical core count (`physical_cores = 10`) |
| Scheduling sweep targets (`L`) | `1,000,000`, `14,000,000` | Early-exit vs. near-worst-case target |
| Scheduling policies | `Static_Default`, `Static_1000`, `Static_10000`, `Dynamic_1000`, `Dynamic_10000`, `Guided_1000` | Contiguous static, interleaved static, dynamic, and guided |
