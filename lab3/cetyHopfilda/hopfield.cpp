#include "hopfield.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <stdexcept>

using Matrix = std::vector<std::vector<double>>;

/*
 * Вычисляет обратную матрицу A^(-1) методом Гаусса-Жордана с выбором главного элемента:
 *   [A | I] -> [I | A^(-1)]
 */
static Matrix invertMatrix(Matrix a)
{
    const int p = static_cast<int>(a.size());
    Matrix inv(p, std::vector<double>(p, 0.0));
    for (int i = 0; i < p; ++i)
        inv[i][i] = 1.0;

    for (int col = 0; col < p; ++col) {
        int pivot = col;
        for (int r = col + 1; r < p; ++r) {
            if (std::abs(a[r][col]) > std::abs(a[pivot][col]))
                pivot = r;
        }
        if (std::abs(a[pivot][col]) < 1e-12)
            throw std::runtime_error("patterns are linearly dependent");

        std::swap(a[col], a[pivot]);
        std::swap(inv[col], inv[pivot]);

        const double diag = a[col][col];
        for (int j = 0; j < p; ++j) {
            a[col][j] /= diag;
            inv[col][j] /= diag;
        }

        for (int r = 0; r < p; ++r) {
            if (r == col) continue;
            const double factor = a[r][col];
            for (int j = 0; j < p; ++j) {
                a[r][j] -= factor * a[col][j];
                inv[r][j] -= factor * inv[col][j];
            }
        }
    }
    return inv;
}

/*
 * Создаёт сеть Хопфилда из neuronCount нейронов и выделяет нулевую
 * матрицу весов W размером N x N.
 */
HopfieldNetwork::HopfieldNetwork(int neuronCount)
    : n_(neuronCount),
      w_(static_cast<size_t>(neuronCount) * neuronCount, 0.0)
{
    if (neuronCount <= 0)
        throw std::invalid_argument("neuronCount <= 0");
}

/*
 * Обучает сеть методом импорта весов по выбранному правилу rule
 * (по умолчанию TrainRule::Hebbian). Проверяет корректность входных эталонов
 * и вызывает соответствующий метод расчёта матрицы весов W.
 */
void HopfieldNetwork::train(const std::vector<State> &patterns, TrainRule rule)
{
    if (patterns.empty())
        throw std::invalid_argument("patterns is empty");

    for (const State &p : patterns) {
        if (static_cast<int>(p.size()) != n_)
            throw std::invalid_argument("pattern size != neuronCount");
    }

    if (rule == TrainRule::Hebbian)
        trainHebbian(patterns);
    else
        trainProjection(patterns);
}

/*
 * Вычисляет матрицу весов по правилу Хебба (распараллелено через OpenMP):
 *   W = (1 / N) * sum_{d=1..m} (X_d * X_d^T)
 *   w_ij = (1 / N) * sum_{d=1..m} (X_{i,d} * X_{j,d}),  w_ii = 0
 */
void HopfieldNetwork::trainHebbian(const std::vector<State> &patterns)
{
    const double invN = 1.0 / static_cast<double>(n_);

    #pragma omp parallel for collapse(2) schedule(static)
    for (int i = 0; i < n_; ++i) {
        for (int j = 0; j < n_; ++j) {
            if (i == j) {
                w_[i * n_ + j] = 0.0;
                continue;
            }
            double sum = 0.0;
            for (const State &p : patterns)
                sum += static_cast<double>(p[i] * p[j]);
            w_[i * n_ + j] = sum * invN;
        }
    }
}

/*
 * Вычисляет матрицу весов проекционным методом / псевдообратной матрицей (OpenMP):
 *   G = X^T * X
 *   W = X * G^(-1) * X^T
 *   w_ij = sum_{a=1..m} sum_{b=1..m} X_{i,a} * G^(-1)_{a,b} * X_{j,b},  w_ii = 0
 */
