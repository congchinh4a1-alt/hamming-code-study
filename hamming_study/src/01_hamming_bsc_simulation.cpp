// ============================================================================
// 01_hamming_bsc_simulation.cpp
// Tuong ung tep trong bao cao PDF: hamming.cpp (Phu luc A, Muc 3 & Muc 5)
//
// Chuc nang:
//   1. Cai dat song song ma hoa va tinh hoi chung Hamming (7,4) dang he thong
//      theo 2 cach: nhan ma tran tren F_2 va thao tac mat na bit + parity.
//   2. Kiem chung tu dong (assert) cac tinh chat dai so: G*H^T = 0, hai cach
//      cai dat trung khop tren moi du lieu/tu ma, sua dung 16x7 loi don.
//   3. Minh hoa vi du tinh tay m = (1, 0, 1, 1) (Muc 4.1 & Muc 5.1).
//   4. Mo phong truyen van ban qua kenh nhi phan doi xung BSC (Muc 5.3).
//   5. Mo phong Monte Carlo N = 10^6 nibble tinh BER va xuat tep CSV (Muc 5.4).
//
// Bien dich: g++ -std=c++17 -O2 -Wall src/01_hamming_bsc_simulation.cpp -o build/01_hamming_bsc_simulation
// ============================================================================

#include <cassert>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>

using namespace std;
using u32 = unsigned int;

// ============================================================================
// Quy uoc bieu dien bit (Muc 3.6):
//   - Nibble du lieu 4 bit (0..15): bit i (0..3) ung voi m_{i+1}.
//   - Tu ma 7 bit (0..127): bit j (0..6) ung voi vi tri c_{j+1}:
//       + bit 0..3 -> c1..c4 (4 bit du lieu)
//       + bit 4..6 -> c5..c7 (3 bit kiem tra chan le)
// ============================================================================

// ---- Cach 1: Dang ma tran G (4x7) va H (3x7) tren F_2 (Muc 2.2) ------------
constexpr int GENERATOR_MATRIX[4][7] = {
    {1, 0, 0, 0, 1, 1, 0},
    {0, 1, 0, 0, 1, 0, 1},
    {0, 0, 1, 0, 0, 1, 1},
    {0, 0, 0, 1, 1, 1, 1}
};

constexpr int PARITY_CHECK_MATRIX[3][7] = {
    {1, 1, 0, 1, 1, 0, 0},
    {1, 0, 1, 1, 0, 1, 0},
    {0, 1, 1, 1, 0, 0, 1}
};

// Ma hoa c = m * G (mod 2) bang nhan ma tran truc tiep (Muc 2.2)
u32 encode_by_matrix(u32 data_nibble) {
    u32 codeword = 0;
    for (int col = 0; col < 7; ++col) {
        int bit_sum = 0;
        for (int row = 0; row < 4; ++row) {
            bit_sum ^= static_cast<int>((data_nibble >> row) & 1u) & GENERATOR_MATRIX[row][col];
        }
        codeword |= static_cast<u32>(bit_sum) << col;
    }
    return codeword;
}

// Tinh hoi chung s = H * r^T (mod 2) bang nhan ma tran truc tiep (Muc 2.4)
// Bit k (0..2) cua s ung voi thanh phan hang k+1 cua vector hoi chung.
u32 syndrome_by_matrix(u32 received_word) {
    u32 syndrome = 0;
    for (int row = 0; row < 3; ++row) {
        int parity_bit = 0;
        for (int col = 0; col < 7; ++col) {
            parity_bit ^= static_cast<int>((received_word >> col) & 1u) & PARITY_CHECK_MATRIX[row][col];
        }
        syndrome |= static_cast<u32>(parity_bit) << row;
    }
    return syndrome;
}

// ---- Cach 2: Dang mat na bit + ham parity (O(1), Muc 3.2 & 3.3) ------------
inline u32 bit_parity(u32 mask) {
    return static_cast<u32>(__builtin_parity(mask));
}

// Mat na tinh 3 bit kiem tra:
//   0x0B = 0b1011 -> m1 + m2 + m4 (c5)
//   0x0D = 0b1101 -> m1 + m3 + m4 (c6)
//   0x0E = 0b1110 -> m2 + m3 + m4 (c7)
constexpr u32 PARITY_DATA_MASK_C5 = 0x0Bu;
constexpr u32 PARITY_DATA_MASK_C6 = 0x0Du;
constexpr u32 PARITY_DATA_MASK_C7 = 0x0Eu;

u32 encode_by_bitmask(u32 data_nibble) {
    u32 p1 = bit_parity(data_nibble & PARITY_DATA_MASK_C5);
    u32 p2 = bit_parity(data_nibble & PARITY_DATA_MASK_C6);
    u32 p3 = bit_parity(data_nibble & PARITY_DATA_MASK_C7);
    return data_nibble | (p1 << 4) | (p2 << 5) | (p3 << 6);
}

