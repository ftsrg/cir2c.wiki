// CWE mutant of the Agent InputMessage harness: CWE-415: frees the message buffer, then the destructor frees it again
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,  0x00, 0x01, 0x04, 0x00,  0x00, 0x00, 0x00, 0x00};
  InputMessage msg(raw, sizeof raw);
  delete[] msg.get_buf();
  return 0;
}
