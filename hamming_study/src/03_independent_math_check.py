#!/usr/bin/env python3
"""
03_independent_math_check.py
Tuong ung tep trong bao cao PDF: check_independent.py (Muc 3.9 & Muc 5.6)

Muc dich:
  Kiem chung doc lap 100% bang Python thuan (khong dung chung logic mat na bit
  cua C++, khong can thu vien ngoai) cho toan bo ket qua ly thuyet trong bao cao:
    1. Tinh chat dai so & phan bo trong so Hamming (7,4) va mo rong (8,4) (Muc 2.2-2.4, 4.3).
    2. Cach dem 9/9/3 cho 21 mau hai loi va cong thuc xap xi BER ~ 9*p^2 (Muc 3.5).
    3. Bang BER ly thuyet chinh xac tren 128 mau loi, P_khoi va ma lap 3 lan (Muc 5.4).
    4. Doi chieu cheo voi file du lieu mo phong results/ber_simulation_results.csv (neu co).
    5. BER kenh nhieu cum Markov 2 trang thai bang liet ke truc tiep 2^7 chuoi trang thai (Muc 4.4).
    6. Hoi quy tuyen tinh log-log (binh phuong toi thieu) cho so lieu lam tron, so lieu
       thuc nghiem chua lam tron va so lieu ly thuyet chinh xac (Muc 4.7).
"""

from collections import Counter
import csv
from fractions import Fraction
from itertools import product
import math
from pathlib import Path


# ============================================================================
# 1. Dinh nghia ma tran G, H dang he thong tren F_2 bang danh sach thuan
# ============================================================================
G_MAT = [
    [1, 0, 0, 0, 1, 1, 0],
    [0, 1, 0, 0, 1, 0, 1],
    [0, 0, 1, 0, 0, 1, 1],
    [0, 0, 0, 1, 1, 1, 1],
]

H_MAT = [
    [1, 1, 0, 1, 1, 0, 0],
    [1, 0, 1, 1, 0, 1, 0],
    [0, 1, 1, 1, 0, 0, 1],
]


def vec_mat_mul_f2(vec, mat):
    """Nhan vector hang voi ma tran tren F_2."""
    n_cols = len(mat[0])
    return [
        sum(vec[i] * mat[i][j] for i in range(len(vec))) % 2
        for j in range(n_cols)
    ]


def mat_vec_mul_f2(mat, vec):
    """Nhan ma tran voi vector cot tren F_2."""
    return [
        sum(row[j] * vec[j] for j in range(len(vec))) % 2
        for row in mat
    ]


def encode_hamming74(msg4):
    return vec_mat_mul_f2(msg4, G_MAT)


def syndrome_hamming74(word7):
    return tuple(mat_vec_mul_f2(H_MAT, word7))


# Anh xa cot thu j (0..6) cua H -> chi so bit can sua
H_COLUMN_TO_INDEX = {
    tuple(H_MAT[row][col] for row in range(3)): col
    for col in range(7)
}


def decode_hamming74(word7):
    """Giai ma bang hoi chung (Dinh ly 3), tra ve 4 bit du lieu dau tien."""
    s = syndrome_hamming74(word7)
    corrected = list(word7)
    if s != (0, 0, 0):
        flip_pos = H_COLUMN_TO_INDEX[s]
        corrected[flip_pos] ^= 1
    return corrected[:4]


def check_algebra_and_weights():
    print("=== 1. KIEM TRA DAI SO & PHAN BO TRONG SO (MUC 2 & BAI 3) ===")
    # Kiem tra G * H^T = 0 (mod 2)
    for i in range(4):
        for k in range(3):
            dot = sum(G_MAT[i][j] * H_MAT[k][j] for j in range(7)) % 2
            assert dot == 0, f"G*H^T khac 0 tai ({i}, {k})"

    codewords_74 = [encode_hamming74(list(m)) for m in product((0, 1), repeat=4)]
    weights_74 = Counter(sum(c) for c in codewords_74)
    d_min_74 = min(sum(c) for c in codewords_74 if any(c))

    # Mo rong (8,4) bang bit chan le toan cuc
    codewords_84 = [c + [sum(c) % 2] for c in codewords_74]
    weights_84 = Counter(sum(c) for c in codewords_84)
    d_min_84 = min(sum(c) for c in codewords_84 if any(c))

    print(f"  G * H^T = 0 (mod 2)            : DAT")
    print(f"  Phan bo trong so Hamming (7,4) : {dict(sorted(weights_74.items()))}, d_min = {d_min_74}")
    print(f"  Phan bo trong so mo rong (8,4) : {dict(sorted(weights_84.items()))}, d_min = {d_min_84}")

    assert dict(weights_74) == {0: 1, 3: 7, 4: 7, 7: 1}
    assert d_min_74 == 3
    assert dict(weights_84) == {0: 1, 4: 14, 8: 1}
    assert d_min_84 == 4


