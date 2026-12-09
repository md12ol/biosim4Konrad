#include "behaviourLog.h"

#include <iostream>
#include <numeric>
#include <ostream>

#include "grid.h"
#include "simulator.h"

namespace BS {


    void BehaviourLog::initialize() {
        miceRefuge = 0;
        miceFood = 0;
        miceRefugeFood = 0;
        miceExposed = 0;
        catsAllLocations = 0;
        catsNearSafeAreas = 0;

        incrementalMeanMouseCatDistance = 0.0;

        eatenMouseSafeAreaDistances = std::vector<float>();
        eatenMouseFoodAreaDistances = std::vector<float>();
    }


    // Calculates a percentage, where mice tend to spend their time during a generation.
    float BehaviourLog::calculatePercentage(const uint16_t cellType) {
        if (cellType == SAFEAREA) {
            return static_cast<float>(miceRefuge) / (miceRefuge + miceFood + miceRefugeFood + miceExposed);
        }
        if (cellType == FOODAREA) {
            return static_cast<float>(miceFood) / (miceRefuge + miceFood + miceRefugeFood + miceExposed);
        }
        if (cellType == SAFEFOODAREA) {
            return static_cast<float>(miceRefugeFood) / (miceRefuge + miceFood + miceRefugeFood + miceExposed);
        }
        if (cellType == EMPTY) {
            return static_cast<float>(miceExposed) / (miceRefuge + miceFood + miceRefugeFood + miceExposed);
        }
        return -1.0;
    }


    // Calculates the mean value of the distance between mice and cats. Gets called every ten simSteps.
    void BehaviourLog::addToIncrementalMeanMouseCatDistance(unsigned simStep, float value) {
        incrementalMeanMouseCatDistance = incrementalMeanMouseCatDistance + (value - incrementalMeanMouseCatDistance) / (simStep / 10 + 1);
    }


    // Calculates the mean value of the distances between eaten mice and specified cells.
    float BehaviourLog::calculateMeanEatenMouseCellDistance(const uint16_t cellType) {
        if (cellType == SAFEAREA && (p.safeAreaType == 0 || eatenMouseSafeAreaDistances.empty())) {
            return -1.0;
        }
        if (cellType == FOODAREA && (p.foodAreaType == 0 || eatenMouseFoodAreaDistances.empty())) {
            return -1.0;
        }

        if (cellType == SAFEAREA) {
            float summe = std::accumulate(eatenMouseSafeAreaDistances.begin(), eatenMouseSafeAreaDistances.end(), 0.0);
            return summe / eatenMouseSafeAreaDistances.size();
        }

        if (cellType == FOODAREA) {
            float summe = std::accumulate(eatenMouseFoodAreaDistances.begin(), eatenMouseFoodAreaDistances.end(), 0.0);
            return summe / eatenMouseFoodAreaDistances.size();
        }
        return -1.0;
    }


    // Calculates the median value of the distances between eaten mice and specified cells.
    float BehaviourLog::calculateMedianEatenMouseCellDistance(const uint16_t cellType) {
        if (cellType == SAFEAREA && (p.safeAreaType == 0 || eatenMouseSafeAreaDistances.empty())) {
            return -1.0;
        }
        if (cellType == FOODAREA && (p.foodAreaType == 0 || eatenMouseFoodAreaDistances.empty())) {
            return -1.0;
        }

        if (cellType == SAFEAREA) {
            size_t n = eatenMouseSafeAreaDistances.size() / 2;
            std::nth_element(eatenMouseSafeAreaDistances.begin(), eatenMouseSafeAreaDistances.begin() + n, eatenMouseSafeAreaDistances.end());

            if (eatenMouseSafeAreaDistances.size() % 2 == 0) {
                return eatenMouseSafeAreaDistances.at(n);
            } else {
                float leftMaximum = *std::max_element(eatenMouseSafeAreaDistances.begin(), eatenMouseSafeAreaDistances.begin() + n);
                return (leftMaximum + eatenMouseSafeAreaDistances.at(n)) / 2.0;
            }
        }

        if (cellType == FOODAREA) {
            if (cellType == SAFEAREA && (p.safeAreaType == 0 || eatenMouseSafeAreaDistances.empty())) {
                return -1.0;
            }
            if (cellType == FOODAREA && (p.foodAreaType == 0 || eatenMouseFoodAreaDistances.empty())) {
                return -1.0;
            }

            size_t n = eatenMouseFoodAreaDistances.size() / 2;
            std::nth_element(eatenMouseFoodAreaDistances.begin(), eatenMouseFoodAreaDistances.begin() + n, eatenMouseFoodAreaDistances.end());

            if (eatenMouseFoodAreaDistances.size() % 2 == 0) {
                return eatenMouseFoodAreaDistances.at(n);
            } else {
                float leftMaximum = *std::max_element(eatenMouseFoodAreaDistances.begin(), eatenMouseFoodAreaDistances.begin() + n);
                return (leftMaximum + eatenMouseFoodAreaDistances.at(n)) / 2.0;
            }
        }
        return -1.0;
    }
}
