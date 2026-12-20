// ============================================================================
// 02_verify_10_problems.cpp
// Tuong ung tep trong bao cao PDF: lab.cpp (Phu luc B, Muc 4.1 -> Muc 4.10)
//
// Chuc nang:
//   Kiem chung tu dong bang assert toan bo 10 bai toan ung dung Dai so tuyen
//   tinh (tren F_2 va tren R) quanh ma sua loi Hamming:
//     - Bai 1 (Muc 4.1): Ma hoa va sua loi bo nho Hamming (7,4)
//     - Bai 2 (Muc 4.2): Dung ma tran sinh G tu ma tran kiem tra H chuan (Gauss-Jordan)
//     - Bai 3 (Muc 4.3): Bo nho SECDED - Ma Hamming mo rong (8,4)
//     - Bai 4 (Muc 4.4): Kenh nhieu cum - Chuoi Markov 2 trang thai (Gilbert-Elliott)
//     - Bai 5 (Muc 4.5): RAID 4/5 - Khoi phuc dia hong bang XOR
//     - Bai 6 (Muc 4.6): Thiet ke ECC cho bo nho 32 bit va 64 bit (DIMM 72 bit)
//     - Bai 7 (Muc 4.7): Hoi quy log-log tren du lieu mo phong, xac nhan BER ~ p^2
//     - Bai 8 (Muc 4.8): Giai ma mem (soft-decision) so voi giai ma cung (hard)
//     - Bai 9 (Muc 4.9): Xen ke (interleaving) chong loi cum 4 bit
//     - Bai 10 (Muc 4.10): Ma Hadamard H_8 (Mariner 9) & dang thuc Parseval
//
// Bien dich: g++ -std=c++17 -O2 -Wall src/02_verify_10_problems.cpp -o build/02_verify_10_problems
// ============================================================================

#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using u32 = unsigned int;

inline u32 bit_parity(u32 mask) {
    return static_cast<u32>(__builtin_parity(mask));
}

// Chuyen so nguyen sang chuoi nhi phan tu vi tri 1 den n (bit 0 in truoc)
string format_bits_lsb_first(u32 word, int num_bits) {
    string s;
    s.reserve(static_cast<size_t>(num_bits));
    for (int bit_idx = 0; bit_idx < num_bits; ++bit_idx) {
        s += static_cast<char>('0' + ((word >> bit_idx) & 1u));
    }
    return s;
}

// ---------- Hamming (7,4) dang he thong (Muc 2.2, 3.2, 3.3) -----------------
// bit j <-> vi tri j+1; du lieu o vi tri 1..4, kiem tra o vi tri 5..7
constexpr u32 H_SYSTEMATIC_MASKS[3] = {0x1Bu, 0x2Du, 0x4Eu};
int SYNDROME_TO_BIT_INDEX[8];

u32 encode_systematic_hamming74(u32 data_nibble) {
    return data_nibble
         | (bit_parity(data_nibble & 0x0Bu) << 4)
         | (bit_parity(data_nibble & 0x0Du) << 5)
         | (bit_parity(data_nibble & 0x0Eu) << 6);
}

u32 compute_systematic_syndrome(u32 received_word) {
    return bit_parity(received_word & H_SYSTEMATIC_MASKS[0])
         | (bit_parity(received_word & H_SYSTEMATIC_MASKS[1]) << 1)
         | (bit_parity(received_word & H_SYSTEMATIC_MASKS[2]) << 2);
}

u32 correct_single_error(u32 received_word) {
    u32 syndrome = compute_systematic_syndrome(received_word);
    return (syndrome != 0u) ? (received_word ^ (1u << SYNDROME_TO_BIT_INDEX[syndrome])) : received_word;
}

// ---------- Bai 2 (Muc 4.2): Khu Gauss-Jordan tren F_2 tim co so Ker(H) -----
// Moi hang cua ma tran H duoc bieu dien bang mot mat na bit n bit.
vector<u32> compute_nullspace_basis_f2(vector<u32> rows, int num_cols) {
    int rank = 0;
    vector<int> pivot_cols;

    for (int col = 0; col < num_cols && rank < static_cast<int>(rows.size()); ++col) {
        int pivot_row = -1;
        for (int r = rank; r < static_cast<int>(rows.size()); ++r) {
            if ((rows[r] >> col) & 1u) {
                pivot_row = r;
                break;
            }
        }
        if (pivot_row < 0) {
            continue;
        }
        swap(rows[rank], rows[pivot_row]);
        for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
            if (r != rank && ((rows[r] >> col) & 1u)) {
                rows[r] ^= rows[rank];
            }
        }
        pivot_cols.push_back(col);
        ++rank;
    }

    vector<u32> basis;
    for (int free_col = 0; free_col < num_cols; ++free_col) {
        if (find(pivot_cols.begin(), pivot_cols.end(), free_col) != pivot_cols.end()) {
            continue;
        }
        u32 basis_vec = 1u << free_col;
        for (int r = 0; r < rank; ++r) {
            if ((rows[r] >> free_col) & 1u) {
                basis_vec |= (1u << pivot_cols[r]);
            }
        }
        basis.push_back(basis_vec);
    }
    return basis;
}