def check_double_error_993_rule():
    print("\n=== 2. KIEM TRA CACH DEM 9/9/3 & CONG THUC BER ~ 9*p^2 (MUC 3.5) ===")
    double_err_hist = Counter()
    total_data_bit_errors = 0
    total_double_patterns = 0

    for err in product((0, 1), repeat=7):
        if sum(err) == 2:
            total_double_patterns += 1
            wrong_data_bits = sum(decode_hamming74(err))
            double_err_hist[wrong_data_bits] += 1
            total_data_bit_errors += wrong_data_bits

    avg_wrong_bits = Fraction(total_data_bit_errors, total_double_patterns)
    leading_coeff = Fraction(21, 1) * avg_wrong_bits / Fraction(4, 1)

    print(f"  Tong so mau 2 loi C(7,2)       : {total_double_patterns}")
    print(f"  Phan bo so bit du lieu sai     : {dict(sorted(double_err_hist.items()))}")
    print(f"  Trung binh bit du lieu sai     : {avg_wrong_bits} (= {float(avg_wrong_bits):.6f})")
    print(f"  He so bac 2 cua BER            : 21 * ({avg_wrong_bits}) / 4 = {leading_coeff} => BER ~ {leading_coeff}*p^2")

    assert total_double_patterns == 21
    assert dict(double_err_hist) == {1: 9, 2: 9, 3: 3}
    assert avg_wrong_bits == Fraction(12, 7)
    assert leading_coeff == Fraction(9, 1)


def exact_hamming74_ber(p):
    """Tong chinh xac tren 2^7 = 128 mau loi (Muc 3.5)."""
    ber = 0.0
    for err in product((0, 1), repeat=7):
        wt = sum(err)
        prob = (p ** wt) * ((1.0 - p) ** (7 - wt))
        wrong_data_bits = sum(decode_hamming74(err))
        ber += prob * (wrong_data_bits / 4.0)
    return ber


def exact_block_error_prob(p):
    """P_khoi = 1 - (1-p)^7 - 7*p*(1-p)^6 (Muc 3.5)."""
    return 1.0 - ((1.0 - p) ** 7) - 7.0 * p * ((1.0 - p) ** 6)


def exact_rep3_ber(p):
    """BER ma lap 3 lan (giai ma theo da so): 3*p^2*(1-p) + p^3."""
    return 3.0 * (p ** 2) * (1.0 - p) + (p ** 3)


