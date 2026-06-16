# Pathfinding & Maze Algorithms

A C++ project for experimenting with shortest-path search in 2D graphs and maze generation with Disjoint Set.  
`ShortestPath_2D.cpp` compares Dijkstra and A*, while `Maze_Generator.cpp` generates mazes with a Kruskal-style algorithm.

## Features

- Generates a random 2D point graph
- Compares Dijkstra and A* shortest-path search
- Reports shortest path length and number of considered edges
- Generates mazes with Kruskal-style wall removal
- Uses Disjoint Set Union-Find with path compression and union by rank
- Solves the generated maze from start to destination
- Includes Python/Matplotlib visualization scripts

## Project Structure

```text
.
├── ShortestPath_2D.cpp              # Dijkstra vs A* comparison
├── Maze_Generator.cpp               # Kruskal-style maze generation with Disjoint Set
├── visualize_shortest_path_2d.py    # Shortest-path result visualizer
├── visualize_maze.py                # Maze result visualizer
└── figures/                         # Optional output images
```

## Shortest Path: Dijkstra vs A*

`ShortestPath_2D.cpp` generates 1,000 random points on a 2D plane and connects each point to its 10 nearest neighbors.

It then runs both Dijkstra and A* on two cases:

- Center to Right-Top
- Left-Bottom to Right-Top

A* uses the Euclidean distance from the current node to the destination as its heuristic. Both algorithms find the same shortest path length, but A* usually considers fewer edges because it uses geometric information about the destination.

Example output:

```text
Center to Right-Top
- Dijkstra
  Length: 69.7932
  Num of Considered Edges: 9930
- A*
  Length: 69.7932
  Num of Considered Edges: 1010

Left-Bottom to Right-Top
- Dijkstra
  Length: 140.0045
  Num of Considered Edges: 9990
- A*
  Length: 140.0045
  Num of Considered Edges: 3570
```

Generated files:

- `shortest_path_graph.txt`
- `shortest_path_dijkstra_center_rt.txt`
- `shortest_path_astar_center_rt.txt`
- `shortest_path_dijkstra_lb_rt.txt`
- `shortest_path_astar_lb_rt.txt`

## Maze Generation: Kruskal + Disjoint Set

`Maze_Generator.cpp` starts with a 20x20 grid where every interior wall exists. It shuffles all wall candidates and removes walls using a Kruskal-style process.

Core idea:

- Initialize each cell as its own set
- Pick walls in random order
- Remove a wall only when the two adjacent cells belong to different sets
- Merge the two cell components with Disjoint Set
- Stop when the start cell `(0, 0)` and destination cell `(rows - 1, cols - 1)` become connected
- Repeat the process 100 times and keep the maze with the fewest removed walls
- Use BFS to recover a path from start to destination

Example output:

```text
Maze Size: 20 x 20
- Avg/Std-dev of Removed Walls: 383.0800 / 14.3755
- Min Removed Walls: 347
```

Generated file:

- `maze_min_solution.txt`

## Build & Run

### Requirements

- C++11 compatible compiler
- Python 3
- Matplotlib, for visualization

Install the Python dependency if needed:

```bash
pip install matplotlib
```

### Run the shortest-path comparison

```bash
g++ -std=c++11 -O2 ShortestPath_2D.cpp -o shortest_path_2d
./shortest_path_2d
```

Visualize the results:

```bash
python3 visualize_shortest_path_2d.py --output-dir figures
```

This creates:

- `figures/shortest_path_dijkstra_center_rt.png`
- `figures/shortest_path_astar_center_rt.png`
- `figures/shortest_path_dijkstra_lb_rt.png`
- `figures/shortest_path_astar_lb_rt.png`
- `figures/shortest_path_results.png`

### Run the maze generator

```bash
g++ -std=c++11 -O2 Maze_Generator.cpp -o maze_generator
./maze_generator
```

Visualize the result:

```bash
python3 visualize_maze.py --output figures/maze_solution.png
```

## Algorithm Notes

### Dijkstra

Dijkstra expands nodes in order of the currently known shortest distance from the source. It does not use destination-specific information, so it often explores broadly before reaching the target.

### A*

A* uses:

```text
priority = distance_from_source + heuristic_to_destination
```

In this project, the heuristic is Euclidean distance. Since graph edge weights are also Euclidean distances, this heuristic gives A* useful geometric guidance toward the destination.

### Kruskal-style Maze Generation

Kruskal's algorithm connects components by repeatedly choosing edges that do not create cycles. In the maze generator, walls are treated as potential edges between neighboring cells. Removing a wall merges two cell components, and Disjoint Set keeps this operation efficient.
