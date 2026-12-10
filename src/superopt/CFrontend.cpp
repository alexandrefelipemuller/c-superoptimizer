#include "superopt/CFrontend.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdint>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <sstream>

#include "ast/Expr.hpp"

namespace algosearch {

namespace {

// ---------------------------------------------------------------- lexer

enum class Tok { Ident, Number, Punct, End };

struct Token {
    Tok kind;
    std::string text;
    int line;
    long long value = 0;
    bool isUnsigned = false;  // a Number of type unsigned int (or unsigned long)
    bool isLong = false;      // log 221: a Number of a 64-bit type (long / unsigned long)
};

[[noreturn]] void failAt(int line, const std::string& what) {
    throw CImportError("line " + std::to_string(line) + ": " + what);
}

using Defines = std::map<std::string, std::vector<Token>>;

std::vector<Token> lexWith(const std::string& src, Defines& defines);

// Object-like macros: `#define NAME body`, the body lexed with the macros
// defined so far. Function-like macros are rejected.
void defineMacro(const std::string& directive, int line, Defines& defines) {
    std::smatch m;
    if (!std::regex_search(directive, m, std::regex("^#\\s*define\\s+([A-Za-z_][A-Za-z0-9_]*)(.*)$")))
        failAt(line, "malformed #define: " + directive);
    std::string rest = m[2].str();
    if (!rest.empty() && rest[0] == '(') failAt(line, "function-like macro not supported: " + directive);
    std::vector<Token> body = lexWith(rest, defines);
    body.pop_back();  // End
    for (auto& t : body) t.line = line;
    defines[m[1].str()] = body;
}

// Log 209: GNU spellings that `gcc -E` leaves in system and project headers
// and that do not change the integer semantics: `__extension__`, `restrict`
// and its spellings, `register`, `__inline__`, and `__attribute__((...))` /
// `__asm__(...)` with their balanced parentheses.
std::vector<Token> dropGnuNoise(std::vector<Token> in) {
    static const std::set<std::string> drop = {"__extension__", "__restrict", "__restrict__", "restrict", "register"};
    static const std::set<std::string> withParens = {"__attribute__", "__attribute", "__asm__", "__asm", "asm"};
    std::vector<Token> out;
    for (size_t i = 0; i < in.size(); ++i) {
        const Token& t = in[i];
        if (t.kind == Tok::Ident && drop.count(t.text)) continue;
        if (t.kind == Tok::Ident && (t.text == "__inline" || t.text == "__inline__")) {
            Token k = t;
            k.text = "inline";
            out.push_back(k);
            continue;
        }
        if (t.kind == Tok::Ident && withParens.count(t.text) && i + 1 < in.size() && in[i + 1].kind == Tok::Punct &&
            in[i + 1].text == "(") {
            int depth = 0;
            size_t j = i + 1;
            for (; j < in.size(); ++j) {
                if (in[j].kind != Tok::Punct) continue;
                if (in[j].text == "(") ++depth;
                if (in[j].text == ")" && --depth == 0) break;
            }
            i = j;
            continue;
        }
        out.push_back(t);
    }
    return out;
}

// Log 209: `typedef <integer type> NAME;` at file scope. Its tokens are
// removed and every later NAME is replaced by the type's words, so `uInt x`
// reads as `unsigned int x`. Only typedefs made of integer type words (or of
// earlier such typedefs) qualify; `long` ones expand too and are then rejected
// where the type is parsed, with the real reason. Struct typedefs are left
// for the parser.
std::vector<Token> expandIntTypedefs(const std::vector<Token>& in) {
    static const std::set<std::string> words = {"const",   "volatile", "signed",   "unsigned", "int",     "char",
                                                "short",   "long",     "int8_t",   "uint8_t",  "int16_t", "uint16_t",
                                                "int32_t", "uint32_t", "int64_t",  "uint64_t", "size_t", "_Bool",   "bool"};
    std::map<std::string, std::vector<Token>> names;
    std::vector<Token> out;
    int depth = 0;
    for (size_t i = 0; i < in.size(); ++i) {
        const Token& t = in[i];
        if (t.kind == Tok::Punct && t.text == "{") ++depth;
        if (t.kind == Tok::Punct && t.text == "}") --depth;
        if (depth == 0 && t.kind == Tok::Ident && t.text == "typedef") {
            std::vector<Token> type;
            size_t j = i + 1;
            bool ok = true;
            for (; j < in.size() && !(in[j].kind == Tok::Punct && in[j].text == ";"); ++j) {
                if (in[j].kind != Tok::Ident) {
                    ok = false;
                    break;
                }
                auto n = names.find(in[j].text);
                if (n != names.end())
                    type.insert(type.end(), n->second.begin(), n->second.end());
                else
                    type.push_back(in[j]);
            }
            // type = words..., NAME
            if (ok && j < in.size() && type.size() >= 2 && in[j - 1].kind == Tok::Ident &&
                !names.count(in[j - 1].text)) {
                type.pop_back();
                for (const Token& w : type)
                    if (!words.count(w.text)) ok = false;
                if (ok) {
                    names[in[j - 1].text] = type;
                    i = j;  // skip through the `;`
                    continue;
                }
            }
        }
        auto n = t.kind == Tok::Ident ? names.find(t.text) : names.end();
        if (n != names.end()) {
            for (Token w : n->second) {
                w.line = t.line;
                out.push_back(w);
            }
            continue;
        }
        out.push_back(t);
    }
    return out;
}

std::vector<Token> lex(const std::string& src) {
    Defines defines;
    defines["INT_MAX"] = lexWith("2147483647", defines);
    defines["INT_MIN"] = lexWith("(-2147483647 - 1)", defines);
    for (auto& [name, body] : defines) body.pop_back();
    return expandIntTypedefs(dropGnuNoise(lexWith(src, defines)));
}

std::vector<Token> lexWith(const std::string& src, Defines& defines) {
    static const char* puncts[] = {"<<=", ">>=", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "++", "--", "+=",
                                   "-=",  "*=",  "/=", "%=", "&=", "|=", "^=", "->", "+",  "-",  "*",  "/",  "%",
                                   "&",   "|",   "^",  "~",  "!",  "<",  ">",  "=",  "?",  ":",  ";",  ",",  "(",
                                   ")",   "{",   "}",  "[",  "]",  "."};
    std::vector<Token> out;
    size_t i = 0;
    int line = 1;
    bool lineStart = true;
    while (i < src.size()) {
        char c = src[i];
        if (c == '\n') {
            ++line;
            ++i;
            lineStart = true;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }
        if (lineStart && c == '#') {
            size_t e = src.find('\n', i);
            std::string directive = src.substr(i, e == std::string::npos ? std::string::npos : e - i);
            if (std::regex_search(directive, std::regex("^#\\s*define\\b")))
                defineMacro(directive, line, defines);
            // Log 209: `gcc -E` output keeps line markers (`# 12 "f.c" 2`) and
            // pragmas; neither changes the code.
            else if (std::regex_search(directive, std::regex("^#\\s*([0-9]|line\\b|pragma\\b|ident\\b)")))
                ;
            else if (!std::regex_search(directive, std::regex("^#\\s*include\\b")))
                failAt(line, "preprocessor directive not supported (only #include and constant #define): " +
                                 directive);
            i = e == std::string::npos ? src.size() : e;
            continue;
        }
        lineStart = false;
        if (src.compare(i, 2, "//") == 0) {
            while (i < src.size() && src[i] != '\n') ++i;
            continue;
        }
        if (src.compare(i, 2, "/*") == 0) {
            size_t e = src.find("*/", i + 2);
            if (e == std::string::npos) failAt(line, "unterminated comment");
            for (size_t k = i; k < e; ++k)
                if (src[k] == '\n') ++line;
            i = e + 2;
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            size_t s = i;
            while (i < src.size() && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) ++i;
            auto macro = defines.find(src.substr(s, i - s));
            if (macro != defines.end()) {
                for (Token t : macro->second) {
                    t.line = line;
                    out.push_back(t);
                }
                continue;
            }
            out.push_back({Tok::Ident, src.substr(s, i - s), line});
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t s = i;
            while (i < src.size() && std::isalnum(static_cast<unsigned char>(src[i]))) ++i;
            std::string text = src.substr(s, i - s);
            size_t used = 0;
            unsigned long long v = 0;
            try {
                v = std::stoull(text, &used, 0);
            } catch (...) {
                failAt(line, "bad integer literal " + text);
            }
            std::string suffix = text.substr(used);
            // Log 221: C's literal types on LP64. Suffixes u, l, ll in any case
            // and order; an unsuffixed literal takes the first of int, (hex or
            // octal: unsigned,) long, (hex or octal: unsigned long) that fits.
            int ls = 0, us = 0;
            for (char ch : suffix) {
                if (ch == 'u' || ch == 'U') ++us;
                else if (ch == 'l' || ch == 'L') ++ls;
                else ls = 9;
            }
            if (us > 1 || ls > 2) failAt(line, "integer literal suffix not supported: " + text);
            bool radix = text.size() > 1 && text[0] == '0';
            bool isUnsigned = us > 0, isLong = ls > 0;
            if (!isLong) {
                if (isUnsigned) isLong = v > 0xFFFFFFFFull;
                else if (v <= static_cast<unsigned long long>(INT_MAX)) {}
                else if (radix && v <= 0xFFFFFFFFull) isUnsigned = true;
                // INT_MAX + 1 (decimal) stays an int so that `-2147483648` can
                // be written; the parser rejects it anywhere else.
                else if (!radix && v == static_cast<unsigned long long>(INT_MAX) + 1) {}
                else isLong = true;
            }
            if (isLong && !isUnsigned && v > static_cast<unsigned long long>(LLONG_MAX)) {
                if (!radix) failAt(line, "integer literal does not fit in long: " + text);
                isUnsigned = true;
            }
            Token t{Tok::Number, text, line};
            t.value = static_cast<long long>(v);
            t.isUnsigned = isUnsigned;
            t.isLong = isLong;
            out.push_back(t);
            continue;
        }
        if (c == '\'') {
            // A character literal is an int constant. Only one ASCII character
            // (or escape): above 127 its value depends on char's signedness.
            int at = line;
            size_t s = i++;
            if (i >= src.size() || src[i] == '\'' || src[i] == '\n') failAt(at, "empty character literal");
            unsigned long v = 0;
            if (src[i] != '\\') {
                v = static_cast<unsigned char>(src[i++]);
            } else {
                ++i;
                char e = i < src.size() ? src[i] : '\n';
                static const std::string simple = "ntr0abfv\\'\"?";
                static const unsigned char values[] = {'\n', '\t', '\r', 0, '\a', '\b', '\f', '\v', '\\', '\'', '"', '?'};
                if (e == 'x') {
                    size_t h = ++i;
                    while (i < src.size() && std::isxdigit(static_cast<unsigned char>(src[i]))) ++i;
                    if (i == h || i - h > 2) failAt(at, "bad \\x escape in character literal");
                    v = std::stoul(src.substr(h, i - h), nullptr, 16);
                } else if (e >= '0' && e <= '7') {
                    size_t o = i;
                    while (i < src.size() && i - o < 3 && src[i] >= '0' && src[i] <= '7') ++i;
                    v = std::stoul(src.substr(o, i - o), nullptr, 8);
                } else if (simple.find(e) != std::string::npos) {
                    v = values[simple.find(e)];
                    ++i;
                } else {
                    failAt(at, std::string("unknown escape in character literal: \\") + e);
                }
            }
            if (i >= src.size() || src[i] != '\'')
                failAt(at, "multi-character or unterminated character literal not supported");
            ++i;
            if (v > 127) failAt(at, "character literal above 127 not supported (depends on char signedness)");
            Token t{Tok::Number, src.substr(s, i - s), at};
            t.value = static_cast<long long>(v);
            out.push_back(t);
            continue;
        }
        bool matched = false;
        for (const char* p : puncts) {
            size_t n = std::char_traits<char>::length(p);
            if (src.compare(i, n, p) == 0) {
                out.push_back({Tok::Punct, p, line});
                i += n;
                matched = true;
                break;
            }
        }
        if (!matched) failAt(line, std::string("unexpected character '") + c + "'");
    }
    out.push_back({Tok::End, "", line});
    return out;
}

// ------------------------------------------------------ C expression tree

// A C integer type of the subset (log 197): 8, 16 or 32 bits, signed or
// unsigned (plain `char` is signed, as on gcc/x86). Values narrower than 32
// bits promote to int in every expression, so only storage (variables,
// parameters, results, casts) truncates.
struct CType {
    int bits = 32;
    bool isUnsigned = false;
    std::string spelling = "int";  // as the emitter writes it (no <stdint.h> names)
    bool wide = false;  // a 64-bit C type (bits == 64; log 221: real 64-bit semantics)
    bool narrow() const { return bits < 32; }
    bool promotedUnsigned() const { return bits == 32 && isUnsigned; }
    bool same(const CType& o) const { return bits == o.bits && isUnsigned == o.isUnsigned; }
};

// Log 221: the type of a lowered expression after promotion: 32 or 64 bits,
// signed or unsigned. Narrow types promote to int (u false, w false).
struct VT {
    bool u = false;
    bool w = false;
};

VT vtOf(const CType& t) { return VT{t.bits >= 32 && t.isUnsigned, t.bits == 64}; }

// C's usual arithmetic conversions between two promoted types (LP64): a 64-bit
// signed type holds every unsigned int, so it stays signed.
VT commonType(VT a, VT b) {
    if (a.w || b.w) return VT{(a.w && a.u) || (b.w && b.u), true};
    return VT{a.u || b.u, false};
}

struct CExpr {
    std::string op;  // "num", "id", "index", unary "neg" "~" "!", binary C operator, "?:"
    long long value = 0;
    bool isUnsigned = false;  // "num": the literal's type
    bool isLong = false;      // "num": a 64-bit literal (log 221)
    CType type;               // "cast": the target type
    std::string name;
    int line = 0;
    std::vector<std::unique_ptr<CExpr>> kids;
};
using CExprPtr = std::unique_ptr<CExpr>;

CExprPtr node(const std::string& op, int line) {
    auto e = std::make_unique<CExpr>();
    e->op = op;
    e->line = line;
    return e;
}

const std::map<std::string, ExprKind>& binaryKinds() {
    static const std::map<std::string, ExprKind> m = {
        {"+", ExprKind::Add},     {"-", ExprKind::Sub},    {"*", ExprKind::Mul},    {"/", ExprKind::Div},
        {"%", ExprKind::Mod},     {"&", ExprKind::BitAnd}, {"|", ExprKind::BitOr},  {"^", ExprKind::BitXor},
        {"<<", ExprKind::Shl},    {">>", ExprKind::Shr},   {"<", ExprKind::Lt},     {">", ExprKind::Gt},
        {"<=", ExprKind::Le},     {">=", ExprKind::Ge},    {"==", ExprKind::Eq},    {"!=", ExprKind::Ne}};
    return m;
}

// C binary precedence, higher binds tighter.
int precedence(const std::string& op) {
    if (op == "||") return 1;
    if (op == "&&") return 2;
    if (op == "|") return 3;
    if (op == "^") return 4;
    if (op == "&") return 5;
    if (op == "==" || op == "!=") return 6;
    if (op == "<" || op == ">" || op == "<=" || op == ">=") return 7;
    if (op == "<<" || op == ">>") return 8;
    if (op == "+" || op == "-") return 9;
    if (op == "*" || op == "/" || op == "%") return 10;
    return 0;
}

// Whether evaluating `e` can never be a runtime error, so evaluating it
// eagerly (no short circuit) is unobservable.
bool cannotFail(const CExpr& e) {
    if (e.op == "index" || e.op == "deref" || e.op == "field" || e.op == "/" || e.op == "%" || e.op == "<<" || e.op == ">>") return false;
    for (const auto& k : e.kids)
        if (!cannotFail(*k)) return false;
    return true;
}

bool isBoolKind(ExprKind k) {
    return k == ExprKind::Lt || k == ExprKind::Gt || k == ExprKind::Le || k == ExprKind::Ge || k == ExprKind::Eq ||
           k == ExprKind::Ne;
}

// ------------------------------------------------------------- translator

struct Translator {
    std::vector<Token> toks;
    size_t pos = 0;
    CFunctionAbi abi;
    std::string arrayName;  // Array ABI: the pointer parameter
    std::vector<std::map<std::string, int>> scopes;
    std::map<int, CType> varTypes;  // Mini-C variables declared other than int
    CType returnType;
    int nextVar = 1;
    // Enclosing loops, innermost last. `continue` is direct in a while loop.
    // In a for loop with a step or a do-while it must still run the step (the
    // condition): the body is then re-translated inside `while (1) { B; break; }`,
    // where `continue` is that inner loop's break and `break` sets `flag`.
    struct LoopCtx {
        bool direct;
        bool wrapped = false;
        int flag = -1;
        bool needsWrap = false;
        bool usedBreak = false;
    };
    std::vector<LoopCtx> loops;
    // Helpers: other functions of the file whose body is `return expr;`,
    // inlined at each call with their arguments evaluated once, in order.
    struct Helper {
        std::vector<std::string> params;
        std::vector<CType> paramTypes;
        CType returnType;
        CExprPtr expr;
        std::string error;  // why it cannot be inlined
    };
    std::map<std::string, Helper> helpers;
    std::vector<std::string> inlining;

