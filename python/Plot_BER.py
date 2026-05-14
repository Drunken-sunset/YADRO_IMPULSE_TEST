import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
from scipy.special import erfc

def q_func(x):
    return 0.5 * erfc(x / np.sqrt(2))

try:
    data = pd.read_csv('ber_results.csv')
except FileNotFoundError:
    print("Ошибка: Файл ber_results.csv не найден! Сначала запусти C++ симуляцию.")
    exit()

plt.figure(figsize=(10, 6))
ebno_theory = np.linspace(0, 15, 100)
plt.semilogy(ebno_theory, q_func(np.sqrt(2 * 10**(ebno_theory/10))), 'k--', alpha=0.6, label='Theory QPSK')

for mod in ['QAM4', 'QAM16', 'QAM64']:
    sub = data[data['Modulation'] == mod]
    plt.semilogy(sub['EbNo_dB'], sub['BER'], 'o-', linewidth=2, label=f'Simulated {mod}')

plt.title('Проверка модулятора: Зависимость BER от Eb/N0')
plt.xlabel('Eb/N0 (Отношение энергии бита к шуму), дБ')
plt.ylabel('Вероятность ошибки на бит (BER)')
plt.grid(True, which="both", ls="--", alpha=0.5)
plt.legend()
plt.savefig('ber_ebno.png', dpi=300)
print("График 1 (Eb/N0) сохранен как ber_ebno.png")

plt.figure(figsize=(10, 6))
for mod in ['QAM4', 'QAM16', 'QAM64']:
    sub = data[data['Modulation'] == mod].sort_values('Variance')
    plt.plot(sub['Variance'], sub['BER'], 's-', label=f'{mod}')

plt.title('Зависимость BER от дисперсии шума')
plt.xlabel('Дисперсия шума (Variance)')
plt.ylabel('Вероятность ошибки (BER)')
plt.grid(True, ls=":", alpha=0.6)
plt.legend()
plt.savefig('ber_variance.png', dpi=300)
print("График 2 (Variance) сохранен как ber_variance.png")
