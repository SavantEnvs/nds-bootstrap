// Fuzz libeasysave's INI parser (retail/arm9/libeasysave), which nds-bootstrap
// uses to read sd:/_nds/nds-bootstrap.ini (conf_sd.cpp). The library is
// file-path based, so the input is written to a private temp file, parsed
// (constructor -> refresh()), queried for the keys conf_sd.cpp reads, edited
// with set() and written back with flush() to a second temp file, which is
// then re-parsed.
#include <easysave/ini.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

static std::string tmp_path(const char *tag) {
  const char *d = getenv("TMPDIR");
  std::string p = std::string(d && *d ? d : "/tmp") + "/fuzz_ini_" + tag + "_XXXXXX";
  int fd = mkstemp(&p[0]);
  if (fd < 0) abort();
  close(fd);
  return p;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  static std::string in = tmp_path("in"), out = tmp_path("out");
  FILE *f = fopen(in.c_str(), "wb");
  if (!f) abort();
  fwrite(data, 1, size, f);
  fclose(f);

  easysave::ini ini(in);
  static const char *keys[] = {"NDS_PATH", "SAV_PATH", "DEBUG", "B4DS_MODE", "LANGUAGE", "CARD_READ_DMA"};
  for (const char *k : keys) ini.fetch("NDS-BOOTSTRAP", k, "0");
  // A section/key pair named by the input itself: the first line, split at '/'.
  std::string first(reinterpret_cast<const char *>(data), size);
  first = first.substr(0, first.find('\n'));
  size_t slash = first.find('/');
  std::string sec = first.substr(0, slash), key = slash == std::string::npos ? "" : first.substr(slash + 1);
  ini.fetch(sec, key);
  ini.set("NDS-BOOTSTRAP", "NDS_PATH", "sd:/x.nds");
  ini.set(sec, key, "1");
  ini.update_filename(out);
  ini.flush();
  easysave::ini again(out);
  again.fetch("NDS-BOOTSTRAP", "NDS_PATH");
  return 0;
}
