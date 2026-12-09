// createSafeArea.cpp

#include <cassert>
#include <iostream>

#include "simulator.h"

namespace BS {

    // This generates safeArea points, which are grid locations with value
    // SAFEAREA. A list of safeArea locations is safed in private member
    // Grid::safeAreaLocation and, for some scenarios, Grid::safeAreaCenters.
    // Those members are available read-only with Grid::getSafeAreaLocations().
    // This function assumes an empty grid. This is typically called by
    // the main simulator thread after Grid::init() or Grid::zeroFill().

    // This file typically is under constant development and change for
    // specific scenarios.

    void Grid::createSafeArea(unsigned safeAreaType) {

        safeAreaLocations.clear();
        safeAreaCenters.clear();
        safeFoodAreaLocations.clear();
        safeFoodAreaCenters.clear();

        auto drawBox = [&](int16_t minX, int16_t minY, int16_t maxX, int16_t maxY) {
            for (int16_t x = minX; x <= maxX; ++x) {
                for (int16_t y = minY; y <= maxY; ++y) {
                    if (!grid.isBarrierAt(Coord(x, y))) {
                        if (grid.isFoodAreaAt(Coord(x, y))) {
                            grid.set(x, y, SAFEFOODAREA);
                            std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y));
                            foodAreaLocations.pop_back();
                            safeFoodAreaLocations.push_back({x, y});
                        } else {
                            grid.set(x, y, SAFEAREA);
                            safeAreaLocations.push_back( {x, y} );
                        }
                    }
                }
            }
        };

        switch (safeAreaType) {
        case 0:
           return;

        // Vertical bar in constant location
        case 1:
            {
            int16_t minX = p.sizeX / 2;
            int16_t maxX = minX + 1;
            int16_t minY = p.sizeY / 4;
            int16_t maxY = minY + p.sizeY / 2;

            for (int16_t x = minX; x <= maxX; ++x) {
                for (int16_t y = minY; y <= maxY; ++y) {
                    if (!grid.isBarrierAt(Coord(x, y))) {
                        if (grid.isFoodAreaAt(Coord(x, y))) {
                            grid.set(x, y, SAFEFOODAREA);
                            std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y));
                            foodAreaLocations.pop_back();
                            safeFoodAreaLocations.push_back( {x, y} );
                        } else {
                            grid.set(x, y, SAFEAREA);
                            safeAreaLocations.push_back( {x, y} );
                            }
                        }
                    }
                }
            }
            break;

        // Vertical bar in random location
        case 2:
            {
            int16_t minX = randomUint(20, p.sizeX - 20);
            int16_t maxX = minX + 1;
            int16_t minY = randomUint(20, p.sizeY / 2 - 20);
            int16_t maxY = minY + p.sizeY / 2;

            for (int16_t x = minX; x <= maxX; ++x) {
                for (int16_t y = minY; y <= maxY; ++y) {
                    if (!grid.isBarrierAt(Coord(x, y))) {
                        if (grid.isFoodAreaAt(Coord(x, y))) {
                            grid.set(x, y, SAFEFOODAREA);
                            std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y));
                            foodAreaLocations.pop_back();
                            safeFoodAreaLocations.push_back( {x, y} );
                        } else {
                            grid.set(x, y, SAFEAREA);
                            safeAreaLocations.push_back( {x, y} );
                        }
                    }
                    }
                }
            }
            break;

        // five blocks staggered
        case 3:
            {
                int16_t blockSizeX = 2;
                int16_t blockSizeY = p.sizeX / 3;

                int16_t x0 = p.sizeX / 4 - blockSizeX / 2;
                int16_t y0 = p.sizeY / 4 - blockSizeY / 2;
                int16_t x1 = x0 + blockSizeX;
                int16_t y1 = y0 + blockSizeY;

                drawBox(x0, y0, x1, y1);
                x0 += p.sizeX / 2;
                x1 = x0 + blockSizeX;
                drawBox(x0, y0, x1, y1);
                y0 += p.sizeY / 2;
                y1 = y0 + blockSizeY;
                drawBox(x0, y0, x1, y1);
                x0 -= p.sizeX / 2;
                x1 = x0 + blockSizeX;
                drawBox(x0, y0, x1, y1);
                x0 = p.sizeX / 2 - blockSizeX / 2;
                x1 = x0 + blockSizeX;
                y0 = p.sizeY / 2 - blockSizeY / 2;
                y1 = y0 + blockSizeY;
                drawBox(x0, y0, x1, y1);
                return;
            }
            break;

        // Horizontal bar in constant location
        case 4:
            {
                int16_t minX = p.sizeX / 4;
                int16_t maxX = minX + p.sizeX / 2;
                int16_t minY = p.sizeY / 2 + p.sizeY / 4;
                int16_t maxY = minY + 2;

                for (int16_t x = minX; x <= maxX; ++x) {
                    for (int16_t y = minY; y <= maxY; ++y) {
                        if (!grid.isBarrierAt(Coord(x, y))) {
                            if (grid.isFoodAreaAt(Coord(x, y))) {
                                grid.set(x, y, SAFEFOODAREA);
                                std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y));
                                foodAreaLocations.pop_back();
                                safeFoodAreaLocations.push_back( {x, y} );
                            } else {
                                grid.set(x, y, SAFEAREA);
                                safeAreaLocations.push_back( {x, y} );
                            }
                        }
                    }
                }
            }
            break;

        // Three floating islands -- different location each time
        case 5:
            {
                float radius = 3.0;
                unsigned margin = 2 * (int)radius;

                auto randomLoc = [&]() {
//                    return Coord( (int16_t)randomUint((int)radius + margin, p.sizeX - ((float)radius + margin)),
//                                  (int16_t)randomUint((int)radius + margin, p.sizeY - ((float)radius + margin)) );
                    return Coord( (int16_t)randomUint(margin, p.sizeX - margin),
                                (int16_t)randomUint(margin, p.sizeY - margin) );
                };

                Coord center0 = randomLoc();
                Coord center1;
                Coord center2;

                do {
                    center1 = randomLoc();
                } while ((center0 - center1).length() < margin);

                do {
                    center2 = randomLoc();
                } while ((center0 - center2).length() < margin || (center1 - center2).length() < margin);

                safeAreaCenters.push_back(center0);
                //safeAreaCenters.push_back(center1);
                //safeAreaCenters.push_back(center2);

                auto f = [&](Coord loc) {
                    if (!grid.isBarrierAt(loc)) {
                        if (grid.isFoodAreaAt(loc)) {
                            grid.set(loc, SAFEFOODAREA);
                            std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), loc);
                            foodAreaLocations.pop_back();
                            safeFoodAreaLocations.push_back(loc);
                        } else {
                            grid.set(loc, SAFEAREA);
                            safeAreaLocations.push_back(loc);
                        }
                    }
                };

                visitNeighborhood(center0, radius, f);
                //visitNeighborhood(center1, radius, f);
                //visitNeighborhood(center2, radius, f);
            }
            break;

        // Spots, specified number, radius, locations
        case 6:
            {
                unsigned numberOfLocations = 5;
                float radius = 5.0;

                auto f = [&](Coord loc) {
                    if (!grid.isBarrierAt(loc)) {
                        if (grid.isFoodAreaAt(loc)) {
                            grid.set(loc, SAFEFOODAREA);
                            std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), loc);
                            foodAreaLocations.pop_back();
                            safeFoodAreaLocations.push_back(loc);
                        } else {
                            grid.set(loc, SAFEAREA);
                            safeAreaLocations.push_back(loc);
                        }
                    }
                };

                unsigned verticalSliceSize = p.sizeY / (numberOfLocations + 1);

                for (unsigned n = 1; n <= numberOfLocations; ++n) {
                    Coord loc = { (int16_t)(p.sizeX / 2 + p.safeAreaOffset),
                                  (int16_t)(n * verticalSliceSize) };
                    visitNeighborhood(loc, radius, f);
                    safeAreaCenters.push_back(loc);
                }
            }
            break;

        // Random points, percentage of the grid
        case 7:
        {
            auto randomLoc = [&]() {
                return Coord( (int16_t)randomUint(0, p.sizeX - 1),
                              (int16_t)randomUint(0, p.sizeY - 1));
            };
            for (int i = 0; i < (int16_t)(p.sizeX * p.sizeY / 100); ++i) {
                Coord loc = randomLoc();
                while (grid.isBarrierAt(loc)) {
                    loc = randomLoc();
                }
                if (grid.isFoodAreaAt(loc)) {
                    grid.set(loc, SAFEFOODAREA);
                    std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), loc);
                    foodAreaLocations.pop_back();
                    safeFoodAreaLocations.push_back(loc);
                } else {
                    grid.set(loc, SAFEAREA);
                    safeAreaLocations.push_back(loc);
                }
            }
        }
        break;

        default:
            assert(false);
        }
    }
}
