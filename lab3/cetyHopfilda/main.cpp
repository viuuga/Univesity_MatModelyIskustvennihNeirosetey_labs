#include <QBuffer>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include <iomanip>
#include <iostream>
#include <vector>

#include "dataset.h"
#include "hopfield.h"

#ifndef DATA_DIR
#define DATA_DIR "/home/viuuga/projects/MatModelsArtifIntel/lab3/cetyHopfilda/data"
#endif

#ifndef TEST_DIR
#define TEST_DIR "/home/viuuga/projects/MatModelsArtifIntel/lab3/cetyHopfilda/test"
#endif

#ifndef QML_FILE
#define QML_FILE "/home/viuuga/projects/MatModelsArtifIntel/lab3/cetyHopfilda/Main.qml"
#endif

static constexpr int MAX_ITERATIONS = 100;
static constexpr auto TRAIN_RULE = HopfieldNetwork::TrainRule::Hebbian;

/*
 * Возвращает человекочитаемое название выбранного правила обучения.
 */
static const char *trainRuleName(HopfieldNetwork::TrainRule rule)
{
    return (rule == HopfieldNetwork::TrainRule::Hebbian)
               ? "правило Хебба"
               : "проекционный метод";
}

/*
 * Находит индекс эталона в patterns с минимальным расстоянием Хэмминга до state:
 *   bestIdx = argmin_k d(state, patterns[k])
 * Минимальное расстояние записывается в minDist.
 */
