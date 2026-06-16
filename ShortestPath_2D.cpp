#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Point {
    double x;
    double y;
};

struct Edge {
    int to;
    double weight;
};

struct NodeTableEntry {
    int index;
    bool visited;
    double distance;
    int previous;
};

struct SearchResult {
    bool found;
    double length;
    vector<int> path;
    vector<pair<int, int> > consideredEdges;
};

double squaredDistance(const Point& a, const Point& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

double euclideanDistance(const Point& a, const Point& b) {
    return sqrt(squaredDistance(a, b));
}

vector<Point> generatePoints(int count, double low, double high, mt19937& rng) {
    uniform_real_distribution<double> dist(low, high);
    vector<Point> points;
    points.reserve(count);

    for (int i = 0; i < count; ++i) {
        Point point;
        point.x = dist(rng);
        point.y = dist(rng);
        points.push_back(point);
    }

    return points;
}

vector<vector<Edge> > buildNearestNeighborGraph(const vector<Point>& points, int neighborCount) {
    const int n = static_cast<int>(points.size());
    vector<vector<Edge> > graph(n);

    for (int i = 0; i < n; ++i) {
        vector<pair<double, int> > distances;
        distances.reserve(n - 1);

        for (int j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            distances.push_back(make_pair(squaredDistance(points[i], points[j]), j));
        }

        sort(distances.begin(), distances.end());

        const int limit = min(neighborCount, static_cast<int>(distances.size()));
        graph[i].reserve(limit);
        for (int k = 0; k < limit; ++k) {
            const int to = distances[k].second;
            Edge edge;
            edge.to = to;
            edge.weight = sqrt(distances[k].first);
            graph[i].push_back(edge);
        }
    }

    return graph;
}

int nearestPointIndex(const vector<Point>& points, const Point& target) {
    int bestIndex = 0;
    double bestDistance = squaredDistance(points[0], target);

    for (int i = 1; i < static_cast<int>(points.size()); ++i) {
        const double candidate = squaredDistance(points[i], target);
        if (candidate < bestDistance) {
            bestDistance = candidate;
            bestIndex = i;
        }
    }

    return bestIndex;
}

double queuePriority(const vector<Point>& points,
                     int node,
                     int destination,
                     double distanceFromSource,
                     bool useAStar) {
    if (!useAStar) {
        return distanceFromSource;
    }

    return distanceFromSource + euclideanDistance(points[node], points[destination]);
}

vector<int> reconstructPath(const vector<NodeTableEntry>& table, int source, int destination) {
    vector<int> path;

    for (int at = destination; at != -1; at = table[at].previous) {
        path.push_back(at);
        if (at == source) {
            break;
        }
    }

    if (path.empty() || path.back() != source) {
        return vector<int>();
    }

    reverse(path.begin(), path.end());
    return path;
}

SearchResult shortestPathSearch(const vector<Point>& points,
                                const vector<vector<Edge> >& graph,
                                int source,
                                int destination,
                                bool useAStar) {
    const int n = static_cast<int>(points.size());
    const double infinity = numeric_limits<double>::infinity();
    const double epsilon = 1e-12;

    vector<NodeTableEntry> table;
    table.reserve(n);
    for (int i = 0; i < n; ++i) {
        NodeTableEntry row;
        row.index = i;
        row.visited = false;
        row.distance = infinity;
        row.previous = -1;
        table.push_back(row);
    }

    priority_queue<pair<double, int>, vector<pair<double, int> >, greater<pair<double, int> > > frontier;

    SearchResult result;
    result.found = false;
    result.length = infinity;

    table[source].distance = 0.0;
    frontier.push(make_pair(queuePriority(points, source, destination, table[source].distance, useAStar), source));

    int visitedCount = 0;
    while (visitedCount < n && !frontier.empty()) {
        const int current = frontier.top().second;
        frontier.pop();

        NodeTableEntry& currentRow = table[current];
        if (currentRow.visited) {
            continue;
        }
        currentRow.visited = true;
        ++visitedCount;

        if (current == destination) {
            result.found = true;
            result.length = currentRow.distance;
            break;
        }

        for (size_t i = 0; i < graph[current].size(); ++i) {
            const Edge& edge = graph[current][i];
            result.consideredEdges.push_back(make_pair(current, edge.to));

            NodeTableEntry& nextRow = table[edge.to];
            if (nextRow.visited) {
                continue;
            }

            const double candidate = currentRow.distance + edge.weight;
            if (candidate + epsilon < nextRow.distance) {
                nextRow.distance = candidate;
                nextRow.previous = currentRow.index;
                frontier.push(make_pair(queuePriority(points,
                                                      nextRow.index,
                                                      destination,
                                                      nextRow.distance,
                                                      useAStar),
                                        nextRow.index));
            }
        }
    }

    if (result.found) {
        result.path = reconstructPath(table, source, destination);
    }

    return result;
}

void exportGraph(const string& fileName,
                 const vector<Point>& points,
                 const vector<vector<Edge> >& graph,
                 int center,
                 int leftBottom,
                 int rightTop) {
    ofstream out(fileName.c_str());
    out << fixed << setprecision(8);
    out << "# ShortestPath2D graph export\n";
    out << "POINTS " << points.size() << "\n";
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        out << i << " " << points[i].x << " " << points[i].y << "\n";
    }

    int edgeCount = 0;
    for (size_t i = 0; i < graph.size(); ++i) {
        edgeCount += static_cast<int>(graph[i].size());
    }

    out << "EDGES " << edgeCount << "\n";
    for (int from = 0; from < static_cast<int>(graph.size()); ++from) {
        for (size_t i = 0; i < graph[from].size(); ++i) {
            out << from << " " << graph[from][i].to << " " << graph[from][i].weight << "\n";
        }
    }

    out << "SPECIAL_POINTS\n";
    out << "CENTER " << center << "\n";
    out << "LEFT_BOTTOM " << leftBottom << "\n";
    out << "RIGHT_TOP " << rightTop << "\n";
}

