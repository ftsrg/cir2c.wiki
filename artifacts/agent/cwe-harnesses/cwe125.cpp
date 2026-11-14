// CWE mutant of the Agent InputMessage harness: CWE-125: get_raw_header copies 8 bytes of a 4-byte message (session id < 128)
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[4] = {0x01, 0x00, 0x00, 0x00};
  InputMessage msg(raw, sizeof raw);
  std::array<uint8_t, 8> h;
  return msg.get_raw_header(h);
}
