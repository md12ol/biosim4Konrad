// simulator.cpp - Main thread

// This file contains simulator(), the top-level entry point of the simulator.
// simulator() is called from main.cpp with a copy of argc and argv.
// If there is no command line argument, the simulator will read the default
// config file ("biosim4.ini" in the current directory) to get the simulation
// parameters for this run. If there are one or more command line args, then
// argv[1] must contain the name of the config file which will be read instead
// of biosim4.ini. Any args after that are ignored. The simulator code is
// in namespace BS (for "biosim").

#include <iostream>
#include <chrono>
#include <cassert>
#include <utility>
#include <algorithm>
#include <filesystem>
#include "simulator.h"     // the simulator data structures
#include "heatmapWriter.h"
#include "imageWriter.h"   // this is for generating the movies
#include "clearDirectories.h" // clear directories at the beginning of a simulation

namespace BS {

extern void initializeGeneration0();
extern void initializeGeneration0Once(unsigned run);
extern unsigned getSimulationRunInformation(unsigned run, unsigned murderCount);
extern unsigned spawnNewGeneration(unsigned generation, unsigned murderCount);
extern void displaySampleGenomes(unsigned count, unsigned generation, std::vector<uint16_t> miceIndexes = {}, std::vector<uint16_t> catsIndexes = {});
extern void executeActions(Indiv &indiv, std::array<float, Action::NUM_ACTIONS> &actionLevels);
extern void endOfSimStep(unsigned simStep, unsigned run, unsigned generation);
extern void endOfGeneration(unsigned run, unsigned generation);

RunMode runMode = RunMode::STOP;
Grid grid;        // The 2D world where the creatures live
FoodLayer foodLayer; // A 2D array of food tiles that overlay the world grid
Signals signals;  // A 2D array of pheromones that overlay the world grid
Peeps peeps;      // The container of all the individuals in the population
ImageWriter imageWriter; // This is for generating the movies

// The paramManager maintains a private copy of the parameter values, and a copy
// is available read-only through global variable p. Although this is not
// foolproof, you should be able to modify the config file during a simulation
// run and modify many of the parameters. See params.cpp and params.h for more info.
ParamManager paramManager;
const Params &p { paramManager.getParamRef() }; // read-only params


/**********************************************************************************************
Execute one simStep for one individual.

This executes in its own thread, invoked from the main simulator thread. First we execute
indiv.feedForward() which computes action values to be executed here. Some actions such as
signal emission(s) (pheromones), agent movement, or deaths will have been queued for
later execution at the end of the generation in single-threaded mode (the deferred queues
allow the main data structures (e.g., grid, signals) to be freely accessed read-only in all threads).

In order to be thread-safe, the main simulator-wide data structures and their
accessibility are:

    grid - read-only
    signals - (pheromones) read-write for the location where our agent lives
        using signals.queueIncrement(), read-only for other locations
    peeps - for other individuals, we can only read their index and genome.
        We have read-write access to our individual through the indiv argument.

The other important variables are:

    simStep - the current age of our agent, reset to 0 at the start of each generation.
         For many simulation scenarios, this matches our indiv.age member.
    randomUint - global random number generator, a private instance is given to each thread
**********************************************************************************************/
void simStepOneIndiv(Indiv &indiv, unsigned simStep)
{
    ++indiv.age; // for this implementation, tracks simStep
    auto actionLevels = indiv.feedForward(simStep);
    executeActions(indiv, actionLevels);
}


/********************************************************************************
Start of simulator

All the agents are randomly placed with random genomes at the start. The outer
loop is generation, the inner loop is simStep. There is a fixed number of
simSteps in each generation. Agents can die at any simStep and their corpses
remain until the end of the generation. At the end of the generation, the
dead corpses are removed, the survivors reproduce and then die. The newborns
are placed at random locations, signals (pheromones) are updated, simStep is
reset to 0, and a new generation proceeds.

The paramManager manages all the simulator parameters. It starts with defaults,
then keeps them updated as the config file (biosim4.ini) changes.

The main simulator-wide data structures are:
    grid - where the agents live (identified by their non-zero index). 0 means empty.
    signals - multiple layers overlay the grid, hold pheromones
    peeps - an indexed set of agents of type Indiv; indexes start at 1

The important simulator-wide variables are:
    generation - starts at 0, then increments every time the agents die and reproduce.
    simStep - reset to 0 at the start of each generation; fixed number per generation.
    randomUint - global random number generator

The threads are:
    main thread - simulator
    simStepOneIndiv() - child threads created by the main simulator thread
    imageWriter - saves image frames used to make a movie (possibly not threaded
        due to unresolved bugs when threaded)
********************************************************************************/
void simulator(int argc, char **argv) {
        printSensorsActions(); // show the agents' capabilities

        // Simulator parameters are available read-only through the global
        // variable p after paramManager is initialized.
        // Todo: remove the hardcoded parameter filename.
        paramManager.setDefaults();
        paramManager.registerConfigFile(argc > 1 ? argv[1] : "biosim4.ini");

        // "--postprocess" rebuilds heatmaps, net graphs and the survival graph
        // from the genome dumps and logs of a finished run. See postProcess.cpp.
        for (int arg = 1; arg < argc; ++arg) {
            if (std::string(argv[arg]) == "--postprocess") {
                postProcess();
                return;
            }
        }

    // Run the simulation numRuns times.
    for (int run = 0; run < p.numRuns; ++run) {

        paramManager.updateFromConfigFile(run);
        paramManager.checkParameters(); // check and report any problems

        randomUint.initialize(); // seed the RNG for main-thread use

        // Set the path, where simulation data saved and also
        // clear given directories so that they only contain files from the current simulation.
        if (run == 0) {
            paramManager.setOutputPath();
            clearDirectories();
        }

        // Allocate container space. Once allocated, these container elements
        // will be reused in each new generation.
        //p.numRuns == 1 ? initHeatmap() : initHeatmapMultipleRuns(); // the heatmap of the connections
        initHeatmap();
        grid.init(p.sizeX, p.sizeY); // the land on which the peeps live
        signals.init(p.signalLayers, p.sizeX, p.sizeY);  // where the pheromones waft
        foodLayer.init(p.sizeX, p.sizeY); // where the food is counted
        peeps.init(p.population); // the peeps themselves

        // If imageWriter is to be run in its own thread, start it here:
        //std::thread t(&ImageWriter::saveFrameThread, &imageWriter);

        // Unit tests:
        //unitTestConnectNeuralNetWiringFromGenome();
        //unitTestGridVisitNeighborhood();
        /*
        if (!unitTestGeneratingGenomesFromTextFile()) {
            std::cout << "Something went wrong with the genome reading/writing from/to textfiles." << std::endl;
        }
        unitTestGeneratingGenomesFromTextFile();
        */

        unsigned generation = 0;
        if (p.numRuns == 1) {
            initializeGeneration0(); // starting population
        } else {
            initializeGeneration0Once(run);
        }
        runMode = RunMode::RUN;
        unsigned murderCount;

        // Inside the parallel region, be sure that shared data is not modified. Do the
        // modifications in the master regions, which always run on thread 0 so that they
        // draw from the same random number generator in every run.
#pragma omp parallel num_threads(p.numThreads) default(shared)
        {
            randomUint.initialize(); // seed the RNG, each thread has a private instance

            while (runMode == RunMode::RUN && generation <= p.maxGenerations) { // generation loop
#pragma omp master
                {
                    murderCount = 0; // for reporting purposes
                    // Save the first frame before individuals take any simulation steps.
                    if (p.numRuns == 1) {
                        if (p.saveVideo &&
                    ((generation % p.videoStride) == 0
                     || generation <= p.videoSaveFirstFrames
                     || (generation >= p.parameterChangeGenerationNumber
                         && generation <= p.parameterChangeGenerationNumber + p.videoSaveFirstFrames))) {
                            if (!imageWriter.saveVideoFrameSync(-1, run, generation)) {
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
#pragma omp barrier

                for (unsigned simStep = 0; simStep < p.stepsPerGeneration; ++simStep) {

                    // multithreaded loop: index 0 is reserved, start at 1
#pragma omp for schedule(static)
                    for (unsigned indivIndex = 1; indivIndex <= p.population; ++indivIndex) {
                        if (peeps[indivIndex].alive) {
                            simStepOneIndiv(peeps[indivIndex], simStep);
                        }
                    }

                    // In single-thread mode: this executes deferred, queued deaths and movements,
                    // updates signal layers (pheromone), etc.
#pragma omp master
                    {
                        murderCount += peeps.deathQueueSize();
                        endOfSimStep(simStep, run, generation);
                    }
#pragma omp barrier
                }

#pragma omp master
                {
                    endOfGeneration(run, generation);
                    // Only spawn a new generation, if we have a single run
                    if (p.numRuns == 1) {
                        paramManager.updateFromConfigFile(generation + 1);
                        unsigned numberSurvivors = spawnNewGeneration(generation, murderCount);
                        if (numberSurvivors == 0 || numberSurvivors == -1) {
                            if (std::getenv("SLURM_JOB_ID") != nullptr || p.restartOnExtinctionLimit == 0) {
                                std::cout << "Simulator exit." << std::endl;
                                runMode = RunMode::ABORT; // set the runMode to abort the simulation
                            }
                            else {
                                generation = 0;  // start over
                                p.restartOnExtinctionLimit = p.restartOnExtinctionLimit - 1; // reduce restart limit
                                //paramManager.updateFromConfigFile(0); // reset population, miceRatio...
                                if (p.deterministic != true) {
                                    randomUint.initialize(); // reinitialize the RNG to avoid extinction on restart
                                } else {
                                    p.RNGSeed = randomUint(0, 4294967295);
                                }
                            }
                        } else {
                            ++generation;
                        }
                    } else {
                        getSimulationRunInformation(run, murderCount);
                        runMode = RunMode::PAUSE;
                    }
                }
#pragma omp barrier
            }
        }


        std::cout << "Simulator exit." << std::endl;

        // If imageWriter is in its own thread, stop it and wait for it here:
        //imageWriter.abort();
        //t.join();
    }
}

} // end namespace BS
