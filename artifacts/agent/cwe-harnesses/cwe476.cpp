// CWE mutant of the Agent InputMessage harness: CWE-476: a null source buffer, the constructor's memcpy reads through it
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  InputMessage msg(nullptr, 12);
  return msg.is_valid_xrce_message() ? 0 : 1;
}
