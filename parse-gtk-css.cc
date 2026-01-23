#include <string>
#include <string_view>
#include <vector>
#include <cctype>
#include <iostream>
#include <stdexcept>

enum class TokenType { Ident, String, Number, Delim, Whitespace, End };

struct Token
{
    TokenType type;
    std::string text;
};

class Tokenizer
{
public:
    explicit Tokenizer(std::string_view input) : m_input(input) { }

    Token next()
    {
        if (m_pos >= m_input.size())
            return { TokenType::End, "" };

        char c = m_input[m_pos];

        if (std::isspace(c)) {
            std::string s;
            while (m_pos < m_input.size() && std::isspace(m_input[m_pos]))
                s += m_input[m_pos++];
            return { TokenType::Whitespace, s };
        }

        if (std::isalpha(c) || c == '_' || c == '-') {
            std::string s;
            while (m_pos < m_input.size()) {
                char ch = m_input[m_pos];
                if (std::isalnum(ch) || ch == '-' || ch == '_')
                    s += m_input[m_pos++];
                else
                    break;
            }
            return { TokenType::Ident, s };
        }

        if (std::isdigit(c)) {
            std::string s;
            while (m_pos < m_input.size() && std::isdigit(m_input[m_pos]))
                s += m_input[m_pos++];
            return { TokenType::Number, s };
        }

        if (c == '"' || c == '\'') {
            char quote = m_input[m_pos++];
            std::string s;
            while (m_pos < m_input.size() && m_input[m_pos] != quote)
                s += m_input[m_pos++];
            if (m_pos < m_input.size())
                m_pos++;
            return { TokenType::String, s };
        }

        m_pos++;
        return { TokenType::Delim, std::string(1, c) };
    }

private:
    std::string_view m_input;
    size_t m_pos = 0;
};

enum class SimpleSelectorType { Universal, Type, Class, Id, Attribute, Pseudo };

struct SimpleSelector
{
    SimpleSelectorType type;
    std::string name;
    std::string value;
};

enum class Combinator { Descendant, Child, Adjacent, Sibling };

struct CompoundSelector
{
    std::vector<SimpleSelector> parts;
};

struct Selector
{
    std::vector<CompoundSelector> compounds;
    std::vector<Combinator> combinators;
};

struct Declaration
{
    std::string property;
    std::string value;
};

struct Rule
{
    std::vector<Selector> selectors;
    std::vector<Declaration> declarations;
};

struct Stylesheet
{
    std::vector<Rule> rules;
};

class Parser
{
public:
    explicit Parser(std::string_view input) : tokenizer(input) { advance(); }

    Stylesheet parseStylesheet()
    {
        Stylesheet sheet;
        while (tok.type != TokenType::End) {
            skipWhitespace();
            if (tok.type == TokenType::End)
                break;
            if (tok.type == TokenType::Delim && tok.text == "@") {
                skipAtRule();
                continue;
            }
            sheet.rules.push_back(parseRule());
        }
        return sheet;
    }

private:
    Tokenizer tokenizer;
    Token tok;

    void advance() { tok = tokenizer.next(); }

    bool accept(TokenType t, const std::string &s = "")
    {
        if (tok.type == t && (s.empty() || tok.text == s)) {
            advance();
            return true;
        }
        return false;
    }

    void skipWhitespace()
    {
        while (tok.type == TokenType::Whitespace)
            advance();
    }

    void skipAtRule()
    {
        while (tok.type != TokenType::End && !(tok.type == TokenType::Delim && tok.text == ";"))
            advance();
        accept(TokenType::Delim, ";");
    }

    Selector parseSelector()
    {
        Selector sel;
        sel.compounds.push_back(parseCompound());

        while (true) {
            skipWhitespace();
            if (tok.type == TokenType::Delim) {
                Combinator c;
                if (tok.text == ">")
                    c = Combinator::Child;
                else if (tok.text == "+")
                    c = Combinator::Adjacent;
                else if (tok.text == "~")
                    c = Combinator::Sibling;
                else
                    break;

                advance();
                skipWhitespace();
                sel.combinators.push_back(c);
                sel.compounds.push_back(parseCompound());
            } else {
                // whitespace combinator
                if (tok.type == TokenType::Whitespace) {
                    sel.combinators.push_back(Combinator::Descendant);
                    skipWhitespace();
                    sel.compounds.push_back(parseCompound());
                } else
                    break;
            }
        }
        return sel;
    }

    CompoundSelector parseCompound()
    {
        CompoundSelector comp;
        while (tok.type != TokenType::End) {
            if (accept(TokenType::Delim, "*")) {
                comp.parts.push_back({ SimpleSelectorType::Universal, "*", "" });
            } else if (tok.type == TokenType::Ident) {
                comp.parts.push_back({ SimpleSelectorType::Type, tok.text, "" });
                advance();
            } else if (accept(TokenType::Delim, ".")) {
                comp.parts.push_back({ SimpleSelectorType::Class, expectIdent(), "" });
            } else if (accept(TokenType::Delim, "#")) {
                comp.parts.push_back({ SimpleSelectorType::Id, expectAny(), "" });
            } else if (accept(TokenType::Delim, "[")) {
                comp.parts.push_back(parseAttribute());
            } else if (accept(TokenType::Delim, ":")) {
                comp.parts.push_back(parsePseudo());
            } else
                break;
        }
        return comp;
    }