def check_ber_table_and_csv(csv_path: Path):
    print("\n=== 3. BANG BER LY THUYET (128 MAU LOI), P_KHOI & MA LAP 3 (MUC 5.4) ===")
    p_values = [0.001, 0.01, 0.02, 0.05, 0.1, 0.2]
    exact_map = {}

    header = (
        f"  {'p':>7} | {'Hamming(LT)':>12} | {'9*p^2':>12} | "
        f"{'P_khoi':>12} | {'Ma lap 3':>12}"
    )
    print(header)
    print("  " + "-" * (len(header) - 2))
    for p in p_values:
        ber_ex = exact_hamming74_ber(p)
        ber_9p2 = 9.0 * p * p
        p_blk = exact_block_error_prob(p)
        ber_r3 = exact_rep3_ber(p)
        exact_map[p] = ber_ex
        print(
            f"  {p:7.3g} | {ber_ex:12.6e} | {ber_9p2:12.6e} | "
            f"{p_blk:12.6e} | {ber_r3:12.6e}"
        )

    # Doi chieu voi ket qua mo phong C++ trong CSV (neu ton tai)
    sim_map = {}
    if csv_path.exists():
        print(f"\n  [Doi chieu cheo voi tep CSV mo phong: {csv_path.as_posix()}]")
        with csv_path.open("r", encoding="utf-8", newline="") as f:
            reader = csv.DictReader(f)
            for row in reader:
                p = float(row["p"])
                sim_ber = float(row["hamming_mo_phong"])
                cpp_th = float(row["hamming_ly_thuyet"])
                py_th = exact_hamming74_ber(p)
                sim_map[p] = sim_ber

                # Sai lech giua C++ ly thuyet va Python ly thuyet (CSV in 6 chu so thap phan khoa hoc)
                rel_diff_th = abs(cpp_th - py_th) / py_th
                assert rel_diff_th < 1e-5, f"Lech ly thuyet C++/Python tai p={p}: {cpp_th} vs {py_th}"

                # Tinh z-score xap xi cho sai lech Monte Carlo tren 4*10^6 bit
                expected_err_bits = py_th * 4_000_000.0
                observed_err_bits = sim_ber * 4_000_000.0
                poisson_sigma = math.sqrt(expected_err_bits)
                z_score = (observed_err_bits - expected_err_bits) / poisson_sigma
                print(
                    f"    p={p:<5g} | C++ sim={sim_ber:.6e} | Py LT={py_th:.6e} "
                    f"| sai khac LT={rel_diff_th:.2e} | z_Poisson={z_score:+.2f}"
                )
    else:
        print(f"\n  (Chua tim thay tep CSV tai {csv_path.as_posix()}, bo qua doi chieu CSV)")

    return exact_map, sim_map


def check_markov_burst_channel():
    print("\n=== 4. KENH NHIEU CUM MARKOV 2 TRANG THAI (MUC 4.4 / BAI 4) ===")
    # Ma tran chuyen cot ngau nhien P (cot j la phan bo sau khi dang o trang thai j)
    # Trang thai 0 = Tot (G), Trang thai 1 = Xau (B)
    P = [
        [0.9, 0.3],
        [0.1, 0.7],
    ]
    q_flip = [0.0, 0.2]
    pi_stat = [0.75, 0.25]

    # Kiem tra phan phoi dung P * pi = pi
    p_pi_0 = P[0][0] * pi_stat[0] + P[0][1] * pi_stat[1]
    p_pi_1 = P[1][0] * pi_stat[0] + P[1][1] * pi_stat[1]
    assert abs(p_pi_0 - pi_stat[0]) < 1e-12 and abs(p_pi_1 - pi_stat[1]) < 1e-12

    p_bar = pi_stat[0] * q_flip[0] + pi_stat[1] * q_flip[1]
    assert abs(p_bar - 0.05) < 1e-12

    # Tinh BER truc tiep theo dinh nghia trong Bao cao (Muc 4.4c):
    # cong tren toan bo 2^7 = 128 chuoi trang thai (sigma_1..sigma_7) va 128 mau loi
    def compute_markov_ber_bruteforce(init_dist):
        # Buoc 1: tinh xac suat tung chuoi trang thai sigma = (s0..s6)
        state_probs = []
        for seq in product((0, 1), repeat=7):
            pr = init_dist[seq[0]]
            for t in range(6):
                pr *= P[seq[t + 1]][seq[t]]
            state_probs.append((seq, pr))

        # Buoc 2: voi moi mau loi e, cong xac suat phat sinh tu moi chuoi trang thai
        total_ber = 0.0
        total_prob_check = 0.0
        for err in product((0, 1), repeat=7):
            pr_e = 0.0
            for seq, pr_seq in state_probs:
                emit_pr = 1.0
                for t in range(7):
                    st = seq[t]
                    emit_pr *= q_flip[st] if err[t] == 1 else (1.0 - q_flip[st])
                    if emit_pr == 0.0:
                        break
                pr_e += pr_seq * emit_pr
            total_prob_check += pr_e
            wrong_data_bits = sum(decode_hamming74(err))
            total_ber += pr_e * (wrong_data_bits / 4.0)

        assert abs(total_prob_check - 1.0) < 1e-12
        return total_ber

    ber_burst_stationary = compute_markov_ber_bruteforce([0.75, 0.25])
    ber_burst_start_good = compute_markov_ber_bruteforce([1.0, 0.0])
    ber_iid_pbar = exact_hamming74_ber(p_bar)
    ratio = ber_burst_stationary / ber_iid_pbar

    print(f"  Phan phoi dung pi                 : ({pi_stat[0]:.2f}, {pi_stat[1]:.2f}), p_bar = {p_bar:.4f}")
    print(f"  BER kenh doc lap (p = 0.05)       : {ber_iid_pbar:.6f} (Bao cao: 0.0194)")
    print(f"  BER kenh cum (dau = pi)           : {ber_burst_stationary:.6f} (Bao cao: 0.0325)")
    print(f"  BER kenh cum (dau = trang thai Tot): {ber_burst_start_good:.6f} (Bao cao: 0.0153)")
    print(f"  Ti so BER(cum) / BER(doc lap)     : {ratio:.4f}x (Bao cao: ~1.67x)")

    assert abs(ber_iid_pbar - 0.0194) < 1e-4
    assert abs(ber_burst_stationary - 0.0325) < 1e-4
    assert abs(ber_burst_start_good - 0.0153) < 1e-4
    assert ratio > 1.5


