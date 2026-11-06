/* SPDX-License-Identifier: MIT */
/* C++26 text encoding identification (P1885R12). */
#ifndef RINCXX_TEXT_ENCODING_H
#define RINCXX_TEXT_ENCODING_H

#include "climits.h"
#include "cstddef.h"
#include "cstdint.h"
#include "cstdlib.h"
#include "functional.h"
#include "iterator.h"
#include "ranges.h"
#include "string_view.h"
#include "version.h"

#if defined(__cplusplus) && __cplusplus >= 202002L && \
    (__cplusplus > 202302L || defined(RIN_ENABLE_CXX26_TEXT_ENCODING))
#define RINCXX_TEXT_ENCODING_ENABLED 1

namespace std {

class locale;

struct text_encoding {
    static constexpr size_t max_name_length = 63;

    enum class id : int_least32_t {
        other = 1,
        unknown = 2,
        ASCII = 3,
        ISOLatin1 = 4,
        ISOLatin2 = 5,
        ISOLatin3 = 6,
        ISOLatin4 = 7,
        ISOLatinCyrillic = 8,
        ISOLatinArabic = 9,
        ISOLatinGreek = 10,
        ISOLatinHebrew = 11,
        ISOLatin5 = 12,
        ISOLatin6 = 13,
        ISOTextComm = 14,
        HalfWidthKatakana = 15,
        JISEncoding = 16,
        ShiftJIS = 17,
        EUCPkdFmtJapanese = 18,
        EUCFixWidJapanese = 19,
        ISO4UnitedKingdom = 20,
        ISO11SwedishForNames = 21,
        ISO15Italian = 22,
        ISO17Spanish = 23,
        ISO21German = 24,
        ISO60DanishNorwegian = 25,
        ISO69French = 26,
        ISO10646UTF1 = 27,
        ISO646basic1983 = 28,
        INVARIANT = 29,
        ISO2IntlRefVersion = 30,
        NATSSEFI = 31,
        NATSSEFIADD = 32,
        ISO10Swedish = 35,
        KSC56011987 = 36,
        ISO2022KR = 37,
        EUCKR = 38,
        ISO2022JP = 39,
        ISO2022JP2 = 40,
        ISO13JISC6220jp = 41,
        ISO14JISC6220ro = 42,
        ISO16Portuguese = 43,
        ISO18Greek7Old = 44,
        ISO19LatinGreek = 45,
        ISO25French = 46,
        ISO27LatinGreek1 = 47,
        ISO5427Cyrillic = 48,
        ISO42JISC62261978 = 49,
        ISO47BSViewdata = 50,
        ISO49INIS = 51,
        ISO50INIS8 = 52,
        ISO51INISCyrillic = 53,
        ISO54271981 = 54,
        ISO5428Greek = 55,
        ISO57GB1988 = 56,
        ISO58GB231280 = 57,
        ISO61Norwegian2 = 58,
        ISO70VideotexSupp1 = 59,
        ISO84Portuguese2 = 60,
        ISO85Spanish2 = 61,
        ISO86Hungarian = 62,
        ISO87JISX0208 = 63,
        ISO88Greek7 = 64,
        ISO89ASMO449 = 65,
        ISO90 = 66,
        ISO91JISC62291984a = 67,
        ISO92JISC62991984b = 68,
        ISO93JIS62291984badd = 69,
        ISO94JIS62291984hand = 70,
        ISO95JIS62291984handadd = 71,
        ISO96JISC62291984kana = 72,
        ISO2033 = 73,
        ISO99NAPLPS = 74,
        ISO102T617bit = 75,
        ISO103T618bit = 76,
        ISO111ECMACyrillic = 77,
        ISO121Canadian1 = 78,
        ISO122Canadian2 = 79,
        ISO123CSAZ24341985gr = 80,
        ISO88596E = 81,
        ISO88596I = 82,
        ISO128T101G2 = 83,
        ISO88598E = 84,
        ISO88598I = 85,
        ISO139CSN369103 = 86,
        ISO141JUSIB1002 = 87,
        ISO143IECP271 = 88,
        ISO146Serbian = 89,
        ISO147Macedonian = 90,
        ISO150 = 91,
        ISO151Cuba = 92,
        ISO6937Add = 93,
        ISO153GOST1976874 = 94,
        ISO8859Supp = 95,
        ISO10367Box = 96,
        ISO158Lap = 97,
        ISO159JISX02121990 = 98,
        ISO646Danish = 99,
        USDK = 100,
        DKUS = 101,
        KSC5636 = 102,
        Unicode11UTF7 = 103,
        ISO2022CN = 104,
        ISO2022CNEXT = 105,
        UTF8 = 106,
        ISO885913 = 109,
        ISO885914 = 110,
        ISO885915 = 111,
        ISO885916 = 112,
        GBK = 113,
        GB18030 = 114,
        OSDEBCDICDF0415 = 115,
        OSDEBCDICDF03IRV = 116,
        OSDEBCDICDF041 = 117,
        ISO115481 = 118,
        KZ1048 = 119,
        UCS2 = 1000,
        UCS4 = 1001,
        UnicodeASCII = 1002,
        UnicodeLatin1 = 1003,
        UnicodeJapanese = 1004,
        UnicodeIBM1261 = 1005,
        UnicodeIBM1268 = 1006,
        UnicodeIBM1276 = 1007,
        UnicodeIBM1264 = 1008,
        UnicodeIBM1265 = 1009,
        Unicode11 = 1010,
        SCSU = 1011,
        UTF7 = 1012,
        UTF16BE = 1013,
        UTF16LE = 1014,
        UTF16 = 1015,
        CESU8 = 1016,
        UTF32 = 1017,
        UTF32BE = 1018,
        UTF32LE = 1019,
        BOCU1 = 1020,
        UTF7IMAP = 1021,
        Windows30Latin1 = 2000,
        Windows31Latin1 = 2001,
        Windows31Latin2 = 2002,
        Windows31Latin5 = 2003,
        HPRoman8 = 2004,
        AdobeStandardEncoding = 2005,
        VenturaUS = 2006,
        VenturaInternational = 2007,
        DECMCS = 2008,
        PC850Multilingual = 2009,
        PCp852 = 2010,
        PC8CodePage437 = 2011,
        PC8DanishNorwegian = 2012,
        PC862LatinHebrew = 2013,
        PC8Turkish = 2014,
        IBMSymbols = 2015,
        IBMThai = 2016,
        HPLegal = 2017,
        HPPiFont = 2018,
        HPMath8 = 2019,
        HPPSMath = 2020,
        HPDesktop = 2021,
        VenturaMath = 2022,
        MicrosoftPublishing = 2023,
        Windows31J = 2024,
        GB2312 = 2025,
        Big5 = 2026,
        Macintosh = 2027,
        IBM037 = 2028,
        IBM038 = 2029,
        IBM273 = 2030,
        IBM274 = 2031,
        IBM275 = 2032,
        IBM277 = 2033,
        IBM278 = 2034,
        IBM280 = 2035,
        IBM281 = 2036,
        IBM284 = 2037,
        IBM285 = 2038,
        IBM290 = 2039,
        IBM297 = 2040,
        IBM420 = 2041,
        IBM423 = 2042,
        IBM424 = 2043,
        IBM500 = 2044,
        IBM851 = 2045,
        IBM855 = 2046,
        IBM857 = 2047,
        IBM860 = 2048,
        IBM861 = 2049,
        IBM863 = 2050,
        IBM864 = 2051,
        IBM865 = 2052,
        IBM868 = 2053,
        IBM869 = 2054,
        IBM870 = 2055,
        IBM871 = 2056,
        IBM880 = 2057,
        IBM891 = 2058,
        IBM903 = 2059,
        IBM904 = 2060,
        IBM905 = 2061,
        IBM918 = 2062,
        IBM1026 = 2063,
        IBMEBCDICATDE = 2064,
        EBCDICATDEA = 2065,
        EBCDICCAFR = 2066,
        EBCDICDKNO = 2067,
        EBCDICDKNOA = 2068,
        EBCDICFISE = 2069,
        EBCDICFISEA = 2070,
        EBCDICFR = 2071,
        EBCDICIT = 2072,
        EBCDICPT = 2073,
        EBCDICES = 2074,
        EBCDICESA = 2075,
        EBCDICESS = 2076,
        EBCDICUK = 2077,
        EBCDICUS = 2078,
        Unknown8BiT = 2079,
        Mnemonic = 2080,
        Mnem = 2081,
        VISCII = 2082,
        VIQR = 2083,
        KOI8R = 2084,
        HZGB2312 = 2085,
        IBM866 = 2086,
        PC775Baltic = 2087,
        KOI8U = 2088,
        IBM00858 = 2089,
        IBM00924 = 2090,
        IBM01140 = 2091,
        IBM01141 = 2092,
        IBM01142 = 2093,
        IBM01143 = 2094,
        IBM01144 = 2095,
        IBM01145 = 2096,
        IBM01146 = 2097,
        IBM01147 = 2098,
        IBM01148 = 2099,
        IBM01149 = 2100,
        Big5HKSCS = 2101,
        IBM1047 = 2102,
        PTCP154 = 2103,
        Amiga1251 = 2104,
        KOI7switched = 2105,
        BRF = 2106,
        TSCII = 2107,
        CP51932 = 2108,
        windows874 = 2109,
        windows1250 = 2250,
        windows1251 = 2251,
        windows1252 = 2252,
        windows1253 = 2253,
        windows1254 = 2254,
        windows1255 = 2255,
        windows1256 = 2256,
        windows1257 = 2257,
        windows1258 = 2258,
        TIS620 = 2259,
        CP50220 = 2260
    };
    using enum id;

