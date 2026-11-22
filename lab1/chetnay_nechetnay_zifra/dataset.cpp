#include "dataset.h"

#include <QImage>
#include <QDir>
#include <algorithm>
#include <iostream>

static int grayAt(const QImage &img, int x, int y)
{
    const QRgb c = img.pixel(x, y);
    const int a = qAlpha(c);
    const int r = (qRed(c)   * a + 255 * (255 - a)) / 255;
    const int g = (qGreen(c) * a + 255 * (255 - a)) / 255;
    const int b = (qBlue(c)  * a + 255 * (255 - a)) / 255;
    return qGray(r, g, b);
}

bool loadDataset(const QString &dir, std::vector<DigitSample> &samples, QString &error)
{
    samples.clear();
    QDir d(dir);

    for (int digit = 0; digit <= 9; ++digit) {
        const QString path = d.filePath(QString("%1.png").arg(digit));

        QImage img(path);

        img = img.convertToFormat(QImage::Format_ARGB32);

        std::vector<int> gray(N_FEATURES);
        int mn = 255, mx = 0, borderSum = 0, borderCnt = 0;

        for (int y = 0; y < IMG_H; ++y) {
            for (int x = 0; x < IMG_W; ++x) {
                const int g = grayAt(img, x, y);
                gray[y * IMG_W + x] = g;
                mn = std::min(mn, g);
                mx = std::max(mx, g);
                if (x == 0 || y == 0 || x == IMG_W - 1 || y == IMG_H - 1) {
                    borderSum += g; ++borderCnt;
                }
            }
        }

        const bool darkInk = (double(borderSum) / borderCnt) >= 128.0;
        const int  thr     = (mn + mx) / 2;

        DigitSample s;
        s.digit  = digit;
        s.target = (digit % 2 == 0) ? 1 : 0;
        s.x.resize(N_FEATURES);

        int ink = 0;
        for (int i = 0; i < N_FEATURES; ++i) {
            const bool on = darkInk ? (gray[i] < thr) : (gray[i] > thr);
            s.x[i] = on ? 1.0 : 0.0;
            ink += on ? 1 : 0;
        }

        samples.push_back(std::move(s));
    }
    return true;
}

void printBinaryImage(const std::vector<double> &x)
{
    for (int y = 0; y < IMG_H; ++y) {
        std::cout << "    ";
        for (int xx = 0; xx < IMG_W; ++xx)
            std::cout << (x[y * IMG_W + xx] > 0.5 ? '#' : '.') << " ";
        std::cout << '\n';
    }
}