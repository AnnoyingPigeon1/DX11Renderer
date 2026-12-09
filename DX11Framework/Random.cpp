#include "Random.h"
#include <random>

float Random::GetRandomRange(float Min, float Max)
{
    std::random_device rd;
    std::mt19937 rng(rd());
    std::uniform_real_distribution<float> distr(Min, Max);

    return distr(rng);
}
