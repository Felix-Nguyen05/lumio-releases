#include "lumio_wire.h"
#include <cstring>

namespace esphome::lumio_link {

static constexpr uint8_t HELLO = 1, HELLO_OK = 2, PING = 3, PONG = 4, RELEASE = 5, ERROR = 0x7F;
static constexpr uint8_t UNKNOWN_CHANNEL = 1;
static constexpr uint32_t SILENCE = 15000, ACK_WAIT = 200;
static constexpr uint8_t TRIES = 4;

uint16_t crc16(const uint8_t *data, size_t length) {
  uint16_t crc = 0xFFFF;
  while (length--) {
    crc ^= static_cast<uint16_t>(*data++) << 8;
    for (uint8_t bit = 0; bit < 8; bit++)
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
  }
  return crc;
}

size_t encode(uint8_t chan, uint8_t flags, uint8_t seq, const uint8_t *payload, size_t length, uint8_t *wire) {
  uint8_t body[MAX_PAYLOAD + 6] = {VERSION, chan, flags, seq};
  if (length > MAX_PAYLOAD)
    return 0;
  if (length)
    memcpy(body + 4, payload, length);
  const uint16_t crc = crc16(body, length + 4);
  body[length + 4] = crc >> 8;
  body[length + 5] = crc & 0xFF;
  size_t code = 1, at = 2;
  wire[0] = 0;
  for (size_t i = 0; i < length + 6; i++) {
    if (body[i] == 0) {
      wire[code] = at - code;
      code = at++;
    } else {
      wire[at++] = body[i];
    }
  }
  wire[code] = at - code;
  wire[at++] = 0;
  return at;
}

bool Decoder::feed(uint8_t byte, Frame &out) {
  if (byte != 0) {
    if (this->size_ < BUFFER) {
      this->held_[this->size_++] = byte;
    } else {
      this->too_long_ = true;
    }
    return false;
  }
  const size_t length = this->size_;
  const bool lost = this->too_long_;
  this->size_ = 0;
  this->too_long_ = false;
  if (length == 0)
    return false;
  // In place: what comes out is never longer than what went in.
  uint8_t *body = this->held_;
  size_t n = 0, at = 0;
  bool good = !lost;
  while (good && at < length) {
    const size_t code = body[at++];
    if (at + code - 1 > length) {
      good = false;
      break;
    }
    for (size_t k = 1; k < code; k++)
      body[n++] = body[at++];
    if (code < 0xFF && at < length)
      body[n++] = 0;
  }
  if (!good || n < 6 || n > MAX_PAYLOAD + 6 || body[0] != VERSION ||
      crc16(body, n - 2) != (static_cast<uint16_t>(body[n - 2]) << 8 | body[n - 1])) {
    this->bad++;
    return false;
  }
  out = {body[1], body[2], body[3], body + 4, n - 6};
  return true;
}

void Wire::put_(uint8_t chan, uint8_t flags, uint8_t seq, const uint8_t *payload, size_t length) {
  uint8_t wire[MAX_WIRE];
  this->host_->write(wire, encode(chan, flags, seq, payload, length, wire));
}

void Wire::close_() {
  this->open_ = false;
  this->flying_ = 0;
}

void Wire::feed(uint8_t byte, uint32_t now) {
  Frame frame;
  if (!this->decoder_.feed(byte, frame))
    return;
  if (frame.chan == CH_CONTROL) {
    this->control_(frame, now);
    return;
  }
  if (!this->open_)
    return;
  this->heard_at_ = now;
  if (frame.flags & (ACK | NAK)) {
    if (this->flying_ && frame.chan == this->flying_chan_ && frame.seq == this->flying_seq_) {
      this->flying_ = 0;
      this->host_->sent(true);
    }
    return;
  }
  if (frame.chan >= CHANNELS || !(this->channels_ & 1 << frame.chan)) {
    const uint8_t error[] = {ERROR, UNKNOWN_CHANNEL, frame.seq};
    this->put_(CH_CONTROL, 0, this->next_[CH_CONTROL]++, error, sizeof(error));
    return;
  }
  const uint8_t chan = frame.chan, seq = frame.seq;
  uint8_t error = this->last_error_[chan];
  if (this->last_[chan] != seq) {
    error = this->host_->take(chan, frame.payload, frame.length);
    this->last_[chan] = seq;
    this->last_error_[chan] = error;
  }
  if (frame.flags & ACK_REQ)
    this->put_(chan, error ? NAK : ACK, seq, &error, error ? 1 : 0);
}

void Wire::control_(const Frame &frame, uint32_t now) {
  if (frame.length == 0)
    return;
  const uint8_t *p = frame.payload;
  if (p[0] == HELLO && frame.length >= 3) {
    // Always, also when the number is the one heard last: the app may just have been started anew.
    this->close_();
    const bool ours = p[1] <= VERSION && p[2] >= VERSION;
    const uint8_t hello[] = {HELLO_OK, VERSION, this->hardware_, this->firmware_[0], this->firmware_[1], this->firmware_[2],
                             static_cast<uint8_t>(this->channels_ >> 8), static_cast<uint8_t>(this->channels_ & 0xFF),
                             static_cast<uint8_t>(MAX_PAYLOAD)};
    this->put_(CH_CONTROL, 0, frame.seq, hello, sizeof(hello));
    if (!ours)
      return;
    for (auto &last : this->last_)
      last = -1;
    this->open_ = true;
    this->heard_at_ = now;
    this->host_->greeted();
    return;
  }
  if (!this->open_)
    return;
  this->heard_at_ = now;
  if (p[0] == PING) {
    const uint8_t pong = PONG;
    this->put_(CH_CONTROL, 0, frame.seq, &pong, 1);
  } else if (p[0] == RELEASE) {
    this->put_(CH_CONTROL, ACK, frame.seq, nullptr, 0);
    this->close_();
  }
}

bool Wire::send(uint8_t chan, const uint8_t *payload, size_t length, uint32_t now) {
  if (!this->open_ || this->flying_ || length > MAX_PAYLOAD || chan >= CHANNELS)
    return false;
  memcpy(this->flying_payload_, payload, length);
  this->flying_length_ = length;
  this->flying_chan_ = chan;
  this->flying_seq_ = this->next_[chan]++;
  this->flying_ = 1;
  this->flying_at_ = now;
  this->put_(chan, ACK_REQ, this->flying_seq_, payload, length);
  return true;
}

void Wire::tick(uint32_t now) {
  if (!this->open_)
    return;
  if (now - this->heard_at_ >= SILENCE) {
    this->close_();
    return;
  }
  if (!this->flying_ || now - this->flying_at_ < ACK_WAIT)
    return;
  if (this->flying_ == TRIES) {
    this->flying_ = 0;
    this->host_->sent(false);
    return;
  }
  this->flying_++;
  this->flying_at_ = now;
  this->put_(this->flying_chan_, ACK_REQ, this->flying_seq_, this->flying_payload_, this->flying_length_);
}

}  // namespace esphome::lumio_link
