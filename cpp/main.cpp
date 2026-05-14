#include <iostream>
#include <vector>
#include <complex>
#include <cmath>
#include <random>
#include <fstream>

using namespace std;

class QamModulator {
public:
    int M;
    int bits_per_symbol;
    vector<complex<double>> constellation;
    vector<vector<int>> symbol_bits;

    QamModulator(int m_ary) {
        M = m_ary;
        bits_per_symbol = log2(M);
        generateConstellation();
    }

    void generateConstellation() {
        int sq = sqrt(M);
        int bits_per_axis = bits_per_symbol / 2;

        for (int i = 0; i < sq; ++i) {
            for (int j = 0; j < sq; ++j) {
                double I = 2 * i - sq + 1;
                double Q = 2 * j - sq + 1;

                constellation.push_back(complex<double>(I, Q));
                int gray_i = i ^ (i >> 1);
                int gray_j = j ^ (j >> 1);
                int gray_val = (gray_i << bits_per_axis) | gray_j;
                
                vector<int> bits(bits_per_symbol);
                for (int b = bits_per_symbol - 1; b >= 0; --b) {
                    bits[b] = (gray_val >> b) & 1;
                }
                symbol_bits.push_back(bits);
            }
        }
        normalizePower();
    }

    void normalizePower() {
        double avg_power = 0;
        for (auto p : constellation) {
            avg_power += norm(p);
        }
        avg_power /= M;
        double scale = sqrt(avg_power);
        for (auto& p : constellation) {
            p /= scale;
        }
    }

    vector<complex<double>> modulate(const vector<int>& bits) {
        vector<complex<double>> signal;
        for (size_t i = 0; i < bits.size(); i += bits_per_symbol) {
            vector<int> current_bits(bits.begin() + i, bits.begin() + i + bits_per_symbol);
            for (int k = 0; k < M; ++k) {
                if (symbol_bits[k] == current_bits) {
                    signal.push_back(constellation[k]);
                    break;
                }
            }
        }
        return signal;
    }
};

class AwgnChannel {
public:
    vector<complex<double>> addNoise(const vector<complex<double>>& signal, double variance) {
        vector<complex<double>> noisy_signal;
        normal_distribution<double> dist(0, sqrt(variance / 2.0));
        random_device rd;
        mt19937 gen(rd());

        for (auto p : signal) {
            double noise_I = dist(gen);
            double noise_Q = dist(gen);
            noisy_signal.push_back(complex<double>(p.real() + noise_I, p.imag() + noise_Q));
        }
        return noisy_signal;
    }
};

class QamDemodulator {
public:
    QamModulator* mod;

    QamDemodulator(QamModulator* modulator) {
        mod = modulator;
    }

    vector<int> demodulate(const vector<complex<double>>& signal) {
        vector<int> rx_bits;
        for (auto p : signal) {
            double min_dist = 1e9;
            int best_index = 0;
            
            for (int i = 0; i < mod->M; ++i) {
                double d = abs(p - mod->constellation[i]);
                if (d < min_dist) {
                    min_dist = d;
                    best_index = i;
                }
            }
            vector<int> b = mod->symbol_bits[best_index];
            rx_bits.insert(rx_bits.end(), b.begin(), b.end());
        }
        return rx_bits;
    }
};

vector<int> generateRandomBits(int count) {
    vector<int> bits(count);
    for(int i = 0; i < count; i++) {
        bits[i] = rand() % 2;
    }
    return bits;
}

int main() {
    srand(12345);
    int num_bits = 120000; 
    
    vector<int> m_values = {4, 16, 64}; 
    vector<double> ebno_db_values = {0, 2, 4, 6, 8, 10, 12, 14, 15}; 
    
    ofstream file("ber_results.csv");
    file << "Modulation,EbNo_dB,Variance,BER\n";

    AwgnChannel channel;
    cout << "--- Запуск проверки BER для QAM модулятора ---" << endl;

    for (int M : m_values) {
        QamModulator mod(M);
        QamDemodulator demod(&mod);
        vector<int> tx_bits = generateRandomBits(num_bits);

        for (double ebno_db : ebno_db_values) {
            double ebno_linear = pow(10, ebno_db / 10.0);
            double esno_linear = ebno_linear * mod.bits_per_symbol;
            double variance = 1.0 / esno_linear; 

            vector<complex<double>> tx_signal = mod.modulate(tx_bits);
            vector<complex<double>> rx_signal = channel.addNoise(tx_signal, variance);
            vector<int> rx_bits = demod.demodulate(rx_signal);

            int errors = 0;
            for (size_t i = 0; i < tx_bits.size(); ++i) {
                if (tx_bits[i] != rx_bits[i]) errors++;
            }
            double ber = (double)errors / tx_bits.size();
            
            if (ber == 0) ber = 1e-6; 

            file << "QAM" << M << "," << ebno_db << "," << variance << "," << ber << "\n";
            cout << "QAM" << M << " | Eb/N0: " << ebno_db << " dB | Дисперсия: " << variance << " | BER: " << ber << endl;
        }
    }

    file.close();
    cout << "Результаты успешно записаны в ber_results.csv" << endl;
    return 0;
}