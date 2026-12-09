// endOfSimStep.cpp

#include <cassert>
#include <iostream>
#include <cmath>
#include "simulator.h"
#include "imageWriter.h"

namespace BS {

/*
At the end of each sim step, this function is called in single-thread
mode to take care of several things:

1. We may kill off some agents if a "radioactive" scenario is in progress.
2. We may flag some agents as meeting some challenge criteria, if such
   a scenario is in progress.
3. We then drain the deferred death queue.
4. We then drain the deferred movement queue.
5. We fade the signal layer(s) (pheromones).
6. We save the resulting world condition as a single image frame (if
   p.saveVideo is true).
*/

void endOfSimStep(unsigned simStep, unsigned run, unsigned generation) {
    if (p.challengeMice == CHALLENGE_RADIOACTIVE_WALLS) {
        // During the first half of the generation, the west wall is radioactive,
        // where X == 0. In the last half of the generation, the east wall is
        // radioactive, where X = the area width - 1. There's an exponential
        // falloff of the danger, falling off to zero at the arena half line.
        int16_t radioactiveX = (simStep < p.stepsPerGeneration / 2) ? 0 : p.sizeX - 1;

        for (uint16_t index = 1; index <= p.population; ++index) { // index 0 is reserved
            Indiv &indiv = peeps[index];
            if (indiv.alive) {
                int16_t distanceFromRadioactiveWall = std::abs(indiv.loc.x - radioactiveX);
                if (distanceFromRadioactiveWall < p.sizeX / 2) {
                    float chanceOfDeath = 1.0 / distanceFromRadioactiveWall;
                    if (randomUint() / (float)RANDOM_UINT_MAX < chanceOfDeath && indiv.species == "mouse") {
                        peeps.queueForDeath(indiv);
                    }
                }
            }
        }
    }

    // If the individual is touching any wall, we set its challengeFlag to true.
    // At the end of the generation, all those with the flag true will reproduce.
    if (p.challengeMice == CHALLENGE_TOUCH_ANY_WALL) {
        for (uint16_t index = 1; index <= p.population; ++index) { // index 0 is reserved
            Indiv &indiv = peeps[index];
            if ((indiv.loc.x == 0 || indiv.loc.x == p.sizeX - 1
             || indiv.loc.y == 0 || indiv.loc.y == p.sizeY - 1) && indiv.species == "mouse") {
                indiv.challengeBits = true;
             }
        }
    }

    // If this challenge is enabled, the individual gets a bit set in their challengeBits
    // member if they are within a specified radius of a barrier center. They have to
    // visit the barriers in sequential order.
    if (p.challengeMice == CHALLENGE_LOCATION_SEQUENCE) {
        float radius = 9.0;
        for (uint16_t index = 1; index <= p.population; ++index) { // index 0 is reserved
            Indiv &indiv = peeps[index];
            for (unsigned n = 0; n < grid.getBarrierCenters().size(); ++n) {
                unsigned bit = 1 << n;
                if ((indiv.challengeBits & bit) == 0) {
                    if (((indiv.loc - grid.getBarrierCenters()[n]).length() <= radius)
                        && indiv.species == "mouse") {
                        indiv.challengeBits |= bit;
                        }
                    break;
                }
            }
        }
    }

    // If the individual has moved on a food tile or stays there, we add 1 to their eaten food.
    if (p.challengeMice == CHALLENGE_MICE) {
        auto const &foodAreaLocs = grid.getFoodAreaLocations();
        auto const &safeFoodAreaLocs = grid.getSafeFoodAreaLocations();
        auto const &safeAreaLocs = grid.getSafeAreaLocations();
        float meanMiceCatDistanceForSimStep = 0.0;
        for (uint16_t index = 1; index <= p.population; ++index) {
            // index 0 is reserved
            Indiv &indiv = peeps[index];
            for (Coord loc : foodAreaLocs) {
                if (loc == indiv.loc) {
                    if (p.foodPerTile == 0) {
                        indiv.foodEaten = indiv.foodEaten + 1;
                    } else if (foodLayer.at(loc) >= 1.0) {
                        foodLayer.decrement(loc.x, loc.y);
                        indiv.foodEaten = indiv.foodEaten + 1;
                    }
                }
            }
            for (Coord loc : safeFoodAreaLocs) {
                if (loc == indiv.loc) {
                    if (p.foodPerTile == 0) {
                        indiv.foodEaten = indiv.foodEaten + 1;
                    } else if (foodLayer.at(loc) >= 1.0) {
                        foodLayer.decrement(loc.x, loc.y);
                        indiv.foodEaten = indiv.foodEaten + 1;
                    }
            if (indiv.species == "mouse") {
                if (std::find(foodAreaLocs.begin(), foodAreaLocs.end(), indiv.loc) != foodAreaLocs.end()) {
                    indiv.foodEaten = indiv.foodEaten + 1;

                    // Add to behaviour log
                    behaviourLog.miceFood = behaviourLog.miceFood + 1;

                } else if (std::find(safeFoodAreaLocs.begin(), safeFoodAreaLocs.end(), indiv.loc) != safeFoodAreaLocs.end()) {
                    indiv.foodEaten = indiv.foodEaten + 1;

                    // Add to behaviour log
                    behaviourLog.miceRefugeFood = behaviourLog.miceRefugeFood + 1;

                } else if (std::find(safeAreaLocs.begin(), safeAreaLocs.end(), indiv.loc) != safeAreaLocs.end()) {

                    // Add to the behaviour log
                    behaviourLog.miceRefuge = behaviourLog.miceRefuge + 1;

                } else {
                    // Add to the behaviour log
                    behaviourLog.miceExposed = behaviourLog.miceExposed + 1;
                }

                // For every tenth simStep: calculate the mean mice cat distance
                if (simStep == 0 || simStep % 10 == 0) {

                    float shortestMouseCatDistance = std::numeric_limits<float>::max();

                    // Get the shortest distance between a mouse and the nearest cat
                    for (uint16_t index = 1; index <= p.population; ++index) {
                        if (grid.getDistance(peeps[index].loc, indiv.loc) < shortestMouseCatDistance && peeps[index].species == "cat") {
                            shortestMouseCatDistance = grid.getDistance(peeps[index].loc, indiv.loc);
                        }
                    }

                    // Distance to cat is the shortestDistanceForMouse, so add it to means
                    meanMiceCatDistanceForSimStep = meanMiceCatDistanceForSimStep + (shortestMouseCatDistance - meanMiceCatDistanceForSimStep) / static_cast<float>(index);
                }
            } else {
                bool safeAreaFound = false;

                // Check, if the cat is within 3 cells of a safe area
                auto f = [&](Coord loc) {
                    if (std::find(safeAreaLocs.begin(), safeAreaLocs.end(), loc) != safeAreaLocs.end() || std::find(safeFoodAreaLocs.begin(), safeFoodAreaLocs.end(), loc) != safeFoodAreaLocs.end()) {
                        safeAreaFound = true;
                    }
                };

                visitNeighborhood(indiv.loc, 3.0, f);
                if (safeAreaFound) {
                    // Raise the counter for cats near safe areas
                    behaviourLog.catsNearSafeAreas = behaviourLog.catsNearSafeAreas + 1;
                }
                behaviourLog.catsAllLocations = behaviourLog.catsAllLocations + 1;
            }
        }
        if (simStep == 0 || simStep % 10 == 0) {
            behaviourLog.addToIncrementalMeanMouseCatDistance(simStep, meanMiceCatDistanceForSimStep);
        }
    }

    peeps.drainKillQueue();
    peeps.drainDeathQueue();
    peeps.drainMoveQueue();
    signals.drainIncrementQueue();
    signals.fade(0); // takes layerNum  todo!!!

    // saveVideoFrameSync() is the synchronous version of saveVideFrame()
    if (p.numRuns == 1) {
        if (p.saveVideo &&
                    ((generation % p.videoStride) == 0
                     || generation <= p.videoSaveFirstFrames
                     || (generation >= p.parameterChangeGenerationNumber
                         && generation <= p.parameterChangeGenerationNumber + p.videoSaveFirstFrames))) {
            if (!imageWriter.saveVideoFrameSync(simStep, run, generation)) {
                std::cout << "imageWriter busy" << std::endl;
            }
                         }
    } else {
        if (p.saveVideo &&
                ((run % p.videoStride) == 0
                    || run <= p.videoSaveFirstFrames
                    || (run >= p.parameterChangeGenerationNumber
                        && run <= p.parameterChangeGenerationNumber + p.videoSaveFirstFrames))) {
            if (!imageWriter.saveVideoFrameSync(-1, run, generation)) {
                std::cout << "imageWriter busy" << std::endl;
            }
                        }
    }
}

} // end namespace BS
