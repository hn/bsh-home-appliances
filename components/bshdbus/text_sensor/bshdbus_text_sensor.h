#pragma once

#include "../bshdbus.h"
#include "esphome/core/helpers.h"
#include "esphome/components/text_sensor/text_sensor.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace esphome::bshdbus {

class BSHDBusSubTextSensor;

class BSHDBusTextSensor final : public BSHDBusListener, public Component {
 public:
  void dump_config() override;
  /// Internal, for code generation: storage is a static array with room for all of them.
  void set_tsensors(BSHDBusSubTextSensor **storage, std::initializer_list<BSHDBusSubTextSensor *> tsensors) {
    this->tsensors_ = fill_static_list(storage, tsensors);
  }

 protected:
  ConstVector<BSHDBusSubTextSensor *> tsensors_;
  void handle_message(const std::vector<uint8_t> &message) override;
};

class BSHDBusSubTextSensor final : public text_sensor::TextSensor {
 public:
  void set_message_parser(textmessage_parser_t parser) { this->message_parser_ = parser; };
  void parse_message(const std::vector<uint8_t> &message);

 protected:
  textmessage_parser_t message_parser_{nullptr};
};

}  // namespace esphome::bshdbus