void HopfieldNetwork::trainProjection(const std::vector<State> &patterns)
{
    const int pCount = static_cast<int>(patterns.size());

    Matrix gram(pCount, std::vector<double>(pCount, 0.0));
    for (int a = 0; a < pCount; ++a) {
        for (int b = 0; b < pCount; ++b) {
            double dot = 0.0;
            for (int k = 0; k < n_; ++k)
                dot += static_cast<double>(patterns[a][k] * patterns[b][k]);
            gram[a][b] = dot;
        }
    }

    const Matrix gramInv = invertMatrix(gram);

    #pragma omp parallel for collapse(2) schedule(static)
    for (int i = 0; i < n_; ++i) {
        for (int j = 0; j < n_; ++j) {
            if (i == j) {
                w_[i * n_ + j] = 0.0;
                continue;
            }
            double sum = 0.0;
            for (int a = 0; a < pCount; ++a) {
                const double pai = static_cast<double>(patterns[a][i]);
                for (int b = 0; b < pCount; ++b)
                    sum += pai * gramInv[a][b] * static_cast<double>(patterns[b][j]);
            }
            w_[i * n_ + j] = sum;
        }
    }
}

/*
 * Асинхронно восстанавливает образ state до стабилизации или до maxIterations проходов.
 * На каждой итерации нейроны обновляются по одному в случайном порядке; взвешенная
 * сумма считается параллельно через OpenMP, затем применяется пороговая функция (порог = 0):
 *   net_i = sum_{j=0..N-1} w_ij * s_j
 *   s_i(t+1) = +1, если net_i > 0; -1, если net_i < 0; иначе s_i(t)
 * Возвращает число выполненных итераций.
 */
int HopfieldNetwork::restore(State &state, int maxIterations) const
{
    if (static_cast<int>(state.size()) != n_)
        throw std::invalid_argument("state size != neuronCount");

    std::vector<int> order(n_);
    std::iota(order.begin(), order.end(), 0);
    std::mt19937 rng(42);

    for (int iter = 1; iter <= maxIterations; ++iter) {
        std::shuffle(order.begin(), order.end(), rng);
        bool changed = false;

        for (int i : order) {
            const int row = i * n_;
            double net = 0.0;

            #pragma omp parallel for reduction(+:net) schedule(static)
            for (int j = 0; j < n_; ++j)
                net += w_[row + j] * static_cast<double>(state[j]);

            int next = state[i];
            if (net > 1e-12)       next =  1;
            else if (net < -1e-12) next = -1;

            if (next != state[i]) {
                state[i] = next;
                changed = true;
            }
        }

        if (!changed)
            return iter;
    }
    return maxIterations;
}

/*
 * Вычисляет энергию Ляпунова для состояния state (распараллелено через OpenMP):
 *   E(s) = -0.5 * sum_{i=0..N-1} sum_{j=0..N-1} w_ij * s_i * s_j
 */
double HopfieldNetwork::energy(const State &state) const
{
    if (static_cast<int>(state.size()) != n_)
        throw std::invalid_argument("state size != neuronCount");

    double sum = 0.0;
    #pragma omp parallel for reduction(+:sum) schedule(static)
    for (int i = 0; i < n_; ++i) {
        const int row = i * n_;
        const double si = static_cast<double>(state[i]);
        for (int j = 0; j < n_; ++j)
            sum += w_[row + j] * si * static_cast<double>(state[j]);
    }
    return -0.5 * sum;
}

/*
 * Преобразует бинарный вектор {0.0, 1.0} в биполярное состояние {-1, +1}:
 *   s_i = +1, если x_i > 0.5; иначе -1  (для значений 0/1: s_i = 2*x_i - 1)
 */
HopfieldNetwork::State HopfieldNetwork::toBipolar(const std::vector<double> &binary)
{
    State s(binary.size());
    for (size_t i = 0; i < binary.size(); ++i)
        s[i] = (binary[i] > 0.5) ? 1 : -1;
    return s;
}

/*
 * Преобразует биполярное состояние {-1, +1} обратно в бинарный вектор {0.0, 1.0}:
 *   x_i = (s_i + 1) / 2
 */
std::vector<double> HopfieldNetwork::toBinary(const State &state)
{
    std::vector<double> b(state.size());
    for (size_t i = 0; i < state.size(); ++i)
        b[i] = (state[i] > 0) ? 1.0 : 0.0;
    return b;
}

/*
 * Вычисляет расстояние Хэмминга (число несовпадающих координат) между векторами a и b:
 *   d(a, b) = sum_{i=0..N-1} [a_i != b_i]
 */
int HopfieldNetwork::hammingDistance(const State &a, const State &b)
{
    int dist = 0;
    for (size_t i = 0; i < a.size(); ++i)
        dist += (a[i] != b[i]) ? 1 : 0;
    return dist;
}
