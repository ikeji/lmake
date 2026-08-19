/*
 * (lazy-make-configulation
 *   (task "sample" ((this-file))
 *     (string-append "gcc -o " (this-target) " " (this-file)))
 *   (task "clean" ()
 *     "rm -f sample"))
 */

#include <stdio.h>

int main() {
  puts("Hello world!");
}
