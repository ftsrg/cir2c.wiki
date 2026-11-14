// CWE mutant of the Agent InputMessage harness: CWE-416: reads the message buffer after the message is destroyed
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,  0x00, 0x01, 0x04, 0x00,  0x00, 0x00, 0x00, 0x00};
  uint8_t *b;
  { InputMessage msg(raw, sizeof raw); b = msg.get_buf(); }
  return b[0];
}
