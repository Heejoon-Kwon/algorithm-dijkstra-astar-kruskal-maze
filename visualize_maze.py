import argparse
import os
import tempfile
from pathlib import Path

os.environ.setdefault("MPLCONFIGDIR", str(Path(tempfile.gettempdir()) / "matplotlib"))

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection


def read_data_lines(file_path):
    lines = []
    with open(file_path, "r", encoding="utf-8") as input_file:
        for raw_line in input_file:
            line = raw_line.strip()
            if line and not line.startswith("#"):
                lines.append(line)
    return lines


def parse_maze(file_path):
    lines = read_data_lines(file_path)
    index = 0

    rows = int(lines[index].split()[1])
    index += 1
    cols = int(lines[index].split()[1])
    index += 1
    removed_walls = int(lines[index].split()[1])
    index += 1

    start_parts = lines[index].split()
    start = (int(start_parts[1]), int(start_parts[2]))
    index += 1

    destination_parts = lines[index].split()
    destination = (int(destination_parts[1]), int(destination_parts[2]))
    index += 1

    if lines[index] != "RIGHT_WALLS":
        raise ValueError("Expected RIGHT_WALLS section")
    index += 1
    right_walls = []
    for _ in range(rows):
        right_walls.append([int(value) for value in lines[index].split()])
        index += 1

    if lines[index] != "BOTTOM_WALLS":
        raise ValueError("Expected BOTTOM_WALLS section")
    index += 1
    bottom_walls = []
    for _ in range(rows):
        bottom_walls.append([int(value) for value in lines[index].split()])
        index += 1

    parts = lines[index].split()
    if parts[0] != "PATH":
        raise ValueError("Expected PATH section")
    path_count = int(parts[1])
    index += 1
    path = []
    for _ in range(path_count):
        row, col = lines[index].split()
        path.append((int(row), int(col)))
        index += 1

    return {
        "rows": rows,
        "cols": cols,
        "removed_walls": removed_walls,
        "start": start,
        "destination": destination,
        "right_walls": right_walls,
        "bottom_walls": bottom_walls,
        "path": path,
    }


def maze_wall_segments(maze):
    rows = maze["rows"]
    cols = maze["cols"]
    right_walls = maze["right_walls"]
    bottom_walls = maze["bottom_walls"]
    segments = []

    segments.append(((0, 0), (cols, 0)))
    segments.append(((0, 0), (0, rows)))

    for row in range(rows):
        for col in range(cols):
            if right_walls[row][col]:
                x_value = col + 1
                segments.append(((x_value, row), (x_value, row + 1)))
            if bottom_walls[row][col]:
                y_value = row + 1
                segments.append(((col, y_value), (col + 1, y_value)))

    return segments


def path_points(path):
    return [(col + 0.5, row + 0.5) for row, col in path]


def draw_maze(axis, maze):
    wall_collection = LineCollection(
        maze_wall_segments(maze),
        colors="black",
        linewidths=1.2,
        zorder=2,
    )
    axis.add_collection(wall_collection)

    solution = path_points(maze["path"])
    if solution:
        xs = [point[0] for point in solution]
        ys = [point[1] for point in solution]
        axis.plot(xs, ys, color="red", linewidth=2.6, solid_capstyle="round", zorder=3)

        start = solution[0]
        destination = solution[-1]
        axis.scatter([start[0]], [start[1]], s=32, color="red", zorder=4)
        axis.scatter([destination[0]], [destination[1]], s=42, color="red", marker="x", zorder=4)

    axis.set_title("Maze ({}x{})".format(maze["rows"], maze["cols"]))
    axis.set_xlim(-0.25, maze["cols"] + 0.25)
    axis.set_ylim(maze["rows"] + 0.25, -0.25)
    axis.set_aspect("equal", adjustable="box")
    axis.set_xticks([])
    axis.set_yticks([])


def main():
    parser = argparse.ArgumentParser(description="Visualize the exported minimum maze solution.")
    parser.add_argument("--input", default="maze_min_solution.txt")
    parser.add_argument("--output", default="maze_solution.png")
    parser.add_argument("--dpi", type=int, default=200)
    args = parser.parse_args()

    maze = parse_maze(args.input)
    output_path = Path(args.output)
    output_path.parent.mkdir(parents=True, exist_ok=True)

    figure, axis = plt.subplots(figsize=(8, 8))
    draw_maze(axis, maze)
    figure.tight_layout()
    figure.savefig(output_path, dpi=args.dpi)
    plt.close(figure)

    print("Saved {}".format(output_path))


if __name__ == "__main__":
    main()
