// CWE mutant of the Agent InputMessage harness: CWE-401: the message is allocated and never deleted
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
static bool parse(uint8_t *raw, size_t len) {
  InputMessage *msg = new InputMessage(raw, len);
  return msg->is_valid_xrce_message();
}
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,  0x00, 0x01, 0x04, 0x00,  0x00, 0x00, 0x00, 0x00};
  return parse(raw, sizeof raw) ? 0 : 1;
}
