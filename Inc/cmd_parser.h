/**
 * @file   cmd_parser.h
 * @author Ricard Bitriá Ribes (https://github.com/dracir9)
 * Created Date: 07-06-2025
 * -----
 * Last Modified: 22-12-2026
 * Modified By: Ricard Bitriá Ribes
 * -----
 */

#ifndef CMD_PARSER_H
#define CMD_PARSER_H

#include <cstdint>
#include <tuple>
#include <cstring>
#include <type_traits>
#include <utility>

// Compile-time flag: set to 0 to disable float parsing and save flash
#ifndef COMMAND_PARSER_ENABLE_FLOAT_PARSING
#define COMMAND_PARSER_ENABLE_FLOAT_PARSING 1
#endif

enum CommandType : uint8_t {
    COMMAND_TYPE_UNKNOWN = 0,   // Unknown command type
    COMMAND_TYPE_SET,           // Set command
    COMMAND_TYPE_GET,           // Get command
    COMMAND_TYPE_EXECUTE,       // Execute command
    COMMAND_TYPE_HELP           // Help command
};

enum CommandStatus : int8_t {
    COMMAND_OK                  = 0,    // Command executed successfully
    COMMAND_ERROR               = -1,   // The command callback reported an error (see CommandResult::code)
    COMMAND_EMPTY               = -2,   // Empty command
    COMMAND_UNKNOWN             = -3,   // Unknown command
    COMMAND_OVERLOAD            = -4,   // Too many arguments
    COMMAND_PARSE_ERROR         = -5,   // Error parsing command
    COMMAND_MISSING_ARGUMENT    = 1,    // Missing argument
};

/**
 * @brief Result of executing a command.
 *
 * @details Returned by CommandRegistry::execute(). Command callbacks may also return it to report an
 *          error; callbacks returning void are always considered successful.
 *            - status: COMMAND_OK on success, otherwise the reason of the failure. Parser errors use
 *                      COMMAND_EMPTY, COMMAND_UNKNOWN, COMMAND_OVERLOAD, COMMAND_MISSING_ARGUMENT and
 *                      COMMAND_PARSE_ERROR. Errors reported by a callback use COMMAND_ERROR.
 *            - arg:    1-based index of the argument that caused the error, 0 if not applicable.
 *                      For COMMAND_OVERLOAD it is the index of the first unexpected argument.
 *            - code:   Application-defined error code, only meaningful when status is COMMAND_ERROR.
 */
struct CommandResult {
    CommandStatus status = COMMAND_OK;
    uint8_t arg = 0;
    uint8_t code = 0;

    constexpr bool isOk() const { return status == COMMAND_OK; }

    static constexpr CommandResult ok() { return CommandResult{}; }
    static constexpr CommandResult error(uint8_t errorCode, uint8_t argIndex = 0)
    {
        return CommandResult{COMMAND_ERROR, argIndex, errorCode};
    }
    static constexpr CommandResult fromStatus(CommandStatus parserStatus, uint8_t argIndex = 0)
    {
        return CommandResult{parserStatus, argIndex, 0};
    }
};

// Erased function pointer for SET callbacks (signature recovered in CommandRegisterer)
using CommandCallbackErased_t = void(*)();

// Wrapper function type for SET command handlers
using CommandCallbackArgs_t = CommandResult(*)(CommandCallbackErased_t, char*);
// Callback types for commands without arguments (GET, EXECUTE and HELP)
using CommandCallbackNArgs_t = void(*)();
using CommandCallbackNArgsResult_t = CommandResult(*)();

// Structure to represent a command entry in the registry
struct SetCommand {
    // Command name
    const char *name;
    // Pointer to the wrapper function that converts and invokes the user
    CommandCallbackArgs_t handler;
    // Erased user callback pointer
    CommandCallbackErased_t callback;
    // Pointer to the next command in the registry linked list
    SetCommand *next;
};

