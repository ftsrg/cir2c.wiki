// CWE mutant of the Agent InputMessage harness: CWE-121/126: the length passed exceeds the stack buffer, the constructor's memcpy reads past it
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,  0x00, 0x01, 0x04, 0x00,  0x00, 0x00, 0x00, 0x00};
  InputMessage msg(raw, sizeof raw + 4);
  return msg.is_valid_xrce_message() ? 0 : 1;
}
