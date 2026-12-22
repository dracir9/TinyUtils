/**
 * @file   cmd_parser.cpp
 * @author Ricard Bitriá Ribes (https://github.com/dracir9)
 * Created Date: 07-06-2025
 * -----
 * Last Modified: 22-12-2026
 * Modified By: Ricard Bitriá Ribes
 * -----
 */

#include "cmd_parser.h"
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>

namespace {
inline char asciiToLower(char c)
{
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

inline bool asciiEqualsIgnoreCaseN(const char *s, const char *lit, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (s[i] == '\0' || asciiToLower(s[i]) != lit[i])
            return false;
    }
    return true;
}
}

CommandRegistry& parser = CommandRegistry::getInstance();

Command::Command(const char *cmdName, CommandCallbackNArgs_t cmdHandler, CommandType type)
    : name(cmdName), handler(cmdHandler), resultHandler(nullptr), next(nullptr)
{
    // Register the command in the command registry
    CommandRegistry::getInstance().registerCommand(this, type);
}

Command::Command(const char *cmdName, CommandCallbackNArgsResult_t cmdHandler, CommandType type)
    : name(cmdName), handler(nullptr), resultHandler(cmdHandler), next(nullptr)
{
    // Register the command in the command registry
    CommandRegistry::getInstance().registerCommand(this, type);
}

CommandResult Command::run() const
{
    if (resultHandler != nullptr)
        return resultHandler();

    if (handler != nullptr)
        handler();
    return CommandResult::ok();
}

CommandStatus CommandRegistry::executeCommand(char *line)
{
    CommandResult result = execute(line);

    // Encode the argument index in the status, as the legacy interface did
    switch (result.status)
    {
    case COMMAND_MISSING_ARGUMENT:
        return static_cast<CommandStatus>(COMMAND_MISSING_ARGUMENT + (result.arg > 0 ? result.arg - 1 : 0));
    case COMMAND_PARSE_ERROR:
        return static_cast<CommandStatus>(COMMAND_PARSE_ERROR - (result.arg > 0 ? result.arg - 1 : 0));
    default:
        return result.status;
    }
}

CommandResult CommandRegistry::execute(char *line)
{
    char *endMark = line;

    // Find the end of the command name
    while (*endMark != '\0' && *endMark != '?' && *endMark != '=')
        endMark++;

    int nameLen = endMark - line;
    CommandType type = COMMAND_TYPE_UNKNOWN;

    // Check for empty command
    if (nameLen == 0)
        return CommandResult::fromStatus(COMMAND_EMPTY); // Empty command

    // Check command type
    if (*endMark == '?')
    {
        // This is a GET command
        endMark++;
        type = COMMAND_TYPE_GET;
    }
    else if (*endMark == '=')
    {
        endMark++;
        if (*endMark == '?')
        {
            // This is a TEST command
            endMark++;
            type = COMMAND_TYPE_HELP;
        }
        else
        {
            // This is a SET command
            type = COMMAND_TYPE_SET;
        }
    }
    else if (*endMark == '\0')
    {
        // This is an EXECUTE command
        type = COMMAND_TYPE_EXECUTE;
    }
    else
    {
        return CommandResult::fromStatus(COMMAND_UNKNOWN); // Invalid command type
    }

    line[nameLen] = '\0'; // Null-terminate the command name

    // Search for the command in the appropriate list based on its type
    if (type == COMMAND_TYPE_SET)
    {
        SetCommand *current = _setListHead;
        while (current != nullptr)
        {
            if (strcmp(current->name, line) == 0)
            {
                // Found the command, run it with the remaining arguments
                return current->handler(current->callback, endMark);
            }
            current = current->next;
        }
    }
    else if (type == COMMAND_TYPE_GET)
    {
        Command *current = _getListHead;
        while (current != nullptr)
        {
            if (strcmp(current->name, line) == 0)
            {
                // Found the command, run it with no arguments
                return current->run();
            }
            current = current->next;
        }
    }
    else if (type == COMMAND_TYPE_EXECUTE)
    {
        Command *current = _execListHead;
        while (current != nullptr)
        {
            if (strcmp(current->name, line) == 0)
            {
                // Found the command, run it with no arguments
                return current->run();
            }
            current = current->next;
        }
    }
    else if (type == COMMAND_TYPE_HELP)
    {
        Command *current = _helpListHead;
        while (current != nullptr)
        {
            if (strcmp(current->name, line) == 0)
            {
                // Found the command, run it with no arguments
                return current->run();
            }
            current = current->next;
        }
    }

    // Unknown command
    return CommandResult::fromStatus(COMMAND_UNKNOWN);
}

