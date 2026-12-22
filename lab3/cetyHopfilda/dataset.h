#ifndef DATASET_H
#define DATASET_H

#include <QString>
#include <vector>

constexpr int IMG_W      = 8;
constexpr int IMG_H      = 16;
constexpr int N_FEATURES = IMG_W * IMG_H;
constexpr int N_PATTERNS = 5;

struct LetterSample
{
    int id = 0;
    QString label;
    std::vector<double> x;
};

struct TestSample
{
    int classId = 0;
    QString expectedLabel;
    QString fileName;
    std::vector<double> x;
};

bool loadImage(const QString &path, std::vector<double> &x, QString &error);
bool loadDataset(const QString &dir, std::vector<LetterSample> &samples, QString &error);
bool loadTestDataset(const QString &dir, std::vector<TestSample> &samples, QString &error);
void printBinaryImage(const std::vector<double> &x);

#endif
