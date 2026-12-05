#include "superopt/Recipes.hpp"

namespace algosearch {

namespace {

struct Text {
    const char* name;
    int arity;
    std::string body;  // of `R f(A x)` or `R f(A x, B y)`
};

const std::string popcountOfU =
    "u = u - ((u >> 1) & 0x55555555); u = (u & 0x33333333) + ((u >> 2) & 0x33333333);"
    "u = (u + (u >> 4)) & 0x0f0f0f0f; u = (u * 0x01010101) >> 24;";
const std::string smearU = "u = u | (u >> 1); u = u | (u >> 2); u = u | (u >> 4); u = u | (u >> 8); u = u | (u >> 16);";
const std::string foldU = "u = u ^ (u >> 16); u = u ^ (u >> 8); u = u ^ (u >> 4); u = u ^ (u >> 2); u = u ^ (u >> 1);";
const std::string swapBitsU =
    "u = ((u >> 1) & 0x55555555) | ((u & 0x55555555) << 1); u = ((u >> 2) & 0x33333333) | ((u & 0x33333333) << 2);"
    "u = ((u >> 4) & 0x0f0f0f0f) | ((u & 0x0f0f0f0f) << 4);";
const std::string swapBytesU = "u = ((u >> 8) & 0x00ff00ff) | ((u & 0x00ff00ff) << 8); u = (u >> 16) | (u << 16);";
const std::string ilog2OfU =  // of u > 0
    "int r = 0; if (u >= 65536) { u = u >> 16; r = 16; } if (u >= 256) { u = u >> 8; r = r + 8; }"
    "if (u >= 16) { u = u >> 4; r = r + 4; } if (u >= 4) { u = u >> 2; r = r + 2; } if (u >= 2) r = r + 1;";
const std::string ctzOfU = "u = (u & (0 - u)) - 1;" + popcountOfU;  // 32 for u = 0
const std::string digitsOfU =
    "int r = 1; if (u >= 100000000) { r = 9; u = u / 100000000; } if (u >= 10000) { r = r + 4; u = u / 10000; }"
    "if (u >= 100) { r = r + 2; u = u / 100; } if (u >= 10) r = r + 1;";
// Two digits at a time.
const std::string digitSumOfU =
    "int s = 0; while (u >= 100) { unsigned q = u / 100; unsigned d = u - q * 100; u = q; unsigned t = d / 10;"
    "s = s + (int)(d - t * 9); } unsigned w = u / 10; s = s + (int)(u - w * 9);";
// Trial division by 6k +- 1 up to the square root (d <= n / d cannot overflow).
const std::string primeTail =
    "if (u < 4) return 1; if (u % 2 == 0) return 0; if (u % 3 == 0) return 0;"
    "for (int d = 5; d <= u / d; d += 6) { if (u % d == 0) return 0; if (u % (d + 2) == 0) return 0; } return 1;";

std::vector<Text> catalog() {
    std::vector<Text> c;
    auto add = [&](const char* name, int arity, const std::string& body) { c.push_back({name, arity, body}); };
    const std::string U = "unsigned u = x;", U8 = "unsigned u = x & 255;", U16 = "unsigned u = x & 65535;";
    // Bit counting.
    for (const auto& [n, init] : {std::pair<const char*, std::string>{"popcount", U}, {"popcount16", U16}, {"popcount8", U8}})
        add(n, 1, init + popcountOfU + "return u;");
    add("zero_bits", 1, U + popcountOfU + "return 32 - u;");
    for (const auto& [n, init] : {std::pair<const char*, std::string>{"parity", U}, {"parity16", U16}, {"parity8", U8}}) {
        add(n, 1, init + foldU + "return u & 1;");
        add(n, 1, init + foldU + "return (u & 1) ^ 1;");
    }
    // Reversal.
    add("reverse32", 1, U + swapBitsU + swapBytesU + "return u;");
    add("reverse16", 1, U16 + swapBitsU + swapBytesU + "return u >> 16;");
    add("reverse8", 1, U8 + swapBitsU + "return u;");
    add("bswap32", 1, U + swapBytesU + "return u;");
    add("bswap16", 1, "unsigned u = x; return ((u >> 8) & 255) | ((u & 255) << 8);");
    // Leading and trailing positions, with the usual values at 0 (and at negatives for signed arguments).
    for (const char* zero : {"0", "-1", "32", "1"}) {
        std::string z = std::string("return ") + zero + ";";
        add("ilog2", 1, U + "if (u == 0) " + z + ilog2OfU + "return r;");
        add("ilog2_signed", 1, "if (x <= 0) " + z + U + ilog2OfU + "return r;");
        add("bit_length", 1, U + "if (u == 0) " + z + ilog2OfU + "return r + 1;");
        add("bit_length_signed", 1, "if (x <= 0) " + z + U + ilog2OfU + "return r + 1;");
        add("clz", 1, U + "if (u == 0) " + z + ilog2OfU + "return 31 - r;");
        add("ctz", 1, U + "if (u == 0) " + z + ctzOfU + "return u;");
        add("ffs", 1, U + "if (u == 0) " + z + ctzOfU + "return u + 1;");
    }
    add("ctz_even", 1, U + ctzOfU + "return (u & 1) ^ 1;");
    add("ctz_odd", 1, U + ctzOfU + "return u & 1;");
    // Powers of two.
    add("prev_pow2", 1, U + smearU + "return u - (u >> 1);");
    for (const char* low : {"0", "1"}) {
        add("prev_pow2_signed", 1, std::string("if (x <= 0) return ") + low + ";" + U + smearU + "return u - (u >> 1);");
        add("next_pow2", 1, std::string("if (x <= ") + low + ") return 1;" + "unsigned u = x - 1;" + smearU + "return u + 1;");
        add("is_pow2", 1, std::string("return ((x & (x - 1)) == 0) & (x ") + (*low == '0' ? "> 0" : "!= 0") + ");");
    }
    add("lowest_bit", 1, "return x & (0 - x);");
    add("clear_lowest_bit", 1, "return x & (x - 1);");
    // Gray code.
    add("gray_decode", 1, U + foldU + "return u;");
    // Decimal digits: of |x|, of x >= 0 only, unsigned.
    const std::string absU = "unsigned u = x; if (x < 0) u = 0 - u;";
    for (const auto& init : {U, absU}) {
        add("digit_count", 1, init + digitsOfU + "return r;");
        add("digit_count_zero0", 1, "if (x == 0) return 0;" + init + digitsOfU + "return r;");
        add("digit_sum", 1, init + digitSumOfU + "return s;");
    }
    add("digit_count_positive", 1, "if (x <= 0) return 0;" + U + digitsOfU + "return r;");
    add("digit_count_positive1", 1, "if (x <= 0) return 1;" + U + digitsOfU + "return r;");
    add("digit_sum_positive", 1, "if (x <= 0) return 0;" + U + digitSumOfU + "return s;");
    add("digit_sum_signed", 1, absU + digitSumOfU + "if (x < 0) return 0 - s; return s;");
    add("digital_root", 1, "if (x == 0) return 0; return 1 + (x - 1) % 9;");
    // Closed forms: halve the even factor first, so the product only wraps modulo 2^32.
    auto closed = [&](const char* name, const std::string& guard, const std::string& expr) {
        add(name, 1, "if (x <= 0) return 0; int n = x;" + guard + expr);
    };
    closed("sum_below", "", "if (n & 1) return n * ((n - 1) / 2); return (n / 2) * (n - 1);");
    closed("sum_to", "", "if (n & 1) return n * (n / 2 + 1); return (n / 2) * (n + 1);");
    const std::string pyramid =  // a (a+1) (2a+1) / 6 modulo 2^32, a >= 0
        "unsigned p = a; unsigned q = a + 1; unsigned r = 2 * a + 1;"
        "if (p & 1) q = q / 2; else p = p / 2;"
        "if (p % 3 == 0) p = p / 3; else { if (q % 3 == 0) q = q / 3; else r = r / 3; } return p * q * r;";
    closed("sum_squares_to", "", "unsigned a = n;" + pyramid);
    closed("sum_squares_below", "", "unsigned a = n - 1;" + pyramid);
    closed("sum_cubes_to", "", "unsigned t; if (n & 1) t = n * (n / 2 + 1); else t = (n / 2) * (n + 1); return t * t;");
    closed("sum_odds", "", "return n * n;");
    // Number theory.
    add("is_prime", 1, "if (x < 2) return 0; unsigned u = x;" + primeTail);
    add("is_prime_positive", 1, "if (x <= 0) return 0; if (x < 2) return 0; int u = x;" + primeTail);
    add("isqrt", 1,
        "if (x <= 0) return 0; unsigned u = x; unsigned r = 0; unsigned b = 1073741824;"
        "while (b > u) b = b >> 2; while (b != 0) { unsigned t = r + b; r = r >> 1;"
        "if (u >= t) { u = u - t; r = r + b; } b = b >> 2; } return r;");
    add("divisor_count", 1,
        "if (x <= 0) return 0; int n = x; int c = 1; int k = 0; while ((n & 1) == 0) { n = n >> 1; k++; } c = k + 1;"
        "for (int d = 3; d <= n / d; d += 2) { k = 1; while (n % d == 0) { n = n / d; k++; } c = c * k; }"
        "if (n > 1) c = c * 2; return c;");
    for (const char* tail : {"return s;", "return s - x;"})
        add("divisor_sum", 1,
            "if (x <= 0) return 0; int n = x; int s = 1; int t = 1; while ((n & 1) == 0) { n = n >> 1; t = t * 2 + 1; } s = t;"
            "for (int d = 3; d <= n / d; d += 2) { t = 1; while (n % d == 0) { n = n / d; t = t * d + 1; } s = s * t; }"
            "if (n > 1) s = s * (n + 1);" + std::string(tail));
    add("totient", 1,
        "if (x <= 0) return 0; int n = x; int r = x; if ((n & 1) == 0) { r = r - r / 2; while ((n & 1) == 0) n = n >> 1; }"
        "for (int d = 3; d <= n / d; d += 2) { if (n % d == 0) { r = r - r / d; while (n % d == 0) n = n / d; } }"
        "if (n > 1) r = r - r / n; return r;");
    add("is_leap", 1, "if (x % 100 == 0) return x % 400 == 0; return (x & 3) == 0;");
    // Two arguments.
    add("gcd", 2, "int a = x; int b = y; while (b != 0) { int t = a % b; a = b; b = t; } return a;");
    add("gcd_abs", 2, "int a = x; int b = y; while (b != 0) { int t = a % b; a = b; b = t; } if (a < 0) a = 0 - a; return a;");
    add("gcd_unsigned", 2, "unsigned a = x; unsigned b = y; while (b != 0) { unsigned t = a % b; a = b; b = t; } return a;");
    add("div", 2, "return x / y;");
    add("mod", 2, "return x % y;");
    add("div_nonneg", 2, "if (x < y) return 0; return x / y;");
    add("mod_nonneg", 2, "if (x < y) return x; return x % y;");
    add("power", 2, "int b = x; int e = y; int r = 1; while (e > 0) { if (e & 1) r = r * b; b = b * b; e = e >> 1; } return r;");
    const std::string range = "if (x > y) return 0; unsigned n = y - x + 1; unsigned s = x + y; if (n & 1) ";
    add("sum_range", 2, range + "{ int m = x + (int)((n - 1) / 2); return m * n; } return (n / 2) * s;");
    add("multiply", 2, "return x * y;");
    add("multiply_nonneg", 2, "if (y <= 0) return 0; return x * y;");
    // Added in log 216: everyday arithmetic, more digit and bit idioms.
    add("abs", 1, "if (x < 0) return 0 - x; return x;");
    add("sign", 1, "return (x > 0) - (x < 0);");
    add("is_even", 1, "return (x & 1) == 0;");
    add("is_odd", 1, "return (x & 1) != 0;");
    add("twice", 1, "return x + x;");
    add("square", 1, "return x * x;");
    add("cube", 1, "return x * x * x;");
    add("identity", 1, "return x;");
    add("gray_encode", 1, U + "return u ^ (u >> 1);");
    add("gray_encode_signed", 1, "return x ^ (x >> 1);");
    add("is_square", 1,
        "if (x < 0) return 0; unsigned u = x; unsigned r = 0; unsigned b = 1073741824; unsigned v = u;"
        "while (b > v) b = b >> 2; while (b != 0) { unsigned t = r + b; r = r >> 1;"
        "if (v >= t) { v = v - t; r = r + b; } b = b >> 2; } return r * r == u;");
    // Decimal reversal and palindromes (of x >= 0; the product wraps like the loop's).
    const std::string revU = "unsigned r = 0; while (u >= 100) { unsigned q = u / 100; unsigned d = u - q * 100; u = q;"
                             "unsigned t = d / 10; r = r * 100 + (d - t * 10) * 10 + t; } if (u >= 10) { unsigned t = u / 10;"
                             "r = r * 100 + (u - t * 10) * 10 + t; } else r = r * 10 + u;";
    add("reverse_digits", 1, "if (x <= 0) return 0;" + U + revU + "return r;");
    add("is_palindrome_number", 1, "if (x < 0) return 0;" + U + "unsigned o = u;" + revU + "return r == o;");
    const std::string prodOfU = "unsigned p = 1; while (u >= 10) { unsigned q = u / 10; p = p * (u - q * 10); u = q; } p = p * u;";
    add("digit_product", 1, "if (x < 0) return 0;" + U + prodOfU + "return p;");
    add("digit_square_sum", 1,
        "if (x < 0) return 0;" + U + "int s = 0; while (u >= 10) { unsigned q = u / 10; unsigned d = u - q * 10; u = q; s = s + d * d; }"
        "return s + u * u;");
    // n! wraps to 0 from 34 on; a negative or zero n gives 1.
    add("factorial", 1, "if (x >= 34) return 0; int r = 1; for (int i = 2; i <= x; i++) r = r * i; return r;");
    add("lpd", 1,
        "if (x < 2) return 1; int n = x; if ((n & 1) == 0) return n / 2; for (int d = 3; d <= n / d; d += 2) if (n % d == 0) return n / d;"
        "return 1;");
    // Two arguments.
    add("min", 2, "if (x < y) return x; return y;");
    add("max", 2, "if (x > y) return x; return y;");
    add("add", 2, "return x + y;");
    add("sub", 2, "return x - y;");
    add("xor", 2, "return x ^ y;");
    add("lcm", 2, "if (x == 0) return 0; if (y == 0) return 0; int a = x; int b = y; while (b != 0) { int t = a % b; a = b; b = t; }"
                  "return (x / a) * y;");
    add("rotl", 2, "unsigned u = x; unsigned s = y & 31; return (u << s) | (u >> ((32 - s) & 31));");
    add("rotr", 2, "unsigned u = x; unsigned s = y & 31; return (u >> s) | (u << ((32 - s) & 31));");
    add("bit_test", 2, "unsigned u = x; return (u >> (y & 31)) & 1;");
    add("binomial", 2,
        "if (y < 0) return 0; if (y > x) return 0; int k = y; if (k > x - k) k = x - k; int r = 1;"
        "for (int i = 1; i <= k; i++) r = r * (x - k + i) / i; return r;");
    // Added in log 217: sparse predicates as tables, Fibonacci by doubling, more closed-form sums.
    const std::string perfect = "x == 6 || x == 28 || x == 496 || x == 8128 || x == 33550336";
    add("is_perfect", 1, "return " + perfect + ";");
    const std::string armstrong =
        "x == 153 || x == 370 || x == 371 || x == 407 || x == 1634 || x == 8208 || x == 9474 || x == 54748 || x == 92727 ||"
        "x == 93084 || x == 548834 || x == 1741725 || x == 4210818 || x == 9800817 || x == 9926315 || x == 24678050 ||"
        "x == 24678051 || x == 88593477 || x == 146511208 || x == 472335975 || x == 534494836 || x == 912985153";
    add("is_armstrong", 1, "if (x >= 0) if (x < 10) return 1; return " + armstrong + ";");
    add("is_armstrong_no0", 1, "if (x > 0) if (x < 10) return 1; return " + armstrong + ";");
    // F(n) modulo 2^32 by fast doubling from the top bit of n.
    const std::string fibOfU =
        "unsigned v = u; int i = 0; if (v >= 65536) { v = v >> 16; i = 16; } if (v >= 256) { v = v >> 8; i = i + 8; }"
        "if (v >= 16) { v = v >> 4; i = i + 4; } if (v >= 4) { v = v >> 2; i = i + 2; } if (v >= 2) i = i + 1;"
        "unsigned a = 0; unsigned b = 1; while (i >= 0) { unsigned c = a * (2 * b - a); unsigned d = a * a + b * b;"
        "if ((u >> i) & 1) { a = d; b = c + d; } else { a = c; b = d; } i--; }";
    add("fibonacci", 1, "if (x <= 0) return 0; unsigned u = x;" + fibOfU + "return a;");
    add("fibonacci_neg_id", 1, "if (x < 2) return x; unsigned u = x;" + fibOfU + "return a;");
    add("fibonacci_from1", 1, "if (x < 0) return 1; unsigned u = x + 1;" + fibOfU + "return a;");
    add("fibonacci_from1_0", 1, "if (x <= 0) return 1; unsigned u = x + 1;" + fibOfU + "return a;");
    // Triangular number of m modulo 2^32.
    auto tri = [](const std::string& m) {
        return "unsigned m = " + m + "; unsigned t; if (m & 1) t = m * ((m + 1) / 2); else t = (m / 2) * (m + 1);";
    };
    for (const auto& [name, top] : {std::pair<const char*, std::string>{"sum_mult35_below", "x - 1"}, {"sum_mult35_to", "x"}}) {
        std::string body = "if (x <= 0) return 0; unsigned n = " + top + "; unsigned s = 0;";
        for (const char* k : {"3", "5", "15"})
            body += "{" + tri(std::string("n / ") + k) + (std::string(k) == "15" ? "s = s - t * 15; }" : "s = s + t * " + std::string(k) + "; }");
        add(name, 1, body + "return s;");
    }
    add("sum_evens_to", 1, "if (x <= 0) return 0; unsigned m = x / 2; return m * (m + 1);");
    add("sum_evens_below", 1, "if (x <= 0) return 0; unsigned m = (x - 1) / 2; return m * (m + 1);");
    add("sum_odds_to", 1, "if (x <= 0) return 0; unsigned m = (x + 1) / 2; return m * m;");
    add("sum_odds_below", 1, "if (x <= 0) return 0; unsigned m = x / 2; return m * m;");
    add("sum_multiples_below", 2, "if (x <= 0) return 0; if (y <= 0) return 0; " + tri("(x - 1) / y") + "return t * y;");
    add("sum_multiples_to", 2, "if (x <= 0) return 0; if (y <= 0) return 0; " + tri("x / y") + "return t * y;");
    add("pow2", 1, "if (x < 0) return 0; if (x >= 32) return 0; return 1 << x;");
    add("pow2_minus1", 1, "if (x <= 0) return 0; if (x >= 32) return -1; unsigned u = 1; return (u << x) - 1;");
    return c;
}

}  // namespace

std::vector<Recipe> recipesFor(const CFunctionAbi& abi) {
    std::vector<Recipe> out;
    if (abi.kind != CFunctionAbi::Kind::Scalars) return out;
    for (const auto& t : catalog()) {
        if (t.arity != static_cast<int>(abi.params.size())) continue;
        std::string sig = abi.returnType + " f(";
        for (int i = 0; i < t.arity; ++i)
            sig += std::string(i ? ", " : "") + (i < static_cast<int>(abi.paramTypes.size()) ? abi.paramTypes[i] : "int") +
                   (i ? " y" : " x");
        try {
            CImport imp = importCFunction(sig + ") { " + t.body + " }");
            out.push_back({t.name, imp.abi.numVars, std::move(imp.program)});
        } catch (const CImportError&) {
        }
    }
    return out;
}

}  // namespace algosearch
