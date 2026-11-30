// dot_c.c
 
void dot_c(int n, double *A, double *B, double *sdot)
{
    double sum = 0.0;
    int i;

    for (i = 0; i < n; i++)
        sum += A[i] * B[i];

    *sdot = sum;
}
