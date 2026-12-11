#pragma once

#include "../bshdbus.h"
#include "esphome/core/helpers.h"
#include "esphome/components/binary_sensor/binary_sensor.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace esphome::bshdbus {

class BSHDBusSubBinarySensor;

class BSHDBusBinarySensor final : public BSHDBusListener, public Component {
 public:
  void dump_config() override;
  /// Internal, for code generation: storage is a static array with room for all of them.
  void set_bsensors(BSHDBusSubBinarySensor **storage, std::initializer_list<BSHDBusSubBinarySensor *> bsensors) {
    this->bsensors_ = fill_static_list(storage, bsensors);
  }

 protected:
  ConstVector<BSHDBusSubBinarySensor *> bsensors_;
  void handle_message(const std::vector<uint8_t> &message) override;
};

class BSHDBusSubBinarySensor final : public binary_sensor::BinarySensor {
 public:
  void set_message_parser(binary_message_parser_t parser) { this->message_parser_ = parser; };
  void parse_message(const std::vector<uint8_t> &message);

 protected:
  binary_message_parser_t message_parser_{nullptr};
};

}  // namespace esphome::bshdbus
