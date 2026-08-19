/*
 * (lazy-make-configulation
 *   (task "hello.o" ((this-file))
 *     (string-append "gcc -c " (this-file))))
 */
#include <stdio.h>
void hello() { printf("hello\n"); }
