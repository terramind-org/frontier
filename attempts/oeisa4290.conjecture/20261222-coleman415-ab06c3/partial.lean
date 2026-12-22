import FormalConjectures.OEIS.«4290»

/-!
# Partial Structural Results on OEIS A004290 (Radcliffe's Conjecture)

Machine-checked structural theorems toward `OeisA4290.conjecture`
(David Radcliffe, August 1, 2025): for every `k : ℕ` and `n < 10 ^ k - 1`,
`OeisA4290.a n < OeisA4290.a (10 ^ k - 1)`.

Main results proved in this file with zero `sorry` and standard axioms only:
1. `a_ten_pow_sub_one`: `∀ k, a (10 ^ k - 1) = (10 ^ (9 * k) - 1) / 9`.
2. `a_two_pow_mul_five_pow_mul`: for `Nat.Coprime q 10`,
   `a (2 ^ α * 5 ^ β * q) = 10 ^ max α β * a q`, together with the exact
   evaluation and strict inequality `a_eight_mul_ten_pow_sub_one` for the
   empirical global maximizer family `n = 8 * (10 ^ (k - 1) - 1)` (`k ≥ 2`).
3. `a_lt_of_dvd_ten_pow_sub_one`: carry-free 9-block base-10 Ferrers
   decomposition proving `a n < a (10 ^ k - 1)` for all `d ≤ k` and all
   `n < 10 ^ k - 1` dividing `10 ^ d - 1` (the periodic small-order cases).
4. `conjecture_zero`, `conjecture_one`, `conjecture_two`: complete
   unconditional verification of `OeisA4290.conjecture` for `k = 0, 1, 2`.
-/

open OeisA4290
open scoped BigOperators

namespace OpenProblemsAttempt

/- Section 1: Base-10 `{0, 1}`-digit arithmetic and repunits -/

/-- A natural number uses only digits `0` and `1` in base 10. -/
def IsZeroOne (m : ℕ) : Prop :=
  ∀ d ∈ Nat.digits 10 m, d = 0 ∨ d = 1

instance : DecidablePred IsZeroOne := fun m =>
  inferInstanceAs (Decidable (∀ d ∈ Nat.digits 10 m, d = 0 ∨ d = 1))

/-- Defining feasible set of positive `{0, 1}`-digit multiples of `n`. -/
def ValidMult (n : ℕ) : Set ℕ :=
  { m : ℕ | 0 < m ∧ n ∣ m ∧ IsZeroOne m }

lemma a_eq_sInf (n : ℕ) : a n = sInf (ValidMult n) := rfl

lemma isZeroOne_zero : IsZeroOne 0 := by
  simp [IsZeroOne]

lemma isZeroOne_one : IsZeroOne 1 := by
  intro d hd
  rw [Nat.digits_of_lt 10 1 (by decide) (by decide), List.mem_singleton] at hd
  exact Or.inr hd

