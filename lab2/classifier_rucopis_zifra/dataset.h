#ifndef DATASET_H
#define DATASET_H

#include <QString>
#include <vector>

constexpr int IMG_W      = 8;
constexpr int IMG_H      = 16;
constexpr int N_FEATURES = IMG_W * IMG_H;   // 128 входов
constexpr int N_CLASSES  = 10;              // 10 нейронов

struct DigitSample
{
    int digit = 0;
    std::vector<double> x;   // 128 признаков {0,1}
    std::vector<double> t;   // one-hot вектор из 10 элементов
};

bool loadDataset(const QString &dir, std::vector<DigitSample> &samples, QString &error);
void printBinaryImage(const std::vector<double> &x);

#endif // DATASET_H