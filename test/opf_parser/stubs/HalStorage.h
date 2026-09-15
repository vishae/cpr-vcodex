#pragma once
// Host stub for the device's SdFat-backed storage layer. Backed by real files in
// a temp dir so ContentOpfParser's .items.bin round-trip behaves as on device.
#include <cstdint>
#include <cstdio>
#include <string>
class FsFile {
  FILE* f = nullptr;
 public:
  FsFile() = default;
  void assign(FILE* h) { f = h; }
  explicit operator bool() const { return f != nullptr; }
  size_t write(const void* b, size_t n) { return f ? fwrite(b, 1, n, f) : 0; }
  size_t read(void* b, size_t n) { return f ? fread(b, 1, n, f) : 0; }
  void seek(uint32_t off) { if (f) fseek(f, off, SEEK_SET); }
  long position() { return f ? ftell(f) : 0; }
  bool available() { if (!f) return false; int c = fgetc(f); if (c == EOF) return false; ungetc(c, f); return true; }
  void close() { if (f) { fclose(f); f = nullptr; } }
};
class StorageStub {
 public:
  bool openFileForWrite(const char*, const std::string& p, FsFile& out) {
    FILE* h = fopen(p.c_str(), "wb+"); if (!h) return false; out.assign(h); return true; }
  bool openFileForRead(const char*, const std::string& p, FsFile& out) {
    FILE* h = fopen(p.c_str(), "rb"); if (!h) return false; out.assign(h); return true; }
  bool exists(const char* p) { FILE* h = fopen(p, "rb"); if (!h) return false; fclose(h); return true; }
  void remove(const char* p) { ::remove(p); }
};
extern StorageStub Storage;
