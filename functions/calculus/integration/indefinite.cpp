#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <cmath>
#include <stdexcept>
#include <sstream>
#include <cctype>
#include <map>

// ═══════════════════════════════════════════════════════════════
//  Expression Tree — nodes representing symbolic math expressions
// ═══════════════════════════════════════════════════════════════

enum class NodeType {
    NUMBER, VARIABLE, ADD, SUB, MUL, DIV, POW, NEG,
    SIN, COS, TAN, EXP, LN, SQRT
};

struct Expr {
    NodeType type;
    double value;           // for NUMBER
    std::string var;        // for VARIABLE
    std::shared_ptr<Expr> left, right;  // children

    // Constructors
    static std::shared_ptr<Expr> num(double v) {
        auto e = std::make_shared<Expr>();
        e->type = NodeType::NUMBER; e->value = v; return e;
    }
    static std::shared_ptr<Expr> variable(const std::string& name) {
        auto e = std::make_shared<Expr>();
        e->type = NodeType::VARIABLE; e->var = name; return e;
    }
    static std::shared_ptr<Expr> binop(NodeType t,
        std::shared_ptr<Expr> l, std::shared_ptr<Expr> r) {
        auto e = std::make_shared<Expr>();
        e->type = t; e->left = l; e->right = r; return e;
    }
    static std::shared_ptr<Expr> unary(NodeType t, std::shared_ptr<Expr> child) {
        auto e = std::make_shared<Expr>();
        e->type = t; e->left = child; return e;
    }
};

using ExprPtr = std::shared_ptr<Expr>;

// ─── Helpers ──────────────────────────────────────────────────

bool isNum(ExprPtr e, double v) {
    return e && e->type == NodeType::NUMBER && e->value == v;
}
bool isNum(ExprPtr e) { return e && e->type == NodeType::NUMBER; }
bool isVar(ExprPtr e, const std::string& v = "") {
    if (!e || e->type != NodeType::VARIABLE) return false;
    return v.empty() || e->var == v;
}

ExprPtr makeAdd(ExprPtr a, ExprPtr b) {
    if (isNum(a, 0)) return b;
    if (isNum(b, 0)) return a;
    if (isNum(a) && isNum(b)) return Expr::num(a->value + b->value);
    return Expr::binop(NodeType::ADD, a, b);
}
ExprPtr makeSub(ExprPtr a, ExprPtr b) {
    if (isNum(b, 0)) return a;
    if (isNum(a) && isNum(b)) return Expr::num(a->value - b->value);
    return Expr::binop(NodeType::SUB, a, b);
}
ExprPtr makeMul(ExprPtr a, ExprPtr b) {
    if (isNum(a, 0) || isNum(b, 0)) return Expr::num(0);
    if (isNum(a, 1)) return b;
    if (isNum(b, 1)) return a;
    if (isNum(a) && isNum(b)) return Expr::num(a->value * b->value);
    return Expr::binop(NodeType::MUL, a, b);
}
ExprPtr makeDiv(ExprPtr a, ExprPtr b) {
    if (isNum(b, 1)) return a;
    if (isNum(a) && isNum(b) && b->value != 0)
        return Expr::num(a->value / b->value);
    return Expr::binop(NodeType::DIV, a, b);
}
ExprPtr makePow(ExprPtr base, ExprPtr exp) {
    if (isNum(exp, 0)) return Expr::num(1);
    if (isNum(exp, 1)) return base;
    if (isNum(base, 0)) return Expr::num(0);
    if (isNum(base, 1)) return Expr::num(1);
    if (isNum(base) && isNum(exp))
        return Expr::num(std::pow(base->value, exp->value));
    return Expr::binop(NodeType::POW, base, exp);
}
ExprPtr makeNeg(ExprPtr a) {
    if (isNum(a)) return Expr::num(-a->value);
    return Expr::unary(NodeType::NEG, a);
}

// ═══════════════════════════════════════════════════════════════
//  Pretty Printer
// ═══════════════════════════════════════════════════════════════

std::string toString(ExprPtr e, int parentPrec = 0);

int precedence(NodeType t) {
    switch (t) {
        case NodeType::ADD: case NodeType::SUB: return 1;
        case NodeType::MUL: case NodeType::DIV: return 2;
        case NodeType::POW: return 3;
        case NodeType::NEG: return 4;
        default: return 10;
    }
}