    // Log 208d: structs of int/unsigned fields, by `struct S` or typedef name.
    struct StructDef {
        std::string spelling;  // `struct S` or the typedef name
        std::vector<std::string> fields;
        std::vector<CType> types;
        std::string definition;  // C text that defines `spelling`
        std::vector<std::string> names;  // identifiers `definition` declares (tag, typedef)
        int offset(const std::string& f, int line) const {
            for (size_t k = 0; k < fields.size(); ++k)
                if (fields[k] == f) return static_cast<int>(k);
            failAt(line, "no field '" + f + "' in " + spelling);
        }
    };
    std::map<std::string, StructDef> structs;
    // Log 209: structs the prototype cannot represent (pointer, array, narrow
    // fields...), by tag and typedef name, with the reason. A file may carry
    // them (headers); a function that uses one is rejected with that reason.
    std::map<std::string, std::string> badStructs;
    // Log 209: names of skipped typedefs (pointer, array, union, function,
    // `long`...), so that using one reports the type instead of a parse error.
    std::set<std::string> otherTypedefs;
    // Log 210: `typedef struct S T;` before `struct S { ... }` (C allows it,
    // headers do it): T is bound when S is defined.
    std::map<std::string, std::vector<std::string>> pendingAliases;
    // A pointer into the parameter's array: its index (in ints) lives in `var`
    // (-1: the parameter itself, index 0); `stride` ints per element.
    struct PtrVar {
        int var = -1;
        int stride = 1;
        const StructDef* sd = nullptr;
    };
    std::map<std::string, PtrVar> ptrs;
    bool lvalueMode = false;  // parsePostfix: an assignment may follow
    bool pointeeConst = false;  // the struct parameter is `const struct S *`
    // Log 210: the element type of the array parameter. 8- and 16-bit
    // elements are loaded with their conversion (zero- or sign-extended) and
    // stored truncated, so the int array the harness passes reads like the
    // byte buffer the adapter builds from it.
    CType elemType;
    bool wideUsed = false;  // a 64-bit type appears
    // Log 221: the function (or a helper) uses a 64-bit type, so Mini-C runs
    // on the word64 machine: scalars are 64-bit, and every 32-bit result is
    // brought back to its 32-bit value (sign-extended) where it could leave it.
    bool word64 = false;

    const Token& peek(size_t ahead = 0) const { return toks[std::min(pos + ahead, toks.size() - 1)]; }
    bool isPunct(const char* p, size_t ahead = 0) const {
        return peek(ahead).kind == Tok::Punct && peek(ahead).text == p;
    }
    bool isWord(const char* w, size_t ahead = 0) const {
        return peek(ahead).kind == Tok::Ident && peek(ahead).text == w;
    }
    bool eat(const char* p) {
        if (!isPunct(p)) return false;
        ++pos;
        return true;
    }
    void expect(const char* p) {
        if (!eat(p)) failAt(peek().line, std::string("expected '") + p + "', found '" + peek().text + "'");
    }
    std::string ident() {
        if (peek().kind != Tok::Ident) failAt(peek().line, "expected an identifier, found '" + peek().text + "'");
        return toks[pos++].text;
    }

    // The integer types of up to 32 bits: `int`, `unsigned`, `char`, `short`
    // with `signed`/`unsigned`, the <stdint.h> names of 8, 16 and 32 bits,
    // each optionally `const`. `long` and the rest are rejected.
    bool atIntTypeAt(size_t k) const {
        if (isWord("const", k)) ++k;
        for (const char* w : {"int", "int32_t", "signed", "unsigned", "uint32_t", "char", "short", "uint8_t", "int8_t",
                              "uint16_t", "int16_t", "long", "size_t", "ssize_t", "uint64_t", "int64_t", "ptrdiff_t",
                              "uintptr_t", "intptr_t", "_Bool", "bool"})
            if (isWord(w, k)) return true;
        return false;
    }
    bool atIntType() const { return atIntTypeAt(0); }
    // Consumes one of those types.
    CType intType() {
        if (isWord("const")) ++pos;
        int line = peek().line;
        std::string t = ident();
        auto make = [](int bits, bool u, const char* spelling) {
            CType c;
            c.bits = bits;
            c.isUnsigned = u;
            c.spelling = spelling;
            return c;
        };
        CType c;
        // Log 210: 64-bit types are modelled in 32 bits (`wide`), under the
        // stated assumption that their values fit; the import header says so.
        auto wide = [&](bool u, const std::string& spelling) {
            CType w = make(64, u, "long long");
            w.wide = true;
            w.spelling = spelling;
            wideUsed = true;
            return w;
        };
        // `long`, `unsigned long int`, `long unsigned int` (glibc's size_t),
        // `long long`... : C allows the words in any order.
        auto longType = [&](bool u, int longs) {
            while (isWord("long") || isWord("int") || isWord("unsigned") || isWord("signed")) {
                if (isWord("long")) ++longs;
                if (isWord("unsigned")) u = true;
                ++pos;
            }
            return wide(u, std::string(u ? "unsigned " : "") + (longs > 1 ? "long long" : "long"));
        };
        if (t == "size_t" || t == "uint64_t" || t == "uintptr_t") {
            c = wide(true, t);
        } else if (t == "ssize_t" || t == "int64_t" || t == "ptrdiff_t" || t == "intptr_t") {
            c = wide(false, t);
        } else if (t == "long") {
            c = longType(false, 1);
        } else if ((t == "signed" || t == "unsigned") && isWord("long")) {
            c = longType(t == "unsigned", 0);
        } else if (t == "int" && isWord("long")) {
            c = longType(false, 0);
        } else if (t == "_Bool" || t == "bool") {
            c = make(1, true, "_Bool");  // log 218: any value converts to x != 0
        } else if (t == "int" || t == "int32_t") {
            c = make(32, false, "int");
        } else if (t == "uint32_t") {
            c = make(32, true, "unsigned");
        } else if (t == "uint8_t") {
            c = make(8, true, "unsigned char");
        } else if (t == "int8_t") {
            c = make(8, false, "signed char");
        } else if (t == "uint16_t") {
            c = make(16, true, "unsigned short");
        } else if (t == "int16_t") {
            c = make(16, false, "short");
        } else if (t == "char") {
            c = make(8, false, "char");
        } else if (t == "short") {
            if (isWord("int")) ++pos;
            c = make(16, false, "short");
        } else if (t == "signed" || t == "unsigned") {
            bool u = t == "unsigned";
            if (isWord("char")) {
                ++pos;
                c = make(8, u, u ? "unsigned char" : "signed char");
            } else if (isWord("short")) {
                ++pos;
                if (isWord("int")) ++pos;
                c = make(16, u, u ? "unsigned short" : "short");
            } else {
                if (isWord("int")) ++pos;
                c = make(32, u, u ? "unsigned" : "int");
            }
        } else {
            failAt(line, "type '" + t + "' not supported (integers of up to 32 bits)");
        }
        if (isWord("const")) ++pos;
        return c;
    }
    // `struct S`, `const struct S`, or a typedef name of a struct, at k.
    bool atStructTypeAt(size_t k) const {
        if (isWord("const", k)) ++k;
        if (isWord("struct", k)) return true;
        return peek(k).kind == Tok::Ident && (structs.count(peek(k).text) > 0 || badStructs.count(peek(k).text) > 0);
    }
    const StructDef& structType() {
        if (isWord("const")) ++pos;
        int line = peek().line;
        std::string key = ident();
        if (key == "struct") key = "struct " + ident();
        if (isWord("const")) ++pos;
        auto it = structs.find(key);
        if (it == structs.end()) {
            auto bad = badStructs.find(key);
            if (bad != badStructs.end()) failAt(line, "struct '" + key + "': " + bad->second);
            failAt(line, "unknown struct '" + key + "'");
        }
        return it->second;
    }

