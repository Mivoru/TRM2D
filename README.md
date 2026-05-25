# TRM2D

TRM2D is a C++ simulation program designed for modeling reactive transport and diffusion in porous media. This tool has been extended to handle problems involving **variable porosity** and integrates the **PhreeqcRM** geochemical module for advanced chemical reaction modeling.

## Program Architecture

The program is logically divided into several key modules that handle different phases of the computation. The source code reflects this structure:

- **Main Flow (`trm_main.cpp`, `trm.cpp`, `trm_module.cpp`)**: Controls the overall execution, manages simulation time steps, and handles the integration of all submodules.
- **Input & Output (`trm_inout.cpp`)**: Responsible for loading parameters and geometry from input XML files (using the integrated `TinyXML-2` library) and writing simulation results.
- **Transport Module (`trm_trans.cpp`)**: Solves the physical transport of solutes in space (1D or 2D diffusion).
- **Reaction Module (`trm_react.cpp`)**: Serves as an interface to communicate with the PhreeqcRM module. It handles data transfer and triggers the computation of geochemical reactions.

## Simulation Flow (How It Works)

The computational cycle of the program can be summarized in three main phases:

1. **Initialization:**
   - The program reads a specified XML file (e.g., `TRMexample.xml`) to retrieve grid parameters, boundary conditions, initial concentrations, and rock properties.
   - The PhreeqcRM module is initialized, and the thermodynamic database (e.g., `phreeqc.dat`) is loaded.

2. **Main Computational Loop (Time-stepping):**
   The simulation advances in defined time steps (using an operator splitting approach). In each step, the following occurs:
   - **Transport Step:** The program calculates the change in concentrations across space due to diffusion (solving systems of linear equations using external BLAS/LAPACK libraries).
   - **Reaction Step:** The newly calculated concentrations are sent to PhreeqcRM, which computes the chemical reactions occurring at each node (mineral precipitation and dissolution, etc.).
   - **Porosity Update:** If minerals dissolve or precipitate, the program adjusts the local porosity accordingly for the next transport step.

3. **Output Generation:**
   - The program periodically saves concentration and porosity data into the `out/` and `plots/` directories, allowing the simulation progress to be visualized and analyzed.

