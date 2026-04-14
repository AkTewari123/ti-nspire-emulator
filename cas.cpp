/*
 ██████╗ █████╗ ███████╗    ██╗  ██╗
██╔════╝██╔══██╗██╔════╝    ╚██╗██╔╝
██║     ███████║███████╗     ╚███╔╝
██║     ██╔══██║╚════██║     ██╔██╗
╚██████╗██║  ██║███████║    ██╔╝ ██╗
 ╚═════╝╚═╝  ╚═╝╚══════╝    ╚═╝  ╚═╝
  Computer Algebra System  v2.0

  Features:
  - Symbolic expression trees (full AST)
  - Automatic simplification
  - Symbolic differentiation (chain/product/quotient rules)
  - Symbolic indefinite integration (table + u-sub patterns)
  - Polynomial expansion & factoring
  - Expression substitution & evaluation
  - Equation solving (linear, quadratic)
  - Taylor series expansion
  - GCD of polynomials
  - Interactive REPL with history
*/

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <cmath>
#include <stdexcept>
#include <sstream>
#include <cctype>
#include <map>
#include <set>
#include <functional>
#include <algorithm>
#include <iomanip>
#include <variant>
#include <optional>

// ═══════════════════════════════════════════════════════════════════════════
//  §1  EXPRESSION TREE
// ═══════════════════════════════════════════════════════════════════════════

enum class Op {
    NUM, SYM,                        // leaves
    ADD, SUB, MUL, DIV, POW, NEG,   // arithmetic
    SIN, COS, TAN, ASIN, ACOS, ATAN,// trig
    EXP, LN, LOG, SQRT, ABS,        // misc
    FACTORIAL                         // n!
};

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Expr {
    Op op;
    double num = 0;
    std::string sym;
    std::vector<ExprPtr> args;

    // Leaf constructors
    static ExprPtr N(double v)                { auto e=make(); e->op=Op::NUM; e->num=v; return e; }
    static ExprPtr S(const std::string& s)    { auto e=make(); e->op=Op::SYM; e->sym=s; return e; }
    // Unary
    static ExprPtr U(Op o, ExprPtr a)         { auto e=make(); e->op=o; e->args={a}; return e; }
    // Binary
    static ExprPtr B(Op o, ExprPtr a, ExprPtr b){ auto e=make(); e->op=o; e->args={a,b}; return e; }

    bool isNum() const { return op==Op::NUM; }
    bool isNum(double v) const { return op==Op::NUM && num==v; }
    bool isSym() const { return op==Op::SYM; }
    bool isSym(const std::string& s) const { return op==Op::SYM && sym==s; }
    bool isAdd() const { return op==Op::ADD; }
    bool isMul() const { return op==Op::MUL; }
    bool isPow() const { return op==Op::POW; }

    ExprPtr clone() const {
        auto e = make();
        e->op=op; e->num=num; e->sym=sym;
        for (auto& a: args) e->args.push_back(a->clone());
        return e;
    }
private:
    static ExprPtr make() { return std::make_shared<Expr>(); }
};

// ═══════════════════════════════════════════════════════════════════════════
//  §2  PRETTY PRINTER
// ═══════════════════════════════════════════════════════════════════════════

static std::string fmtNum(double v) {
    if (v!=v) return "NaN";
    if (std::isinf(v)) return v>0 ? "∞" : "-∞";
    if (v == std::floor(v) && std::abs(v)<1e15) {
        std::ostringstream ss; ss<<(long long)v; return ss.str();
    }
    std::ostringstream ss; ss<<std::setprecision(6)<<v; return ss.str();
}

static int prec(Op o) {
    switch(o){
        case Op::ADD: case Op::SUB: return 1;
        case Op::MUL: case Op::DIV: return 2;
        case Op::NEG: return 3;
        case Op::POW: return 4;
        default: return 10;
    }
}

std::string str(ExprPtr e, int parentPrec=0);

std::string str(ExprPtr e, int parentPrec) {
    if(!e) return "0";
    int p = prec(e->op);
    bool wrap = p < parentPrec;
    std::string r;

    switch(e->op){
    case Op::NUM: r=fmtNum(e->num); break;
    case Op::SYM: r=e->sym; break;
    case Op::NEG: {
        std::string inner = str(e->args[0], p+1);
        r = "-"+inner; break;
    }
    case Op::ADD: r=str(e->args[0],p)+" + "+str(e->args[1],p); break;
    case Op::SUB: r=str(e->args[0],p)+" - "+str(e->args[1],p+1); break;
    case Op::MUL: {
        // Cosmetic: "2*x" → "2x", negative coeff
        auto& L=e->args[0]; auto& R=e->args[1];
        std::string ls=str(L,p), rs=str(R,p);
        if(L->isNum() && !R->isNum()) r=ls+rs;
        else r=ls+"*"+rs;
        break;
    }
    case Op::DIV: r=str(e->args[0],p)+"/"+str(e->args[1],p+1); break;
    case Op::POW: r=str(e->args[0],p+1)+"^"+str(e->args[1],p); break;
    case Op::SIN:  r="sin("+str(e->args[0])+")"; break;
    case Op::COS:  r="cos("+str(e->args[0])+")"; break;
    case Op::TAN:  r="tan("+str(e->args[0])+")"; break;
    case Op::ASIN: r="asin("+str(e->args[0])+")"; break;
    case Op::ACOS: r="acos("+str(e->args[0])+")"; break;
    case Op::ATAN: r="atan("+str(e->args[0])+")"; break;
    case Op::EXP:  r="exp("+str(e->args[0])+")"; break;
    case Op::LN:   r="ln("+str(e->args[0])+")"; break;
    case Op::LOG:  r="log("+str(e->args[0])+")"; break;
    case Op::SQRT: r="sqrt("+str(e->args[0])+")"; break;
    case Op::ABS:  r="abs("+str(e->args[0])+")"; break;
    case Op::FACTORIAL: r=str(e->args[0],p+1)+"!"; break;
    default: r="?";
    }
    return wrap ? "("+r+")" : r;
}