    // Top level: `struct S { fields };`, `typedef struct [S] { fields } T;` or
    // `typedef struct S T;`. Fields: int/unsigned (32 bits, so no padding).
    void structDefinition() {
        int line = peek().line;
        bool isTypedef = isWord("typedef");
        if (isTypedef) ++pos;
        if (!isWord("struct")) failAt(line, "only typedefs of structs are supported");
        ++pos;
        std::string tag;
        if (peek().kind == Tok::Ident) tag = "struct " + ident();
        StructDef d;
        if (eat("{")) {
            while (!eat("}")) {
                int fl = peek().line;
                rejectOtherTypes();
                if (!atIntType()) failAt(fl, "struct fields must be int or unsigned");
                CType t = intType();
                if (t.narrow()) failAt(fl, "struct fields narrower than 32 bits not supported (padding)");
                if (t.wide) failAt(fl, "64-bit struct fields not supported");
                for (;;) {
                    if (isPunct("*")) failAt(peek().line, "pointer fields not supported");
                    std::string f = ident();
                    if (isPunct("[")) failAt(peek().line, "array fields not supported");
                    d.fields.push_back(f);
                    d.types.push_back(t);
                    if (eat(";")) break;
                    expect(",");
                }
            }
            if (d.fields.empty()) failAt(line, "empty struct");
            std::string body = "{";
            for (size_t k = 0; k < d.fields.size(); ++k) body += " " + d.types[k].spelling + " " + d.fields[k] + ";";
            body += " }";
            if (!tag.empty()) {
                d.spelling = tag;
                d.definition = tag + " " + body + ";\n";
                d.names = {tag.substr(7)};
                structs[tag] = d;
                for (const auto& alias : pendingAliases[tag]) {
                    StructDef td = d;
                    td.spelling = alias;
                    td.names.push_back(alias);
                    td.definition = "typedef " + tag + " " + alias + ";\n" + d.definition;
                    structs[alias] = td;
                    badStructs.erase(alias);
                }
                pendingAliases.erase(tag);
            }
            if (isTypedef) {
                std::string name = ident();
                StructDef td = d;
                td.spelling = name;
                td.names.push_back(name);
                td.definition = tag.empty() ? "typedef struct " + body + " " + name + ";\n"
                                            : d.definition + "typedef " + tag + " " + name + ";\n";
                structs[name] = td;
            }
        } else {
            if (!isTypedef || tag.empty()) failAt(line, "expected a struct definition");
            auto it = structs.find(tag);
            if (it == structs.end()) {
                std::string name = ident();
                expect(";");
                pendingAliases[tag].push_back(name);
                badStructs[name] = "typedef of an undefined '" + tag + "'";
                return;
            }
            std::string name = ident();
            StructDef td = it->second;
            td.spelling = name;
            td.names.push_back(name);
            td.definition = it->second.definition + "typedef " + tag + " " + name + ";\n";
            structs[name] = td;
        }
        expect(";");
    }

    CType varType(int v) const {
        auto it = varTypes.find(v);
        return it == varTypes.end() ? CType() : it->second;
    }
    // ---- log 221: 64-bit values on the word64 machine
    // A 64-bit constant: an int constant when it fits, else built from its
    // halves (gcc folds the expression back into one constant).
    static ExprPtr k64(long long v) {
        if (v >= INT_MIN && v <= INT_MAX) return makeIntConst(static_cast<int>(v));
        int hi = static_cast<int>(v >> 32);
        uint32_t lo = static_cast<uint32_t>(v);
        ExprPtr e = makeBinOp(ExprKind::Shl, makeIntConst(hi), makeIntConst(32));
        if (lo == 0) return e;
        ExprPtr low = lo <= static_cast<uint32_t>(INT_MAX)
                          ? makeIntConst(static_cast<int>(lo))
                          : makeBinOp(ExprKind::BitOr, makeIntConst(static_cast<int>(lo & 0x7FFFFFFFu)),
                                      makeBinOp(ExprKind::Shl, makeIntConst(1), makeIntConst(31)));
        return makeBinOp(ExprKind::BitOr, std::move(e), std::move(low));
    }
    // The low 32 bits, sign-extended: the value a 32-bit C type holds.
    static ExprPtr sext32(ExprPtr x) {
        if (x->kind == ExprKind::IntConst) return x;
        return makeBinOp(ExprKind::Shr, makeBinOp(ExprKind::Shl, std::move(x), makeIntConst(32)), makeIntConst(32));
    }
    // The low 32 bits, zero-extended: an unsigned int as a 64-bit value.
    static ExprPtr zext32(ExprPtr x) {
        if (x->kind == ExprKind::IntConst && x->intValue >= 0) return x;
        if (x->kind == ExprKind::IntConst) return k64(static_cast<uint32_t>(x->intValue));
        return makeBinOp(ExprKind::BitAnd, std::move(x), k64(0xFFFFFFFFLL));
    }
    // A promoted value of type `from` brought to the common type `to`.
    static ExprPtr widen(ExprPtr x, VT from, VT to) {
        if (to.w && !from.w && from.u) return zext32(std::move(x));
        return x;
    }

    ExprPtr convert(ExprPtr x, const CType& t) const { return convert(std::move(x), VT{}, t); }
    // A value of promoted type `from` converted to `t`: a 64-bit target keeps
    // the value (an unsigned int is zero-extended); a 32-bit one keeps the low
    // 32 bits; a narrower one truncates to its bits, zero- or sign-extended.
    ExprPtr convert(ExprPtr x, VT from, const CType& t) const {
        if (t.bits == 1) {
            if (x->kind == ExprKind::IntConst) return makeIntConst(x->intValue != 0);
            return makeBinOp(ExprKind::Ne, std::move(x), makeIntConst(0));
        }
        if (t.bits == 64) return !from.w && from.u ? zext32(std::move(x)) : std::move(x);
        if (word64 && from.w && t.bits == 32) return sext32(std::move(x));
        if (!t.narrow()) return x;
        int shift = (word64 ? 64 : 32) - t.bits;
        if (x->kind == ExprKind::IntConst) {
            uint32_t low = static_cast<uint32_t>(x->intValue) & ((1u << t.bits) - 1);
            if (!t.isUnsigned && (low >> (t.bits - 1))) low |= ~((1u << t.bits) - 1);
            return makeIntConst(static_cast<int>(low));
        }
        if (t.isUnsigned) return makeBinOp(ExprKind::BitAnd, std::move(x), makeIntConst((1 << t.bits) - 1));
        return makeBinOp(ExprKind::Shr, makeBinOp(ExprKind::Shl, std::move(x), makeIntConst(shift)),
                         makeIntConst(shift));
    }
    void rejectOtherTypes() {
        if (atStructTypeAt(0)) return;  // log 208d: checked where a type is parsed
        static const char* other[] = {"float",  "double", "struct", "union",  "enum",    "typedef",  "goto",   "switch"};
        if (peek().kind != Tok::Ident) return;
        if (otherTypedefs.count(peek().text))
            failAt(peek().line, "type '" + peek().text + "' not supported (typedef of a non-integer type)");
        for (const char* w : other)
            if (peek().text == w) failAt(peek().line, "'" + peek().text + "' not supported in this prototype");
    }

    bool declared(const std::string& name) const {
        for (const auto& s : scopes)
            if (s.count(name)) return true;
        return false;
    }
    int lookup(const std::string& name, int line) const {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            auto f = it->find(name);
            if (f != it->end()) return f->second;
        }
        if (ptrs.count(name)) failAt(line, "pointer '" + name + "' used as an integer");
        failAt(line, "unknown identifier '" + name + "'");
    }

    // ------------------------------------------------------ expressions

    CExprPtr parseExpr() { return parseConditional(); }

    CExprPtr parseConditional() {
        CExprPtr c = parseBinary(1);
        if (!isPunct("?")) return c;
        int line = peek().line;
        ++pos;
        auto e = node("?:", line);
        e->kids.push_back(std::move(c));
        e->kids.push_back(parseExpr());
        expect(":");
        e->kids.push_back(parseConditional());
        return e;
    }

    CExprPtr parseBinary(int minPrec) {
        CExprPtr lhs = parseUnary();
        for (;;) {
            if (peek().kind != Tok::Punct) return lhs;
            std::string op = peek().text;
            int p = precedence(op);
            if (p == 0 || p < minPrec) return lhs;
            int line = peek().line;
            ++pos;
            CExprPtr rhs = parseBinary(p + 1);
            auto e = node(op, line);
            e->kids.push_back(std::move(lhs));
            e->kids.push_back(std::move(rhs));
            lhs = std::move(e);
        }
    }

    CExprPtr parseUnary() {
        int line = peek().line;
        if (eat("-")) {
            CExprPtr k = parseUnary();
            if (k->op == "num") {
                k->value = -k->value;
                return k;
            }
            auto e = node("neg", line);
            e->kids.push_back(std::move(k));
            return e;
        }
        if (eat("+")) return parseUnary();
        if (isPunct("~") || isPunct("!")) {
            auto e = node(toks[pos++].text, line);
            e->kids.push_back(parseUnary());
            return e;
        }
        if (isPunct("++") || isPunct("--"))
            failAt(line, "'" + peek().text + "' inside an expression not supported (side effects)");
        if (isPunct("*") || isPunct("&")) {  // log 208d: dereference, address of an element
            auto e = node(toks[pos++].text == "*" ? "deref" : "addr", line);
            e->kids.push_back(parseUnary());
            return e;
        }
        // A cast between int and unsigned keeps the bits and changes the type;
        // a cast to a narrower type truncates.
        // Log 219: a cast to a 64-bit type is modelled in 32 bits (wide), like its variables.
        if (isPunct("(") && atIntTypeAt(1)) {
            ++pos;
            auto e = node("cast", line);
            e->type = intType();
            expect(")");
            e->kids.push_back(parseUnary());
            return e;
        }
        return parsePostfix();
    }

    CExprPtr parsePostfix() {
        const Token& t = peek();
        CExprPtr e;
        if (t.kind == Tok::Number) {
            e = node("num", t.line);
            e->value = t.value;
            e->isUnsigned = t.isUnsigned;
            e->isLong = t.isLong;
            ++pos;
        } else if (t.kind == Tok::Ident) {
            e = node("id", t.line);
            e->name = t.text;
            ++pos;
            if (eat("(")) {
                auto call = node("call", t.line);
                call->name = t.text;
                if (!eat(")")) {
                    do call->kids.push_back(parseExpr());
                    while (eat(","));
                    expect(")");
                }
                e = std::move(call);
            }
        } else if (eat("(")) {
            e = parseExpr();
            if (isPunct(",")) failAt(peek().line, "comma operator not supported");
            expect(")");
        } else {
            failAt(t.line, "unexpected '" + t.text + "' in expression");
        }
        // log 208d: postfix chains on pointers: p[i], p->f, p[i].f, (*p).f
        for (;;) {
            int line = peek().line;
            if (eat("[")) {
                auto ix = node("index", line);
                ix->kids.push_back(parseExpr());
                ix->kids.push_back(std::move(e));
                expect("]");
                e = std::move(ix);
            } else if (eat("->")) {
                auto f = node("field", line);
                f->name = ident();
                auto d = node("deref", line);
                d->kids.push_back(std::move(e));
                f->kids.push_back(std::move(d));
                e = std::move(f);
            } else if (eat(".")) {
                auto f = node("field", line);
                f->name = ident();
                f->kids.push_back(std::move(e));
                e = std::move(f);
            } else {
                break;
            }
        }
        if (lvalueMode) return e;
        static const char* assigns[] = {"=",  "++", "--", "+=", "-=", "*=",  "/=",
                                        "%=", "&=", "|=", "^=", "<<=", ">>="};
        for (const char* a : assigns)
            if (isPunct(a)) failAt(peek().line, "assignment inside an expression not supported");
        return e;
    }

    int newTemp() { return nextVar++; }

    static ExprPtr truth(ExprPtr e) {
        if (isBoolKind(e->kind)) return e;
        return makeBinOp(ExprKind::Ne, std::move(e), makeIntConst(0));
    }

    // ------------------------------------------------ pointers (log 208d)

    static ExprPtr addIndex(ExprPtr a, ExprPtr b) {
        if (b->kind == ExprKind::IntConst && b->intValue == 0) return a;
        if (a->kind == ExprKind::IntConst && a->intValue == 0) return b;
        return makeBinOp(ExprKind::Add, std::move(a), std::move(b));
    }
    static ExprPtr scaled(ExprPtr i, int stride) {
        if (stride == 1) return i;
        if (i->kind == ExprKind::IntConst) return makeIntConst(i->intValue * stride);
        return makeBinOp(ExprKind::Mul, std::move(i), makeIntConst(stride));
    }

    bool isPointerExpr(const CExpr& e) const {
        if (e.op == "id") return ptrs.count(e.name) > 0;
        if (e.op == "addr") return true;
        if (e.op == "+") return isPointerExpr(*e.kids[0]) != isPointerExpr(*e.kids[1]);
        if (e.op == "-") return isPointerExpr(*e.kids[0]) && !isPointerExpr(*e.kids[1]);
        return false;
    }

    // A pointer-valued expression as its index into arr (in ints).
    ExprPtr lowerPointer(const CExpr& e, std::vector<StmtPtr>& pre, PtrVar& t) {
        if (e.op == "id") {
            auto it = ptrs.find(e.name);
            if (it == ptrs.end()) failAt(e.line, "'" + e.name + "' is not a pointer into the array parameter");
            t = it->second;
            return t.var < 0 ? makeIntConst(0) : makeVar(t.var);
        }
        if (e.op == "addr") {
            const CExpr& x = *e.kids[0];
            if (x.op == "index" || x.op == "deref") return elementAddress(x, pre, t);
            if (x.op == "field") {
                bool u = false;
                ExprPtr a = scalarAddress(x, pre, u);
                t = PtrVar{-1, 1, nullptr};
                return a;
            }
            failAt(e.line, "'&' only of an array element or a field (no pointers to locals)");
        }
        if (e.op == "+" || e.op == "-") {
            bool leftPtr = isPointerExpr(*e.kids[0]);
            if (!leftPtr && e.op == "-") failAt(e.line, "integer minus pointer");
            ExprPtr base = lowerPointer(leftPtr ? *e.kids[0] : *e.kids[1], pre, t);
            ExprPtr off = scaled(lower(leftPtr ? *e.kids[1] : *e.kids[0], pre), t.stride);
            if (e.op == "-") return makeBinOp(ExprKind::Sub, std::move(base), std::move(off));
            return addIndex(std::move(base), std::move(off));
        }
        failAt(e.line, "pointer expression '" + e.op + "' not supported (pointers into the array parameter only)");
    }

