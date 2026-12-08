#include <mpi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MATRIX_SIZE = 500, MATRIX_ELEMENTS = MATRIX_SIZE * MATRIX_SIZE };

static int *allocate_elements(int count)
{
    /* A rank with zero rows still needs a valid buffer for MPI. */
    size_t elements = count > 0 ? (size_t)count : 1;
    int *buffer = malloc(elements * sizeof *buffer);
    if (buffer == NULL) {
        fprintf(stderr, "Could not allocate matrix storage.\n");
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        exit(EXIT_FAILURE);
    }
    return buffer;
}

static void fill_matrix(int *matrix, uint32_t *state)
{
    for (int i = 0; i < MATRIX_ELEMENTS; ++i) {
        *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
        matrix[i] = (int)((*state >> 16) % 10);
    }
}

static void multiply_rows(const int *a, const int *b, int rows, int *result)
{
    for (int row = 0; row < rows; ++row) {
        const int *a_row = a + row * MATRIX_SIZE;
        int *result_row = result + row * MATRIX_SIZE;
        memset(result_row, 0, MATRIX_SIZE * sizeof *result_row);
        for (int k = 0; k < MATRIX_SIZE; ++k) {
            int value = a_row[k];
            const int *b_row = b + k * MATRIX_SIZE;
            for (int col = 0; col < MATRIX_SIZE; ++col) {
                result_row[col] += value * b_row[col];
            }
        }
    }
}

static int rows_for_rank(int rank, int rank_count)
{
    return MATRIX_SIZE / rank_count + (rank < MATRIX_SIZE % rank_count);
}

int main(int argc, char **argv)
{
    int rank, rank_count;
    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "Could not start MPI.\n");
        return EXIT_FAILURE;
    }
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &rank_count);

    int local_rows = rows_for_rank(rank, rank_count);
    int local_count = local_rows * MATRIX_SIZE;
    int *b = allocate_elements(MATRIX_ELEMENTS);
    int *local_a = allocate_elements(local_count);
    int *local_result = allocate_elements(local_count);

    int *a = NULL, *reference = NULL, *result = NULL;
    int *counts = NULL, *offsets = NULL;
    double single_time = 0.0;

    if (rank == 0) {
        a = allocate_elements(MATRIX_ELEMENTS);
        reference = allocate_elements(MATRIX_ELEMENTS);
        result = allocate_elements(MATRIX_ELEMENTS);
        counts = allocate_elements(rank_count);
        offsets = allocate_elements(rank_count);

        int offset = 0;
        for (int i = 0; i < rank_count; ++i) {
            counts[i] = rows_for_rank(i, rank_count) * MATRIX_SIZE;
            offsets[i] = offset;
            offset += counts[i];
        }

        uint32_t seed = 42;
        fill_matrix(a, &seed);
        fill_matrix(b, &seed);

        double start = MPI_Wtime();
        multiply_rows(a, b, MATRIX_SIZE, reference);
        single_time = MPI_Wtime() - start;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();
    MPI_Bcast(b, MATRIX_ELEMENTS, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatterv(a, counts, offsets, MPI_INT,
                 local_a, local_count, MPI_INT, 0, MPI_COMM_WORLD);
    multiply_rows(local_a, b, local_rows, local_result);
    MPI_Gatherv(local_result, local_count, MPI_INT,
                result, counts, offsets, MPI_INT, 0, MPI_COMM_WORLD);

    int matches = 1;
    if (rank == 0) {
        double parallel_time = MPI_Wtime() - start;
        for (int i = 0; i < MATRIX_ELEMENTS; ++i) {
            if (reference[i] != result[i]) {
                fprintf(stderr, "Mismatch at row %d, column %d: expected %d, got %d\n",
                        i / MATRIX_SIZE, i % MATRIX_SIZE, reference[i], result[i]);
                matches = 0;
                break;
            }
        }

        printf("Matrix size             : %d x %d\n", MATRIX_SIZE, MATRIX_SIZE);
        printf("MPI processes           : %d\n", rank_count);
        printf("Results match           : %s\n", matches ? "True" : "False");
        printf("Single-process time     : %.3f ms\n", single_time * 1000);
        printf("MPI time                : %.3f ms\n", parallel_time * 1000);
        if (parallel_time > 0.0) {
            printf("Speedup (single / MPI)  : %.2fx\n", single_time / parallel_time);
        }
    }
    MPI_Bcast(&matches, 1, MPI_INT, 0, MPI_COMM_WORLD);

    free(offsets);
    free(counts);
    free(result);
    free(reference);
    free(a);
    free(local_result);
    free(local_a);
    free(b);

    MPI_Finalize();
    return matches ? EXIT_SUCCESS : EXIT_FAILURE;
}