    class aliases_view : public ranges::view_interface<aliases_view> {
    public:
        class iterator {
        public:
            using value_type = const char*;
            using reference = const char*;
            using difference_type = ptrdiff_t;
            using iterator_concept = random_access_iterator_tag;
            using iterator_category = random_access_iterator_tag;

            constexpr iterator() noexcept : values_(nullptr), position_(0) {}

            constexpr const char* operator*() const noexcept {
                return values_[position_];
            }
            constexpr const char* operator[](difference_type offset) const noexcept {
                return values_[position_ + offset];
            }
            constexpr iterator& operator++() noexcept {
                ++position_;
                return *this;
            }
            constexpr iterator operator++(int) noexcept {
                iterator previous = *this;
                ++*this;
                return previous;
            }
            constexpr iterator& operator--() noexcept {
                --position_;
                return *this;
            }
            constexpr iterator operator--(int) noexcept {
                iterator previous = *this;
                --*this;
                return previous;
            }
            constexpr iterator& operator+=(difference_type offset) noexcept {
                position_ += offset;
                return *this;
            }
            constexpr iterator& operator-=(difference_type offset) noexcept {
                position_ -= offset;
                return *this;
            }
            friend constexpr iterator operator+(iterator value,
                                               difference_type offset) noexcept {
                value += offset;
                return value;
            }
            friend constexpr iterator operator+(difference_type offset,
                                               iterator value) noexcept {
                value += offset;
                return value;
            }
            friend constexpr iterator operator-(iterator value,
                                               difference_type offset) noexcept {
                value -= offset;
                return value;
            }
            friend constexpr difference_type operator-(iterator left,
                                                        iterator right) noexcept {
                return left.position_ - right.position_;
            }
            friend constexpr bool operator==(iterator left,
                                             iterator right) noexcept {
                return left.values_ == right.values_ &&
                       left.position_ == right.position_;
            }
            friend constexpr bool operator!=(iterator left,
                                             iterator right) noexcept {
                return !(left == right);
            }
            friend constexpr bool operator<(iterator left,
                                            iterator right) noexcept {
                if (left.values_ != right.values_)
                    return less<const char* const*>{}(left.values_,
                                                       right.values_);
                return left.position_ < right.position_;
            }
            friend constexpr bool operator>(iterator left,
                                            iterator right) noexcept {
                return right < left;
            }
            friend constexpr bool operator<=(iterator left,
                                             iterator right) noexcept {
                return !(right < left);
            }
            friend constexpr bool operator>=(iterator left,
                                             iterator right) noexcept {
                return !(left < right);
            }

