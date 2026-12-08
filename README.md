# 500 × 500 matrix multiplication in C with MPI

Rank 0 generates two 500 × 500 integer matrices using a fixed seed and times the full product on its own. It then uses `MPI_Bcast` to share matrix B and `MPI_Scatterv` to divide the rows of matrix A. Each rank computes its assigned rows, and `MPI_Gatherv` places them in order in the result on rank 0. With two ranks, each computes 250 rows. If the rows do not divide evenly, the first ranks receive one extra row each.

Rank 0 compares all 250,000 entries and prints `Results match: True` when they agree. The MPI timing includes the broadcast, scatter, multiplication, and gather. The speedup is the single-process time divided by the MPI time.

## Build and run on Windows

Install the Microsoft MPI runtime (`msmpisetup.exe`) and SDK (`msmpisdk.msi`), then open a new PowerShell window in this folder. [Microsoft MPI downloads](https://www.microsoft.com/en-us/download/details.aspx?id=105289)

With 64-bit MinGW-w64 GCC on your `PATH`, build and run two MPI ranks on the same PC. `gcc -dumpmachine` should report `x86_64-w64-mingw32`. [Portable 64-bit GCC](https://github.com/skeeto/w64devkit/releases)

```powershell
$mpiInclude = $env:MSMPI_INC.TrimEnd('\')
$mpiLib = Join-Path $env:MSMPI_LIB64 'msmpi.lib'
gcc -std=c11 -O2 -Wall -Wextra -pedantic -I $mpiInclude matrix_mpi.c $mpiLib -o matrix_mpi.exe
& (Join-Path $env:MSMPI_BIN 'mpiexec.exe') -n 2 .\matrix_mpi.exe
```

With Visual Studio's C/C++ build tools, run the commands in **x64 Developer PowerShell for Visual Studio** and use this build command in place of `gcc`.

```powershell
cl /nologo /std:c11 /O2 /W4 /I $mpiInclude matrix_mpi.c $mpiLib
```

For two Windows PCs, put the executable in the same directory on both machines and use an MS-MPI setup with remote launching configured. Substitute the two computer names for `PC1` and `PC2` in the command below. [Microsoft's guide to launching on multiple hosts](https://learn.microsoft.com/en-us/message-passing-interface/microsoft-mpi-release-notes)

```powershell
& (Join-Path $env:MSMPI_BIN 'mpiexec.exe') -hosts 2 PC1 1 PC2 1 -wdir C:\MpiTests matrix_mpi.exe
```

## Build and run on Linux or macOS

With Open MPI or MPICH installed, run the following commands in this folder.

```sh
mpicc -std=c11 -O2 -Wall -Wextra -pedantic matrix_mpi.c -o matrix_mpi
mpiexec -n 2 ./matrix_mpi
```
