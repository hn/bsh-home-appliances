#pragma once

#include "../bshdbus.h"
#include "esphome/components/event/event.h"

#include <cstdint>
#include <vector>

namespace esphome::bshdbus {

/* Returns the event type to trigger, or nullptr ("return {};") for none. The name must stay valid after
 * the lambda returns: return a string literal, never c_str() of a local string. */
using event_parser_t = const char *(*)(const std::vector<uint8_t> &);

class BSHDBusEvent final : public event::Event, public BSHDBusListener, public Component {
 public:
  /* Sending a frame is no event on the bus: its echo (one per attempt) must not trigger */
  BSHDBusEvent() { this->skip_echo_ = true; }
  void dump_config() override;
  void set_message_parser(event_parser_t parser) { this->message_parser_ = parser; };

 protected:
  /* Without a parser, every frame triggers the first event type */
  event_parser_t message_parser_{nullptr};
  void handle_message(const std::vector<uint8_t> &message) override;
};

}  // namespace esphome::bshdbus
