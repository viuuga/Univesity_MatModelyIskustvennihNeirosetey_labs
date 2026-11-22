


#include <QCoreApplication>
#include <QDir>
#include <QStringList>

#include <iostream>
#include <iomanip>

#include "dataset.h"
#include "mpneuron.h"

static const QString DEFAULT_DATA_DIR =
    "/home/viuuga/projects/MatModelsArtifIntel/lab1/chetnay_nechetnay_zifra/data";

static const char *labelName(int y) { return y == 1 ? "чётная  " : "нечётная"; }


int main(int argc, char *argv[])
{


    QString dataDir = DEFAULT_DATA_DIR;
    if (!QDir(dataDir).exists()) {
        const QDir near(QCoreApplication::applicationDirPath());
        if (near.exists("data")) dataDir = near.absoluteFilePath("data");
    }

    std::cout << "=== ЛР-1: чётность десятичных цифр, 1 нейрон Мак-Каллока-Питтса ===\n";
    std::cout << "Датасет: " << dataDir.toStdString() << "\n\n";

    std::vector<DigitSample> samples;
    QString err;
    if (!loadDataset(dataDir, samples, err)) {
        std::cerr << "ОШИБКА: " << err.toStdString() << '\n';
        return 1;
    }


    std::vector<MPNeuron::Sample> X;
    std::vector<int> T;
    for (const DigitSample &s : samples) {
        std::cout << "  цифра " << s.digit << "  ->  t = " << s.target << " (" << labelName(s.target) << ")\n";
        printBinaryImage(s.x);
        X.push_back(s.x);
        T.push_back(s.target);
    }
    std::cout << "\nВходов нейрона: " << N_FEATURES << " (+ порог theta)\n\n";






    const double eta       = 0.1;
    const int    maxEpochs = 1000;

    MPNeuron neuron(N_FEATURES, eta);
    std::cout << "--- Обучение (eta = " << eta << ") ---\n";
    const int epochs = neuron.train(X, T, maxEpochs, true);

    if (epochs < 0) {
        std::cout << "Не сошлось за " << maxEpochs << " эпох. "
                                                      "Проверьте бинаризацию / уменьшите eta.\n";
    } else {
        std::cout << "Сошлось за " << epochs << " эпох, ошибок 0.\n";
    }
    std::cout << "theta = " << neuron.threshold() << "\n\n";







    std::cout << std::fixed << std::setprecision(3);
    std::cout << "  цифра |  t  |  y  |    net   | результат\n";
    std::cout << "  ------+-----+-----+----------+----------\n";
    int correct = 0;
    for (const DigitSample &s : samples) {
        const double net = neuron.net(s.x);
        const int    y   = neuron.output(s.x);
        correct += (y == s.target);
        std::cout << "    " << s.digit << "   |  " << s.target << "  |  " << y
                  << "  | " << std::setw(8) << net << " | "
                  << (y == s.target ? "верно" : "ОШИБКА")
                  << "  (" << labelName(y) << ")\n";
    }
    return 0;
}