    // The first int of the element an `index` (p[i]) or `deref` (*p) names.
    ExprPtr elementAddress(const CExpr& x, std::vector<StmtPtr>& pre, PtrVar& t) {
        if (x.op == "deref") return lowerPointer(*x.kids[0], pre, t);
        ExprPtr base = lowerPointer(*x.kids[1], pre, t);
        return addIndex(std::move(base), scaled(lower(*x.kids[0], pre), t.stride));
    }

    // The index of an int lvalue: *p, p[i] (int pointers) or a field.
    ExprPtr scalarAddress(const CExpr& x, std::vector<StmtPtr>& pre, bool& isUnsigned) {
        isUnsigned = false;
        PtrVar t;
        if (x.op == "field") {
            const CExpr& base = *x.kids[0];
            if (base.op != "deref" && base.op != "index") failAt(x.line, "field of a struct not reached through the pointer parameter");
            ExprPtr a = elementAddress(base, pre, t);
            if (!t.sd) failAt(x.line, "'." + x.name + "' on a pointer to int");
            int off = t.sd->offset(x.name, x.line);
            isUnsigned = t.sd->types[static_cast<size_t>(off)].isUnsigned;
            return addIndex(std::move(a), makeIntConst(off));
        }
        if (x.op != "index" && x.op != "deref") failAt(x.line, "not an lvalue of the array");
        ExprPtr a = elementAddress(x, pre, t);
        if (t.sd) failAt(x.line, "a whole struct used as a value (use its fields)");
        isUnsigned = elemType.promotedUnsigned();
        return a;
    }

    // Lowers a C expression to a pure Mini-C expression, appending to `pre`
    // the statements that must run first (short-circuit and ?: temporaries).
    ExprPtr lower(const CExpr& e, std::vector<StmtPtr>& pre) {
        VT t;
        return lower(e, pre, t);
    }

    // The same, also giving the expression's promoted C type (log 221: VT).
    // On the 32-bit machine Mini-C values are the int with the same bits; the
    // type only changes ordered comparisons, `>>`, `/` and `%`. On the word64
    // machine a 32-bit value is held sign-extended and a 64-bit one as is.
    ExprPtr lower(const CExpr& e, std::vector<StmtPtr>& pre, VT& t) {
        t = VT{};
        if (e.op == "num") {
            t.u = e.isUnsigned;
            t.w = e.isLong;
            if (t.w) {
                if (!word64) failAt(e.line, "internal: a 64-bit literal outside word64 mode");
                return k64(e.value);
            }
            if (!e.isUnsigned && e.value > INT_MAX) failAt(e.line, "integer literal does not fit in int");
            return makeIntConst(static_cast<int>(static_cast<uint32_t>(e.value)));
        }
        if (e.op == "id") {
            if (ptrs.count(e.name)) failAt(e.line, "pointer '" + e.name + "' used as an integer");
            if ((e.name == "true" || e.name == "false") && !declared(e.name)) return makeIntConst(e.name == "true");
            int v = lookup(e.name, e.line);
            t = vtOf(varType(v));
            return makeVar(v);
        }
        if (e.op == "call") return inlineCall(e, pre, t);
        if (e.op == "index" || e.op == "deref" || e.op == "field") {
            bool u = false;
            ExprPtr a = scalarAddress(e, pre, u);
            t.u = u;
            if (e.op != "field" && elemType.narrow()) return convert(makeArrayAccess(std::move(a)), elemType);
            return makeArrayAccess(std::move(a));
        }
        if (e.op == "addr") failAt(e.line, "an address used as an integer");
        if (e.op == "cast") {
            VT from;
            ExprPtr x = lower(*e.kids[0], pre, from);
            t = vtOf(e.type);
            return convert(std::move(x), from, e.type);
        }
        if (e.op == "neg") {
            ExprPtr r = makeBinOp(ExprKind::Sub, makeIntConst(0), lower(*e.kids[0], pre, t));
            return word64 && !t.w ? sext32(std::move(r)) : std::move(r);
        }
        if (e.op == "~") return makeBinOp(ExprKind::BitXor, lower(*e.kids[0], pre, t), makeIntConst(-1));
        if (e.op == "!") return makeBinOp(ExprKind::Eq, lower(*e.kids[0], pre), makeIntConst(0));
        if (e.op == "&&" || e.op == "||") {
            bool isAnd = e.op == "&&";
            ExprPtr a = truth(lower(*e.kids[0], pre));
            if (cannotFail(*e.kids[1])) {
                std::vector<StmtPtr> inner;
                ExprPtr b = truth(lower(*e.kids[1], inner));
                if (inner.empty())
                    return makeBinOp(isAnd ? ExprKind::BitAnd : ExprKind::BitOr, std::move(a), std::move(b));
            }
            int tmp = newTemp();
            pre.push_back(makeAssign(tmp, std::move(a)));
            std::vector<StmtPtr> body;
            ExprPtr b = truth(lower(*e.kids[1], body));
            body.push_back(makeAssign(tmp, std::move(b)));
            ExprPtr guard = isAnd ? makeVar(tmp) : makeBinOp(ExprKind::Eq, makeVar(tmp), makeIntConst(0));
            pre.push_back(makeIf(std::move(guard), std::move(body)));
            return makeVar(tmp);
        }
        if (e.op == "?:") {
            ExprPtr c = lower(*e.kids[0], pre);
            int tmp = newTemp();
            std::vector<StmtPtr> thenBody, elseBody;
            VT tx, ty;
            ExprPtr x = lower(*e.kids[1], thenBody, tx);
            ExprPtr y = lower(*e.kids[2], elseBody, ty);
            t = commonType(tx, ty);
            thenBody.push_back(makeAssign(tmp, widen(std::move(x), tx, t)));
            elseBody.push_back(makeAssign(tmp, widen(std::move(y), ty, t)));
            pre.push_back(makeIf(std::move(c), std::move(thenBody), std::move(elseBody)));
            return makeVar(tmp);
        }
        if (binaryKinds().find(e.op) == binaryKinds().end()) failAt(e.line, "operator '" + e.op + "' not supported");
        bool pa = isPointerExpr(*e.kids[0]), pb = isPointerExpr(*e.kids[1]);
        if (pa || pb) {
            // log 208d: p - q (elements) and pointer comparisons, on indices
            ExprKind k = binaryKinds().at(e.op);
            bool cmp = isBoolKind(k);
            if (!(pa && pb) || !(cmp || e.op == "-"))
                failAt(e.line, "pointer arithmetic with an integer result other than p - q or a comparison");
            PtrVar ta, tb;
            ExprPtr a = lowerPointer(*e.kids[0], pre, ta);
            ExprPtr b = lowerPointer(*e.kids[1], pre, tb);
            if (ta.stride != tb.stride || ta.sd != tb.sd) failAt(e.line, "pointers to different types");
            if (cmp) return makeBinOp(k, std::move(a), std::move(b));
            ExprPtr d = makeBinOp(ExprKind::Sub, std::move(a), std::move(b));
            return ta.stride == 1 ? std::move(d) : makeBinOp(ExprKind::Div, std::move(d), makeIntConst(ta.stride));
        }
        VT ta, tb;
        ExprPtr a = lower(*e.kids[0], pre, ta);
        ExprPtr b = lower(*e.kids[1], pre, tb);
        return binary(e.op, std::move(a), ta, std::move(b), tb, e.line, pre, t);
    }

    // x with its sign bit flipped (32 or 64 bits): unsigned order is signed
    // order of the flipped values.
    static ExprPtr flipSign(ExprPtr x, bool w = false) {
        if (!w && x->kind == ExprKind::IntConst) return makeIntConst(x->intValue ^ INT_MIN);
        return makeBinOp(ExprKind::BitXor, std::move(x), w ? k64(LLONG_MIN) : makeIntConst(INT_MIN));
    }

    // A pure operand used twice: a variable or constant as is, anything else
    // through a temporary (evaluated once, in order).
    ExprPtr reusable(ExprPtr x, std::vector<StmtPtr>& pre) {
        if (x->kind == ExprKind::Var || x->kind == ExprKind::IntConst) return x;
        int t = newTemp();
        pre.push_back(makeAssign(t, std::move(x)));
        return makeVar(t);
    }

    static ExprPtr unsignedGe(ExprPtr a, ExprPtr b, bool w = false) {
        return makeBinOp(ExprKind::Ge, flipSign(std::move(a), w), flipSign(std::move(b), w));
    }

    // Logical `a >> b` at 32 or 64 bits (as unsigned) with the arithmetic
    // Mini-C shift: the copied sign bits cleared, mask = ~((MIN >> b) << 1).
    // A count outside the type's width still fails, as it is undefined in C.
    ExprPtr logicalShr(ExprPtr a, ExprPtr b, bool w, std::vector<StmtPtr>& pre) {
        int bits = w ? 64 : 32;
        if (b->kind == ExprKind::IntConst && b->intValue >= 0 && b->intValue < bits) {
            int n = b->intValue;
            if (n == 0) return a;
            ExprPtr mask = w ? k64(static_cast<long long>(~0ULL >> n))
                             : makeIntConst(static_cast<int>(0xFFFFFFFFu >> n));
            return makeBinOp(ExprKind::BitAnd, makeBinOp(ExprKind::Shr, std::move(a), std::move(b)), std::move(mask));
        }
        ExprPtr n = reusable(std::move(b), pre);
        ExprPtr high = makeBinOp(ExprKind::Shl,
                                 makeBinOp(ExprKind::Shr, w ? k64(LLONG_MIN) : makeIntConst(INT_MIN), n->clone()),
                                 makeIntConst(1));
        return makeBinOp(ExprKind::BitAnd, makeBinOp(ExprKind::Shr, std::move(a), std::move(n)),
                         makeBinOp(ExprKind::BitXor, std::move(high), makeIntConst(-1)));
    }

    // Unsigned `a / b` or `a % b` (32 bits on the 32-bit machine, or 64
    // bits: `w`) with signed Mini-C division only (Hacker's Delight 9-3, log
    // 196). For a below 2^(N-1) and b in 1..2^(N-1)-1, signed division is
    // already right. A divisor of 2^(N-1) or more makes the quotient a >= b
    // (0 or 1). Otherwise, with a at or above 2^(N-1), q = ((a >>> 1) / b) << 1
    // is the quotient or one less: one more when a - q*b is still >= b. The
    // remainder is a - q*b. A zero divisor still fails, as in C.
    ExprPtr unsignedDivide(bool divide, ExprPtr a, ExprPtr b, std::vector<StmtPtr>& pre, bool w = false) {
        if (b->kind == ExprKind::IntConst) {
            uint64_t d = w ? static_cast<uint64_t>(static_cast<long long>(b->intValue))
                           : static_cast<uint32_t>(b->intValue);
            if (d != 0 && (d & (d - 1)) == 0) {  // a power of two
                if (!divide)
                    return makeBinOp(ExprKind::BitAnd, std::move(a),
                                     w ? k64(static_cast<long long>(d - 1)) : makeIntConst(static_cast<int>(d - 1)));
                int n = 0;
                while ((1ULL << n) != d) ++n;
                return logicalShr(std::move(a), makeIntConst(n), w, pre);
            }
            if (d == 0) return makeBinOp(divide ? ExprKind::Div : ExprKind::Mod, std::move(a), std::move(b));
        }
        ExprPtr x = reusable(std::move(a), pre);
        ExprPtr y = reusable(std::move(b), pre);
        int q = newTemp();
        auto halfQuotient = [&] {
            // q = ((x >>> 1) / y) << 1; if (x - q*y >= y) q = q + 1;
            std::vector<StmtPtr> body;
            ExprPtr half = makeBinOp(ExprKind::BitAnd, makeBinOp(ExprKind::Shr, x->clone(), makeIntConst(1)),
                                     w ? k64(LLONG_MAX) : makeIntConst(INT_MAX));
            body.push_back(makeAssign(q, makeBinOp(ExprKind::Shl, makeBinOp(ExprKind::Div, std::move(half), y->clone()),
                                                   makeIntConst(1))));
            ExprPtr rest = makeBinOp(ExprKind::Sub, x->clone(), makeBinOp(ExprKind::Mul, makeVar(q), y->clone()));
            std::vector<StmtPtr> bump;
            bump.push_back(makeAssign(q, makeBinOp(ExprKind::Add, makeVar(q), makeIntConst(1))));
            body.push_back(makeIf(unsignedGe(std::move(rest), y->clone(), w), std::move(bump)));
            return body;
        };
        std::vector<StmtPtr> small, large;
        small.push_back(makeAssign(q, makeBinOp(ExprKind::Div, x->clone(), y->clone())));
        large = halfQuotient();
        StmtPtr byDividend = makeIf(makeBinOp(ExprKind::Ge, x->clone(), makeIntConst(0)), std::move(small),
                                    std::move(large));
        bool constantDivisor = y->kind == ExprKind::IntConst;
        if (constantDivisor && y->intValue < 0) {
            pre.push_back(makeAssign(q, unsignedGe(x->clone(), y->clone(), w)));
        } else if (constantDivisor) {
            pre.push_back(std::move(byDividend));
        } else {
            std::vector<StmtPtr> huge, rest;
            huge.push_back(makeAssign(q, unsignedGe(x->clone(), y->clone(), w)));
            rest.push_back(std::move(byDividend));
            pre.push_back(makeIf(makeBinOp(ExprKind::Lt, y->clone(), makeIntConst(0)), std::move(huge), std::move(rest)));
        }
        if (divide) return makeVar(q);
        return makeBinOp(ExprKind::Sub, std::move(x), makeBinOp(ExprKind::Mul, makeVar(q), std::move(y)));
    }

