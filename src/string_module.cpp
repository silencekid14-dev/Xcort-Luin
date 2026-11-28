#include <cerrno>
#include <climits>
#include <cstdlib>
#include "string_module.h"
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace luin {

namespace {

Value makeNative(std::string name, std::function<Value(std::vector<Value>&)> fn) {
    auto nf = std::make_shared<NativeFunction>();
    nf->name = std::move(name);
    nf->fn = std::move(fn);
    return nf;
}

const std::string& strArg(const std::vector<Value>& args, size_t i, const std::string& fnName) {
    if (i >= args.size() || !std::holds_alternative<std::string>(args[i]))
        throw std::runtime_error("string." + fnName + "(): argument " + std::to_string(i + 1) +
                                 " must be a string");
    return std::get<std::string>(args[i]);
}

void requireArgCount(const std::vector<Value>& args, size_t n, const std::string& fnName) {
    if (args.size() != n)
        throw std::runtime_error("string." + fnName + "() expects " + std::to_string(n) +
                                 " argument(s), got " + std::to_string(args.size()));
}

} // namespace

std::shared_ptr<Module> createStringModule() {
    auto mod = std::make_shared<Module>();
    mod->name = "string";

    // ord("A") -> 65 (first character, UTF-8 aware); chr(65) -> "A"
    mod->members["ord"] = makeNative("ord", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 1, "ord");
        const std::string& s = strArg(args, 0, "ord");
        if (s.empty()) throw std::runtime_error("string.ord(): empty string");
        unsigned char c = static_cast<unsigned char>(s[0]);
        int len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 1;
        if (len == 1 || s.size() < static_cast<size_t>(len)) return static_cast<int>(c);
        int cp = c & (0xFF >> (len + 1));
        for (int i = 1; i < len; ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);
        return cp;
    });
    mod->members["chr"] = makeNative("chr", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 1, "chr");
        if (!std::holds_alternative<int>(args[0]))
            throw std::runtime_error("string.chr(): argument must be an integer");
        int cp = std::get<int>(args[0]);
        if (cp < 0 || cp > 0x10FFFF) throw std::runtime_error("string.chr(): code point out of range");
        std::string out;
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
        else { out += static_cast<char>(0xF0 | (cp >> 18)); out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
        return out;
    });
    // to_number("42") -> 42, to_number("3.5") -> 3.5, anything else -> null
    mod->members["to_number"] = makeNative("to_number", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 1, "to_number");
        std::string s = strArg(args, 0, "to_number");
        size_t b = s.find_first_not_of(" \t\r\n"), e = s.find_last_not_of(" \t\r\n");
        if (b == std::string::npos) return NullType{};
        s = s.substr(b, e - b + 1);
        char* end = nullptr;
        errno = 0;
        long iv = std::strtol(s.c_str(), &end, 10);
        if (*end == '\0' && errno == 0 && iv >= INT_MIN && iv <= INT_MAX) return static_cast<int>(iv);
        errno = 0;
        double dv = std::strtod(s.c_str(), &end);
        if (*end == '\0' && errno == 0 && s.find_first_of("xXnN") == std::string::npos) return dv;
        return NullType{};
    });

    mod->members["upper"] = makeNative("upper", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 1, "upper");
        std::string s = strArg(args, 0, "upper");
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return std::toupper(c); });
        return s;
    });

    mod->members["lower"] = makeNative("lower", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 1, "lower");
        std::string s = strArg(args, 0, "lower");
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        return s;
    });

    mod->members["trim"] = makeNative("trim", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 1, "trim");
        std::string s = strArg(args, 0, "trim");
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return std::string("");
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    });

    mod->members["split"] = makeNative("split", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 2, "split");
        const std::string& s = strArg(args, 0, "split");
        const std::string& sep = strArg(args, 1, "split");
        auto arr = std::make_shared<ValueArray>();
        if (sep.empty()) {
            for (char c : s) arr->elements.push_back(std::string(1, c));
            return arr;
        }
        size_t pos = 0, prev = 0;
        while ((pos = s.find(sep, prev)) != std::string::npos) {
            arr->elements.push_back(s.substr(prev, pos - prev));
            prev = pos + sep.size();
        }
        arr->elements.push_back(s.substr(prev));
        return arr;
    });

    mod->members["join"] = makeNative("join", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 2, "join");
        if (!std::holds_alternative<std::shared_ptr<ValueArray>>(args[0]))
            throw std::runtime_error("string.join(): first argument must be an array");
        auto arr = std::get<std::shared_ptr<ValueArray>>(args[0]);
        const std::string& sep = strArg(args, 1, "join");
        std::string out;
        for (size_t i = 0; i < arr->elements.size(); ++i) {
            if (i > 0) out += sep;
            if (std::holds_alternative<std::string>(arr->elements[i]))
                out += std::get<std::string>(arr->elements[i]);
            else if (std::holds_alternative<int>(arr->elements[i]))
                out += std::to_string(std::get<int>(arr->elements[i]));
            else if (std::holds_alternative<double>(arr->elements[i]))
                out += std::to_string(std::get<double>(arr->elements[i]));
        }
        return out;
    });

    mod->members["replace"] = makeNative("replace", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 3, "replace");
        std::string s = strArg(args, 0, "replace");
        const std::string& from = strArg(args, 1, "replace");
        const std::string& to = strArg(args, 2, "replace");
        if (from.empty()) return s;
        size_t pos = 0;
        while ((pos = s.find(from, pos)) != std::string::npos) {
            s.replace(pos, from.size(), to);
            pos += to.size();
        }
        return s;
    });

    mod->members["contains"] = makeNative("contains", [](std::vector<Value>& args) -> Value {
        requireArgCount(args, 2, "contains");
        const std::string& s = strArg(args, 0, "contains");
        const std::string& needle = strArg(args, 1, "contains");
        return s.find(needle) != std::string::npos;
    });

    return mod;
}

} // namespace luin
