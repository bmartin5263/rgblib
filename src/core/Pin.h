//
// Created by Brandon on 10/6/25.
//

#ifndef RGBLIB_PIN_H
#define RGBLIB_PIN_H

#include "Types.h"
#include "Handle.h"

#if RGB_NATIVE
static constexpr uint8_t D0         = 0;
static constexpr uint8_t D1         = 1;
static constexpr uint8_t D2         = 2;
static constexpr uint8_t D3         = 3;
static constexpr uint8_t D4         = 4;
static constexpr uint8_t D5         = 5;
static constexpr uint8_t D6         = 6;
static constexpr uint8_t D7         = 7;
static constexpr uint8_t D8         = 8;
static constexpr uint8_t D9         = 9;
static constexpr uint8_t D10        = 10;
static constexpr uint8_t D11        = 11;
static constexpr uint8_t D12        = 12;
static constexpr uint8_t D13        = 13;
static constexpr uint8_t LED_RED    = 14;
static constexpr uint8_t LED_GREEN  = 15;
static constexpr uint8_t LED_BLUE   = 16;

static constexpr uint8_t A0         = 17;
static constexpr uint8_t A1         = 18;
static constexpr uint8_t A2         = 19;
static constexpr uint8_t A3         = 20;
static constexpr uint8_t A4         = 21;
static constexpr uint8_t A5         = 22;
static constexpr uint8_t A6         = 23;
static constexpr uint8_t A7         = 24;
#endif

namespace rgb {

enum class PinMode {
  READ,
  WRITE
};

struct PinNumber {
  constexpr explicit PinNumber(uint value): value(value) {}

  template<class T>
  constexpr auto to() const -> T {
    return static_cast<T>(value);
  }

  uint value;
};

struct TurnOffPin {
  auto operator()(PinNumber number) -> void;
};

using Pin = Handle<PinNumber, TurnOffPin>;

}

#endif //RGBLIB_PIN_H
