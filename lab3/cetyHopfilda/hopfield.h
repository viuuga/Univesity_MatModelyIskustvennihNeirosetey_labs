#ifndef HOPFIELD_H
#define HOPFIELD_H

#include <vector>

class HopfieldNetwork
{
public:
    using State = std::vector<int>;

    enum class TrainRule
    {
        Hebbian,
        Projection
    };

    explicit HopfieldNetwork(int neuronCount);

    void train(const std::vector<State> &patterns, TrainRule rule = TrainRule::Hebbian);
    int restore(State &state, int maxIterations = 100) const;
    double energy(const State &state) const;

    int size() const { return n_; }

    static State toBipolar(const std::vector<double> &binary);
    static std::vector<double> toBinary(const State &state);
    static int hammingDistance(const State &a, const State &b);

private:
    void trainHebbian(const std::vector<State> &patterns);
    void trainProjection(const std::vector<State> &patterns);

    int n_;
    std::vector<double> w_;
};

#endif
