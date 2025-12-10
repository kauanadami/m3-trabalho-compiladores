#ifndef SEMANTICERROR_H
#define SEMANTICERROR_H

#include <stdexcept>
#include <string>

class SemanticError : public std::runtime_error
{
public:
    SemanticError(const std::string &msg, int position)
        : std::runtime_error(msg), message(msg), position(position), isWarning(false) {}

    // 🟡 Novo: construtor opcional para aviso (mantém compatibilidade)
    SemanticError(const std::string &msg, int position, bool warning)
        : std::runtime_error(msg), message(msg), position(position), isWarning(warning) {}

    std::string getMessage() const { return message; }
    int getPosition() const { return position; }
    bool warning() const { return isWarning; }

private:
    std::string message;
    int position;
    bool isWarning;
};

#endif