void exportSearchResult(const string& fileName,
                        const string& algorithmName,
                        const string& caseName,
                        int source,
                        int destination,
                        const SearchResult& result) {
    ofstream out(fileName.c_str());
    out << fixed << setprecision(8);
    out << "# ShortestPath2D search export\n";
    out << "ALGORITHM " << algorithmName << "\n";
    out << "CASE " << caseName << "\n";
    out << "SOURCE " << source << "\n";
    out << "DESTINATION " << destination << "\n";
    out << "FOUND " << (result.found ? 1 : 0) << "\n";
    out << "LENGTH " << result.length << "\n";

    out << "PATH " << result.path.size() << "\n";
    for (size_t i = 0; i < result.path.size(); ++i) {
        out << result.path[i] << "\n";
    }

    out << "CONSIDERED_EDGES " << result.consideredEdges.size() << "\n";
    for (size_t i = 0; i < result.consideredEdges.size(); ++i) {
        out << result.consideredEdges[i].first << " " << result.consideredEdges[i].second << "\n";
    }
}

void printResult(const string& algorithmName, const SearchResult& result) {
    cout << "- " << algorithmName << "\n";
    cout << "  Length: ";
    if (result.found) {
        cout << fixed << setprecision(4) << result.length << "\n";
    } else {
        cout << "INF\n";
    }
    cout << "  Num of Considered Edges: " << result.consideredEdges.size() << "\n";
}

int main() {
    const int pointCount = 1000;
    const int neighborCount = 10;
    const double coordinateLow = 0.0;
    const double coordinateHigh = 100.0;
    const unsigned int seed = 20260602u;

    mt19937 rng(seed);
    const vector<Point> points = generatePoints(pointCount, coordinateLow, coordinateHigh, rng);
    const vector<vector<Edge> > graph = buildNearestNeighborGraph(points, neighborCount);

    Point centerTarget;
    centerTarget.x = 50.0;
    centerTarget.y = 50.0;
    Point leftBottomTarget;
    leftBottomTarget.x = 0.0;
    leftBottomTarget.y = 0.0;
    Point rightTopTarget;
    rightTopTarget.x = 100.0;
    rightTopTarget.y = 100.0;

    const int center = nearestPointIndex(points, centerTarget);
    const int leftBottom = nearestPointIndex(points, leftBottomTarget);
    const int rightTop = nearestPointIndex(points, rightTopTarget);

    const SearchResult dijkstraCenter = shortestPathSearch(points, graph, center, rightTop, false);
    const SearchResult aStarCenter = shortestPathSearch(points, graph, center, rightTop, true);
    const SearchResult dijkstraLeftBottom = shortestPathSearch(points, graph, leftBottom, rightTop, false);
    const SearchResult aStarLeftBottom = shortestPathSearch(points, graph, leftBottom, rightTop, true);

    cout << "Center to Right-Top\n";
    printResult("Dijkstra", dijkstraCenter);
    printResult("A*", aStarCenter);
    cout << "\n";
    cout << "Left-Bottom to Right-Top\n";
    printResult("Dijkstra", dijkstraLeftBottom);
    printResult("A*", aStarLeftBottom);

    exportGraph("shortest_path_graph.txt", points, graph, center, leftBottom, rightTop);
    exportSearchResult("shortest_path_dijkstra_center_rt.txt", "Dijkstra", "Center_to_RightTop",
                       center, rightTop, dijkstraCenter);
    exportSearchResult("shortest_path_astar_center_rt.txt", "A*", "Center_to_RightTop",
                       center, rightTop, aStarCenter);
    exportSearchResult("shortest_path_dijkstra_lb_rt.txt", "Dijkstra", "LeftBottom_to_RightTop",
                       leftBottom, rightTop, dijkstraLeftBottom);
    exportSearchResult("shortest_path_astar_lb_rt.txt", "A*", "LeftBottom_to_RightTop",
                       leftBottom, rightTop, aStarLeftBottom);

    return 0;
}
