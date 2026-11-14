// CWE mutant of the Agent InputMessage harness: control: read the payload into a buffer of the submessage length
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,  0x00, 0x01, 0x04, 0x00,  0x00, 0x00, 0x00, 0x00};
  InputMessage msg(raw, sizeof raw);
  uint8_t *out = new uint8_t[4];
  bool ok = msg.prepare_next_submessage() && msg.get_raw_payload(out, 4);
  delete[] out;
  return ok ? 0 : 1;
}
