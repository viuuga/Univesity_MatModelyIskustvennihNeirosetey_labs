#include "mpneuron.h"

#include <stdexcept>

MPNeuron::MPNeuron(int inputCount, double eta)
    : w_(static_cast<size_t>(inputCount), 0.0), eta_(eta)
{
    if (inputCount <= 0) throw std::invalid_argument("inputCount <= 0");
    if (eta <= 0.0)      throw std::invalid_argument("eta <= 0");
}

double MPNeuron::net(const Sample &x) const
{
    double s = -theta_;
    for (size_t i = 0; i < x.size(); ++i)
        s += w_[i] * x[i];
    return s;
}

int MPNeuron::output(const Sample &x) const
{
    return net(x) >= 0.0 ? 1 : 0;
}

int MPNeuron::trainEpoch(const std::vector<Sample> &X, const std::vector<int> &T)
{
    if (X.size() != T.size())
        throw std::invalid_argument("X.size() != T.size()");

    int errors = 0;
    for (size_t k = 0; k < X.size(); ++k) {
        const int y = output(X[k]);
        const int e = T[k] - y;
        if (e == 0) continue;

        ++errors;
        for (size_t i = 0; i < w_.size(); ++i)
            w_[i] += eta_ * e * X[k][i];
        theta_ -= eta_ * e;
    }
    return errors;
}

int MPNeuron::train(const std::vector<Sample> &X, const std::vector<int> &T,
                    int maxEpochs, bool verbose)
{
    for (int epoch = 1; epoch <= maxEpochs; ++epoch) {
        const int err = trainEpoch(X, T);
        if (err == 0) return epoch;
    }
    return -1;
}