/* Minimal AMGX driver: read system (-m), solve (-c config), write solution x
 * to a plain text file (-o), one value per line. Used to compare AMGX's
 * solution against UAAMGPCG's own PCG solution on the same linear system. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "amgx_c.h"

static int findIdx(const char** argv, int argc, const char* p) {
    for (int i = 0; i < argc; i++)
        if (strncmp(argv[i], p, 100) == 0) return i;
    return -1;
}

int main(int argc, const char** argv) {
    int mi = findIdx(argv, argc, "-m");
    int ci = findIdx(argv, argc, "-c");
    int oi = findIdx(argv, argc, "-o");
    if (mi < 0 || ci < 0 || oi < 0) {
        printf("Usage: amgx_solve -m system.mtx -c config.json -o sol.txt\n");
        return 1;
    }

    AMGX_initialize();
    AMGX_config_handle cfg;
    AMGX_config_create_from_file(&cfg, argv[ci + 1]);
    AMGX_resources_handle rsrc;
    AMGX_resources_create_simple(&rsrc, cfg);

    AMGX_Mode mode = AMGX_mode_dDDI;
    AMGX_matrix_handle A;
    AMGX_vector_handle x, b;
    AMGX_solver_handle solver;
    AMGX_matrix_create(&A, rsrc, mode);
    AMGX_vector_create(&x, rsrc, mode);
    AMGX_vector_create(&b, rsrc, mode);
    AMGX_solver_create(&solver, rsrc, mode, cfg);

    AMGX_read_system(A, b, x, argv[mi + 1]);
    int n, bx, by;
    AMGX_matrix_get_size(A, &n, &bx, &by);
    int sol_size, sol_bsize;
    AMGX_vector_get_size(x, &sol_size, &sol_bsize);
    if (sol_size == 0 || sol_bsize == 0)
        AMGX_vector_set_zero(x, n, bx);

    AMGX_solver_setup(solver, A);
    AMGX_solver_solve(solver, b, x);

    AMGX_SOLVE_STATUS status;
    AMGX_solver_get_status(solver, &status);
    printf("solve status = %d (0=success)\n", (int)status);

    double* xh = (double*)malloc((size_t)n * bx * sizeof(double));
    AMGX_vector_download(x, xh);
    FILE* f = fopen(argv[oi + 1], "w");
    for (int i = 0; i < n * bx; i++) fprintf(f, "%.17e\n", xh[i]);
    fclose(f);
    printf("wrote %d solution values to %s\n", n * bx, argv[oi + 1]);
    free(xh);

    AMGX_solver_destroy(solver);
    AMGX_vector_destroy(x);
    AMGX_vector_destroy(b);
    AMGX_matrix_destroy(A);
    AMGX_resources_destroy(rsrc);
    AMGX_config_destroy(cfg);
    AMGX_finalize();
    return 0;
}
