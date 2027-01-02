#pragma once
// The module's end of docs/hardware/module-protocol.md. Plain C++ without ESPHome, so it can be tested on a computer.
#include <cstddef>
#include <cstdint>

namespace esphome::lumio_link {

static constexpr uint8_t VERSION = 1, ACK_REQ = 1, ACK = 2, NAK = 4;
static constexpr size_t MAX_PAYLOAD = 240, MAX_WIRE = 249, BUFFER = 256;
static constexpr uint8_t CH_CONTROL = 0, CH_FIRMWARE = 6, CH_THINGS = 7, CH_PLAN = 8, CHANNELS = 9;

uint16_t crc16(const uint8_t *data, size_t length);
/// Returns the number of bytes written to wire, which has room for MAX_WIRE.
size_t encode(uint8_t chan, uint8_t flags, uint8_t seq, const uint8_t *payload, size_t length, uint8_t *wire);

struct Frame {
  uint8_t chan, flags, seq;
  const uint8_t *payload;
  size_t length;
};

class Decoder {
 public:
  /// true when byte ended a frame; out points into this decoder until the next feed().
  bool feed(uint8_t byte, Frame &out);
  uint32_t bad{0};

 protected:
  uint8_t held_[BUFFER];
  size_t size_{0};
  bool too_long_{false};
};

/// Says nothing until it has been greeted, answers, and falls silent again when the panel does.
class Wire {
 public:
  class Host {
   public:
    virtual void write(const uint8_t *data, size_t length) = 0;
    /// A frame that asks for an answer. 0: done; otherwise why not. The answer goes out when this returns.
    virtual uint8_t take(uint8_t chan, const uint8_t *payload, size_t length) = 0;
    /// The panel greeted: it knows nothing yet.
    virtual void greeted() = 0;
    /// The frame of send() arrived, or it did not after four tries.
    virtual void sent(bool arrived) = 0;
  };
  Wire(Host *host, uint8_t hardware, const uint8_t (&firmware)[3], uint16_t channels)
      : host_(host), hardware_(hardware), firmware_{firmware[0], firmware[1], firmware[2]}, channels_(channels) {}

  void feed(uint8_t byte, uint32_t now);
  /// Repeats what was not confirmed and notices silence.
  void tick(uint32_t now);
  /// One frame at a time: false while the last one is on its way or nobody listens.
  bool send(uint8_t chan, const uint8_t *payload, size_t length, uint32_t now);
  bool open() const { return this->open_; }
  bool busy() const { return this->flying_ != 0; }
  uint32_t bad() const { return this->decoder_.bad; }

 protected:
  void put_(uint8_t chan, uint8_t flags, uint8_t seq, const uint8_t *payload, size_t length);
  void control_(const Frame &frame, uint32_t now);
  void close_();

  Host *host_;
  uint8_t hardware_;
  uint8_t firmware_[3];
  uint16_t channels_;
  Decoder decoder_;
  bool open_{false};
  uint32_t heard_at_{0};
  int16_t last_[CHANNELS]{-1, -1, -1, -1, -1, -1, -1, -1, -1};
  uint8_t last_error_[CHANNELS]{};
  uint8_t next_[CHANNELS]{};
  uint8_t flying_{0};  // how often it was sent, 0: nothing on its way
  uint8_t flying_chan_{0}, flying_seq_{0};
  uint32_t flying_at_{0};
  size_t flying_length_{0};
  uint8_t flying_payload_[MAX_PAYLOAD];
};

}  // namespace esphome::lumio_link
