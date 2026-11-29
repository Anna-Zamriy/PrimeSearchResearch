# PrimeResearch — C++20
Дослідження асинхронного паралельного пошуку простих чисел.

## Visual Studio
1. Розпакувати архів у C:\PrimeResearch. У Visual Studio: File → Open → Folder.
2. Обрати x64 Release (пресет x64-release). Потрібні Desktop development with C++, CMake та Ninja.
3. Build → Build All. Обрати PrimeResearch.exe, Ctrl+F5. Для передбачуваного розташування CSV краще запустити через View → Terminal, Developer Command Prompt:
   ```cmd
   cd /d C:\PrimeResearch
   cmake --preset x64-release
   cmake --build --preset x64-release
   build\PrimeResearch.exe
   ```
4. Результати measurements.csv (105 рядків вимірювань) та summary.csv (15 конфігурацій) створюються у поточній робочій папці. Повторний запуск їх перезаписує.
5. Для графіків (необов'язково, потрібен Python):
   ```cmd
   py -m pip install matplotlib
   py plot_results.py .
   ```
   Або відкрити summary.csv в Excel через Дані → З тексту/CSV, роздільник кома, десятковий роздільник крапка. Для кожного діапазону побудувати графік median_ms, speedup та efficiency_pct за tasks.
6. Записати CPU (модель, ядра, логічні процесори), RAM, ОС, версію компілятора та режим Release. Не змішувати дані різних платформ.

## Методика
Три інтервали [2,100001), [2,500001), [2,1000001). Послідовний алгоритм (tasks=1), async з 2,4,8,16 задачами. Один прогрів кожної конфігурації, 7 вимірювань, циклічна зміна порядку запусків. Час включає формування результату, створення задач та об'єднання векторів; не включає перевірку, вивід і запис CSV. Медіана, мінімум, максимум; S=T1/Tp, E=100*S/p. Повна рівність векторів, контрольні кількості 9592, 41538, 78498.