struct Command {
    const char* name;                           // Command name
    CommandCallbackNArgs_t handler;             // Callback returning void (nullptr if resultHandler is used)
    CommandCallbackNArgsResult_t resultHandler; // Callback returning a CommandResult (nullptr if handler is used)
    Command* next;                              // Pointer to the next command in the registry linked list

    Command(const char *cmdName, CommandCallbackNArgs_t cmdHandler, CommandType type);
    Command(const char *cmdName, CommandCallbackNArgsResult_t cmdHandler, CommandType type);

    // Run the callback and return its result (always COMMAND_OK for void callbacks)
    CommandResult run() const;
};

class CommandRegistry {
public:
    ~CommandRegistry() = default;

    // Delete the copy constructor and assignment operator
    CommandRegistry(const CommandRegistry&) = delete;
    CommandRegistry& operator=(const CommandRegistry&) = delete;

    static CommandRegistry& getInstance() {
        static CommandRegistry instance;
        return instance;
    }

    constexpr void registerCommand(SetCommand* command) {
        command->next = _setListHead; // Link the new command to the head
        _setListHead = command; // Update the head to point to the new command
    }

    constexpr void registerCommand(Command* command, CommandType type) {
        switch (type) {
            case COMMAND_TYPE_GET:
                command->next = _getListHead;
                _getListHead = command;
                break;
            case COMMAND_TYPE_EXECUTE:
                command->next = _execListHead;
                _execListHead = command;
                break;
            case COMMAND_TYPE_HELP:
                command->next = _helpListHead;
                _helpListHead = command;
                break;
            default:
                break;
        }
    }

    /**
     * @brief Parse and execute a command line.
     *
     * @param line  Null-terminated command line. It is modified during parsing.
     * @return Result of the command, including the index of the failing argument and the error code
     *         reported by the callback (see CommandResult).
     */
    CommandResult execute(char* line);

    /**
     * @brief Parse and execute a command line (legacy interface).
     *
     * @details Kept for backward compatibility. The argument index is encoded in the returned value:
     *          COMMAND_MISSING_ARGUMENT + (arg - 1) and COMMAND_PARSE_ERROR - (arg - 1).
     *          Errors reported by callbacks are returned as COMMAND_ERROR. Prefer execute().
     */
    CommandStatus executeCommand(char* line);

    void help(int (*printFunc)(const char *, ...));

private:
    SetCommand* _setListHead = nullptr; // Head of the linked list of set commands
    Command* _getListHead = nullptr; // Head of the linked list of get commands
    Command* _execListHead = nullptr; // Head of the linked list of execute commands
    Command* _helpListHead = nullptr; // Head of the linked list of help commands

    CommandRegistry() = default;
};

extern CommandRegistry& parser;

// Type-erased parse callback
using ParseCallback = bool(*)(const char *str, char *&endptr, void *outValue);

class CommandParser {
public:
    CommandParser() = default;

    // Template function to parse a token from a string into int32_t
    static bool parseToken(const char *s, char *&endptr, int32_t &out);
    static bool parseToken(const char *s, char *&endptr, float &out);
    static bool parseToken(const char *s, char *&endptr, bool &out);
    static bool parseToken(const char *s, char *&endptr, char &out);
    static bool parseToken(const char *s, char *&endptr, const char *&out);

    // Non-template parsing engine. Every argument must be fully consumed by its parser.
    static CommandResult parseArgumentsGeneric(
        char *args,
        const ParseCallback *callbacks,
        void **outValues,
        uint8_t argCount
    );
    template<typename>
    struct dependent_false : std::false_type {};

    template<typename T>
    struct is_supported_arg : std::bool_constant<
        std::is_same_v<T, int32_t> ||
        std::is_same_v<T, float> ||
        std::is_same_v<T, bool> ||
        std::is_same_v<T, char> ||
        std::is_same_v<T, const char*>
    > {};

    // Type wrapper callbacks - one instantiation per type only
    template<typename T>
    static bool parseValueWrapper(const char *str, char *&endptr, void *outValue) {
        using CleanT = std::remove_cv_t<std::remove_reference_t<T>>;

        static_assert(
            is_supported_arg<CleanT>::value,
            "CommandRegisterer: unsupported argument type in command callback"
        );

        return parseToken(str, endptr, *static_cast<CleanT*>(outValue));
    }
};

