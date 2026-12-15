#include "command_parser.hpp"
#include "types.hpp"

#include <map>

namespace fat {

bool CommandParser::isSpace(char character) {
    return character == ' ' || character == '\t';
}

void CommandParser::validateCharacters(const std::string& line) {
    for (char character : line) {
        const auto byte = static_cast<unsigned char>(character);
        if ((byte < 32 && byte != '\t') || byte == 127) {
            throw Error("INVALID INPUT: control character");
        }
    }
}

std::string CommandParser::readWord(const std::string& line, size_t& position) {
    std::string word;
    char quote = 0;
    if (line[position] == '"' || line[position] == '\'') {
        quote = line[position];
        ++position;
    }
    while (position < line.size()) {
        const char character = line[position];
        if (quote == 0 && isSpace(character)) {
            break;
        }
        ++position;
        if (quote != 0 && character == quote) {
            quote = 0;
        } else {
            word += character;
        }
    }
    if (quote != 0) {
        throw Error("INVALID INPUT: unterminated quote");
    }
    if (word.empty()) {
        throw Error("INVALID INPUT: empty argument");
    }
    return word;
}

std::vector<std::string> CommandParser::tokenize(const std::string& line) {
    validateCharacters(line);
    std::vector<std::string> words;
    size_t position = 0;
    while (position < line.size()) {
        if (isSpace(line[position])) {
            ++position;
        } else {
            words.push_back(readWord(line, position));
        }
    }
    return words;
}

std::optional<Command> CommandParser::parse(const std::string& line) {
    static const std::map<std::string, CommandSpec> specifications = {
        {"cp", {CommandType::Copy, 2, 2}}, {"mv", {CommandType::Move, 2, 2}},
        {"rm", {CommandType::Remove, 1, 1}}, {"mkdir", {CommandType::MakeDirectory, 1, 1}},
        {"rmdir", {CommandType::RemoveDirectory, 1, 1}}, {"ls", {CommandType::List, 0, 1}},
        {"cat", {CommandType::Cat, 1, 1}}, {"cd", {CommandType::ChangeDirectory, 1, 1}},
        {"pwd", {CommandType::PrintDirectory, 0, 0}}, {"info", {CommandType::Info, 1, 1}},
        {"incp", {CommandType::Import, 2, 2}}, {"outcp", {CommandType::Export, 2, 2}},
        {"load", {CommandType::Load, 1, 1}}, {"format", {CommandType::Format, 1, 1}},
        {"exit", {CommandType::Exit, 0, 0}}, {"defrag", {CommandType::Defrag, 1, 1}}
    };
    auto words = tokenize(line);
    if (words.empty()) {
        return std::nullopt;
    }
    const auto found = specifications.find(words.front());
    if (found == specifications.end()) {
        throw Error("INVALID COMMAND");
    }
    words.erase(words.begin());
    if (words.size() < found->second.minimum || words.size() > found->second.maximum) {
        throw Error("INVALID ARGUMENTS");
    }
    return Command{found->second.type, words};
}

} // namespace fat
