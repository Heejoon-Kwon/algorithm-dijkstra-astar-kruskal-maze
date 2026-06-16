#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <vector>

using namespace std;

struct DisjointSetNode {
    int parent;
    int rank;
};

struct DisjointSet {
    vector<DisjointSetNode> nodes;

    explicit DisjointSet(int size) : nodes(size) {
        for (int i = 0; i < size; ++i) {
            makeSet(i);
        }
    }

    void makeSet(int value) {
        nodes[value].parent = value;
        nodes[value].rank = 0;
    }

    int findSet(int value) {
        if (nodes[value].parent != value) {
            nodes[value].parent = findSet(nodes[value].parent);
        }
        return nodes[value].parent;
    }

    bool unionSet(int a, int b) {
        int rootA = findSet(a);
        int rootB = findSet(b);

        if (rootA == rootB) {
            return false;
        }

        if (nodes[rootA].rank < nodes[rootB].rank) {
            swap(rootA, rootB);
        }
        nodes[rootB].parent = rootA;
        if (nodes[rootA].rank == nodes[rootB].rank) {
            ++nodes[rootA].rank;
        }
        return true;
    }
};

struct Wall {
    int cellA;
    int cellB;
    int row;
    int col;
    char direction;
};

struct Maze {
    int rows;
    int cols;
    int removedWalls;
    vector<vector<int> > rightWall;
    vector<vector<int> > bottomWall;
    vector<vector<int> > adjacencyList;
};

int cellIndex(int row, int col, int cols) {
    return row * cols + col;
}

Maze createFullMaze(int rows, int cols) {
    Maze maze;
    maze.rows = rows;
    maze.cols = cols;
    maze.removedWalls = 0;
    maze.rightWall.assign(rows, vector<int>(cols, 1));
    maze.bottomWall.assign(rows, vector<int>(cols, 1));
    maze.adjacencyList.assign(rows * cols, vector<int>());
    return maze;
}

vector<Wall> makeInteriorWalls(int rows, int cols) {
    vector<Wall> walls;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (col + 1 < cols) {
                Wall wall;
                wall.cellA = cellIndex(row, col, cols);
                wall.cellB = cellIndex(row, col + 1, cols);
                wall.row = row;
                wall.col = col;
                wall.direction = 'R';
                walls.push_back(wall);
            }
            if (row + 1 < rows) {
                Wall wall;
                wall.cellA = cellIndex(row, col, cols);
                wall.cellB = cellIndex(row + 1, col, cols);
                wall.row = row;
                wall.col = col;
                wall.direction = 'D';
                walls.push_back(wall);
            }
        }
    }

    return walls;
}

void removeWall(Maze& maze, const Wall& wall) {
    if (wall.direction == 'R') {
        maze.rightWall[wall.row][wall.col] = 0;
    } else {
        maze.bottomWall[wall.row][wall.col] = 0;
    }

    maze.adjacencyList[wall.cellA].push_back(wall.cellB);
    maze.adjacencyList[wall.cellB].push_back(wall.cellA);
}

Maze generateMaze(int rows, int cols, mt19937& rng) {
    Maze maze = createFullMaze(rows, cols);
    vector<Wall> walls = makeInteriorWalls(rows, cols);
    shuffle(walls.begin(), walls.end(), rng);

    DisjointSet sets(rows * cols);
    const int start = cellIndex(0, 0, cols);
    const int destination = cellIndex(rows - 1, cols - 1, cols);

    for (size_t i = 0; i < walls.size(); ++i) {
        const Wall& wall = walls[i];
        if (sets.unionSet(wall.cellA, wall.cellB)) {
            removeWall(maze, wall);
            ++maze.removedWalls;

            if (sets.findSet(start) == sets.findSet(destination)) {
                break;
            }
        }
    }

    return maze;
}

vector<int> mazeNeighbors(const Maze& maze, int cell) {
    return maze.adjacencyList[cell];
}