            constexpr iterator(const char* const* values,
                               difference_type position) noexcept
                : values_(values), position_(position) {}

        private:
            const char* const* values_;
            difference_type position_;
        };

        using value_type = const char*;
        using reference = const char*;
        using const_iterator = iterator;

        constexpr aliases_view() noexcept : first_(), last_() {}
        constexpr aliases_view(iterator first, iterator last) noexcept
            : first_(first), last_(last) {}

        constexpr iterator begin() const noexcept { return first_; }
        constexpr iterator end() const noexcept { return last_; }
        constexpr size_t size() const noexcept {
            return static_cast<size_t>(last_ - first_);
        }

    private:
        iterator first_;
        iterator last_;
    };

    constexpr text_encoding() noexcept = default;
    constexpr explicit text_encoding(string_view encoding) noexcept;
    constexpr text_encoding(id value) noexcept;

    constexpr id mib() const noexcept { return mib_; }
    constexpr const char* name() const noexcept {
        return name_[0] == '\0' ? nullptr : name_;
    }
    constexpr aliases_view aliases() const noexcept;

    friend constexpr bool operator==(const text_encoding& left,
                                     const text_encoding& right) noexcept;
    friend constexpr bool operator==(const text_encoding& encoding,
                                     id value) noexcept {
        return encoding.mib_ == value;
    }
    friend constexpr bool operator==(id value,
                                     const text_encoding& encoding) noexcept {
        return encoding == value;
    }

