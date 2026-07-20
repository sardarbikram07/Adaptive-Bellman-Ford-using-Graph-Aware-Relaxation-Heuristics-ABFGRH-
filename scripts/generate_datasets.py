import os
import sys
import random
import csv
import math

def write_graph_text(filepath, num_nodes, edges):
    """Writes graph in SNAP space-separated text format (source target weight)"""
    with open(filepath, 'w') as f:
        f.write(f"# Nodes: {num_nodes} Edges: {len(edges)}\n")
        f.write("# Source Target Weight\n")
        for u, v, w in edges:
            f.write(f"{u} {v} {w:.6f}\n")

def write_graph_csv(filepath, edges):
    """Writes graph in CSV format (source,target,weight)"""
    with open(filepath, 'w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(["source", "target", "weight"])
        for u, v, w in edges:
            writer.writerow([u, v, f"{w:.6f}"])

def generate_random_graph(num_nodes, edge_prob, w_min, w_max, allow_negative=False, neg_prob=0.1):
    """Generates a random connected graph (Spanning Tree + Erdos-Renyi style extra edges)"""
    edges = []
    edge_set = set()
    
    # 1. Random Spanning Tree to guarantee graph connectivity
    for v in range(1, num_nodes):
        u = random.randint(0, v - 1)
        w = random.uniform(w_min, w_max)
        if allow_negative and random.random() < neg_prob:
            w = -abs(w)
        edges.append((u, v, w))
        edge_set.add((u, v))
        
    # 2. Add extra edges according to edge_prob
    for u in range(num_nodes):
        for v in range(num_nodes):
            if u != v and (u, v) not in edge_set and random.random() < edge_prob:
                w = random.uniform(w_min, w_max)
                if allow_negative and random.random() < neg_prob:
                    w = -abs(w)
                edges.append((u, v, w))
                edge_set.add((u, v))
    return edges

def generate_scale_free_graph(num_nodes, m, w_min, w_max, allow_negative=False, neg_prob=0.1):
    """Generates a scale-free graph using Barabasi-Albert model"""
    if m >= num_nodes:
        m = max(1, num_nodes - 1)
        
    edges = []
    # Start with a clique of size m+1
    repeated_nodes = []
    for u in range(m + 1):
        for v in range(m + 1):
            if u != v:
                w = random.uniform(w_min, w_max)
                if allow_negative and random.random() < neg_prob:
                    w = -abs(w)
                edges.append((u, v, w))
                repeated_nodes.extend([u, v])
                
    # Preferential attachment for remaining nodes
    for source in range(m + 1, num_nodes):
        targets = set()
        while len(targets) < m:
            target = random.choice(repeated_nodes)
            if target != source:
                targets.add(target)
                
        for target in targets:
            w = random.uniform(w_min, w_max)
            if allow_negative and random.random() < neg_prob:
                w = -abs(w)
            # Directed edge (source -> target) and (target -> source)
            edges.append((source, target, w))
            w2 = random.uniform(w_min, w_max)
            if allow_negative and random.random() < neg_prob:
                w2 = -abs(w2)
            edges.append((target, source, w2))
            repeated_nodes.extend([source, target])
            
    return edges

def generate_grid_graph(height, width, w_min, w_max, allow_negative=False, neg_prob=0.1):
    """Generates a 2D Grid Graph"""
    edges = []
    num_nodes = height * width
    for r in range(height):
        for c in range(width):
            u = r * width + c
            # Connect to right neighbor
            if c + 1 < width:
                v = r * width + (c + 1)
                w = random.uniform(w_min, w_max)
                if allow_negative and random.random() < neg_prob:
                    w = -abs(w)
                edges.append((u, v, w))
                w2 = random.uniform(w_min, w_max)
                if allow_negative and random.random() < neg_prob:
                    w2 = -abs(w2)
                edges.append((v, u, w2))
            # Connect to bottom neighbor
            if r + 1 < height:
                v = (r + 1) * width + c
                w = random.uniform(w_min, w_max)
                if allow_negative and random.random() < neg_prob:
                    w = -abs(w)
                edges.append((u, v, w))
                w2 = random.uniform(w_min, w_max)
                if allow_negative and random.random() < neg_prob:
                    w2 = -abs(w2)
                edges.append((v, u, w2))
    return num_nodes, edges

def generate_road_network(num_nodes, k_neighbors, w_min, w_max):
    """Generates a geometric road-network simulation (spatial 2D k-NN graph)"""
    # 1. Generate 2D spatial coordinates for each node
    coords = [(random.uniform(0, 1000), random.uniform(0, 1000)) for _ in range(num_nodes)]
    edges = []
    
    # 2. For each node, find the closest k neighbors and connect them
    for u in range(num_nodes):
        distances = []
        u_x, u_y = coords[u]
        for v in range(num_nodes):
            if u != v:
                v_x, v_y = coords[v]
                dist = math.sqrt((u_x - v_x)**2 + (u_y - v_y)**2)
                distances.append((dist, v))
        
        # Sort by distance
        distances.sort()
        # Take the top k nearest neighbors
        for i in range(min(k_neighbors, len(distances))):
            dist, v = distances[i]
            # Map distance to weight range
            w = w_min + (w_max - w_min) * (dist / 1414.2) # Max possible 2D dist in 1000x1000 grid is 1414
            w = max(w_min, min(w_max, w))
            edges.append((u, v, w))
            
    return edges

def inject_negative_cycle(edges, num_nodes, cycle_length=5, weight_sum=-50.0):
    """Injects a negative cycle into the graph"""
    # Select unique random nodes for the cycle
    cycle_nodes = random.sample(range(num_nodes), min(cycle_length, num_nodes))
    
    # Remove existing edges between the cycle nodes to avoid conflicting paths
    cycle_set = set(cycle_nodes)
    edges = [e for e in edges if not (e[0] in cycle_set and e[1] in cycle_set)]
    
    # Distribute the negative weight sum across cycle edges
    avg_w = weight_sum / len(cycle_nodes)
    for i in range(len(cycle_nodes)):
        u = cycle_nodes[i]
        v = cycle_nodes[(i + 1) % len(cycle_nodes)]
        # Add slight random perturbation to cycle weights
        w = avg_w + random.uniform(-1.0, 1.0)
        edges.append((u, v, w))
        
    return edges

def main():
    print("===================================================")
    print("ABFGRH Dataset Generator")
    print("===================================================")
    
    output_dir = "data"
    os.makedirs(output_dir, exist_ok=True)
    
    # Configuration of datasets to generate
    # We will generate different sizes: Small (50 nodes), Medium (500 nodes), Large (2000 nodes)
    # Support: Sparse, Dense, Scale-Free, Grid, Road, Negative-Edge, Negative-Cycle
    
    categories = ["sparse", "dense", "scale_free", "grid", "road", "neg_edge", "neg_cycle"]
    sizes = {
        "small": {"nodes": 50, "density_prob": 0.05, "ba_m": 2, "grid": (7, 7), "road_k": 3},
        "medium": {"nodes": 500, "density_prob": 0.02, "ba_m": 4, "grid": (22, 22), "road_k": 4},
        "large": {"nodes": 2000, "density_prob": 0.008, "ba_m": 5, "grid": (45, 45), "road_k": 4}
    }
    
    # To generate "thousands" of benchmarks, we can iterate over seed values
    # For testing, we will generate a robust core suite of 50 benchmark configurations, 
    # and provide a flag or loop to scale this to thousands if requested.
    num_runs_per_config = 100  # Set to a higher number like 150 for "thousands" of files
    
    manifest_path = os.path.join(output_dir, "manifest.csv")
    with open(manifest_path, 'w', newline='') as mf:
        manifest_writer = csv.writer(mf)
        manifest_writer.writerow(["id", "category", "size", "nodes", "edges", "allow_negative", "has_cycle", "text_path", "csv_path"])
        
        graph_id = 0
        
        for size_name, params in sizes.items():
            n = params["nodes"]
            print(f"Generating size: {size_name} ({n} nodes)...")
            
            for category in categories:
                for run in range(num_runs_per_config):
                    edges = []
                    num_nodes = n
                    has_cycle = False
                    allow_negative = False
                    
                    if category == "sparse":
                        edges = generate_random_graph(n, params["density_prob"], 1.0, 100.0)
                    elif category == "dense":
                        # Higher connection probability
                        prob = min(0.8, params["density_prob"] * 8)
                        edges = generate_random_graph(n, prob, 1.0, 100.0)
                    elif category == "scale_free":
                        edges = generate_scale_free_graph(n, params["ba_m"], 1.0, 100.0)
                    elif category == "grid":
                        h, w = params["grid"]
                        num_nodes, edges = generate_grid_graph(h, w, 1.0, 100.0)
                    elif category == "road":
                        edges = generate_road_network(n, params["road_k"], 5.0, 50.0)
                    elif category == "neg_edge":
                        edges = generate_random_graph(n, params["density_prob"], 1.0, 100.0, allow_negative=True, neg_prob=0.15)
                        allow_negative = True
                    elif category == "neg_cycle":
                        edges = generate_random_graph(n, params["density_prob"], 1.0, 100.0, allow_negative=True, neg_prob=0.05)
                        edges = inject_negative_cycle(edges, n, cycle_length=min(8, n), weight_sum=-150.0)
                        allow_negative = True
                        has_cycle = True
                        
                    # File naming
                    base_name = f"graph_{category}_{size_name}_{run}"
                    txt_filename = f"{base_name}.txt"
                    csv_filename = f"{base_name}.csv"
                    
                    txt_path = os.path.join(output_dir, txt_filename)
                    csv_path = os.path.join(output_dir, csv_filename)
                    
                    write_graph_text(txt_path, num_nodes, edges)
                    write_graph_csv(csv_path, edges)
                    
                    manifest_writer.writerow([
                        graph_id, category, size_name, num_nodes, len(edges), 
                        allow_negative, has_cycle, txt_path, csv_path
                    ])
                    
                    graph_id += 1
                    
        print(f"Successfully generated {graph_id} graphs in '{output_dir}/' directory.")
        print(f"Manifest written to '{manifest_path}'.")

if __name__ == "__main__":
    main()