template<typename Fn>
struct CommandRegisterer;

// SET command callbacks may return void (always successful) or CommandResult (to report errors)
template<typename R, typename... Args>
struct CommandRegisterer<R(*)(Args...)> {
    using CallbackFn = R(*)(Args...);

    static_assert(
        std::is_void_v<R> || std::is_same_v<R, CommandResult>,
        "CommandRegisterer: command callbacks must return void or CommandResult"
    );

    CommandRegisterer(CallbackFn callback, const char *commandName) {
        _cmd.name = commandName;
        _cmd.handler = &invoke;
        _cmd.callback = reinterpret_cast<CommandCallbackErased_t>(callback);
        _cmd.next = nullptr;
        CommandRegistry::getInstance().registerCommand(&_cmd);
    }

    __attribute__((optimize("O3"))) static CommandResult invoke(CommandCallbackErased_t callback, char* args) {
        CallbackFn typedCallback = reinterpret_cast<CallbackFn>(callback);
        if constexpr (sizeof...(Args) == 0) {
            if (args != nullptr && *args != '\0') {
                return CommandResult::fromStatus(COMMAND_OVERLOAD, 1);
            }
            return call(typedCallback, std::tuple<>{});
        } else {
            return invokeImpl(typedCallback, args, std::index_sequence_for<Args...>{});
        }
    }

private:
    SetCommand _cmd;

    // Invoke the user callback with the parsed arguments and normalize its result
    template <typename Tuple>
    static CommandResult call(CallbackFn callback, Tuple &&tup) {
        if constexpr (std::is_void_v<R>) {
            std::apply(callback, std::forward<Tuple>(tup));
            return CommandResult::ok();
        } else {
            return std::apply(callback, std::forward<Tuple>(tup));
        }
    }

    template <size_t... I>
    __attribute__((optimize("O3"))) static CommandResult invokeImpl(CallbackFn callback, char* args, std::index_sequence<I...>) {
        using TupleType = std::tuple<std::remove_cv_t<std::remove_reference_t<Args>>...>;
        TupleType tup;

        void *outValues[] = { static_cast<void*>(&std::get<I>(tup))... };
        static constexpr ParseCallback callbacks[] = {
            CommandParser::parseValueWrapper<std::remove_cv_t<std::remove_reference_t<Args>>>...
        };

        CommandResult result = CommandParser::parseArgumentsGeneric(
            args,
            callbacks,
            outValues,
            sizeof...(Args)
        );

        if (!result.isOk()) {
            return result; // Error in parsing arguments
        }

        // Call the function with the unpacked tuple arguments
        return call(callback, tup);
    }
};

#define CONCAT2(a, b) a##b
#define CONCAT(a, b) CONCAT2(a, b)

#define REGISTER_COMMAND_SET(cmd_name, callback)                        \
    namespace {                                                         \
        static CommandRegisterer<decltype(callback)>                     \
            CONCAT(_cmd_S_, __COUNTER__)(callback, cmd_name); \
    }

#define REGISTER_COMMAND_GET(cmd_name, callback)                                            \
    namespace {                                                                             \
        static Command CONCAT(_cmd_G_, __COUNTER__)(cmd_name, callback, COMMAND_TYPE_GET);  \
    }

#define REGISTER_COMMAND_EXECUTE(cmd_name, callback)                                        \
    namespace {                                                                             \
        static Command CONCAT(_cmd_E_, __COUNTER__)(cmd_name, callback, COMMAND_TYPE_EXECUTE); \
    }

#define REGISTER_COMMAND_HELP(cmd_name, callback)                                           \
    namespace {                                                                             \
        static Command CONCAT(_cmd_T_, __COUNTER__)(cmd_name, callback, COMMAND_TYPE_HELP);  \
    }

#endif // CMD_PARSER_H
