// peeps.cpp
// Manages a container of individual agents of type Indiv and their
// locations in the grid container

#include <iostream>
#include <cassert>
#include <numeric>
#include <utility>
#include <algorithm>
#include "simulator.h"

namespace BS {


Peeps::Peeps()
{
}


void Peeps::init(unsigned population)
{
    // Index 0 is reserved, so add one:
    individuals.resize(population + 1);
}


// Safe to call during multithread mode.
// Indiv will remain alive and in-world until end of sim step when
// drainDeathQueue() is called. It's ok if the same agent gets
// queued for death multiple times. It does not make sense to
// call this function for agents already dead.
void Peeps::queueForDeath(const Indiv &indiv)
{
    assert(indiv.alive);

    #pragma omp critical
    {
        deathQueue.push_back(indiv.index);
    }
}


// Called in single-thread mode at end of sim step. This executes all the
// queued deaths, removing the dead agents from the grid.
void Peeps::drainDeathQueue()
{
    // Threads fill the queue in an order that changes from run to run; index order does not.
    std::sort(deathQueue.begin(), deathQueue.end());
    auto const &foodAreaLocs = grid.getFoodAreaLocations();
    for (uint16_t index : deathQueue) {
        auto & indiv = peeps[index];
        // Edge case of mouse standing on a food tile and getting eaten by a cat.
        for (Coord loc : foodAreaLocs) {
            if (loc == indiv.loc) {
                grid.set(indiv.loc, FOODAREA);
                indiv.alive = false;
                break;
            }
        }
        if (indiv.alive == true) {
            grid.set(indiv.loc, 0);
            indiv.alive = false;
        }
    }
    deathQueue.clear();
}


// Safe to call during multithread mode. Indiv won't move until end
// of sim step when drainMoveQueue() is called. Should only be called
// for living agents. It's ok if multiple agents are queued to move
// to the same location; only the first one will actually get moved.
void Peeps::queueForMove(const Indiv &indiv, Coord newLoc)
{
    assert(indiv.alive);

    #pragma omp critical
    {
        auto record = std::make_pair<uint16_t, Coord>(uint16_t(indiv.index), Coord(newLoc));
        moveQueue.push_back(record);
    }
}


// Called in single-thread mode at end of sim step. This executes all the
// queued movements. Each movement is typically one 8-neighbor cell distance
// but this function can move an individual any arbitrary distance. It is
// possible that an agent queued for movement was recently killed when the
// death queue was drained, so we'll ignore already-dead agents.
void Peeps::drainMoveQueue()
{
    // Index order, so that when two individuals want the same cell the lower index gets it
    // in every run, whatever order the threads queued them in.
    std::stable_sort(moveQueue.begin(), moveQueue.end(),
        [](const std::pair<uint16_t, Coord> &a, const std::pair<uint16_t, Coord> &b) { return a.first < b.first; });
    for (auto& moveRecord : moveQueue) {
        auto & indiv = peeps[moveRecord.first];
        if (indiv.alive) {
            Coord newLoc = moveRecord.second;
            Dir moveDir = (newLoc - indiv.loc).asDir();
            if (grid.isEmptyAt(newLoc) || grid.isFoodAreaAt(newLoc) ||
                (indiv.species == "mouse" && (grid.isSafeAreaAt(newLoc) || grid.isSafeFoodAreaAt(newLoc)))) {
                auto const &safeAreaLocs = grid.getSafeAreaLocations();
                auto const &foodAreaLocs = grid.getFoodAreaLocations();
                auto const &safeFoodAreaLocs = grid.getSafeFoodAreaLocations();
                for (Coord loc : safeAreaLocs) {
                    if (loc == indiv.loc) {
                        // Only mice can stand on safeAreas
                        assert(indiv.species == "mouse");
                        grid.set(indiv.loc, SAFEAREA);
                        grid.set(newLoc, indiv.index);
                        indiv.loc = newLoc;
                        indiv.lastMoveDir = moveDir;
                        break;
                    }
                }
                if (indiv.loc != newLoc) {
                    for (Coord loc : foodAreaLocs) {
                        if (loc == indiv.loc) {
                            // After a mice moves away from a food area it needs to be set to food area again
                            grid.set(indiv.loc, FOODAREA);
                            grid.set(newLoc, indiv.index);
                            indiv.loc = newLoc;
                            indiv.lastMoveDir = moveDir;
                            break;
                        }
                    }
                }
                if (indiv.loc != newLoc) {
                    for (Coord loc : safeFoodAreaLocs) {
                        if (loc == indiv.loc) {
                            // After a mouse moves away from a safe food area it needs to be set to a safe food area
                            grid.set(indiv.loc, SAFEFOODAREA);
                            grid.set(newLoc, indiv.index);
                            indiv.loc = newLoc;
                            indiv.lastMoveDir = moveDir;
                            break;
                        }
                    }
                }
                if (indiv.loc != newLoc) {
                    grid.set(indiv.loc, 0);
                    grid.set(newLoc, indiv.index);
                    indiv.loc = newLoc;
                    indiv.lastMoveDir = moveDir;
                }
            }
        }
    }
    moveQueue.clear();
}

// Safe to call during multithread mode. Records that a cat attacked a mouse this simulator
// step; the cat is credited by drainKillQueue().
void Peeps::queueForKill(const Indiv &cat, const Indiv &mouse)
{
    #pragma omp critical
    {
        killQueue.emplace_back(cat.index, mouse.index);
    }
}


// Called in single-thread mode at end of sim step, before drainDeathQueue(). Each mouse
// credits one kill, to the lowest-index cat that attacked it. Also calculates the shortest
// distance from a mouse to the nearest food area and safe area.
void Peeps::drainKillQueue()
{
    auto const &foodAreaLocsAtBeginning = grid.getFoodAreaLocationsAtBeginning();
    auto const &safeFoodAreaLocs = grid.getSafeFoodAreaLocations();
    auto const &safeAreaLocs = grid.getSafeAreaLocations();

    std::sort(killQueue.begin(), killQueue.end());
    for (auto const &[cat, mouse] : killQueue) {
        if (!individuals[mouse].eatenByCat) {
            individuals[cat].foodEaten = individuals[cat].foodEaten + 1;
        }
        individuals[mouse].eatenByCat = true;

        // Calculate the nearest distances
        float nearestMouseSafeAreaDistance = std::numeric_limits<float>::max();
        float nearestMouseFoodAreaDistance = std::numeric_limits<float>::max();

        // Loop for distances between eaten mice and safe areas
        for (Coord loc : safeAreaLocs) {
            if (grid.getDistance(loc, individuals[mouse].loc) < nearestMouseSafeAreaDistance) {
                nearestMouseSafeAreaDistance = grid.getDistance(loc, individuals[mouse].loc);
            }
        }

        // Loop for distances between eaten mice and food areas (the ones defined by foodAreaType at the start)
        for (Coord loc : foodAreaLocsAtBeginning) {
            if (grid.getDistance(loc, individuals[mouse].loc) < nearestMouseFoodAreaDistance) {
                nearestMouseFoodAreaDistance = grid.getDistance(loc, individuals[mouse].loc);
            }
        }

        // Loop for distances between eaten mice and safe food areas
        for (Coord loc : safeFoodAreaLocs) {
            if (grid.getDistance(loc, individuals[mouse].loc) < nearestMouseSafeAreaDistance) {
                nearestMouseSafeAreaDistance = grid.getDistance(loc, individuals[mouse].loc);
            }
            if (grid.getDistance(loc, individuals[mouse].loc) < nearestMouseFoodAreaDistance) {
                nearestMouseFoodAreaDistance = grid.getDistance(loc, individuals[mouse].loc);
            }
        }

        // Add the values to their vectors after the loops
        behaviourLog.eatenMouseFoodAreaDistances.push_back(nearestMouseFoodAreaDistance);
        if (p.safeAreaType != 0) {
            behaviourLog.eatenMouseSafeAreaDistances.push_back(nearestMouseSafeAreaDistance);
        }

    }
    killQueue.clear();
}

} // end namespace BS
