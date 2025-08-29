# SSD FTL Simulator

This project is a C++ simulator for a Flash Translation Layer (FTL) within a Solid-State Drive (SSD). It implements a **hybrid log-block mapping scheme** to manage the mapping between logical and physical addresses. The simulation covers key FTL operations such as address translation, garbage collection, and wear-leveling to provide performance metrics.


---

## Key Features

* **FTL Read/Write Operations**: Handles host read and write requests by translating Logical Sector Addresses (LSA) to Physical Page Addresses (PPA).
* **Hybrid Log-Block Mapping**: To avoid slow overwrite operations, updated data is written to a separate **log block** instead of modifying the original data block. This improves write performance significantly.
* **Garbage Collection**: When log blocks run out of free space, a garbage collection process is triggered. It merges valid data from data blocks and log blocks into a new data block, reclaiming obsolete space.
    * **Switch Merge**: The most efficient merge policy, where the log block is simply swapped with the data block.
    * **Partial Merge**: Merges valid pages from the log block with the remaining valid pages in the original data block.
    * **Full Merge**: Copies all valid pages from both the data block and the log block into a new, clean block.
* **Wear Leveling**: A static wear-leveling mechanism (`swap_Block`) is implemented to distribute program/erase cycles evenly across all flash blocks, extending the SSD's lifespan.
* **Performance Simulation**: The simulator models NAND command timings and outputs detailed performance reports, including total execution time and the variance of block erase counts.

---

## How It Works

The simulator processes a workload from an input trace file (`trace_input.txt`).

1.  **Write Operation**: When a write command is issued, the FTL checks if the target location already contains data.
    * If it's a new write, the data is written sequentially to a data block.
    * If it's an update (overwrite), the original data is marked as invalid, and the new data is written to an associated **log block**. This avoids a costly erase-before-write operation.
2.  **Read Operation**: The FTL first checks if the requested logical page has been updated in a log block.
    * If the most recent data is in the log block, it's read from there.
    * Otherwise, it's read from the original data block.
3.  **Garbage Collection**: When the number of available free log blocks drops below a threshold, garbage collection is invoked. It selects a victim block (typically one with many invalid pages) and performs a merge operation to consolidate valid data. The old blocks are then erased, becoming free blocks.



---

## 🗂️ Project Structure

```
.
├── Makefile
├── build/
├── data/
│   ├── trace_input.txt   (Input)
│   ├── nand_storage.txt  (Temporary Input/Output)
│   ├── read_data.txt     (What result should be)
│   ├── result.txt        (Output)
│   ├── erase_count.txt   (Output)
│   └── wear-leveling.txt (Output)
├── main.cpp
├── ftl.cpp
├── address_translation.cpp
├── garbage_collection.cpp
├── nand_command.cpp
├── initialization.cpp
├── header.h
├── struct.h
├── ftl.h
├── address_translation.h
├── garbage_collection.h
├── nand_command.h
└── initialization.h
```

---

## How to Compile and Run

### 1. Compilation
Open your terminal in the project's root directory and run the `make` command.

```bash
make all
```
This will compile the source files and create an executable named `./build/fTL_Simulator`.

### 2. Execution
Run the simulator with the following command:
```bash
make test
```
The program will read `./data/trace_input.txt`, execute the commands, and generate output files in the `./data` directory.

---

## Output Files

After the simulation completes, the following files will be generated in the `data` directory:

* **`result.txt`**: Contains the data retrieved by the read operations, showing the output of the simulation.
* **`erase_count.txt`**: Lists the total erase count for each physical block in the NAND storage, useful for analyzing wear-leveling effectiveness.
* **`wear-leveling.txt`**: Provides a summary of performance metrics, including:
    * Total simulation running time.
    * The variance of the erase counts (a key wear-leveling metric).
    * Total counts of program, read, and erase NAND commands.

## Credits
Andrew Park, Nov. 2024