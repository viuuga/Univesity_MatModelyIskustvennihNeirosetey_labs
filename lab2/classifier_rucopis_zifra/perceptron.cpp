#include "perceptron.h"

#include <cmath>
#include <random>
#include <iostream>
#include <iomanip>

static inline double sigmoid(double net) { return 1.0 / (1.0 + std::exp(-net)); }




Perceptron::Perceptron(int inputs, int outputs, double eta, unsigned seed)
    : in_(inputs), out_(outputs), eta_(eta),
    w_(outputs, Vector(inputs, 0.0)), b_(outputs, 0.0)
{
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(-0.5, 0.5);
    for (int j = 0; j < out_; ++j)
        for (int i = 0; i < in_; ++i)
            w_[j][i] = dist(rng);
}




Perceptron::Vector Perceptron::forward(const Vector &x) const
{
    Vector y(out_);
    for (int j = 0; j < out_; ++j) {
        const Vector &w = w_[j];
        double net = b_[j];
        for (int i = 0; i < in_; ++i)
            net += w[i] * x[i];
        y[j] = sigmoid(net);
    }
    return y;
}




int Perceptron::classify(const Vector &x) const
{
    const Vector y = forward(x);
    int best = 0;
    for (int j = 1; j < out_; ++j)
        if (y[j] > y[best]) best = j;
    return best;
}




double Perceptron::trainEpoch(const std::vector<Vector> &X, const std::vector<Vector> &T)
{
    double sum = 0.0;
    for (size_t k = 0; k < X.size(); ++k) {
        const Vector y = forward(X[k]);
        for (int j = 0; j < out_; ++j) {
            const double e = T[k][j] - y[j];
            sum += e * e;


            const double d = e * y[j] * (1.0 - y[j]);
            const double step = eta_ * d;

            Vector &w = w_[j];
            for (int i = 0; i < in_; ++i)
                w[i] += step * X[k][i];
            b_[j] += step;
        }
    }
    return sum / (X.size() * out_);
}



double Perceptron::mse(const std::vector<Vector> &X, const std::vector<Vector> &T) const
{
    double sum = 0.0;
    for (size_t k = 0; k < X.size(); ++k) {
        const Vector y = forward(X[k]);
        for (int j = 0; j < out_; ++j) {
            const double e = T[k][j] - y[j];
            sum += e * e;
        }
    }
    return sum / (X.size() * out_);
}



int Perceptron::countErrors(const std::vector<Vector> &X, const std::vector<int> &labels) const
{
    int err = 0;
    for (size_t k = 0; k < X.size(); ++k)
        err += (classify(X[k]) != labels[k]);
    return err;
}



int Perceptron::train(const std::vector<Vector> &X, const std::vector<Vector> &T,
                      const std::vector<int> &labels, int maxEpochs, double stopMse,
                      bool verbose)
{
    for (int ep = 1; ep <= maxEpochs; ++ep) {
        const double m  = trainEpoch(X, T);
        const int    err = countErrors(X, labels);




        if (verbose && (ep <= 5 || ep % 50 == 0))
            std::cout << "  эпоха " << std::setw(5) << ep
                      << "   MSE = " << std::fixed << std::setprecision(5) << m
                      << "   ошибок: " << err << " / " << X.size() << '\n';



        if (err == 0 && m < stopMse) {
            if (verbose)
                std::cout << "  сходимость на эпохе " << ep
                          << ": MSE = " << m << ", ошибок 0\n";
            return ep;
        }
    }



    return -1;
}