    // `a op b` under C's usual arithmetic conversions (log 221: VT, LP64).
    ExprPtr binary(const std::string& op, ExprPtr a, VT ta, ExprPtr b, VT tb, int /*line*/,
                   std::vector<StmtPtr>& pre, VT& t) {
        ExprKind k = binaryKinds().at(op);
        bool shift = k == ExprKind::Shl || k == ExprKind::Shr;
        VT c = shift ? ta : commonType(ta, tb);  // a shift has its left operand's type
        if (!shift) {
            a = widen(std::move(a), ta, c);
            b = widen(std::move(b), tb, c);
        }
        t = isBoolKind(k) ? VT{} : c;
        if (c.w) {
            if (!c.u) return makeBinOp(k, std::move(a), std::move(b));
            switch (k) {
                case ExprKind::Lt:
                case ExprKind::Gt:
                case ExprKind::Le:
                case ExprKind::Ge:
                    return makeBinOp(k, flipSign(std::move(a), true), flipSign(std::move(b), true));
                case ExprKind::Shr: return logicalShr(std::move(a), std::move(b), true, pre);
                case ExprKind::Div:
                case ExprKind::Mod: return unsignedDivide(k == ExprKind::Div, std::move(a), std::move(b), pre, true);
                default: return makeBinOp(k, std::move(a), std::move(b));
            }
        }
        ExprPtr r = binary32(k, std::move(a), std::move(b), c.u, pre);
        // word64: a 32-bit result that can leave the 32-bit range wraps back.
        bool wraps = k == ExprKind::Add || k == ExprKind::Sub || k == ExprKind::Mul || k == ExprKind::Shl ||
                     (k == ExprKind::Div && !c.u);
        return word64 && wraps ? sext32(std::move(r)) : std::move(r);
    }

    ExprPtr binary32(ExprKind k, ExprPtr a, ExprPtr b, bool u, std::vector<StmtPtr>& pre) {
        if (!u) return makeBinOp(k, std::move(a), std::move(b));
        switch (k) {
            case ExprKind::Lt:
            case ExprKind::Gt:
            case ExprKind::Le:
            case ExprKind::Ge:
                // Unsigned order is signed order with the sign bit flipped.
                return makeBinOp(k, flipSign(std::move(a)), flipSign(std::move(b)));
            case ExprKind::Shr:
                if (word64) {
                    // the zero-extended value shifted; only a zero count can
                    // leave the int range
                    bool positive = b->kind == ExprKind::IntConst && b->intValue > 0;
                    ExprPtr r = makeBinOp(ExprKind::Shr, zext32(std::move(a)), std::move(b));
                    return positive ? std::move(r) : sext32(std::move(r));
                }
                return logicalShr(std::move(a), std::move(b), false, pre);
            case ExprKind::Div:
            case ExprKind::Mod:
                if (word64)  // exact on the zero-extended values
                    return sext32(makeBinOp(k, zext32(std::move(a)), zext32(std::move(b))));
                return unsignedDivide(k == ExprKind::Div, std::move(a), std::move(b), pre);
            default:
                // + - * << & | ^ == != : the same bits as for int.
                return makeBinOp(k, std::move(a), std::move(b));
        }
    }

    ExprPtr inlineCall(const CExpr& e, std::vector<StmtPtr>& pre, VT& rt) {
        auto h = helpers.find(e.name);
        if (h == helpers.end()) failAt(e.line, "call to '" + e.name + "': not a function defined in this file");
        if (!h->second.error.empty()) failAt(e.line, "cannot inline '" + e.name + "': " + h->second.error);
        if (std::find(inlining.begin(), inlining.end(), e.name) != inlining.end())
            failAt(e.line, "recursive helper '" + e.name + "' not supported");
        if (e.kids.size() != h->second.params.size())
            failAt(e.line, "'" + e.name + "' takes " + std::to_string(h->second.params.size()) + " arguments");
        std::map<std::string, int> bound;
        for (size_t k = 0; k < e.kids.size(); ++k) {
            VT at;
            ExprPtr v = lower(*e.kids[k], pre, at);
            const CType& ptype = h->second.paramTypes[k];
            VT pt = vtOf(ptype);
            int t;
            // An argument variable is used directly (temporaries never write
            // user variables) when its value already has the parameter's type.
            if (v->kind == ExprKind::Var &&
                (varType(v->varIndex).same(ptype) || (!ptype.narrow() && at.u == pt.u && at.w == pt.w))) {
                t = v->varIndex;
            } else {
                t = newTemp();
                pre.push_back(makeAssign(t, convert(std::move(v), at, ptype)));
                if (ptype.narrow() || ptype.isUnsigned || ptype.wide) varTypes[t] = ptype;
            }
            bound[h->second.params[k]] = t;
        }
        auto saved = std::move(scopes);
        scopes = {bound};
        inlining.push_back(e.name);
        VT bt;
        ExprPtr body = lower(*h->second.expr, pre, bt);
        ExprPtr r = convert(std::move(body), bt, h->second.returnType);
        inlining.pop_back();
        scopes = std::move(saved);
        rt = vtOf(h->second.returnType);
        return r;
    }

    // ------------------------------------------------------- statements

    // A loop body (see LoopCtx): translated directly, or wrapped when a
    // `continue` must still run the step / condition.
    std::vector<StmtPtr> loopBody(bool direct) {
        size_t save = pos;
        int saveVar = nextVar;
        std::map<int, CType> saveTypes = varTypes;
        loops.push_back({direct});
        auto b = body();
        LoopCtx c = loops.back();
        loops.pop_back();
        if (!c.needsWrap) return b;
        pos = save;
        nextVar = saveVar;
        varTypes = saveTypes;
        int flag = newTemp();
        loops.push_back({false, true, flag});
        b = body();
        c = loops.back();
        loops.pop_back();
        std::vector<StmtPtr> out;
        if (c.usedBreak) out.push_back(makeAssign(flag, makeIntConst(0)));
        b.push_back(makeBreak());
        out.push_back(makeWhile(makeIntConst(1), std::move(b)));
        if (c.usedBreak) {
            std::vector<StmtPtr> brk;
            brk.push_back(makeBreak());
            out.push_back(makeIf(makeVar(flag), std::move(brk)));
        }
        return out;
    }

    void appendAll(std::vector<StmtPtr>& out, std::vector<StmtPtr>& more) {
        for (auto& s : more) out.push_back(std::move(s));
        more.clear();
    }

    // A statement, or a braced block, as a list (a single statement body
    // opens its own scope too).
    std::vector<StmtPtr> body() {
        std::vector<StmtPtr> out;
        scopes.emplace_back();
        if (eat("{")) {
            while (!eat("}")) {
                if (peek().kind == Tok::End) failAt(peek().line, "unexpected end of file");
                statement(out);
            }
        } else {
            statement(out);
        }
        scopes.pop_back();
        return out;
    }

    // `x = e`, `x op= e`, `x++`, `++x`, `a[i] = e`, `*p = e`, `p->f += e`,
    // `p++`, `p = q + 1`, ... without the `;`.
    void simpleStatement(std::vector<StmtPtr>& out) {
        int line = peek().line;
        std::string prefix;
        if (isPunct("++") || isPunct("--")) prefix = toks[pos++].text;
        if (peek().kind != Tok::Ident && !isPunct("*") && !isPunct("("))
            failAt(line, "expected an assignment, found '" + peek().text + "'");
        if (peek().kind == Tok::Ident && isPunct("(", 1))
            failAt(line, "a call as a statement is not supported ('" + peek().text + "'): its value is unused");
        lvalueMode = true;
        CExprPtr target = parseUnary();
        lvalueMode = false;
        std::string op;  // "=" or the binary operator of a compound/increment
        bool increment = false;
        if (!prefix.empty()) {
            op = prefix == "++" ? "+" : "-";
            increment = true;
        } else if (isPunct("++") || isPunct("--")) {
            op = toks[pos++].text == "++" ? "+" : "-";
            increment = true;
        } else if (eat("=")) {
            op = "=";
        } else {
            static const char* compound[] = {"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="};
            for (const char* c : compound)
                if (op.empty() && isPunct(c)) {
                    op = std::string(c).substr(0, std::char_traits<char>::length(c) - 1);
                    ++pos;
                }
            if (op.empty()) failAt(line, "expression statement without an assignment not supported");
        }
        std::vector<StmtPtr> pre;
        if (target->op == "id" && ptrs.count(target->name)) {
            // log 208d: a pointer variable moves through the array
            PtrVar& pv = ptrs[target->name];
            if (pv.var < 0) failAt(line, "internal: the moving parameter pointer has no variable");
            ExprPtr value;
            if (op == "=") {
                PtrVar t;
                value = lowerPointer(*parseExpr(), pre, t);
                if (t.stride != pv.stride || t.sd != pv.sd) failAt(line, "pointers to different types");
            } else if (op == "+" || op == "-") {
                ExprPtr d = increment ? makeIntConst(1) : lower(*parseExpr(), pre);
                value = makeBinOp(op == "+" ? ExprKind::Add : ExprKind::Sub, makeVar(pv.var), scaled(std::move(d), pv.stride));
            } else {
                failAt(line, "pointer '" + target->name + "' only moves by + and -");
            }
            appendAll(out, pre);
            out.push_back(makeAssign(pv.var, std::move(value)));
            return;
        }
        bool element = target->op != "id";
        bool elemUnsigned = false;
        ExprPtr ix = element ? scalarAddress(*target, pre, elemUnsigned) : nullptr;
        int var = element ? -1 : lookup(target->name, line);
        ExprPtr value;
        VT tv;
        if (op == "=") {
            value = lower(*parseExpr(), pre, tv);
            if (isPunct("=")) failAt(line, "chained assignment not supported");
        } else {
            if (element) ix = reusable(std::move(ix), pre);
            ExprPtr cur = element ? makeArrayAccess(ix->clone()) : makeVar(var);
            if (element && elemType.narrow() && target->op != "field") cur = convert(std::move(cur), elemType);
            VT curType = element ? VT{elemUnsigned, false} : vtOf(varType(var)), operandType;
            ExprPtr operand = increment ? makeIntConst(1) : lower(*parseExpr(), pre, operandType);
            value = binary(op, std::move(cur), curType, std::move(operand), operandType, line, pre, tv);
        }
        appendAll(out, pre);
        if (element) {
            if (elemType.narrow() && target->op != "field") value = convert(std::move(value), tv, elemType);
            out.push_back(makeAssignArray(std::move(ix), std::move(value)));
        } else {
            out.push_back(makeAssign(var, convert(std::move(value), tv, varType(var))));
        }
    }

    // log 208d: `int *p = e, *q;` / `const struct S *p = e;` (pointers into the array parameter).
    void pointerDeclarator(int stride, const StructDef* sd, std::vector<StmtPtr>& out) {
        int line = peek().line;
        if (isWord("const")) ++pos;
        std::string name = ident();
        if (isPunct("[")) failAt(line, "local arrays not supported");
        if (ptrs.count(name) || std::any_of(scopes.begin(), scopes.end(), [&](const auto& m) { return m.count(name) > 0; }))
            failAt(line, "pointer '" + name + "' shadows another name");
        PtrVar pv{nextVar++, stride, sd};
        if (eat("=")) {
            std::vector<StmtPtr> pre;
            PtrVar t;
            ExprPtr init = lowerPointer(*parseExpr(), pre, t);
            if (t.stride != stride || t.sd != sd) failAt(line, "pointers to different types");
            appendAll(out, pre);
            out.push_back(makeAssign(pv.var, std::move(init)));
        }
        ptrs[name] = pv;
    }

    void declaration(std::vector<StmtPtr>& out) {
        if (atStructTypeAt(0)) {
            const StructDef& sd = structType();
            for (;;) {
                if (!eat("*")) failAt(peek().line, "local structs not supported (only pointers into the parameter)");
                pointerDeclarator(static_cast<int>(sd.fields.size()), &sd, out);
                if (eat(";")) return;
                expect(",");
            }
        }
        CType type = intType();
        for (;;) {
            int line = peek().line;
            if (eat("*")) {
                if (type.bits != elemType.bits || type.isUnsigned != elemType.isUnsigned)
                    failAt(line, "local pointers must have the array parameter's element type");
                pointerDeclarator(1, nullptr, out);
                if (eat(";")) return;
                expect(",");
                continue;
            }
            std::string name = ident();
            if (isPunct("[")) failAt(line, "local arrays not supported");
            int v = nextVar++;
            if (type.narrow() || type.isUnsigned || type.wide) varTypes[v] = type;
            if (eat("=")) {
                std::vector<StmtPtr> pre;
                VT ti;
                ExprPtr init = lower(*parseExpr(), pre, ti);
                init = convert(std::move(init), ti, type);
                appendAll(out, pre);
                out.push_back(makeAssign(v, std::move(init)));
            }
            // Declared after the initializer, as in C: `int x = x;` reads an outer x.
            scopes.back()[name] = v;
            if (eat(";")) return;
            expect(",");
        }
    }

