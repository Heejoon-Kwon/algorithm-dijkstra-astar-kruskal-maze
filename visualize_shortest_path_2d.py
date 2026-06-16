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


def parse_graph(file_path):
    lines = read_data_lines(file_path)
    index = 0

    parts = lines[index].split()
    if parts[0] != "POINTS":
        raise ValueError("Expected POINTS section in graph file")
    point_count = int(parts[1])
    index += 1

    points = [None] * point_count
    for _ in range(point_count):
        point_id, x_value, y_value = lines[index].split()
        points[int(point_id)] = (float(x_value), float(y_value))
        index += 1

    parts = lines[index].split()
    if parts[0] != "EDGES":
        raise ValueError("Expected EDGES section in graph file")
    edge_count = int(parts[1])
    index += 1

    edges = []
    for _ in range(edge_count):
        from_node, to_node, _weight = lines[index].split()
        edges.append((int(from_node), int(to_node)))
        index += 1

    special_points = {}
    if index < len(lines) and lines[index] == "SPECIAL_POINTS":
        index += 1
        while index < len(lines):
            name, point_id = lines[index].split()
            special_points[name] = int(point_id)
            index += 1

    return points, edges, special_points


def parse_search_result(file_path):
    lines = read_data_lines(file_path)
    result = {}
    index = 0

    while index < len(lines):
        parts = lines[index].split(maxsplit=1)
        key = parts[0]

        if key in ("ALGORITHM", "CASE"):
            result[key.lower()] = parts[1]
            index += 1
        elif key in ("SOURCE", "DESTINATION", "FOUND"):
            result[key.lower()] = int(parts[1])
            index += 1
        elif key == "LENGTH":
            result["length"] = float(parts[1])
            index += 1
        elif key == "PATH":
            count = int(parts[1])
            index += 1
            result["path"] = [int(lines[index + offset]) for offset in range(count)]
            index += count
        elif key == "CONSIDERED_EDGES":
            count = int(parts[1])
            index += 1
            considered_edges = []
            for offset in range(count):
                from_node, to_node = lines[index + offset].split()
                considered_edges.append((int(from_node), int(to_node)))
            result["considered_edges"] = considered_edges
            index += count
        else:
            raise ValueError("Unknown search result key: {}".format(key))

    result.setdefault("path", [])
    result.setdefault("considered_edges", [])
    return result


def edge_segments(points, edges):
    return [(points[from_node], points[to_node]) for from_node, to_node in edges]


def path_segments(points, path):
    return [(points[path[i]], points[path[i + 1]]) for i in range(len(path) - 1)]


def draw_case(axis, points, graph_edges, result, title):
    graph_collection = LineCollection(
        edge_segments(points, graph_edges),
        colors="black",
        linewidths=0.35,
        alpha=0.16,
        zorder=1,
    )
    axis.add_collection(graph_collection)

    considered = result["considered_edges"]
    if considered:
        considered_collection = LineCollection(
            edge_segments(points, considered),
            colors="red",
            linewidths=0.75,
            alpha=0.78,
            zorder=2,
        )
        axis.add_collection(considered_collection)

    xs = [point[0] for point in points]
    ys = [point[1] for point in points]
    axis.scatter(xs, ys, s=8, c="black", linewidths=0, zorder=3)

    path = result["path"]
    if len(path) >= 2:
        path_collection = LineCollection(
            path_segments(points, path),
            colors="blue",
            linewidths=2.4,
            alpha=0.95,
            zorder=5,
        )
        axis.add_collection(path_collection)

    source = result["source"]
    destination = result["destination"]
    axis.scatter(
        [points[source][0]],
        [points[source][1]],
        s=65,
        c="blue",
        marker="o",
        linewidths=0,
        zorder=6,
    )
    axis.scatter(
        [points[destination][0]],
        [points[destination][1]],
        s=90,
        c="blue",
        marker="x",
        linewidths=2.0,
        zorder=7,
    )

    axis.set_title(title)
    axis.set_xlim(-5, 105)
    axis.set_ylim(-5, 105)
    axis.set_aspect("equal", adjustable="box")
    axis.grid(True, color="#d9d9d9", linewidth=0.6, alpha=0.7)


def save_individual_figure(points, graph_edges, result, title, output_path, dpi):
    figure, axis = plt.subplots(figsize=(7, 7))
    draw_case(axis, points, graph_edges, result, title)
    figure.tight_layout()
    figure.savefig(output_path, dpi=dpi)
    plt.close(figure)


def save_combined_figure(points, graph_edges, cases, output_path, dpi):
    figure, axes = plt.subplots(2, 2, figsize=(14, 14))
    for axis, case in zip(axes.ravel(), cases):
        draw_case(axis, points, graph_edges, case["result"], case["title"])
    figure.tight_layout()
    figure.savefig(output_path, dpi=dpi)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(
        description="Visualize exported Dijkstra and A* shortest-path results."
    )
    parser.add_argument("--graph", default="shortest_path_graph.txt")
    parser.add_argument("--output-dir", default=".")
    parser.add_argument("--dpi", type=int, default=200)
    args = parser.parse_args()

    graph_path = Path(args.graph)
    input_dir = graph_path.parent
    points, graph_edges, _special_points = parse_graph(graph_path)
    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    cases = [
        {
            "file": "shortest_path_dijkstra_center_rt.txt",
            "title": "Dijkstra (Center to Right-Top)",
            "output": "shortest_path_dijkstra_center_rt.png",
        },
        {
            "file": "shortest_path_astar_center_rt.txt",
            "title": "A* (Center to Right-Top)",
            "output": "shortest_path_astar_center_rt.png",
        },
        {
            "file": "shortest_path_dijkstra_lb_rt.txt",
            "title": "Dijkstra (Left-Bottom to Right-Top)",
            "output": "shortest_path_dijkstra_lb_rt.png",
        },
        {
            "file": "shortest_path_astar_lb_rt.txt",
            "title": "A* (Left-Bottom to Right-Top)",
            "output": "shortest_path_astar_lb_rt.png",
        },
    ]

    for case in cases:
        case["result"] = parse_search_result(input_dir / case["file"])
        save_individual_figure(
            points,
            graph_edges,
            case["result"],
            case["title"],
            output_dir / case["output"],
            args.dpi,
        )

    save_combined_figure(
        points,
        graph_edges,
        cases,
        output_dir / "shortest_path_results.png",
        args.dpi,
    )

    print("Saved 4 shortest-path figures and shortest_path_results.png")


if __name__ == "__main__":
    main()
