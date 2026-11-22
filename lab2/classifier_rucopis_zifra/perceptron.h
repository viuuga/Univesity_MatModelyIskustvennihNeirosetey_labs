#ifndef PERCEPTRON_H
#define PERCEPTRON_H

#include <QString>
#include <vector>

class Perceptron
{
public:
    using Vector = std::vector<double>;

    Perceptron(int inputs, int outputs, double eta, unsigned seed = 1);

    Vector forward(const Vector &x) const;
    int    classify(const Vector &x) const;

    double trainEpoch(const std::vector<Vector> &X, const std::vector<Vector> &T);
    int    train(const std::vector<Vector> &X, const std::vector<Vector> &T,
              const std::vector<int> &labels, int maxEpochs, double stopMse,
              bool verbose = true);

    double mse(const std::vector<Vector> &X, const std::vector<Vector> &T) const;
    int    countErrors(const std::vector<Vector> &X, const std::vector<int> &labels) const;

private:
    int in_, out_;
    double eta_;
    std::vector<Vector> w_;
    Vector b_;
};

#endif // PERCEPTRON_H