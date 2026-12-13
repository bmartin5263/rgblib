# rgblib
[![PlatformIO Registry](https://badges.registry.platformio.org/packages/bdon/library/rgblib.svg)](https://registry.platformio.org/libraries/bdon/rgblib)

C++ framework for LED-based Applications running on Arduino Nano ESP32

Features:
- Allocation-free after initialization, memory pools used for entities that are created/destroyed repeatedly during runtime
- Strongly-typed extensible event system
- Built-in effects with extensibility through shader functions
- Over-the-Air update support enabled with `RGB_OTA` flag
- Printf-style logging using enabled with `RGB_DEBUG` flag
- Native Mode for local testing enabled with `RGB_NATIVE` flag

## Example

```cpp
#include "UserApplication.h"
#include "FastLEDStrip.h"

class BlueFillApplication : public rgb::UserApplication<> {
  rgb::FastLEDStrip<40, D5, rgb::RgbwSupport::ENABLE> ledStrip{};
protected:
  auto configure(Configurer& app) -> void override { app.addPixels(ledStrip); }
  auto draw() -> void override { ledStrip.fill(rgb::Color::BLUE()); }
};
```

## Basics

### UserApplication

To create an application, define a subclass of `UserApplication` and implement the pure virtual method `auto configure(Configurer& app) -> void`.
This method is used to register various LEDs (`app.addPixels()`), sensors (`app.addSensor()`), event handlers (`app.on<AppReady>([](auto& event){})`), and other application properties before runtime begins.

In addition, the following methods may optionally be overridden:

| Method Name                 | Purpose                                                                                                     |
|-----------------------------|-------------------------------------------------------------------------------------------------------------|
| `auto initialize() -> void` | For starting effects/timers/animations. Runs right before main loop starts                                  |
| `auto update() -> void`     | Called once per-frame before drawing any pixels, used for updating the state of the application             |
| `auto draw() -> void`       | Called once per-frame **before** effects/timers/animations run, used for manually drawing individual pixels |
| `auto postDraw() -> void`   | Called once per-frame **after** effects/timers/animations run, used for manually drawing individual pixels  |


### Pixels & LEDs

The framework distinguishes between **Pixels**, which are just color data, from `LEDs`, which are the physical components that light up.
Pixel-related classes, like `PixelList` and `PixelGrid`, deal with reading/writing raw color data.
LED-related classes, like `FastLEDStrip` and `FastLEDGrid`, deal with interfacing with the actual hardware.

Sometimes the distinction isn't perfect in code, but that is the goal of the framework

### Configuration
The following compile-time flags can be used to change application behavior, configure memory, and enable features.

| Macro                            | Usage                                                                                                            | Default                          |
|----------------------------------|------------------------------------------------------------------------------------------------------------------|----------------------------------|
| `RGB_ARDUINO_ESP32`              | Uses Arduino ESP32 implementation of hardware abstractions                                                       | `0` (disabled)                   |
| `RGB_NATIVE`                     | Uses Native implementation of hardware abstractions                                                              | `0` (disabled)                   |
| `RGB_DEBUG`                      | Enables debugging features like printf-style logging and monitoring                                              | `0` (disabled)                   |
| `RGB_LOG_LEVEL`                  | Log verbosity: `0`=None, `1`=Error, `2`=Info, `3`=Trace                                                          | `2` if `RGB_DEBUG` set, else `0` |
| `RGB_OTA`                        | Enables Over-the-Air firmware updates and WiFi connectivity                                                      | `0` (disabled)                   |
| `RGB_WIFI_SSID`                  | WiFi network SSID used for OTA connectivity                                                                      | `""` (empty)                     |
| `RGB_WIFI_PASSWORD`              | WiFi network password used for OTA connectivity                                                                  | `""` (empty)                     |
| `RGB_INPLACE_FUNCTION`           | Uses a fixed-size, non-allocating function wrapper instead of `std::function` for callbacks                      | `1` (enabled)                    |
| `RGB_FUNCTION_SIZE`              | Storage in bytes for each callback when `RGB_INPLACE_FUNCTION` is set; captures larger than this fail to compile | `32` bytes                       |
| `RGB_MAX_ANIMATIONS`             | Maximum number of concurrently active animations in the `Animations` pool                                        | `7`                              |
| `RGB_MAX_EFFECTS`                | Maximum number of concurrently active effects in the `Effects` pool                                              | `7`                              |
| `RGB_MAX_TIMERS`                 | Maximum number of concurrently active timers in the `Timer` pool                                                 | `7`                              |
| `RGB_BACKGROUND_TASK_STACK_SIZE` | Stack size in bytes of the FreeRTOS task running background tasks (ignored in native mode)                       | `8192` bytes                     |
| `RGB_BACKGROUND_TASK_CORE`       | CPU core the background task runner is pinned to (ignored in native mode)                                        | `0`                              |
| `RGB_IIC_SDA`                    | GPIO pin used for the I2C SDA line                                                                               | `SDA`                            |
| `RGB_IIC_SCL`                    | GPIO pin used for the I2C SCL line                                                                               | `SCL`                            |
| `RGB_SPI_CS`                     | GPIO pin used for the SPI chip-select line                                                                       | `A0`                             |
| `RGB_SPI_MOSI`                   | GPIO pin used for the SPI MOSI line                                                                              | `A1`                             |
| `RGB_SPI_SCK`                    | GPIO pin used for the SPI clock line                                                                             | `A2`                             |
| `RGB_SPI_MISO`                   | GPIO pin used for the SPI MISO line                                                                              | `A3`                             |

## Features

### Animations
Animations let you define a sequence of frames to run. Frames are created with the `Frames` helpers and come in three kinds:

- **Timed** (`Frames::Of`, `Frames::Wait`, `Frames::Once`): calls the callback on every update for a fixed duration.
  - `ctx.percentComplete`: 0.0 - 1.0f representing how far in the animation frame we are
- **For** (`Frames::For(interval, iterations, fn)`): calls the callback once per iteration, waiting `interval` after each one.
  - `ctx.index()` is the current iteration
  - `ctx.percentComplete()` 0.0 - 1.0f representing how far in the animation frame we are
- **While** (`Frames::While(condition, fn)`): calls the callback on every update until `condition` returns false.
  - `ctx.elapsed()` is how long the frame has been running.

```c++
auto animation = ArrayAnimation{ std::array {
  Frames::Of(Duration::Seconds(1), [](auto& ctx) { strip.fill(Color::RED() * (1.0f - ctx.percentComplete)); }),
  Frames::Wait(Duration::Seconds(1)), // Does Nothing
  Frames::For(Duration::Milliseconds(125), 8, [](auto& ctx) {
    strip.fill(ctx.index() % 2 == 0 ? Color::GREEN() : Color::BLUE());
  }),
  Frames::While([] { return rainbowMode; }, [](auto& ctx) {
    strip.fill(Color::WHITE());
    if (ctx.elapsed() > Duration::Seconds(5)) { INFO("Still in rainbow mode"); }
  }),
  Frames::Once([](auto&) { INFO("Done!"); }) // only called once
}};

auto handle = Animations::Start(animation, true /* loop */);
```

### Effects
Effects are one of the ways to color pixels.

The primary way to customize the coloring behavior of Effects is through a **Shader**.
A shader is a function that is invoked for each "activated" pixel.
It takes in the pixel's current color and a set of parameters that vary depending on the effect and returns a new color for that pixel

Different effects activate pixels in different ways, for example a fill effect will activate all pixels uniformly and has no concept of cycles. Its only shader parameter is the pixel's position.
In contrast, a Chase effect activates only a subset of Pixels on a given strip based on the position of activated segment.
It's Shader has more information about what cycle the effect is in, what position within the segment the pixel is, its overall position in the strip, etc.

### Gradients
Gradients are a smooth blending of 2 or more colors that have a `sample(position)` method that returns a color linearly interpolated between the base colors.
`Gradient` is the interface used by other parts of the system, while `ArrayGradient` is an implementation using a `std::array` as a backing storage.
`MirroredGradient` is a helper that can be used to create a gradient that wraps its colors back around.

Gradients are composed of an ordered list of `GradientStops`. Each stop has a `float position` and a `Color color`;
Position must be between `0` and `1` and each stop must have a position greater than the one before it.
If position is not specified for all the stops, they are defaulted to be evenly spaced apart.

```c++
auto sunset = ArrayGradient(std::array {
  GradientStop{0.0f, Color::BLUE()},
  GradientStop{0.5f, Color::RED()},
  GradientStop{1.0f, Color::ORANGE()},
});

auto ice = MirroredGradient(std::array {
  GradientStop{Color::CYAN()},              // position defaulted to 0.0f
  GradientStop{Color::BLUE()},              // position defaulted to 1 / 3
  GradientStop{Color::PURPLE()},            // position defaulted to 2 / 3
  GradientStop{Color::MAGENTA()},           // position defaulted to 1.0f
});
```

### Native Mode
Native mode uses `SDL` to render LED strips in a virtual environment. The `LEDStrip`, `LEDFiber`, and `LEDMatrix` abstractions must be used instead of platform-specific classes.

There is limited support for microcontroller-specific functionality. Some classes have mocks that can substitute, others do not.

Enable with `RGB_NATVIE` instead of `RGB_ARDUINO_ESP32`.

### Timers
Timers let you perform an action either: at a later time, every-frame for a specified amount of time, or every-frame until a condition is met.

Like all pooled resources, the Timer systems return handles that cancel themselves on destruction, so use `detach()` for fire-and-forget.

```c++
auto handle = Timer::SetTimeout(Duration::Seconds(1), [] {
  INFO("Hello 1 Second Later!");
});
// handle.cancel();   // Cancel the timer
// handle.detach();   // Release ownership (prevents RAII cleanup)

handle = Timer::ContinuouslyWhile([] {
  doWork();
  auto shouldContiue = stopConditionIsMet();
  return shouldContinue;
});

// end of function - handle is automatically cancelled if not explictly detached()'ed
```

## Debugging Tools

### Built-in LED
Use `Debug::SetBlinker(color, predicate)` to cause the built-in LED to periodically blink `color` if `predicate` is returning true.

| Color  | Default Meaning                                                                    |
|--------|------------------------------------------------------------------------------------|
| Red    | Debug Fault Triggered                                                              |
| Yellow | ([rgbcar](https://github.com/bmartin5263/rgbcar) uses for Vehicle Logging Running) |
| Green  | ([rgbcar](https://github.com/bmartin5263/rgbcar) uses for Vehicle Connected)       |
| Cyan   |                                                                                    |
| Blue   | Connected to WiFi                                                                  |
| Purple |                                                                                    |

### Logs
Macros such as `INFO()` and `ERROR()` can be used to print logs to the Serial output. The library makes
use of these macros for reporting issues at runtime

| Logging Macro     | Minimum `RGB_LOG_LEVEL` | Description                                                                         |
|-------------------|-------------------------|-------------------------------------------------------------------------------------|
| `TRACE(msg, ...)` | 3                       | Print a log message with level _Trace_. Intended for low-level or frequent messages |
| `INFO(msg, ...)`  | 2                       | Print a log message with level _Info_. Intended for high-level messages             |
| `ERROR(msg, ...)` | 1                       | Print a log message with level _Error_. Intended for abnormal events                |

## Terminology

### LED vs Pixel vs RGBW
- **LED** is the physical component that lights up
- **Pixel** is an abstract representation to usually 1 LED
- **RGB/W** represent the 3/4 possible color channels for an LED. Not all LEDs have W.
  - App represents them as `float` value between `[0-1]`, but device expects `unsigned char` value (`[0-255]`)

## Architecture Decision History

### Using Espressif 7.0.1 over 8.*

An upgrade was attempted late October to Espressif `8.0.0` since it would enable more C++20 features that were absent, like `<span>`.
However, the upgrade cause the current version of FastLED to not support more than a couple strips, causing existing apps to fail at runtime.
Attempting to upgrade FastLED caused a significant slowdown in the dependency scan when building.
Since I couldn't justify the headache I was already going through trying to upgrade it, I reverted back to `7.0.1` and just went back to using workarounds for span.

## TODO 

(in no particular order)

- Effects should have a delay until they start again, so we don't _need_ DeadPixelLists to pad the endings