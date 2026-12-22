#ifndef DATASET_H
#define DATASET_H

#include <QString>
#include <vector>

constexpr int IMG_W      = 8;
constexpr int IMG_H      = 16;
constexpr int N_FEATURES = IMG_W * IMG_H;
constexpr int N_CLASSES  = 10;

struct DigitSample
{
    int digit = 0;
    std::vector<double> x;
    std::vector<double> t;
};

bool loadDataset(const QString &dir, std::vector<DigitSample> &samples, QString &error);
void printBinaryImage(const std::vector<double> &x);

#endif // DATASET_H