std::string fmtNum(double v) {
    if (v == std::floor(v) && std::abs(v) < 1e12) {
        std::ostringstream ss;
        ss << (long long)v;
        return ss.str();
    }
    std::ostringstream ss;
    ss << v;
    return ss.str();
}

std::string toString(ExprPtr e, int parentPrec) {
    if (!e) return "0";
    int prec = precedence(e->type);
    bool paren = prec < parentPrec;
    std::string result;

    switch (e->type) {
        case NodeType::NUMBER:   result = fmtNum(e->value); break;
        case NodeType::VARIABLE: result = e->var; break;
        case NodeType::ADD:
            result = toString(e->left, prec) + " + " + toString(e->right, prec);
            break;
        case NodeType::SUB:
            result = toString(e->left, prec) + " - " + toString(e->right, prec + 1);
            break;
        case NodeType::MUL: {
            std::string l = toString(e->left, prec);
            std::string r = toString(e->right, prec);
            // Omit * when left is a number and right is a variable or function
            if (isNum(e->left) || (e->right && e->right->type != NodeType::NUMBER))
                result = l + "*" + r;
            else
                result = l + "*" + r;
            break;
        }
        case NodeType::DIV:
            result = toString(e->left, prec) + "/" + toString(e->right, prec + 1);
            break;
        case NodeType::POW:
            result = toString(e->left, prec + 1) + "^" + toString(e->right, prec);
            break;
        case NodeType::NEG:
            result = "-" + toString(e->left, prec);
            break;
        case NodeType::SIN:
            result = "sin(" + toString(e->left, 0) + ")"; break;
        case NodeType::COS:
            result = "cos(" + toString(e->left, 0) + ")"; break;
        case NodeType::TAN:
            result = "tan(" + toString(e->left, 0) + ")"; break;
        case NodeType::EXP:
            result = "exp(" + toString(e->left, 0) + ")"; break;
        case NodeType::LN:
            result = "ln(" + toString(e->left, 0) + ")"; break;
        case NodeType::SQRT:
            result = "sqrt(" + toString(e->left, 0) + ")"; break;
        default: result = "?";
    }
    if (paren) return "(" + result + ")";
    return result;
}

// ═══════════════════════════════════════════════════════════════
//  Parser  (recursive descent)
//  Grammar:
//    expr   → term (('+' | '-') term)*
//    term   → factor (('*' | '/') factor)*
//    factor → unary ('^' factor)?
//    unary  → '-' unary | primary
//    primary→ NUMBER | IDENT ('(' expr ')')? | '(' expr ')'
// ═══════════════════════════════════════════════════════════════

struct Parser {
    std::string src;
    size_t pos = 0;

    Parser(const std::string& s) : src(s) {}

    void skipWS() { while (pos < src.size() && std::isspace(src[pos])) ++pos; }

    char peek() { skipWS(); return pos < src.size() ? src[pos] : '\0'; }
    char consume() { skipWS(); return pos < src.size() ? src[pos++] : '\0'; }
    bool match(char c) { if (peek() == c) { consume(); return true; } return false; }

    ExprPtr parseExpr() {
        auto lhs = parseTerm();
        while (true) {
            if (match('+')) lhs = makeAdd(lhs, parseTerm());
            else if (match('-')) lhs = makeSub(lhs, parseTerm());
            else break;
        }
        return lhs;
    }

    ExprPtr parseTerm() {
        auto lhs = parseFactor();
        while (true) {
            if (match('*')) lhs = makeMul(lhs, parseFactor());
            else if (match('/')) lhs = makeDiv(lhs, parseFactor());
            else break;
        }
        return lhs;
    }

    ExprPtr parseFactor() {
        auto base = parseUnary();
        if (match('^')) return makePow(base, parseFactor());
        return base;
    }

    ExprPtr parseUnary() {
        if (match('-')) return makeNeg(parseUnary());
        return parsePrimary();
    }