    SimpleSelector parseAttribute()
    {
        std::string name = expectIdent();
        std::string value;
        if (accept(TokenType::Delim, "=")) {
            value = expectAny();
        }
        accept(TokenType::Delim, "]");
        return { SimpleSelectorType::Attribute, name, value };
    }

    SimpleSelector parsePseudo()
    {
        std::string name = expectIdent();
        std::string value;
        if (accept(TokenType::Delim, "(")) {
            int depth = 1;
            while (tok.type != TokenType::End && depth > 0) {
                if (tok.type == TokenType::Delim && tok.text == "(")
                    depth++;
                if (tok.type == TokenType::Delim && tok.text == ")")
                    depth--;
                if (depth > 0) {
                    value += tok.text;
                    advance();
                }
            }
            accept(TokenType::Delim, ")");
        }
        return { SimpleSelectorType::Pseudo, name, value };
    }

    std::string expectIdent()
    {
        if (tok.type != TokenType::Ident)
            throw std::runtime_error("Expected identifier");
        std::string s = tok.text;
        advance();
        return s;
    }

    std::string expectAny()
    {
        if (tok.type == TokenType::Ident || tok.type == TokenType::Number
            || tok.type == TokenType::String || tok.type == TokenType::Delim) {
            std::string s = tok.text;
            advance();
            return s;
        }
        throw std::runtime_error("Expected token");
    }

    Rule parseRule()
    {
        Rule rule;
        rule.selectors.push_back(parseSelector());
        while (accept(TokenType::Delim, ",")) {
            skipWhitespace();
            rule.selectors.push_back(parseSelector());
        }

        accept(TokenType::Delim, "{");

        while (tok.type != TokenType::End && !(tok.type == TokenType::Delim && tok.text == "}")) {
            rule.declarations.push_back(parseDeclaration());
        }

        accept(TokenType::Delim, "}");
        return rule;
    }

    Declaration parseDeclaration()
    {
        Declaration d;

        while (tok.type != TokenType::End && !(tok.type == TokenType::Delim && tok.text == ":")) {
            d.property += tok.text;
            advance();
        }

        if (!accept(TokenType::Delim, ":")) {
            while (tok.type != TokenType::End
                   && !(tok.type == TokenType::Delim && (tok.text == ";" || tok.text == "}")))
                advance();
            accept(TokenType::Delim, ";");
            return d;
        }

        while (tok.type != TokenType::End
               && !(tok.type == TokenType::Delim && (tok.text == ";" || tok.text == "}"))) {
            d.value += tok.text;
            advance();
        }

        accept(TokenType::Delim, ";");
        return d;
    }
};

void printSelector(const Selector &sel)
{
    for (size_t i = 0; i < sel.compounds.size(); i++) {
        const auto &comp = sel.compounds[i];
        for (const auto &part : comp.parts) {
            switch (part.type) {
            case SimpleSelectorType::Universal:
                std::cout << "*";
                break;
            case SimpleSelectorType::Type:
                std::cout << part.name;
                break;
            case SimpleSelectorType::Class:
                std::cout << "." << part.name;
                break;
            case SimpleSelectorType::Id:
                std::cout << "#" << part.name;
                break;
            case SimpleSelectorType::Attribute:
                std::cout << "[" << part.name;
                if (!part.value.empty())
                    std::cout << "=" << part.value;
                std::cout << "]";
                break;
            case SimpleSelectorType::Pseudo:
                std::cout << ":" << part.name;
                if (!part.value.empty())
                    std::cout << "(" << part.value << ")";
                break;
            }
        }
        if (i < sel.combinators.size()) {
            switch (sel.combinators[i]) {
            case Combinator::Descendant:
                std::cout << " ";
                break;
            case Combinator::Child:
                std::cout << " > ";
                break;
            case Combinator::Adjacent:
                std::cout << " + ";
                break;
            case Combinator::Sibling:
                std::cout << " ~ ";
                break;
            }
        }
    }
}

void printStylesheet(const Stylesheet &sheet)
{
    for (const auto &rule : sheet.rules) {
        for (size_t i = 0; i < rule.selectors.size(); i++) {
            printSelector(rule.selectors[i]);
            if (i + 1 < rule.selectors.size())
                std::cout << ", ";
        }
        std::cout << " {\n";
        for (const auto &decl : rule.declarations) {
            std::cout << "  " << decl.property << ": " << decl.value << ";";
        }
        std::cout << "}\n";
    }
}

int main()
{
    std::string css((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    Parser parser(css);
    Stylesheet sheet = parser.parseStylesheet();
    printStylesheet(sheet);
}
