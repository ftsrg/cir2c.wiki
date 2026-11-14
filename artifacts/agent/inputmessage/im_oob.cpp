// Mutant: the length passed is 4 bytes more than the buffer, so the copy reads past it.
#include <uxr/agent/message/InputMessage.hpp>
int main() {
  uint8_t raw[12] = {0x81, 0x00, 0x00, 0x00,   // session 0x81 (no client key), stream 0, seq 0
                     0x00, 0x01, 0x04, 0x00,   // submessage CREATE_CLIENT, flags 1, length 4
                     0x00, 0x00, 0x00, 0x00};
  eprosima::uxr::InputMessage msg(raw, sizeof raw + 4);
  return msg.is_valid_xrce_message() ? 0 : 1;
}
