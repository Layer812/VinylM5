// Small ESP32-safe subset required by the upstream mdx_timer.c.
#include "tools.h"
int gcd(int a, int b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b) { int t = a % b; a = b; b = t; }
    return a ? a : 1;
}
