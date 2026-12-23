# Structural Reductions and Infinite-Family Proofs for OEIS A004290 (Radcliffe's Conjecture)

## 1. Scope and Summary of What Is Shown

Let `a(n)` (`OeisA4290.a n`) denote the least positive multiple of `n` whose base-10 expansion uses only the digits `0` and `1` (with `a(0) = 0`). David Radcliffe's conjecture (`OeisA4290.conjecture`, August 1, 2025) asks whether for every `k : Nat` and every `n < 10^k - 1`,

```text
a(n) < a(10^k - 1).
```

This submission is a **partial result** (`kind: writeup`) accompanied by `partial.lean`. Per Frontier rules, `partial.lean` is displayed with the writeup and is not compiled by CI for an automated `proof` verdict; it has been verified locally against Frontier's `FormalConjectures.OEIS.«4290»` environment (`leanprover/lean4:v4.33.1`) with zero `sorry`, zero warnings, zero `native_decide`, and only standard axioms (`propext`, `Classical.choice`, `Quot.sound`).

In `partial.lean`, we prove four main results:

1. **Exact Closed Form of the Benchmark (`OpenProblemsAttempt.a_ten_pow_sub_one`)**:
   For every `k : Nat`,
   ```text
   a(10^k - 1) = (10^(9*k) - 1) / 9.
   ```
   (This benchmark identity is quoted in the upstream docstring of `OeisA4290.conjecture` without formal proof; we formalize both divisibility and minimality from scratch.)

2. **Exact `(2, 5)`-Factorization Identity and Empirical Global Maximizer Family (`OpenProblemsAttempt.a_two_pow_mul_five_pow_mul`, `OpenProblemsAttempt.a_eight_mul_ten_pow_sub_one`)**:
   For every `alpha, beta, q : Nat` with `Nat.Coprime q 10`,
   ```text
   a(2^alpha * 5^beta * q) = 10^(max alpha beta) * a(q).
   ```
   As a corollary, for every `k >= 2`, the empirical worst-case maximizer `n = 8 * (10^(k - 1) - 1) < 10^k - 1` (`72, 792, 7992, ...`) has exact value
   ```text
   a(8 * (10^(k - 1) - 1)) = 1000 * ((10^(9*(k - 1)) - 1) / 9) < (10^(9*k) - 1) / 9 = a(10^k - 1),
   ```
   having `9*k - 6` base-10 digits against the `9*k`-digit repunit `a(10^k - 1)`.

3. **Carry-Free 9-Block Base-10 Ferrers Decomposition for All Periodic Small-Order Moduli (`OpenProblemsAttempt.a_lt_of_dvd_ten_pow_sub_one`)**:
   For every `1 <= d <= k` and every `n < 10^k - 1` such that `n | (10^d - 1)`,
   ```text
   a(n) < a(10^k - 1).
   ```
   In particular, Radcliffe's inequality holds unconditionally for all proper divisors of `10^k - 1` and all numbers `n < 10^k - 1` coprime to `10` whose multiplicative order `ord_n(10)` is at most `k` and divides some `d <= k` (actually for all `ord_n(10) <= k`: if `d = ord_n(10) < k`, then `n | (10^d - 1)` directly).

4. **Complete Finite Verification for `k = 0, 1, 2` in Lean 4 (`conjecture_zero`, `conjecture_one`, `conjecture_two`) and `k <= 4` Computationally**:
   We prove `OeisA4290.conjecture k` unconditionally in Lean 4 for `k = 0`, `k = 1` (`n < 9`), and `k = 2` (`n < 99`) via kernel `decide` over 12-bit binary masks. Exact breadth-first search in Python over residue graphs modulo `n` also confirms `OeisA4290.conjecture k` for `k = 3` (`n < 999`, maximum digit length `21` at `n = 792` vs `27`) and `k = 4` (`n < 9999`, maximum digit length `30` at `n = 7992` vs `36`).

---

## 2. Mathematical Reasoning

### 2.1 Why `a(10^k - 1) = (10^(9*k) - 1) / 9`

Let `R(L) = (10^L - 1) / 9` be the `L`-digit base-10 repunit. For `k >= 1`, write `B = 10^k`. Then:

```text
9 * R(9*k) = B^9 - 1 = (B - 1) * sum_{j=0}^{8} B^j.
```

Since `B = 10^k == 1 (mod 9)`, each summand `B^j == 1 (mod 9)`, so `9` divides `sum_{j=0}^{8} B^j`. Dividing by `9` shows `(10^k - 1) | R(9*k)`.

Conversely, let `m > 0` be any `{0, 1}`-digit multiple of `10^k - 1`, and suppose for contradiction that `m < R(9*k) < B^9`. Expand `m` in base `B = 10^k` into nine `k`-digit blocks:

```text
m = sum_{j=0}^{8} c_j * B^j,    0 <= c_j < 10^k.
```

