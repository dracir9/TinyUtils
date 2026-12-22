# TinyUtils

TinyUtils is a lightweight embedded utility library for STM32 projects. It currently provides:

- A command parser and registration system for UART/CLI style commands.
- A helper to jump into the STM32 system bootloader for OTA/firmware update flows.

The library is designed to be included as a static library in STM32CubeMX/CMake based firmware projects.

## Folder Layout

- `Inc/cmd_parser.h`: command registration macros, parser API, and command registry.
- `Src/cmd_parser.cpp`: parser implementation.
- `Inc/ota_update.h`: bootloader jump API.
- `Src/ota_update.c`: MCU-specific bootloader jump implementation.
- `CMakeLists.txt`: static library definition and include paths.

## Build Integration (CMake)

This directory already contains a `CMakeLists.txt` that creates:

- Static library target: `TinyUtils`

and links it with:

- `stm32cubemx`

In your top-level firmware project, add this library and link it to your app target, for example:

```cmake
add_subdirectory(Middlewares/Third_Party/TinyUtils)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE TinyUtils)
```

## Command Parser Quick Start

Include the header in a C++ source file and register commands at file scope:

```cpp
#include "cmd_parser.h"

static void SetSpeed(int32_t rpm)
{
    // Apply speed
}

static void GetVersion()
{
    // Print firmware version
}

REGISTER_COMMAND_SET("speed", SetSpeed);
REGISTER_COMMAND_GET("version", GetVersion);
```

At runtime, parse incoming command lines with:

```cpp
char line[] = "speed=1500";
CommandResult result = parser.execute(line);
```

`CommandResult` contains:

- `status`: `COMMAND_OK` on success. Parser errors are `COMMAND_EMPTY`, `COMMAND_UNKNOWN`,
  `COMMAND_OVERLOAD`, `COMMAND_MISSING_ARGUMENT` and `COMMAND_PARSE_ERROR`. Errors reported by a
  callback are `COMMAND_ERROR`.
- `arg`: 1-based index of the argument that caused the error (0 if not applicable). For
  `COMMAND_OVERLOAD` it is the index of the first unexpected argument.
- `code`: application-defined error code reported by the callback (only with `COMMAND_ERROR`).

The legacy `CommandStatus executeCommand(char *line)` is still available. It encodes the argument index
in the returned value (`COMMAND_MISSING_ARGUMENT + (arg - 1)` and `COMMAND_PARSE_ERROR - (arg - 1)`).

### Reporting errors from callbacks

Callbacks may return `void` (always successful) or `CommandResult` to report an error:

```cpp
enum AppError : uint8_t { ERR_OUT_OF_RANGE = 10 };

static CommandResult SetSpeed(int32_t rpm)
{
    if (rpm < 0 || rpm > 3000)
        return CommandResult::error(ERR_OUT_OF_RANGE, 1); // code, argument index
    // Apply speed
    return CommandResult::ok();
}
```

### Argument parsing rules

- Arguments are separated by commas. Trailing whitespace in an argument is ignored.
- Each argument must be fully consumed by its parser: `12abc` or `1.5` for an `int32_t` argument are
  parse errors, as are out of range integers and overflowing floats.
- `bool` arguments accept `0`, `1`, `true` and `false` (case insensitive).
- A comma after the last expected argument is reported as `COMMAND_OVERLOAD`.

Supported command forms are:

- `name=value1,value2,...` for SET
- `name?` for GET
- `name` for EXECUTE
- `name=?` for HELP

## Float Parsing Option

The command parser supports an optional compile-time flag to reduce flash usage:

- `COMMAND_PARSER_ENABLE_FLOAT_PARSING=1` (default): float parsing enabled.
- `COMMAND_PARSER_ENABLE_FLOAT_PARSING=0`: float parsing disabled.

Define this macro in your build flags or before including the parser header.

## Bootloader Jump (OTA Helper)

Call the function below to jump to the STM32 ROM bootloader:

```c
JumpToBootloader();
```

Important notes:

- `Src/ota_update.c` requires MCU family selection through one of the `MCU_*` macros.
- Verify that `BOOT_ADDR` and interrupt count match your exact MCU reference manual.
- Ensure all peripherals/interrupts are in a safe state before jumping.

## Language and Toolchain

- C and C++ sources are mixed (`.c` + `.cpp`).
- Requires a toolchain that can build both C and C++ for your STM32 target.
