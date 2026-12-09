// grid.cpp

#include <functional>
#include <cassert>
#include "simulator.h"

namespace BS {

// Allocates space for the 2D grid
void Grid::init(uint16_t sizeX, uint16_t sizeY)
{
    auto col = Column(sizeY);
    data = std::vector<Column>(sizeX, col);
}


// Finds a random unoccupied location (or in case of a mouse also alternatively a safe area) in the grid
Coord Grid::findValidLocation(bool isMouse) const {
    Coord loc;

    while (true) {
        loc.x = randomUint(0, p.sizeX - 1);
        loc.y = randomUint(0, p.sizeY - 1);
        if (grid.isEmptyAt(loc) || (isMouse == true && (grid.isSafeAreaAt(loc) || grid.isSafeFoodAreaAt(loc)))) {
            break;
        }
    }
    return loc;
}


// This is a utility function used when inspecting a local neighborhood around
// some location. This function feeds each valid (in-bounds) location in the specified
// neighborhood to the specified function. Locations include self (center of the neighborhood).
void visitNeighborhood(Coord loc, float radius, std::function<void(Coord)> f)
{
    for (int dx = -std::min<int>(radius, loc.x); dx <= std::min<int>(radius, (p.sizeX - loc.x) - 1); ++dx) {
        int16_t x = loc.x + dx;
        assert(x >= 0 && x < p.sizeX);
        int extentY = (int)sqrt(radius * radius - dx * dx);
        for (int dy = -std::min<int>(extentY, loc.y); dy <= std::min<int>(extentY, (p.sizeY - loc.y) - 1); ++dy) {
            int16_t y = loc.y + dy;
            assert(y >= 0 && y < p.sizeY);
            f( Coord { x, y } );
        }
    }
}


// This is a utility function which counts the number of elements which are the given element type.
uint16_t Grid::countLocations(const uint16_t type) const {
    uint16_t count = 0;

    for (uint16_t x = 0; x < this->sizeX(); ++x) {
        for (uint16_t y = 0; y < this->sizeY(); ++y) {
            if (grid.at(x, y) == type) {
                count++;
            }
        }
    }
    return count;
}


// This is a utility function which calculates the euclidean distance between two locations and returns it.
float Grid::getDistance(Coord loc1, Coord loc2) const {
    return static_cast<float>(std::sqrt(std::pow(loc2.x - loc1.x, 2) + std::pow(loc2.y - loc1.y, 2)));
}

} // end namespace BS
