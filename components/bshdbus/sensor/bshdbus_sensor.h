#pragma once

#include "../bshdbus.h"
#include "esphome/core/helpers.h"
#include "esphome/components/sensor/sensor.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace esphome::bshdbus {

class BSHDBusSubSensor;

class BSHDBusSensor final : public BSHDBusListener, public Component {
 public:
  void dump_config() override;
  /// Internal, for code generation: storage is a static array with room for all of them.
  void set_sensors(BSHDBusSubSensor **storage, std::initializer_list<BSHDBusSubSensor *> sensors) {
    this->sensors_ = fill_static_list(storage, sensors);
  }

 protected:
  ConstVector<BSHDBusSubSensor *> sensors_;
  void handle_message(const std::vector<uint8_t> &message) override;
};

class BSHDBusSubSensor final : public sensor::Sensor {
 public:
  void set_message_parser(message_parser_t parser) { this->message_parser_ = parser; };
  void parse_message(const std::vector<uint8_t> &message);

 protected:
  message_parser_t message_parser_{nullptr};
};

}  // namespace esphome::bshdbus