    ExprPtr parsePrimary() {
        skipWS();
        // Number
        if (std::isdigit(peek()) || peek() == '.') {
            size_t start = pos; skipWS();
            while (pos < src.size() && (std::isdigit(src[pos]) || src[pos] == '.')) ++pos;
            return Expr::num(std::stod(src.substr(start, pos - start)));
        }
        // Identifier or function
        if (std::isalpha(peek()) || peek() == '_') {
            size_t start = pos; skipWS();
            while (pos < src.size() && (std::isalnum(src[pos]) || src[pos] == '_')) ++pos;
            std::string name = src.substr(start, pos - start);
            if (match('(')) {
                auto arg = parseExpr();
                if (!match(')')) throw std::runtime_error("Expected ')'");
                static const std::map<std::string, NodeType> funcs = {
                    {"sin", NodeType::SIN}, {"cos", NodeType::COS},
                    {"tan", NodeType::TAN}, {"exp", NodeType::EXP},
                    {"ln",  NodeType::LN},  {"log", NodeType::LN},
                    {"sqrt",NodeType::SQRT}
                };
                auto it = funcs.find(name);
                if (it == funcs.end())
                    throw std::runtime_error("Unknown function: " + name);
                return Expr::unary(it->second, arg);
            }
            // Could be 'e' constant
            if (name == "e") return Expr::num(M_E);
            if (name == "pi") return Expr::num(M_PI);
            return Expr::variable(name);
        }
        // Parenthesized
        if (match('(')) {
            auto e = parseExpr();
            if (!match(')')) throw std::runtime_error("Expected ')'");
            return e;
        }
        throw std::runtime_error(std::string("Unexpected character: ") + peek());
    }
};

// ═══════════════════════════════════════════════════════════════
//  Symbolic Integrator
//  Integrates with respect to a variable (default "x")
//  Returns nullptr if the integral is not known
// ═══════════════════════════════════════════════════════════════

// Forward declaration
ExprPtr integrate(ExprPtr e, const std::string& var);

// Does expression contain the variable?
bool contains(ExprPtr e, const std::string& var) {
    if (!e) return false;
    if (e->type == NodeType::VARIABLE) return e->var == var;
    return contains(e->left, var) || contains(e->right, var);
}

