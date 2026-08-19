/*
 * (lazy-make-configulation
 *   (task "default-java" ("sample.class")
 *     "java sample")
 *   (task "sample.class" ((this-file))
 *     (string-append "javac " (this-file)))
 *   (task "clean-java" ()
 *     "rm -f *.class"))
 */
class sample {
  public static void main(String[] args) {
    System.out.println("hello world");
  }
}
