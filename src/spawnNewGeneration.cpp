// spawnNewGeneration.cpp

#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cassert>
#include <random>

#include "heatmapWriter.h"
#include "simulator.h"

namespace BS {

extern std::pair<bool, float> passedSurvivalCriterion(const Indiv &indiv, unsigned challenge);
extern void displaySampleGenomes(unsigned count, unsigned generation, std::vector<uint16_t> miceIndexes = {}, std::vector<uint16_t> catsIndexes = {});


// Requires that the grid, signals, and peeps containers have been allocated.
// This will erase the grid and signal layers, then create a new population in
// the peeps container at random locations with random genomes.
void initializeGeneration0()
{
    extern Genome generateGenomeFromVector(const std::vector<std::string> &lines, uint16_t index);

    // The grid has already been allocated, just clear and reuse it
    grid.zeroFill();
    grid.createBarrier(p.barrierType);
    grid.createFoodArea(p.foodAreaType);
    grid.createSafeArea(p.safeAreaType);

    // The signal layers have already been allocated, so just reuse them
    signals.zeroFill();

    // Refill the already allocated food cells
    foodLayer.fill(0);
    // Reinitialize the behaviour log
    behaviourLog.initialize();

    // Spawn the population. The peeps container has already been allocated,
    // just clear and reuse it
    if (p.genomeMiceTextFile != "none" && p.genomeCatsTextFile == "none") {
        std::ifstream finputMice(p.genomeMiceTextFile);

        // Read in the genomes from the textfile into a vector.
        // We can use this vector for each indiv, since it will contain the same genomes as in the textfile.
        std::vector<std::string> genomesMice;
        std::string genome;
        if (finputMice.is_open()) {
            // Read in the genomes from the textfile
            while (std::getline(finputMice, genome)) {
                genomesMice.push_back(genome);
            }
        } else {
            assert(false);
        }
        finputMice.close();

        // Individuals are initialized in the loop.
        for (uint16_t index = 1; index <= p.population; ++index) {
            if (index <= p.population * p.miceRatio) {
                peeps[index].initialize(index, grid.findValidLocation(p.spawnMiceInSafeAreas), generateGenomeFromVector(genomesMice, index - 1), "mouse");
            } else {
                peeps[index].initialize(index, grid.findValidLocation(false), makeRandomGenome(), "cat");
            }
        }
    } else if (p.genomeMiceTextFile == "none" && p.genomeCatsTextFile != "none") {
        std::ifstream finputCats(p.genomeCatsTextFile);

        // Read in the genomes from the textfile into a vector.
        // We can use this vector for each indiv, since it will contain the same genomes as in the textfile.
        std::vector<std::string> genomesCat;
        std::string genome;
        if (finputCats.is_open()) {
            while (std::getline(finputCats, genome)) {
                genomesCat.push_back(genome);
            }
        } else {
            assert(false);
        }
        finputCats.close();
        for (uint16_t index = 1; index <= p.population; ++index) {
            if (index <= p.population * p.miceRatio) {
                peeps[index].initialize(index, grid.findValidLocation(p.spawnMiceInSafeAreas), makeRandomGenome(), "mouse");
            } else {
                peeps[index].initialize(index, grid.findValidLocation(false), generateGenomeFromVector(genomesCat, index - static_cast<uint16_t>(p.population * p.miceRatio) - 1), "cat");
            }
        }
    } else if (p.genomeMiceTextFile == "none" && p.genomeCatsTextFile == "none") {
        for (uint16_t index = 1; index <= p.population; ++index) {
            if (index <= p.population * p.miceRatio) {
                peeps[index].initialize(index, grid.findValidLocation(p.spawnMiceInSafeAreas), makeRandomGenome(), "mouse");
            } else {
                peeps[index].initialize(index, grid.findValidLocation(false), makeRandomGenome(), "cat");
            }
        }
    } else {
        std::ifstream finputMice(p.genomeMiceTextFile);
        std::ifstream finputCats(p.genomeCatsTextFile);
        std::vector<std::string> genomesMice;
        std::string genomeMice;
        std::vector<std::string> genomesCats;
        std::string genomeCat;
        if (finputMice.is_open()) {
            while (std::getline(finputMice, genomeMice)) {
                genomesMice.push_back(genomeMice);
            }
        } else {
            assert(false);
        }
        finputMice.close();
        if (finputCats.is_open()) {
            while (std::getline(finputCats, genomeCat)) {
                genomesCats.push_back(genomeCat);
            }
        } else {
            assert(false);
        }
        finputCats.close();
        for (uint16_t index = 1; index <= p.population; ++index) {
            if (index <= p.population * p.miceRatio) {
                peeps[index].initialize(index, grid.findValidLocation(p.spawnMiceInSafeAreas), generateGenomeFromVector(genomesMice, index - 1), "mouse");
            } else {
                peeps[index].initialize(index, grid.findValidLocation(false), generateGenomeFromVector(genomesCats, index - static_cast<uint16_t>(p.population * p.miceRatio) - 1), "cat");
            }
        }
    }
}


// Requires a container with one or more parent genomes to choose from.
// Called from spawnNewGeneration(). This requires that the grid, signals, and
// peeps containers have been allocated. This will erase the grid and signal
// layers, then create a new population in the peeps container with random
// locations and genomes derived from the container of parent genomes.
void initializeNewGeneration(const std::vector<std::pair<Genome, float>> &parentGenomesMice, const std::vector<std::pair<Genome, float>> &parentGenomesCats, unsigned generation)
{
    extern Genome generateChildGenome(const std::vector<std::pair<Genome, float>> &parentGenomes);

    // The grid, signals, and peeps containers have already been allocated, just
    // clear them if needed and reuse the elements
    grid.zeroFill();
    grid.createBarrier(p.barrierType);
    grid.createFoodArea(p.foodAreaType);
    grid.createSafeArea(p.safeAreaType);
    signals.zeroFill();
    foodLayer.fill(generation);
    behaviourLog.initialize();

    // Limit the population if necessary and make sure at least one cat and mouse are spawn
    if (p.population >= grid.countLocations(EMPTY)) {
        p.population = std::max(grid.countLocations(EMPTY) - 10, 2); // edge case: population falls below 2

        // Adjust miceRatio if necessary to ensure that at least one cat spawns
        while (p.population - p.population * p.miceRatio < 1) {
            p.miceRatio = p.miceRatio - 0.01;
        }

        // Adjust miceRatio if necessary to ensure that at least one mouse spawns
        while (p.population * p.miceRatio < 1) {
            p.miceRatio = p.miceRatio + 0.01;
        }

        // Edge case: if population is 2, set miceRatio to 0.5
        if (p.population == 2) {
            p.miceRatio = 0.5;
        }
    }

    // Spawn the population. This overwrites all the elements of peeps[]

    std::cout << "Mice and cats survived" << std::endl;
    for (uint16_t index = 1; index <= p.population; ++index) {
        if (index <= p.population * p.miceRatio) {
            peeps[index].initialize(index, grid.findValidLocation(p.spawnMiceInSafeAreas), generateChildGenome(parentGenomesMice), "mouse");
        } else {
            peeps[index].initialize(index, grid.findValidLocation(false), generateChildGenome(parentGenomesCats), "cat");
        }
    }

    // Heatmaps are no longer drawn here. They are rebuilt from the genome dumps
    // after the run by "./biosim4 <config.ini> --postprocess" (see postProcess.cpp).
}


// At this point, the deferred death queue and move queue have been processed
// and we are left with zero or more individuals who will repopulate the
// world grid.
// In order to redistribute the new population randomly, we will save all the
// surviving genomes in a container, then clear the grid of indexes and generate
// new individuals. This is inefficient when there are lots of survivors because
// we could have reused (with mutations) the survivors' genomes and neural
// nets instead of rebuilding them.
// Returns number of survivor-reproducers.
// Must be called in single-thread mode between generations.
unsigned spawnNewGeneration(unsigned generation, unsigned murderCount, unsigned restartOnExtinctionCounter)
{
    unsigned sacrificedCount = 0; // for the altruism challenge
    unsigned numberOfMiceEaten = 0;
    unsigned numberOfFoodEaten = 0;
    unsigned successfullCats = 0;
    unsigned unsuccessfullMice = 0;
    unsigned unsuccessfullCats = 0;

    double meanScoreMice = 0.0;
    double meanScoreCats = 0.0;

    std::vector<uint16_t> highestScoredMice;
    std::vector<uint16_t> highestScoredCats;


    extern void appendEpochLog(unsigned generation, unsigned survivedMice, unsigned survivedCats, unsigned eatenFoodByMice, unsigned murderCount, unsigned nextGenerationPopulationNumberMice, unsigned nextGenerationPopulationNumberCats, unsigned remainingFood);
    extern void appendEpochLogExtinction(unsigned generation, const std::string& species, unsigned restartOnExtinctionCounter);
    extern void appendBehaviourLog(unsigned generation, unsigned murderCount);
    extern void createPopulationRange();
    extern void createPopulationFinalRange(unsigned numberSurvivors, unsigned generation);
    extern std::pair<bool, float> passedSurvivalCriterion(const Indiv &indiv, unsigned challenge);
    extern void displaySignalUse();
    extern void saveBestGenomes(std::string species);

    // This container will hold the indexes and survival scores (0.0..1.0)
    // of all the survivors who will provide genomes for repopulation.
    std::vector<std::pair<uint16_t, float>> parentsMice; // <indiv index, score>
    std::vector<std::pair<uint16_t, float>> parentsCats; // <indiv index, score>

    // This container will hold the genomes of the survivors
    std::vector<std::pair<Genome, float>> parentGenomesMice; // <indiv genome, score>
    std::vector<std::pair<Genome, float>> parentGenomesCats; // <indiv genome, score>

    std::cout << "Starting population for generation: " << generation << " Population: " << p.population << std::endl;

    if (p.challengeMice != CHALLENGE_ALTRUISM && p.challengeCats != CHALLENGE_ALTRUISM) {
        // First, make a list of all the individuals who will become parents; save
        // their scores for later sorting. Indexes start at 1.
        for (uint16_t index = 1; index <= p.population; ++index) {
            // std::pair<bool, float> passed = passedSurvivalCriterion(peeps[index], p.challenge);
            // Save the parent genome if it results in valid neural connections
            // ToDo: if the parents no longer need their genome record, we could
            // possibly do a move here instead of copy, although it's doubtful that
            // the optimization would be noticeable.
            if (peeps[index].species == "mouse") {
                std::pair<bool, float> passed = passedSurvivalCriterion(peeps[index], p.challengeMice);
                if (!passed.first) {
                    unsuccessfullMice++;
                }
                if (passed.first && !peeps[index].nnet.connections.empty()) {
                    numberOfFoodEaten = numberOfFoodEaten + peeps[index].foodEaten;
                    parentsMice.push_back( { index, passed.second } ); // passed.second = score
                }
                meanScoreMice = meanScoreMice + passed.second;
            } else if (peeps[index].species == "cat") {
                std::pair<bool, float> passed = passedSurvivalCriterion(peeps[index], p.challengeCats);
                if (!passed.first) {
                    unsuccessfullCats++;
                }
                if (passed.first && !peeps[index].nnet.connections.empty()) {
                    numberOfMiceEaten = numberOfMiceEaten + peeps[index].foodEaten;
                    successfullCats = successfullCats + 1;
                    parentsCats.push_back( { index, passed.second } ); // passed.second = score
                }
                meanScoreCats = meanScoreCats + passed.second;
            }
        }
        meanScoreMice = meanScoreMice / static_cast<uint16_t>(p.population * p.miceRatio);
        meanScoreCats = meanScoreCats / static_cast<uint16_t>(p.population - p.population * p.miceRatio);
    }
    /*else {
        // For the altruism challenge, test if the agent is inside either the sacrificial
        // or the spawning area. We'll count the number in the sacrificial area and
        // save the genomes of the ones in the spawning area, saving their scores
        // for later sorting. Indexes start at 1.

        bool considerKinship = true;
        std::vector<uint16_t> sacrificesIndexes; // those who gave their lives for the greater good

        for (uint16_t index = 1; index <= p.population; ++index) {
            // This the test for the spawning area:
            std::pair<bool, float> passed = passedSurvivalCriterion(peeps[index], CHALLENGE_ALTRUISM);
            if (passed.first && !peeps[index].nnet.connections.empty()) {
                parents.push_back( { index, passed.second } );
            } else {
                // This is the test for the sacrificial area:
                passed = passedSurvivalCriterion(peeps[index], CHALLENGE_ALTRUISM_SACRIFICE);
                if (passed.first && !peeps[index].nnet.connections.empty()) {
                    if (considerKinship) {
                        sacrificesIndexes.push_back(index);
                    } else {
                        ++sacrificedCount;
                    }
                }
            }
        }

        unsigned generationToApplyKinship = 10;
        constexpr unsigned altruismFactor = 10; // the saved:sacrificed ratio

        if (considerKinship) {
            if (generation > generationToApplyKinship) {
                // Todo: optimize!!!
                float threshold = 0.7;

                std::vector<std::pair<uint16_t, float>> survivingKin;
                for (unsigned passes = 0; passes < altruismFactor; ++passes) {
                    for (uint16_t sacrificedIndex : sacrificesIndexes) {
                        // randomize the next loop so we don't keep using the first one repeatedly
                        unsigned startIndex = randomUint(0, parents.size() - 1);
                        for (unsigned count = 0; count < parents.size(); ++count) {
                            const std::pair<uint16_t, float> &possibleParent = parents[(startIndex + count) % parents.size()];
                            const Genome &g1 = peeps[sacrificedIndex].genome;
                            const Genome &g2 = peeps[possibleParent.first].genome;
                            float similarity = genomeSimilarity(g1, g2);
                            if (similarity >= threshold) {
                                survivingKin.push_back(possibleParent);
                                // mark this one so we don't use it again?
                                break;
                            }
                        }
                    }
                }
                std::cout << parents.size() << " passed, "
                                            << sacrificesIndexes.size() << " sacrificed, "
                                            << survivingKin.size() << " saved" << std::endl; // !!!
                parents = std::move(survivingKin);
            }
        } else {
            // Limit the parent list
            unsigned numberSaved = sacrificedCount * altruismFactor;
            std::cout << parents.size() << " passed, " << sacrificedCount << " sacrificed, " << numberSaved << " saved" << std::endl; // !!!
            if (!parents.empty() && numberSaved < parents.size()) {
                parents.erase(parents.begin() + numberSaved, parents.end());
            }
        }
    }*/

    // Sort the indexes of the parents by their fitness scores
    std::sort(parentsMice.begin(), parentsMice.end(),
        [](const std::pair<uint16_t, float> &parent1, const std::pair<uint16_t, float> &parent2) {
            return parent1.second > parent2.second;
        });
    std::sort(parentsCats.begin(), parentsCats.end(),
        [](const std::pair<uint16_t, float> &parent1, const std::pair<uint16_t, float> &parent2) {
            return parent1.second > parent2.second;
        });

    // Assemble the indexes of the best mice and cats into two vectors.
    if (p.displayBestGenomes == true) {
        uint16_t index = 0;
        for (index = 0; index < std::min(static_cast<int>(parentsMice.size()), static_cast<int>(p.displaySampleGenomes)); ++index) {
            highestScoredMice.push_back(parentsMice.at(index).first);
        }
        for (index = 0; index < std::min(static_cast<int>(parentsCats.size()), static_cast<int>(p.displaySampleGenomes)); ++index) {
            highestScoredCats.push_back(parentsCats.at(index).first);
        }
    }

    // Assemble a list of all the parent genomes. These will be ordered by their
    // scores if the parents[] container was sorted by score
    parentGenomesMice.reserve(parentsMice.size());
    for (const std::pair<uint16_t, float> &parent : parentsMice) {
        parentGenomesMice.push_back({peeps[parent.first].genome, peeps[parent.first].foodEaten});
    }
    parentGenomesCats.reserve(parentsCats.size());
    for (const std::pair<uint16_t, float> &parent : parentsCats) {
        parentGenomesCats.push_back({peeps[parent.first].genome, peeps[parent.first].foodEaten});
    }



    std::cout << "Gen " << generation << ", " << parentGenomesMice.size() << " survived mice" << std::endl;
    std::cout << "Gen " << generation << ", " << unsuccessfullMice << " mice which did not survive" << std::endl;
    std::cout << "Gen " << generation << ", " << parentGenomesCats.size() << " survived cats" << std::endl;
    std::cout << "Gen " << generation << ", " << unsuccessfullCats << " cats which did not survive" << std::endl;
    std::cout << "Gen " << generation << ", " << numberOfFoodEaten << " total food eaten by mice" << std::endl;
    std::cout << "Gen " << generation << ", " << numberOfMiceEaten << " number of mice eaten" << std::endl;
    std::cout << "Gen " << generation << ", " << successfullCats << " number of cats that ate mice" << std::endl;
    std::cout << "Gen " << generation << ", " << (!parentsCats.empty() ? parentsCats.at(parentsCats.size() / 2).second : 0) << " median of eaten mice" << std::endl;

    unsigned numberOfMice = std::lround(static_cast<double>(numberOfFoodEaten) * p.miceOffspringPerFood);
    unsigned numberOfCats = std::lround(static_cast<double>(murderCount) * p.catOffspringPerKill);

    // the number of mice and cats only changes in the next generation, if dynamicPopulation is true
    if (p.dynamicPopulation) {
        appendEpochLog(generation, parentGenomesMice.size(), parentGenomesCats.size(), numberOfFoodEaten, murderCount, numberOfMice, numberOfCats, foodLayer.getRemainingFoodTiles());
    } else {
        appendEpochLog(generation, parentGenomesMice.size(), parentGenomesCats.size(), numberOfFoodEaten, murderCount, static_cast<unsigned>(p.population * p.miceRatio), p.population - static_cast<unsigned>(p.population * p.miceRatio), foodLayer.getRemainingFoodTiles());
    }

    appendBehaviourLog(generation, murderCount);
    if ((parentGenomesMice.size() + parentGenomesCats.size()) > 0 && (generation % p.genomeAnalysisStride == 0)) { // was counting cats twice and mice never
        displaySampleGenomes(p.displaySampleGenomes, generation, highestScoredMice, highestScoredCats);
        if (meanScoreMice >= p.meanScoreMice) {
            saveBestGenomes("mouse");
            p.meanScoreMice = meanScoreMice;
        }
        if (meanScoreCats >= p.meanScoreCats) {
            saveBestGenomes("cat");
            p.meanScoreCats = meanScoreCats;
        }
    }
    // Create textfile to contain maximum population number
    if (generation == 0) {
        createPopulationRange();
    }
    createPopulationFinalRange(parentGenomesMice.size() + parentGenomesCats.size(), generation);
    //displaySignalUse(); // for debugging only

    // Now we have a container of zero or more parents' genomes

    // if one of the two species is extinct (is not able to reproduce at least on offspring)
    if (!parentGenomesMice.empty() && !parentGenomesCats.empty() && (p.dynamicPopulation == false || (numberOfMice > 0 && numberOfCats > 0))) {

        // Spawn a new generation
        if (p.dynamicPopulation == true) {
            p.population = numberOfMice + numberOfCats;
            p.miceRatio = static_cast<double>(numberOfMice) / p.population;
        }

        peeps.init(p.population);
        initializeNewGeneration(parentGenomesMice, parentGenomesCats, generation + 1);
    } else {
        // Special case: there are no surviving parents or only surviving parents from one species:

        //std::cout << "No survivors in the generation" << std::endl;
        if (numberOfMice == 0 && numberOfCats == 0) {
            std::cout << "Extinct: mice and cats at generation " << generation << " in attempt " << restartOnExtinctionCounter << std::endl;
            appendEpochLogExtinction(generation, "mice and cats", restartOnExtinctionCounter);
        } else if (numberOfMice == 0) {
            std::cout << "Extinct: mice at generation " << generation << " in attempt " << restartOnExtinctionCounter << std::endl;
            appendEpochLogExtinction(generation, "mice", restartOnExtinctionCounter);
        } else {
            std::cout << "Extinct: cats at generation " << generation << " in attempt " << restartOnExtinctionCounter << std::endl;
            appendEpochLogExtinction(generation, "cats", restartOnExtinctionCounter);
        }

        // start the simulation over from scratch with randomly-generated genomes, if restartOnExtinctionLimit is larger than zero
        if (restartOnExtinctionCounter < p.restartOnExtinctionLimit) {
            if (std::getenv("SLURM_JOB_ID") != nullptr) {
                if (p.deterministic) {
                    std::random_device rd;
                    std::mt19937 gen(rd());

                    std::uniform_int_distribution<uint32_t> distrib(0, 4294967295);
                    unsigned seed = distrib(gen);

                    while (p.RNGSeed == seed) {
                        seed = distrib(gen);
                    }

                    const std::string command = "sbatch run_one.sh " + p.outputPath + "biosim4replicate.ini " + std::to_string(seed);
                    std::system(command.c_str());
                } else {
                    const std::string command = "sbatch run_one.sh " + p.outputPath + "biosim4replicate.ini";
                    std::system(command.c_str());
                }
            } else {
                paramManager.updateFromConfigFile(0);

                // Pick a new seed after
                if (p.deterministic == true) {
                    unsigned seed = randomUint();
                    while (seed == p.RNGSeed) {
                        seed = randomUint();
                    }
                    p.RNGSeed = seed;
                }

                randomUint.initialize(); // reinitialize the RNG to avoid extinction on restart
                peeps.init(p.population);
                initializeGeneration0();
            }
        }
        // One of the two species is extinct (or not able to reproduce at least one offspring).
        return -1;
    }
    return parentGenomesMice.size() + parentGenomesCats.size();
}

} // end namespace BS