static int findClosest(const HopfieldNetwork::State &state,
                       const std::vector<HopfieldNetwork::State> &patterns,
                       int &minDist)
{
    int bestIdx = 0;
    minDist = HopfieldNetwork::hammingDistance(state, patterns[0]);
    for (size_t i = 1; i < patterns.size(); ++i) {
        const int d = HopfieldNetwork::hammingDistance(state, patterns[i]);
        if (d < minDist) {
            minDist = d;
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

/*
 * Кодирует бинарное изображение 8x16 в строку data:image/png;base64,...
 * для отображения в элементе Image интерфейса QML.
 */
static QString toDataUrl(const std::vector<double> &binary)
{
    QImage img(IMG_W, IMG_H, QImage::Format_Grayscale8);
    for (int y = 0; y < IMG_H; ++y) {
        uchar *line = img.scanLine(y);
        for (int x = 0; x < IMG_W; ++x)
            line[x] = (binary[y * IMG_W + x] > 0.5) ? 20 : 255;
    }

    QByteArray pngBytes;
    QBuffer buf(&pngBytes);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(pngBytes.toBase64());
}

/*
 * Точка входа: загружает эталоны из data/ и тестовые образы из test/,
 * обучает сеть Хопфилда, проверяет устойчивость эталонов и восстановление
 * всех тестовых изображений, выводит статистику в консоль и открывает QML-окно.
 */
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    const QString dataDir = QString::fromUtf8(DATA_DIR);
    const QString testDir = QString::fromUtf8(TEST_DIR);

    std::cout << "=== ЛР-3: восстановление букв, бинарная сеть Хопфилда ("
              << N_FEATURES << " нейронов) ===\n";
    std::cout << "Эталоны: " << dataDir.toStdString() << "\n";
    std::cout << "Тесты:   " << testDir.toStdString() << "\n\n";

    std::vector<LetterSample> samples;
    QString err;
    if (!loadDataset(dataDir, samples, err)) {
        std::cerr << "ОШИБКА: " << err.toStdString() << '\n';
        return 1;
    }

    std::vector<TestSample> tests;
    if (!loadTestDataset(testDir, tests, err)) {
        std::cerr << "ОШИБКА: " << err.toStdString() << '\n';
        return 1;
    }

    std::vector<HopfieldNetwork::State> patterns;
    QVariantList referenceModel;
    patterns.reserve(samples.size());
    for (const LetterSample &s : samples) {
        patterns.push_back(HopfieldNetwork::toBipolar(s.x));
        QVariantMap ref;
        ref["classId"] = s.id;
        ref["label"] = s.label;
        ref["image"] = toDataUrl(s.x);
        referenceModel.append(ref);
    }

    HopfieldNetwork net(N_FEATURES);
    net.train(patterns, TRAIN_RULE);
    std::cout << "Метод обучения: " << trainRuleName(TRAIN_RULE) << "\n\n";

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "--- Проверка эталонов ---\n";
    for (size_t i = 0; i < patterns.size(); ++i) {
        HopfieldNetwork::State state = patterns[i];
        const int iters = net.restore(state, MAX_ITERATIONS);
        const int dist  = HopfieldNetwork::hammingDistance(state, patterns[i]);
        std::cout << "  " << samples[i].id << " (\"" << samples[i].label.toStdString()
                  << "\"): итераций = " << iters
                  << ", ошибок = " << dist
                  << ", E = " << net.energy(state) << '\n';
    }

    std::cout << "\n--- Тестирование на папке test/ (" << tests.size() << " изображений) ---\n";
    QVariantList resultsModel;
    int exactMatches = 0;
    int classOk[N_PATTERNS] = {};
    int classTotal[N_PATTERNS] = {};

    for (const TestSample &t : tests) {
        const int expectedIdx = t.classId - 1;
        const HopfieldNetwork::State inputState = HopfieldNetwork::toBipolar(t.x);
        HopfieldNetwork::State state = inputState;

        const int distBefore = HopfieldNetwork::hammingDistance(inputState, patterns[expectedIdx]);
        const int iters = net.restore(state, MAX_ITERATIONS);

        int distAfter = 0;
        const int bestIdx = findClosest(state, patterns, distAfter);
        const bool ok = (bestIdx == expectedIdx && distAfter == 0);

        classTotal[expectedIdx]++;
        if (ok) {
            ++exactMatches;
            classOk[expectedIdx]++;
        }

        std::cout << "  [" << t.classId << " \"" << t.expectedLabel.toStdString() << "\"] "
                  << std::setw(20) << std::left << t.fileName.toStdString()
                  << std::right << "  до: " << std::setw(2) << distBefore
                  << "  после: " << std::setw(2) << distAfter
                  << "  -> " << samples[bestIdx].id << " \"" << samples[bestIdx].label.toStdString() << "\""
                  << "  итер.: " << iters
                  << (ok ? "  OK" : "  ОШИБКА") << '\n';

        QVariantMap item;
        item["classId"] = t.classId;
        item["expectedLabel"] = t.expectedLabel;
        item["predictedId"] = samples[bestIdx].id;
        item["predictedLabel"] = samples[bestIdx].label;
        item["fileName"] = t.fileName;
        item["inputImage"] = toDataUrl(t.x);
        item["outputImage"] = toDataUrl(HopfieldNetwork::toBinary(state));
        item["distBefore"] = distBefore;
        item["distAfter"] = distAfter;
        item["iterations"] = iters;
        item["ok"] = ok;
        resultsModel.append(item);
    }

    const double accuracy = 100.0 * exactMatches / tests.size();
    std::cout << "\nИтог по классам:\n";
    for (int i = 0; i < N_PATTERNS; ++i) {
        std::cout << "  " << samples[i].id << " (\"" << samples[i].label.toStdString()
                  << "\"): " << classOk[i] << " / " << classTotal[i] << '\n';
    }
    std::cout << "Всего точно восстановлено: " << exactMatches << " / " << tests.size()
              << " (" << std::setprecision(1) << accuracy << "%)\n";

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("referenceModel", referenceModel);
    engine.rootContext()->setContextProperty("resultsModel", resultsModel);
    engine.rootContext()->setContextProperty("exactMatches", exactMatches);
    engine.rootContext()->setContextProperty("totalTests", static_cast<int>(tests.size()));
    engine.rootContext()->setContextProperty("trainRuleText",
                                             QString::fromUtf8(trainRuleName(TRAIN_RULE)));
    engine.rootContext()->setContextProperty("accuracyText",
                                             QString::number(accuracy, 'f', 1) + "%");

    engine.load(QUrl::fromLocalFile(QString::fromUtf8(QML_FILE)));


    return app.exec();
}
