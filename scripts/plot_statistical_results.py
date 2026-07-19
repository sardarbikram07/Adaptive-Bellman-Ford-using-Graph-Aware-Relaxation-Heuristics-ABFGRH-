import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import os
import argparse

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-dir", default=".", help="Directory to save figures")
    args = parser.parse_args()
    
    csv_path = "statistical_results.csv"
    if not os.path.exists(csv_path):
        print(f"Error: CSV file '{csv_path}' not found. Run the statistical runner first.")
        return
        
    df = pd.read_csv(csv_path)
    
    # Preprocess
    cols = ["mean_us", "median_us", "variance", "std_dev", "ci_lower", "ci_upper", "peak_mem_bytes"]
    for col in cols:
        df[col] = pd.to_numeric(df[col].astype(str).replace("N/A", np.nan).replace("nan", np.nan))
        
    df['margin_err'] = df['mean_us'] - df['ci_lower']
    
    # Global Plot Styling (Publication Quality)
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
    
    colors = {
        'Dijkstra': '#4E79A7',
        'Bellman-Ford': '#E15759',
        'SPFA': '#F28E2B',
        'Adaptive Bellman-Ford': '#59A14F'
    }
    
    # Filter for Large Graphs (where variance is most significant)
    large_df = df[df['size'] == 'large']
    categories = ['sparse', 'dense', 'scale_free', 'grid', 'road', 'neg_edge', 'neg_cycle']
    solvers = ['Dijkstra', 'Bellman-Ford', 'SPFA', 'Adaptive Bellman-Ford']
    
    fig, ax = plt.subplots(figsize=(10, 6))
    x = np.arange(len(categories))
    width = 0.2
    
    for idx, solver in enumerate(solvers):
        solver_df = large_df[large_df['solver'] == solver]
        # Align with categories order
        solver_df = solver_df.set_index('category').reindex(categories).reset_index()
        
        means = solver_df['mean_us']
        errs = solver_df['margin_err']
        
        ax.bar(x + (idx - 1.5) * width, means, width, yerr=errs, 
               color=colors[solver], label=solver, capsize=4, edgecolor='none', error_kw=dict(ecolor='black', lw=1.2, capthick=1.2))
        
    ax.set_yscale('log')
    ax.set_title("Large Graph Runtime Means with 95% Confidence Intervals", fontweight='bold', pad=15)
    ax.set_xticks(x)
    ax.set_xticklabels(categories)
    ax.set_xlabel("Graph Structural Category")
    ax.set_ylabel("Average Runtime (us, Log Scale)")
    ax.grid(True, axis='y')
    ax.legend(frameon=True, facecolor='white', framealpha=0.9, loc='upper left')
    plt.xticks(rotation=15, ha='right')
    plt.tight_layout()
    
    ci_img_path = os.path.join(args.output_dir, "pub_statistical_runtimes_ci.png")
    plt.savefig(ci_img_path, dpi=300)
    plt.close()
    
    print(f"Generated plot: {ci_img_path}")

if __name__ == "__main__":
    main()