int main() {
    SYNDROME_TO_BIT_INDEX[0] = -1;
    for (int bit_idx = 0; bit_idx < 7; ++bit_idx) {
        SYNDROME_TO_BIT_INDEX[compute_systematic_syndrome(1u << bit_idx)] = bit_idx;
    }

    // ========================================================================
    // Bai 1 (Muc 4.1): Ma hoa va sua loi bo nho bang Hamming (7,4)
    // ========================================================================
    cout << "=== Bai 1: Hamming(7,4) ===\n";
    u32 codeword_p1 = encode_systematic_hamming74(0b1101u);  // m = (1, 0, 1, 1)
    assert(format_bits_lsb_first(codeword_p1, 7) == "1011010");
    assert(compute_systematic_syndrome(codeword_p1 ^ (1u << 2)) == 6u
           && (correct_single_error(codeword_p1 ^ (1u << 2)) & 0xFu) == 0b1101u);
    cout << "  c = " << format_bits_lsb_first(codeword_p1, 7)
         << ", hoi chung khi sai vi tri 3 = (0,1,1) -> sua dung\n";

    // ========================================================================
    // Bai 2 (Muc 4.2): Dung ma tran sinh G tu ma tran kiem tra H chuan
    // ========================================================================
    cout << "=== Bai 2: tim G tu H chuan (cot j = nhi phan cua j) ===\n";
    // Hang 1: vi tri 1,3,5,7 (85) | Hang 2: 2,3,6,7 (102) | Hang 3: 4,5,6,7 (120)
    vector<u32> H_standard = {85u, 102u, 120u};
    vector<u32> kernel_basis = compute_nullspace_basis_f2(H_standard, 7);
    assert(kernel_basis.size() == 4);
    for (u32 basis_vec : kernel_basis) {
        cout << "  co so: " << format_bits_lsb_first(basis_vec, 7) << "\n";
    }

    // Du lieu o vi tri 3,5,6,7 la (1, 0, 1, 1) -> w = v1 + v3 + v4
    u32 codeword_p2 = (kernel_basis[0] * 1u)
                    ^ (kernel_basis[1] * 0u)
                    ^ (kernel_basis[2] * 1u)
                    ^ (kernel_basis[3] * 1u);
    assert(format_bits_lsb_first(codeword_p2, 7) == "0110011");

    u32 received_p2 = codeword_p2 ^ (1u << 4);  // lat bit vi tri 5
    u32 syndrome_p2 = bit_parity(received_p2 & H_standard[0])
                    | (bit_parity(received_p2 & H_standard[1]) << 1)
                    | (bit_parity(received_p2 & H_standard[2]) << 2);
    assert(syndrome_p2 == 5u);
    cout << "  c = " << format_bits_lsb_first(codeword_p2, 7)
         << ", sai vi tri 5 -> hoi chung = " << syndrome_p2
         << " (chinh la vi tri loi)\n";

    // ========================================================================
    // Bai 3 (Muc 4.3): Bo nho SECDED - Ma Hamming mo rong (8,4)
    // ========================================================================
    cout << "=== Bai 3: Hamming mo rong (8,4), SECDED ===\n";
    u32 codeword_ext8 = codeword_p2 | (bit_parity(codeword_p2) << 7);

    auto classify_secded = [&](u32 received_8bit) -> string {
        u32 synd3 = bit_parity(received_8bit & H_standard[0])
                  | (bit_parity(received_8bit & H_standard[1]) << 1)
                  | (bit_parity(received_8bit & H_standard[2]) << 2);
        u32 overall_parity = bit_parity(received_8bit);
        if (synd3 == 0u && overall_parity == 0u) {
            return string("khong loi");
        }
        if (overall_parity == 1u) {
            return string("1 loi, sua vi tri ") + to_string(synd3 ? synd3 : 8u);
        }
        return string("2 loi: PHAT HIEN, khong sua");
    };

    string msg_1err = classify_secded(codeword_ext8 ^ (1u << 4));
    string msg_2err = classify_secded(codeword_ext8 ^ (1u << 1) ^ (1u << 4));
    cout << "  1 loi (vi tri 5)   : " << msg_1err << "\n";
    cout << "  2 loi (vi tri 2,5) : " << msg_2err << "\n";
    assert(msg_1err == "1 loi, sua vi tri 5");
    assert(msg_2err.substr(0, 5) == "2 loi");

    int weight_count_84[9] = {0};
    for (u32 msg = 0; msg < 16u; ++msg) {
        u32 cw7 = 0;
        for (int i = 0; i < 4; ++i) {
            if ((msg >> i) & 1u) {
                cw7 ^= kernel_basis[i];
            }
        }
        u32 cw8 = cw7 | (bit_parity(cw7) << 7);
        weight_count_84[__builtin_popcount(cw8)]++;
    }
    cout << "  phan bo trong so (8,4): w0=" << weight_count_84[0]
         << " w4=" << weight_count_84[4]
         << " w8=" << weight_count_84[8] << "\n";
    assert(weight_count_84[0] == 1 && weight_count_84[4] == 14 && weight_count_84[8] == 1);

    // ========================================================================
    // Bai 4 (Muc 4.4): Kenh nhieu cum - Chuoi Markov 2 trang thai
    // ========================================================================
    cout << "=== Bai 4: kenh nhieu cum (Markov 2 trang thai) ===\n";
    double prob_good = 1.0, prob_bad = 0.0;  // x0 = (1, 0): xuat phat o trang thai Tot
    for (int step = 1; step <= 5; ++step) {
        double next_good = 0.9 * prob_good + 0.3 * prob_bad;
        double next_bad  = 0.1 * prob_good + 0.7 * prob_bad;
        prob_good = next_good;
        prob_bad  = next_bad;
        assert(fabs(prob_good - (0.75 + 0.25 * pow(0.6, step))) < 1e-12);
    }

    // Tinh BER kenh cum voi trang thai dau la phan phoi dung pi = (0.75, 0.25)
    constexpr double state_flip_prob[2] = {0.0, 0.2};
    constexpr double stationary_pi[2] = {0.75, 0.25};
    constexpr double trans_matrix[2][2] = {{0.9, 0.3}, {0.1, 0.7}};

    auto count_decoded_data_errors = [&](u32 err_pattern) -> int {
        return __builtin_popcount(correct_single_error(err_pattern) & 0xFu);
    };

    double burst_ber = 0.0;
    double iid_ber = 0.0;
    double avg_flip_prob = stationary_pi[0] * state_flip_prob[0]
                         + stationary_pi[1] * state_flip_prob[1];

    for (u32 err = 0; err < 128u; ++err) {
        // Thuat toan tien (forward algorithm) cho chuoi Markov 7 bit
        double alpha[2];
        for (int s = 0; s < 2; ++s) {
            alpha[s] = stationary_pi[s] * ((err & 1u) ? state_flip_prob[s] : (1.0 - state_flip_prob[s]));
        }
        for (int t = 1; t < 7; ++t) {
            double next_alpha[2];
            for (int s = 0; s < 2; ++s) {
                double emit = ((err >> t) & 1u) ? state_flip_prob[s] : (1.0 - state_flip_prob[s]);
                next_alpha[s] = emit * (trans_matrix[s][0] * alpha[0] + trans_matrix[s][1] * alpha[1]);
            }
            alpha[0] = next_alpha[0];
            alpha[1] = next_alpha[1];
        }

        int data_err = count_decoded_data_errors(err);
        burst_ber += (alpha[0] + alpha[1]) * (static_cast<double>(data_err) / 4.0);

        int wt = __builtin_popcount(err);
        iid_ber += pow(avg_flip_prob, wt) * pow(1.0 - avg_flip_prob, 7 - wt)
                 * (static_cast<double>(data_err) / 4.0);
    }

    cout << fixed << setprecision(5)
         << "  p trung binh = " << avg_flip_prob
         << ", BER (cum) = " << burst_ber
         << ", BER (doc lap) = " << iid_ber << "\n";
    assert(burst_ber > 1.5 * iid_ber);

    // ========================================================================
    // Bai 5 (Muc 4.5): RAID 4/5 - Khoi phuc dia hong
    // ========================================================================
    cout << "=== Bai 5: RAID 4/5 ===\n";
    u32 disk1 = 0b1011u;
    u32 disk2 = 0b0110u;
    u32 disk3 = 0b1000u;
    u32 parity_disk = disk1 ^ disk2 ^ disk3;
    u32 recovered_disk2 = disk1 ^ disk3 ^ parity_disk;
    assert(parity_disk == 0b0101u && recovered_disk2 == disk2);
    cout << "  P = " << bitset<4>(parity_disk)
         << ", khoi phuc D2 = D1^D3^P = " << bitset<4>(recovered_disk2) << "\n";

    // ========================================================================
    // Bai 6 (Muc 4.6): Thiet ke ECC cho bo nho 32 bit va 64 bit
    // ========================================================================
    cout << "=== Bai 6: thiet ke ECC ===\n";
    for (int r = 3; r <= 7; ++r) {
        int n = (1 << r) - 1;
        int k = n - r;
        cout << "  r=" << r << ": (" << n << "," << k << ")\n";
    }
    for (int k : {4, 32, 64}) {
        int r = 1;
        while ((1 << r) < k + r + 1) {
            ++r;
        }
        int secded_n = k + r + 1;
        cout << "  k=" << k << ": r=" << r << ", SECDED n=" << secded_n << "\n";
        if (k == 4)  assert(r == 3 && secded_n == 8);
        if (k == 32) assert(r == 6 && secded_n == 39);
        if (k == 64) assert(r == 7 && secded_n == 72);
    }

    // ========================================================================
    // Bai 7 (Muc 4.7): Hoi quy log-log tren du lieu mo phong (ber.csv)
    // ========================================================================
    cout << "=== Bai 7: hoi quy log-log tren du lieu mo phong (ber.csv) ===\n";
    // log10(BER mo phong) tai p = 10^-3, 10^-2, 10^-1 (lam tron 2 chu so)
    double y_obs[3] = {-5.12, -3.05, -1.17};
    double sum_y = 0.0;
    double sum_ky = 0.0;
    for (int k = 0; k < 3; ++k) {
        sum_y += y_obs[k];
        sum_ky += k * y_obs[k];
    }
    // Phuong trinh chuan: A^T A = [[3, 3], [3, 5]], det = 6
    double slope_b = (3.0 * sum_ky - 3.0 * sum_y) / 6.0;
    double intercept_a = (5.0 * sum_y - 3.0 * sum_ky) / 6.0;

    double residual_sq_norm = 0.0;
    double ortho_col0 = 0.0;
    double ortho_col1 = 0.0;
    for (int k = 0; k < 3; ++k) {
        double res = y_obs[k] - (intercept_a + slope_b * k);
        residual_sq_norm += res * res;
        ortho_col0 += res;
        ortho_col1 += k * res;
    }

    assert(fabs(slope_b - 1.975) < 1e-9);
    assert(fabs(intercept_a + 30.53 / 6.0) < 1e-9);
    assert(fabs(residual_sq_norm - 2166.0 / 360000.0) < 1e-9);
    assert(fabs(ortho_col0) < 1e-12 && fabs(ortho_col1) < 1e-12);
    cout << "  y = " << intercept_a << " + " << slope_b
         << " k, tong binh phuong phan du = " << residual_sq_norm << "\n";

    // ========================================================================
    // Bai 8 (Muc 4.8): Giai ma mem (soft-decision) so voi giai ma cung (hard)
    // ========================================================================
    cout << "=== Bai 8: giai ma mem ===\n";
    double received_signal[7] = {0.1, -0.2, -1.1, -0.9, 1.2, -1.0, 0.8};

    u32 hard_bits = 0;
    for (int j = 0; j < 7; ++j) {
        if (received_signal[j] < 0.0) {
            hard_bits |= (1u << j);
        }
    }
    u32 hard_decoded_cw = correct_single_error(hard_bits);

    u32 soft_best_cw = 0;
    double best_dist_sq = 1e9;
    double second_best_dist_sq = 1e9;
    for (u32 msg = 0; msg < 16u; ++msg) {
        u32 cw = encode_systematic_hamming74(msg);
        double dist_sq = 0.0;
        for (int j = 0; j < 7; ++j) {
            double bpsk_sym = ((cw >> j) & 1u) ? -1.0 : 1.0;
            double diff = received_signal[j] - bpsk_sym;
            dist_sq += diff * diff;
        }
        if (dist_sq < best_dist_sq) {
            second_best_dist_sq = best_dist_sq;
            best_dist_sq = dist_sq;
            soft_best_cw = cw;
        } else if (dist_sq < second_best_dist_sq) {
            second_best_dist_sq = dist_sq;
        }
    }

    assert(hard_decoded_cw != codeword_p1 && soft_best_cw == codeword_p1);
    assert(fabs(best_dist_sq - 2.75) < 1e-9 && fabs(second_best_dist_sq - 5.95) < 1e-9);
    cout << "  cung (hard) -> " << format_bits_lsb_first(hard_decoded_cw, 7)
         << " (sai); mem (soft) -> " << format_bits_lsb_first(soft_best_cw, 7)
         << " (dung), d^2 = " << best_dist_sq << " so voi " << second_best_dist_sq << "\n";

    // ========================================================================
    // Bai 9 (Muc 4.9): Xen ke (interleaving) chong loi cum 4 bit
    // ========================================================================
    cout << "=== Bai 9: xen ke (interleaving) ===\n";
    int fail_without_interleaving = 0;
    int fail_with_interleaving = 0;

    for (int burst_start = 0; burst_start < 25; ++burst_start) {
        for (int use_interleaving = 0; use_interleaving < 2; ++use_interleaving) {
            u32 sent_cw[4];
            u32 recv_cw[4];
            for (int row = 0; row < 4; ++row) {
                sent_cw[row] = encode_systematic_hamming74(static_cast<u32>((row * 5 + burst_start) & 0xF));
            }

            u32 tx_stream[28] = {0};
            for (int row = 0; row < 4; ++row) {
                for (int col = 0; col < 7; ++col) {
                    int tx_idx = use_interleaving ? (4 * col + row) : (7 * row + col);
                    tx_stream[tx_idx] = (sent_cw[row] >> col) & 1u;
                }
            }

            // Mo phong cum 4 bit lien tiep bi lat tai vi tri [burst_start, burst_start + 3]
            for (int t = burst_start; t < burst_start + 4; ++t) {
                tx_stream[t] ^= 1u;
            }

            // Giai xen ke va giai ma 4 tu ma
            for (int row = 0; row < 4; ++row) {
                recv_cw[row] = 0;
                for (int col = 0; col < 7; ++col) {
                    int tx_idx = use_interleaving ? (4 * col + row) : (7 * row + col);
                    recv_cw[row] |= (tx_stream[tx_idx] << col);
                }
            }

            bool has_decode_failure = false;
            for (int row = 0; row < 4; ++row) {
                if (correct_single_error(recv_cw[row]) != sent_cw[row]) {
                    has_decode_failure = true;
                }
            }

            if (use_interleaving) {
                fail_with_interleaving += has_decode_failure ? 1 : 0;
            } else {
                fail_without_interleaving += has_decode_failure ? 1 : 0;
            }
        }
    }

    cout << "  burst 4 bit, 25 vi tri bat dau: loi khi khong xen ke = "
         << fail_without_interleaving << "/25, co xen ke = "
         << fail_with_interleaving << "/25\n";
    assert(fail_without_interleaving == 25 && fail_with_interleaving == 0);

    // ========================================================================
    // Bai 10 (Muc 4.10): Ma Hadamard H8 (Mariner 9) & Dang thuc Parseval
    // ========================================================================
    cout << "=== Bai 10: Hadamard H8 (Mariner 9) ===\n";
    int H8[8][8];
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            H8[i][j] = __builtin_parity(static_cast<u32>(i & j)) ? -1 : 1;
        }
    }

    // Kiem tra tinh truc giao H8 * H8^T = 8 * I
    for (int i = 0; i < 8; ++i) {
        for (int k = 0; k < 8; ++k) {
            int dot = 0;
            for (int j = 0; j < 8; ++j) {
                dot += H8[i][j] * H8[k][j];
            }
            assert(dot == (i == k ? 8 : 0));
        }
    }

    int rx[8] = {3, -1, -1, -2, -1, 1, -2, 1};
    int corr[8];
    int best_symbol_idx = 0;
    int rx_norm_sq = 0;
    int corr_norm_sq = 0;

    for (int j = 0; j < 8; ++j) {
        rx_norm_sq += rx[j] * rx[j];
    }
    for (int i = 0; i < 8; ++i) {
        corr[i] = 0;
        for (int j = 0; j < 8; ++j) {
            corr[i] += H8[i][j] * rx[j];
        }
        corr_norm_sq += corr[i] * corr[i];
        if (abs(corr[i]) > abs(corr[best_symbol_idx])) {
            best_symbol_idx = i;
        }
    }

    cout << "  H8 r = (";
    for (int i = 0; i < 8; ++i) {
        cout << corr[i] << (i < 7 ? ", " : ")");
    }
    cout << " -> bieu tuong " << best_symbol_idx
         << " (Parseval: ||H8 r||^2 = " << corr_norm_sq
         << " = 8 * ||r||^2 = 8 * " << rx_norm_sq << ")\n";

    assert(best_symbol_idx == 5 && corr[5] == 10);
    assert(corr_norm_sq == 8 * rx_norm_sq);

    cout << "[OK] Tat ca assert deu dat\n";
    return 0;
}