    // A loop condition: `pre` (if any) is re-run before each test.
    void loopCondition(const CExpr* cond, std::vector<StmtPtr>& pre, ExprPtr& test) {
        if (cond == nullptr) {
            test = makeIntConst(1);
            return;
        }
        test = lower(*cond, pre);
    }

    StmtPtr breakUnless(ExprPtr test) {
        std::vector<StmtPtr> b;
        b.push_back(makeBreak());
        return makeIf(makeBinOp(ExprKind::Eq, std::move(test), makeIntConst(0)), std::move(b));
    }

    void statement(std::vector<StmtPtr>& out) {
        rejectOtherTypes();
        int line = peek().line;
        if (isPunct("{")) {
            auto b = body();
            appendAll(out, b);
            return;
        }
        if (eat(";")) return;
        if (atIntType() || atStructTypeAt(0)) {
            declaration(out);
            return;
        }
        if (isWord("if")) {
            ++pos;
            expect("(");
            CExprPtr c = parseExpr();
            expect(")");
            std::vector<StmtPtr> pre;
            ExprPtr test = lower(*c, pre);
            auto thenBody = body();
            std::vector<StmtPtr> elseBody;
            if (isWord("else")) {
                ++pos;
                elseBody = body();
            }
            appendAll(out, pre);
            out.push_back(makeIf(std::move(test), std::move(thenBody), std::move(elseBody)));
            return;
        }
        if (isWord("while")) {
            ++pos;
            expect("(");
            CExprPtr c = parseExpr();
            expect(")");
            std::vector<StmtPtr> pre;
            ExprPtr test;
            loopCondition(c.get(), pre, test);
            auto loopBody = this->loopBody(true);
            if (pre.empty()) {
                out.push_back(makeWhile(std::move(test), std::move(loopBody)));
            } else {
                // `continue` lands on while(1)'s check, which re-runs `pre`.
                pre.push_back(breakUnless(std::move(test)));
                appendAll(pre, loopBody);
                out.push_back(makeWhile(makeIntConst(1), std::move(pre)));
            }
            return;
        }
        if (isWord("do")) {
            ++pos;
            auto loopBody = this->loopBody(false);
            if (!isWord("while")) failAt(peek().line, "expected 'while' after do body");
            ++pos;
            expect("(");
            CExprPtr c = parseExpr();
            expect(")");
            expect(";");
            std::vector<StmtPtr> pre;
            ExprPtr test = lower(*c, pre);
            appendAll(loopBody, pre);
            loopBody.push_back(breakUnless(std::move(test)));
            out.push_back(makeWhile(makeIntConst(1), std::move(loopBody)));
            return;
        }
        if (isWord("for")) {
            ++pos;
            expect("(");
            scopes.emplace_back();
            std::vector<StmtPtr> init;
            if (atIntType() || atStructTypeAt(0)) {
                declaration(init);  // consumes the ';'
            } else {
                if (!isPunct(";")) {
                    simpleStatement(init);
                    while (eat(",")) simpleStatement(init);
                }
                expect(";");
            }
            CExprPtr c;
            if (!isPunct(";")) c = parseExpr();
            expect(";");
            std::vector<StmtPtr> step;
            if (!isPunct(")")) {
                simpleStatement(step);
                while (eat(",")) simpleStatement(step);
            }
            expect(")");
            std::vector<StmtPtr> pre;
            ExprPtr test;
            loopCondition(c.get(), pre, test);
            auto loopBody = this->loopBody(step.empty());
            scopes.pop_back();
            appendAll(loopBody, step);
            appendAll(out, init);
            if (pre.empty()) {
                out.push_back(makeWhile(std::move(test), std::move(loopBody)));
            } else {
                pre.push_back(breakUnless(std::move(test)));
                appendAll(pre, loopBody);
                out.push_back(makeWhile(makeIntConst(1), std::move(pre)));
            }
            return;
        }
        if (isWord("break")) {
            ++pos;
            expect(";");
            if (loops.empty()) failAt(line, "break outside a loop");
            if (loops.back().wrapped) {
                loops.back().usedBreak = true;
                out.push_back(makeAssign(loops.back().flag, makeIntConst(1)));
            }
            out.push_back(makeBreak());
            return;
        }
        if (isWord("continue")) {
            ++pos;
            expect(";");
            if (loops.empty()) failAt(line, "continue outside a loop");
            LoopCtx& c = loops.back();
            if (c.wrapped) {
                out.push_back(makeBreak());  // leaves the inner while(1): the step runs next
            } else {
                c.needsWrap = c.needsWrap || !c.direct;
                out.push_back(makeContinue());
            }
            return;
        }
        if (isWord("return")) {
            ++pos;
            if (abi.returnsValue) {
                if (isPunct(";")) failAt(line, "return without a value in an int function");
                std::vector<StmtPtr> pre;
                VT tr;
                ExprPtr v = lower(*parseExpr(), pre, tr);
                v = convert(std::move(v), tr, returnType);
                if (word64 && returnType.wide) {
                    // log 221: a 64-bit result as two ints, low then high
                    v = reusable(std::move(v), pre);
                    appendAll(out, pre);
                    out.push_back(makeAssignArray(makeIntConst(1), makeBinOp(ExprKind::Shr, v->clone(), makeIntConst(32))));
                    out.push_back(makeAssignArray(makeIntConst(0), std::move(v)));
                } else {
                    appendAll(out, pre);
                    out.push_back(makeAssignArray(makeIntConst(0), std::move(v)));
                }
            } else if (!isPunct(";")) {
                failAt(line, "return with a value in a void function");
            }
            expect(";");
            out.push_back(makeReturn());
            return;
        }
        simpleStatement(out);
        expect(";");
    }

    // ------------------------------------------------- top level / ABI

    struct Definition {
        std::string name;
        size_t start;  // token index of the return type
        size_t end;    // one past the closing brace
    };

    // A helper `int name(int x, ...) { return expr; }`: its expression, or
    // why it cannot be inlined (recorded, reported only if it is called).
    void parseHelper(const Definition& d) {
        Helper h;
        try {
            pos = d.start;
            while (isWord("static") || isWord("inline")) ++pos;
            if (isWord("void")) failAt(peek().line, "a void helper has no value to inline");
            h.returnType = intType();
            ident();
            expect("(");
            if (isWord("void") && isPunct(")", 1)) ++pos;
            while (!eat(")")) {
                if (!h.params.empty()) expect(",");
                rejectOtherTypes();
                h.paramTypes.push_back(intType());
                if (isPunct("*") || isPunct("[", 1)) failAt(peek().line, "helpers take int scalars only");
                h.params.push_back(ident());
            }
            expect("{");
            if (!isWord("return")) failAt(peek().line, "only helpers whose body is `return expr;` are inlined");
            ++pos;
            h.expr = parseExpr();
            expect(";");
            if (!isPunct("}")) failAt(peek().line, "only helpers whose body is `return expr;` are inlined");
        } catch (const CImportError& err) {
            h.error = err.what();
            h.expr = nullptr;
        }
        helpers[d.name] = std::move(h);
    }

    std::vector<Definition> findDefinitions() {
        std::vector<Definition> defs;
        while (peek().kind != Tok::End) {
            size_t start = pos;
            // Log 209: a typedef of anything but a struct (an array, a pointer,
            // a function type, a `long`) is skipped; a function that uses its
            // name is rejected where the type is parsed. Integer typedefs were
            // already expanded by the lexer.
            if (isWord("typedef") && !isWord("struct", 1) && !(isWord("const", 1) && isWord("struct", 2))) {
                int depth = 0;
                std::string last;
                while (peek().kind != Tok::End && !(depth == 0 && isPunct(";"))) {
                    if (isPunct("(") || isPunct("{") || isPunct("[")) ++depth;
                    if (isPunct(")") || isPunct("}") || isPunct("]")) --depth;
                    // The declared name: the last identifier outside a parameter
                    // list, or the one right after `(*` in a function pointer.
                    if (peek().kind == Tok::Ident && (depth == 0 || (depth == 1 && pos > 0 && toks[pos - 1].kind == Tok::Punct && toks[pos - 1].text == "*")))
                        last = peek().text;
                    ++pos;
                }
                expect(";");
                if (!last.empty()) otherTypedefs.insert(last);
                continue;
            }
            if (isWord("typedef") || (isWord("struct") && (isPunct("{", 2) || isPunct(";", 2)))) {
                try {
                    structDefinition();
                } catch (const CImportError& e) {
                    // Remember the names it declares, with the reason, and go on.
                    std::string why = std::regex_replace(e.what(), std::regex("^line [0-9]+: "), "");
                    pos = start;
                    std::vector<std::string> declared;
                    int depth = 0;
                    while (peek().kind != Tok::End && !(depth == 0 && isPunct(";"))) {
                        if (isPunct("{") || isPunct("(") || isPunct("[")) ++depth;
                        if (isPunct("}") || isPunct(")") || isPunct("]")) --depth;
                        if (isWord("struct") && peek(1).kind == Tok::Ident) declared.push_back("struct " + peek(1).text);
                        else if (depth == 0 && peek().kind == Tok::Ident && (isPunct(";", 1) || isPunct(",", 1)))
                            declared.push_back(peek().text);
                        ++pos;
                    }
                    expect(";");
                    for (const auto& n : declared)
                        if (!structs.count(n)) badStructs[n] = why;
                }
                continue;
            }
            while (isWord("static") || isWord("inline")) ++pos;
            rejectOtherTypes();
            if (isWord("void"))
                ++pos;
            else if (atIntType())
                intType();
            else
                failAt(peek().line, "expected a function definition, found '" + peek().text + "'");
            std::string name = ident();
            if (!isPunct("(")) failAt(peek().line, "only function definitions are supported at top level");
            int depth = 0;
            do {
                if (peek().kind == Tok::End) failAt(peek().line, "unexpected end of file");
                if (isPunct("(")) ++depth;
                if (isPunct(")")) --depth;
                ++pos;
            } while (depth > 0);
            if (eat(";")) continue;  // prototype
            if (!isPunct("{")) failAt(peek().line, "expected a function body");
            depth = 0;
            do {
                if (peek().kind == Tok::End) failAt(peek().line, "unexpected end of file");
                if (isPunct("{")) ++depth;
                if (isPunct("}")) --depth;
                ++pos;
            } while (depth > 0);
            defs.push_back({name, start, pos});
        }
        return defs;
    }

    // Whether `name` is assigned in the function body that starts at pos.
    bool movesInBody(const std::string& name) const {
        size_t k = pos;
        while (k < toks.size() && !(toks[k].kind == Tok::Punct && toks[k].text == "{")) ++k;
        int depth = 0;
        for (; k < toks.size(); ++k) {
            const Token& t = toks[k];
            if (t.kind == Tok::Punct && t.text == "{") ++depth;
            if (t.kind == Tok::Punct && t.text == "}" && --depth == 0) break;
            if (t.kind != Tok::Ident || t.text != name) continue;
            static const char* writes[] = {"++", "--", "+=", "-=", "="};
            for (const char* w : writes) {
                if (k + 1 < toks.size() && toks[k + 1].kind == Tok::Punct && toks[k + 1].text == w) return true;
                if (k > 0 && toks[k - 1].kind == Tok::Punct && toks[k - 1].text == w && w[0] != '=' && w[1] == w[0])
                    return true;  // ++a / --a
            }
        }
        return false;
    }

