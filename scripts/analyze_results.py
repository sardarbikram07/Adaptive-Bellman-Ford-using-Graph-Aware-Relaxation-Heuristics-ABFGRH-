import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import os
import argparse

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-dir", default=".", help="Directory to save output figures")
    args = parser.parse_args()
    
    csv_path = "benchmark_results.csv"
    if not os.path.exists(csv_path):
        print(f"Error: CSV file '{csv_path}' not found. Run the benchmark runner first.")
        return
        
    df = pd.read_csv(csv_path)
    
    # Preprocess: convert numeric columns, replacing N/A (Dijkstra on negative weights) with NaN
    numeric_cols = ["runtime_us", "cpu_time_us", "peak_mem_bytes", "iterations", "relaxations", "accuracy_pct"]
    for col in numeric_cols:
        df[col] = pd.to_numeric(df[col].astype(str).replace("N/A", np.nan).replace("nan", np.nan))
        
    print("===================================================")
    print("SSSP Benchmark Summary Statistics")
    print("===================================================\n")
    
    # 1. Overall comparison table
    overall = df.groupby("solver")[numeric_cols].mean().reset_index()
    print("### Overall Averages across all runs:\n")
    print(overall.to_markdown(index=False, floatfmt=".2f"))
    print("\n")
    
    # 2. Comparison by graph size
    print("### Averages grouped by Graph Size:\n")
    size_group = df.groupby(["size", "solver"])[numeric_cols].mean().reset_index()
    print(size_group.to_markdown(index=False, floatfmt=".2f"))
    print("\n")
    
    # 3. Comparison by graph category
    print("### Averages grouped by Graph Category (Sparse vs Dense vs Grid vs Road vs Neg-Edges etc):\n")
    cat_group = df.groupby(["category", "solver"])[numeric_cols].mean().reset_index()
    print(cat_group.to_markdown(index=False, floatfmt=".2f"))
    print("\n")
    
    # 4. Generate Visualization Charts
    os.makedirs(args.output_dir, exist_ok=True)
    
    # Setup plotting style
    plt.style.use('seaborn-v0_8-whitegrid' if 'seaborn-v0_8-whitegrid' in plt.style.available else 'default')
    colors = ['#4A90E2', '#50E3C2', '#F5A623', '#D0021B']
    
    # Chart 1: Average Runtime by Graph Size
    fig, ax = plt.subplots(figsize=(8, 5))
    pivot_df = size_group.pivot(index='size', columns='solver', values='runtime_us')
    # Reorder index to logical: small -> medium -> large
    pivot_df = pivot_df.reindex(['small', 'medium', 'large'])
    pivot_df.plot(kind='bar', color=colors, ax=ax, width=0.8)
    ax.set_title("Average Wall-Clock Runtime (microseconds) by Graph Size", fontsize=14, fontweight='bold', pad=15)
    ax.set_ylabel("Runtime (us, Log Scale)", fontsize=12)
    ax.set_yscale('log')
    ax.set_xlabel("Graph Size Category", fontsize=12)
    plt.xticks(rotation=0)
    plt.legend(frameon=True, facecolor='white', edgecolor='none')
    plt.tight_layout()
    runtime_img_path = os.path.join(args.output_dir, "runtime_comparison.png")
    plt.savefig(runtime_img_path, dpi=150)
    plt.close()
    print(f"Generated plot: {runtime_img_path}")
    
    # Chart 2: Average Peak Memory by Graph Size
    fig, ax = plt.subplots(figsize=(8, 5))
    pivot_mem = size_group.pivot(index='size', columns='solver', values='peak_mem_bytes')
    pivot_mem = pivot_mem.reindex(['small', 'medium', 'large'])
    # Convert to KB
    pivot_mem = pivot_mem / 1024.0
    pivot_mem.plot(kind='bar', color=colors, ax=ax, width=0.8)
    ax.set_title("Average Peak Heap Memory allocated (KB) by Graph Size", fontsize=14, fontweight='bold', pad=15)
    ax.set_ylabel("Peak Memory (KB, Log Scale)", fontsize=12)
    ax.set_yscale('log')
    ax.set_xlabel("Graph Size Category", fontsize=12)
    plt.xticks(rotation=0)
    plt.legend(frameon=True, facecolor='white', edgecolor='none')
    plt.tight_layout()
    memory_img_path = os.path.join(args.output_dir, "memory_comparison.png")
    plt.savefig(memory_img_path, dpi=150)
    plt.close()
    print(f"Generated plot: {memory_img_path}")

    # Chart 3: Accuracy profile on Negative Weight Graphs (neg_edge, neg_cycle)
    fig, ax = plt.subplots(figsize=(8, 5))
    neg_categories = df[df['category'].isin(['neg_edge', 'neg_cycle'])]
    neg_summary = neg_categories.groupby(["category", "solver"])["accuracy_pct"].mean().reset_index()
    pivot_acc = neg_summary.pivot(index='category', columns='solver', values='accuracy_pct')
    pivot_acc.plot(kind='bar', color=colors, ax=ax, width=0.8)
    ax.set_title("Solver Accuracy (%) on Graphs with Negative Weights / Cycles", fontsize=14, fontweight='bold', pad=15)
    ax.set_ylabel("Accuracy %", fontsize=12)
    ax.set_ylim(-5, 105)
    ax.set_xlabel("Graph Category", fontsize=12)
    plt.xticks(rotation=0)
    plt.legend(frameon=True, facecolor='white', edgecolor='none', loc='lower left')
    plt.tight_layout()
    accuracy_img_path = os.path.join(args.output_dir, "accuracy_comparison.png")
    plt.savefig(accuracy_img_path, dpi=150)
    plt.close()
    print(f"Generated plot: {accuracy_img_path}")

if __name__ == "__main__":
    main()