    static consteval text_encoding literal() noexcept {
        static_assert(CHAR_BIT == 8,
                      "std::text_encoding requires 8-bit bytes");
        /* RinOS ordinary and execution character literals use UTF-8. */
        return text_encoding(id::UTF8);
    }

    static text_encoding environment();

    template<id Value>
    static bool environment_is() {
        static_assert(CHAR_BIT == 8,
                      "std::text_encoding requires 8-bit bytes");
        return environment() == Value;
    }

    /* Internal registry row layout used by the generated IANA table. */
    struct record {
        id value;
        size_t first_alias;
        size_t alias_count;
    };

private:
    static constexpr bool __comp_name(string_view left,
                                      string_view right) noexcept;
    static constexpr char __next_normalized_char(
        string_view value, size_t& index, bool& numeric_prefix,
        size_t& zeroes_pending) noexcept;
    static constexpr const record* __find_record(id value) noexcept;
    static constexpr const record* __find_record(string_view name) noexcept;
    static constexpr void __copy_name(char (&destination)[max_name_length + 1],
                                      string_view source) noexcept;
    static text_encoding __from_locale_name(string_view locale_name,
                                             id default_encoding) noexcept;

    id mib_ = id::unknown;
    char name_[max_name_length + 1] = {};

    friend class locale;
    friend struct hash<text_encoding>;
};

} // namespace std

#include "__text_encoding_data.h"