lemma isZeroOne_iff (m : ℕ) :
    IsZeroOne m ↔ (m % 10 = 0 ∨ m % 10 = 1) ∧ IsZeroOne (m / 10) := by
  by_cases hm : m = 0
  · subst hm
    simp [isZeroOne_zero]
  · have hpos : 0 < m := Nat.pos_of_ne_zero hm
    unfold IsZeroOne
    rw [Nat.digits_def' (by decide : 1 < 10) hpos, List.forall_mem_cons]

lemma isZeroOne_add_ten_mul (r q : ℕ) (hr : r = 0 ∨ r = 1) (hq : IsZeroOne q) :
    IsZeroOne (r + 10 * q) := by
  rw [isZeroOne_iff]
  have hmod : (r + 10 * q) % 10 = r := by omega
  have hdiv : (r + 10 * q) / 10 = q := by omega
  rw [hmod, hdiv]
  exact ⟨hr, hq⟩

lemma isZeroOne_div_mod_ten_pow :
    ∀ (k m : ℕ), IsZeroOne m ↔ IsZeroOne (m % 10 ^ k) ∧ IsZeroOne (m / 10 ^ k)
  | 0, m => by
    simp [Nat.mod_one, isZeroOne_zero]
  | k + 1, m => by
    have hpow : 10 ^ (k + 1) = 10 * 10 ^ k := by ring
    have hmod_mod : (m % 10 ^ (k + 1)) % 10 = m % 10 := by
      rw [hpow, Nat.mod_mul_right_mod]
    have hmod_div : (m % 10 ^ (k + 1)) / 10 = (m / 10) % 10 ^ k := by
      rw [hpow]
      have h1 : m = (m % 10) + 10 * (m / 10) := (Nat.mod_add_div m 10).symm
      have h2 : (m / 10) = ((m / 10) % 10 ^ k) + 10 ^ k * ((m / 10) / 10 ^ k) :=
        (Nat.mod_add_div (m / 10) (10 ^ k)).symm
      have hlt1 : m % 10 < 10 := Nat.mod_lt m (by decide)
      have hlt2 : (m / 10) % 10 ^ k < 10 ^ k := Nat.mod_lt _ (Nat.pow_pos (by decide))
      have hlt3 : (m % 10) + 10 * ((m / 10) % 10 ^ k) < 10 * 10 ^ k := by nlinarith
      have heq : m % (10 * 10 ^ k) = (m % 10) + 10 * ((m / 10) % 10 ^ k) := by
        calc m % (10 * 10 ^ k)
            = ((m % 10 + 10 * ((m / 10) % 10 ^ k)) +
                (10 * 10 ^ k) * ((m / 10) / 10 ^ k)) % (10 * 10 ^ k) := by
              congr 1
              linarith
          _ = ((m % 10) + 10 * ((m / 10) % 10 ^ k)) % (10 * 10 ^ k) :=
              Nat.add_mul_mod_self_left _ _ _
          _ = (m % 10) + 10 * ((m / 10) % 10 ^ k) := Nat.mod_eq_of_lt hlt3
      rw [heq]
      omega
    have hdiv_div : m / 10 ^ (k + 1) = (m / 10) / 10 ^ k := by
      rw [hpow, Nat.div_div_eq_div_mul, mul_comm]
    rw [isZeroOne_iff m, isZeroOne_div_mod_ten_pow k (m / 10),
      isZeroOne_iff (m % 10 ^ (k + 1)), hmod_mod, hmod_div, hdiv_div, and_assoc]

lemma isZeroOne_add_ten_pow_mul {k c q : ℕ} (hc_lt : c < 10 ^ k)
    (hc : IsZeroOne c) (hq : IsZeroOne q) :
    IsZeroOne (c + 10 ^ k * q) := by
  rw [isZeroOne_div_mod_ten_pow k]
  have hpos : 0 < 10 ^ k := Nat.pow_pos (by decide)
  have hmod : (c + 10 ^ k * q) % 10 ^ k = c := by
    rw [Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt hc_lt]
  have hdiv : (c + 10 ^ k * q) / 10 ^ k = q := by
    rw [mul_comm (10 ^ k) q, Nat.add_mul_div_right _ _ hpos, Nat.div_eq_of_lt hc_lt, zero_add]
  rw [hmod, hdiv]
  exact ⟨hc, hq⟩

/-- The `L`-digit base-10 repunit `(10 ^ L - 1) / 9`. -/
def repunit (L : ℕ) : ℕ :=
  (10 ^ L - 1) / 9

lemma nine_mul_repunit : ∀ L : ℕ, 9 * repunit L = 10 ^ L - 1
  | 0 => rfl
  | L + 1 => by
    have hdiv : 9 ∣ 10 ^ (L + 1) - 1 := by
      have ih := nine_mul_repunit L
      have hpos : 1 ≤ 10 ^ L := Nat.one_le_pow L 10 (by decide)
      refine ⟨10 * repunit L + 1, ?_⟩
      have hstep : 10 ^ (L + 1) - 1 = 10 * (10 ^ L - 1) + 9 := by
        rw [pow_succ']
        omega
      omega
    unfold repunit
    exact Nat.mul_div_cancel' hdiv

lemma repunit_succ (L : ℕ) : repunit (L + 1) = 1 + 10 * repunit L := by
  have h1 := nine_mul_repunit (L + 1)
  have h2 := nine_mul_repunit L
  have hpos : 1 ≤ 10 ^ L := Nat.one_le_pow L 10 (by decide)
  have hpow : 10 ^ (L + 1) = 10 * 10 ^ L := by ring
  omega

lemma repunit_lt_ten_pow (L : ℕ) : repunit L < 10 ^ L := by
  have h := nine_mul_repunit L
  have hpos : 1 ≤ 10 ^ L := Nat.one_le_pow L 10 (by decide)
  omega

lemma repunit_pos {L : ℕ} (hL : 0 < L) : 0 < repunit L := by
  rcases Nat.exists_eq_succ_of_ne_zero hL.ne' with ⟨t, rfl⟩
  rw [repunit_succ]
  omega

lemma repunit_strictMono : StrictMono repunit := by
  refine strictMono_nat_of_lt_succ (fun L => ?_)
  rw [repunit_succ]
  omega

lemma isZeroOne_repunit : ∀ L : ℕ, IsZeroOne (repunit L)
  | 0 => isZeroOne_zero
  | L + 1 => by
    rw [repunit_succ]
    exact isZeroOne_add_ten_mul 1 (repunit L) (Or.inr rfl) (isZeroOne_repunit L)

lemma le_repunit_of_lt_ten_pow :
    ∀ {k m : ℕ}, IsZeroOne m → m < 10 ^ k → m ≤ repunit k
  | 0, m, _, hlt => by
    simp [repunit] at hlt ⊢
    omega
  | k + 1, m, h01, hlt => by
    rw [isZeroOne_iff] at h01
    have hpow : 10 ^ (k + 1) = 10 * 10 ^ k := by ring
    have hdiv_lt : m / 10 < 10 ^ k := by omega
    have ih := le_repunit_of_lt_ten_pow h01.2 hdiv_lt
    have hmod_le : m % 10 ≤ 1 := by omega
    have hm_eq : m = m % 10 + 10 * (m / 10) := (Nat.mod_add_div m 10).symm
    rw [repunit_succ]
    omega

/- Section 2: Exact closed form `a (10 ^ k - 1) = (10 ^ (9 * k) - 1) / 9` -/

lemma ten_pow_mod_sub_one (k j : ℕ) (hk : 1 ≤ k) :
    (10 ^ k) ^ j % (10 ^ k - 1) = 1 := by
  have h10 : 10 ≤ 10 ^ k := by
    calc 10 = 10 ^ 1 := by ring
      _ ≤ 10 ^ k := Nat.pow_le_pow_right (by decide) hk
  have hgt : 1 < 10 ^ k - 1 := by omega
  have hbase : 10 ^ k ≡ 1 [MOD (10 ^ k - 1)] := by
    change 10 ^ k % (10 ^ k - 1) = 1 % (10 ^ k - 1)
    rw [Nat.mod_eq_of_lt hgt]
    have hsplit : 10 ^ k = 1 + (10 ^ k - 1) * 1 := by omega
    nth_rw 1 [hsplit]
    rw [Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt hgt]
  have hpow := hbase.pow j
  simpa [Nat.ModEq, Nat.mod_eq_of_lt hgt] using hpow

lemma geom_nine_identity (B : ℕ) (hB : 1 ≤ B) :
    (B - 1) * (∑ j ∈ Finset.range 9, B ^ j) = B ^ 9 - 1 := by
  have hB9 : 1 ≤ B ^ 9 := Nat.one_le_pow 9 B hB
  simp only [Finset.sum_range_succ, Finset.range_zero, Finset.sum_empty, zero_add]
  zify [hB, hB9]
  ring

lemma dvd_repunit_nine_mul (k : ℕ) : (10 ^ k - 1) ∣ repunit (9 * k) := by
  rcases Nat.eq_zero_or_pos k with rfl | hk
  · simp [repunit]
  · let S : ℕ := ∑ j ∈ Finset.range 9, (10 ^ k) ^ j
    have hpos : 1 ≤ 10 ^ k := Nat.one_le_pow k 10 (by decide)
    have hgeom : (10 ^ k - 1) * S = 10 ^ (9 * k) - 1 := by
      have h1 := geom_nine_identity (10 ^ k) hpos
      have h9 : (10 ^ k) ^ 9 = 10 ^ (9 * k) := by rw [← pow_mul, mul_comm]
      rw [← h9]
      exact h1
    have hS9 : 9 ∣ S := by
      apply Nat.dvd_of_mod_eq_zero
      have hmod1 : ∀ j : ℕ, (10 ^ k) ^ j % 9 = 1 := by
        intro j
        have hb : 10 ≡ 1 [MOD 9] := by decide
        have hkj : (10 ^ k) ^ j ≡ 1 [MOD 9] := by
          simpa using (hb.pow k).pow j
        simpa [Nat.ModEq] using hkj
      have hSmod : S % 9 = (∑ j ∈ Finset.range 9, ((10 ^ k) ^ j % 9)) % 9 :=
        Finset.sum_nat_mod (Finset.range 9) 9 (fun j => (10 ^ k) ^ j)
      rw [hSmod]
      simp [hmod1]
    rcases hS9 with ⟨q, hq⟩
    refine ⟨q, ?_⟩
    have h9rep := nine_mul_repunit (9 * k)
    have hmul : 9 * ((10 ^ k - 1) * q) = 9 * repunit (9 * k) := by
      calc 9 * ((10 ^ k - 1) * q)
          = (10 ^ k - 1) * (9 * q) := by ring
        _ = (10 ^ k - 1) * S := by rw [← hq]
        _ = 10 ^ (9 * k) - 1 := hgeom
        _ = 9 * repunit (9 * k) := h9rep.symm
    omega

/-- Base-`B` expansion into `r` blocks for any `m < B ^ r`. -/
lemma base_block_decomp (B : ℕ) (hB : 0 < B) :
    ∀ (r m : ℕ), m < B ^ r →
      m = ∑ j ∈ Finset.range r, ((m / B ^ j) % B) * B ^ j
  | 0, m, hlt => by
    simp at hlt
    simp [hlt]
  | r + 1, m, hlt => by
    rw [Finset.sum_range_succ']
    simp only [pow_zero, Nat.div_one]
    have hdiv_lt : m / B < B ^ r := by
      rw [Nat.div_lt_iff_lt_mul hB, ← pow_succ]
      exact hlt
    have ih := base_block_decomp B hB r (m / B) hdiv_lt
    have hsum :
        (∑ k ∈ Finset.range r, (m / B ^ (k + 1) % B) * B ^ (k + 1)) =
          B * ∑ k ∈ Finset.range r, ((m / B) / B ^ k % B) * B ^ k := by
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl (fun k _ => ?_)
      have hdiv_eq : m / B ^ (k + 1) = (m / B) / B ^ k := by
        rw [pow_succ', Nat.div_div_eq_div_mul]
      rw [hdiv_eq, pow_succ']
      ring
    rw [hsum, ← ih]
    linarith [Nat.mod_add_div m B]

lemma repunit_nine_mul_eq_blocks (k : ℕ) :
    repunit (9 * k) = ∑ j ∈ Finset.range 9, repunit k * (10 ^ k) ^ j := by
  let RHS := ∑ j ∈ Finset.range 9, repunit k * (10 ^ k) ^ j
  have hpos : 1 ≤ 10 ^ k := Nat.one_le_pow k 10 (by decide)
  have h9 : 9 * RHS = 10 ^ (9 * k) - 1 := by
    dsimp [RHS]
    rw [Finset.mul_sum]
    have hterm : ∀ j : ℕ, 9 * (repunit k * (10 ^ k) ^ j) = (10 ^ k - 1) * (10 ^ k) ^ j := by
      intro j
      calc 9 * (repunit k * (10 ^ k) ^ j)
          = (9 * repunit k) * (10 ^ k) ^ j := by ring
        _ = (10 ^ k - 1) * (10 ^ k) ^ j := by rw [nine_mul_repunit]
    simp_rw [hterm, ← Finset.mul_sum, geom_nine_identity (10 ^ k) hpos]
    have hpow : (10 ^ k) ^ 9 = 10 ^ (9 * k) := by rw [← pow_mul, mul_comm]
    rw [hpow]
  have h9L := nine_mul_repunit (9 * k)
  omega

lemma isZeroOne_block (k j m : ℕ) (h01 : IsZeroOne m) :
    IsZeroOne ((m / (10 ^ k) ^ j) % 10 ^ k) := by
  have hpow : (10 ^ k) ^ j = 10 ^ (k * j) := (pow_mul 10 k j).symm
  rw [hpow]
  have h1 := ((isZeroOne_div_mod_ten_pow (k * j) m).mp h01).2
  exact ((isZeroOne_div_mod_ten_pow k (m / 10 ^ (k * j))).mp h1).1

/-- **Theorem 1**: Exact closed form of `OeisA4290.a (10 ^ k - 1)` for all `k : ℕ`. -/
theorem a_ten_pow_sub_one (k : ℕ) :
    a (10 ^ k - 1) = (10 ^ (9 * k) - 1) / 9 := by
  rcases Nat.eq_zero_or_pos k with rfl | hk
  · simpa using a_0
  · change sInf (ValidMult (10 ^ k - 1)) = repunit (9 * k)
    refine IsLeast.csInf_eq
      ⟨⟨repunit_pos (by omega), dvd_repunit_nine_mul k, isZeroOne_repunit _⟩, ?_⟩
    intro m hm
    by_contra! hlt
    rcases hm with ⟨hm_pos, hm_dvd, hm_01⟩
    let B := 10 ^ k
    have hB_pos : 0 < B := Nat.pow_pos (by decide)
    have hm_lt_pow : m < B ^ 9 := by
      have hrep_lt : repunit (9 * k) < 10 ^ (9 * k) := repunit_lt_ten_pow (9 * k)
      have hB9 : B ^ 9 = 10 ^ (9 * k) := by dsimp [B]; rw [← pow_mul, mul_comm]
      omega
    have hm_decomp := base_block_decomp B hB_pos 9 m hm_lt_pow
    let c : ℕ → ℕ := fun j => (m / B ^ j) % B
    have hc_le : ∀ j ∈ Finset.range 9, c j ≤ repunit k := by
      intro j _
      refine le_repunit_of_lt_ten_pow ?_ (Nat.mod_lt _ hB_pos)
      exact isZeroOne_block k j m hm_01
    have hnot_all_eq : ¬ ∀ j ∈ Finset.range 9, c j = repunit k := by
      intro hall
      have heq : m = repunit (9 * k) := by
        rw [hm_decomp, repunit_nine_mul_eq_blocks k]
        refine Finset.sum_congr rfl (fun j hj => ?_)
        change c j * B ^ j = repunit k * B ^ j
        rw [hall j hj]
      omega
    push Not at hnot_all_eq
    rcases hnot_all_eq with ⟨j₀, hj₀, hne₀⟩
    have hlt₀ : c j₀ < repunit k := lt_of_le_of_ne (hc_le j₀ hj₀) hne₀
    have hsum_lt : ∑ j ∈ Finset.range 9, c j < 10 ^ k - 1 := by
      have h1 : ∑ j ∈ Finset.range 9, c j < ∑ _j ∈ Finset.range 9, repunit k :=
        Finset.sum_lt_sum hc_le ⟨j₀, hj₀, hlt₀⟩
      have h2 : ∑ _j ∈ Finset.range 9, repunit k = 10 ^ k - 1 := by
        simp [nine_mul_repunit]
      omega
    have hsum_pos : 0 < ∑ j ∈ Finset.range 9, c j := by
      by_contra! hzero
      have hall0 : ∀ j ∈ Finset.range 9, c j = 0 :=
        Finset.sum_eq_zero_iff.mp (Nat.le_zero.mp hzero)
      have hm0 : m = 0 := by
        rw [hm_decomp]
        refine Finset.sum_eq_zero (fun j hj => ?_)
        change c j * B ^ j = 0
        rw [hall0 j hj, zero_mul]
      omega
    have hmod_eq : m % (10 ^ k - 1) = (∑ j ∈ Finset.range 9, c j) % (10 ^ k - 1) := by
      nth_rw 1 [hm_decomp]
      rw [Finset.sum_nat_mod]
      conv_rhs => rw [Finset.sum_nat_mod]
      congr 1
      refine Finset.sum_congr rfl (fun j _ => ?_)
      have hpow1 : B ^ j % (10 ^ k - 1) = 1 := ten_pow_mod_sub_one k j hk
      change (c j * B ^ j) % (10 ^ k - 1) = c j % (10 ^ k - 1)
      rw [Nat.mul_mod, hpow1, mul_one, Nat.mod_mod]
    have hmod0 : m % (10 ^ k - 1) = 0 := Nat.mod_eq_zero_of_dvd hm_dvd
    rw [hmod0, Nat.mod_eq_of_lt hsum_lt] at hmod_eq
    omega

/- Section 3: Exact `(2, 5)`-factorization reduction and empirical maximizer family -/

lemma ten_pow_dvd_of_two_pow_dvd :
    ∀ (α m : ℕ), IsZeroOne m → 2 ^ α ∣ m → 10 ^ α ∣ m
  | 0, _, _, _ => by simp
  | α + 1, m, h01, hdvd => by
    have h2 : 2 ∣ m := dvd_trans (by rw [pow_succ']; exact dvd_mul_right 2 (2 ^ α)) hdvd
    have hiff := (isZeroOne_iff m).mp h01
    have hmod0 : m % 10 = 0 := by omega
    have hm_eq : m = 10 * (m / 10) := by omega
    have h2mul : 2 * 2 ^ α ∣ 2 * (5 * (m / 10)) := by
      calc 2 * 2 ^ α = 2 ^ (α + 1) := by ring
        _ ∣ m := hdvd
        _ = 2 * (5 * (m / 10)) := by omega
    have hdvd5 : 2 ^ α ∣ 5 * (m / 10) :=
      (Nat.mul_dvd_mul_iff_left (by decide : 0 < 2)).mp h2mul
    have hcop : Nat.Coprime (2 ^ α) 5 := Nat.Coprime.pow_left α (by decide)
    have hdvd_div : 2 ^ α ∣ m / 10 := hcop.dvd_of_dvd_mul_left hdvd5
    have ih := ten_pow_dvd_of_two_pow_dvd α (m / 10) hiff.2 hdvd_div
    rw [pow_succ', hm_eq]
    exact Nat.mul_dvd_mul_left 10 ih

lemma ten_pow_dvd_of_five_pow_dvd :
    ∀ (β m : ℕ), IsZeroOne m → 5 ^ β ∣ m → 10 ^ β ∣ m
  | 0, _, _, _ => by simp
  | β + 1, m, h01, hdvd => by
    have h5 : 5 ∣ m := dvd_trans (by rw [pow_succ']; exact dvd_mul_right 5 (5 ^ β)) hdvd
    have hiff := (isZeroOne_iff m).mp h01
    have hmod0 : m % 10 = 0 := by omega
    have hm_eq : m = 10 * (m / 10) := by omega
    have h5mul : 5 * 5 ^ β ∣ 5 * (2 * (m / 10)) := by
      calc 5 * 5 ^ β = 5 ^ (β + 1) := by ring
        _ ∣ m := hdvd
        _ = 5 * (2 * (m / 10)) := by omega
    have hdvd2 : 5 ^ β ∣ 2 * (m / 10) :=
      (Nat.mul_dvd_mul_iff_left (by decide : 0 < 5)).mp h5mul
    have hcop : Nat.Coprime (5 ^ β) 2 := Nat.Coprime.pow_left β (by decide)
    have hdvd_div : 5 ^ β ∣ m / 10 := hcop.dvd_of_dvd_mul_left hdvd2
    have ih := ten_pow_dvd_of_five_pow_dvd β (m / 10) hiff.2 hdvd_div
    rw [pow_succ', hm_eq]
    exact Nat.mul_dvd_mul_left 10 ih

lemma ten_pow_max_dvd_of_two_five_dvd {α β m : ℕ} (h01 : IsZeroOne m)
    (h2 : 2 ^ α ∣ m) (h5 : 5 ^ β ∣ m) :
    10 ^ max α β ∣ m := by
  rcases le_total α β with h | h
  · rw [max_eq_right h]
    exact ten_pow_dvd_of_five_pow_dvd β m h01 h5
  · rw [max_eq_left h]
    exact ten_pow_dvd_of_two_pow_dvd α m h01 h2

lemma repunit_sub {u v : ℕ} (huv : u ≤ v) :
    repunit v - repunit u = 10 ^ u * repunit (v - u) := by
  have h1 := nine_mul_repunit v
  have h2 := nine_mul_repunit u
  have h3 := nine_mul_repunit (v - u)
  have hpow : 10 ^ v = 10 ^ u * 10 ^ (v - u) := by
    rw [← pow_add, Nat.add_sub_of_le huv]
  have hpos_u : 1 ≤ 10 ^ u := Nat.one_le_pow u 10 (by decide)
  have hpos_vu : 1 ≤ 10 ^ (v - u) := Nat.one_le_pow (v - u) 10 (by decide)
  have hle : repunit u ≤ repunit v := repunit_strictMono.monotone huv
  have hmul9 : 9 * (repunit v - repunit u) = 9 * (10 ^ u * repunit (v - u)) := by
    have hsub1 : (10 ^ v - 1) - (10 ^ u - 1) = 10 ^ v - 10 ^ u := by
      have hpos_v : 1 ≤ 10 ^ v := Nat.one_le_pow v 10 (by decide)
      omega
    have hsub2 : 10 ^ u * 10 ^ (v - u) - 10 ^ u = 10 ^ u * (10 ^ (v - u) - 1) := by
      rw [Nat.mul_sub_left_distrib, mul_one]
    calc 9 * (repunit v - repunit u)
        = 9 * repunit v - 9 * repunit u := Nat.mul_sub_left_distrib 9 _ _
      _ = (10 ^ v - 1) - (10 ^ u - 1) := by rw [h1, h2]
      _ = 10 ^ v - 10 ^ u := hsub1
      _ = 10 ^ u * 10 ^ (v - u) - 10 ^ u := by rw [hpow]
      _ = 10 ^ u * (10 ^ (v - u) - 1) := hsub2
      _ = 10 ^ u * (9 * repunit (v - u)) := by rw [h3]
      _ = 9 * (10 ^ u * repunit (v - u)) := by ring
  omega

lemma exists_repunit_validMult_of_coprime {q : ℕ} (hq : Nat.Coprime q 10) :
    ∃ L : ℕ, 0 < L ∧ L ≤ q ∧ repunit L ∈ ValidMult q := by
  have hq_pos : 0 < q := by
    by_contra! h0
    have hq0 : q = 0 := Nat.le_zero.mp h0
    subst hq0
    simp at hq
  let f : Fin (q + 1) → Fin q := fun i => ⟨repunit i.val % q, Nat.mod_lt _ hq_pos⟩
  have hcard : Fintype.card (Fin q) < Fintype.card (Fin (q + 1)) := by simp
  obtain ⟨i, j, hij, hfeq⟩ := Fintype.exists_ne_map_eq_of_card_lt f hcard
  have hmod_eq : repunit i.val % q = repunit j.val % q := congrArg Fin.val hfeq
  have hne : i.val ≠ j.val := Fin.val_ne_of_ne hij
  have hwlog : ∃ u v : ℕ, u < v ∧ v ≤ q ∧ repunit u % q = repunit v % q := by
    rcases lt_or_gt_of_ne hne with hlt | hgt
    · exact ⟨i.val, j.val, hlt, Nat.lt_succ_iff.mp j.isLt, hmod_eq⟩
    · exact ⟨j.val, i.val, hgt, Nat.lt_succ_iff.mp i.isLt, hmod_eq.symm⟩
  rcases hwlog with ⟨u, v, huv, hv_le, hmod⟩
  refine ⟨v - u, by omega, by omega, repunit_pos (by omega), ?_, isZeroOne_repunit _⟩
  have hle : repunit u ≤ repunit v := repunit_strictMono.monotone (le_of_lt huv)
  have hdvd_sub : q ∣ repunit v - repunit u := by
    have hu := (Nat.mod_add_div (repunit u) q).symm
    have hv := (Nat.mod_add_div (repunit v) q).symm
    refine ⟨repunit v / q - repunit u / q, ?_⟩
    rw [Nat.mul_sub_left_distrib]
    omega
  rw [repunit_sub (le_of_lt huv)] at hdvd_sub
  exact (hq.pow_right u).dvd_of_dvd_mul_left hdvd_sub

/-- **Theorem 2**: Exact `(2, 5)`-factorization formula for `OeisA4290.a`. -/
theorem a_two_pow_mul_five_pow_mul (α β q : ℕ) (hq : Nat.Coprime q 10) :
    a (2 ^ α * 5 ^ β * q) = 10 ^ max α β * a q := by
  obtain ⟨L, _, _, hL_mem⟩ := exists_repunit_validMult_of_coprime hq
  have haq_mem : a q ∈ ValidMult q := Nat.sInf_mem ⟨repunit L, hL_mem⟩
  rcases haq_mem with ⟨haq_pos, haq_dvd, haq_01⟩
  let γ := max α β
  change sInf (ValidMult (2 ^ α * 5 ^ β * q)) = 10 ^ γ * a q
  refine IsLeast.csInf_eq ⟨⟨?_, ?_, ?_⟩, ?_⟩
  · exact Nat.mul_pos (Nat.pow_pos (by decide)) haq_pos
  · have h25 : 2 ^ α * 5 ^ β ∣ 10 ^ γ := by
      have h10 : (10 : ℕ) ^ γ = 2 ^ γ * 5 ^ γ := by
        change (2 * 5) ^ γ = 2 ^ γ * 5 ^ γ
        exact mul_pow 2 5 γ
      rw [h10]
      exact mul_dvd_mul (Nat.pow_dvd_pow 2 (le_max_left α β))
        (Nat.pow_dvd_pow 5 (le_max_right α β))
    exact mul_dvd_mul h25 haq_dvd
  · have hrew : 10 ^ γ * a q = 0 + 10 ^ γ * a q := (zero_add _).symm
    rw [hrew]
    exact isZeroOne_add_ten_pow_mul (Nat.pow_pos (by decide)) isZeroOne_zero haq_01
  · intro m hm
    rcases hm with ⟨hm_pos, hm_dvd, hm_01⟩
    have h2 : 2 ^ α ∣ m := dvd_trans ⟨5 ^ β * q, by ring⟩ hm_dvd
    have h5 : 5 ^ β ∣ m := dvd_trans ⟨2 ^ α * q, by ring⟩ hm_dvd
    have hq_m : q ∣ m := dvd_trans ⟨2 ^ α * 5 ^ β, by ring⟩ hm_dvd
    have h10 : 10 ^ γ ∣ m := ten_pow_max_dvd_of_two_five_dvd hm_01 h2 h5
    rcases h10 with ⟨m', rfl⟩
    have hm'_pos : 0 < m' := by
      by_contra! h0
      have hm'0 : m' = 0 := Nat.le_zero.mp h0
      subst hm'0
      simp at hm_pos
    have hm'_01 : IsZeroOne m' := by
      have hdiv : (10 ^ γ * m') / 10 ^ γ = m' :=
        Nat.mul_div_right m' (Nat.pow_pos (by decide))
      have hsplit := ((isZeroOne_div_mod_ten_pow γ (10 ^ γ * m')).mp hm_01).2
      rwa [hdiv] at hsplit
    have hm'_dvd : q ∣ m' := (hq.pow_right γ).dvd_of_dvd_mul_left hq_m
    have hle : a q ≤ m' := Nat.sInf_le ⟨hm'_pos, hm'_dvd, hm'_01⟩
    exact Nat.mul_le_mul_left (10 ^ γ) hle

lemma coprime_ten_pow_sub_one {m : ℕ} (hm : 1 ≤ m) :
    Nat.Coprime (10 ^ m - 1) 10 := by
  rw [Nat.coprime_iff_gcd_eq_one]
  let g := Nat.gcd (10 ^ m - 1) 10
  change g = 1
  have hd1 : g ∣ 10 ^ m - 1 := Nat.gcd_dvd_left _ _
  have hd2 : g ∣ 10 ^ m := by
    rcases Nat.exists_eq_succ_of_ne_zero (by omega : m ≠ 0) with ⟨t, rfl⟩
    rw [pow_succ']
    exact dvd_mul_of_dvd_left (Nat.gcd_dvd_right _ _) (10 ^ t)
  have hpos : 1 ≤ 10 ^ m := Nat.one_le_pow m 10 (by decide)
  have hd_sub : g ∣ 10 ^ m - (10 ^ m - 1) := Nat.dvd_sub hd2 hd1
  have hsub : 10 ^ m - (10 ^ m - 1) = 1 := by omega
  rw [hsub] at hd_sub
  exact Nat.eq_one_of_dvd_one hd_sub

/-- **Corollary**: Exact value and Radcliffe inequality for the empirical worst-case
maximizer family `n = 8 * (10 ^ (k - 1) - 1)` for all `k ≥ 2` (`72, 792, 7992, ...`). -/
theorem a_eight_mul_ten_pow_sub_one (k : ℕ) (hk : 2 ≤ k) :
    a (8 * (10 ^ (k - 1) - 1)) = 1000 * ((10 ^ (9 * (k - 1)) - 1) / 9) ∧
      a (8 * (10 ^ (k - 1) - 1)) < a (10 ^ k - 1) := by
  have hcop : Nat.Coprime (10 ^ (k - 1) - 1) 10 := coprime_ten_pow_sub_one (by omega)
  have hrew : 8 * (10 ^ (k - 1) - 1) = 2 ^ 3 * 5 ^ 0 * (10 ^ (k - 1) - 1) := by ring
  have heval : a (8 * (10 ^ (k - 1) - 1)) = 1000 * ((10 ^ (9 * (k - 1)) - 1) / 9) := by
    rw [hrew, a_two_pow_mul_five_pow_mul 3 0 _ hcop, a_ten_pow_sub_one (k - 1)]
    norm_num
  refine ⟨heval, ?_⟩
  rw [heval, a_ten_pow_sub_one k]
  change 1000 * repunit (9 * (k - 1)) < repunit (9 * k)
  have h1 := nine_mul_repunit (9 * (k - 1))
  have h2 := nine_mul_repunit (9 * k)
  have hpow : 10 ^ (9 * k) = 10 ^ 9 * 10 ^ (9 * (k - 1)) := by
    have h9k : 9 * k = 9 + 9 * (k - 1) := by omega
    rw [h9k, pow_add]
  have hpos : 1 ≤ 10 ^ (9 * (k - 1)) := Nat.one_le_pow _ 10 (by decide)
  omega

/- Section 4: Carry-free 9-block base-10 Ferrers decomposition for divisors of `10 ^ d - 1` -/

/-- Row `j` (`0 ≤ j < 9`) of the `k`-digit base-10 Ferrers decomposition of `m`. -/
def ferrersRow (j : ℕ) : ℕ → ℕ → ℕ
  | 0, _ => 0
  | k + 1, m => (if j < m % 10 then 1 else 0) + 10 * ferrersRow j k (m / 10)

lemma isZeroOne_ferrersRow (j : ℕ) : ∀ (k m : ℕ), IsZeroOne (ferrersRow j k m)
  | 0, _ => isZeroOne_zero
  | k + 1, m => by
    rw [ferrersRow]
    refine isZeroOne_add_ten_mul _ _ ?_ (isZeroOne_ferrersRow j k (m / 10))
    split_ifs <;> simp

lemma ferrersRow_le_repunit (j : ℕ) : ∀ (k m : ℕ), ferrersRow j k m ≤ repunit k
  | 0, _ => by simp [ferrersRow, repunit]
  | k + 1, m => by
    rw [ferrersRow, repunit_succ]
    have ih := ferrersRow_le_repunit j k (m / 10)
    split_ifs <;> omega

lemma ferrersRow_lt_ten_pow (j k m : ℕ) : ferrersRow j k m < 10 ^ k :=
  lt_of_le_of_lt (ferrersRow_le_repunit j k m) (repunit_lt_ten_pow k)

lemma sum_indicator_nine {r : ℕ} (hr : r < 10) :
    (∑ j ∈ Finset.range 9, if j < r then 1 else 0) = r := by
  interval_cases r <;> decide

lemma sum_ferrersRow :
    ∀ (k m : ℕ), m < 10 ^ k → ∑ j ∈ Finset.range 9, ferrersRow j k m = m
  | 0, m, hlt => by
    simp at hlt
    simp [ferrersRow, hlt]
  | k + 1, m, hlt => by
    simp only [ferrersRow]
    rw [Finset.sum_add_distrib, ← Finset.mul_sum]
    have hr : m % 10 < 10 := Nat.mod_lt m (by decide)
    have hpow : 10 ^ (k + 1) = 10 * 10 ^ k := by ring
    have hdiv_lt : m / 10 < 10 ^ k := by omega
    rw [sum_indicator_nine hr, sum_ferrersRow k (m / 10) hdiv_lt]
    exact Nat.mod_add_div m 10

lemma isZeroOne_block_sum {k : ℕ} :
    ∀ (r : ℕ) (c : ℕ → ℕ), (∀ j, c j < 10 ^ k) → (∀ j, IsZeroOne (c j)) →
      IsZeroOne (∑ j ∈ Finset.range r, c j * (10 ^ k) ^ j)
  | 0, _, _, _ => by
    simp [isZeroOne_zero]
  | r + 1, c, hlt, h01 => by
    rw [Finset.sum_range_succ']
    simp only [pow_zero, mul_one]
    have hfactor :
        (∑ x ∈ Finset.range r, c (x + 1) * (10 ^ k) ^ (x + 1)) =
          10 ^ k * ∑ x ∈ Finset.range r, c (x + 1) * (10 ^ k) ^ x := by
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl (fun x _ => ?_)
      rw [pow_succ']
      ring
    rw [add_comm, hfactor]
    refine isZeroOne_add_ten_pow_mul (hlt 0) (h01 0) ?_
    exact isZeroOne_block_sum r (fun x => c (x + 1)) (fun j => hlt (j + 1)) (fun j => h01 (j + 1))

/-- **Theorem 3**: Radcliffe's inequality `a n < a (10 ^ k - 1)` holds unconditionally
for every `1 ≤ d ≤ k` and every `n < 10 ^ k - 1` dividing `10 ^ d - 1` (covering all proper
divisors of `10 ^ k - 1` and all periodic small-order divisors). -/
theorem a_lt_of_dvd_ten_pow_sub_one {k d n : ℕ} (hd_pos : 1 ≤ d) (hd : d ≤ k)
    (hn : n < 10 ^ k - 1) (hdvd : n ∣ 10 ^ d - 1) :
    a n < a (10 ^ k - 1) := by
  have hk_pos : 1 ≤ k := le_trans hd_pos hd
  rw [a_ten_pow_sub_one k]
  change a n < repunit (9 * k)
  rcases Nat.eq_zero_or_pos n with rfl | hn_pos
  · rw [a_0]
    exact repunit_pos (by omega)
  · rcases lt_or_eq_of_le hd with hd_lt | hd_eq
    · have hmem : repunit (9 * d) ∈ ValidMult n :=
        ⟨repunit_pos (by omega), dvd_trans hdvd (dvd_repunit_nine_mul d), isZeroOne_repunit _⟩
      have hle : a n ≤ repunit (9 * d) := Nat.sInf_le hmem
      exact lt_of_le_of_lt hle (repunit_strictMono (by omega))
    · rw [hd_eq] at hdvd
      let M : ℕ := ∑ j ∈ Finset.range 9, ferrersRow j k n * (10 ^ k) ^ j
      have hn_lt_pow : n < 10 ^ k := by omega
      have hsum_n : ∑ j ∈ Finset.range 9, ferrersRow j k n = n :=
        sum_ferrersRow k n hn_lt_pow
      have hM_01 : IsZeroOne M :=
        isZeroOne_block_sum 9 (fun j => ferrersRow j k n)
          (fun j => ferrersRow_lt_ten_pow j k n)
          (fun j => isZeroOne_ferrersRow j k n)
      have hM_pos : 0 < M := by
        by_contra! hM0
        have hall0 : ∀ j ∈ Finset.range 9, ferrersRow j k n * (10 ^ k) ^ j = 0 :=
          Finset.sum_eq_zero_iff.mp (Nat.le_zero.mp hM0)
        have hpow_pos : ∀ j : ℕ, 0 < (10 ^ k) ^ j := fun j =>
          Nat.pow_pos (Nat.pow_pos (by decide))
        have hrow0 : ∀ j ∈ Finset.range 9, ferrersRow j k n = 0 := by
          intro j hj
          rcases mul_eq_zero.mp (hall0 j hj) with h0 | h0
          · exact h0
          · exact absurd h0 (hpow_pos j).ne'
        have hn0 : n = 0 := by
          rw [← hsum_n]
          exact Finset.sum_eq_zero hrow0
        omega
      have hM_lt : M < repunit (9 * k) := by
        rw [repunit_nine_mul_eq_blocks k]
        have hle : ∀ j ∈ Finset.range 9,
            ferrersRow j k n * (10 ^ k) ^ j ≤ repunit k * (10 ^ k) ^ j :=
          fun j _ => Nat.mul_le_mul_right _ (ferrersRow_le_repunit j k n)
        have hnot_all : ¬ ∀ j ∈ Finset.range 9, ferrersRow j k n = repunit k := by
          intro hall
          have heq : n = 10 ^ k - 1 := by
            rw [← hsum_n, Finset.sum_congr rfl (fun j hj => hall j hj)]
            simp [nine_mul_repunit]
          omega
        push Not at hnot_all
        rcases hnot_all with ⟨j₀, hj₀, hne₀⟩
        have hlt₀ : ferrersRow j₀ k n < repunit k :=
          lt_of_le_of_ne (ferrersRow_le_repunit j₀ k n) hne₀
        have hpow_pos : 0 < (10 ^ k) ^ j₀ := Nat.pow_pos (Nat.pow_pos (by decide))
        exact Finset.sum_lt_sum hle
          ⟨j₀, hj₀, Nat.mul_lt_mul_of_pos_right hlt₀ hpow_pos⟩
      have hM_mod : M % (10 ^ k - 1) = n % (10 ^ k - 1) := by
        dsimp [M]
        rw [Finset.sum_nat_mod]
        conv_rhs => rw [← hsum_n, Finset.sum_nat_mod]
        congr 1
        refine Finset.sum_congr rfl (fun j _ => ?_)
        have hpow1 : (10 ^ k) ^ j % (10 ^ k - 1) = 1 := ten_pow_mod_sub_one k j hk_pos
        rw [Nat.mul_mod, hpow1, mul_one, Nat.mod_mod]
      have hle_n_M : n ≤ M := by
        rw [← hsum_n]
        refine Finset.sum_le_sum (fun j _ => ?_)
        have hp1 : 1 ≤ (10 ^ k) ^ j := Nat.one_le_pow j (10 ^ k) (Nat.pow_pos (by decide))
        nlinarith
      have h10_dvd_M : (10 ^ k - 1) ∣ M - n := by
        have h1 := (Nat.mod_add_div M (10 ^ k - 1)).symm
        have h2 := (Nat.mod_add_div n (10 ^ k - 1)).symm
        refine ⟨M / (10 ^ k - 1) - n / (10 ^ k - 1), ?_⟩
        rw [Nat.mul_sub_left_distrib]
        omega
      have hn_dvd_M : n ∣ M := by
        have hn_sub : n ∣ M - n := dvd_trans hdvd h10_dvd_M
        have hadd : M = (M - n) + n := (Nat.sub_add_cancel hle_n_M).symm
        rw [hadd]
        exact dvd_add hn_sub dvd_rfl
      have hle_a : a n ≤ M := Nat.sInf_le ⟨hM_pos, hn_dvd_M, hM_01⟩
      exact lt_of_le_of_lt hle_a hM_lt

/- Section 5: Complete unconditional verification of `OeisA4290.conjecture` for `k = 0, 1, 2` -/

/-- Decode an `L`-bit binary mask directly into a base-10 `{0, 1}`-digit integer. -/
def binToDec : ℕ → ℕ → ℕ
  | 0, _ => 0
  | L + 1, mask => (mask % 2) + 10 * binToDec L (mask / 2)

lemma isZeroOne_binToDec : ∀ (L mask : ℕ), IsZeroOne (binToDec L mask)
  | 0, _ => isZeroOne_zero
  | L + 1, mask => by
    rw [binToDec]
    refine isZeroOne_add_ten_mul _ _ ?_ (isZeroOne_binToDec L (mask / 2))
    omega

lemma binToDec_le_repunit : ∀ (L mask : ℕ), binToDec L mask ≤ repunit L
  | 0, _ => by simp [binToDec, repunit]
  | L + 1, mask => by
    rw [binToDec, repunit_succ]
    have ih := binToDec_le_repunit L (mask / 2)
    omega

lemma binToDec_pos : ∀ {L mask : ℕ}, 0 < mask → mask < 2 ^ L → 0 < binToDec L mask
  | 0, mask, hpos, hlt => by simp at hlt; omega
  | L + 1, mask, hpos, hlt => by
    rw [binToDec]
    by_cases hdiv : 0 < mask / 2
    · have hpow : 2 ^ (L + 1) = 2 * 2 ^ L := by ring
      have hlt' : mask / 2 < 2 ^ L := by omega
      have ih := binToDec_pos hdiv hlt'
      omega
    · have hmod : mask % 2 = 1 := by omega
      omega

/-- 12-bit binary masks for `0 ≤ n ≤ 99` arranged as a 10x10 table (`n = 10 * i + j`)
so kernel `decide` traverses lists of length at most 10. -/
def maskGrid10x10 : List (List ℕ) :=
  [ [0, 1, 2, 7, 4, 2, 14, 9, 8, 511],
    [2, 3, 28, 9, 18, 14, 16, 29, 1022, 25],
    [4, 21, 6, 53, 56, 4, 18, 895, 36, 109],
    [14, 59, 32, 63, 58, 18, 2044, 7, 50, 21],
    [8, 31, 42, 109, 12, 1022, 106, 19, 112, 97],
    [4, 35, 36, 35, 1790, 6, 72, 25, 218, 223],
    [28, 37, 118, 991, 64, 18, 126, 107, 116, 133],
    [18, 19, 4088, 17, 14, 28, 100, 9, 42, 147],
    [16, 1021, 62, 43, 84, 58, 218, 215, 24, 213],
    [1022, 9, 212, 131, 38, 50, 224, 225, 194, 0] ]

/-- Mask lookup for `0 ≤ n < 99`. -/
def maskOf (n : ℕ) : ℕ :=
  (maskGrid10x10.getD (n / 10) []).getD (n % 10) 0

lemma mask_k1_ok :
    ∀ n : Fin 9, n.val = 0 ∨
      (0 < maskOf n.val ∧ maskOf n.val < 2 ^ 4 ∧
        n.val ∣ binToDec 4 (maskOf n.val)) := by
  decide

lemma mask_k2_grid_ok :
    ∀ i : Fin 10, ∀ j : Fin 10,
      let n := 10 * i.val + j.val
      n = 0 ∨ n = 99 ∨
        (0 < maskOf n ∧ maskOf n < 2 ^ 12 ∧ n ∣ binToDec 12 (maskOf n)) := by
  decide

/-- **Theorem 4a**: `OeisA4290.conjecture` holds for `k = 0`. -/
theorem conjecture_zero : ∀ n < 10 ^ 0 - 1, a n < a (10 ^ 0 - 1) := by
  intro n hn
  simp at hn

/-- **Theorem 4b**: `OeisA4290.conjecture` holds unconditionally for `k = 1` (`n < 9`). -/
theorem conjecture_one : ∀ n < 10 ^ 1 - 1, a n < a (10 ^ 1 - 1) := by
  intro n hn
  rw [a_ten_pow_sub_one 1]
  change a n < repunit 9
  have hn9 : n < 9 := by norm_num at hn; exact hn
  rcases mask_k1_ok ⟨n, hn9⟩ with hn0 | ⟨hpos, hlt, hdvd⟩
  · simp only at hn0
    subst hn0
    rw [a_0]
    exact repunit_pos (by decide)
  · let w := binToDec 4 (maskOf n)
    have hw_mem : w ∈ ValidMult n :=
      ⟨binToDec_pos hpos hlt, hdvd, isZeroOne_binToDec 4 _⟩
    have hle : a n ≤ w := Nat.sInf_le hw_mem
    have hw_lt : w < repunit 9 :=
      lt_of_le_of_lt (binToDec_le_repunit 4 _) (repunit_strictMono (by decide))
    exact lt_of_le_of_lt hle hw_lt

/-- **Theorem 4c**: `OeisA4290.conjecture` holds unconditionally for `k = 2` (`n < 99`). -/
theorem conjecture_two : ∀ n < 10 ^ 2 - 1, a n < a (10 ^ 2 - 1) := by
  intro n hn
  rw [a_ten_pow_sub_one 2]
  change a n < repunit 18
  have hn99 : n < 99 := by norm_num at hn; exact hn
  have hi : n / 10 < 10 := by omega
  have hj : n % 10 < 10 := Nat.mod_lt n (by decide)
  have hgrid := mask_k2_grid_ok ⟨n / 10, hi⟩ ⟨n % 10, hj⟩
  have hn_eq : 10 * (n / 10) + n % 10 = n := Nat.div_add_mod n 10
  dsimp only at hgrid
  rw [hn_eq] at hgrid
  rcases hgrid with hn0 | hn_eq99 | ⟨hpos, hlt, hdvd⟩
  · subst hn0
    rw [a_0]
    exact repunit_pos (by decide)
  · omega
  · let w := binToDec 12 (maskOf n)
    have hw_mem : w ∈ ValidMult n :=
      ⟨binToDec_pos hpos hlt, hdvd, isZeroOne_binToDec 12 _⟩
    have hle : a n ≤ w := Nat.sInf_le hw_mem
    have hw_lt : w < repunit 18 :=
      lt_of_le_of_lt (binToDec_le_repunit 12 _) (repunit_strictMono (by decide))
    exact lt_of_le_of_lt hle hw_lt

end OpenProblemsAttempt
