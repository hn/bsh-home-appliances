#include "bshdbus_binary_sensor.h"
#include "esphome/core/log.h"

namespace esphome::bshdbus {

ESPHOME_LOG_TAG(TAG, "bshdbus.binary_sensor");

void BSHDBusBinarySensor::dump_config() {
  ESP_LOGCONFIG(TAG, "BSH D-Bus Binary Sensor:");
  this->dump_filter_config(TAG);
  ESP_LOGCONFIG(TAG, "  Binary Sensors:");
  for (BSHDBusSubBinarySensor *bsensor : this->bsensors_) {
    LOG_BINARY_SENSOR("  ", "-", bsensor);
  }
}

void BSHDBusBinarySensor::handle_message(const std::vector<uint8_t> &message) {
  for (BSHDBusSubBinarySensor *bsensor : this->bsensors_)
    bsensor->parse_message(message);
}

void BSHDBusSubBinarySensor::parse_message(const std::vector<uint8_t> &message) {
  const optional<bool> value = this->message_parser_(message);
  if (value.has_value())
    this->publish_state(*value);
}

}  // namespace esphome::bshdbus