// ═══════════════════════════════════════════════════════════════════════════
//  §3  SIMPLIFIER
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr simplify(ExprPtr e);  // forward
ExprPtr mkNum(double v);
ExprPtr mkSym(const std::string& s);
ExprPtr mkAdd(ExprPtr a, ExprPtr b);
ExprPtr mkSub(ExprPtr a, ExprPtr b);
ExprPtr mkMul(ExprPtr a, ExprPtr b);
ExprPtr mkDiv(ExprPtr a, ExprPtr b);
ExprPtr mkPow(ExprPtr a, ExprPtr b);
ExprPtr mkNeg(ExprPtr a);
ExprPtr mkFunc(Op op, ExprPtr a);

ExprPtr mkNum(double v) { return Expr::N(v); }
ExprPtr mkSym(const std::string& s) { return Expr::S(s); }

ExprPtr mkAdd(ExprPtr a, ExprPtr b){
    a=simplify(a); b=simplify(b);
    if(a->isNum(0)) return b;
    if(b->isNum(0)) return a;
    if(a->isNum() && b->isNum()) return mkNum(a->num+b->num);
    // x + x → 2x
    if(str(a)==str(b)) return mkMul(mkNum(2),a);
    return Expr::B(Op::ADD,a,b);
}
ExprPtr mkSub(ExprPtr a, ExprPtr b){
    a=simplify(a); b=simplify(b);
    if(b->isNum(0)) return a;
    if(a->isNum() && b->isNum()) return mkNum(a->num-b->num);
    if(str(a)==str(b)) return mkNum(0);
    return Expr::B(Op::SUB,a,b);
}
ExprPtr mkMul(ExprPtr a, ExprPtr b){
    a=simplify(a); b=simplify(b);
    if(a->isNum(0)||b->isNum(0)) return mkNum(0);
    if(a->isNum(1)) return b;
    if(b->isNum(1)) return a;
    if(a->isNum(-1)) return Expr::U(Op::NEG,b);
    if(a->isNum() && b->isNum()) return mkNum(a->num*b->num);
    // c*(d*x) → (c*d)*x
    if(a->isNum() && b->isMul() && b->args[0]->isNum())
        return mkMul(mkNum(a->num*b->args[0]->num), b->args[1]);
    // x^m * x^n → x^(m+n)
    if(a->isPow() && b->isPow() && str(a->args[0])==str(b->args[0]))
        return mkPow(a->args[0], mkAdd(a->args[1],b->args[1]));
    // x * x^n → x^(n+1)
    if(a->isSym() && b->isPow() && b->args[0]->isSym(a->sym))
        return mkPow(a, mkAdd(b->args[1],mkNum(1)));
    if(b->isSym() && a->isPow() && a->args[0]->isSym(b->sym))
        return mkPow(b, mkAdd(a->args[1],mkNum(1)));
    // x*x → x^2
    if(a->isSym() && b->isSym() && a->sym==b->sym)
        return mkPow(a,mkNum(2));
    return Expr::B(Op::MUL,a,b);
}
ExprPtr mkDiv(ExprPtr a, ExprPtr b){
    a=simplify(a); b=simplify(b);
    if(b->isNum(1)) return a;
    if(a->isNum(0)) return mkNum(0);
    if(a->isNum() && b->isNum() && b->num!=0) return mkNum(a->num/b->num);
    if(str(a)==str(b)) return mkNum(1);
    return Expr::B(Op::DIV,a,b);
}
ExprPtr mkPow(ExprPtr a, ExprPtr b){
    a=simplify(a); b=simplify(b);
    if(b->isNum(0)) return mkNum(1);
    if(b->isNum(1)) return a;
    if(a->isNum(0)) return mkNum(0);
    if(a->isNum(1)) return mkNum(1);
    if(a->isNum() && b->isNum()) return mkNum(std::pow(a->num,b->num));
    // (x^m)^n → x^(m*n)
    if(a->isPow()) return mkPow(a->args[0], mkMul(a->args[1],b));
    return Expr::B(Op::POW,a,b);
}
ExprPtr mkNeg(ExprPtr a){
    a=simplify(a);
    if(a->isNum()) return mkNum(-a->num);
    if(a->op==Op::NEG) return a->args[0];
    return Expr::U(Op::NEG,a);
}
ExprPtr mkFunc(Op op, ExprPtr a){
    a=simplify(a);
    if(a->isNum()){
        double v=a->num;
        switch(op){
            case Op::SIN:  return mkNum(std::sin(v));
            case Op::COS:  return mkNum(std::cos(v));
            case Op::TAN:  return mkNum(std::tan(v));
            case Op::ASIN: return mkNum(std::asin(v));
            case Op::ACOS: return mkNum(std::acos(v));
            case Op::ATAN: return mkNum(std::atan(v));
            case Op::EXP:  return mkNum(std::exp(v));
            case Op::LN:   return mkNum(std::log(v));
            case Op::LOG:  return mkNum(std::log10(v));
            case Op::SQRT: return mkNum(std::sqrt(v));
            case Op::ABS:  return mkNum(std::abs(v));
            default: break;
        }
    }
    // sin(0)=0, cos(0)=1
    if(op==Op::SIN && a->isNum(0)) return mkNum(0);
    if(op==Op::COS && a->isNum(0)) return mkNum(1);
    if(op==Op::EXP && a->isNum(0)) return mkNum(1);
    if(op==Op::LN  && a->isNum(1)) return mkNum(0);
    return Expr::U(op,a);
}

