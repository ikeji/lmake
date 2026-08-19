/*
 * (lazy-make-configulation
 *   (task "main.o" ((this-file))
 *     (string-append "gcc -c " (this-file)))
 *   (task "default" ("hello.o" "main.o")
 *     "gcc -o app hello.o main.o"
 *     "./app"))
 */
extern void hello();
int main() { hello(); return 0; }
