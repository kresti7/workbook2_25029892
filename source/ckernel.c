/* Simple C functions called from the kernel (Task 2). */

int sum_of_three(int a, int b, int c) { return a + b + c; }

int factorial(int n) {
    int r = 1;
    for (int i = 2; i <= n; i++) r *= i;
    return r;
}

int gcd(int a, int b) {
    while (b != 0) { int t = a % b; a = b; b = t; }
    return a;
}
