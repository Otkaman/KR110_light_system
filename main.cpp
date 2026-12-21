/************************************************************
 *            КАФЕДРА № 304 1 КУРС                          *
 *__________________________________________________________*
 *                                                          *
 * Project Type : Win32 Console Application                 *
 * Project Name : Coursework_Var3                           *
 * File Name    : main.cpp                                  *
 * File path    : C:/Otkaman/desktop/main.cpp               *
 * Language     : C++                                       *
 * Programmer(s): Олесеюк А.Е., Уцын А.В., Ярыга А.С.       *
 * Modified By  : _                                         *
 * Lit source   : _                                         *
 * Created      : 19/11/26                                  *
 * Last Revision: 15/12/26                                  *
 * Comment(s)   : Исследование экономии электроэнергии 
 при автоматическом освещении, вариант 4                    *
 ************************************************************/

#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>

using namespace std;

const int    HOURS = 24;          // интервалов в сутках
const int    DAYS  = 1000;        // число моделируемых суток
const double POWER = 0.1;         // мощность лампы, кВт (100 Вт)
const double LIMIT_DARK_HOURS = 1.0; // допустимо часов в сутки без света при присутствии

// Результаты моделирования одного сочетания условий (в среднем за сутки)
struct Result {
    double normalEnergy = 0; // расход лампы, горящей все тёмные часы, кВт·ч
    double autoEnergy   = 0; // расход автоматической системы, кВт·ч
    double emptyHours   = 0; // часов работы лампы в пустом помещении
    double darkHours    = 0; // часов, когда человек в темноте без света
    double saving       = 0; // экономия, %
    bool   suitable     = false; // пригодна ли автоматика
};

// ---------- Прототипы функций ----------
bool   isPresent(int hour, int dayType);
bool   isDark(int hour, int lightMode);
bool   sensor(bool present, int error);
Result simulate(int dayType, int lightMode, int error);
void   printDay(int dayType, int lightMode);

// ---------- Главная функция ----------
int main() {
    srand(time(NULL));   // инициализация генератора случайных чисел

    const char* dayNames[]   = {"Weekday", "Weekend"};
    const char* lightNames[] = {"08-17", "06-20"};
    const int   errors[]     = {0, 10, 20};

    ofstream file("results.csv");
    if (!file.is_open()) {
        cerr << "Error: cannot create results.csv" << endl;
        return 1;
    }
    file << "Day;Daylight;Error;Normal;Auto;Empty;Dark;Saving;Suitable\n";
    file << fixed << setprecision(3);
    cout << fixed << setprecision(3);

    cout << "Day check: Weekday, daylight 08-17, error 0%\n";
    printDay(0, 0);

    cout << "\n" << left
         << setw(9)  << "Day"      << setw(10) << "Daylight"
         << setw(7)  << "Err,%"    << setw(10) << "Normal"
         << setw(10) << "Auto"     << setw(10) << "Empty,h"
         << setw(10) << "Dark,h"   << setw(11) << "Saving,%"
         << "Suitable\n" << string(77, '-') << "\n";

    for (int d = 0; d < 2; d++)
        for (int l = 0; l < 2; l++)
            for (int e = 0; e < 3; e++) {
                Result r = simulate(d, l, errors[e]);
                const char* verdict = r.suitable ? "yes" : "no";

                cout << left << setw(9) << dayNames[d] << setw(10) << lightNames[l]
                     << setw(7) << errors[e] << setw(10) << r.normalEnergy
                     << setw(10) << r.autoEnergy << setw(10) << r.emptyHours
                     << setw(10) << r.darkHours << setw(11) << r.saving
                     << verdict << "\n";

                file << dayNames[d] << ";" << lightNames[l] << ";" << errors[e] << ";"
                     << r.normalEnergy << ";" << r.autoEnergy << ";" << r.emptyHours << ";"
                     << r.darkHours << ";" << r.saving << ";" << verdict << "\n";
            }

    cout << "\nNormal, Auto - kWh per day; Empty - lamp on, room empty;\n"
         << "Dark - person in the dark without light. Results saved to results.csv\n";
    return 0;
}

// ---------- Остальные функции ----------
// Человек в помещении в данный час?
// Интервал [hour; hour+1): 06:00-07:00 - присутствие, 23:00-00:00 - нет
bool isPresent(int hour, int dayType) {
    if (dayType == 0)                                   // обычный день
        return (hour >= 6 && hour < 8) || (hour >= 18 && hour < 23);
    return hour >= 7 && hour < 23;                      // выходной
}

// По часам темно? Естественное освещение: режим 0 - 08:00-17:00, режим 1 - 06:00-20:00
bool isDark(int hour, int lightMode) {
    if (lightMode == 0) return hour < 8 || hour >= 17;
    return hour < 6 || hour >= 20;
}

// Датчик: с вероятностью error % меняет ответ на противоположный
bool sensor(bool present, int error) {
    if (rand() % 100 < error) return !present;
    return present;
}

// Моделирование DAYS суток; возвращает средние значения за сутки
Result simulate(int dayType, int lightMode, int error) {
    Result r;
    for (int day = 0; day < DAYS; day++) {
        for (int hour = 0; hour < HOURS; hour++) {
            bool present  = isPresent(hour, dayType);
            bool dark     = isDark(hour, lightMode);
            bool detected = sensor(present, error);
            bool lamp     = dark && detected;           // лампа горит весь час

            if (dark) r.normalEnergy += POWER;          // лампа горит всегда, когда темно
            if (lamp) r.autoEnergy   += POWER;          // автоматика
            if (lamp && !present)      r.emptyHours++;  // свет в пустой комнате
            if (dark && present && !lamp) r.darkHours++; // человек в темноте
        }
    }
    r.normalEnergy /= DAYS;
    r.autoEnergy   /= DAYS;
    r.emptyHours   /= DAYS;
    r.darkHours    /= DAYS;
    r.saving   = (r.normalEnergy - r.autoEnergy) / r.normalEnergy * 100.0;
    r.suitable = r.darkHours <= LIMIT_DARK_HOURS && r.saving > 0;
    return r;
}

// Почасовой разбор одних суток при вероятности ошибки 0 % (для ручной проверки)
void printDay(int dayType, int lightMode) {
    cout << "Hour  Present  Dark  Sensor  Lamp\n";
    int lampHours = 0;
    for (int hour = 0; hour < HOURS; hour++) {
        bool present = isPresent(hour, dayType);
        bool dark    = isDark(hour, lightMode);
        bool lamp    = dark && sensor(present, 0);
        lampHours += lamp;
        cout << setfill('0') << setw(2) << hour << ":00 " << setfill(' ')
             << setw(6) << present << setw(8) << dark
             << setw(7) << present << setw(7) << lamp << "\n";
    }
    cout << "Lamp hours: " << lampHours << ", energy: "
         << lampHours * POWER << " kWh\n";
}
