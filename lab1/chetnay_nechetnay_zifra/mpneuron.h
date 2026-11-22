#ifndef MPNEURON_H
#define MPNEURON_H

#include <vector>

class MPNeuron
{
public:
    using Sample = std::vector<double>;

    MPNeuron(int inputCount, double eta);

    double net(const Sample &x) const;
    int    output(const Sample &x) const;

    int trainEpoch(const std::vector<Sample> &X, const std::vector<int> &T);

    int train(const std::vector<Sample> &X, const std::vector<int> &T,
              int maxEpochs, bool verbose = true);

    const std::vector<double> &weights() const { return w_; }
    double threshold() const { return theta_; }
    double eta()       const { return eta_;   }

private:
    std::vector<double> w_;
    double theta_ = 0.0;
    double eta_;
};

#endif // MPNEURON_H