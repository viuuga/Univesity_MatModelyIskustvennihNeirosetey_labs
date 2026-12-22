#include "dataset.h"

#include <QDir>
#include <QImage>
#include <algorithm>
#include <array>
#include <iostream>

static const std::array<const char *, N_PATTERNS> LETTER_LABELS = {
    "е", "ж", "з", "и", "к"
};

/*
 * Возвращает яркость пикселя (x, y) в оттенках серого (0..255).
 * При наличии прозрачности цвет накладывается на белый фон:
 *   C' = (C * a + 255 * (255 - a)) / 255
 * затем вычисляется яркость по формуле qGray (0.30*R + 0.59*G + 0.11*B).
 */
static int grayAt(const QImage &img, int x, int y)
{
    const QRgb c = img.pixel(x, y);
    const int a = qAlpha(c);
    const int r = (qRed(c)   * a + 255 * (255 - a)) / 255;
    const int g = (qGreen(c) * a + 255 * (255 - a)) / 255;
    const int b = (qBlue(c)  * a + 255 * (255 - a)) / 255;
    return qGray(r, g, b);
}

/*
 * Загружает ч/б изображение по пути path, при необходимости масштабирует до 8x16
 * и переводит в бинарный вектор x с элементами {0.0, 1.0}:
 *   x_i = 1.0, если gray_i < 128 (чёрный пиксель); иначе 0.0 (белый фон).
 */
bool loadImage(const QString &path, std::vector<double> &x, QString &error)
{
    QImage img(path);
    if (img.isNull()) {
        error = "не удалось загрузить изображение: " + path;
        return false;
    }

    if (img.width() != IMG_W || img.height() != IMG_H) {
        img = img.scaled(IMG_W, IMG_H, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }

    img = img.convertToFormat(QImage::Format_ARGB32);

    x.resize(N_FEATURES);
    for (int y = 0; y < IMG_H; ++y) {
        for (int xx = 0; xx < IMG_W; ++xx) {
            x[y * IMG_W + xx] = (grayAt(img, xx, y) < 128) ? 1.0 : 0.0;
        }
    }
    return true;
}

/*
 * Загружает 5 эталонных изображений 1.png .. 5.png из каталога dir
 * и заполняет вектор samples с метками классов.
 */
bool loadDataset(const QString &dir, std::vector<LetterSample> &samples, QString &error)
{
    samples.clear();
    QDir d(dir);

    for (int i = 0; i < N_PATTERNS; ++i) {
        const int id = i + 1;
        const QString path = d.filePath(QString("%1.png").arg(id));

        LetterSample s;
        s.id = id;
        s.label = QString::fromUtf8(LETTER_LABELS[i]);
        if (!loadImage(path, s.x, error))
            return false;

        samples.push_back(std::move(s));
    }
    return true;
}

/*
 * Загружает все тестовые изображения из подпапок 1 .. 5 каталога dir.
 * Для каждого файла сохраняет номер класса, ожидаемую букву, имя файла и вектор пикселей.
 */
bool loadTestDataset(const QString &dir, std::vector<TestSample> &samples, QString &error)
{
    samples.clear();
    QDir root(dir);
    const QStringList filters = QStringList() << "*.png" << "*.jpg" << "*.bmp";

    for (int i = 0; i < N_PATTERNS; ++i) {
        const int id = i + 1;
        QDir clsDir(root.filePath(QString::number(id)));
        const QStringList files = clsDir.entryList(filters, QDir::Files, QDir::Name);

        for (const QString &name : files) {
            TestSample s;
            s.classId = id;
            s.expectedLabel = QString::fromUtf8(LETTER_LABELS[i]);
            s.fileName = name;
            if (!loadImage(clsDir.filePath(name), s.x, error))
                return false;
            samples.push_back(std::move(s));
        }
    }

    if (samples.empty()) {
        error = "в папке " + dir + " не найдены тестовые изображения (ожидаются подпапки 1..5)";
        return false;
    }
    return true;
}

/*
 * Выводит бинарное изображение 8x16 в консоль символами '#' (1) и '.' (0).
 */
void printBinaryImage(const std::vector<double> &x)
{
    for (int y = 0; y < IMG_H; ++y) {
        std::cout << "    ";
        for (int xx = 0; xx < IMG_W; ++xx)
            std::cout << (x[y * IMG_W + xx] > 0.5 ? '#' : '.') << " ";
        std::cout << '\n';
    }
}
