// foodLayer.cpp

#include <functional>
#include <cassert>
#include <iostream>
#include "foodLayer.h"
#include "simulator.h"
#include "grid.h"

namespace BS {

    // Allocates space for the 2D grid
    void FoodLayer::init(uint16_t sizeX, uint16_t sizeY)
    {
        auto col = Column(sizeY);
        data = std::vector<Column>(sizeX, col);
    }

    // Fills the food layer depending on the locations
    void FoodLayer::fill(unsigned generation) {

        auto &foodAreaLocations = grid.getFoodAreaLocations();
        auto &safeFoodAreaLocations = grid.getSafeFoodAreaLocations();
        auto &safeAreaLocations = grid.getSafeAreaLocations();

        for (int16_t x = 0; x < p.sizeX; ++x) {
            for (int16_t y = 0; y < p.sizeY; ++y) {
                if (grid.at(x,y) == FOODAREA || grid.at(x,y) == SAFEFOODAREA) {
                    if (generation == 0) {
                        foodLayer.set(x, y, p.foodPerTile);
                    } else {
                        foodLayer.set(x, y, foodLayer.at(x, y) + p.foodRegrowth * (p.foodPerTile - foodLayer.at(x, y)));
                    }

                    if (foodLayer.at(x, y) <= 1.0 && p.foodPerTile > 0.0) {

                        assert(generation != 0);
                        // in case the food cell is a food area: remove coordinates from foodAreaLocations
                        // in case the food cell is a safe food area: remove coordinates from safeFoodAreaLocations
                        // and add them to the safeAreaLocations
                        if (std::find(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y)) != foodAreaLocations.end()) {
                            std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y));
                            foodAreaLocations.pop_back();
                        } else {
                            std::remove(safeFoodAreaLocations.begin(), safeFoodAreaLocations.end(), Coord(x, y));
                            safeFoodAreaLocations.pop_back();
                            safeAreaLocations.push_back(Coord(x, y));
                        }
                    }
                }
            }
        }
    }

    // Decrements the food layer at a specific location by 1
    void FoodLayer::decrement(uint16_t x, uint16_t y) {
        foodLayer.set(x, y, foodLayer.at(x, y) - 1);

        if (foodLayer.at(x, y) <= 1.0) {

            auto &foodAreaLocations = grid.getFoodAreaLocations();
            auto &safeFoodAreaLocations = grid.getSafeFoodAreaLocations();
            auto &safeAreaLocations = grid.getSafeAreaLocations();

            // in case the food cell is a food area: remove coordinates from foodAreaLocations
            // in case the food cell is a safe food area: remove coordinates from safeFoodAreaLocations
            // and add them to the safeAreaLocations
            if (std::find(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y)) != foodAreaLocations.end()) {
                std::remove(foodAreaLocations.begin(), foodAreaLocations.end(), Coord(x, y));
                foodAreaLocations.pop_back();
            } else {
                std::remove(safeFoodAreaLocations.begin(), safeFoodAreaLocations.end(), Coord(x, y));
                safeFoodAreaLocations.pop_back();
                safeAreaLocations.push_back(Coord(x, y));
            }
        }
    }

    unsigned FoodLayer::getRemainingFoodTiles() {
        unsigned remainingFoodTiles = 0;
        for (int16_t x = 0; x < p.sizeX; ++x) {
            for (int16_t y = 0; y < p.sizeY; ++y) {
                // no need to add food which is 0, also helps avoiding mistakes
                if (foodLayer.at(x, y) > 0) {
                    remainingFoodTiles += foodLayer.at(x,y);
                }
            }
        }
        return remainingFoodTiles;
    }

}