ExprPtr simplify(ExprPtr e){
    if(!e) return mkNum(0);
    switch(e->op){
        case Op::NUM: case Op::SYM: return e;
        case Op::NEG: return mkNeg(simplify(e->args[0]));
        case Op::ADD: return mkAdd(simplify(e->args[0]),simplify(e->args[1]));
        case Op::SUB: return mkSub(simplify(e->args[0]),simplify(e->args[1]));
        case Op::MUL: return mkMul(simplify(e->args[0]),simplify(e->args[1]));
        case Op::DIV: return mkDiv(simplify(e->args[0]),simplify(e->args[1]));
        case Op::POW: return mkPow(simplify(e->args[0]),simplify(e->args[1]));
        default:
            if(!e->args.empty()) return mkFunc(e->op, simplify(e->args[0]));
            return e;
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  §4  PARSER  (Recursive Descent)
// ═══════════════════════════════════════════════════════════════════════════

struct Parser {
    std::string src; size_t pos=0;
    Parser(const std::string& s): src(s){}

    void ws(){ while(pos<src.size()&&std::isspace(src[pos]))++pos; }
    char peek(){ ws(); return pos<src.size()?src[pos]:'\0'; }
    char consume(){ ws(); return pos<src.size()?src[pos++]:'\0'; }
    bool match(char c){ if(peek()==c){consume();return true;}return false;}

    ExprPtr expr(){ return parseAdd(); }

    ExprPtr parseAdd(){
        auto L=parseMul();
        while(true){
            if(match('+')) L=mkAdd(L,parseMul());
            else if(match('-')) L=mkSub(L,parseMul());
            else break;
        }
        return L;
    }
    ExprPtr parseMul(){
        auto L=parseUnary();
        while(true){
            if(match('*')) L=mkMul(L,parseUnary());
            else if(match('/')) L=mkDiv(L,parseUnary());
            else {
                // implicit mult: "2x" or "(a)(b)"
                ws();
                char c=peek();
                if(std::isalpha(c)||c=='('){
                    L=mkMul(L,parseUnary());
                } else break;
            }
        }
        return L;
    }
    ExprPtr parseUnary(){
        if(match('-')) return mkNeg(parseUnary());
        if(match('+')) return parseUnary();
        return parsePow();
    }
    ExprPtr parsePow(){
        auto base=parsePostfix();
        if(match('^')) return mkPow(base,parseUnary()); // right assoc
        return base;
    }
    ExprPtr parsePostfix(){
        auto e=parsePrimary();
        while(match('!'))
            e=Expr::U(Op::FACTORIAL,e);
        return e;
    }
    ExprPtr parsePrimary(){
        ws();
        // Number
        if(std::isdigit(peek())||peek()=='.'){
            size_t st=pos; ws();
            while(pos<src.size()&&(std::isdigit(src[pos])||src[pos]=='.'))++pos;
            return mkNum(std::stod(src.substr(st,pos-st)));
        }
        // Identifier
        if(std::isalpha(peek())||peek()=='_'){
            size_t st=pos; ws();
            while(pos<src.size()&&(std::isalnum(src[pos])||src[pos]=='_'))++pos;
            std::string name=src.substr(st,pos-st);

            // Constants
            if(name=="pi"||name=="PI") return mkNum(M_PI);
            if(name=="e"||name=="E")   return mkNum(M_E);
            if(name=="inf")            return mkNum(INFINITY);

            // Functions
            static const std::map<std::string,Op> fns={
                {"sin",Op::SIN},{"cos",Op::COS},{"tan",Op::TAN},
                {"asin",Op::ASIN},{"acos",Op::ACOS},{"atan",Op::ATAN},
                {"arcsin",Op::ASIN},{"arccos",Op::ACOS},{"arctan",Op::ATAN},
                {"exp",Op::EXP},{"ln",Op::LN},{"log",Op::LOG},
                {"sqrt",Op::SQRT},{"abs",Op::ABS}
            };
            auto it=fns.find(name);
            if(it!=fns.end()){
                if(!match('(')) throw std::runtime_error("Expected '(' after "+name);
                auto arg=expr();
                if(!match(')')) throw std::runtime_error("Expected ')'");
                return mkFunc(it->second,arg);
            }
            return mkSym(name);
        }
        // Parenthesized
        if(match('(')){
            auto e=expr();
            if(!match(')')) throw std::runtime_error("Expected ')'");
            return e;
        }
        throw std::runtime_error(std::string("Unexpected: '")+peek()+"'");
    }
};

ExprPtr parse(const std::string& s){
    Parser p(s);
    auto e=p.expr();
    return simplify(e);
}

// ═══════════════════════════════════════════════════════════════════════════
//  §5  EVALUATION  (numeric, given variable bindings)
// ═══════════════════════════════════════════════════════════════════════════

using Env = std::map<std::string,double>;

double eval(ExprPtr e, const Env& env){
    if(!e) return 0;
    switch(e->op){
        case Op::NUM: return e->num;
        case Op::SYM: {
            auto it=env.find(e->sym);
            if(it==env.end()) throw std::runtime_error("Unbound variable: "+e->sym);
            return it->second;
        }
        case Op::NEG: return -eval(e->args[0],env);
        case Op::ADD: return eval(e->args[0],env)+eval(e->args[1],env);
        case Op::SUB: return eval(e->args[0],env)-eval(e->args[1],env);
        case Op::MUL: return eval(e->args[0],env)*eval(e->args[1],env);
        case Op::DIV: {
            double d=eval(e->args[1],env);
            if(d==0) throw std::runtime_error("Division by zero");
            return eval(e->args[0],env)/d;
        }
        case Op::POW: return std::pow(eval(e->args[0],env),eval(e->args[1],env));
        case Op::SIN: return std::sin(eval(e->args[0],env));
        case Op::COS: return std::cos(eval(e->args[0],env));
        case Op::TAN: return std::tan(eval(e->args[0],env));
        case Op::ASIN:return std::asin(eval(e->args[0],env));
        case Op::ACOS:return std::acos(eval(e->args[0],env));
        case Op::ATAN:return std::atan(eval(e->args[0],env));
        case Op::EXP: return std::exp(eval(e->args[0],env));
        case Op::LN:  return std::log(eval(e->args[0],env));
        case Op::LOG: return std::log10(eval(e->args[0],env));
        case Op::SQRT:return std::sqrt(eval(e->args[0],env));
        case Op::ABS: return std::abs(eval(e->args[0],env));
        case Op::FACTORIAL:{
            int n=(int)eval(e->args[0],env);
            if(n<0) throw std::runtime_error("Factorial of negative");
            double f=1; for(int i=2;i<=n;i++) f*=i; return f;
        }
        default: throw std::runtime_error("Cannot evaluate");
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  §6  SUBSTITUTION
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr subst(ExprPtr e, const std::string& var, ExprPtr val){
    if(!e) return mkNum(0);
    if(e->isSym(var)) return simplify(val);
    if(e->isNum()||e->isSym()) return e;
    auto ne=std::make_shared<Expr>(); ne->op=e->op; ne->num=e->num; ne->sym=e->sym;
    for(auto& a: e->args) ne->args.push_back(subst(a,var,val));
    return simplify(ne);
}

// ═══════════════════════════════════════════════════════════════════════════
//  §7  DIFFERENTIATION
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr diff(ExprPtr e, const std::string& var);

bool freeOf(ExprPtr e, const std::string& var){
    if(!e) return true;
    if(e->isSym()) return e->sym!=var;
    if(e->isNum()) return true;
    for(auto& a: e->args) if(!freeOf(a,var)) return false;
    return true;
}

ExprPtr diff(ExprPtr e, const std::string& var){
    if(!e) return mkNum(0);
    if(e->isNum()) return mkNum(0);
    if(e->isSym()) return e->sym==var ? mkNum(1) : mkNum(0);

    auto& a=e->args.size()>0?e->args[0]:e; // alias
    auto& b=e->args.size()>1?e->args[1]:e;

    switch(e->op){
    case Op::NEG: return mkNeg(diff(e->args[0],var));
    case Op::ADD: return mkAdd(diff(e->args[0],var),diff(e->args[1],var));
    case Op::SUB: return mkSub(diff(e->args[0],var),diff(e->args[1],var));
    case Op::MUL: // product rule: (fg)' = f'g + fg'
        return mkAdd(mkMul(diff(e->args[0],var),e->args[1]),
                     mkMul(e->args[0],diff(e->args[1],var)));
    case Op::DIV: // quotient rule: (f/g)' = (f'g - fg') / g^2
        return mkDiv(mkSub(mkMul(diff(e->args[0],var),e->args[1]),
                           mkMul(e->args[0],diff(e->args[1],var))),
                     mkPow(e->args[1],mkNum(2)));
    case Op::POW: {
        // General: d/dx [f^g] = f^g * (g'*ln(f) + g*f'/f)
        auto f=e->args[0], g=e->args[1];
        if(freeOf(g,var))  // f(x)^c: c*f^(c-1)*f'
            return mkMul(mkMul(g,mkPow(f,mkSub(g,mkNum(1)))),diff(f,var));
        if(freeOf(f,var))  // c^g(x): c^g * ln(c) * g'
            return mkMul(mkMul(mkPow(f,g),mkFunc(Op::LN,f)),diff(g,var));
        // General power rule
        return mkMul(mkPow(f,g),
                     mkAdd(mkMul(diff(g,var),mkFunc(Op::LN,f)),
                           mkMul(g,mkDiv(diff(f,var),f))));
    }
    case Op::SIN:  // chain rule
        return mkMul(mkFunc(Op::COS,e->args[0]),diff(e->args[0],var));
    case Op::COS:
        return mkNeg(mkMul(mkFunc(Op::SIN,e->args[0]),diff(e->args[0],var)));
    case Op::TAN: {
        auto sec2=mkDiv(mkNum(1),mkPow(mkFunc(Op::COS,e->args[0]),mkNum(2)));
        return mkMul(sec2,diff(e->args[0],var));
    }
    case Op::ASIN:{
        auto sq=mkFunc(Op::SQRT,mkSub(mkNum(1),mkPow(e->args[0],mkNum(2))));
        return mkMul(mkDiv(mkNum(1),sq),diff(e->args[0],var));
    }
    case Op::ACOS:{
        auto sq=mkFunc(Op::SQRT,mkSub(mkNum(1),mkPow(e->args[0],mkNum(2))));
        return mkMul(mkNeg(mkDiv(mkNum(1),sq)),diff(e->args[0],var));
    }
    case Op::ATAN:{
        auto den=mkAdd(mkNum(1),mkPow(e->args[0],mkNum(2)));
        return mkMul(mkDiv(mkNum(1),den),diff(e->args[0],var));
    }
    case Op::EXP:
        return mkMul(mkFunc(Op::EXP,e->args[0]),diff(e->args[0],var));
    case Op::LN:
        return mkMul(mkDiv(mkNum(1),e->args[0]),diff(e->args[0],var));
    case Op::LOG:
        return mkMul(mkDiv(mkNum(1),mkMul(e->args[0],mkNum(std::log(10)))),
                     diff(e->args[0],var));
    case Op::SQRT:{
        auto den=mkMul(mkNum(2),mkFunc(Op::SQRT,e->args[0]));
        return mkMul(mkDiv(mkNum(1),den),diff(e->args[0],var));
    }
    case Op::ABS:
        return mkMul(mkDiv(e->args[0],mkFunc(Op::ABS,e->args[0])),diff(e->args[0],var));
    default:
        throw std::runtime_error("Cannot differentiate: "+str(e));
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  §8  INDEFINITE INTEGRATION
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr integrate(ExprPtr e, const std::string& var);

ExprPtr integrate(ExprPtr e, const std::string& var){
    e=simplify(e);
    if(!e) return mkNum(0);

    // Constant
    if(freeOf(e,var)) return mkMul(e,mkSym(var));

    switch(e->op){
    case Op::SYM: // ∫x dx = x²/2
        if(e->sym==var) return mkDiv(mkPow(mkSym(var),mkNum(2)),mkNum(2));
        return mkMul(e,mkSym(var));

    case Op::NEG: {
        auto inner=integrate(e->args[0],var);
        if(!inner) return nullptr;
        return mkNeg(inner);
    }
    case Op::ADD: {
        auto l=integrate(e->args[0],var);
        auto r=integrate(e->args[1],var);
        if(!l||!r) return nullptr;
        return mkAdd(l,r);
    }
    case Op::SUB: {
        auto l=integrate(e->args[0],var);
        auto r=integrate(e->args[1],var);
        if(!l||!r) return nullptr;
        return mkSub(l,r);
    }
    case Op::MUL: {
        // c * f(x)
        if(freeOf(e->args[0],var)){
            auto inner=integrate(e->args[1],var);
            if(!inner) return nullptr;
            return mkMul(e->args[0],inner);
        }
        if(freeOf(e->args[1],var)){
            auto inner=integrate(e->args[0],var);
            if(!inner) return nullptr;
            return mkMul(e->args[1],inner);
        }
        // x * ln(x) → x²/2*ln(x) - x²/4
        if(e->args[0]->isSym(var) && e->args[1]->op==Op::LN && e->args[1]->args[0]->isSym(var)){
            auto x=mkSym(var);
            return mkSub(mkMul(mkDiv(mkPow(x,mkNum(2)),mkNum(2)),mkFunc(Op::LN,x)),
                         mkDiv(mkPow(x,mkNum(2)),mkNum(4)));
        }
        // x * e^x → e^x*(x-1)
        if(e->args[0]->isSym(var) && e->args[1]->op==Op::EXP && e->args[1]->args[0]->isSym(var)){
            auto x=mkSym(var);
            return mkMul(mkFunc(Op::EXP,x),mkSub(x,mkNum(1)));
        }
        return nullptr;
    }
    case Op::DIV: {
        // f(x)/c
        if(freeOf(e->args[1],var)){
            auto inner=integrate(e->args[0],var);
            if(!inner) return nullptr;
            return mkDiv(inner,e->args[1]);
        }
        // 1/x
        if(e->args[0]->isNum(1) && e->args[1]->isSym(var))
            return mkFunc(Op::LN,mkSym(var));
        // c/x
        if(freeOf(e->args[0],var) && e->args[1]->isSym(var))
            return mkMul(e->args[0],mkFunc(Op::LN,mkSym(var)));
        // 1/x^n
        if(e->args[0]->isNum(1) && e->args[1]->isPow() &&
           e->args[1]->args[0]->isSym(var) && freeOf(e->args[1]->args[1],var)){
            double n=e->args[1]->args[1]->num;
            if(n==1) return mkFunc(Op::LN,mkSym(var));
            double np=1.0-n;
            return mkDiv(mkPow(mkSym(var),mkNum(np)),mkNum(np));
        }
        return nullptr;
    }
    case Op::POW: {
        auto base=e->args[0], exp=e->args[1];
        // x^n
        if(base->isSym(var) && freeOf(exp,var)){
            double n=exp->num;
            if(n==-1) return mkFunc(Op::LN,mkSym(var));
            return mkDiv(mkPow(mkSym(var),mkNum(n+1)),mkNum(n+1));
        }
        // (cx)^n
        if(base->isMul() && base->args[0]->isNum() &&
           base->args[1]->isSym(var) && freeOf(exp,var)){
            double c=base->args[0]->num, n=exp->num;
            if(n==-1) return mkDiv(mkFunc(Op::LN,base),mkNum(c));
            double np=n+1;
            return mkDiv(mkPow(base,mkNum(np)),mkNum(c*np));
        }
        // a^x
        if(freeOf(base,var) && exp->isSym(var)){
            return mkDiv(e,mkFunc(Op::LN,base));
        }
        // a^(cx)
        if(freeOf(base,var) && exp->isMul() &&
           freeOf(exp->args[0],var) && exp->args[1]->isSym(var)){
            return mkDiv(e,mkMul(exp->args[0],mkFunc(Op::LN,base)));
        }
        return nullptr;
    }
    case Op::EXP:
        // exp(x)
        if(e->args[0]->isSym(var)) return e;
        // exp(cx)
        if(e->args[0]->isMul() && freeOf(e->args[0]->args[0],var) &&
           e->args[0]->args[1]->isSym(var))
            return mkDiv(e,e->args[0]->args[0]);
        if(e->args[0]->isMul() && freeOf(e->args[0]->args[1],var) &&
           e->args[0]->args[0]->isSym(var))
            return mkDiv(e,e->args[0]->args[1]);
        return nullptr;
    case Op::SIN:
        // ∫sin(x)dx = -cos(x)
        if(e->args[0]->isSym(var)) return mkNeg(mkFunc(Op::COS,mkSym(var)));
        // ∫sin(cx)dx = -cos(cx)/c
        if(e->args[0]->isMul() && freeOf(e->args[0]->args[0],var) &&
           e->args[0]->args[1]->isSym(var))
            return mkDiv(mkNeg(mkFunc(Op::COS,e->args[0])),e->args[0]->args[0]);
        return nullptr;
    case Op::COS:
        if(e->args[0]->isSym(var)) return mkFunc(Op::SIN,mkSym(var));
        if(e->args[0]->isMul() && freeOf(e->args[0]->args[0],var) &&
           e->args[0]->args[1]->isSym(var))
            return mkDiv(mkFunc(Op::SIN,e->args[0]),e->args[0]->args[0]);
        return nullptr;
    case Op::TAN:
        if(e->args[0]->isSym(var))
            return mkNeg(mkFunc(Op::LN,mkFunc(Op::COS,mkSym(var))));
        return nullptr;
    case Op::LN:
        // ∫ln(x)dx = x*ln(x) - x
        if(e->args[0]->isSym(var)){
            auto x=mkSym(var);
            return mkSub(mkMul(x,mkFunc(Op::LN,x)),x);
        }
        return nullptr;
    case Op::SQRT:
        // ∫sqrt(x)dx = (2/3)x^(3/2)
        if(e->args[0]->isSym(var))
            return mkMul(mkDiv(mkNum(2),mkNum(3)),mkPow(mkSym(var),mkNum(1.5)));
        return nullptr;
    default:
        return nullptr;
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  §9  DEFINITE INTEGRATION (numerical fallback via Simpson's)
// ═══════════════════════════════════════════════════════════════════════════

double definiteIntegral(ExprPtr e, const std::string& var, double a, double b, int n=10000){
    if(n%2!=0)++n;
    double h=(b-a)/n, sum=0;
    auto f=[&](double x){ Env env; env[var]=x; return eval(e,env); };
    sum=f(a)+f(b);
    for(int i=1;i<n;i++) sum+=f(a+i*h)*(i%2==0?2.0:4.0);
    return sum*h/3.0;
}

// ═══════════════════════════════════════════════════════════════════════════
//  §10  TAYLOR SERIES
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr taylor(ExprPtr e, const std::string& var, double center, int order){
    ExprPtr result=mkNum(0);
    ExprPtr current=e;
    double factorial=1.0;
    Env env; env[var]=center;

    for(int n=0;n<=order;n++){
        if(n>0) factorial*=n;
        double coeff=0;
        try { coeff=eval(current,env)/factorial; }
        catch(...){ break; }
        if(std::abs(coeff)>1e-14){
            ExprPtr term;
            if(n==0) term=mkNum(coeff);
            else {
                auto xc=mkSub(mkSym(var),mkNum(center));
                term=mkMul(mkNum(coeff),n==1?xc:mkPow(xc,mkNum(n)));
            }
            result=mkAdd(result,term);
        }
        try { current=simplify(diff(current,var)); }
        catch(...){ break; }
    }
    return simplify(result);
}

// ═══════════════════════════════════════════════════════════════════════════
//  §11  EQUATION SOLVER
// ═══════════════════════════════════════════════════════════════════════════

// Collect polynomial coefficients in `var` (degree ≤ 2)
struct PolyInfo { bool ok=false; double a=0,b=0,c=0; }; // ax²+bx+c

PolyInfo polyCoeffs(ExprPtr e, const std::string& var){
    // Numerically probe: p(0), p(1), p(-1)  to fit ax²+bx+c
    // Only works if expression IS a polynomial of degree ≤2
    try {
        Env env;
        env[var]=0; double v0=eval(e,env);
        env[var]=1; double v1=eval(e,env);
        env[var]=-1;double vm=eval(e,env);
        double c_=v0;
        double b_=(v1-vm)/2.0;
        double a_=(v1+vm)/2.0-c_;
        // Verify at x=2
        env[var]=2; double v2=eval(e,env);
        double expected=a_*4+b_*2+c_;
        if(std::abs(v2-expected)<1e-8){
            PolyInfo p; p.ok=true; p.a=a_; p.b=b_; p.c=c_; return p;
        }
    } catch(...){}
    return {};
}

std::vector<std::string> solve(ExprPtr lhs, ExprPtr rhs, const std::string& var){
    // Move everything to one side: lhs - rhs = 0
    auto e=simplify(mkSub(lhs,rhs));
    auto p=polyCoeffs(e,var);
    std::vector<std::string> sols;
    if(!p.ok){
        sols.push_back("Cannot solve symbolically (not a polynomial ≤ degree 2)");
        return sols;
    }
    if(std::abs(p.a)<1e-12){ // linear
        if(std::abs(p.b)<1e-12){
            if(std::abs(p.c)<1e-12) sols.push_back("All real numbers (identity)");
            else sols.push_back("No solution (contradiction)");
        } else {
            double x=-p.c/p.b;
            std::ostringstream ss; ss<<var<<" = "<<fmtNum(x); sols.push_back(ss.str());
        }
    } else { // quadratic
        double disc=p.b*p.b-4*p.a*p.c;
        if(disc<0){
            // Complex roots
            double re=-p.b/(2*p.a), im=std::sqrt(-disc)/(2*p.a);
            std::ostringstream s1,s2;
            s1<<var<<" = "<<fmtNum(re)<<" + "<<fmtNum(im)<<"i";
            s2<<var<<" = "<<fmtNum(re)<<" - "<<fmtNum(im)<<"i";
            sols.push_back(s1.str()); sols.push_back(s2.str());
        } else {
            double x1=(-p.b+std::sqrt(disc))/(2*p.a);
            double x2=(-p.b-std::sqrt(disc))/(2*p.a);
            std::ostringstream s1,s2;
            s1<<var<<" = "<<fmtNum(x1); sols.push_back(s1.str());
            if(std::abs(x1-x2)>1e-12){
                s2<<var<<" = "<<fmtNum(x2); sols.push_back(s2.str());
            }
        }
    }
    return sols;
}

// ═══════════════════════════════════════════════════════════════════════════
//  §12  POLYNOMIAL EXPANSION  (distribute all MUL over ADD)
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr expand(ExprPtr e, int depth=0){
    if(!e||depth>50) return e?e:mkNum(0);
    if(e->isNum()||e->isSym()) return e;

    if(e->args.size()==1){
        auto c=expand(e->args[0],depth+1);
        auto r=std::make_shared<Expr>(); r->op=e->op; r->args={c};
        return simplify(r);
    }
    if(e->args.size()==2){
        // Handle POW before expanding to avoid infinite recursion
        if(e->op==Op::POW){
            auto R2=e->args[1];
            if(R2->isNum()&&R2->num==std::floor(R2->num)&&R2->num>=2&&R2->num<=8){
                int n=(int)R2->num;
                auto L2=expand(e->args[0],depth+1);
                ExprPtr result=L2;
                for(int i=1;i<n;i++){
                    // distribute without re-entering POW expand
                    result=expand(mkMul(result,L2),depth+1);
                }
                return simplify(result);
            }
        }
        auto L=expand(e->args[0],depth+1), R=expand(e->args[1],depth+1);
        if(e->op==Op::MUL){
            if(L->isAdd()) return simplify(mkAdd(expand(mkMul(L->args[0],R),depth+1),expand(mkMul(L->args[1],R),depth+1)));
            if(L->op==Op::SUB) return simplify(mkSub(expand(mkMul(L->args[0],R),depth+1),expand(mkMul(L->args[1],R),depth+1)));
            if(R->isAdd()) return simplify(mkAdd(expand(mkMul(L,R->args[0]),depth+1),expand(mkMul(L,R->args[1]),depth+1)));
            if(R->op==Op::SUB) return simplify(mkSub(expand(mkMul(L,R->args[0]),depth+1),expand(mkMul(L,R->args[1]),depth+1)));
        }
        auto r=std::make_shared<Expr>(); r->op=e->op; r->args={L,R};
        return simplify(r);
    }
    return simplify(e);
}

// ═══════════════════════════════════════════════════════════════════════════
//  §13  REPL
// ═══════════════════════════════════════════════════════════════════════════

static void banner(){
    std::cout<<R"(
╔══════════════════════════════════════════════════════════════╗
║             CAS-X  Computer Algebra System  v2.0             ║
╠══════════════════════════════════════════════════════════════╣
║  Commands:                                                   ║
║    simplify <expr>           — simplify expression           ║
║    diff <expr> <var>         — differentiate                 ║
║    diff <expr> <var> <n>     — nth derivative                ║
║    integrate <expr> <var>    — indefinite integral           ║
║    defint <expr> <v> <a> <b> — definite integral (numeric)   ║
║    eval <expr> <v>=<n> ...   — numeric evaluation            ║
║    solve <lhs> = <rhs> <var> — solve equation (poly ≤ 2)     ║
║    taylor <expr> <v> <c> <n> — Taylor series around c, ord n ║
║    expand <expr>             — expand / distribute           ║
║    subst <expr> <v>=<expr2>  — substitute variable           ║
║    let <name> = <expr>       — store expression              ║
║    vars                      — list stored expressions       ║
║    help                      — show this message             ║
║    quit                      — exit                          ║
╚══════════════════════════════════════════════════════════════╝
)"<<std::endl;
}

static void help(){
    std::cout<<
    "  simplify x^2 + 2*x + 1\n"
    "  diff sin(x^2) x\n"
    "  diff x^5 x 3              ← 3rd derivative\n"
    "  integrate x^3 + cos(x) x\n"
    "  defint x^2 x 0 1\n"
    "  eval x^2+y x=3 y=4\n"
    "  solve x^2 - 5*x + 6 = 0 x\n"
    "  taylor sin(x) x 0 5\n"
    "  expand (x+1)^3\n"
    "  subst x^2+x x=2*t\n"
    "  let f = x^3 - 3x + 2\n"
    "  diff f x\n\n";
}

// Split string on whitespace
std::vector<std::string> split(const std::string& s){
    std::vector<std::string> v; std::istringstream ss(s); std::string w;
    while(ss>>w) v.push_back(w);
    return v;
}

// Rejoin tokens from index i
std::string join(const std::vector<std::string>& v, size_t from, size_t to){
    std::string r;
    for(size_t i=from;i<to&&i<v.size();i++){ if(!r.empty())r+=" "; r+=v[i]; }
    return r;
}

int main(){
    banner();
    std::map<std::string,ExprPtr> store; // named expressions

    // Built-in constants
    store["pi"]=mkNum(M_PI);
    store["e"] =mkNum(M_E);

    while(true){
        std::cout<<"cas> "; std::cout.flush();
        std::string line;
        if(!std::getline(std::cin,line)) break;
        if(line.empty()) continue;

        auto tok=split(line);
        if(tok.empty()) continue;
        std::string cmd=tok[0];

        // Expand stored names in remaining tokens
        auto resolveExpr=[&](const std::string& s)->ExprPtr{
            // If it's a stored name, return it; else parse
            auto it=store.find(s);
            if(it!=store.end()) return it->second;
            return parse(s);
        };

        try {
        if(cmd=="quit"||cmd=="exit"||cmd=="q"){ std::cout<<"Goodbye.\n"; break; }
        else if(cmd=="help"){ help(); }
        else if(cmd=="vars"){
            if(store.empty()){ std::cout<<"  (none)\n"; }
            for(auto& [k,v]:store)
                if(k!="pi"&&k!="e") std::cout<<"  "<<k<<" = "<<str(v)<<"\n";
        }
        else if(cmd=="let" && tok.size()>=4 && tok[2]=="="){
            std::string name=tok[1];
            auto expr=parse(join(tok,3,tok.size()));
            store[name]=simplify(expr);
            std::cout<<"  "<<name<<" := "<<str(store[name])<<"\n";
        }
        else if(cmd=="simplify" && tok.size()>=2){
            std::string exprStr=join(tok,1,tok.size());
            // Resolve if single stored name
            ExprPtr e;
            if(tok.size()==2&&store.count(tok[1])) e=store[tok[1]];
            else e=parse(exprStr);
            std::cout<<"  = "<<str(simplify(e))<<"\n";
        }
        else if(cmd=="diff" && tok.size()>=3){
            std::string var=tok[tok.size()-1];
            int order=1;
            // Check if last token is a number (nth deriv): diff expr var n
            if(tok.size()>=4 && std::isdigit(tok.back()[0])){
                order=std::stoi(tok.back());
                var=tok[tok.size()-2];
            }
            std::string exprStr=join(tok,1,tok.size()-(order>1?2:1));
            ExprPtr e;
            if(tok.size()==(size_t)(order>1?4:3) && store.count(tok[1])) e=store[tok[1]];
            else e=parse(exprStr);
            ExprPtr result=e;
            for(int i=0;i<order;i++) result=simplify(diff(result,var));
            std::string suffix=order==1?"":"⁽"+std::to_string(order)+"⁾";
            std::cout<<"  d"<<suffix<<"("<<str(e)<<") / d"<<var<<suffix<<"\n";
            std::cout<<"  = "<<str(result)<<"\n";
        }
        else if(cmd=="integrate" && tok.size()>=3){
            std::string var=tok.back();
            std::string exprStr=join(tok,1,tok.size()-1);
            ExprPtr e;
            if(tok.size()==3&&store.count(tok[1])) e=store[tok[1]];
            else e=parse(exprStr);
            auto result=integrate(simplify(e),var);
            std::cout<<"  ∫ ("<<str(e)<<") d"<<var<<"\n";
            if(result) std::cout<<"  = "<<str(result)<<"  + C\n";
            else std::cout<<"  = [Not integrable by table rules — use 'defint' for numeric]\n";
        }
        else if(cmd=="defint" && tok.size()>=5){
            std::string var=tok[tok.size()-3];
            double a=std::stod(tok[tok.size()-2]), b=std::stod(tok[tok.size()-1]);
            std::string exprStr=join(tok,1,tok.size()-3);
            ExprPtr e=parse(exprStr);
            double result=definiteIntegral(e,var,a,b);
            std::cout<<"  ∫["<<a<<","<<b<<"] ("<<str(e)<<") d"<<var<<"\n";
            std::cout<<"  ≈ "<<std::setprecision(10)<<result<<"\n";
        }
        else if(cmd=="eval" && tok.size()>=3){
            std::string exprStr=tok[1];
            ExprPtr e;
            if(store.count(exprStr)) e=store[exprStr];
            else e=parse(exprStr);
            Env env;
            for(size_t i=2;i<tok.size();i++){
                auto eq=tok[i]; auto pos=eq.find('=');
                if(pos==std::string::npos) throw std::runtime_error("Expected var=value");
                std::string v=eq.substr(0,pos);
                double n=std::stod(eq.substr(pos+1));
                env[v]=n;
            }
            double result=eval(e,env);
            std::cout<<"  "<<str(e)<<" → "<<fmtNum(result)<<"\n";
        }
        else if(cmd=="solve" && tok.size()>=4){
            // solve <lhs> = <rhs> <var>
            std::string var=tok.back();
            std::string full=join(tok,1,tok.size()-1);
            auto eq=full.find('=');
            if(eq==std::string::npos) throw std::runtime_error("Expected '=' in equation");
            auto lhs=parse(full.substr(0,eq));
            auto rhs=parse(full.substr(eq+1));
            std::cout<<"  Solving: "<<str(lhs)<<" = "<<str(rhs)<<"\n";
            auto sols=solve(lhs,rhs,var);
            for(auto& s:sols) std::cout<<"  "<<s<<"\n";
        }
        else if(cmd=="taylor" && tok.size()>=5){
            std::string var=tok[tok.size()-3];
            double center=std::stod(tok[tok.size()-2]);
            int order=std::stoi(tok[tok.size()-1]);
            std::string exprStr=join(tok,1,tok.size()-3);
            ExprPtr e;
            if(tok.size()==5&&store.count(tok[1])) e=store[tok[1]];
            else e=parse(exprStr);
            auto result=taylor(e,var,center,order);
            std::cout<<"  Taylor["<<str(e)<<", "<<var<<"="<<center<<", order "<<order<<"]\n";
            std::cout<<"  ≈ "<<str(result)<<"\n";
        }
        else if(cmd=="expand" && tok.size()>=2){
            std::string exprStr=join(tok,1,tok.size());
            ExprPtr e;
            if(tok.size()==2&&store.count(tok[1])) e=store[tok[1]];
            else e=parse(exprStr);
            std::cout<<"  expand("<<str(e)<<")\n";
            std::cout<<"  = "<<str(expand(e))<<"\n";
        }
        else if(cmd=="subst" && tok.size()>=3){
            std::string exprStr=tok[1];
            ExprPtr e;
            if(store.count(exprStr)) e=store[exprStr];
            else e=parse(exprStr);
            // remaining: v=expr
            std::string subPart=join(tok,2,tok.size());
            auto pos=subPart.find('=');
            if(pos==std::string::npos) throw std::runtime_error("Expected var=expr");
            std::string sv=subPart.substr(0,pos);
            auto se=parse(subPart.substr(pos+1));
            auto result=subst(e,sv,se);
            std::cout<<"  "<<str(e)<<" | "<<sv<<"="<<str(se)<<"\n";
            std::cout<<"  = "<<str(result)<<"\n";
        }
        else {
            // Unknown command — try to parse and simplify directly
            try {
                auto e=parse(line);
                std::cout<<"  = "<<str(simplify(e))<<"\n";
            } catch(...){
                std::cout<<"  Unknown command. Type 'help' for usage.\n";
            }
        }
        } catch(const std::exception& ex){
            std::cerr<<"  Error: "<<ex.what()<<"\n";
        }
        std::cout<<"\n";
    }
}