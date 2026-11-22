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
    QDir root(dir);




    const QStringList filters = QStringList() << "*.png" << "*.jpg" << "*.bmp";

    for (int digit = 0; digit < N_CLASSES; ++digit) {
        QDir d(root.filePath(QString::number(digit)));
        const QStringList files = d.entryList(filters, QDir::Files, QDir::Name);




        for (const QString &name : files) {
            QImage img(d.filePath(name));
            img = img.convertToFormat(QImage::Format_ARGB32);



            std::vector<int> gray(N_FEATURES);
            int mn = 255, mx = 0;




            for (int y = 0; y < IMG_H; ++y) {
                for (int x = 0; x < IMG_W; ++x) {
                    const int g = grayAt(img, x, y);
                    gray[y * IMG_W + x] = g;
                    mn = std::min(mn, g);
                    mx = std::max(mx, g);
                }
            }



            const int  thr     = (mn + mx) / 2;
            int dark = 0;
            for (int i = 0; i < N_FEATURES; ++i)
                dark += (gray[i] < thr);

            const bool darkInk = (dark * 2 <= N_FEATURES);


            DigitSample s;
            s.digit = digit;
            s.x.resize(N_FEATURES);
            s.t.assign(N_CLASSES, 0.0);
            s.t[digit] = 1.0;




            for (int i = 0; i < N_FEATURES; ++i) {
                const bool on = darkInk ? (gray[i] < thr) : (gray[i] > thr);
                s.x[i] = on ? 1.0 : 0.0;
            }



            samples.push_back(std::move(s));
        }

        std::cout << "  класс " << digit << ": " << files.size() << " изображений\n";
    }




    if (samples.empty()) { error = "в " + dir + " нет изображений"; return false; }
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