// Mat na 3 hang cua ma tran kiem tra H (Muc 3.3):
//   0x1B = 0b0011011 -> vi tri 1, 2, 4, 5
//   0x2D = 0b0101101 -> vi tri 1, 3, 4, 6
//   0x4E = 0b1001110 -> vi tri 2, 3, 4, 7
constexpr u32 H_ROW_MASKS[3] = {0x1Bu, 0x2Du, 0x4Eu};

u32 syndrome_by_bitmask(u32 received_word) {
    return bit_parity(received_word & H_ROW_MASKS[0])
         | (bit_parity(received_word & H_ROW_MASKS[1]) << 1)
         | (bit_parity(received_word & H_ROW_MASKS[2]) << 2);
}

// Bang tra hoi chung -> chi so bit can dao (Dinh ly 3, Muc 3.3)
// SYNDROME_TO_BIT_INDEX[0] = -1 (khong co loi).
int SYNDROME_TO_BIT_INDEX[8];

void build_syndrome_table() {
    SYNDROME_TO_BIT_INDEX[0] = -1;
    for (int bit_idx = 0; bit_idx < 7; ++bit_idx) {
        u32 single_bit_syndrome = syndrome_by_bitmask(1u << bit_idx);
        SYNDROME_TO_BIT_INDEX[single_bit_syndrome] = bit_idx;
    }
}

// Giai ma Hamming (7,4): sua toi da 1 loi va trich xuat 4 bit du lieu (Dinh ly 3)
u32 decode_hamming_nibble(u32 received_word) {
    u32 syndrome = syndrome_by_bitmask(received_word);
    if (syndrome != 0u) {
        received_word ^= (1u << SYNDROME_TO_BIT_INDEX[syndrome]);
    }
    return received_word & 0xFu;
}

// ---- Kenh nhi phan doi xung (BSC): tat dinh theo hat giong 2026 (Muc 3.4) --
mt19937 rng(2026);

u32 simulate_bsc_channel(u32 word, int num_bits, double flip_prob) {
    const u32 threshold = static_cast<u32>(flip_prob * 4294967296.0);
    for (int bit_idx = 0; bit_idx < num_bits; ++bit_idx) {
        if (rng() < threshold) {
            word ^= (1u << bit_idx);
        }
    }
    return word;
}

// Hien thi chuoi ASCII an toan: ky tu khong in duoc thay bang '?'
string sanitize_printable_ascii(const string& input) {
    string output = input;
    for (char& ch : output) {
        unsigned char uch = static_cast<unsigned char>(ch);
        if (uch < 32 || uch > 126) {
            ch = '?';
        }
    }
    return output;
}

// Muc 5.3: Mo phong truyen van ban (khong ma hoa vs. co ma hoa Hamming (7,4))
void run_text_transmission_demo(const string& text, double flip_prob) {
    string uncoded_received;
    string hamming_received;
    int uncoded_bit_errors = 0;
    int hamming_bit_errors = 0;
    int total_bits = 0;

    for (unsigned char ch : text) {
        // Khong ma hoa: truyen truc tiep 8 bit qua kenh BSC
        unsigned char raw_byte = static_cast<unsigned char>(simulate_bsc_channel(ch, 8, flip_prob));
        uncoded_bit_errors += __builtin_popcount(raw_byte ^ ch);
        total_bits += 8;
        uncoded_received += static_cast<char>(raw_byte);

        // Co ma hoa: tach thanh 2 nibble 4 bit -> 2 tu ma 7 bit -> BSC -> giai ma
        u32 lo_nibble = decode_hamming_nibble(
            simulate_bsc_channel(encode_by_bitmask(ch & 0xFu), 7, flip_prob)
        );
        u32 hi_nibble = decode_hamming_nibble(
            simulate_bsc_channel(encode_by_bitmask(ch >> 4), 7, flip_prob)
        );
        unsigned char decoded_byte = static_cast<unsigned char>(lo_nibble | (hi_nibble << 4));
        hamming_bit_errors += __builtin_popcount(decoded_byte ^ ch);
        hamming_received += static_cast<char>(decoded_byte);
    }

    cout << "p = " << flip_prob
         << "\n  goc         : " << text
         << "\n  sau nhieu   : " << sanitize_printable_ascii(uncoded_received)
         << " (" << uncoded_bit_errors << "/" << total_bits << " bit sai)"
         << "\n  sau giai ma : " << sanitize_printable_ascii(hamming_received)
         << " (" << hamming_bit_errors << "/" << total_bits << " bit sai)\n";
}

