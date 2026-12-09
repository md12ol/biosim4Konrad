import sys

import matplotlib.pyplot as plt
import os

# list which will contain arrays/lists of data points
boxplotDataList = []

# tickLabels contain the experimentFolderNames
tickLabels = []


# get data necessary for the plots and store it in arrays
def getData(outputDir, logName):
    os.chdir(outputDir)
    boxplotDataList.clear()
    experimentDataList = []
    experimentDirList = []

    # get all experiment dirs in the output dir, put them into a list and sort them
    for experimentDir in os.scandir():
        if experimentDir.is_dir():
            experimentDirList.append(experimentDir.name)
    experimentDirList.sort()


    # iterate over the experiment dirs and put all data needed to visualize the box plots into boxplotDataList
    for experimentDir in experimentDirList:
        tickLabels.append(experimentDir)
        os.chdir(experimentDir)

        # get the replicates in the experiment dir and gather the data
        for replicateDir in os.scandir():
            if replicateDir.is_dir():
                os.chdir(replicateDir.name)

                # find and open the logfile from the replicate and gather the data for the boxplots
                with open("logs/epoch-log.txt") as logFile:
                    print(os.getcwd())
                    # logSpecifierIndex shows at which position in the line the logValue is stored
                    logSpecifierIndex = 0

                    # add specific data point to array
                    generationData = logFile.readlines()

                    # split the first line into separate values
                    separateValuesName = generationData[0].split(" ")

                    # try to remove unnecessary line break symbol (\n)
                    separateValuesName[len(separateValuesName) - 1] = separateValuesName[len(separateValuesName) - 1].split("\n")[0]

                    # get the index of the logName
                    logSpecifierIndex = separateValuesName.index(logName)

                    # access the last line and get the value
                    separateValuesLast = generationData[len(generationData) - 1].split(" ")
                    value = separateValuesLast[logSpecifierIndex]
                    print(value)

                    # Append data value to the experimentDataList
                    experimentDataList.append(float(value))
                    logFile.close()


                os.chdir("..")
        # At the end of the loop add experimentData to boxplotData
        boxplotDataList.append(experimentDataList.copy())
        # and empty the experimentDataList
        experimentDataList.clear()

        os.chdir("..")
    os.chdir("..")


# visualize the box plots
def visualizePlot(outputDir, logName):
    print("Visualizing boxplots...")
    print(boxplotDataList)

    os.chdir(outputDir)
    completeData = []
    ticks=[]
    tickCount=1
    for singleExperimentData in boxplotDataList:
        ticks.append(tickCount)
        tickCount+=1
        completeData.append(singleExperimentData)


    plt.figure(figsize=(tickCount + 2, 6))
    plt.boxplot(completeData, sym='') # sym specifies a symbol for outliers
    plt.title(logName)
    plt.xticks(ticks=ticks, labels=tickLabels)
    plt.savefig(logName + ".png")
    #plt.show()
    plt.close()
    tickLabels.clear()
    os.chdir("..")


def main(argv):
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    os.chdir("..")

    # name of the dir where the simulation data is located
    outputDir = "out"

    for logName in argv:
        if argv.index(logName) == 1:
            outputDir = logName
        elif argv.index(logName) > 1:
            getData(outputDir, logName)
            visualizePlot(outputDir, logName)


if __name__ == "__main__":
    main(sys.argv)

