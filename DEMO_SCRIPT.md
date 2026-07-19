# Project Demonstration Script (Thesis Viva Guide)

**Objective:** Walk the examiners through the application's features to demonstrate correctness, performance improvements, and architectural integrity in under 10 minutes.

---

## Part 1: Compiling & Launching (Time: 0:00 - 1:30)
1. **Show the Build Script**: Open the terminal in the workspace root and display `build.bat`.
   * *Speak:*
     > "Respected examiners, I will begin by rebuilding the application. The system compiles using CMake in a Release configuration, linking the core SSSP C++ library against our Qt 6 Widgets and Charts modules. I will run `.\build.bat` now."
2. **Execute build**: Rebuild the project in front of them. Point out that the build is clean and warnings-free.
3. **Launch GUI**: Run the GUI application.
   * *Speak:*
     > "The build is complete. I will launch the main desktop executable: `.\build\bin\Release\abfgrh_gui.exe`."

---

## Part 2: Active Graph Preparation (Time: 1:30 - 3:00)
1. **Navigate to Graph Generator**: Go to the **Graph Generator** sidebar tab.
2. **Generate Scale-Free Network**: Choose **Scale-Free (Barabási–Albert)**, set **Vertices** = `150`, **Edges** = `450`, and check **Allow Negative Weights** (no cycles yet).
3. **Click Generate**: Click the generate button and highlight the status bar at the bottom updating to: `Active Graph: 150 Nodes, 450 Edges (Scale-Free)`.
   * *Speak:*
     > "Before running any tests, we prepare our active network dataset. The application features a dynamic Graph Generator. Here I've generated a negative-weight scale-free topology with 150 vertices and 450 edges. The status bar immediately updates to track our active graph state."

---

## Part 3: Running Benchmarks (Time: 3:00 - 6:00)
1. **Navigate to Benchmark Page**: Click **Benchmark Suite** on the sidebar.
2. **Configure Solvers**: Check all solvers (Dijkstra, Bellman-Ford, SPFA, Adaptive Bellman-Ford) and set **Trials** = `30`.
3. **Run Benchmark**: Click **RUN AUTOMATED SUITE**.
4. **Point to Live Log Console**: Highlight the log outputs as they complete.
   * *Speak:*
     > "We will now run the SSSP benchmarking suite. I am selecting all four algorithms to execute 30 statistical trials. Notice the live log console displaying step-by-step progress. Since this graph has negative edge weights, the accuracy calculation will compare Dijkstra against our baseline correctness solver.
     >
     > As expected, the logs show Dijkstra completed with a correctness accuracy of around 40-50%, demonstrating why Dijkstra is incorrect on negative-weight graphs. Meanwhile, Bellman-Ford, SPFA, and our proposed Adaptive Bellman-Ford all completed with 100.0% accuracy."
5. **Show the Summary Panel**: Highlight the speedup metrics.
   * *Speak:*
     > "Look at the Summary Panel at the bottom. Our optimized Adaptive Bellman-Ford algorithm achieved a substantial speedup over standard Bellman-Ford, reducing the number of edge relaxation operations by over 90%. We also precomputed out-degree square roots and implemented a flat contiguous search buffer, which avoids heap allocations and yields faster thread CPU execution times."

---

## Part 4: Visual Charts & Automated Exports (Time: 6:00 - 7:30)
1. **Navigate to Charts**: Go to **Performance Charts**.
2. **Show the Charts**: Toggle the Light/Dark theme option.
   * *Speak:*
     > "The Performance Charts page updates dynamically to reflect these results, showing clear runtime and peak memory comparisons. 
     > Furthermore, upon benchmark completion, the suite automatically wrote the output spreadsheet `benchmark_results.csv`, data file `benchmark_results.json`, and raw logs `benchmark_log.txt` to the project root directory. Let me open the root folder to show you these exported files."
3. **Show the files in explorer/directory**: Point out that the files were generated instantly.

---

## Part 5: Correctness Tests Page (Time: 7:30 - 9:00)
1. **Navigate to Correctness Page**: Click **Correctness Tests** on the sidebar.
2. **Run Suite**: Click **RUN AUTOMATED CORRECTNESS SUITE**.
3. **Show PASS matrix**: Point to the PASS cells for all 6 test cases.
   * *Speak:*
     > "Lastly, I will navigate to the Correctness Tests page. This dedicated module verifies SSSP equivalence and negative cycle detection across 6 distinct topologies, including positive weights, negative weights, negative cycles, sparse, dense, and disconnected networks. 
     > 
     > The background worker thread has completed the assertions. All 6 tests report a green 'PASS' indicator, proving that Adaptive Bellman-Ford matches the exact mathematical correctness of Bellman-Ford under all scenarios, while cycle detection correctly aborts cyclic graphs instantly."

---

## Part 6: Q&A (Time: 9:00 - 10:00)
1. **Final Statement**: Close the application.
   * *Speak:*
     > "Respected examiners, this concludes the demonstration. The suite successfully integrates real algorithms, provides robust profiling measurements, and proves that our adaptive heuristics significantly improve performance without sacrificing correctness. I am ready to address any questions."