void CommandRegistry::help(int (*printFunc)(const char *, ...))
{
    // Print SET commands
    printFunc("SET Commands:\n");
    SetCommand *setCmd = _setListHead;
    while (setCmd != nullptr)
    {
        printFunc("  %s\n", setCmd->name);
        setCmd = setCmd->next;
    }

    // Print GET commands
    printFunc("GET Commands:\n");
    Command *getCmd = _getListHead;
    while (getCmd != nullptr)
    {
        printFunc("  %s\n", getCmd->name);
        getCmd = getCmd->next;
    }

    // Print EXECUTE commands
    printFunc("EXECUTE Commands:\n");
    Command *execCmd = _execListHead;
    while (execCmd != nullptr)
    {
        printFunc("  %s\n", execCmd->name);
        execCmd = execCmd->next;
    }

    // Print TEST commands
    printFunc("TEST Commands:\n");
    Command *testCmd = _helpListHead;
    while (testCmd != nullptr)
    {
        printFunc("  %s\n", testCmd->name);
        testCmd = testCmd->next;
    }
}

bool CommandParser::parseToken(const char *s, char *&endptr, int32_t &out)
{
    errno = 0;
    long value = strtol(s, &endptr, 10);
    if (endptr == s)
        return false;
    // Reject values that do not fit in an int32_t
    if (errno == ERANGE || value > INT32_MAX || value < INT32_MIN)
        return false;
    out = static_cast<int32_t>(value);
    return true;
}

#if COMMAND_PARSER_ENABLE_FLOAT_PARSING
bool CommandParser::parseToken(const char *s, char *&endptr, float &out)
{
    errno = 0;
    out = strtof(s, &endptr);
    if (endptr == s)
        return false;
    // Reject overflows (underflows are accepted, the result is the closest representable value)
    if (errno == ERANGE && std::isinf(out))
        return false;
    return true;
}
#else
// Float parsing disabled at compile time to save flash
bool CommandParser::parseToken(const char *s, char *&endptr, float &out)
{
    (void)s; (void)endptr; (void)out;
    return false;
}
#endif

bool CommandParser::parseToken(const char *s, char *&endptr, bool &out)
{
    if (*s == '1')
    {
        out = true;
        endptr = const_cast<char*>(s + 1); // Move past the '1'
        return true;
    }
    if (*s == '0')
    {
        out = false;
        endptr = const_cast<char*>(s + 1); // Move past the '0'
        return true;
    }
    if (asciiEqualsIgnoreCaseN(s, "true", 4))
    {
        out = true;
        endptr = const_cast<char*>(s + 4); // Move past "true"
        return true;
    }
    if (asciiEqualsIgnoreCaseN(s, "false", 5))
    {
        out = false;
        endptr = const_cast<char*>(s + 5); // Move past "false"
        return true;
    }
    return false;
}

bool CommandParser::parseToken(const char *s, char *&endptr, char &out)
{
    if (*s == '\0' || *s == ',')
        return false; // Expecting a single character
    out = s[0];
    endptr = const_cast<char*>(s + 1); // Move past the character
    return true;
}

bool CommandParser::parseToken(const char *s, char *&endptr, const char *&out)
{
    out = s;
    endptr = const_cast<char*>(s);
    while (*endptr != '\0' && *endptr != ',') endptr++; // Find the end of the string or comma
    return true;
}

CommandResult CommandParser::parseArgumentsGeneric(
        char *args,
        const ParseCallback *callbacks,
        void **outValues,
        uint8_t argCount
    )
{
    char *cursor = (args != nullptr) ? args : const_cast<char*>("");

    for (uint8_t i = 0; i < argCount; ++i) {
        const uint8_t argNum = i + 1;

        // A missing argument is an empty remainder: "CMD=1" or "CMD=1," for a two argument command
        if (*cursor == '\0')
            return CommandResult::fromStatus(COMMAND_MISSING_ARGUMENT, argNum);

        // Isolate the token so that its parser cannot read into the next argument
        char *tokenEnd = cursor;
        while (*tokenEnd != ',' && *tokenEnd != '\0') tokenEnd++;
        const bool hasMore = (*tokenEnd == ',');
        *tokenEnd = '\0';

        // Ignore trailing whitespace (e.g. "1 ,2" or a trailing "\r")
        char *trim = tokenEnd;
        while (trim > cursor && (trim[-1] == ' ' || trim[-1] == '\t' || trim[-1] == '\r' || trim[-1] == '\n'))
            *--trim = '\0';

        // The token must be valid and fully consumed: "12abc" or "1.5" for an integer are errors
        char *parsedEnd = cursor;
        if (!callbacks[i](cursor, parsedEnd, outValues[i]) || *parsedEnd != '\0')
            return CommandResult::fromStatus(COMMAND_PARSE_ERROR, argNum);

        if (!hasMore) {
            cursor = tokenEnd;
        } else if (i == argCount - 1) {
            // A comma after the last expected argument means there are extra arguments
            return CommandResult::fromStatus(COMMAND_OVERLOAD, argCount + 1);
        } else {
            cursor = tokenEnd + 1;
        }
    }

    // Check for extra arguments
    if (*cursor != '\0')
        return CommandResult::fromStatus(COMMAND_OVERLOAD, argCount + 1);

    return CommandResult::ok();
}