Because `m` has only base-10 digits in `{0, 1}`, each block `c_j` also has only base-10 digits in `{0, 1}`, which implies `0 <= c_j <= R(k) = (10^k - 1) / 9`. If `c_j = R(k)` for every `j in {0, ..., 8}`, then `m = R(9*k)`, contradicting `m < R(9*k)`. Thus at least one block satisfies `c_j < R(k)`, and because `m > 0`, at least one block is positive:

```text
0 < sum_{j=0}^{8} c_j < 9 * R(k) = 10^k - 1.
```

Since `B^j == 1 (mod 10^k - 1)`, we have `m == sum_{j=0}^{8} c_j (mod 10^k - 1)`, making `(10^k - 1) | m` impossible. Hence `a(10^k - 1) = R(9*k)`.

### 2.2 Exact `(2, 5)`-Factorization Reduction

Suppose `m` uses only base-10 digits `0` and `1`:
- If `2 | m`, its units digit `m % 10 in {0, 1}` must be `0`, so `m = 10 * m' = 2 * (5 * m')` where `m'` also uses only digits `0` and `1`. Cancelling `2` and using `gcd(2^(alpha - 1), 5) = 1` gives by induction: `2^alpha | m => 10^alpha | m`.
- Symmetrically, `5 | m` forces `m % 10 = 0`, and `gcd(5^(beta - 1), 2) = 1` gives by induction: `5^beta | m => 10^beta | m`.

Therefore, whenever `m` is a `{0, 1}`-digit multiple of `2^alpha * 5^beta * q` with `gcd(q, 10) = 1`, `m` must be divisible by `10^(max alpha beta)`, setting up an order-preserving bijection `m' <-> 10^(max alpha beta) * m'` between `ValidMult(q)` and `ValidMult(2^alpha * 5^beta * q)`. Nonemptiness of `ValidMult(q)` follows from the pigeonhole principle on `R(0), R(1), ..., R(q) (mod q)`, since `R(v) - R(u) = 10^u * R(v - u)` and `gcd(q, 10^u) = 1`.

### 2.3 Carry-Free 9-Block Base-10 Ferrers Decomposition

A natural source of potential counterexamples to Radcliffe's conjecture is periodic resonance: when `ord_n(10)` is small (for instance `n | (10^k - 1)`), the powers `1, 10, 10^2, ... (mod n)` cycle through at most `k` residues instead of mixing across `Z / nZ`.

Our Theorem 3 rules out all such periodic small-order obstructions unconditionally:
- If `1 <= d < k` and `n | (10^d - 1)`, then `n | R(9*d)`, so `a(n) <= R(9*d) < R(9*k) = a(10^k - 1)`.
- If `d = k` and `1 <= n < 10^k - 1` with `n | (10^k - 1)`, expand `n` in base `10`:
  ```text
  n = sum_{i=0}^{k-1} digit_i * 10^i,    0 <= digit_i <= 9.
  ```
  For each row `j in {0, 1, ..., 8}`, define the `{0, 1}`-digit threshold block
  ```text
  ferrersRow(j, k, n) = sum_{i=0}^{k-1} [j < digit_i] * 10^i.
  ```
  Because each `digit_i <= 9`, adding the nine `{0, 1}`-digit numbers `ferrersRow(0, k, n), ..., ferrersRow(8, k, n)` in base 10 incurs **zero carries** at every digit position, so
  ```text
  sum_{j=0}^{8} ferrersRow(j, k, n) = n.
  ```
  Concatenating these nine `k`-digit blocks into `M = sum_{j=0}^{8} ferrersRow(j, k, n) * (10^k)^j` produces a positive `{0, 1}`-digit integer satisfying:
  1. `M == sum_{j=0}^{8} ferrersRow(j, k, n) = n == 0 (mod n)` (since `10^k == 1 (mod 10^k - 1)` and `n | (10^k - 1)`), and
  2. `M < R(9*k)` strictly (because `n < 10^k - 1 = 9 * R(k)` prevents all nine blocks from equaling `R(k)`).

---

## 3. What Remains Open

By Theorem 2 (`a_two_pow_mul_five_pow_mul`) and Theorem 3 (`a_lt_of_dvd_ten_pow_sub_one`), proving `OeisA4290.conjecture` in full reduces to proving that for every `k >= 3`, every `gamma >= 0`, and every `q > 1` with `gcd(q, 10) = 1`, `2^gamma * q < 10^k - 1`, and `ord_q(10) > k`, there exists a nonempty subset `S subset {0, 1, ..., 9*k - 1 - gamma}` (not equal to `{0, ..., 9*k - 1}` when `gamma = 0`) such that

```text
sum_{e in S} 10^e == 0 (mod q).
```

Closing this general case requires a uniform logarithmic subset-sum threshold `L(q) <= 9*k - gamma` on the geometric progression `{1, 10, 10^2, ...} (mod q)` when `ord_q(10) > k` (for example in the intermediate-order regime `k < ord_q(10) << k^2`, where neither pure periodicity nor elementary Cauchy-Davenport step-by-step `+1` growth reaches `q` within `9*k` steps without Freiman/Kneser or multiplicative-subgroup sumset bounds with explicit small constants).
