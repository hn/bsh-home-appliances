#include "bshdbus_sensor.h"
#include "esphome/core/log.h"

namespace esphome::bshdbus {

ESPHOME_LOG_TAG(TAG, "bshdbus.sensor");

void BSHDBusSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "BSH D-Bus Sensor:");
  this->dump_filter_config(TAG);
  ESP_LOGCONFIG(TAG, "  Sensors:");
  for (BSHDBusSubSensor *sensor : this->sensors_) {
    LOG_SENSOR("  ", "-", sensor);
  }
}

void BSHDBusSensor::handle_message(const std::vector<uint8_t> &message) {
  for (BSHDBusSubSensor *sensor : this->sensors_)
    sensor->parse_message(message);
}

void BSHDBusSubSensor::parse_message(const std::vector<uint8_t> &message) {
  const optional<float> value = this->message_parser_(message);
  if (value.has_value())
    this->publish_state(*value);
}

}  // namespace esphome::bshdbus
