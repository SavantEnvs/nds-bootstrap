// INI half of the mayhem/test.sh driver (normal flags):
//   selftest_ini <in.ini> <out.ini> <section> <key> [<section> <key> ...]
// prints each fetched value as "section/key=value", then sets NEW/added=yes,
// flushes to out.ini (whose content test.sh diffs) and re-reads that key.
#include <easysave/ini.hpp>
#include <cstdio>

int main(int argc, char **argv) {
  if (argc < 3) return 2;
  easysave::ini ini(argv[1]);
  for (int i = 3; i + 1 < argc; i += 2)
    std::printf("%s/%s=%s\n", argv[i], argv[i + 1], ini.fetch(argv[i], argv[i + 1], "<none>").c_str());
  ini.set("NEW", "added", "yes");
  ini.update_filename(argv[2]);
  ini.flush();
  easysave::ini again(argv[2]);
  std::printf("reread NEW/added=%s\n", again.fetch("NEW", "added").c_str());
  return 0;
}