def ordinary_least_squares_line(ks, ys):
    """Giai phuong trinh chuan A^T A x = A^T y cho mo hinh y = a + b*k."""
    n = len(ks)
    s_k = sum(ks)
    s_k2 = sum(k * k for k in ks)
    s_y = sum(ys)
    s_ky = sum(k * y for k, y in zip(ks, ys))
    det = n * s_k2 - s_k * s_k
    a = (s_k2 * s_y - s_k * s_ky) / det
    b = (n * s_ky - s_k * s_y) / det
    residuals = [y - (a + b * k) for k, y in zip(ks, ys)]
    rss = sum(r * r for r in residuals)
    return a, b, residuals, rss


def check_log_log_regression(exact_map, sim_map):
    print("\n=== 5. HOI QUY LOG-LOG BINH PHUONG TOI THIEU (MUC 4.7 / BAI 7) ===")
    ks = [0, 1, 2]
    ps_reg = [0.001, 0.01, 0.1]

    # (a) Du lieu lam tron 2 chu so trong de Bai 7 cua bao cao
    y_rounded = [-5.12, -3.05, -1.17]
    a_r, b_r, res_r, rss_r = ordinary_least_squares_line(ks, y_rounded)
    print(f"  [So lieu lam tron Bai 7]  y = {a_r:.6f} + {b_r:.6f}*k, ||rho||^2 = {rss_r:.6f}")
    assert abs(b_r - 1.975) < 1e-12
    assert abs(a_r - (-30.53 / 6.0)) < 1e-12
    assert abs(rss_r - (2166.0 / 360000.0)) < 1e-12
    # Kiem tra A^T * rho = 0
    assert abs(sum(res_r)) < 1e-12
    assert abs(sum(k * r for k, r in zip(ks, res_r))) < 1e-12

    # (b) Du lieu ly thuyet chinh xac (128 mau loi) tren cung 3 muc p
    y_exact = [math.log10(exact_map[p]) for p in ps_reg]
    a_e, b_e, _, rss_e = ordinary_least_squares_line(ks, y_exact)
    print(f"  [Ly thuyet 128 mau loi]   y = {a_e:.6f} + {b_e:.6f}*k, ||rho||^2 = {rss_e:.6f} (Bao cao: b = 1.936)")
    assert abs(b_e - 1.936) < 0.001

    # (c) Du lieu mo phong chua lam tron (tu CSV neu co)
    if all(p in sim_map for p in ps_reg):
        y_sim_raw = [math.log10(sim_map[p]) for p in ps_reg]
        a_s, b_s, _, rss_s = ordinary_least_squares_line(ks, y_sim_raw)
        print(
            f"  [Mo phong chua lam tron]  y_raw = {[round(v, 5) for v in y_sim_raw]}\n"
            f"                            y = {a_s:.6f} + {b_s:.6f}*k, ||rho||^2 = {rss_s:.6f}"
        )


def main():
    repo_root = Path(__file__).resolve().parent.parent
    csv_path = repo_root / "results" / "ber_simulation_results.csv"

    check_algebra_and_weights()
    check_double_error_993_rule()
    exact_map, sim_map = check_ber_table_and_csv(csv_path)
    check_markov_burst_channel()
    check_log_log_regression(exact_map, sim_map)

    print("\n[OK] Tat ca kiem tra doc lap bang Python deu dat")


if __name__ == "__main__":
    main()
