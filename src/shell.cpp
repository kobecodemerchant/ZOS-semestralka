#include "shell.hpp"
#include "command_parser.hpp"

#include <fstream>

namespace fat {

Shell::Shell(const std::string& image, std::ostream& output)
    : filesystem_(image), output_(output) {}

void Shell::run(std::istream& input, unsigned depth) {
    std::string line;
    while (!exiting_ && std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        processLine(line, depth);
    }
    if (!exiting_ && !input.eof()) {
        throw Error("IO ERROR: cannot read commands");
    }
}

void Shell::processLine(const std::string& line, unsigned depth) {
    try {
        const auto command = CommandParser::parse(line);
        if (command) {
            execute(*command, depth);
        }
    } catch (const Error& error) {
        output_ << error.what() << '\n';
    } catch (const std::bad_alloc&) {
        output_ << "NOT ENOUGH MEMORY\n";
    } catch (const std::exception& error) {
        output_ << "ERROR: " << error.what() << '\n';
    }
}

void Shell::load(const std::string& path, unsigned depth) {
    if (depth >= maxLoadDepth) {
        throw Error("LOAD LIMIT: maximum nesting is 16");
    }
    filesystem_.requireHostSource(path);
    std::ifstream script(path);
    if (!script) {
        throw Error("FILE NOT FOUND");
    }
    run(script, depth + 1);
    if (!exiting_) {
        output_ << "OK\n";
    }
}

void Shell::execute(const Command& command, unsigned depth) {
    if (command.type == CommandType::Exit) {
        exiting_ = true;
        return;
    }
    if (command.type == CommandType::Format) {
        filesystem_.format(command.arguments[0]);
        output_ << "OK\n";
        return;
    }
    filesystem_.requireReady();
    if (command.type == CommandType::Load) {
        load(command.arguments[0], depth);
        return;
    }
    if (executeFileCommand(command) || executeDirectoryCommand(command)) {
        output_ << "OK\n";
        return;
    }
    executeOutputCommand(command);
}

bool Shell::executeFileCommand(const Command& command) {
    const auto& args = command.arguments;
    switch (command.type) {
        case CommandType::Copy:
            filesystem_.copy(args[0], args[1]);
            break;
        case CommandType::Move:
            filesystem_.move(args[0], args[1]);
            break;
        case CommandType::Remove:
            filesystem_.removeFile(args[0]);
            break;
        case CommandType::Import:
            filesystem_.importFile(args[0], args[1]);
            break;
        case CommandType::Export:
            filesystem_.exportFile(args[0], args[1]);
            break;
        case CommandType::Defrag:
            filesystem_.defrag(args[0]);
            break;
        default:
            return false;
    }
    return true;
}

bool Shell::executeDirectoryCommand(const Command& command) {
    const auto& args = command.arguments;
    switch (command.type) {
        case CommandType::MakeDirectory:
            filesystem_.makeDirectory(args[0]);
            break;
        case CommandType::RemoveDirectory:
            filesystem_.removeDirectory(args[0]);
            break;
        case CommandType::ChangeDirectory:
            filesystem_.changeDirectory(args[0]);
            break;
        default:
            return false;
    }
    return true;
}

void Shell::executeOutputCommand(const Command& command) {
    const auto& args = command.arguments;
    std::string path = ".";
    switch (command.type) {
        case CommandType::List:
            if (!args.empty()) {
                path = args[0];
            }
            filesystem_.list(path, output_);
            break;
        case CommandType::Cat:
            filesystem_.cat(args[0], output_);
            break;
        case CommandType::PrintDirectory:
            output_ << filesystem_.currentPath() << '\n';
            break;
        case CommandType::Info:
            filesystem_.info(args[0], output_);
            break;
        default:
            throw Error("INVALID COMMAND");
    }
}

} // namespace fat