    std::vector<StmtPtr> signature() {
        while (isWord("static") || isWord("inline")) ++pos;
        abi.returnsValue = !isWord("void");
        if (abi.returnsValue) {
            returnType = intType();
            abi.returnType = returnType.spelling;
            abi.returnWide = returnType.wide;
        } else {
            ++pos;
        }
        abi.name = ident();
        expect("(");
        struct Param {
            std::string name;
            bool pointer;
            int line;
            CType type;
            const StructDef* sd = nullptr;
        };
        std::vector<Param> params;
        if (isWord("void") && isPunct(")", 1)) ++pos;
        while (!eat(")")) {
            if (!params.empty()) expect(",");
            int line = peek().line;
            if (atStructTypeAt(0)) {
                bool isConst = isWord("const");
                const StructDef& sd = structType();
                if (params.empty()) pointeeConst = isConst;
                if (!eat("*")) failAt(line, "structs by value not supported (pass a pointer)");
                if (isWord("const")) ++pos;
                Param p{ident(), true, line, CType(), &sd};
                if (eat("[")) failAt(line, "write the struct array parameter as a pointer");
                params.push_back(p);
                continue;
            }
            rejectOtherTypes();
            bool constBefore = isWord("const");
            CType type = intType();
            bool pointer = eat("*");
            if (pointer && isWord("const")) ++pos;
            if (pointer && type.isUnsigned && !type.narrow()) failAt(line, "the array parameter must be int * (or a byte/short pointer)");
            if (pointer && type.bits == 1) failAt(line, "arrays of _Bool not supported");
            if (pointer && type.wide) failAt(line, "arrays of 64-bit elements not supported");
            if (pointer && params.empty()) {
                elemType = type;
                pointeeConst = constBefore;
            }
            Param p{ident(), pointer, line, type};
            if (eat("[")) {
                expect("]");
                p.pointer = true;
            }
            params.push_back(p);
        }
        std::vector<StmtPtr> prologue;
        scopes.emplace_back();
        bool anyPointer = false;
        for (const auto& p : params) anyPointer = anyPointer || p.pointer;
        if (anyPointer && abi.returnWide) failAt(params[0].line, "array functions with a 64-bit result not supported");
        if (anyPointer && params.size() == 1 && params[0].sd) {
            // log 208d: f(struct S *s): arr holds the one struct's fields
            const StructDef& sd = *params[0].sd;
            abi.kind = CFunctionAbi::Kind::Array;
            abi.hasLength = false;
            abi.structFields = static_cast<int>(sd.fields.size());
            abi.pointee = (pointeeConst ? "const " : "") + sd.spelling;
            abi.preamble = sd.definition;
            abi.structNames = sd.names;
            arrayName = params[0].name;
            ptrs[arrayName] = PtrVar{-1, abi.structFields, &sd};
        } else if (anyPointer) {
            if (params.size() != 2 || !params[0].pointer || params[1].pointer)
                failAt(params[0].line, "array functions must have the form f(int *a, int n) or f(struct S *p, int n)");
            abi.kind = CFunctionAbi::Kind::Array;
            arrayName = params[0].name;
            if (params[1].type.narrow()) failAt(params[1].line, "the length parameter must be int or unsigned");
            if (params[0].sd) {
                // log 208d: v0 counts ints; the element count is v0 / K
                const StructDef& sd = *params[0].sd;
                abi.structFields = static_cast<int>(sd.fields.size());
                abi.pointee = (pointeeConst ? "const " : "") + sd.spelling;
                abi.preamble = sd.definition;
                abi.structNames = sd.names;
                if (params[1].type.isUnsigned) failAt(params[1].line, "the length of a struct array must be int");
                int len = nextVar++;
                prologue.push_back(makeAssign(len, makeBinOp(ExprKind::Div, makeVar(0), makeIntConst(abi.structFields))));
                scopes.back()[params[1].name] = len;
                ptrs[arrayName] = PtrVar{-1, abi.structFields, &sd};
            } else {
                scopes.back()[params[1].name] = 0;
                if (params[1].type.isUnsigned || params[1].type.wide) varTypes[0] = params[1].type;
                ptrs[arrayName] = PtrVar{-1, 1, nullptr};
                if (elemType.narrow()) {
                    // log 210: only the returned value is observed (no write-back)
                    if (!abi.returnsValue) failAt(params[0].line, "void functions over byte/short arrays not supported yet");
                    abi.pointee = (pointeeConst ? "const " : "") + elemType.spelling;
                }
            }
        } else {
            if (params.empty()) failAt(peek().line, "functions without parameters not supported");
            if (!abi.returnsValue) failAt(peek().line, "a void function of scalars has no observable result");
            abi.kind = CFunctionAbi::Kind::Scalars;
            // Log 221: a 64-bit parameter takes two ints of arr, low then high.
            int slot = 0;
            for (size_t i = 0; i < params.size(); ++i) {
                int v = nextVar++;
                const CType& pt = params[i].type;
                scopes.back()[params[i].name] = v;
                if (pt.narrow() || pt.isUnsigned || pt.wide) varTypes[v] = pt;
                if (pt.wide) {
                    ExprPtr hi = makeBinOp(ExprKind::Shl, makeArrayAccess(makeIntConst(slot + 1)), makeIntConst(32));
                    prologue.push_back(makeAssign(
                        v, makeBinOp(ExprKind::BitOr, std::move(hi), zext32(makeArrayAccess(makeIntConst(slot))))));
                    abi.paramSlots.push_back(2);
                    slot += 2;
                } else {
                    // The caller converts the argument to the parameter's type.
                    prologue.push_back(makeAssign(v, convert(makeArrayAccess(makeIntConst(slot)), pt)));
                    abi.paramSlots.push_back(1);
                    slot += 1;
                }
            }
            abi.inputSlots = std::max(slot, returnType.wide && abi.returnsValue ? 2 : 1);
        }
        for (const auto& p : params) {
            abi.params.push_back(p.name);
            abi.paramTypes.push_back(p.sd ? p.sd->spelling : p.type.spelling);
        }
        // log 208d: a parameter pointer the body moves (`a++`, `a += k`, `a = ...`)
        // gets a variable from the start, at index 0 (otherwise it is the constant 0).
        if (abi.kind == CFunctionAbi::Kind::Array && movesInBody(arrayName)) {
            PtrVar& pv = ptrs[arrayName];
            pv.var = nextVar++;
            prologue.push_back(makeAssign(pv.var, makeIntConst(0)));
        }
        return prologue;
    }
};

void renameVar(Expr& e, int from, int to) {
    if (e.kind == ExprKind::Var && e.varIndex == from) e.varIndex = to;
    if (e.lhs) renameVar(*e.lhs, from, to);
    if (e.rhs) renameVar(*e.rhs, from, to);
}

void renameVar(Stmt& s, int from, int to) {
    if (s.kind == StmtKind::Assign && s.varIndex == from) s.varIndex = to;
    for (Expr* e : {s.valueExpr.get(), s.indexExpr.get(), s.indexExpr2.get(), s.cond.get()})
        if (e) renameVar(*e, from, to);
    for (auto& b : s.body) renameVar(*b, from, to);
    for (auto& b : s.elseBody) renameVar(*b, from, to);
}

bool writesVar(const Stmt& s, int v) {
    if (s.kind == StmtKind::Assign && s.varIndex == v) return true;
    for (const auto& b : s.body)
        if (writesVar(*b, v)) return true;
    for (const auto& b : s.elseBody)
        if (writesVar(*b, v)) return true;
    return false;
}

bool usesStmt(const Stmt& s, StmtKind kind) {
    if (s.kind == kind) return true;
    for (const auto& b : s.body)
        if (usesStmt(*b, kind)) return true;
    for (const auto& b : s.elseBody)
        if (usesStmt(*b, kind)) return true;
    return false;
}

bool usesAuxExpr(const Expr* e) {
    if (!e) return false;
    return e->kind == ExprKind::AuxAccess || usesAuxExpr(e->lhs.get()) || usesAuxExpr(e->rhs.get());
}

bool usesAux(const Stmt& s) {
    if (s.kind == StmtKind::AssignAux) return true;
    for (const Expr* e : {s.valueExpr.get(), s.indexExpr.get(), s.indexExpr2.get(), s.cond.get()})
        if (usesAuxExpr(e)) return true;
    for (const auto& b : s.body)
        if (usesAux(*b)) return true;
    for (const auto& b : s.elseBody)
        if (usesAux(*b)) return true;
    return false;
}

int maxVar(const Expr* e) {
    if (!e) return -1;
    int m = e->kind == ExprKind::Var ? e->varIndex : -1;
    return std::max({m, maxVar(e->lhs.get()), maxVar(e->rhs.get())});
}

int maxVar(const Stmt& s) {
    int m = s.kind == StmtKind::Assign ? s.varIndex : -1;
    for (const Expr* e : {s.valueExpr.get(), s.indexExpr.get(), s.indexExpr2.get(), s.cond.get()})
        m = std::max(m, maxVar(e));
    for (const auto& b : s.body) m = std::max(m, maxVar(*b));
    for (const auto& b : s.elseBody) m = std::max(m, maxVar(*b));
    return m;
}

// ---------------------------------------------------------------- emitter

// Log 221: on the word64 machine the scalars are `long long` and + - * <<
// wrap through `unsigned long long`.
thread_local bool emitWord64 = false;

std::string cExpr(const Expr& e, const std::string& arrName) {
    const char* sT = emitWord64 ? "long long" : "int";
    const char* uT = emitWord64 ? "unsigned long long" : "unsigned";
    switch (e.kind) {
        case ExprKind::IntConst:
            if (e.intValue == INT_MIN) return "(-2147483647 - 1)";
            return e.intValue < 0 ? "(" + std::to_string(e.intValue) + ")" : std::to_string(e.intValue);
        case ExprKind::Var:
            return "v" + std::to_string(e.varIndex);
        case ExprKind::ArrayAccess:
            return arrName + "[" + cExpr(*e.lhs, arrName) + "]";
        case ExprKind::AuxAccess:
            return "aux[" + cExpr(*e.lhs, arrName) + "]";
        case ExprKind::Shl:
            return std::string("((") + sT + ")((" + uT + ")" + cExpr(*e.lhs, arrName) + " << " + cExpr(*e.rhs, arrName) + "))";
        case ExprKind::Add:
        case ExprKind::Sub:
        case ExprKind::Mul: {
            // Log 204b: Mini-C arithmetic wraps. In unsigned it wraps in C
            // too, without -fwrapv: a spliced winner relying on `x + INT_MAX`
            // wrapping was miscompiled inside SQLite (built without -fwrapv)
            // and corrupted its database.
            const char* op = e.kind == ExprKind::Add ? " + " : e.kind == ExprKind::Sub ? " - " : " * ";
            return std::string("((") + sT + ")((" + uT + ")" + cExpr(*e.lhs, arrName) + op + "(" + uT + ")" + cExpr(*e.rhs, arrName) + "))";
        }
        default:
            break;
    }
    static const std::map<ExprKind, const char*> sym = {
        {ExprKind::Add, "+"},  {ExprKind::Sub, "-"},     {ExprKind::Mul, "*"},    {ExprKind::Div, "/"},
        {ExprKind::Mod, "%"},  {ExprKind::BitAnd, "&"},  {ExprKind::BitOr, "|"},  {ExprKind::BitXor, "^"},
        {ExprKind::Shr, ">>"}, {ExprKind::Lt, "<"},      {ExprKind::Gt, ">"},     {ExprKind::Le, "<="},
        {ExprKind::Ge, ">="},  {ExprKind::Eq, "=="},     {ExprKind::Ne, "!="}};
    return "(" + cExpr(*e.lhs, arrName) + " " + sym.at(e.kind) + " " + cExpr(*e.rhs, arrName) + ")";
}

struct Emitter {
    std::ostringstream out;
    const CFunctionAbi& abi;
    std::string arrName;
    // Print `arr[0] = E; return;` as `return E;` (an int array function whose
    // only array write is its result, so the caller's array stays untouched).
    bool liftReturn = false;

    std::string retCast;  // unused since log 221 (was: wide32 unsigned results)

    explicit Emitter(const CFunctionAbi& a) : abi(a) {}

    // The function's result read back from the array: arr[0], or (log 221) a
    // 64-bit result rebuilt from arr[0] (low) and arr[1] (high).
    std::string resultExpr() const {
        if (!abi.returnWide) return arrName + "[0]";
        return "(" + abi.returnType + ")(((unsigned long long)(unsigned)" + arrName + "[1] << 32) | (unsigned)" +
               arrName + "[0])";
    }

    static bool isResultWrite(const Stmt& s) {
        return s.kind == StmtKind::AssignArray && s.indexExpr->kind == ExprKind::IntConst &&
               s.indexExpr->intValue == 0;
    }

    // Returns whether the list ends in a return (so nothing after it runs).
    // `topLevel`: the function body, whose last statement falls through to
    // the implicit `return arr[0]`, so a result write there is a return too.
    bool list(const std::vector<StmtPtr>& b, int indent, bool topLevel = false) {
        bool returned = false;
        for (size_t i = 0; i < b.size(); ++i) {
            if (liftReturn && topLevel && i + 1 == b.size() && isResultWrite(*b[i])) {
                out << std::string(static_cast<size_t>(indent) * 4, ' ') << "return " << (retCast.empty() ? cExpr(*b[i]->valueExpr, arrName) : retCast + "(" + cExpr(*b[i]->valueExpr, arrName) + ")")
                    << ";\n";
                return true;
            }
            if (liftReturn && i + 1 < b.size() && isResultWrite(*b[i]) && b[i + 1]->kind == StmtKind::Return) {
                out << std::string(static_cast<size_t>(indent) * 4, ' ') << "return " << (retCast.empty() ? cExpr(*b[i]->valueExpr, arrName) : retCast + "(" + cExpr(*b[i]->valueExpr, arrName) + ")")
                    << ";\n";
                ++i;
                returned = true;
                continue;
            }
            returned = stmt(*b[i], indent);
        }
        return returned;
    }

