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
    
    # Preprocess: convert numeric columns, replacing N/A with NaN
    numeric_cols = ["runtime_us", "cpu_time_us", "peak_mem_bytes", "iterations", "relaxations", "accuracy_pct"]
    for col in numeric_cols:
        df[col] = pd.to_numeric(df[col].astype(str).replace("N/A", np.nan).replace("nan", np.nan))
        
    # ---------------------------------------------------------------------------
    # Speedup Calculation (Relative to Bellman-Ford)
    # ---------------------------------------------------------------------------
    # Extract Bellman-Ford runtime for each graph_id
    bf_df = df[df['solver'] == 'Bellman-Ford'][['graph_id', 'runtime_us']].rename(columns={'runtime_us': 'bf_runtime_us'})
    df = df.merge(bf_df, on='graph_id', how='left')
    df['speedup'] = df['bf_runtime_us'] / df['runtime_us']
    
    # ---------------------------------------------------------------------------
    # Global Plot Styling (Publication Quality)
    # ---------------------------------------------------------------------------
    plt.rcParams.update({
        'font.family': 'sans-serif',
        'font.size': 11,
        'axes.labelsize': 12,
        'axes.titlesize': 13,
        'xtick.labelsize': 10,
        'ytick.labelsize': 10,
        'legend.fontsize': 10,
        'figure.titlesize': 14,
        'grid.alpha': 0.3,
        'grid.linestyle': '--'
    })
    
    # Elegant, colorblind-friendly academic palette
    colors = {
        'Dijkstra': '#4E79A7',
        'Bellman-Ford': '#E15759',
        'SPFA': '#F28E2B',
        'Adaptive Bellman-Ford': '#59A14F'
    }
    
    os.makedirs(args.output_dir, exist_ok=True)
    print("Generating publication-quality figures...")

    # ===========================================================================
    # 1. LINE CHARTS (Scalability of Runtime & Relaxations)
    # ===========================================================================
    # Group by size and solver, compute average
    size_group = df.groupby(["size", "solver"])[["runtime_us", "relaxations"]].mean().reset_index()
    # Reorder size index to logical small -> medium -> large
    size_order = {'small': 0, 'medium': 1, 'large': 2}
    size_group['size_order'] = size_group['size'].map(size_order)
    size_group = size_group.sort_values(by=['size_order', 'solver'])
    
    # Pivot for plotting
    pivot_runtime = size_group.pivot(index='size', columns='solver', values='runtime_us').reindex(['small', 'medium', 'large'])
    pivot_relax = size_group.pivot(index='size', columns='solver', values='relaxations').reindex(['small', 'medium', 'large'])
    
    # Line Plot 1: Runtime Scalability
    fig, ax = plt.subplots(figsize=(7, 5))
    for solver in pivot_runtime.columns:
        ax.plot(pivot_runtime.index, pivot_runtime[solver], marker='o', linewidth=2.5, markersize=8, color=colors[solver], label=solver)
    ax.set_yscale('log')
    ax.set_title("Runtime Scalability (Wall-Clock Time vs Graph Size)", fontweight='bold', pad=15)
    ax.set_xlabel("Graph Size (Nodes: Small=50, Medium=500, Large=2000)")
    ax.set_ylabel("Average Runtime (us, Log Scale)")
    ax.grid(True)
    ax.legend(frameon=True, facecolor='white', framealpha=0.9)
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_line_scalability_runtime.png"), dpi=300)
    plt.close()
    
    # Line Plot 2: Relaxations Scalability
    fig, ax = plt.subplots(figsize=(7, 5))
    for solver in pivot_relax.columns:
        ax.plot(pivot_relax.index, pivot_relax[solver], marker='s', linewidth=2.5, markersize=8, color=colors[solver], label=solver)
    ax.set_yscale('log')
    ax.set_title("Relaxation Count Scalability vs Graph Size", fontweight='bold', pad=15)
    ax.set_xlabel("Graph Size (Nodes: Small=50, Medium=500, Large=2000)")
    ax.set_ylabel("Average Edge Relaxations (Log Scale)")
    ax.grid(True)
    ax.legend(frameon=True, facecolor='white', framealpha=0.9)
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_line_scalability_relaxations.png"), dpi=300)
    plt.close()

    # ===========================================================================
    # 2. BAR CHARTS (Memory & Average Speedup)
    # ===========================================================================
    # Bar Plot 1: Peak Memory comparison grouped by size
    size_group_mem = df.groupby(["size", "solver"])["peak_mem_bytes"].mean().reset_index()
    pivot_mem = size_group_mem.pivot(index='size', columns='solver', values='peak_mem_bytes').reindex(['small', 'medium', 'large'])
    pivot_mem = pivot_mem / 1024.0 # Convert to KB
    
    fig, ax = plt.subplots(figsize=(8, 5))
    pivot_mem.plot(kind='bar', ax=ax, width=0.8, color=[colors[col] for col in pivot_mem.columns])
    ax.set_yscale('log')
    ax.set_title("Average Peak Heap Memory Footprint by Graph Size", fontweight='bold', pad=15)
    ax.set_xlabel("Graph Size Category")
    ax.set_ylabel("Peak Allocated Heap Memory (KB, Log Scale)")
    plt.xticks(rotation=0)
    ax.grid(True, axis='y')
    ax.legend(frameon=True, facecolor='white', framealpha=0.9)
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_bar_memory_comparison.png"), dpi=300)
    plt.close()
    
    # Bar Plot 2: Average Speedup relative to Bellman-Ford by category
    # (Exclude Bellman-Ford since speedup is 1.0, and exclude Dijkstra on neg categories since it's inapplicable)
    speedup_df = df[df['solver'] != 'Bellman-Ford']
    cat_speedup = speedup_df.groupby(["category", "solver"])["speedup"].mean().reset_index()
    pivot_speedup = cat_speedup.pivot(index='category', columns='solver', values='speedup')
    
    fig, ax = plt.subplots(figsize=(9, 5.5))
    pivot_speedup.plot(kind='bar', ax=ax, width=0.8, color=[colors[col] for col in pivot_speedup.columns])
    ax.set_yscale('log')
    ax.set_title("Average Speedup Relative to Bellman-Ford (Log Scale)", fontweight='bold', pad=15)
    ax.set_xlabel("Graph Category")
    ax.set_ylabel("Speedup factor (x-times faster, Log Scale)")
    ax.axhline(1.0, color='red', linestyle='--', linewidth=1.5, label='Bellman-Ford Baseline')
    plt.xticks(rotation=20, ha='right')
    ax.grid(True, axis='y')
    ax.legend(frameon=True, facecolor='white', framealpha=0.9)
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_bar_speedup_comparison.png"), dpi=300)
    plt.close()

    # ===========================================================================
    # 3. SCATTER PLOTS (Scalability over continuous Edges count)
    # ===========================================================================
    fig, ax = plt.subplots(figsize=(8, 5.5))
    # Sample data to make scatter plot readable if there are too many points
    sample_df = df.sample(n=min(len(df), 2000), random_state=42)
    
    # Run scatter for each solver
    for solver_name, solver_color in colors.items():
        solver_data = sample_df[sample_df['solver'] == solver_name].dropna(subset=['runtime_us'])
        if solver_data.empty: continue
        ax.scatter(solver_data['edges'], solver_data['runtime_us'], alpha=0.6, edgecolors='none', s=20, color=solver_color, label=solver_name)
        
    ax.set_xscale('log')
    ax.set_yscale('log')
    ax.set_title("Runtime Scalability Profile vs Number of Edges", fontweight='bold', pad=15)
    ax.set_xlabel("Number of Edges (Log Scale)")
    ax.set_ylabel("Runtime (us, Log Scale)")
    ax.grid(True)
    ax.legend(frameon=True, facecolor='white', framealpha=0.9)
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_scatter_runtime_vs_edges.png"), dpi=300)
    plt.close()

    # ===========================================================================
    # 4. HEATMAPS (Speedup Heatmap & Correlation Heatmap)
    # ===========================================================================
    # Heatmap 1: Average Speedup of Adaptive Bellman-Ford compared to Bellman-Ford
    abf_speedup = df[df['solver'] == 'Adaptive Bellman-Ford'].groupby(["category", "size"])["speedup"].mean().reset_index()
    pivot_heat = abf_speedup.pivot(index='category', columns='size', values='speedup')
    pivot_heat = pivot_heat.reindex(columns=['small', 'medium', 'large'])
    
    fig, ax = plt.subplots(figsize=(7, 6))
    im = ax.imshow(pivot_heat, cmap='YlGnBu', aspect='auto')
    
    # Set tick labels
    ax.set_xticks(np.arange(len(pivot_heat.columns)))
    ax.set_yticks(np.arange(len(pivot_heat.index)))
    ax.set_xticklabels(pivot_heat.columns)
    ax.set_yticklabels(pivot_heat.index)
    
    # Label cell values
    for i in range(len(pivot_heat.index)):
        for j in range(len(pivot_heat.columns)):
            val = pivot_heat.iloc[i, j]
            text_color = "white" if val > pivot_heat.values.max() * 0.6 else "black"
            ax.text(j, i, f"{val:.1f}x", ha="center", va="center", color=text_color, fontweight='bold')
            
    ax.set_title("Speedup Heatmap: Adaptive Bellman-Ford vs Bellman-Ford", fontweight='bold', pad=15)
    fig.colorbar(im, label="Speedup Factor (x-times faster)")
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_heatmap_abf_speedup.png"), dpi=300)
    plt.close()
    
    # Heatmap 2: Feature & Performance Correlation Heatmap
    corr_df = df[["nodes", "edges", "runtime_us", "peak_mem_bytes", "relaxations", "iterations"]].dropna().corr()
    
    fig, ax = plt.subplots(figsize=(7, 6))
    im = ax.imshow(corr_df, cmap='coolwarm', vmin=-1.0, vmax=1.0, aspect='auto')
    
    # Labels
    ax.set_xticks(np.arange(len(corr_df.columns)))
    ax.set_yticks(np.arange(len(corr_df.index)))
    ax.set_xticklabels(corr_df.columns)
    ax.set_yticklabels(corr_df.index)
    plt.xticks(rotation=30, ha='right')
    
    # Add values text
    for i in range(len(corr_df.index)):
        for j in range(len(corr_df.columns)):
            val = corr_df.iloc[i, j]
            text_color = "white" if abs(val) > 0.5 else "black"
            ax.text(j, i, f"{val:.2f}", ha="center", va="center", color=text_color, fontweight='semibold')
            
    ax.set_title("Correlation Heatmap (Graph Features vs Solver Metrics)", fontweight='bold', pad=15)
    fig.colorbar(im, label="Pearson Correlation Coefficient")
    plt.tight_layout()
    plt.savefig(os.path.join(args.output_dir, "pub_heatmap_correlations.png"), dpi=300)
    plt.close()
    
    print("Successfully generated all publication-quality figures in output directory.")

if __name__ == "__main__":
    main()
