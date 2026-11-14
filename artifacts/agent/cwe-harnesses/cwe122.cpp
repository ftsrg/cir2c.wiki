// CWE mutant of the Agent InputMessage harness: CWE-122/787: get_raw_payload is told the buffer holds 4 bytes, it holds 2
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,  0x00, 0x01, 0x04, 0x00,  0x00, 0x00, 0x00, 0x00};
  InputMessage msg(raw, sizeof raw);
  uint8_t *out = new uint8_t[2];
  bool ok = msg.prepare_next_submessage() && msg.get_raw_payload(out, 4);
  delete[] out;
  return ok ? 0 : 1;
}
