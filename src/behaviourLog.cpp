#include "behaviourLog.h"

#include <iostream>
#include <ostream>

#include "grid.h"
#include "simulator.h"

namespace BS {

    void BehaviourLog::initialize() {
        miceRefuge = 0;
        miceFood = 0;
        miceRefugeFood = 0;
        miceExposed = 0;

        incrementalMeanMouseCatDistance = 0.0;
    }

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

    void BehaviourLog::addToIncrementalMeanMouseCatDistance(unsigned simStep, float value) {
        incrementalMeanMouseCatDistance = incrementalMeanMouseCatDistance + (value - incrementalMeanMouseCatDistance) / (simStep / 10 + 1);
    }


}
