#include "clearDirectories.h"

#include <filesystem>
#include <filesystem>
#include <filesystem>
#include <filesystem>
#include <filesystem>

#include "simulator.h"
#include <iostream>
#include <filesystem>

namespace BS {
    void clearDirectories() {
        std::filesystem::path genomeDir = p.outputPath + p.genomeDir;
        std::filesystem::path graphDir = p.outputPath + p.graphDir;
        std::filesystem::path heatmapDir = p.outputPath + p.heatmapDir;
        std::filesystem::path imageDir = p.outputPath + p.imageDir;
        std::filesystem::path netDir = p.outputPath + p.netDir;
        std::filesystem::path logDir = p.outputPath + p.logDir;

        if (p.numRuns == 1) {
            for (const auto& entry : std::filesystem::directory_iterator(genomeDir)) {
                std::filesystem::remove_all(entry.path());
            }
        }

        for (const auto& entry : std::filesystem::directory_iterator(graphDir)) {
            std::filesystem::remove_all(entry.path());
        }

        for (const auto& entry : std::filesystem::directory_iterator(heatmapDir)) {
            std::filesystem::remove_all(entry.path());
        }

        for (const auto& entry : std::filesystem::directory_iterator(imageDir)) {
            std::filesystem::remove_all(entry.path());
        }

        for (const auto& entry : std::filesystem::directory_iterator(netDir)) {
            std::filesystem::remove_all(entry.path());
        }

        for (const auto& entry : std::filesystem::directory_iterator(logDir)) {
            const std::string& fileName = entry.path().filename().string();
            if (fileName == "extinctions.txt" || fileName.find("epoch-log-") != std::string::npos) {
                std::cout << "[" << fileName << "]\n";
                std::filesystem::remove_all(entry.path());
            }
        }
    }
}

