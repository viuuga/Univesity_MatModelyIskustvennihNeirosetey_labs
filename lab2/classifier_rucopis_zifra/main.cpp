#include <QCoreApplication>
#include <QDir>
#include <QStringList>

#include <iostream>
#include <iomanip>

#include "dataset.h"
#include "perceptron.h"

#ifndef DATA_DIR
#define DATA_DIR "/home/viuuga/projects/MatModelsArtifIntel/lab2/classifier_rucopis_zifra/data"
#endif

static constexpr double ETA            = 0.5;
static constexpr int    MAX_EPOCHS     = 3000;
static constexpr double STOP_MSE       = 0.02;
static constexpr int    TRAIN_PER_CLASS = 10;

static void toMatrices(const std::vector<DigitSample> &s,
                       std::vector<Perceptron::Vector> &X,
                       std::vector<Perceptron::Vector> &T,
                       std::vector<int> &labels)
{
    for (const DigitSample &d : s) {
        X.push_back(d.x);
        T.push_back(d.t);
        labels.push_back(d.digit);
    }
}

static int errorsOn(const Perceptron &net, const std::vector<DigitSample> &s)
{
    int err = 0;
    for (const DigitSample &d : s)
        err += (net.classify(d.x) != d.digit);
    return err;
}

int main()
{
    const QString dataDir =  QString::fromUtf8(DATA_DIR);

    std::vector<DigitSample> samples;
    QString err;
    if (!loadDataset(dataDir, samples, err)) {
        std::cerr << "Ошибка: " << err.toStdString() << '\n';
        return 1;
    }
    std::cout << "Всего образов: " << samples.size() << "\n\n";




    std::vector<DigitSample> trainSet, testSet;
    int seen[N_CLASSES] = {};
    for (const DigitSample &s : samples) {
        if (seen[s.digit]++ < TRAIN_PER_CLASS) trainSet.push_back(s);
        else                                   testSet.push_back(s);
    }
    std::cout << "Обучение: " << trainSet.size() << ",  контроль: " << testSet.size() << "\n\n";

    std::vector<Perceptron::Vector> Xtr, Ttr, Xte, Tte;
    std::vector<int> Ltr, Lte;
    toMatrices(trainSet, Xtr, Ttr, Ltr);
    toMatrices(testSet,  Xte, Tte, Lte);




    Perceptron net(N_FEATURES, N_CLASSES, ETA);
    std::cout << "--- Обучение ---\n";
    const int epochs = net.train(Xtr, Ttr, Ltr, MAX_EPOCHS, STOP_MSE, true);
    if (epochs < 0)
        std::cout << "Останов по лимиту эпох (" << MAX_EPOCHS << ")\n";




    const int errTr = errorsOn(net, trainSet);
    const int errTe = errorsOn(net, testSet);
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "\nMSE обучение: " << net.mse(Xtr, Ttr) << "   MSE контроль: " << (testSet.empty() ? 0.0 : net.mse(Xte, Tte)) << '\n';
    std::cout << "Точность обучение: " << (100.0 * (trainSet.size() - errTr) / trainSet.size()) << " %" << "  (" << errTr << " ошибок)\n";

    if (!testSet.empty())
        std::cout << "Точность контроль: " << (100.0 * (testSet.size() - errTe) / testSet.size()) << " %" << "  (" << errTe << " ошибок)\n";




    if (!testSet.empty()) {
        std::cout << "\n--- Контроль: выходы 10 нейронов ---\n";
        std::cout << std::setprecision(2);
        for (const DigitSample &d : testSet) {
            const Perceptron::Vector y = net.forward(d.x);
            const int p = net.classify(d.x);
            std::cout << "  " << d.digit << " -> " << p
                      << (p == d.digit ? "   ok     " : "   ОШИБКА ") << " y = [";
            for (double v : y) std::cout << std::setw(5) << v << ' ';
            std::cout << "]\n";
        }
    }



    for (const DigitSample &d : samples) {
        const int p = net.classify(d.x);
        if (p != d.digit) {
            std::cout << "\nОшибка: цифра " << d.digit << " распознана как " << p << '\n';
            printBinaryImage(d.x);
        }
    }

    return 0;
}