ExprPtr integrate(ExprPtr e, const std::string& var) {
    if (!e) return Expr::num(0);

    // ── Constant (no var) ─────────────────────────────────────
    // ∫ c dx = c*x
    if (!contains(e, var)) {
        return makeMul(e, Expr::variable(var));
    }

    switch (e->type) {

    // ── Variable ─────────────────────────────────────────────
    // ∫ x dx = x^2 / 2
    case NodeType::VARIABLE:
        if (e->var == var)
            return makeDiv(makePow(Expr::variable(var), Expr::num(2)), Expr::num(2));
        return makeMul(e, Expr::variable(var));

    // ── Negation ─────────────────────────────────────────────
    // ∫ -f dx = -(∫ f dx)
    case NodeType::NEG: {
        auto inner = integrate(e->left, var);
        if (!inner) return nullptr;
        return makeNeg(inner);
    }

    // ── Addition / Subtraction ───────────────────────────────
    // ∫ (f ± g) dx = ∫f dx ± ∫g dx
    case NodeType::ADD:
    case NodeType::SUB: {
        auto l = integrate(e->left, var);
        auto r = integrate(e->right, var);
        if (!l || !r) return nullptr;
        return e->type == NodeType::ADD ? makeAdd(l, r) : makeSub(l, r);
    }

    // ── Multiplication ───────────────────────────────────────
    case NodeType::MUL: {
        bool lHas = contains(e->left, var);
        bool rHas = contains(e->right, var);

        // ∫ c * f(x) dx = c * ∫ f(x) dx
        if (!lHas) {
            auto inner = integrate(e->right, var);
            if (!inner) return nullptr;
            return makeMul(e->left, inner);
        }
        if (!rHas) {
            auto inner = integrate(e->left, var);
            if (!inner) return nullptr;
            return makeMul(e->right, inner);
        }
        // Both sides contain var — try special patterns
        // ∫ x * x^n  handled via POW below when simplified
        // ∫ x * ln(x) = x^2/2 * ln(x) - x^2/4
        if (isVar(e->left, var) &&
            e->right->type == NodeType::LN &&
            isVar(e->right->left, var)) {
            auto x = Expr::variable(var);
            return makeSub(
                makeMul(makeDiv(makePow(x, Expr::num(2)), Expr::num(2)),
                        Expr::unary(NodeType::LN, x)),
                makeDiv(makePow(x, Expr::num(2)), Expr::num(4)));
        }
        return nullptr; // Cannot integrate general product symbolically
    }

    // ── Division ─────────────────────────────────────────────
    case NodeType::DIV: {
        // ∫ f(x)/c dx = (1/c) * ∫ f(x) dx
        if (!contains(e->right, var)) {
            auto inner = integrate(e->left, var);
            if (!inner) return nullptr;
            return makeDiv(inner, e->right);
        }
        // ∫ 1/x dx = ln|x|
        if (isNum(e->left, 1) && isVar(e->right, var))
            return Expr::unary(NodeType::LN, Expr::variable(var));
        // ∫ c/x dx = c*ln|x|
        if (isNum(e->left) && isVar(e->right, var))
            return makeMul(e->left, Expr::unary(NodeType::LN, Expr::variable(var)));
        // ∫ 1/x^n dx = x^(1-n)/(1-n)
        if (isNum(e->left, 1) &&
            e->right->type == NodeType::POW &&
            isVar(e->right->left, var) &&
            isNum(e->right->right)) {
            double n = e->right->right->value;
            double newExp = 1.0 - n;
            if (newExp == 0) return Expr::unary(NodeType::LN, Expr::variable(var));
            return makeDiv(makePow(Expr::variable(var), Expr::num(newExp)),
                           Expr::num(newExp));
        }
        return nullptr;
    }

    // ── Power ────────────────────────────────────────────────
    case NodeType::POW: {
        ExprPtr base = e->left, exp = e->right;

        // ∫ x^n dx = x^(n+1)/(n+1),  n ≠ -1
        if (isVar(base, var) && isNum(exp)) {
            double n = exp->value;
            if (n == -1)
                return Expr::unary(NodeType::LN, Expr::variable(var));
            double newExp = n + 1.0;
            return makeDiv(makePow(Expr::variable(var), Expr::num(newExp)),
                           Expr::num(newExp));
        }
        // ∫ a^x dx = a^x / ln(a)
        if (isNum(base) && isVar(exp, var)) {
            double a = base->value;
            if (a <= 0) return nullptr;
            return makeDiv(makePow(base, Expr::variable(var)),
                           Expr::num(std::log(a)));
        }
        // ∫ e^x dx = e^x  (base is e)
        if (isNum(base) && std::abs(base->value - M_E) < 1e-12 && isVar(exp, var))
            return Expr::binop(NodeType::POW, Expr::num(M_E), Expr::variable(var));

        // ∫ e^(cx) dx = e^(cx)/c
        if (isNum(base) && std::abs(base->value - M_E) < 1e-12) {
            // exp is linear in var?
            if (exp->type == NodeType::MUL && isNum(exp->left) && isVar(exp->right, var)) {
                double c = exp->left->value;
                return makeDiv(makePow(base, exp), Expr::num(c));
            }
            if (exp->type == NodeType::MUL && isNum(exp->right) && isVar(exp->left, var)) {
                double c = exp->right->value;
                return makeDiv(makePow(base, exp), Expr::num(c));
            }
        }
        // ∫ (cx)^n dx = (cx)^(n+1) / (c*(n+1))
        if (exp->type == NodeType::NUMBER &&
            base->type == NodeType::MUL &&
            isNum(base->left) && isVar(base->right, var)) {
            double c = base->left->value;
            double n = exp->value;
            if (n == -1)
                return makeDiv(Expr::unary(NodeType::LN,
                               Expr::binop(NodeType::MUL, base->left, Expr::variable(var))),
                               base->left);
            double np1 = n + 1;
            return makeDiv(makePow(base, Expr::num(np1)), Expr::num(c * np1));
        }
        return nullptr;
    }

    // ── exp(x) ───────────────────────────────────────────────
    // ∫ exp(x) dx = exp(x)
    case NodeType::EXP: {
        if (isVar(e->left, var))
            return Expr::unary(NodeType::EXP, Expr::variable(var));
        // ∫ exp(cx) dx = exp(cx)/c
        if (e->left->type == NodeType::MUL) {
            if (isNum(e->left->left) && isVar(e->left->right, var)) {
                double c = e->left->left->value;
                return makeDiv(Expr::unary(NodeType::EXP, e->left), Expr::num(c));
            }
            if (isNum(e->left->right) && isVar(e->left->left, var)) {
                double c = e->left->right->value;
                return makeDiv(Expr::unary(NodeType::EXP, e->left), Expr::num(c));
            }
        }
        return nullptr;
    }

    // ── Trig ─────────────────────────────────────────────────
    // ∫ sin(x) dx = -cos(x)
    case NodeType::SIN: {
        if (isVar(e->left, var))
            return makeNeg(Expr::unary(NodeType::COS, Expr::variable(var)));
        // ∫ sin(cx) dx = -cos(cx)/c
        if (e->left->type == NodeType::MUL) {
            ExprPtr cNode, xNode;
            if (isNum(e->left->left) && isVar(e->left->right, var)) {
                cNode = e->left->left; xNode = e->left;
            } else if (isNum(e->left->right) && isVar(e->left->left, var)) {
                cNode = e->left->right; xNode = e->left;
            }
            if (cNode)
                return makeDiv(makeNeg(Expr::unary(NodeType::COS, xNode)), cNode);
        }
        return nullptr;
    }
    // ∫ cos(x) dx = sin(x)
    case NodeType::COS: {
        if (isVar(e->left, var))
            return Expr::unary(NodeType::SIN, Expr::variable(var));
        // ∫ cos(cx) dx = sin(cx)/c
        if (e->left->type == NodeType::MUL) {
            ExprPtr cNode, xNode;
            if (isNum(e->left->left) && isVar(e->left->right, var)) {
                cNode = e->left->left; xNode = e->left;
            } else if (isNum(e->left->right) && isVar(e->left->left, var)) {
                cNode = e->left->right; xNode = e->left;
            }
            if (cNode)
                return makeDiv(Expr::unary(NodeType::SIN, xNode), cNode);
        }
        return nullptr;
    }
    // ∫ tan(x) dx = -ln|cos(x)|
    case NodeType::TAN: {
        if (isVar(e->left, var))
            return makeNeg(Expr::unary(NodeType::LN,
                           Expr::unary(NodeType::COS, Expr::variable(var))));
        return nullptr;
    }

    // ── Logarithm ────────────────────────────────────────────
    // ∫ ln(x) dx = x*ln(x) - x
    case NodeType::LN: {
        if (isVar(e->left, var)) {
            auto x = Expr::variable(var);
            return makeSub(makeMul(x, Expr::unary(NodeType::LN, x)), x);
        }
        // ∫ ln(cx) dx = x*ln(cx) - x
        if (e->left->type == NodeType::MUL &&
            isNum(e->left->left) && isVar(e->left->right, var)) {
            auto x = Expr::variable(var);
            return makeSub(makeMul(x, Expr::unary(NodeType::LN, e->left)), x);
        }
        return nullptr;
    }

    // ── sqrt(x) ──────────────────────────────────────────────
    // ∫ sqrt(x) dx = (2/3) * x^(3/2)
    case NodeType::SQRT: {
        if (isVar(e->left, var)) {
            return makeMul(makeDiv(Expr::num(2), Expr::num(3)),
                           makePow(Expr::variable(var), Expr::num(1.5)));
        }
        return nullptr;
    }

    default:
        return nullptr;
    }
}