namespace std {

constexpr bool text_encoding::__comp_name(string_view left,
                                           string_view right) noexcept {
    size_t left_index = 0;
    size_t right_index = 0;
    bool left_numeric_prefix = false;
    bool right_numeric_prefix = false;
    size_t left_zeroes_pending = 0;
    size_t right_zeroes_pending = 0;

    for (;;) {
        const char left_char = __next_normalized_char(
            left, left_index, left_numeric_prefix, left_zeroes_pending);
        const char right_char = __next_normalized_char(
            right, right_index, right_numeric_prefix, right_zeroes_pending);
        if (left_char != right_char) return false;
        if (left_char == '\0') return true;
    }
}

constexpr char text_encoding::__next_normalized_char(
    string_view value, size_t& index, bool& numeric_prefix,
    size_t& zeroes_pending) noexcept {
    if (zeroes_pending != 0u) {
        --zeroes_pending;
        return '0';
    }

    while (index < value.size()) {
        unsigned char current = static_cast<unsigned char>(value[index++]);
        const bool letter =
            (current >= 'A' && current <= 'Z') ||
            (current >= 'a' && current <= 'z');
        const bool digit = current >= '0' && current <= '9';
        if (!letter && !digit) continue;
        if (current >= 'A' && current <= 'Z')
            current = static_cast<unsigned char>(current + ('a' - 'A'));
        if (current == '0') {
            size_t run_length = 1u;
            while (index < value.size()) {
                const unsigned char next =
                    static_cast<unsigned char>(value[index]);
                const bool next_letter =
                    (next >= 'A' && next <= 'Z') ||
                    (next >= 'a' && next <= 'z');
                const bool next_digit = next >= '0' && next <= '9';
                if (!next_letter && !next_digit) {
                    ++index;
                    continue;
                }
                if (next != '0') break;
                ++run_length;
                ++index;
            }
            if (!numeric_prefix) continue;
            numeric_prefix = false;
            zeroes_pending = run_length - 1u;
            return '0';
        }
        numeric_prefix = current >= '1' && current <= '9';
        return static_cast<char>(current);
    }
    return '\0';
}

constexpr const text_encoding::record*
text_encoding::__find_record(id value) noexcept {
    for (const record& candidate : __text_encoding_detail::records) {
        if (candidate.value == value) return &candidate;
    }
    return nullptr;
}

constexpr const text_encoding::record*
text_encoding::__find_record(string_view name) noexcept {
    for (const record& candidate : __text_encoding_detail::records) {
        for (size_t index = 0; index < candidate.alias_count; ++index) {
            const char* alias = __text_encoding_detail::aliases[
                candidate.first_alias + index];
            if (__comp_name(name, string_view(alias))) return &candidate;
        }
    }
    return nullptr;
}

constexpr void text_encoding::__copy_name(
    char (&destination)[max_name_length + 1], string_view source) noexcept {
    const size_t count = source.size() < max_name_length
                             ? source.size()
                             : max_name_length;
    for (size_t index = 0; index < count; ++index)
        destination[index] = source[index];
    destination[count] = '\0';
}

constexpr text_encoding::text_encoding(string_view encoding) noexcept
    : mib_(id::other), name_{} {
    __copy_name(name_, encoding);
    if (const record* known = __find_record(encoding)) mib_ = known->value;
}

constexpr text_encoding::text_encoding(id value) noexcept
    : mib_(value), name_{} {
    if (value == id::unknown || value == id::other) return;
    if (const record* known = __find_record(value)) {
        __copy_name(name_, string_view(
            __text_encoding_detail::aliases[known->first_alias]));
    } else {
        mib_ = id::unknown;
    }
}

constexpr text_encoding::aliases_view text_encoding::aliases() const noexcept {
    const record* known = __find_record(mib_);
    if (known == nullptr) return aliases_view{};
    const char* const* values = __text_encoding_detail::aliases;
    return aliases_view(
        aliases_view::iterator(values,
                              static_cast<ptrdiff_t>(known->first_alias)),
        aliases_view::iterator(
            values, static_cast<ptrdiff_t>(known->first_alias +
                                           known->alias_count)));
}

constexpr bool operator==(const text_encoding& left,
                          const text_encoding& right) noexcept {
    if (left.mib_ == text_encoding::id::other &&
        right.mib_ == text_encoding::id::other) {
        return text_encoding::__comp_name(
            string_view(left.name_), string_view(right.name_));
    }
    return left.mib_ == right.mib_;
}

inline text_encoding text_encoding::__from_locale_name(
    string_view locale_name, id default_encoding) noexcept {
    if (locale_name.empty() || locale_name == string_view("*"))
        return text_encoding{};

    size_t codeset_start = locale_name.size();
    size_t locale_base_end = locale_name.size();
    for (size_t index = 0; index < locale_name.size(); ++index) {
        if (locale_name[index] == '.') {
            codeset_start = index + 1;
            locale_base_end = index;
            break;
        }
        if (locale_name[index] == '@') {
            locale_base_end = index;
            break;
        }
    }

    const string_view locale_base = locale_name.substr(0u, locale_base_end);
    if (locale_base == string_view("C") ||
        locale_base == string_view("POSIX")) {
        if (codeset_start == locale_name.size())
            return text_encoding(id::ASCII);
    }

    if (codeset_start < locale_name.size()) {
        size_t codeset_end = codeset_start;
        while (codeset_end < locale_name.size() &&
               locale_name[codeset_end] != '@')
            ++codeset_end;
        if (codeset_end != codeset_start)
            return text_encoding(locale_name.substr(
                codeset_start, codeset_end - codeset_start));
    }

    return text_encoding(default_encoding);
}

inline text_encoding text_encoding::environment() {
    static const text_encoding snapshot = []() noexcept {
        const char* selected = ::getenv("LC_ALL");
        if (selected == nullptr || selected[0] == '\0')
            selected = ::getenv("LC_CTYPE");
        if (selected == nullptr || selected[0] == '\0')
            selected = ::getenv("LANG");
        if (selected == nullptr || selected[0] == '\0')
            return text_encoding(id::ASCII);
        return __from_locale_name(string_view(selected), id::UTF8);
    }();
    return snapshot;
}

namespace ranges {
template<>
inline constexpr bool enable_borrowed_range<text_encoding::aliases_view> = true;
} // namespace ranges

template<>
struct hash<text_encoding> {
    size_t operator()(const text_encoding& value) const noexcept {
        if (value.mib_ != text_encoding::id::other)
            return static_cast<size_t>(value.mib_);

        size_t result = sizeof(size_t) == 8
                            ? static_cast<size_t>(1469598103934665603ull)
                            : static_cast<size_t>(2166136261u);
        size_t index = 0;
        bool numeric_prefix = false;
        size_t zeroes_pending = 0u;
        const string_view name(value.name_);
        for (;;) {
            const unsigned char current = static_cast<unsigned char>(
                text_encoding::__next_normalized_char(
                    name, index, numeric_prefix, zeroes_pending));
            if (current == 0) break;
            result ^= static_cast<size_t>(current);
            result *= sizeof(size_t) == 8
                          ? static_cast<size_t>(1099511628211ull)
                          : static_cast<size_t>(16777619u);
        }
        return result;
    }
};

} // namespace std

#endif // C++26 text encoding
#endif // RINCXX_TEXT_ENCODING_H