// Muc 3.5: Tinh BER ly thuyet chinh xac bang tong tren 2^7 = 128 mau loi
// (Su dung tinh tuyen tinh: khong mat tinh tong quat, xet tu ma gui c = 0)
double compute_exact_theoretical_ber(double flip_prob) {
    double exact_ber = 0.0;
    for (u32 error_pattern = 0; error_pattern < 128u; ++error_pattern) {
        int weight = __builtin_popcount(error_pattern);
        double pattern_prob = pow(flip_prob, weight) * pow(1.0 - flip_prob, 7 - weight);
        int wrong_data_bits = __builtin_popcount(decode_hamming_nibble(error_pattern));
        exact_ber += pattern_prob * (static_cast<double>(wrong_data_bits) / 4.0);
    }
    return exact_ber;
}

int main(int argc, char* argv[]) {
    string csv_output_path = (argc > 1) ? argv[1] : "results/ber_simulation_results.csv";

    build_syndrome_table();

    // ------------------------------------------------------------------------
    // 1) Kiem chung dai so (Muc 5.2, Dinh ly 1 & Dinh ly 3)
    // ------------------------------------------------------------------------
    for (u32 data = 0; data < 16u; ++data) {
        assert(encode_by_matrix(data) == encode_by_bitmask(data));
        assert(syndrome_by_matrix(encode_by_bitmask(data)) == 0u);
        for (int bit_idx = 0; bit_idx < 7; ++bit_idx) {
            u32 corrupted = encode_by_bitmask(data) ^ (1u << bit_idx);
            assert(decode_hamming_nibble(corrupted) == data);
        }
    }
    for (u32 word = 0; word < 128u; ++word) {
        assert(syndrome_by_matrix(word) == syndrome_by_bitmask(word));
    }
    cout << "[OK] G*H^T=0, hai cach cai dat trung nhau, 16x7 loi don deu duoc sua\n";

    // ------------------------------------------------------------------------
    // 2) Vi du tinh tay m = (1, 0, 1, 1) (Muc 4.1 & Muc 5.1)
    // ------------------------------------------------------------------------
    u32 sample_msg = 0b1101u;  // m1=1, m2=0, m3=1, m4=1 -> bit0..bit3 = 1,0,1,1
    u32 sample_codeword = encode_by_bitmask(sample_msg);
    u32 sample_received = sample_codeword ^ (1u << 2);  // dao bit o vi tri 3

    cout << "c = " << sample_codeword << " (bit0..6 = ";
    for (int bit_idx = 0; bit_idx < 7; ++bit_idx) {
        cout << ((sample_codeword >> bit_idx) & 1u);
    }
    cout << "), hoi chung khi sai vi tri 3 = " << syndrome_by_bitmask(sample_received)
         << ", giai ma = " << decode_hamming_nibble(sample_received) << "\n";

    // ------------------------------------------------------------------------
    // 3) Mo phong truyen van ban thuc te (Muc 5.3)
    // ------------------------------------------------------------------------
    run_text_transmission_demo("Dai hoc Khoa hoc Tu nhien", 0.03);
    run_text_transmission_demo("Dai hoc Khoa hoc Tu nhien", 0.05);

    // ------------------------------------------------------------------------
    // 4) Thuc nghiem Monte Carlo BER voi N = 10^6 nibble (Muc 5.4)
    // ------------------------------------------------------------------------
    const int NUM_NIBBLES = 1000000;  // 4 * 10^6 bit du lieu cho moi muc p

    filesystem::path out_path(csv_output_path);
    if (out_path.has_parent_path()) {
        filesystem::create_directories(out_path.parent_path());
    }

    ofstream csv_file(csv_output_path);
    assert(csv_file.is_open());
    csv_file << scientific << setprecision(6)
             << "p,khong_ma,hamming_mo_phong,hamming_ly_thuyet\n";

    cout << scientific << setprecision(3)
         << "\n        p      khong ma   Hamming(mo phong)   Hamming(ly thuyet)\n";

    for (double flip_prob : {0.001, 0.01, 0.02, 0.05, 0.1, 0.2}) {
        long long uncoded_errors = 0;
        long long hamming_errors = 0;

        for (int iter = 0; iter < NUM_NIBBLES; ++iter) {
            u32 data = rng() & 0xFu;
            uncoded_errors += __builtin_popcount(simulate_bsc_channel(data, 4, flip_prob) ^ data);
            hamming_errors += __builtin_popcount(
                decode_hamming_nibble(simulate_bsc_channel(encode_by_bitmask(data), 7, flip_prob)) ^ data
            );
        }

        double uncoded_ber = static_cast<double>(uncoded_errors) / (4.0 * NUM_NIBBLES);
        double hamming_sim_ber = static_cast<double>(hamming_errors) / (4.0 * NUM_NIBBLES);
        double hamming_exact_ber = compute_exact_theoretical_ber(flip_prob);

        cout << setw(9) << flip_prob
             << setw(14) << uncoded_ber
             << setw(18) << hamming_sim_ber
             << setw(20) << hamming_exact_ber << "\n";

        csv_file << flip_prob << ","
                 << uncoded_ber << ","
                 << hamming_sim_ber << ","
                 << hamming_exact_ber << "\n";
    }

    return 0;
}
