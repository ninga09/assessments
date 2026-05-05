#include <stdio.h>
#include <stdlib.h>

long pthFactor(long n, long p) {
    long long nn = (long long)n;
    long long pp = (long long)p;
    long long count = 0;
    long long i;
    
    // First pass: look for factors from 1 up to sqrt(n)
    for (i = 1; i * i <= nn; i++) {
        if (nn % i == 0) {
            count++;
            if (count == pp) {
                return (long)i;
            }
        }
    }
    
    // Adjust i to be the last visited factor
    i--;
    if (i * i == nn) {
        // If nn is a perfect square, we shouldn't count its square root twice
        i--;
    }
    
    // Second pass: look for corresponding factors > sqrt(n)
    for (; i >= 1; i--) {
        if (nn % i == 0) {
            count++;
            if (count == pp) {
                return (long)(nn / i);
            }
        }
    }
    
    // If n has fewer than p factors
    return 0;
}

// Optional: Main function for local testing
int main() {
    long n_test = 10;
    long p_test = 3;
    printf("Input: n = %ld, p = %ld\n", n_test, p_test);
    printf("Output: %ld\n", pthFactor(n_test, p_test)); 
    // Expected: 5
    return 0;
}