vector<int> solveMaze(const Maze& maze) {
    const int cellCount = maze.rows * maze.cols;
    const int start = cellIndex(0, 0, maze.cols);
    const int destination = cellIndex(maze.rows - 1, maze.cols - 1, maze.cols);

    vector<int> previous(cellCount, -1);
    vector<int> visited(cellCount, 0);
    queue<int> frontier;

    visited[start] = 1;
    frontier.push(start);

    while (!frontier.empty()) {
        const int current = frontier.front();
        frontier.pop();

        if (current == destination) {
            break;
        }

        const vector<int> neighbors = mazeNeighbors(maze, current);
        for (size_t i = 0; i < neighbors.size(); ++i) {
            const int next = neighbors[i];
            if (!visited[next]) {
                visited[next] = 1;
                previous[next] = current;
                frontier.push(next);
            }
        }
    }

    vector<int> path;
    if (!visited[destination]) {
        return path;
    }

    for (int at = destination; at != -1; at = previous[at]) {
        path.push_back(at);
        if (at == start) {
            break;
        }
    }
    reverse(path.begin(), path.end());
    return path;
}

double average(const vector<int>& values) {
    double sum = 0.0;
    for (size_t i = 0; i < values.size(); ++i) {
        sum += values[i];
    }
    return sum / static_cast<double>(values.size());
}

double populationStandardDeviation(const vector<int>& values, double mean) {
    double squaredSum = 0.0;
    for (size_t i = 0; i < values.size(); ++i) {
        const double diff = values[i] - mean;
        squaredSum += diff * diff;
    }
    return sqrt(squaredSum / static_cast<double>(values.size()));
}

void exportMaze(const string& fileName, const Maze& maze, const vector<int>& path) {
    ofstream out(fileName.c_str());
    out << "# Maze export\n";
    out << "ROWS " << maze.rows << "\n";
    out << "COLS " << maze.cols << "\n";
    out << "REMOVED_WALLS " << maze.removedWalls << "\n";
    out << "START 0 0\n";
    out << "DESTINATION " << maze.rows - 1 << " " << maze.cols - 1 << "\n";

    out << "RIGHT_WALLS\n";
    for (int row = 0; row < maze.rows; ++row) {
        for (int col = 0; col < maze.cols; ++col) {
            if (col > 0) {
                out << " ";
            }
            out << maze.rightWall[row][col];
        }
        out << "\n";
    }

    out << "BOTTOM_WALLS\n";
    for (int row = 0; row < maze.rows; ++row) {
        for (int col = 0; col < maze.cols; ++col) {
            if (col > 0) {
                out << " ";
            }
            out << maze.bottomWall[row][col];
        }
        out << "\n";
    }

    out << "PATH " << path.size() << "\n";
    for (size_t i = 0; i < path.size(); ++i) {
        out << path[i] / maze.cols << " " << path[i] % maze.cols << "\n";
    }
}

int main() {
    const int rows = 20;
    const int cols = 20;
    const int trials = 100;
    const unsigned int seed = 20260602u;

    mt19937 rng(seed);
    vector<int> removedWallCounts;
    removedWallCounts.reserve(trials);

    Maze bestMaze = createFullMaze(rows, cols);
    bool hasBestMaze = false;
    int minRemovedWalls = rows * cols;

    for (int trial = 0; trial < trials; ++trial) {
        const Maze maze = generateMaze(rows, cols, rng);
        removedWallCounts.push_back(maze.removedWalls);

        if (!hasBestMaze || maze.removedWalls < minRemovedWalls) {
            bestMaze = maze;
            minRemovedWalls = maze.removedWalls;
            hasBestMaze = true;
        }
    }

    const double mean = average(removedWallCounts);
    const double stddev = populationStandardDeviation(removedWallCounts, mean);
    const vector<int> bestPath = solveMaze(bestMaze);

    cout << fixed << setprecision(4);
    cout << "Maze Size: " << rows << " x " << cols << "\n";
    cout << "- Avg/Std-dev of Removed Walls: " << mean << " / " << stddev << "\n";
    cout << "- Min Removed Walls: " << minRemovedWalls << "\n";

    exportMaze("maze_min_solution.txt", bestMaze, bestPath);

    return 0;
}
