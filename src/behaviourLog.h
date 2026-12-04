#ifndef BEHAVIOURLOG_H_INCLUDED
#define BEHAVIOURLOG_H_INCLUDED
#include <cstdint>
#include <string>


namespace BS {

    class BehaviourLog {
        public:
            uint32_t miceRefuge;
            uint32_t miceFood;
            uint32_t miceRefugeFood;
            uint32_t miceExposed;

            void initialize();
            float calculatePercentage(uint16_t cellType);
    };
}


#endif //BEHAVIOURLOG_H_INCLUDED