    bool stmt(const Stmt& s, int indent) {
        std::string pad(static_cast<size_t>(indent) * 4, ' ');
        switch (s.kind) {
            case StmtKind::Block:
                return list(s.body, indent);
            case StmtKind::Assign:
                out << pad << "v" << s.varIndex << " = " << cExpr(*s.valueExpr, arrName) << ";\n";
                return false;
            case StmtKind::AssignArray:
                out << pad << arrName << "[" << cExpr(*s.indexExpr, arrName) << "] = " << cExpr(*s.valueExpr, arrName)
                    << ";\n";
                return false;
            case StmtKind::AssignAux:
                out << pad << "aux[" << cExpr(*s.indexExpr, arrName) << "] = " << cExpr(*s.valueExpr, arrName)
                    << ";\n";
                return false;
            case StmtKind::If:
                out << pad << "if (" << cExpr(*s.cond, arrName) << ") {\n";
                list(s.body, indent + 1);
                if (!s.elseBody.empty()) {
                    out << pad << "} else {\n";
                    list(s.elseBody, indent + 1);
                }
                out << pad << "}\n";
                return false;
            case StmtKind::While:
                out << pad << "while (" << cExpr(*s.cond, arrName) << ") {\n";
                list(s.body, indent + 1);
                out << pad << "}\n";
                return false;
            case StmtKind::Swap:
                out << pad << "{ int i_ = " << cExpr(*s.indexExpr, arrName) << ", j_ = "
                    << cExpr(*s.indexExpr2, arrName) << "; int t_ = " << arrName << "[i_]; " << arrName
                    << "[i_] = " << arrName << "[j_]; " << arrName << "[j_] = t_; }\n";
                return false;
            case StmtKind::Return:
                out << pad << (abi.returnsValue ? "return " + resultExpr() + ";\n" : std::string("return;\n"));
                return true;
            case StmtKind::Continue:
                out << pad << "continue;\n";
                return false;
            case StmtKind::Break:
                out << pad << "break;\n";
                return false;
            case StmtKind::Call:
                break;
        }
        throw CImportError("emitting call() (recursion) as C is not supported yet");
    }
};

// Whether the program writes the array anywhere other than a result write
// immediately followed by return (or, at top level, ending the function).
bool writesArrayBeyondResult(const std::vector<StmtPtr>& b, bool topLevel = false) {
    for (size_t i = 0; i < b.size(); ++i) {
        const Stmt& s = *b[i];
        if (Emitter::isResultWrite(s) && i + 1 < b.size() && b[i + 1]->kind == StmtKind::Return) {
            ++i;
            continue;
        }
        if (topLevel && i + 1 == b.size() && Emitter::isResultWrite(s)) continue;
        if (s.kind == StmtKind::AssignArray || s.kind == StmtKind::Swap) return true;
        if (writesArrayBeyondResult(s.body) || writesArrayBeyondResult(s.elseBody)) return true;
    }
    return false;
}

bool reservedName(const std::string& n) {
    static const std::regex r("^(v[0-9]+|arr|aux|i_|j_|t_|k_)$");
    return std::regex_match(n, r);
}

}  // namespace

CImport importCFunction(const std::string& source, const std::string& funcName) {
    Translator t;
    t.toks = lex(source);
    auto defs = t.findDefinitions();
    const Translator::Definition* chosen = nullptr;
    std::string names;
    // Without --func: the only function, or else the only one no other
    // function of the file calls (the helpers are the called ones).
    std::vector<const Translator::Definition*> uncalled;
    for (const auto& d : defs) {
        bool called = false;
        for (const auto& o : defs)
            for (size_t k = o.start; &o != &d && k + 1 < o.end && !called; ++k)
                called = t.toks[k].kind == Tok::Ident && t.toks[k].text == d.name && t.toks[k + 1].text == "(";
        if (!called) uncalled.push_back(&d);
    }
    for (const auto& d : defs) {
        names += (names.empty() ? "" : ", ") + d.name;
        if (funcName.empty() ? defs.size() == 1 : d.name == funcName) chosen = &d;
    }
    if (chosen == nullptr && funcName.empty() && uncalled.size() == 1) chosen = uncalled[0];
    if (chosen == nullptr) {
        if (defs.empty()) throw CImportError("no function definition found");
        throw CImportError(funcName.empty() ? "several functions (" + names + "): choose one with --func"
                                            : "function '" + funcName + "' not found (have: " + names + ")");
    }
    // Log 221: a 64-bit type or literal anywhere in the functions puts the
    // program on the word64 machine (decided before any lowering).
    {
        static const std::set<std::string> wideWords = {"long",    "size_t",    "ssize_t",  "uint64_t",
                                                        "int64_t", "ptrdiff_t", "intptr_t", "uintptr_t"};
        for (const auto& d : defs)
            for (size_t k = d.start; k < d.end; ++k)
                if ((t.toks[k].kind == Tok::Ident && wideWords.count(t.toks[k].text)) ||
                    (t.toks[k].kind == Tok::Number && t.toks[k].isLong))
                    t.word64 = true;
    }
    for (const auto& d : defs)
        if (&d != chosen) t.parseHelper(d);
    t.pos = chosen->start;
    std::vector<StmtPtr> prologue = t.signature();
    std::vector<StmtPtr> body = t.body();

    Program program = makeBlock();
    for (auto& s : prologue) program->body.push_back(std::move(s));
    for (auto& s : body) program->body.push_back(std::move(s));

    // v0 is the array length register; a function that writes its length
    // parameter gets a private copy instead.
    if (t.abi.kind == CFunctionAbi::Kind::Array && writesVar(*program, 0)) {
        int copy = t.nextVar++;
        renameVar(*program, 0, copy);
        if (t.varTypes.count(0)) t.varTypes[copy] = t.varTypes[0];
        program->body.insert(program->body.begin(), makeAssign(copy, makeVar(0)));
    }
    t.abi.numVars = std::max(t.nextVar, maxVar(*program) + 1);
    t.abi.wide32 = false;
    t.abi.word64 = t.word64;
    if (t.abi.kind == CFunctionAbi::Kind::Scalars && t.abi.inputSlots == 0)
        t.abi.inputSlots = static_cast<int>(t.abi.params.size());
    return {std::move(program), t.abi};
}

std::string emitCFunction(const Stmt& program, const CFunctionAbi& abi) {
    if (usesStmt(program, StmtKind::Call)) throw CImportError("emitting call() (recursion) as C is not supported yet");
    std::vector<std::string> names = abi.params;
    for (size_t i = 0; i < names.size(); ++i)
        if (reservedName(names[i])) names[i] = "p" + std::to_string(i) + "_";
    int numVars = std::max(abi.numVars, maxVar(program) + 1);

    Emitter em(abi);
    emitWord64 = abi.word64;
    const char* word = abi.word64 ? "long long" : "int";
    std::ostringstream& out = em.out;
    out << "/* Generated by algosearch from Mini-C (+ - * wrap through unsigned; / % and shifts as in C). */\n";
    if (abi.word64) out << "/* 64-bit scalars (log 221): + - * << wrap through unsigned long long. */\n#include <stddef.h>\n#include <stdint.h>\n";
    // The original's signature; inside, every value is an int with the same
    // bits (gcc converts unsigned <-> int modulo 2^32).
    auto type = [&](size_t i) { return (i < abi.paramTypes.size() ? abi.paramTypes[i] : std::string("int")) + " "; };
    if (abi.structFields > 0) {
        // log 208d: the struct the signature needs (guarded: a harness that
        // already has the original's definitions defines the macro first).
        out << "#ifndef ALGOSEARCH_STRUCTS_DEFINED\n#define ALGOSEARCH_STRUCTS_DEFINED\n" << abi.preamble << "#endif\n";
    }
    out << (!abi.returnsValue ? std::string("void") : abi.returnType) << " " << abi.name << "(";
    if (abi.kind == CFunctionAbi::Kind::Array && abi.structFields > 0) {
        // log 208d: a struct pointer is the int array of its fields (int fields: no padding)
        int k = abi.structFields;
        out << abi.pointee << " *" << names[0];
        if (abi.hasLength) out << ", " << type(1) << names[1];
        out << ") {\n";
        std::string elem = abi.pointee.rfind("const ", 0) == 0 ? abi.pointee.substr(6) : abi.pointee;
        out << "    _Static_assert(sizeof(" << elem << ") == " << k << " * sizeof(int), \"int fields only\");\n";
        out << "    int *a_ = (int *)" << names[0] << ";\n";
        out << "    int v0 = " << (abi.hasLength ? names[1] + " * " + std::to_string(k) : std::to_string(k)) << ";\n";
        em.arrName = "a_";
        if (abi.returnsValue) {
            if (writesArrayBeyondResult(program.body, /*topLevel=*/true)) {
                out << "    int arr[v0 > 0 ? v0 : 1];\n";
                out << "    for (int k_ = 0; k_ < v0; k_++) arr[k_] = a_[k_];\n";
                em.arrName = "arr";
            } else {
                em.liftReturn = true;
            }
        }
    } else if (abi.kind == CFunctionAbi::Kind::Array) {
        out << abi.pointee << " *" << names[0] << ", " << type(1) << names[1] << ") {\n";
        out << "    " << word << " v0 = " << names[1] << ";\n";
        em.arrName = names[0];
        if (abi.returnsValue) {
            if (writesArrayBeyondResult(program.body, /*topLevel=*/true)) {
                // The Mini-C program uses the array as scratch space; the C
                // caller's array must stay as it was, so work on a copy.
                out << "    int arr[v0 > 0 ? v0 : 1];\n";
                out << "    for (int k_ = 0; k_ < v0; k_++) arr[k_] = " << names[0] << "[k_];\n";
                em.arrName = "arr";
            } else {
                em.liftReturn = true;
            }
        }
    } else {
        for (size_t i = 0; i < names.size(); ++i) out << (i ? ", " : "") << type(i) << names[i];
        out << ") {\n";
        // log 221: a 64-bit argument as two ints, low then high
        size_t slots = abi.word64 ? static_cast<size_t>(abi.inputSlots) : names.size();
        out << "    int arr[" << slots << "] = {";
        size_t written = 0;
        for (size_t i = 0; i < names.size(); ++i) {
            bool two = i < abi.paramSlots.size() && abi.paramSlots[i] == 2;
            if (two)
                out << (written ? ", " : "") << "(int)" << names[i] << ", (int)((unsigned long long)" << names[i] << " >> 32)";
            else
                out << (written ? ", " : "") << names[i];
            written += two ? 2 : 1;
        }
        for (; written < slots; ++written) out << ", 0";
        out << "};\n";
        out << "    " << word << " v0 = " << slots << ";\n";
        em.arrName = "arr";
        em.liftReturn = !abi.returnWide;
    }
    if (numVars > 1) {
        out << "    " << word;
        for (int v = 1; v < numVars; ++v) out << (v > 1 ? "," : "") << " v" << v << " = 0";
        out << ";\n";
    }
    out << "    (void)v0;\n";
    if (usesAux(program)) {
        out << "    int aux[v0 > 0 ? v0 : 1];\n";
        out << "    for (int k_ = 0; k_ < v0; k_++) aux[k_] = 0;\n";
    }
    bool returned = em.list(program.body, 1, /*topLevel=*/true);
    if (!returned && abi.returnsValue) out << "    return " << em.resultExpr() << ";\n";
    out << "}\n";
    return out.str();
}

bool emittedCopiesArray(const Stmt& program, const CFunctionAbi& abi) {
    return abi.kind == CFunctionAbi::Kind::Array && abi.returnsValue &&
           writesArrayBeyondResult(program.body, /*topLevel=*/true);
}

void rejectHiddenArrayWrites(const CImport& imp) {
    if (emittedCopiesArray(*imp.program, imp.abi))
        throw CImportError("a function that returns a value and also writes the array is not supported");
}

bool needsAdapter(const CFunctionAbi& abi) {
    return abi.kind == CFunctionAbi::Kind::Array && (abi.structFields > 0 || abi.pointee != "int");
}

std::string abiAdapter(const CFunctionAbi& abi, const std::string& name, const std::string& target) {
    if (!needsAdapter(abi)) return "";
    if (abi.structFields == 0) {
        // log 210: a byte/short buffer built from the int array (each value
        // converted as C converts it); only the returned value is observed.
        std::string elem = abi.pointee.rfind("const ", 0) == 0 ? abi.pointee.substr(6) : abi.pointee;
        return "int " + name + "(int *a, int n) { " + elem + " b_[n > 0 ? n : 1]; for (int k_ = 0; k_ < n; k_++) b_[k_] = (" +
               elem + ")a[k_]; return " + target + "(b_, n); }\n";
    }
    std::string call = target + "((" + abi.pointee + " *)a" +
                       (abi.hasLength ? ", n / " + std::to_string(abi.structFields) : std::string()) + ")";
    if (abi.returnsValue) return "int " + name + "(int *a, int n) { (void)n; return " + call + "; }\n";
    return "void " + name + "(int *a, int n) { (void)n; " + call + "; }\n";
}

std::vector<int> abiExpandArgs(const CFunctionAbi& abi, const std::vector<int>& args,
                               const std::function<bool(int&)>& randomHigh) {
    if (!abi.word64 || abi.kind != CFunctionAbi::Kind::Scalars) return args;
    std::vector<int> out;
    for (size_t i = 0; i < args.size(); ++i) {
        out.push_back(args[i]);
        if (i < abi.paramSlots.size() && abi.paramSlots[i] == 2) {
            int hi = args[i] < 0 ? -1 : 0;
            if (randomHigh) randomHigh(hi);
            out.push_back(hi);
        }
    }
    while (out.size() < static_cast<size_t>(abi.inputSlots)) out.push_back(0);
    return out;
}

bool abiUnary32(const CFunctionAbi& abi) {
    if (abi.kind != CFunctionAbi::Kind::Scalars || abi.params.size() != 1 || abi.returnWide) return false;
    return abi.paramSlots.empty() || abi.paramSlots[0] == 1;
}

std::vector<int> abiResult(const CFunctionAbi& abi, const std::vector<int>& finalArray) {
    if (abi.returnsValue) {
        if (finalArray.empty()) return {};
        if (abi.returnWide) return finalArray.size() < 2 ? std::vector<int>{} : std::vector<int>{finalArray[0], finalArray[1]};
        return {finalArray[0]};
    }
    return finalArray;
}

}  // namespace algosearch
