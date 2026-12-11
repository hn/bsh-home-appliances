#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/core/optional.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/version.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#if ESPHOME_VERSION_CODE < VERSION_CODE(2026, 11, 0)
#error "BSHDBus component requires ESPHome >= 2026.11.0"
#endif

namespace esphome::bshdbus {

/* There seems to be no official min/max frame length; especially the max
   appears device-specific and covers the largest frame of all components.
   We assume the largest possible value for safety. */
static constexpr size_t BSHDBUS_MIN_CMDFRAME_LENGTH = 6;
static constexpr size_t BSHDBUS_MAX_CMDFRAME_LENGTH = 255;

/* Sensor lambdas return an optional: an empty one ("return {};") publishes nothing for this frame */
using message_parser_t = optional<float> (*)(const std::vector<uint8_t> &);
using binary_message_parser_t = optional<bool> (*)(const std::vector<uint8_t> &);
using textmessage_parser_t = optional<std::string> (*)(const std::vector<uint8_t> &);

/// Result of sending a frame: returned by send() when queueing, passed to the callback when done.
enum class SendResult : uint8_t {
  SEND_RESULT_OK,
  SEND_RESULT_QUEUE_FULL,
  SEND_RESULT_BUS_BUSY,
  SEND_RESULT_COLLISION,
  SEND_RESULT_NO_ACK,
  SEND_RESULT_REJECTED,
  SEND_RESULT_NOT_ENABLED,
};
const LogString *send_result_to_str(SendResult result);

/// Called once the outcome of a queued frame is known. Must not capture anything (plain function pointer).
using send_callback_t = void (*)(SendResult result, uint8_t dest, uint16_t command);
/// Internal, for SendAction: receives the result of a frame queued with send_from_action().
using send_notify_t = void (*)(void *context, uint8_t slot, uint8_t generation, SendResult result);

#ifdef USE_BSHDBUS_SEND
/* Shared by all queued frames; a frame of maximum length always fits. Code generation reserves it in static
   storage. */
static constexpr size_t BSHDBUS_TX_BUFFER_SIZE = 256;

/// Internal: one queued frame. Code generation reserves max_queue_length of them in static storage.
struct TxEntry {
  send_callback_t callback;  // send()
  send_notify_t notify;      // send_from_action(), with context, slot and generation
  void *context;
  uint8_t frame_len;  // LL to CRC; the frames lie back to back in the send buffer
  uint8_t max_retries;
  uint8_t slot;
  uint8_t generation;
};
#endif

class BSHDBus;

/// Internal, for code generation of the sensor platforms: fills storage, a static array with room for all
/// entries, and returns a view on it.
template<typename T> ConstVector<T *> fill_static_list(T **storage, std::initializer_list<T *> entries) {
  size_t i = 0;
  for (T *entry : entries)
    storage[i++] = entry;
  return ConstVector<T *>(storage, entries.size());
}

class BSHDBusListener {
 public:
  void set_dest(uint8_t dest) { this->dest_ = dest; }
  void set_command(uint16_t command) { this->command_ = command; }

  void on_message(uint8_t dest, uint16_t command, const std::vector<uint8_t> &message, bool echo);
  void dump_filter_config(const char *tag) const;

 protected:
  uint8_t dest_{0};
  bool skip_echo_{false};  // ignore the echo of frames this node sends; fills the padding after dest_
  uint16_t command_{0};

  virtual void handle_message(const std::vector<uint8_t> &message) = 0;
};

class BSHDBus final : public uart::UARTDevice, public Component {
 public:
  void setup() override;
  void dump_config() override;
  void loop() override;

#ifdef BSHDBUS_MAX_LISTENERS
  void register_listener(BSHDBusListener *listener) { this->listeners_.push_back(listener); }
#endif
  template<typename F> void add_on_frame_callback(F &&frame_callback) {
    this->frame_callbacks_.add(std::forward<F>(frame_callback));
  }

