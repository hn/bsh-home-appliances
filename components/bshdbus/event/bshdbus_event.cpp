#include "bshdbus_event.h"
#include "esphome/core/log.h"

namespace esphome::bshdbus {

ESPHOME_LOG_TAG(TAG, "bshdbus.event");

void BSHDBusEvent::dump_config() {
  ESP_LOGCONFIG(TAG, "BSH D-Bus Event:");
  this->dump_filter_config(TAG);
  LOG_EVENT("  ", "Event", this);
}

void BSHDBusEvent::handle_message(const std::vector<uint8_t> &message) {
  if (this->message_parser_ == nullptr) {
    this->trigger(this->get_event_type(0));
    return;
  }
  const char *event_type = this->message_parser_(message);
  if (event_type != nullptr)
    this->trigger(event_type);
}

}  // namespace esphome::bshdbus
