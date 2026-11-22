#ifndef DATASET_H
#define DATASET_H

#include <QString>
#include <vector>

constexpr int IMG_W      = 8;
constexpr int IMG_H      = 16;
constexpr int N_FEATURES = IMG_W * IMG_H;

struct DigitSample
{
    int digit  = 0;
    int target = 0;
    std::vector<double> x;
};

bool loadDataset(const QString &dir, std::vector<DigitSample> &samples, QString &error);
void printBinaryImage(const std::vector<double> &x);

#endif // DATASET_H