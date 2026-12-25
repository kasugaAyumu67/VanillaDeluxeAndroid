// As much of JSON as the room service's messages need: read one, and write strings.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace json
{
struct Value
{
    enum Type { None, Bool, Number, String, Array, Object } type = None;
    bool yes = false;
    double number = 0;
    std::string text;
    std::vector<Value> items;
    std::map<std::string, Value> fields;

    // (what isn't there, or is something else: empty)
    const Value& operator[](const char* key) const
    {
        static const Value none;
        const auto i = fields.find(key);
        return i == fields.end() ? none : i->second;
    }
    int Int(int other = 0) const { return type == Number && number > -1e9 && number < 1e9 ? (int)number : other; }
};

class Parser
{
public:
    explicit Parser(const std::string& s) : p(s.data()), end(s.data() + s.size()) {}
    // false: that isn't JSON
    bool Read(Value& to) { return Any(to, 0) && (Space(), p == end); }

private:
    const char* p;
    const char* end;

    void Space() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++; }
    bool Is(char c) { return Space(), p < end && *p == c ? (p++, true) : false; }
    bool Word(const char* w)
    {
        const char* q = p;
        for (; *w; w++, q++)
            if (q >= end || *q != *w) return false;
        p = q;
        return true;
    }
    static void Utf8(std::string& to, uint32_t c)
    {
        if (c < 0x80) to += (char)c;
        else if (c < 0x800) to += (char)(0xC0 | c >> 6), to += (char)(0x80 | (c & 63));
        else if (c < 0x10000) to += (char)(0xE0 | c >> 12), to += (char)(0x80 | (c >> 6 & 63)), to += (char)(0x80 | (c & 63));
        else to += (char)(0xF0 | c >> 18), to += (char)(0x80 | (c >> 12 & 63)), to += (char)(0x80 | (c >> 6 & 63)), to += (char)(0x80 | (c & 63));
    }
    bool Hex(uint32_t& to)
    {
        if (end - p < 4) return false;
        to = 0;
        for (int i = 0; i < 4; i++)
        {
            const char c = *p++;
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) return false;
            to = to << 4 | (uint32_t)d;
        }
        return true;
    }
    bool Text(std::string& to)
    {
        if (!Is('"')) return false;
        while (p < end && *p != '"')
        {
            if (*p != '\\') { to += *p++; continue; }
            if (++p >= end) return false;
            const char c = *p++;
            uint32_t u = 0, low = 0;
            switch (c)
            {
            case 'n': to += '\n'; break;
            case 't': to += '\t'; break;
            case 'r': to += '\r'; break;
            case 'b': to += '\b'; break;
            case 'f': to += '\f'; break;
            case 'u':
                if (!Hex(u)) return false;
                if (u >= 0xD800 && u < 0xDC00)
                {
                    if (!Word("\\u") || !Hex(low) || low < 0xDC00 || low > 0xDFFF) return false;
                    u = 0x10000 + ((u - 0xD800) << 10 | (low - 0xDC00));
                }
                Utf8(to, u);
                break;
            default: to += c; break;
            }
        }
        return p < end && *p++ == '"';
    }
    bool Any(Value& to, int depth)
    {
        if (depth > 16) return false;
        Space();
        if (p >= end) return false;
        if (*p == '{')
        {
            p++, to.type = Value::Object;
            if (Is('}')) return true;
            do
            {
                std::string key;
                if (!Text(key) || !Is(':') || !Any(to.fields[key], depth + 1)) return false;
            } while (Is(','));
            return Is('}');
        }
        if (*p == '[')
        {
            p++, to.type = Value::Array;
            if (Is(']')) return true;
            do
            {
                to.items.emplace_back();
                if (!Any(to.items.back(), depth + 1)) return false;
            } while (Is(','));
            return Is(']');
        }
        if (*p == '"') return to.type = Value::String, Text(to.text);
        if (Word("true")) return to.type = Value::Bool, to.yes = true;
        if (Word("false")) return to.type = Value::Bool, true;
        if (Word("null")) return true;
        std::string n;
        while (p < end && ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) n += *p++;
        char* rest = nullptr;
        to.type = Value::Number, to.number = strtod(n.c_str(), &rest);
        return !n.empty() && !*rest;
    }
};

inline Value Parse(const std::string& s)
{
    Value v;
    return Parser(s).Read(v) ? v : Value();
}

inline std::string Quote(const std::string& s)
{
    static const char hex[] = "0123456789abcdef";
    std::string out = "\"";
    for (const char c : s)
    {
        if (c == '"' || c == '\\') out += '\\', out += c;
        else if ((unsigned char)c < 0x20) out += "\\u00", out += hex[c >> 4 & 15], out += hex[c & 15];
        else out += c;
    }
    return out + '"';
}
}