// ═══════════════════════════════════════════════════════════════
//  Main — REPL
// ═══════════════════════════════════════════════════════════════

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║   Symbolic Indefinite Integrator  v1.0       ║\n";
    std::cout << "║   Supported: polynomials, trig, exp, ln,     ║\n";
    std::cout << "║             sqrt, constants, compositions     ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";
    std::cout << "Type an expression and the variable to integrate.\n";
    std::cout << "Type 'quit' to exit.\n\n";

    std::cout << "Examples:\n";
    std::cout << "  f(x) = x^3 + 2*x - 5\n";
    std::cout << "  f(x) = sin(x) + cos(2*x)\n";
    std::cout << "  f(x) = exp(3*x)\n";
    std::cout << "  f(x) = ln(x)\n";
    std::cout << "  f(x) = 1/x\n";
    std::cout << "  f(x) = sqrt(x)\n\n";

    while (true) {
        std::cout << "f(x) = ";
        std::string line;
        std::getline(std::cin, line);
        if (line == "quit" || line == "exit" || std::cin.eof()) break;
        if (line.empty()) continue;

        std::cout << "Variable (default x): ";
        std::string varLine;
        std::getline(std::cin, varLine);
        if (varLine.empty()) varLine = "x";

        try {
            Parser parser(line);
            ExprPtr expr = parser.parseExpr();

            std::cout << "\n  f(" << varLine << ")  =  " << toString(expr) << "\n";

            ExprPtr result = integrate(expr, varLine);

            if (result) {
                std::cout << "  ∫f d" << varLine << "  =  "
                          << toString(result) << "  +  C\n\n";
            } else {
                std::cout << "  ∫f d" << varLine << "  =  "
                          << "[Cannot integrate symbolically — try a CAS]\n\n";
            }
        } catch (const std::exception& ex) {
            std::cerr << "  Parse error: " << ex.what() << "\n\n";
        }
    }

    std::cout << "Goodbye.\n";
    return 0;
}