  /// Queue a frame for sending; LL and CRC are added. The return value only covers queueing,
  /// the callback (if any, and only if queueing succeeded) receives the final result.
  SendResult send(uint8_t dest, uint16_t command, std::initializer_list<uint8_t> data = {}, uint8_t max_retries = 0,
                  send_callback_t callback = nullptr) {
    return this->send(dest, command, data.begin(), data.size(), max_retries, callback);
  }
  /// Same, with data in RAM; the data is copied before this returns.
  SendResult send(uint8_t dest, uint16_t command, const uint8_t *data, size_t len, uint8_t max_retries = 0,
                  send_callback_t callback = nullptr);
  /// Internal, for SendAction: like send(), but data may be in flash (PROGMEM) and the result goes to notify.
  SendResult send_from_action(uint8_t dest, uint16_t command, const uint8_t *data, size_t len, uint8_t max_retries,
                              send_notify_t notify, void *context, uint8_t slot, uint8_t generation);
  /// Internal, for SendAction: logs a frame that is not queued because the queue is full.
  void log_queue_full(uint8_t dest, uint16_t command) const;

#ifdef USE_BSHDBUS_SEND
  /// Internal, for code generation: the send buffer (BSHDBUS_TX_BUFFER_SIZE bytes) and the queue.
  void set_tx_storage(uint8_t *buf, TxEntry *queue, uint8_t max_queue_length) {
    this->tx_buf_ = buf;
    this->tx_queue_ = queue;
    this->max_queue_length_ = max_queue_length;
  }
  void set_node_id(uint8_t node_id) { this->node_id_ = node_id; }
#endif

 protected:
  std::array<uint8_t, BSHDBUS_MAX_CMDFRAME_LENGTH> rx_buffer_;  // received bytes not parsed yet
  std::vector<uint8_t> frame_;                                  // the frame being delivered
  std::vector<uint8_t> message_;
  uint32_t last_rx_{0};
  uint8_t last_dest_{0};
  uint8_t rx_len_{0};       // number of bytes in rx_buffer_
  uint8_t rx_searched_{0};  // while searching: length of rx_buffer_ already checked for frames
  bool expect_ack_{false};
  bool rx_searching_{false};  // a byte was skipped, the start of the next frame is unknown
#ifdef BSHDBUS_MAX_LISTENERS
  StaticVector<BSHDBusListener *, BSHDBUS_MAX_LISTENERS> listeners_{};
#endif
  LazyCallbackManager<void(const std::vector<uint8_t> &, uint8_t, uint16_t, const std::vector<uint8_t> &, bool)>
      frame_callbacks_{};

  void parse_rx_(bool flush);
  void dispatch_message_(uint8_t dest, uint16_t command, const std::vector<uint8_t> &message, bool echo);

#ifdef USE_BSHDBUS_SEND
  enum class TxState : uint8_t {
    TX_STATE_IDLE,       // nothing on the bus; the head of the queue (if any) waits for a quiet bus
    TX_STATE_WAIT_ECHO,  // frame written, waiting to read it back
    TX_STATE_WAIT_ACK,   // echo matched (unicast), waiting for the ACK byte
  };
  SendResult enqueue_(uint8_t dest, uint16_t command, const uint8_t *data, size_t len, bool progmem, TxEntry entry);
  bool sending_allowed_(bool log);
  void process_tx_(uint32_t now, bool received);
  void start_attempt_(uint32_t now);
  bool on_tx_frame_();
  void on_tx_ack_(bool valid);
  void on_tx_collision_(const LogString *reason, bool no_echo = false);
  void next_attempt_();
  void finish_tx_(SendResult result);
  TxEntry &tx_head_entry_() { return this->tx_queue_[this->tx_head_]; }

  uint8_t *tx_buf_{nullptr};    // nullptr: this bus cannot send
  TxEntry *tx_queue_{nullptr};  // max_queue_length_ entries, used as a ring
  HighFrequencyLoopRequester high_freq_;
  uint32_t byte_time_us_{1042};
  uint32_t tx_head_since_{0};  // when the head of the queue became the head
  uint32_t tx_quiet_ms_{0};    // bus quiet time needed before the next attempt
  uint32_t tx_sent_at_{0};
  uint32_t tx_echo_timeout_{0};
  uint16_t tx_buf_used_{0};
  uint8_t max_queue_length_{0};  // set by set_tx_storage()
  uint8_t node_id_{0};           // 0: none
  uint8_t tx_head_{0};
  uint8_t tx_count_{0};
  uint8_t tx_collisions_{0};
  uint8_t tx_retries_{0};
  TxState tx_state_{TxState::TX_STATE_IDLE};
  SendResult tx_last_error_{SendResult::SEND_RESULT_BUS_BUSY};
  bool tx_enabled_{false};  // set up with a send buffer
  bool tx_no_echo_{false};  // the last collision was a missing echo
#endif
};

}  // namespace esphome::bshdbus
