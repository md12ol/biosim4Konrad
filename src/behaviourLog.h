#ifndef BEHAVIOURLOG_H_INCLUDED
#define BEHAVIOURLOG_H_INCLUDED
#include <cstdint>
#include <string>
#include <vector>


namespace BS {

    class BehaviourLog {
        public:
            uint32_t miceRefuge;
            uint32_t miceFood;
            uint32_t miceRefugeFood;
            uint32_t miceExposed;
            uint32_t catsAllLocations;
            uint32_t catsNearSafeAreas;

            float incrementalMeanMouseCatDistance;

            std::vector<float> eatenMouseSafeAreaDistances;
            std::vector<float> eatenMouseFoodAreaDistances;

            void initialize();
            float calculatePercentage(uint16_t cellType);
            void addToIncrementalMeanMouseCatDistance(unsigned simStep, float value);
            float calculateMeanEatenMouseCellDistance(uint16_t cellType);
            float calculateMedianEatenMouseCellDistance(uint16_t cellType);

    };
}


#endif //BEHAVIOURLOG_H_INCLUDED
