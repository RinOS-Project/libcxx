/*
 * RinOS C++ <filesystem> ✿
 * ファイルシステムライブラリ (C++17)
 */

#ifndef RINCXX_FILESYSTEM_H
#define RINCXX_FILESYSTEM_H

#include "rincxx.h"

/* std::filesystem is a C++17 library facility. */
#if defined(__cplusplus) && __cplusplus >= 201703L

#include "string.h"
#include "string_view.h"
#include "vector.h"
#include "memory.h"
#include "chrono.h"
#include "functional.h"
#include "stdexcept.h"
#include "system_error.h"
#include "iomanip.h"
#include "cstdlib.h"
#include "limits.h"
#include "iterator.h"
#include "mutex.h"
#include "type_traits.h"
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#if defined(RIN_FREESTANDING) && RIN_FREESTANDING && \
    defined(RIN_USERSPACE) && RIN_USERSPACE
#include <errno.h>
#include <sys/random.h>
#include "rin/fs.h"
#define RIN_FILESYSTEM_HAS_SDK_PROVIDERS 1
#endif
#if __cplusplus >= 202002L
#include "compare.h"
#endif

/* Cファイルシステム関数 */
#if defined(__GNUC__) || defined(__clang__)
#define RIN_FILESYSTEM_WEAK_IMPORT __attribute__((weak))
#else
#define RIN_FILESYSTEM_WEAK_IMPORT
#endif
extern "C" {
    /* ファイル操作 */
    int rin_open(const char* path, int flags);
    int rin_close(int fd);
    long rin_read(int fd, void* buf, unsigned long count);
    long rin_write(int fd, const void* buf, unsigned long count);
    long rin_seek(int fd, long offset, int whence);

    /* ファイル情報 */
    int rin_stat(const char* path, void* buf);
    int rin_lstat(const char* path, void* buf);
    int rin_access(const char* path, int mode);

    /* ディレクトリ操作 */
    int rin_mkdir(const char* path, unsigned int mode);
    int rin_rmdir(const char* path);
    int rin_unlink(const char* path);
    int rin_rename(const char* oldpath, const char* newpath);
    /* 0は公開成功、1は新しいまたは同時刻の宛先を維持したことを示す。 */
#if !defined(RIN_FILESYSTEM_HAS_SDK_PROVIDERS)
    int rin_rename_if_newer(const char* oldpath, const char* newpath,
                            long long source_mtime) RIN_FILESYSTEM_WEAK_IMPORT;
    int rin_random_get(void* buffer, unsigned int length, unsigned int flags)
        RIN_FILESYSTEM_WEAK_IMPORT;
#else
    static inline int rin_rename_if_newer(const char* oldpath,
                                          const char* newpath,
                                          long long source_mtime) {
        RinFsPathRequestV1 request = {};
        size_t old_length = 0u;
        size_t new_length = 0u;
        RinResult result;
        if (oldpath == nullptr || newpath == nullptr) {
            errno = EINVAL;
            return -1;
        }
        while (old_length < 4096u && oldpath[old_length] != '\0')
            ++old_length;
        while (new_length < 4096u && newpath[new_length] != '\0')
            ++new_length;
        if (old_length == 0u || new_length == 0u || old_length >= 4096u ||
            new_length >= 4096u) {
            errno = old_length >= 4096u || new_length >= 4096u
                        ? ENAMETOOLONG : EINVAL;
            return -1;
        }
        request.struct_size = sizeof(request);
        request.version = RIN_SDK_STRUCT_VERSION_1;
        request.directory = RIN_HANDLE_INVALID;
        request.secondary_directory = RIN_HANDLE_INVALID;
        request.path.address =
            static_cast<uint64_t>(reinterpret_cast<uintptr_t>(oldpath));
        request.path.size = old_length;
        request.secondary_path.address =
            static_cast<uint64_t>(reinterpret_cast<uintptr_t>(newpath));
        request.secondary_path.size = new_length;
        request.reserved[0] = static_cast<uint64_t>(source_mtime);
        result = rin_path_rename_if_newer_v1(&request);
        if (result == RIN_SUCCESS) return 0;
        if (result == RIN_ERROR_EXISTS) return 1;
        switch (result) {
        case RIN_ERROR_INVALID_ARGUMENT: errno = EINVAL; break;
        case RIN_ERROR_NOT_SUPPORTED:
#if defined(ENOTSUP)
            errno = ENOTSUP;
#else
            errno = EOPNOTSUPP;
#endif
            break;
        case RIN_ERROR_NOT_FOUND: errno = ENOENT; break;
        case RIN_ERROR_ACCESS_DENIED: errno = EACCES; break;
        case RIN_ERROR_NO_MEMORY: errno = ENOMEM; break;
        case RIN_ERROR_BUSY: errno = EBUSY; break;
        case RIN_ERROR_TIMEOUT: errno = ETIMEDOUT; break;
        case RIN_ERROR_CANCELLED: errno = EINTR; break;
        case RIN_ERROR_WOULD_BLOCK: errno = EAGAIN; break;
        case RIN_ERROR_STALE_HANDLE: errno = EBADF; break;
        case RIN_ERROR_BUFFER_TOO_SMALL: errno = ENOBUFS; break;
        case RIN_ERROR_TABLE_FULL:
        case RIN_ERROR_SYSTEM_TABLE_FULL: errno = ENFILE; break;
        case RIN_ERROR_LIMIT_EXCEEDED: errno = ENOSPC; break;
        case RIN_ERROR_WRONG_TYPE: errno = EINVAL; break;
        case RIN_ERROR_INVALID_ADDRESS: errno = EFAULT; break;
        case RIN_ERROR_OVERFLOW: errno = EOVERFLOW; break;
        case RIN_ERROR_INTEGRITY:
        case RIN_ERROR_ABI_MISMATCH:
        case RIN_ERROR_IO:
        default: errno = EIO; break;
        }
        return -1;
    }
#endif
    int rin_symlink(const char* target, const char* linkpath);
    int rin_link(const char* oldpath, const char* newpath);
    int rin_readlink(const char* path, char* buffer, unsigned long capacity);

    /* ディレクトリ読み取り */
    typedef void* RinDir;
    RinDir rin_opendir(const char* path);
    int rin_closedir(RinDir dir);

    struct RinDirEntry {
        unsigned long d_ino;
        unsigned char d_type;
        char d_name[256];
    };
    /* 0 publishes an entry, a positive value is clean EOF, and a negative
     * value is an I/O failure.  The distinction is required so C++17
     * directory_iterator can report a failed increment rather than silently
     * treating it as normal end-of-directory. */
    int rin_readdir(RinDir dir, RinDirEntry* entry);

    /* 現在の作業ディレクトリ */
    char* rin_getcwd(char* buf, unsigned long size);
    int rin_chdir(const char* path);
    int rin_chmod(const char* path, unsigned int mode);
    int rin_chmod_nofollow(const char* path, unsigned int mode);
    int rin_set_times(const char* path, long long access_seconds,
                      long long write_seconds);
}
#undef RIN_FILESYSTEM_WEAK_IMPORT

namespace std {
namespace filesystem {

/* ═══════════════════════════════════════════════════════════════
 * file_type
 * ═══════════════════════════════════════════════════════════════*/

enum class file_type {
    none = 0,
    not_found = -1,
    regular = 1,
    directory = 2,
    symlink = 3,
    block = 4,
    character = 5,
    fifo = 6,
    socket = 7,
    unknown = 8
};

using file_time_type = ::std::chrono::system_clock::time_point;

/* ═══════════════════════════════════════════════════════════════
 * perms - ファイルパーミッション
 * ═══════════════════════════════════════════════════════════════*/

enum class perms : unsigned {
    none = 0,
    owner_read = 0400,
    owner_write = 0200,
    owner_exec = 0100,
    owner_all = 0700,
    group_read = 040,
    group_write = 020,
    group_exec = 010,
    group_all = 070,
    others_read = 04,
    others_write = 02,
    others_exec = 01,
    others_all = 07,
    all = 0777,
    set_uid = 04000,
    set_gid = 02000,
    sticky_bit = 01000,
    mask = 07777,
    unknown = 0xFFFF
};

constexpr perms operator|(perms a, perms b) noexcept {
    return static_cast<perms>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}

constexpr perms operator&(perms a, perms b) noexcept {
    return static_cast<perms>(static_cast<unsigned>(a) & static_cast<unsigned>(b));
}

constexpr perms operator^(perms a, perms b) noexcept {
    return static_cast<perms>(static_cast<unsigned>(a) ^ static_cast<unsigned>(b));
}

constexpr perms operator~(perms a) noexcept {
    return static_cast<perms>(~static_cast<unsigned>(a));
}
enum class perm_options : unsigned {
    replace = 1,
    add = 2,
    remove = 4,
    nofollow = 8
};
constexpr perm_options operator|(perm_options a, perm_options b) noexcept {
    return static_cast<perm_options>(static_cast<unsigned>(a) |
                                      static_cast<unsigned>(b));
}
constexpr perm_options operator&(perm_options a, perm_options b) noexcept {
    return static_cast<perm_options>(static_cast<unsigned>(a) &
                                      static_cast<unsigned>(b));
}

/* ═══════════════════════════════════════════════════════════════
 * copy_options
 * ═══════════════════════════════════════════════════════════════*/

enum class copy_options : unsigned {
    none = 0,
    skip_existing = 1,
    overwrite_existing = 2,
    update_existing = 4,
    recursive = 8,
    copy_symlinks = 16,
    skip_symlinks = 32,
    directories_only = 64,
    create_symlinks = 128,
    create_hard_links = 256
};

constexpr copy_options operator|(copy_options a, copy_options b) noexcept {
    return static_cast<copy_options>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}

constexpr copy_options operator&(copy_options a, copy_options b) noexcept {
    return static_cast<copy_options>(static_cast<unsigned>(a) & static_cast<unsigned>(b));
}

constexpr copy_options& operator|=(copy_options& a, copy_options b) noexcept {
    a = a | b;
    return a;
}

constexpr copy_options& operator&=(copy_options& a, copy_options b) noexcept {
    a = a & b;
    return a;
}

/* ═══════════════════════════════════════════════════════════════
 * directory_options
 * ═══════════════════════════════════════════════════════════════*/

enum class directory_options : unsigned {
    none = 0,
    follow_directory_symlink = 1,
    skip_permission_denied = 2
};

constexpr directory_options operator|(directory_options a, directory_options b) noexcept {
    return static_cast<directory_options>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}

constexpr directory_options operator&(directory_options a,
                                       directory_options b) noexcept {
    return static_cast<directory_options>(static_cast<unsigned>(a) &
                                          static_cast<unsigned>(b));
}

constexpr directory_options& operator|=(directory_options& a,
                                         directory_options b) noexcept {
    a = a | b;
    return a;
}

constexpr directory_options& operator&=(directory_options& a,
                                         directory_options b) noexcept {
    a = a & b;
    return a;
}

/* ═══════════════════════════════════════════════════════════════
 * path クラス
 * ═══════════════════════════════════════════════════════════════*/

/* forward declaration */
class path;
path operator/(const path& lhs, const path& rhs);
inline bool operator==(const path& lhs, const path& rhs) noexcept;
inline bool operator!=(const path& lhs, const path& rhs) noexcept;

namespace detail {
template<typename CharT, typename Traits, typename Allocator>
inline bool path_stream_to_utf8(
    const basic_string<CharT, Traits, Allocator>& input,
    ::std::string& native);
template<typename CharT>
inline bool path_utf8_to_stream(const ::std::string& native,
                                basic_string<CharT>& output);
template<typename InputIt>
inline bool path_range_to_utf8(InputIt first, InputIt last,
                               ::std::string& native);
template<typename CharT>
inline bool path_pointer_to_utf8(const CharT* source,
                                 ::std::string& native);
[[noreturn]] inline void path_encoding_failure();
} /* namespace detail */

class path {
public:
    using value_type = char;
    using string_type = std::string;
    static constexpr value_type preferred_separator = '/';

private:
    string_type pathname_;

    /* Exactly two leading slashes form a POSIX root-name, whether or not a name follows.
     * Three or more leading slashes are a single root-directory instead. */
    static size_t root_name_length(const char* value,
                                   size_t length) noexcept {
        return length >= 2u && value[0] == '/' && value[1] == '/' &&
                       (length == 2u || value[2] != '/')
            ? 2u : 0u;
    }

    size_t root_name_length() const noexcept {
        return root_name_length(pathname_.data(), pathname_.size());
    }

    template<typename SourceCharT, typename Traits, typename Allocator>
    static string_type from_source(
        const basic_string<SourceCharT, Traits, Allocator>& source) {
        string_type converted;
        if (!detail::path_stream_to_utf8(source, converted))
            detail::path_encoding_failure();
        return converted;
    }

    template<typename SourceCharT>
    static string_type from_pointer(const SourceCharT* source) {
        string_type converted;
        if (!detail::path_pointer_to_utf8(source, converted))
            detail::path_encoding_failure();
        return converted;
    }

    template<typename InputIt>
    static string_type from_range(InputIt first, InputIt last) {
        string_type converted;
        if (!detail::path_range_to_utf8(first, last, converted))
            detail::path_encoding_failure();
        return converted;
    }

    static void split_raw_components(const string_type& value,
                                     vector<string_type>& components,
                                     bool& absolute,
                                     bool& double_slash_root_name,
                                     bool& has_root_directory,
                                     bool& trailing_separator) {
        double_slash_root_name =
            root_name_length(value.data(), value.size()) != 0u;
        has_root_directory = double_slash_root_name
            ? value.size() > 2u && value[2] == '/'
            : !value.empty() && value[0] == '/';
        absolute = double_slash_root_name || has_root_directory;
        trailing_separator = !value.empty() && value.back() == '/';
        size_t cursor = double_slash_root_name ? 2u : 0u;
        while (cursor < value.size()) {
            while (cursor < value.size() && value[cursor] == '/') ++cursor;
            if (cursor == value.size()) break;
            size_t next = cursor;
            while (next < value.size() && value[next] != '/') ++next;
            components.push_back(value.substr(cursor, next - cursor));
            cursor = next;
        }
    }

    static path compose_components(bool absolute,
                                   bool double_slash_root_name,
                                   bool has_root_directory,
                                   const vector<string_type>& components,
                                   bool trailing_separator) {
        string_type result;
        if (double_slash_root_name) result = "//";
        if (has_root_directory) result.push_back('/');
        for (size_t index = 0; index < components.size(); ++index) {
            if (!result.empty() && result.back() != '/') result.push_back('/');
            result += components[index];
        }
        if (result.empty()) {
            if (double_slash_root_name) return path("//");
            return path(absolute ? "/" : ".");
        }
        if (trailing_separator && result.back() != '/') result.push_back('/');
        return path(result);
    }

    static bool next_compare_component(const char* value, size_t length,
                                       size_t& position,
                                       bool& trailing_empty,
                                       size_t& component_start,
                                       size_t& component_length) noexcept {
        while (position < length && value[position] == '/') ++position;
        if (position < length) {
            component_start = position;
            while (position < length && value[position] != '/') ++position;
            component_length = position - component_start;
            return true;
        }
        if (!trailing_empty) return false;
        trailing_empty = false;
        component_start = length;
        component_length = 0u;
        return true;
    }

    static int compare_pathnames(const char* left, size_t left_length,
                                 const char* right, size_t right_length) noexcept {
        const size_t left_root_name = root_name_length(left, left_length);
        const size_t right_root_name = root_name_length(right, right_length);
        if (left_root_name != right_root_name)
            return left_root_name < right_root_name ? -1 : 1;

        const bool left_root_directory = left_root_name != 0u
            ? left_length > left_root_name && left[left_root_name] == '/'
            : left_length != 0u && left[0] == '/';
        const bool right_root_directory = right_root_name != 0u
            ? right_length > right_root_name && right[right_root_name] == '/'
            : right_length != 0u && right[0] == '/';
        if (left_root_directory != right_root_directory)
            return left_root_directory ? 1 : -1;

        size_t left_position = left_root_name;
        size_t right_position = right_root_name;
        while (left_position < left_length && left[left_position] == '/')
            ++left_position;
        while (right_position < right_length &&
               right[right_position] == '/')
            ++right_position;
        bool left_trailing_empty = left_length != 0u &&
            left[left_length - 1u] == '/' &&
            left_length > left_position;
        bool right_trailing_empty = right_length != 0u &&
            right[right_length - 1u] == '/' &&
            right_length > right_position;
        if (left_trailing_empty) {
            size_t cursor = left_position;
            while (cursor < left_length && left[cursor] == '/') ++cursor;
            left_trailing_empty = cursor < left_length;
        }
        if (right_trailing_empty) {
            size_t cursor = right_position;
            while (cursor < right_length && right[cursor] == '/') ++cursor;
            right_trailing_empty = cursor < right_length;
        }

        for (;;) {
            size_t left_start = 0u;
            size_t left_component_length = 0u;
            size_t right_start = 0u;
            size_t right_component_length = 0u;
            const bool has_left = next_compare_component(
                left, left_length, left_position, left_trailing_empty,
                left_start, left_component_length);
            const bool has_right = next_compare_component(
                right, right_length, right_position, right_trailing_empty,
                right_start, right_component_length);
            if (!has_left || !has_right) {
                if (has_left == has_right) return 0;
                return has_left ? 1 : -1;
            }

            const size_t common_length = left_component_length <
                right_component_length ? left_component_length
                                       : right_component_length;
            for (size_t index = 0u; index < common_length; ++index) {
                const unsigned char left_byte = static_cast<unsigned char>(
                    left[left_start + index]);
                const unsigned char right_byte = static_cast<unsigned char>(
                    right[right_start + index]);
                if (left_byte != right_byte)
                    return left_byte < right_byte ? -1 : 1;
            }
            if (left_component_length != right_component_length)
                return left_component_length < right_component_length ? -1 : 1;
        }
    }

public:
    /* コンストラクタ */
    path() noexcept = default;
    path(const path&) = default;
    path(path&&) noexcept = default;

    path(const string_type& source) : pathname_(from_source(source)) {}
    path(const value_type* source) : pathname_(from_pointer(source)) {}

    template<typename SourceCharT, typename Traits, typename Allocator>
    path(const basic_string<SourceCharT, Traits, Allocator>& source)
        : pathname_(from_source(source)) {}

    template<typename SourceCharT, typename Traits>
    path(basic_string_view<SourceCharT, Traits> source)
        : pathname_(from_range(source.begin(), source.end())) {}

    template<typename SourceCharT>
    path(const SourceCharT* source) : pathname_(from_pointer(source)) {}

    template<typename InputIt>
    path(InputIt first, InputIt last) : pathname_(from_range(first, last)) {}

    /* 代入 */
    path& operator=(const path&) = default;
    path& operator=(path&&) noexcept = default;
    path& operator=(const string_type& source) {
        string_type converted = from_source(source);
        pathname_.swap(converted);
        return *this;
    }
    path& operator=(const value_type* source) {
        string_type converted = from_pointer(source);
        pathname_.swap(converted);
        return *this;
    }

    template<typename SourceCharT, typename Traits, typename Allocator>
    path& operator=(const basic_string<SourceCharT, Traits, Allocator>& source) {
        string_type converted = from_source(source);
        pathname_.swap(converted);
        return *this;
    }

    template<typename SourceCharT, typename Traits>
    path& operator=(basic_string_view<SourceCharT, Traits> source) {
        string_type converted = from_range(source.begin(), source.end());
        pathname_.swap(converted);
        return *this;
    }

    template<typename SourceCharT>
    path& operator=(const SourceCharT* source) {
        string_type converted = from_pointer(source);
        pathname_.swap(converted);
        return *this;
    }

    /* assign */
    path& assign(const string_type& source) {
        string_type converted = from_source(source);
        pathname_.swap(converted);
        return *this;
    }

    path& assign(const value_type* source) {
        string_type converted = from_pointer(source);
        pathname_.swap(converted);
        return *this;
    }

    template<typename SourceCharT, typename Traits, typename Allocator>
    path& assign(const basic_string<SourceCharT, Traits, Allocator>& source) {
        string_type converted = from_source(source);
        pathname_.swap(converted);
        return *this;
    }

    template<typename SourceCharT, typename Traits>
    path& assign(basic_string_view<SourceCharT, Traits> source) {
        string_type converted = from_range(source.begin(), source.end());
        pathname_.swap(converted);
        return *this;
    }

    template<typename SourceCharT>
    path& assign(const SourceCharT* source) {
        string_type converted = from_pointer(source);
        pathname_.swap(converted);
        return *this;
    }

    template<typename InputIt>
    path& assign(InputIt first, InputIt last) {
        string_type converted = from_range(first, last);
        pathname_.swap(converted);
        return *this;
    }

    /* append (/) */
    path& operator/=(const path& p) {
        if (p.has_root_name()) {
            pathname_ = p.pathname_;
            return *this;
        }
        if (p.has_root_directory()) {
            if (has_root_name()) {
                const string_type root_prefix = root_name().pathname_;
                pathname_ = root_prefix + p.pathname_;
            } else {
                pathname_ = p.pathname_;
            }
            return *this;
        }
        if (!p.empty() && has_root_name() && !has_root_directory())
            pathname_ += '/';
        else if (!pathname_.empty() && pathname_.back() != '/')
            pathname_ += '/';
        pathname_ += p.pathname_;
        return *this;
    }

    path& operator/=(const string_type& source) {
        return operator/=(path(source));
    }

    path& operator/=(const value_type* source) {
        return operator/=(path(source));
    }

    template<typename SourceCharT, typename Traits, typename Allocator>
    path& operator/=(const basic_string<SourceCharT, Traits, Allocator>& source) {
        return operator/=(path(source));
    }

    template<typename SourceCharT, typename Traits>
    path& operator/=(basic_string_view<SourceCharT, Traits> source) {
        return operator/=(path(source));
    }

    template<typename SourceCharT>
    path& operator/=(const SourceCharT* source) {
        return operator/=(path(source));
    }

    path& operator/=(value_type component) {
        return operator/=(path(string_type(1u, component)));
    }

    path& append(const path& p) { return operator/=(p); }

    path& append(const string_type& source) {
        return operator/=(path(source));
    }

    path& append(const value_type* source) {
        return operator/=(path(source));
    }

    template<typename SourceCharT, typename Traits, typename Allocator>
    path& append(const basic_string<SourceCharT, Traits, Allocator>& source) {
        return operator/=(path(source));
    }

    template<typename SourceCharT, typename Traits>
    path& append(basic_string_view<SourceCharT, Traits> source) {
        return operator/=(path(source));
    }

    template<typename SourceCharT>
    path& append(const SourceCharT* source) {
        return operator/=(path(source));
    }

    path& append(value_type component) {
        return operator/=(path(string_type(1u, component)));
    }

    template<typename InputIt>
    path& append(InputIt first, InputIt last) {
        /* `append` has path composition semantics even for an iterator
         * range: the source is one path, so a preferred separator is added
         * between an existing filename and the range.  `concat` below is the
         * raw byte-appending operation. */
        return operator/=(path(first, last));
    }

    /* concat */
    path& operator+=(const path& p) { pathname_ += p.pathname_; return *this; }
    path& operator+=(const string_type& source) {
        string_type converted = from_source(source);
        pathname_ += converted;
        return *this;
    }
    path& operator+=(const value_type* source) {
        string_type converted = from_pointer(source);
        pathname_ += converted;
        return *this;
    }

    template<typename SourceCharT, typename Traits, typename Allocator>
    path& operator+=(const basic_string<SourceCharT, Traits, Allocator>& source) {
        string_type converted = from_source(source);
        pathname_ += converted;
        return *this;
    }

    template<typename SourceCharT, typename Traits>
    path& operator+=(basic_string_view<SourceCharT, Traits> source) {
        string_type converted = from_range(source.begin(), source.end());
        pathname_ += converted;
        return *this;
    }

    template<typename SourceCharT>
    path& operator+=(const SourceCharT* source) {
        string_type converted = from_pointer(source);
        pathname_ += converted;
        return *this;
    }
    path& operator+=(value_type c) {
        string_type source(1u, c);
        string_type converted = from_source(source);
        pathname_ += converted;
        return *this;
    }

    path& concat(const path& p) { return operator+=(p); }

    path& concat(const string_type& source) { return operator+=(source); }
    path& concat(const value_type* source) { return operator+=(source); }
    path& concat(value_type component) { return operator+=(component); }

    template<typename SourceCharT, typename Traits, typename Allocator>
    path& concat(const basic_string<SourceCharT, Traits, Allocator>& source) {
        return operator+=(source);
    }

    template<typename SourceCharT, typename Traits>
    path& concat(basic_string_view<SourceCharT, Traits> source) {
        return operator+=(source);
    }

    template<typename SourceCharT>
    path& concat(const SourceCharT* source) {
        return operator+=(source);
    }

    template<typename InputIt>
    path& concat(InputIt first, InputIt last) {
        string_type converted = from_range(first, last);
        pathname_ += converted;
        return *this;
    }

    path& make_preferred() noexcept { return *this; }

    path& remove_filename() {
        if (pathname_.empty()) return *this;
        const size_t separator = pathname_.rfind('/');
        if (separator == string_type::npos) {
            pathname_.clear();
        } else {
            pathname_.erase(separator + 1u);
        }
        return *this;
    }

    /* clear */
    void clear() noexcept { pathname_.clear(); }

    /* swap */
    void swap(path& other) noexcept { pathname_.swap(other.pathname_); }

    /* native format */
    const string_type& native() const noexcept { return pathname_; }
    const value_type* c_str() const noexcept { return pathname_.c_str(); }
    operator string_type() const { return pathname_; }

    ::std::string string() const { return pathname_; }
    ::std::string generic_string() const { return pathname_; }

    template<typename CharT>
    basic_string<CharT> string() const {
        basic_string<CharT> converted;
        if (!detail::path_utf8_to_stream(pathname_, converted))
            detail::path_encoding_failure();
        return converted;
    }

    ::std::wstring wstring() const { return string<wchar_t>(); }
    ::std::u16string u16string() const { return string<char16_t>(); }
    ::std::u32string u32string() const { return string<char32_t>(); }
#if defined(__cpp_char8_t)
    ::std::u8string u8string() const { return string<char8_t>(); }
#else
    string_type u8string() const { return pathname_; }
#endif

    template<typename CharT>
    basic_string<CharT> generic_string() const {
        return string<CharT>();
    }

    ::std::wstring generic_wstring() const { return wstring(); }
    ::std::u16string generic_u16string() const { return u16string(); }
    ::std::u32string generic_u32string() const { return u32string(); }
#if defined(__cpp_char8_t)
    ::std::u8string generic_u8string() const { return u8string(); }
#else
    string_type generic_u8string() const { return u8string(); }
#endif

    /* compare */
    int compare(const path& p) const noexcept {
        return compare_pathnames(pathname_.data(), pathname_.size(),
                                 p.pathname_.data(), p.pathname_.size());
    }

    /* The source overloads compare the path's native byte sequence directly;
     * constructing a temporary path is unnecessary and, more importantly,
     * would make the pointer form ambiguous with the path conversion
     * constructor for generic callers. */
    int compare(const string_type& source) const noexcept {
        return compare_pathnames(pathname_.data(), pathname_.size(),
                                 source.data(), source.size());
    }

    int compare(const value_type* source) const noexcept {
        size_t length = 0u;
        while (source[length] != '\0') ++length;
        return compare_pathnames(pathname_.data(), pathname_.size(),
                                 source, length);
    }

    /* decomposition */
    path root_name() const {
        const size_t length = root_name_length();
        return length != 0u ? path(pathname_.substr(0u, length)) : path();
    }

    path root_directory() const {
        const size_t root_name = root_name_length();
        if (root_name != 0u) {
            if (pathname_.size() > root_name &&
                pathname_[root_name] == '/') return path("/");
            return path();
        }
        if (!pathname_.empty() && pathname_[0] == '/') {
            return path("/");
        }
        return path();
    }

    path root_path() const {
        const path name = root_name();
        return name.empty() ? root_directory() : name / root_directory();
    }

    path relative_path() const {
        size_t cursor = root_name_length();
        while (cursor < pathname_.size() && pathname_[cursor] == '/')
            ++cursor;
        return cursor == pathname_.size()
            ? path() : path(pathname_.substr(cursor));
    }

    path parent_path() const {
        const size_t root_name = root_name_length();
        size_t root_end = root_name;
        while (root_end < pathname_.size() && pathname_[root_end] == '/')
            ++root_end;
        if (root_end == pathname_.size()) return *this;
        size_t pos = pathname_.rfind('/');
        if (pos == string_type::npos) return path();
        if (pos < root_end) {
            return root_name != 0u
                ? path(pathname_.substr(0u, root_end)) : path("/");
        }
        return path(pathname_.substr(0, pos));
    }

    path filename() const {
        size_t pos = pathname_.rfind('/');
        if (pos == string_type::npos) return *this;
        return path(pathname_.substr(pos + 1));
    }

    path stem() const {
        string_type fn = filename().pathname_;
        size_t pos = fn.rfind('.');
        if (pos == string_type::npos || pos == 0) return path(fn);
        return path(fn.substr(0, pos));
    }

    path extension() const {
        string_type fn = filename().pathname_;
        size_t pos = fn.rfind('.');
        if (pos == string_type::npos || pos == 0) return path();
        return path(fn.substr(pos));
    }

    path lexically_normal() const {
        if (pathname_.empty()) return path();

        vector<string_type> raw;
        bool absolute = false;
        bool double_slash_root_name = false;
        bool has_root_directory = false;
        bool trailing_separator = false;
        split_raw_components(pathname_, raw, absolute,
                             double_slash_root_name, has_root_directory,
                             trailing_separator);

        vector<string_type> normalized;
        for (size_t index = 0; index < raw.size(); ++index) {
            const string_type& component = raw[index];
            const bool last = index + 1u == raw.size();
            if (component == ".") {
                if (last) trailing_separator = true;
                continue;
            }
            if (component == "..") {
                if (!normalized.empty() && normalized.back() != "..") {
                    normalized.pop_back();
                    trailing_separator = !normalized.empty() &&
                                         normalized.back() != "..";
                } else if (!absolute) {
                    normalized.push_back(component);
                    trailing_separator = false;
                }
                continue;
            }
            normalized.push_back(component);
            trailing_separator = false;
        }
        return compose_components(absolute, double_slash_root_name,
                                 has_root_directory, normalized,
                                 trailing_separator);
    }

    path lexically_relative(const path& base) const {
        if (root_name() != base.root_name() ||
            is_absolute() != base.is_absolute() ||
            (!has_root_directory() && base.has_root_directory())) {
            return path();
        }

        iterator target = begin();
        iterator target_end = end();
        iterator base_component = base.begin();
        iterator base_end = base.end();
        while (target != target_end && base_component != base_end &&
               *target == *base_component) {
            ++target;
            ++base_component;
        }

        if (target == target_end && base_component == base_end)
            return path(".");

        ptrdiff_t parent_count = 0;
        for (iterator current = base_component; current != base_end; ++current) {
            const path component = *current;
            if (component == path("..")) {
                --parent_count;
            } else if (!component.empty() && component != path(".")) {
                ++parent_count;
            }
        }
        if (parent_count < 0) return path();

        if (parent_count == 0 &&
            (target == target_end || (*target).empty())) {
            return path(".");
        }

        path relative;
        while (parent_count > 0) {
            relative /= path("..");
            --parent_count;
        }
        for (; target != target_end; ++target) relative /= *target;
        return relative;
    }

    path lexically_proximate(const path& base) const {
        const path relative = lexically_relative(base);
        return relative.empty() ? *this : relative;
    }

    /* query */
    bool empty() const noexcept { return pathname_.empty(); }

    bool has_root_name() const { return !root_name().empty(); }
    bool has_root_directory() const { return !root_directory().empty(); }
    bool has_root_path() const { return has_root_name() || has_root_directory(); }
    bool has_relative_path() const { return !relative_path().empty(); }
    bool has_parent_path() const { return !parent_path().empty(); }
    bool has_filename() const { return !filename().empty(); }
    bool has_stem() const { return !stem().empty(); }
    bool has_extension() const { return !extension().empty(); }

    bool is_absolute() const {
        return has_root_name() || has_root_directory();
    }
    bool is_relative() const { return !is_absolute(); }

    /* replace */
    path& replace_filename(const path& replacement) {
        *this = parent_path() / replacement;
        return *this;
    }

    path& replace_extension(const path& replacement = path()) {
        const path parent = parent_path();
        string_type filename_text = filename().pathname_;
        const size_t extension_position = filename_text.rfind('.');
        if (extension_position != string_type::npos &&
            extension_position != 0u) {
            filename_text.erase(extension_position);
        }
        pathname_ = parent.empty()
            ? filename_text
            : (parent / path(filename_text)).pathname_;
        if (!replacement.empty()) {
            if (replacement.pathname_[0] != '.') {
                pathname_ += '.';
            }
            pathname_ += replacement.pathname_;
        }
        return *this;
    }

    /* The first component is the implementation-defined `//` root-name when
     * present; otherwise the first root separator is its own component.
     * Later separators are delimiters, including repeated and trailing ones. */
    class iterator {
        friend class path;
        const path* p_;
        size_t pos_;
        size_t end_;

        static size_t skip_separators(const path* value, size_t position,
                                      size_t limit) noexcept {
            while (position < limit && value->pathname_[position] == '/') {
                ++position;
            }
            return position;
        }

        static size_t first_component(const path* value, size_t position,
                                      size_t limit) noexcept {
            if (position == 0 && value->root_name_length() != 0u)
                return 0u;
            if (position == 0 && limit != 0 &&
                value->pathname_[0] == '/') {
                return 0; /* root-directory component */
            }
            return skip_separators(value, position, limit);
        }

        static bool has_trailing_empty_element(const path* value,
                                               size_t limit) noexcept {
            return value && limit != 0 && value->pathname_[limit - 1u] == '/' &&
                   value->pathname_.find_first_not_of('/') != string_type::npos;
        }

    public:
        using iterator_category = bidirectional_iterator_tag;
        using value_type = path;
        using difference_type = ptrdiff_t;
        using pointer = const path*;
        using reference = const path&;

        iterator() : p_(nullptr), pos_(0), end_(0) {}
        iterator(const path* p, size_t pos, size_t end) : p_(p), pos_(pos), end_(end) {}

        path operator*() const {
            if (!p_ || pos_ >= end_) return path();
            const size_t root_name = p_->root_name_length();
            if (pos_ == 0u && root_name != 0u)
                return path(p_->pathname_.substr(0u, root_name));
            if (root_name != 0u && pos_ == root_name &&
                p_->pathname_[pos_] == '/') return path("/");
            if (pos_ == 0 && p_->pathname_[0] == '/') return path("/");
            size_t next = p_->pathname_.find('/', pos_);
            if (next == string_type::npos) next = end_;
            return path(p_->pathname_.substr(pos_, next - pos_));
        }

        iterator& operator++() {
            if (!p_) return *this;
            if (pos_ == end_ + 1u) {
                pos_ = end_;
                return *this;
            }
            if (pos_ >= end_) return *this;
            const size_t root_name = p_->root_name_length();
            if (pos_ == 0u && root_name != 0u) {
                /* The root-name is followed by a name, not a separator, so the next
                 * element starts after any separators that follow it. */
                pos_ = root_name < end_
                    ? skip_separators(p_, root_name, end_) : end_;
                return *this;
            }
            size_t next = p_->pathname_.find('/', pos_);
            if (next == string_type::npos) {
                pos_ = end_;
            } else {
                pos_ = skip_separators(p_, next, end_);
                if (pos_ == end_ &&
                    has_trailing_empty_element(p_, end_)) {
                    ++pos_;
                }
            }
            return *this;
        }

        iterator operator++(int) {
            iterator previous(*this);
            ++(*this);
            return previous;
        }

        iterator& operator--() {
            if (!p_ || pos_ == 0) return *this;

            if (pos_ == end_ && has_trailing_empty_element(p_, end_)) {
                ++pos_;
                return *this;
            }

            /* Find the component immediately before the current start, while
             * keeping a root-name or root-directory indivisible. */
            const size_t root_name = p_->root_name_length();
            if (root_name != 0u && pos_ == root_name) {
                pos_ = 0u;
                return *this;
            }
            size_t cursor = pos_ >= end_ ? end_ : pos_;
            while (cursor > 0u && p_->pathname_[cursor - 1u] == '/')
                --cursor;
            while (cursor > 0u && p_->pathname_[cursor - 1u] != '/')
                --cursor;
            if (root_name != 0u && cursor < root_name) {
                pos_ = 0u;
                return *this;
            }
            if (root_name == 0u && !p_->pathname_.empty() &&
                p_->pathname_[0] == '/' && cursor == 0u) {
                pos_ = 0u;
                return *this;
            }
            pos_ = cursor;
            return *this;
        }

        iterator operator--(int) {
            iterator previous(*this);
            --(*this);
            return previous;
        }

        bool operator==(const iterator& other) const {
            return p_ == other.p_ && pos_ == other.pos_ && end_ == other.end_;
        }
        bool operator!=(const iterator& other) const { return !(*this == other); }
    };

    iterator begin() const {
        const size_t end = pathname_.size();
        return iterator(this, iterator::first_component(this, 0, end), end);
    }
    iterator end() const { return iterator(this, pathname_.size(), pathname_.size()); }
};

/* path演算子 */
inline path operator/(const path& lhs, const path& rhs) {
    path result = lhs;
    result /= rhs;
    return result;
}

inline bool operator==(const path& lhs, const path& rhs) noexcept {
    return lhs.compare(rhs) == 0;
}

inline bool operator!=(const path& lhs, const path& rhs) noexcept {
    return !(lhs == rhs);
}

inline bool operator<(const path& lhs, const path& rhs) noexcept {
    return lhs.compare(rhs) < 0;
}

inline bool operator<=(const path& lhs, const path& rhs) noexcept {
    return !(rhs < lhs);
}

inline bool operator>(const path& lhs, const path& rhs) noexcept {
    return rhs < lhs;
}

inline bool operator>=(const path& lhs, const path& rhs) noexcept {
    return !(lhs < rhs);
}

#if __cplusplus >= 202002L
inline std::strong_ordering operator<=>(const path& lhs,
                                        const path& rhs) noexcept {
    const int result = lhs.compare(rhs);
    if (result < 0) return std::strong_ordering::less;
    if (result > 0) return std::strong_ordering::greater;
    return std::strong_ordering::equal;
}
#endif

inline void swap(path& lhs, path& rhs) noexcept {
    lhs.swap(rhs);
}

namespace detail {

static constexpr size_t path_stream_max_units = 4096u;

inline bool path_utf8_continuation(unsigned char value) noexcept {
    return (value & 0xc0u) == 0x80u;
}

inline bool path_utf8_valid(const ::std::string& value) noexcept {
    size_t index = 0u;
    while (index < value.size()) {
        const unsigned char first = static_cast<unsigned char>(value[index++]);
        unsigned long code_point = 0u;
        size_t continuation_count = 0u;
        unsigned long minimum = 0u;
        if (first == 0u) return false;
        if (first <= 0x7fu) {
            code_point = first;
        } else if (first >= 0xc2u && first <= 0xdfu) {
            code_point = first & 0x1fu;
            continuation_count = 1u;
            minimum = 0x80u;
        } else if (first >= 0xe0u && first <= 0xefu) {
            code_point = first & 0x0fu;
            continuation_count = 2u;
            minimum = 0x800u;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            code_point = first & 0x07u;
            continuation_count = 3u;
            minimum = 0x10000u;
        } else {
            return false;
        }
        if (index + continuation_count > value.size()) return false;
        for (size_t count = 0u; count < continuation_count; ++count) {
            const unsigned char next = static_cast<unsigned char>(value[index++]);
            if (!path_utf8_continuation(next)) return false;
            code_point = (code_point << 6u) | (next & 0x3fu);
        }
        if (code_point < minimum || code_point > 0x10ffffu ||
            (code_point >= 0xd800u && code_point <= 0xdfffu)) return false;
    }
    return true;
}

template<typename CharT>
inline bool path_utf8_to_stream(const ::std::string& native,
                               basic_string<CharT>& output) {
    output.clear();
    if (sizeof(CharT) == 1u) {
        if (native.size() > path_stream_max_units || !path_utf8_valid(native))
            return false;
        for (size_t index = 0u; index < native.size(); ++index)
            output.push_back(static_cast<CharT>(
                static_cast<unsigned char>(native[index])));
        return output.size() == native.size();
    }

    size_t index = 0u;
    while (index < native.size()) {
        const unsigned char first = static_cast<unsigned char>(native[index++]);
        unsigned long code_point = 0u;
        size_t continuation_count = 0u;
        unsigned long minimum = 0u;
        if (first <= 0x7fu) {
            code_point = first;
        } else if (first >= 0xc2u && first <= 0xdfu) {
            code_point = first & 0x1fu;
            continuation_count = 1u;
            minimum = 0x80u;
        } else if (first >= 0xe0u && first <= 0xefu) {
            code_point = first & 0x0fu;
            continuation_count = 2u;
            minimum = 0x800u;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            code_point = first & 0x07u;
            continuation_count = 3u;
            minimum = 0x10000u;
        } else {
            return false;
        }
        if (index + continuation_count > native.size()) return false;
        for (size_t count = 0u; count < continuation_count; ++count) {
            const unsigned char next = static_cast<unsigned char>(native[index++]);
            if (!path_utf8_continuation(next)) return false;
            code_point = (code_point << 6u) | (next & 0x3fu);
        }
        if (code_point < minimum || code_point > 0x10ffffu ||
            (code_point >= 0xd800u && code_point <= 0xdfffu) ||
            code_point == 0u) return false;

        if (sizeof(CharT) == 2u && code_point > 0xffffu) {
            if (output.size() + 2u > path_stream_max_units) return false;
            const unsigned long adjusted = code_point - 0x10000u;
            output.push_back(static_cast<CharT>(0xd800u + (adjusted >> 10u)));
            output.push_back(static_cast<CharT>(0xdc00u + (adjusted & 0x3ffu)));
        } else {
            if (output.size() == path_stream_max_units) return false;
            output.push_back(static_cast<CharT>(code_point));
        }
    }
    return true;
}

template<typename CharT, typename Traits, typename Allocator>
inline bool path_stream_to_utf8(
    const basic_string<CharT, Traits, Allocator>& input,
    ::std::string& native) {
    native.clear();
    if (input.size() > path_stream_max_units) return false;
    if (sizeof(CharT) == 1u) {
        for (size_t index = 0u; index < input.size(); ++index)
            native.push_back(static_cast<char>(
                static_cast<unsigned char>(input[index])));
        if (!path_utf8_valid(native)) {
            native.clear();
            return false;
        }
        return true;
    }
    size_t index = 0u;
    while (index < input.size()) {
        unsigned long code_point = static_cast<unsigned long>(
            static_cast<unsigned long long>(input[index++]));
        if (sizeof(CharT) == 2u) {
            if (code_point >= 0xd800u && code_point <= 0xdbffu) {
                if (index == input.size()) return false;
                const unsigned long trail = static_cast<unsigned long>(
                    static_cast<unsigned long long>(input[index++]));
                if (trail < 0xdc00u || trail > 0xdfffu) return false;
                code_point = 0x10000u + ((code_point - 0xd800u) << 10u) +
                             (trail - 0xdc00u);
            } else if (code_point >= 0xdc00u && code_point <= 0xdfffu) {
                return false;
            }
        }
        if (sizeof(CharT) >= 4u &&
            (code_point > 0x10ffffu ||
             (code_point >= 0xd800u && code_point <= 0xdfffu))) return false;
        if (code_point == 0u) return false;
        if (code_point <= 0x7fu) {
            native.push_back(static_cast<char>(code_point));
        } else if (code_point <= 0x7ffu) {
            native.push_back(static_cast<char>(0xc0u | (code_point >> 6u)));
            native.push_back(static_cast<char>(0x80u | (code_point & 0x3fu)));
        } else if (code_point <= 0xffffu) {
            native.push_back(static_cast<char>(0xe0u | (code_point >> 12u)));
            native.push_back(static_cast<char>(0x80u | ((code_point >> 6u) & 0x3fu)));
            native.push_back(static_cast<char>(0x80u | (code_point & 0x3fu)));
        } else {
            native.push_back(static_cast<char>(0xf0u | (code_point >> 18u)));
            native.push_back(static_cast<char>(0x80u | ((code_point >> 12u) & 0x3fu)));
            native.push_back(static_cast<char>(0x80u | ((code_point >> 6u) & 0x3fu)));
            native.push_back(static_cast<char>(0x80u | (code_point & 0x3fu)));
        }
        if (native.size() > path_stream_max_units) return false;
    }
    return true;
}

template<typename InputIt>
inline bool path_range_to_utf8(InputIt first, InputIt last,
                               ::std::string& native) {
    using source_type = typename ::std::iterator_traits<InputIt>::value_type;
    using character_type = ::std::remove_cv_t<source_type>;
    basic_string<character_type> source;
    for (; first != last; ++first) {
        if (source.size() == path_stream_max_units) return false;
        source.push_back(static_cast<character_type>(*first));
    }
    return path_stream_to_utf8(source, native);
}

template<typename CharT>
inline bool path_pointer_to_utf8(const CharT* source,
                                 ::std::string& native) {
    if (!source) return false;
    using character_type = ::std::remove_cv_t<CharT>;
    basic_string<character_type> value;
    while (*source != static_cast<CharT>(0)) {
        if (value.size() == path_stream_max_units) return false;
        value.push_back(static_cast<character_type>(*source));
        ++source;
    }
    return path_stream_to_utf8(value, native);
}

} /* namespace detail */

/* The standard filesystem stream operators use the same quoted token
 * contract as <iomanip>.  Native paths are UTF-8, so each stream character
 * type receives a validated conversion.  Both directions stage privately;
 * malformed UTF-8/UTF-16/UTF-32 never partially mutates the path or output. */
template<typename CharT, typename Traits>
inline basic_ostream<CharT, Traits>&
operator<<(basic_ostream<CharT, Traits>& output, const path& value) {
    basic_string<CharT> candidate;
    if (!detail::path_utf8_to_stream(value.native(), candidate)) {
        output.setstate(ios_base::failbit);
        return output;
    }
    return output << ::std::quoted(candidate.c_str());
}

template<typename CharT, typename Traits>
inline basic_istream<CharT, Traits>&
operator>>(basic_istream<CharT, Traits>& input, path& value) {
    basic_string<CharT> candidate;
    input >> ::std::quoted(candidate);
    if (!input.fail()) {
        ::std::string native;
        if (!detail::path_stream_to_utf8(candidate, native)) {
            input.setstate(ios_base::failbit);
            return input;
        }
        value = path(native);
    }
    return input;
}

/* ═══════════════════════════════════════════════════════════════
 * filesystem_error
 * ═══════════════════════════════════════════════════════════════*/

class filesystem_error : public system_error {
    path path1_;
    path path2_;

    static ::std::string diagnostic(const ::std::string& operation,
                                    const path* first,
                                    const path* second) {
        ::std::string result = operation;
        if (first) {
            result += " [";
            result += first->string();
            result += "]";
        }
        if (second) {
            result += " [";
            result += second->string();
            result += "]";
        }
        return result;
    }

public:
    filesystem_error(const ::std::string& what_arg, error_code ec)
        : system_error(ec, what_arg) {}

    filesystem_error(const ::std::string& what_arg, const path& p1,
                     error_code ec)
        : system_error(ec, diagnostic(what_arg, &p1, nullptr)), path1_(p1) {}

    filesystem_error(const ::std::string& what_arg, const path& p1,
                     const path& p2, error_code ec)
        : system_error(ec, diagnostic(what_arg, &p1, &p2)), path1_(p1),
          path2_(p2) {}

    const path& path1() const noexcept { return path1_; }
    const path& path2() const noexcept { return path2_; }
};

namespace detail {

/* The hosted and target file providers share the small open/read/write
 * carrier used by filebuf.  Keep the constants private to filesystem rather
 * than leaking POSIX headers through this freestanding public header. */
static constexpr int copy_open_read = 0x01;
static constexpr int copy_open_write = 0x02;
static constexpr int copy_open_create = 0x04;
static constexpr int copy_open_exclusive = 0x08;
static constexpr int copy_open_trunc = 0x10;
static constexpr int copy_open_nonblock = 0x0040;

struct stat_record {
    unsigned long st_dev;
    unsigned long st_ino;
    unsigned int st_mode;
    unsigned int st_nlink;
    unsigned int st_uid;
    unsigned int st_gid;
    unsigned long st_rdev;
    long st_size;
    long st_blksize;
    long st_blocks;
    long st_atime;
    long st_mtime;
    long st_ctime;
};

/* Preserve provider errno details while retaining a portable fallback. */
inline errc filesystem_error_from_errno() noexcept {
    switch (errno) {
        case EPERM: return errc::operation_not_permitted;
        case ENOENT: return errc::no_such_file_or_directory;
        case EINTR: return errc::interrupted;
        case EIO: return errc::io_error;
        case EBADF: return errc::bad_file_descriptor;
        case EAGAIN: return errc::resource_unavailable_try_again;
        case ENOMEM: return errc::not_enough_memory;
        case ENOTDIR: return errc::not_a_directory;
        case EBUSY: return errc::device_or_resource_busy;
        case EEXIST: return errc::file_exists;
        case EXDEV: return errc::cross_device_link;
        case EISDIR: return errc::is_a_directory;
        case EACCES: return errc::permission_denied;
        case EMFILE: return errc::too_many_files_open;
        case ENFILE: return errc::too_many_files_open_in_system;
        case EFBIG: return errc::file_too_large;
        case EROFS: return errc::read_only_file_system;
        case ENOSPC: return errc::no_space_on_device;
        case EMLINK: return errc::too_many_links;
        case ENAMETOOLONG: return errc::filename_too_long;
        case ENOSYS: return errc::function_not_supported;
        case ENOTEMPTY: return errc::directory_not_empty;
        case ELOOP: return errc::too_many_symbolic_link_levels;
        case EOVERFLOW: return errc::value_too_large;
        case EINVAL: return errc::invalid_argument;
        default: return errc::io_error;
    }
}

[[noreturn]] inline void filesystem_failure(const char* operation,
                                            error_code ec) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    throw filesystem_error(::std::string(operation), ec);
#else
    (void)operation;
    (void)ec;
    __builtin_trap();
#endif
}

[[noreturn]] inline void filesystem_failure(const char* operation,
                                            const path& p, error_code ec) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    throw filesystem_error(::std::string(operation), p, ec);
#else
    (void)operation;
    (void)p;
    (void)ec;
    __builtin_trap();
#endif
}

[[noreturn]] inline void filesystem_failure(const char* operation,
                                            const path& p1, const path& p2,
                                            error_code ec) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    throw filesystem_error(::std::string(operation), p1, p2, ec);
#else
    (void)operation;
    (void)p1;
    (void)p2;
    (void)ec;
    __builtin_trap();
#endif
}

[[noreturn]] inline void path_encoding_failure() {
    filesystem_failure(
        "path encoding", make_error_code(errc::illegal_byte_sequence));
}

} /* namespace detail */

/* ═══════════════════════════════════════════════════════════════
 * file_status
 * ═══════════════════════════════════════════════════════════════*/

class file_status {
    file_type type_;
    perms permissions_;

public:
    file_status() noexcept : type_(file_type::none), permissions_(perms::unknown) {}
    explicit file_status(file_type ft, perms prms = perms::unknown) noexcept
        : type_(ft), permissions_(prms) {}

    file_type type() const noexcept { return type_; }
    void type(file_type ft) noexcept { type_ = ft; }

    perms permissions() const noexcept { return permissions_; }
    void permissions(perms prms) noexcept { permissions_ = prms; }
};

namespace detail {

inline file_type file_type_from_mode(unsigned int mode) noexcept {
    switch (mode & 0170000u) {
        case 0040000u: return file_type::directory;
        case 0100000u: return file_type::regular;
        case 0120000u: return file_type::symlink;
        case 0060000u: return file_type::block;
        case 0020000u: return file_type::character;
        case 0010000u: return file_type::fifo;
        case 0140000u: return file_type::socket;
        default: return file_type::unknown;
    }
}

inline file_status query_path_status(const path& p, stat_record& metadata,
                                     error_code& ec) noexcept {
    ec.clear();
    metadata = {};
    if (rin_stat(p.c_str(), &metadata) != 0) {
        const errc failure = filesystem_error_from_errno();
        const file_type type =
            failure == errc::no_such_file_or_directory ||
                    failure == errc::not_a_directory
                ? file_type::not_found : file_type::none;
        ec = make_error_code(failure);
        return file_status(type);
    }
    if (metadata.st_size < 0) {
        ec = make_error_code(errc::io_error);
        return file_status(file_type::none);
    }
    return file_status(file_type_from_mode(metadata.st_mode),
                       static_cast<perms>(metadata.st_mode & 0777u));
}

} /* namespace detail */

/* ═══════════════════════════════════════════════════════════════
 * directory_entry
 * ═══════════════════════════════════════════════════════════════*/

class directory_entry {
    friend class directory_iterator;
public:
    using path_type = class path;

private:
    path_type path_;
    file_status status_;
    mutable bool status_valid_;
    mutable bool metadata_valid_;
    mutable file_status symlink_status_;
    mutable bool symlink_status_valid_;
    uintmax_t file_size_;
    uintmax_t hard_link_count_;
    file_time_type last_write_time_;

public:
    directory_entry() noexcept
        : path_(), status_(), status_valid_(false), metadata_valid_(false),
          symlink_status_(),
          symlink_status_valid_(false),
          file_size_(0), hard_link_count_(0),
          last_write_time_(file_time_type::min()) {}
    directory_entry(const directory_entry&) = default;
    directory_entry(directory_entry&&) noexcept = default;

    explicit directory_entry(const path_type& p)
        : path_(p), status_(), status_valid_(false), metadata_valid_(false),
          symlink_status_(),
          symlink_status_valid_(false),
          file_size_(0), hard_link_count_(0), last_write_time_() {
        refresh();
    }

    directory_entry(const path_type& p, error_code& ec)
        : path_(p), status_(), status_valid_(false), metadata_valid_(false),
          symlink_status_(),
          symlink_status_valid_(false),
          file_size_(0), hard_link_count_(0), last_write_time_() {
        refresh(ec);
        if (ec) path_.clear();
    }

    directory_entry& operator=(const directory_entry&) = default;
    directory_entry& operator=(directory_entry&&) noexcept = default;

    void assign(const path_type& p) {
        path_ = p;
        refresh();
    }

    void assign(const path_type& p, error_code& ec) {
        path_ = p;
        refresh(ec);
    }

    void replace_filename(const path_type& p) {
        path_.replace_filename(p);
        refresh();
    }

    void replace_filename(const path_type& p, error_code& ec) {
        path_.replace_filename(p);
        refresh(ec);
    }

    void refresh(error_code& ec) noexcept {
        ec.clear();
        status_valid_ = false;
        metadata_valid_ = false;
        symlink_status_valid_ = false;
        /* stat を呼んで情報を更新する。失敗時は stale cache を
         * 公開せず、解決不能なら not_found、それ以外は none に閉じる。 */
        detail::stat_record st = {};
        status_ = detail::query_path_status(path_, st, ec);
        if (ec) {
            file_size_ = 0;
            hard_link_count_ = 0;
            last_write_time_ = file_time_type::min();
            return;
        }
        volatile detail::stat_record* stat_view = &st;
        file_size_ = static_cast<uintmax_t>(stat_view->st_size);
        hard_link_count_ = static_cast<uintmax_t>(stat_view->st_nlink);
        last_write_time_ = file_time_type(::std::chrono::duration_cast<
            file_time_type::duration>(::std::chrono::seconds(
                stat_view->st_mtime)));
        status_valid_ = true;
        metadata_valid_ = true;
    }

    void refresh() {
        error_code ec;
        refresh(ec);
        if (ec) {
            detail::filesystem_failure("directory_entry::refresh", path_, ec);
        }
    }

    const path_type& path() const noexcept { return path_; }
    operator const path_type&() const noexcept { return path_; }

    bool exists() const {
        const file_type type = status().type();
        return type != file_type::not_found && type != file_type::none &&
               type != file_type::unknown;
    }
    bool exists(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() != file_type::not_found &&
               value.type() != file_type::none &&
               value.type() != file_type::unknown;
    }
    bool is_regular_file() const {
        return status().type() == file_type::regular;
    }
    bool is_regular_file(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() == file_type::regular;
    }
    bool is_directory() const {
        return status().type() == file_type::directory;
    }
    bool is_directory(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() == file_type::directory;
    }
    file_status symlink_status(error_code& ec) const noexcept {
        ec.clear();
        if (symlink_status_valid_) return symlink_status_;
        detail::stat_record st = {};
        const int result = rin_lstat(path_.c_str(), &st);
        volatile detail::stat_record* view = &st;
        if (result != 0 || view->st_size < 0) {
            errc failure = errc::io_error;
            file_type failure_type = file_type::none;
            if (result != 0) {
                failure = detail::filesystem_error_from_errno();
                if (failure == errc::no_such_file_or_directory ||
                    failure == errc::not_a_directory) {
                    failure_type = file_type::not_found;
                }
            }
            symlink_status_ = file_status(failure_type);
            symlink_status_valid_ = false;
            ec = make_error_code(failure);
            return symlink_status_;
        }
        const unsigned int mode = view->st_mode & 0170000;
        file_type type = file_type::unknown;
        if (mode == 0040000) type = file_type::directory;
        else if (mode == 0100000) type = file_type::regular;
        else if (mode == 0120000) type = file_type::symlink;
        else if (mode == 0060000) type = file_type::block;
        else if (mode == 0020000) type = file_type::character;
        else if (mode == 0010000) type = file_type::fifo;
        else if (mode == 0140000) type = file_type::socket;
        symlink_status_ = file_status(type,
                                      static_cast<perms>(view->st_mode & 0777));
        symlink_status_valid_ = true;
        return symlink_status_;
    }

    file_status symlink_status() const {
        error_code ec;
        const file_status result = symlink_status(ec);
        if (result.type() == file_type::none)
            detail::filesystem_failure("directory_entry::symlink_status",
                                       path_, ec);
        return result;
    }

    bool is_symlink(error_code& ec) const noexcept {
        return symlink_status(ec).type() == file_type::symlink;
    }

    bool is_symlink() const {
        return symlink_status().type() == file_type::symlink;
    }
    bool is_block_file() const {
        return status().type() == file_type::block;
    }
    bool is_block_file(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() == file_type::block;
    }
    bool is_character_file() const {
        return status().type() == file_type::character;
    }
    bool is_character_file(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() == file_type::character;
    }
    bool is_fifo() const { return status().type() == file_type::fifo; }
    bool is_fifo(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() == file_type::fifo;
    }
    bool is_socket() const { return status().type() == file_type::socket; }
    bool is_socket(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() == file_type::socket;
    }
    bool is_other() const {
        const file_type type = status().type();
        return type != file_type::not_found && type != file_type::none &&
               type != file_type::unknown && type != file_type::regular &&
               type != file_type::directory && type != file_type::symlink;
    }
    bool is_other(error_code& ec) const noexcept {
        const file_status value = status(ec);
        return !ec && value.type() != file_type::not_found &&
               value.type() != file_type::none &&
               value.type() != file_type::unknown &&
               value.type() != file_type::regular &&
               value.type() != file_type::directory &&
               value.type() != file_type::symlink;
    }

    uintmax_t file_size() const {
        error_code ec;
        const uintmax_t result = file_size(ec);
        if (ec) detail::filesystem_failure("directory_entry::file_size",
                                           path_, ec);
        return result;
    }
    uintmax_t file_size(error_code& ec) const noexcept {
        ec.clear();
        const file_status current_status = status(ec);
        if (ec) return static_cast<uintmax_t>(-1);
        if (current_status.type() != file_type::regular) {
            ec = make_error_code(current_status.type() == file_type::directory
                                     ? errc::is_a_directory : errc::io_error);
            return static_cast<uintmax_t>(-1);
        }
        if (!metadata_valid_) {
            const_cast<directory_entry*>(this)->refresh(ec);
            if (ec) return static_cast<uintmax_t>(-1);
            if (status_.type() != file_type::regular) {
                ec = make_error_code(status_.type() == file_type::directory
                                         ? errc::is_a_directory
                                         : errc::io_error);
                return static_cast<uintmax_t>(-1);
            }
        }
        return file_size_;
    }
    uintmax_t hard_link_count() const {
        error_code ec;
        const uintmax_t result = hard_link_count(ec);
        if (ec) detail::filesystem_failure("directory_entry::hard_link_count",
                                           path_, ec);
        return result;
    }
    uintmax_t hard_link_count(error_code& ec) const noexcept {
        ec.clear();
        if (!metadata_valid_) {
            const_cast<directory_entry*>(this)->refresh(ec);
            if (ec) return static_cast<uintmax_t>(-1);
        }
        const file_type type = status_.type();
        if (type == file_type::not_found || type == file_type::none) {
            ec = make_error_code(errc::io_error);
            return static_cast<uintmax_t>(-1);
        }
        return hard_link_count_;
    }
    file_time_type last_write_time() const {
        error_code ec;
        const file_time_type result = last_write_time(ec);
        if (ec) detail::filesystem_failure(
            "directory_entry::last_write_time", path_, ec);
        return result;
    }
    file_time_type last_write_time(error_code& ec) const noexcept {
        ec.clear();
        if (!metadata_valid_) {
            const_cast<directory_entry*>(this)->refresh(ec);
            if (ec) return file_time_type::min();
        }
        const file_type type = status_.type();
        if (type == file_type::not_found || type == file_type::none) {
            ec = make_error_code(errc::io_error);
            return file_time_type::min();
        }
        return last_write_time_;
    }
    file_status status() const {
        error_code ec;
        const file_status value = status(ec);
        if (value.type() == file_type::none)
            detail::filesystem_failure("directory_entry::status", path_, ec);
        return value;
    }
    file_status status(error_code& ec) const noexcept {
        ec.clear();
        if (!status_valid_) {
            const_cast<directory_entry*>(this)->refresh(ec);
        }
        return status_;
    }

    template<class CharT, class Traits>
    friend basic_ostream<CharT, Traits>&
    operator<<(basic_ostream<CharT, Traits>& os,
               const directory_entry& entry) {
        return os << entry.path();
    }

    bool operator==(const directory_entry& rhs) const noexcept { return path_ == rhs.path_; }
    bool operator!=(const directory_entry& rhs) const noexcept { return path_ != rhs.path_; }
    bool operator<(const directory_entry& rhs) const noexcept { return path_ < rhs.path_; }
#if __cplusplus >= 202002L
    std::strong_ordering operator<=>(const directory_entry& rhs) const noexcept {
        return path_ <=> rhs.path_;
    }
#endif
};

/* ═══════════════════════════════════════════════════════════════
 * directory_iterator
 * ═══════════════════════════════════════════════════════════════*/

class directory_iterator {
    struct state {
        mutex lock;
        RinDir dir;
        path directory;
        directory_entry entry;
        directory_options options;
        bool at_end;
        size_t owners;
        size_t generation;

        state(RinDir opened_dir, const path& source,
              directory_options selected_options)
            : lock(), dir(opened_dir), directory(source),
              options(selected_options), at_end(false),
              owners(1), generation(0) {}

        ~state() {
            if (dir) rin_closedir(dir);
        }
    };

    state* state_;
    /* A postfix result owns the value observed before increment.  The
     * directory stream itself remains shared so copies still satisfy the
     * input-iterator single-pass rules, while this detached value keeps
     * operator++(int)'s returned iterator dereferenceable after the source
     * advances. */
    directory_entry snapshot_;
    bool snapshot_active_;
    size_t snapshot_generation_;
    /* Dereferencing an input iterator returns a reference, so returning the
     * shared state's mutable entry directly would let a concurrent increment
     * race with the caller's read.  Keep a per-iterator cache that is refreshed
     * under the state lock whenever the shared generation advances. */
    mutable directory_entry view_;
    mutable state* view_owner_;
    mutable size_t view_generation_;
    mutable bool view_valid_;

    static void state_lock(state* current) noexcept {
        current->lock.lock();
    }

    static void state_unlock(state* current) noexcept {
        current->lock.unlock();
    }

    void retain() noexcept {
        state* current = state_;
        if (!current) return;
        state_lock(current);
        ++current->owners;
        state_unlock(current);
    }

    void release() noexcept {
        state* current = state_;
        bool final_owner = false;
        state_ = nullptr;
        if (!current) return;
        state_lock(current);
        if (current->owners != 0u) {
            --current->owners;
            final_owner = current->owners == 0u;
        }
        state_unlock(current);
        if (final_owner) {
            current->~state();
            rin_free(current);
        }
    }

    static void set_io_error(error_code* ec) noexcept {
        if (ec) *ec = make_error_code(errc::io_error);
    }

    static void set_provider_error(error_code* ec) noexcept {
        if (ec) *ec = make_error_code(detail::filesystem_error_from_errno());
    }

    static void set_memory_error(error_code* ec) noexcept {
        if (ec) *ec = make_error_code(errc::not_enough_memory);
    }

    static bool permission_error(const error_code& ec) noexcept {
        return ec == make_error_code(errc::permission_denied) ||
               ec == make_error_code(errc::operation_not_permitted);
    }

    static bool entry_path_matches(const path& directory, const char* name,
                                   const path& candidate) noexcept {
        const char* directory_text = directory.c_str();
        const char* candidate_text = candidate.c_str();
        char last = '\0';
        while (*directory_text != '\0') {
            if (*candidate_text++ != *directory_text) return false;
            last = *directory_text++;
        }
        if (last != '\0' && last != '/' && *name != '\0' &&
            *name != '/') {
            if (*candidate_text++ != '/') return false;
        }
        while (*name != '\0') {
            if (*candidate_text++ != *name++) return false;
        }
        return *candidate_text == '\0';
    }

    /* RinDirEntry is a fixed ABI record, so a provider must terminate the
     * name inside that record.  Constructing a path before checking this
     * would let a malformed provider make the string reader walk past the
     * record.  Directory names cannot contain '/', and an empty name is not a
     * valid readdir result. */
    static bool entry_name_valid(const char* name) noexcept {
        if (!name) return false;
        for (size_t index = 0u;
             index < sizeof(((RinDirEntry*)0)->d_name); ++index) {
            const unsigned char value = (unsigned char)name[index];
            if (value == 0u) return index != 0u;
            if (value == (unsigned char)'/') return false;
        }
        return false;
    }

    /* Cache only type information supplied by readdir.  Size, link count and
     * timestamps are fetched by directory_entry observers when requested, so
     * cursor advancement does not issue one stat call per name. */
    static void publish_entry_metadata(directory_entry& entry,
                                        unsigned char directory_type) noexcept {
        file_type type = file_type::none;
        if (directory_type == 4u) type = file_type::directory;
        else if (directory_type == 8u) type = file_type::regular;
        else if (directory_type == 10u) type = file_type::symlink;
        else if (directory_type == 6u) type = file_type::block;
        else if (directory_type == 2u) type = file_type::character;
        else if (directory_type == 1u) type = file_type::fifo;
        else if (directory_type == 12u) type = file_type::socket;
        if (type == file_type::symlink) {
            entry.symlink_status_ = file_status(type);
            entry.symlink_status_valid_ = true;
        } else if (type != file_type::none) {
            const file_status cached(type);
            entry.status_ = cached;
            entry.status_valid_ = true;
            entry.symlink_status_ = cached;
            entry.symlink_status_valid_ = true;
        }
    }

    static void finish_locked(state* current, error_code* ec) noexcept {
        current->at_end = true;
        const int close_result = current->dir ? rin_closedir(current->dir) : 0;
        if (current->dir && close_result == 0) {
            current->dir = nullptr;
        } else if (current->dir && (!ec || !*ec)) {
            set_provider_error(ec);
        }
    }

    void finish(error_code* ec) noexcept {
        state* current = state_;
        if (!current) return;
        state_lock(current);
        finish_locked(current, ec);
        state_unlock(current);
    }

    static void advance_locked(state* current, error_code* ec) {
        /* Providers may only fill the name field; zero the ABI record so an
         * omitted d_type is deterministic and never becomes an uninitialized
         * metadata classification. */
        RinDirEntry de = {};
        int result = 0;
        if (current->at_end || !current->dir) return;

        while ((result = rin_readdir(current->dir, &de)) == 0) {
            if (!entry_name_valid(de.d_name)) {
                if (ec) *ec = make_error_code(errc::invalid_argument);
                finish_locked(current, ec);
                return;
            }
            /* "." と ".." をスキップ */
            if (de.d_name[0] == '.' &&
                (de.d_name[1] == '\0' ||
                 (de.d_name[1] == '.' && de.d_name[2] == '\0'))) {
                continue;
            }

            /* Construct the entry before publishing it.  In no-exception
             * builds basic_string reports allocation failure by retaining an
             * old/empty value, so validate the exact join rather than expose
             * an empty or truncated path as a successful directory entry. */
            const path entry_path = current->directory / de.d_name;
            if (!entry_path_matches(current->directory, de.d_name,
                                    entry_path)) {
                set_memory_error(ec);
                finish_locked(current, ec);
                return;
            }
            /* Publish the path and any type supplied by readdir.  Metadata
             * remains lazy until an observer needs it. */
            current->entry.path_ = entry_path;
            current->entry.status_ = file_status();
            current->entry.status_valid_ = false;
            current->entry.metadata_valid_ = false;
            current->entry.file_size_ = 0;
            current->entry.hard_link_count_ = 0;
            current->entry.last_write_time_ = file_time_type::min();
            current->entry.symlink_status_ = file_status();
            current->entry.symlink_status_valid_ = false;
            publish_entry_metadata(current->entry, de.d_type);
            if (current->entry.path() != entry_path) {
                set_memory_error(ec);
                finish_locked(current, ec);
                return;
            }
            ++current->generation;
            return;
        }

        if (result < 0) {
            set_provider_error(ec);
            /* POSIX providers report a directory permission failure through
             * the same readdir channel as other I/O errors.  The standard
             * skip_permission_denied option turns only that precise error
             * into a clean end iterator; close failures remain observable. */
            if (ec && permission_error(*ec) &&
                (static_cast<unsigned>(current->options) &
                 static_cast<unsigned>(directory_options::skip_permission_denied)) != 0u)
                ec->clear();
        }
        finish_locked(current, ec);
    }

    void advance(error_code* ec) {
        state* current = state_;
        if (ec) ec->clear();
        if (!current) return;

        /* Keep the entry selected by this increment paired with the
         * generation observed under the same lock.  The old implementation
         * unlocked after advance_locked() and refreshed view_ through
         * current_entry(), which allowed another shared iterator to advance
         * the stream in between and made this iterator skip the entry it had
         * just acquired.  Copying while the state is still locked preserves
         * the single-pass stream's exact generation without exposing the
         * provider's mutable entry to the caller. */
        state_lock(current);
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try {
            advance_locked(current, ec);
            if (!current->at_end && (!ec || !*ec)) {
                view_ = current->entry;
                view_owner_ = current;
                view_generation_ = current->generation;
                view_valid_ = true;
            } else {
                view_valid_ = false;
            }
        } catch (...) {
            state_unlock(current);
            set_memory_error(ec);
            finish(ec);
            throw;
        }
#else
        advance_locked(current, ec);
        if (!current->at_end && (!ec || !*ec)) {
            view_ = current->entry;
            if (view_.path() != current->entry.path()) {
                set_memory_error(ec);
                view_valid_ = false;
                finish_locked(current, ec);
            } else {
                view_owner_ = current;
                view_generation_ = current->generation;
                view_valid_ = true;
            }
        } else {
            view_valid_ = false;
        }
#endif
        state_unlock(current);
    }

    static bool state_at_end(state* current) noexcept {
        bool result;
        if (!current) return true;
        state_lock(current);
        result = current->at_end;
        state_unlock(current);
        return result;
    }

    static size_t state_generation(state* current) noexcept {
        size_t result = 0;
        if (!current) return result;
        state_lock(current);
        result = current->generation;
        state_unlock(current);
        return result;
    }

    const directory_entry& current_entry() const {
        state* current = state_;
        if (!current) {
            /* Dereferencing the end iterator is a precondition violation. */
            __builtin_trap();
        }
        state_lock(current);
        if (!view_valid_ || view_owner_ != current ||
            view_generation_ != current->generation) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
            try {
                view_ = current->entry;
            } catch (...) {
                state_unlock(current);
                throw;
            }
#else
            view_ = current->entry;
            /* In an exception-disabled build basic_string reports an
             * allocation failure by retaining its previous value.  Do not
             * turn that stale cache into a successful dereference after a
             * shared iterator advanced.  There is no error_code channel on
             * operator*(), so the only safe contract is the library's
             * explicit fail-stop boundary. */
            if (view_.path() != current->entry.path()) {
                view_valid_ = false;
                state_unlock(current);
                detail::filesystem_failure(
                    "directory_iterator::dereference", current->directory,
                    make_error_code(errc::not_enough_memory));
            }
#endif
            view_owner_ = current;
            view_generation_ = current->generation;
            view_valid_ = true;
        }
        state_unlock(current);
        return view_;
    }

    void initialize(const path& p, error_code* ec,
                    bool preserve_allocation_failure,
                    directory_options options) {
        if (ec) ec->clear();
        RinDir opened_dir = rin_opendir(p.c_str());
        if (!opened_dir) {
            set_provider_error(ec);
            if (ec && permission_error(*ec) &&
                (static_cast<unsigned>(options) &
                 static_cast<unsigned>(directory_options::skip_permission_denied)) != 0u)
                ec->clear();
            return;
        }
        void* storage = rin_malloc(sizeof(state));
        if (!storage) {
            rin_closedir(opened_dir);
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
            if (preserve_allocation_failure) throw bad_alloc();
#endif
            if (ec) *ec = make_error_code(errc::not_enough_memory);
            return;
        }
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try {
            state_ = new (storage) state(opened_dir, p, options);
        } catch (...) {
            rin_free(storage);
            rin_closedir(opened_dir);
            if (preserve_allocation_failure) throw;
            set_memory_error(ec);
            return;
        }
#else
        (void)preserve_allocation_failure;
        state_ = new (storage) state(opened_dir, p, options);
#endif
        if (state_->directory != p) {
            set_memory_error(ec);
            release();
            return;
        }
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        if (!preserve_allocation_failure) {
            try {
                advance(ec);
            } catch (...) {
                set_memory_error(ec);
                finish(ec);
            }
            return;
        }
#endif
        /* The throwing constructor must not leak the opened directory or
         * shared state when eager first-entry construction fails.  A failed
         * path append/stat can throw after state_ has been published; unwind
         * that owner before propagating the original exception. */
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try {
            advance(ec);
        } catch (...) {
            release();
            throw;
        }
#else
        advance(ec);
#endif
    }

public:
    using iterator_category = input_iterator_tag;
    using value_type = directory_entry;
    using difference_type = ptrdiff_t;
    using pointer = const directory_entry*;
    using reference = const directory_entry&;

    directory_iterator() noexcept
        : state_(nullptr), snapshot_(), snapshot_active_(false),
          snapshot_generation_(0), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {}

    explicit directory_iterator(const path& p)
        : state_(nullptr), snapshot_(), snapshot_active_(false),
          snapshot_generation_(0), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {
        error_code ec;
        initialize(p, &ec, true, directory_options::none);
        if (ec) detail::filesystem_failure("directory_iterator", p, ec);
    }

    directory_iterator(const path& p, directory_options options)
        : state_(nullptr), snapshot_(), snapshot_active_(false),
          snapshot_generation_(0), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {
        error_code ec;
        initialize(p, &ec, true, options);
        if (ec) detail::filesystem_failure("directory_iterator", p, ec);
    }

    directory_iterator(const path& p, error_code& ec) noexcept
        : state_(nullptr), snapshot_(), snapshot_active_(false),
          snapshot_generation_(0), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {
        initialize(p, &ec, false, directory_options::none);
    }

    directory_iterator(const path& p, directory_options options,
                       error_code& ec) noexcept
        : state_(nullptr), snapshot_(), snapshot_active_(false),
          snapshot_generation_(0), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {
        initialize(p, &ec, false, options);
    }

    directory_iterator(const directory_iterator& other)
        : state_(other.state_), snapshot_(other.snapshot_),
          snapshot_active_(other.snapshot_active_),
          snapshot_generation_(other.snapshot_generation_), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {
        retain();
    }

    directory_iterator(directory_iterator&& other) noexcept
        : state_(other.state_), snapshot_(::std::move(other.snapshot_)),
          snapshot_active_(other.snapshot_active_),
          snapshot_generation_(other.snapshot_generation_), view_(),
          view_owner_(nullptr), view_generation_(0), view_valid_(false) {
        other.state_ = nullptr;
        other.snapshot_active_ = false;
        other.snapshot_generation_ = 0;
    }

    ~directory_iterator() {
        release();
    }

    directory_iterator& operator=(const directory_iterator& other) {
        if (this != &other) {
            directory_entry snapshot_copy(other.snapshot_);
            release();
            state_ = other.state_;
            snapshot_ = ::std::move(snapshot_copy);
            snapshot_active_ = other.snapshot_active_;
            snapshot_generation_ = other.snapshot_generation_;
            view_ = directory_entry();
            view_owner_ = nullptr;
            view_generation_ = 0;
            view_valid_ = false;
            retain();
        }
        return *this;
    }

    directory_iterator& operator=(directory_iterator&& other) noexcept {
        if (this != &other) {
            release();
            state_ = other.state_;
            snapshot_ = ::std::move(other.snapshot_);
            snapshot_active_ = other.snapshot_active_;
            snapshot_generation_ = other.snapshot_generation_;
            view_ = directory_entry();
            view_owner_ = nullptr;
            view_generation_ = 0;
            view_valid_ = false;
            other.state_ = nullptr;
            other.snapshot_active_ = false;
            other.snapshot_generation_ = 0;
        }
        return *this;
    }

    const directory_entry& operator*() const {
        return snapshot_active_ ? snapshot_ : current_entry();
    }
    const directory_entry* operator->() const {
        return snapshot_active_ ? &snapshot_ : &current_entry();
    }

    /* Internal error-code access for algorithms that must not turn a cache
     * allocation failure into a process-wide filesystem_failure.  The
     * ordinary input-iterator dereference operators retain their standard
     * precondition and exception behavior. */
    bool current(const directory_entry*& entry, error_code& ec) const noexcept {
        ec.clear();
        entry = nullptr;
        state* current_state = state_;
        if (!current_state) {
            ec = make_error_code(errc::io_error);
            return false;
        }
        state_lock(current_state);
        if (current_state->at_end) {
            state_unlock(current_state);
            ec = make_error_code(errc::io_error);
            return false;
        }
        if (!view_valid_ || view_owner_ != current_state ||
            view_generation_ != current_state->generation) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
            try {
                view_ = current_state->entry;
            } catch (...) {
                state_unlock(current_state);
                ec = make_error_code(errc::not_enough_memory);
                return false;
            }
#else
            view_ = directory_entry();
            view_ = current_state->entry;
            if (view_.path() != current_state->entry.path()) {
                view_valid_ = false;
                state_unlock(current_state);
                ec = make_error_code(errc::not_enough_memory);
                return false;
            }
#endif
            view_owner_ = current_state;
            view_generation_ = current_state->generation;
            view_valid_ = true;
        }
        entry = &view_;
        state_unlock(current_state);
        return true;
    }

    directory_iterator& operator++() {
        snapshot_active_ = false;
        snapshot_generation_ = 0;
        view_valid_ = false;
        error_code ec;
        advance(&ec);
        if (ec) {
            if (state_) {
                detail::filesystem_failure("directory_iterator::increment",
                                           state_->directory, ec);
            }
            detail::filesystem_failure("directory_iterator::increment", ec);
        }
        return *this;
    }

    directory_iterator operator++(int) {
        directory_iterator previous(*this);
        if (state_) {
            state_lock(state_);
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
            try {
                previous.snapshot_ = state_->entry;
            } catch (...) {
                state_unlock(state_);
                throw;
            }
#else
            previous.snapshot_ = state_->entry;
#endif
            previous.snapshot_generation_ = state_->generation;
            state_unlock(state_);
            previous.snapshot_active_ = true;
        }
        ++(*this);
        return previous;
    }

    directory_iterator& increment(error_code& ec) noexcept {
        snapshot_active_ = false;
        snapshot_generation_ = 0;
        view_valid_ = false;
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try {
            advance(&ec);
        } catch (...) {
            set_memory_error(&ec);
            finish(&ec);
        }
#else
        advance(&ec);
#endif
        return *this;
    }

    bool operator==(const directory_iterator& rhs) const {
        /* A postfix result is a detached value.  Its shared stream may have
         * since reached EOF, but the saved entry still denotes the position
         * observed before increment and must not compare equal to end(). */
        const bool left_end = !snapshot_active_ && state_at_end(state_);
        const bool right_end = !rhs.snapshot_active_ && state_at_end(rhs.state_);
        if (left_end || right_end) return left_end == right_end;
        if (state_ != rhs.state_) return false;
        if (!snapshot_active_ && !rhs.snapshot_active_) return true;
        const size_t left_generation = snapshot_active_
            ? snapshot_generation_ : state_generation(state_);
        const size_t right_generation = rhs.snapshot_active_
            ? rhs.snapshot_generation_ : state_generation(rhs.state_);
        return left_generation == right_generation;
    }

#if __cplusplus >= 202002L
    bool operator==(default_sentinel_t) const noexcept {
        return *this == directory_iterator();
    }
#endif

    bool operator!=(const directory_iterator& rhs) const {
        return !(*this == rhs);
    }
};

inline directory_iterator begin(directory_iterator iter) noexcept { return iter; }
inline directory_iterator end(directory_iterator) noexcept { return directory_iterator(); }

/* ═══════════════════════════════════════════════════════════════
 * recursive_directory_iterator
 * ═══════════════════════════════════════════════════════════════*/

class recursive_directory_iterator {
    vector<directory_iterator> stack_;
    directory_options options_;
    bool recursion_pending_;
    bool at_end_;
    directory_entry snapshot_;
    bool snapshot_active_;

    static void set_memory_error(error_code* ec) noexcept {
        if (ec) *ec = make_error_code(errc::not_enough_memory);
    }

    static bool permission_error(const error_code& ec) noexcept {
        return ec == make_error_code(errc::permission_denied) ||
               ec == make_error_code(errc::operation_not_permitted);
    }

    static bool has_option(directory_options value,
                           directory_options option) noexcept {
        return (static_cast<unsigned>(value) &
                static_cast<unsigned>(option)) != 0u;
    }

    void set_end() noexcept {
        stack_.clear();
        at_end_ = true;
        recursion_pending_ = false;
    }

    bool current_is_directory(error_code& ec) const {
        if (stack_.empty()) return false;

        /* `status()` follows a symlink, but recursive_directory_iterator is
         * required to recurse through one only when the caller explicitly
         * opts into follow_directory_symlink.  Inspect the link itself first
         * so a directory target cannot silently turn into a recursive edge.
         * This function is intentionally not noexcept: taking the iterator's
         * per-owner directory_entry snapshot may allocate, and the enclosing
         * increment transaction converts that exception to its error_code
         * failure boundary. */
        const directory_entry& entry = *stack_.back();
        if (!has_option(options_, directory_options::follow_directory_symlink)) {
            const file_status link_status = entry.symlink_status(ec);
            if (ec) return false;
            if (link_status.type() == file_type::symlink) return false;
        }
        ec.clear();
        return entry.is_directory();
    }

    void increment_impl(error_code& ec) {
        ec.clear();
        if (at_end_ || stack_.empty()) return;

        for (;;) {
            if (recursion_pending_) {
                error_code status_ec;
                const bool is_directory = current_is_directory(status_ec);
                if (status_ec) {
                    if (has_option(options_, directory_options::skip_permission_denied)) {
                        recursion_pending_ = false;
                    } else {
                        ec = status_ec;
                        set_end();
                        return;
                    }
                } else if (is_directory) {
                    error_code child_ec;
                    directory_iterator child(stack_.back()->path(), child_ec);
                    if (child_ec) {
                        if (!has_option(options_,
                                        directory_options::skip_permission_denied)) {
                            ec = child_ec;
                            set_end();
                            return;
                        }
                    } else if (child != directory_iterator()) {
                        stack_.push_back(::std::move(child));
                        recursion_pending_ = true;
                        return;
                    }
                    recursion_pending_ = false;
                } else {
                    recursion_pending_ = false;
                }
            }

            stack_.back().increment(ec);
            if (ec) {
                set_end();
                return;
            }
            if (stack_.back() != directory_iterator()) {
                recursion_pending_ = true;
                return;
            }

            stack_.pop_back();
            if (stack_.empty()) {
                set_end();
                return;
            }
            /* The parent iterator currently points at the directory just
             * exhausted; continue with the next sibling. */
            recursion_pending_ = false;
        }
    }

    void initialize(const path& root, directory_options options,
                    error_code& ec) {
        ec.clear();
        options_ = options;
        recursion_pending_ = true;
        at_end_ = false;
        directory_iterator first(root, options, ec);
        if (ec) {
            set_end();
            return;
        }
        if (first == directory_iterator()) {
            set_end();
            return;
        }
        stack_.push_back(::std::move(first));
    }

public:
    using iterator_category = input_iterator_tag;
    using value_type = directory_entry;
    using difference_type = ptrdiff_t;
    using pointer = const directory_entry*;
    using reference = const directory_entry&;

    recursive_directory_iterator() noexcept
        : stack_(), options_(directory_options::none),
          recursion_pending_(false), at_end_(true), snapshot_(),
          snapshot_active_(false) {}

    explicit recursive_directory_iterator(
        const path& root,
        directory_options options = directory_options::none)
        : stack_(), options_(options), recursion_pending_(false), at_end_(true),
          snapshot_(), snapshot_active_(false) {
        error_code ec;
        initialize(root, options, ec);
        if (ec) detail::filesystem_failure("recursive_directory_iterator", root, ec);
    }

    recursive_directory_iterator(const path& root, directory_options options,
                                 error_code& ec) noexcept
        : stack_(), options_(options), recursion_pending_(false), at_end_(true),
          snapshot_(), snapshot_active_(false) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try {
            initialize(root, options, ec);
        } catch (...) {
            set_memory_error(&ec);
            set_end();
        }
#else
        initialize(root, options, ec);
#endif
    }

    recursive_directory_iterator(const path& root, error_code& ec) noexcept
        : recursive_directory_iterator(root, directory_options::none, ec) {}

    recursive_directory_iterator(const recursive_directory_iterator&) = default;
    recursive_directory_iterator(recursive_directory_iterator&&) noexcept = default;
    recursive_directory_iterator& operator=(const recursive_directory_iterator&) = default;
    recursive_directory_iterator& operator=(recursive_directory_iterator&&) noexcept = default;
    ~recursive_directory_iterator() = default;

    const directory_entry& operator*() const {
        return snapshot_active_ ? snapshot_ : *stack_.back();
    }
    const directory_entry* operator->() const {
        return snapshot_active_ ? &snapshot_ : stack_.back().operator->();
    }

    recursive_directory_iterator& operator++() {
        snapshot_active_ = false;
        error_code ec;
        increment(ec);
        if (ec) {
            if (!stack_.empty()) {
                detail::filesystem_failure("recursive_directory_iterator::increment",
                                           stack_.back()->path(), ec);
            }
            detail::filesystem_failure("recursive_directory_iterator::increment", ec);
        }
        return *this;
    }

    recursive_directory_iterator operator++(int) {
        recursive_directory_iterator previous(*this);
        if (!stack_.empty()) {
            previous.snapshot_ = snapshot_active_ ? snapshot_ : *stack_.back();
            previous.snapshot_active_ = true;
        }
        ++(*this);
        return previous;
    }

    recursive_directory_iterator& increment(error_code& ec) noexcept {
        snapshot_active_ = false;
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try {
            increment_impl(ec);
        } catch (...) {
            set_memory_error(&ec);
            set_end();
        }
#else
        increment_impl(ec);
#endif
        return *this;
    }

    void pop(error_code& ec) {
        ec.clear();
        snapshot_active_ = false;
        recursion_pending_ = false;
        if (at_end_ || stack_.empty()) return;
        if (stack_.size() == 1u) {
            set_end();
            return;
        }

        /* Stop iterating the current directory, then resume at its parent's
         * next entry. If that parent is exhausted, keep unwinding iteratively
         * so deep trees do not consume the C stack. */
        stack_.pop_back();
        while (!stack_.empty()) {
            stack_.back().increment(ec);
            if (ec) {
                set_end();
                return;
            }
            if (stack_.back() != directory_iterator()) {
                recursion_pending_ = true;
                return;
            }
            stack_.pop_back();
        }
        set_end();
    }

    void pop() {
        error_code ec;
        pop(ec);
        if (ec) {
            if (!stack_.empty()) {
                detail::filesystem_failure("recursive_directory_iterator::pop",
                                           stack_.back()->path(), ec);
            }
            detail::filesystem_failure("recursive_directory_iterator::pop", ec);
        }
    }

    void disable_recursion_pending() noexcept { recursion_pending_ = false; }
    bool recursion_pending() const noexcept { return recursion_pending_; }
    directory_options options() const noexcept { return options_; }
    int depth() const noexcept {
        return stack_.empty() ? 0 : static_cast<int>(stack_.size() - 1u);
    }

    bool operator==(const recursive_directory_iterator& rhs) const {
        const bool left_end = at_end_ || stack_.empty();
        const bool right_end = rhs.at_end_ || rhs.stack_.empty();
        if (left_end || right_end) return left_end == right_end;
        return stack_.size() == rhs.stack_.size() &&
               stack_.back() == rhs.stack_.back();
    }

#if __cplusplus >= 202002L
    bool operator==(default_sentinel_t) const noexcept {
        return *this == recursive_directory_iterator();
    }
#endif

    bool operator!=(const recursive_directory_iterator& rhs) const {
        return !(*this == rhs);
    }
};

inline recursive_directory_iterator begin(recursive_directory_iterator iter) noexcept {
    return iter;
}
inline recursive_directory_iterator end(recursive_directory_iterator) noexcept {
    return recursive_directory_iterator();
}

/* ═══════════════════════════════════════════════════════════════
 * フリー関数
 * ═══════════════════════════════════════════════════════════════*/

inline file_status status(const path& p, error_code& ec) noexcept;
inline file_status status(const path& p);

/* exists */
inline bool status_known(file_status value) noexcept {
    return value.type() != file_type::none &&
           value.type() != file_type::unknown;
}

inline bool exists(file_status value) noexcept {
    return status_known(value) && value.type() != file_type::not_found;
}

inline bool exists(const directory_entry& entry) {
    return entry.exists();
}

inline bool exists(const path& p) {
    return exists(status(p));
}

inline bool exists(const path& p, error_code& ec) noexcept {
    const file_status value = status(p, ec);
    if (status_known(value)) ec.clear();
    return exists(value);
}

/* is_directory */
inline bool is_directory(file_status value) noexcept {
    return value.type() == file_type::directory;
}

inline bool is_directory(const directory_entry& entry) {
    return entry.is_directory();
}

inline bool is_directory(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    return !ec && value.type() == file_type::directory;
}

inline bool is_directory(const path& p) {
    return is_directory(status(p));
}

/* is_regular_file */
inline bool is_regular_file(file_status value) noexcept {
    return value.type() == file_type::regular;
}

inline bool is_regular_file(const directory_entry& entry) {
    return entry.is_regular_file();
}

inline bool is_symlink(file_status value) noexcept {
    return value.type() == file_type::symlink;
}

inline bool is_symlink(const directory_entry& entry) {
    return entry.is_symlink();
}

inline bool is_block_file(file_status value) noexcept {
    return value.type() == file_type::block;
}

inline bool is_block_file(const directory_entry& entry) {
    return entry.is_block_file();
}

inline bool is_character_file(file_status value) noexcept {
    return value.type() == file_type::character;
}

inline bool is_character_file(const directory_entry& entry) {
    return entry.is_character_file();
}

inline bool is_fifo(file_status value) noexcept {
    return value.type() == file_type::fifo;
}

inline bool is_fifo(const directory_entry& entry) {
    return entry.is_fifo();
}

inline bool is_socket(file_status value) noexcept {
    return value.type() == file_type::socket;
}

inline bool is_socket(const directory_entry& entry) {
    return entry.is_socket();
}

inline bool is_other(file_status value) noexcept {
    return exists(value) && !is_regular_file(value) &&
           !is_directory(value) && !is_symlink(value);
}

inline bool is_other(const directory_entry& entry) {
    return entry.is_other();
}

inline file_status symlink_status(const path& p, error_code& ec) noexcept {
    ec.clear();
    detail::stat_record st = {};
    const int result = rin_lstat(p.c_str(), &st);
    volatile detail::stat_record* view = &st;
    if (result != 0 || view->st_size < 0) {
        errc failure = errc::io_error;
        file_type failure_type = file_type::none;
        if (result != 0) {
            failure = detail::filesystem_error_from_errno();
            if (failure == errc::no_such_file_or_directory ||
                failure == errc::not_a_directory) {
                failure_type = file_type::not_found;
            }
        }
        ec = make_error_code(failure);
        return file_status(failure_type);
    }
    const unsigned int mode = view->st_mode;
    file_type type = file_type::unknown;
    if ((mode & 0170000) == 0040000) {
        type = file_type::directory;
    } else if ((mode & 0170000) == 0100000) {
        type = file_type::regular;
    } else if ((mode & 0170000) == 0120000) {
        type = file_type::symlink;
    } else if ((mode & 0170000) == 0060000) {
        type = file_type::block;
    } else if ((mode & 0170000) == 0020000) {
        type = file_type::character;
    } else if ((mode & 0170000) == 0010000) {
        type = file_type::fifo;
    } else if ((mode & 0170000) == 0140000) {
        type = file_type::socket;
    }
    return file_status(type, static_cast<perms>(mode & 0777));
}

inline file_status symlink_status(const path& p) {
    error_code ec;
    const file_status result = symlink_status(p, ec);
    if (result.type() == file_type::none)
        detail::filesystem_failure("symlink_status", p, ec);
    return result;
}

inline bool is_symlink(const path& p, error_code& ec) noexcept {
    /* `is_symlink(path)` is specified in terms of symlink_status, not
     * status: the latter follows a link and would report the target type.
     * Keep the non-throwing overload on the lstat-backed path so a link to a
     * regular file is still recognized as a symlink. */
    const file_status value = symlink_status(p, ec);
    return !ec && value.type() == file_type::symlink;
}

inline bool is_symlink(const path& p) {
    return is_symlink(symlink_status(p));
}

inline bool is_block_file(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    return !ec && value.type() == file_type::block;
}

inline bool is_block_file(const path& p) {
    return is_block_file(status(p));
}

inline bool is_character_file(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    return !ec && value.type() == file_type::character;
}

inline bool is_character_file(const path& p) {
    return is_character_file(status(p));
}

inline bool is_fifo(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    return !ec && value.type() == file_type::fifo;
}

inline bool is_fifo(const path& p) {
    return is_fifo(status(p));
}

inline bool is_socket(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    return !ec && value.type() == file_type::socket;
}

inline bool is_socket(const path& p) {
    return is_socket(status(p));
}

inline bool is_other(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_type type = detail::query_path_status(p, metadata, ec).type();
    return !ec && type != file_type::not_found && type != file_type::none &&
           type != file_type::unknown && type != file_type::regular &&
           type != file_type::directory && type != file_type::symlink;
}

inline bool is_other(const path& p) {
    return is_other(status(p));
}

inline bool is_regular_file(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    return !ec && value.type() == file_type::regular;
}

inline bool is_regular_file(const path& p) {
    return is_regular_file(status(p));
}

/* file_size */
/* last_write_time */
inline file_time_type last_write_time(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    detail::query_path_status(p, metadata, ec);
    if (ec) return file_time_type::min();
    return file_time_type(::std::chrono::duration_cast<
        file_time_type::duration>(::std::chrono::seconds(metadata.st_mtime)));
}

inline file_time_type last_write_time(const path& p) {
    error_code ec;
    const file_time_type result = last_write_time(p, ec);
    if (ec) detail::filesystem_failure("last_write_time", p, ec);
    return result;
}

inline void last_write_time(const path& p, file_time_type value,
                            error_code& ec) noexcept {
    ec.clear();
    /* The Rin path-time ABI updates access and write timestamps together.
     * Snapshot access time first so this C++ setter changes only the requested
     * write timestamp and never publishes a partially updated result. */
    detail::stat_record stat = {};
    if (rin_stat(p.c_str(), &stat) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        return;
    }
    const long long write_seconds = static_cast<long long>(
        ::std::chrono::duration_cast<::std::chrono::seconds>(
            value.time_since_epoch()).count());
    if (rin_set_times(p.c_str(), static_cast<long long>(stat.st_atime),
                      write_seconds) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
    }
}

inline void last_write_time(const path& p, file_time_type value) {
    error_code ec;
    last_write_time(p, value, ec);
    if (ec) detail::filesystem_failure("last_write_time", p, ec);
}

/* hard_link_count */
inline uintmax_t hard_link_count(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    detail::query_path_status(p, metadata, ec);
    if (ec) return static_cast<uintmax_t>(-1);
    return static_cast<uintmax_t>(metadata.st_nlink);
}

inline uintmax_t hard_link_count(const path& p) {
    error_code ec;
    const uintmax_t result = hard_link_count(p, ec);
    if (ec) detail::filesystem_failure("hard_link_count", p, ec);
    return result;
}

/* file_size */
inline uintmax_t file_size(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    if (ec) return static_cast<uintmax_t>(-1);
    if (value.type() != file_type::regular) {
        ec = make_error_code(value.type() == file_type::directory
                                 ? errc::is_a_directory : errc::io_error);
        return static_cast<uintmax_t>(-1);
    }
    return static_cast<uintmax_t>(metadata.st_size);
}

inline uintmax_t file_size(const path& p) {
    error_code ec;
    const uintmax_t result = file_size(p, ec);
    if (ec) detail::filesystem_failure("file_size", p, ec);
    return result;
}

inline bool is_empty(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    const file_status value = detail::query_path_status(p, metadata, ec);
    if (ec) return false;
    if (value.type() == file_type::regular) {
        return metadata.st_size == 0;
    }
    if (value.type() != file_type::directory) {
        ec = make_error_code(errc::io_error);
        return false;
    }
    directory_iterator iter(p, ec);
    if (ec) return false;
    return iter == directory_iterator();
}

inline bool is_empty(const path& p) {
    error_code ec;
    const bool result = is_empty(p, ec);
    if (ec) detail::filesystem_failure("is_empty", p, ec);
    return result;
}

namespace detail {

inline bool create_directory_with_mode(const path& p, unsigned int mode,
                                       error_code& ec) noexcept {
    ec.clear();
    if (rin_mkdir(p.c_str(), mode) != 0) {
        /* POSIX mkdir reports EEXIST for both an already-created directory
         * and a conflicting non-directory.  The standard create_directory
         * contract treats the former as a clean "already present" result,
         * so preserve the provider error while rechecking the exact node.
         * The recheck is only an interpretation of EEXIST; permission,
         * parent and I/O failures remain errors and are never guessed away. */
        const errc mkdir_error = detail::filesystem_error_from_errno();
        if (mkdir_error == errc::file_exists) {
            detail::stat_record st = {};
            volatile detail::stat_record* view = &st;
            if (rin_stat(p.c_str(), &st) == 0 && view->st_size >= 0 &&
                (view->st_mode & 0170000) == 0040000) {
                ec.clear();
                return false;
            }
        }
        ec = make_error_code(mkdir_error);
        return false;
    }
    return true;
}

} /* namespace detail */

/* create_directory */
inline bool create_directory(const path& p, error_code& ec) noexcept {
    return detail::create_directory_with_mode(p, 0755u, ec);
}

inline bool create_directory(const path& p) {
    error_code ec;
    const bool created = create_directory(p, ec);
    if (ec) detail::filesystem_failure("create_directory", p, ec);
    return created;
}

inline bool create_directory(const path& p, const path& existing_p,
                             error_code& ec) noexcept {
    ec.clear();
    detail::stat_record source = {};
    volatile detail::stat_record* source_view = &source;
    if (rin_stat(existing_p.c_str(), &source) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        return false;
    }
    if ((source_view->st_mode & 0170000u) != 0040000u) {
        ec = make_error_code(errc::not_a_directory);
        return false;
    }

    /* This provider exposes mode bits through stat/mkdir but has no
     * owner- or ACL-copy operation.  Copy the directory permission/special
     * bits and let the destination provider apply its normal umask. */
    const unsigned int mode =
        static_cast<unsigned int>(source_view->st_mode) & 07777u;
    return detail::create_directory_with_mode(p, mode, ec);
}

inline bool create_directory(const path& p, const path& existing_p) {
    error_code ec;
    const bool created = create_directory(p, existing_p, ec);
    if (ec)
        detail::filesystem_failure("create_directory", p, existing_p, ec);
    return created;
}

/* create_directories */
inline bool create_directories(const path& p, error_code& ec) noexcept {
    ec.clear();
    if (p.empty()) return false;

    /* `exists(path)` is the throwing query.  A recursive create must probe
     * through the non-throwing overload so ENOENT means "create this node",
     * while permission/provider failures still abort before any mutation. */
    error_code probe_ec;
    if (exists(p, probe_ec)) {
        /* An existing directory is the standard idempotent result.  An
         * existing non-directory is a conflict and must be reported rather
         * than silently treated as a successful no-op. */
        error_code type_ec;
        if (is_directory(p, type_ec)) return false;
        ec = type_ec ? type_ec : make_error_code(errc::file_exists);
        return false;
    }
    if (probe_ec &&
        probe_ec != make_error_code(errc::no_such_file_or_directory)) {
        ec = probe_ec;
        return false;
    }

    const path parent = p.parent_path();
    if (!parent.empty() && parent != p) {
        probe_ec.clear();
        if (!exists(parent, probe_ec)) {
            if (probe_ec &&
                probe_ec != make_error_code(errc::no_such_file_or_directory)) {
                ec = probe_ec;
                return false;
            }
            if (!create_directories(parent, ec) && ec) return false;
        }
    }
    return create_directory(p, ec);
}

inline bool create_directories(const path& p) {
    error_code ec;
    const bool created = create_directories(p, ec);
    if (ec) detail::filesystem_failure("create_directories", p, ec);
    return created;
}

/* permissions */
inline void permissions(const path& p, perms mode, perm_options options,
                        error_code& ec) noexcept {
    ec.clear();
    const unsigned int option_bits = static_cast<unsigned>(options);
    const unsigned int all_flags = static_cast<unsigned>(perm_options::replace |
                                                          perm_options::add |
                                                          perm_options::remove |
                                                          perm_options::nofollow);
    if ((option_bits & ~all_flags) != 0u ||
        ((option_bits & static_cast<unsigned>(perm_options::add)) != 0u &&
         (option_bits & static_cast<unsigned>(perm_options::remove)) != 0u) ||
        ((option_bits & static_cast<unsigned>(perm_options::replace)) != 0u &&
         (option_bits & static_cast<unsigned>(perm_options::add |
                                               perm_options::remove)) != 0u)) {
        ec = make_error_code(errc::invalid_argument);
        return;
    }
    unsigned int target = static_cast<unsigned>(mode) & 0777u;
    if ((option_bits & static_cast<unsigned>(perm_options::add |
                                             perm_options::remove)) != 0u) {
        detail::stat_record metadata = {};
        const file_status value =
            detail::query_path_status(p, metadata, ec);
        if (ec) return;
        target = static_cast<unsigned>(value.permissions()) & 0777u;
        if (option_bits & static_cast<unsigned>(perm_options::add)) {
            target |= static_cast<unsigned>(mode) & 0777u;
        } else {
            target &= ~(static_cast<unsigned>(mode) & 0777u);
        }
    }
    const int result = option_bits & static_cast<unsigned>(perm_options::nofollow)
        ? rin_chmod_nofollow(p.c_str(), target)
        : rin_chmod(p.c_str(), target);
    if (result != 0)
        ec = make_error_code(detail::filesystem_error_from_errno());
}

inline void permissions(const path& p, perms mode,
                        perm_options options = perm_options::replace) {
    error_code ec;
    permissions(p, mode, options, ec);
    if (ec) detail::filesystem_failure("permissions", p, ec);
}

/* remove */
inline bool remove(const path& p, error_code& ec) noexcept {
    ec.clear();
    /* A failed metadata probe is not permission to guess the object type or
     * call unlink.  Preserve the probe failure and keep the operation
     * failure-atomic. */
    error_code status_ec;
    const file_status entry_status = symlink_status(p, status_ec);
    if (status_ec) {
        if (status_ec == make_error_code(errc::no_such_file_or_directory) ||
            status_ec == make_error_code(errc::not_a_directory)) {
            return false;
        }
        ec = status_ec;
        return false;
    }
    const bool directory = is_directory(entry_status);
    const bool removed = directory
        ? rin_rmdir(p.c_str()) == 0
        : rin_unlink(p.c_str()) == 0;
    if (!removed) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        return false;
    }
    return true;
}

namespace detail {

inline uintmax_t remove_all_failure(error_code& ec, int saved_errno) noexcept {
    errno = saved_errno != 0 ? saved_errno : EIO;
    ec = make_error_code(filesystem_error_from_errno());
    return static_cast<uintmax_t>(-1);
}

inline uintmax_t remove_all_at(int parent_fd, const char* name,
                               uint64_t* root_mount_id,
                               error_code& ec) noexcept {
    int directory_fd = -1;
    int pinned_fd = -1;
    int saved_errno = 0;
    uintmax_t removed = 0u;

    /* O_DIRECTORY|O_NOFOLLOW opens one directory identity.  If the name is a
     * file or symlink, O_PATH pins that entry without following it so the
     * kernel can unlink exactly the pinned identity. */
    directory_fd = openat(parent_fd, name,
        O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    if (directory_fd < 0) {
        const int directory_error = errno;
        if (directory_error == ENOENT) return 0u;
        if (directory_error != ENOTDIR && directory_error != ELOOP)
            return remove_all_failure(ec, directory_error);

        pinned_fd = openat(parent_fd, name, O_PATH | O_CLOEXEC | O_NOFOLLOW);
        if (pinned_fd < 0) {
            saved_errno = errno;
            if (saved_errno == ENOENT) return 0u;
            return remove_all_failure(ec, saved_errno);
        }
        struct stat pinned_status;
        if (fstat(pinned_fd, &pinned_status) != 0) {
            saved_errno = errno;
            (void)close(pinned_fd);
            return remove_all_failure(ec, saved_errno);
        }
        if (S_ISDIR(pinned_status.st_mode)) {
            (void)close(pinned_fd);
            /* The entry changed from a directory-open failure to a
             * directory. Retry through O_DIRECTORY so its iterator gets a
             * directory capability; a changing name eventually fails. */
            directory_fd = openat(parent_fd, name,
                O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
            if (directory_fd < 0) {
                saved_errno = errno;
                if (saved_errno == ENOENT) return 0u;
                return remove_all_failure(ec, saved_errno);
            }
        } else {
            RinPathAtFileIdentityV1 identity = {};
            if (rin_fgetidentity(pinned_fd, &identity) != 0) {
                saved_errno = errno;
                (void)close(pinned_fd);
                return remove_all_failure(ec, saved_errno);
            }
            if (identity.mount_id == 0u) {
                (void)close(pinned_fd);
                return remove_all_failure(ec, EIO);
            }
            if (*root_mount_id == 0u) {
                *root_mount_id = identity.mount_id;
            } else if (*root_mount_id != identity.mount_id) {
                (void)close(pinned_fd);
                return remove_all_failure(ec, EBUSY);
            }
            if (rin_unlinkat_if_same(parent_fd, name, pinned_fd) != 0) {
                saved_errno = errno;
                (void)close(pinned_fd);
                if (saved_errno == ENOENT) return 0u;
                return remove_all_failure(ec, saved_errno);
            }
            if (close(pinned_fd) != 0)
                return remove_all_failure(ec, errno);
            return 1u;
        }
    }

    struct stat directory_status;
    RinPathAtFileIdentityV1 directory_identity = {};
    if (fstat(directory_fd, &directory_status) != 0) {
        saved_errno = errno;
        (void)close(directory_fd);
        return remove_all_failure(ec, saved_errno);
    }
    if (!S_ISDIR(directory_status.st_mode)) {
        (void)close(directory_fd);
        return remove_all_failure(ec, EIO);
    }
    if (rin_fgetidentity(directory_fd, &directory_identity) != 0) {
        saved_errno = errno;
        (void)close(directory_fd);
        return remove_all_failure(ec, saved_errno);
    }
    if (directory_identity.mount_id == 0u) {
        (void)close(directory_fd);
        return remove_all_failure(ec, EIO);
    }
    if (*root_mount_id == 0u) {
        *root_mount_id = directory_identity.mount_id;
    } else if (*root_mount_id != directory_identity.mount_id) {
        (void)close(directory_fd);
        return remove_all_failure(ec, EBUSY);
    }

    const int iterator_fd = fcntl(directory_fd, F_DUPFD_CLOEXEC, 0);
    if (iterator_fd < 0) {
        saved_errno = errno;
        (void)close(directory_fd);
        return remove_all_failure(ec, saved_errno);
    }
    DIR* iterator = fdopendir(iterator_fd);
    if (!iterator) {
        saved_errno = errno;
        (void)close(iterator_fd);
        (void)close(directory_fd);
        return remove_all_failure(ec, saved_errno);
    }
    for (;;) {
        errno = 0;
        struct dirent* entry = readdir(iterator);
        if (!entry) {
            if (errno != 0) saved_errno = errno;
            break;
        }
        if ((entry->d_name[0] == '.' && entry->d_name[1] == '\0') ||
            (entry->d_name[0] == '.' && entry->d_name[1] == '.' &&
             entry->d_name[2] == '\0'))
            continue;
        size_t entry_name_length = 0u;
        while (entry_name_length < sizeof(entry->d_name) &&
               entry->d_name[entry_name_length] != '\0')
            ++entry_name_length;
        if (entry_name_length == 0u ||
            entry_name_length == sizeof(entry->d_name) ||
            ::memchr(entry->d_name, '/', entry_name_length) != NULL) {
            ec = make_error_code(errc::io_error);
            saved_errno = 0;
            break;
        }
        const uintmax_t child = remove_all_at(
            directory_fd, entry->d_name, root_mount_id, ec);
        if (ec) {
            saved_errno = 0;
            break;
        }
        if (child > static_cast<uintmax_t>(-1) - removed) {
            ec = make_error_code(errc::value_too_large);
            saved_errno = 0;
            break;
        }
        removed += child;
    }
    if (closedir(iterator) != 0 && !ec) saved_errno = errno;
    if (ec || saved_errno != 0) {
        const int close_error = saved_errno;
        (void)close(directory_fd);
        if (ec) return static_cast<uintmax_t>(-1);
        return remove_all_failure(ec, close_error);
    }

    if (rin_rmdirat_if_same(parent_fd, name, directory_fd) != 0) {
        saved_errno = errno;
        (void)close(directory_fd);
        if (saved_errno == ENOENT) return 0u;
        return remove_all_failure(ec, saved_errno);
    }
    if (close(directory_fd) != 0)
        return remove_all_failure(ec, errno);
    if (removed == static_cast<uintmax_t>(-1)) {
        ec = make_error_code(errc::value_too_large);
        return static_cast<uintmax_t>(-1);
    }
    return removed + 1u;
}

} /* namespace detail */

inline uintmax_t remove_all(const path& p, error_code& ec) noexcept {
    ec.clear();
    if (p.empty()) return 0u;

    std::string target_text = p.native();
    while (target_text.size() > 1u && target_text.back() == '/')
        target_text.pop_back();
    const path target(target_text);
    const path leaf = target.filename();
    if (leaf.empty() || leaf.native() == "." || leaf.native() == "..") {
        ec = make_error_code(errc::operation_not_permitted);
        return static_cast<uintmax_t>(-1);
    }
    const path parent = target.parent_path();
    const char* parent_name = parent.empty() ? "." : parent.c_str();
    const int parent_fd = open(parent_name,
        O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (parent_fd < 0) {
        if (errno == ENOENT || errno == ENOTDIR) return 0u;
        return detail::remove_all_failure(ec, errno);
    }

    RinPathAtFileIdentityV1 parent_identity = {};
    if (rin_fgetidentity(parent_fd, &parent_identity) != 0) {
        const int saved_errno = errno;
        (void)close(parent_fd);
        return detail::remove_all_failure(ec, saved_errno);
    }
    if (parent_identity.mount_id == 0u) {
        (void)close(parent_fd);
        return detail::remove_all_failure(ec, EIO);
    }
    uint64_t root_mount_id = parent_identity.mount_id;
    const uintmax_t removed = detail::remove_all_at(
        parent_fd, leaf.c_str(), &root_mount_id, ec);
    const int saved_errno = errno;
    if (close(parent_fd) != 0 && !ec)
        return detail::remove_all_failure(ec, errno);
    errno = saved_errno;
    return removed;
}

inline uintmax_t remove_all(const path& p) {
    error_code ec;
    const uintmax_t removed = remove_all(p, ec);
    if (ec) detail::filesystem_failure("remove_all", p, ec);
    return removed;
}

inline bool remove(const path& p) {
    error_code ec;
    const bool removed = remove(p, ec);
    if (ec) detail::filesystem_failure("remove", p, ec);
    return removed;
}

/* symlink creation */
inline void create_symlink(const path& target, const path& link,
                           error_code& ec) noexcept {
    ec.clear();
    if (rin_symlink(target.c_str(), link.c_str()) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
    }
}

inline void create_symlink(const path& target, const path& link) {
    error_code ec;
    create_symlink(target, link, ec);
    if (ec) detail::filesystem_failure("create_symlink", link, ec);
}

inline void create_directory_symlink(const path& target, const path& link,
                                     error_code& ec) noexcept {
    ec.clear();
    if (rin_symlink(target.c_str(), link.c_str()) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
    }
}

inline void create_directory_symlink(const path& target, const path& link) {
    error_code ec;
    create_directory_symlink(target, link, ec);
    if (ec) detail::filesystem_failure("create_directory_symlink", link, ec);
}

inline void create_hard_link(const path& existing, const path& link,
                             error_code& ec) noexcept {
    ec.clear();
    if (rin_link(existing.c_str(), link.c_str()) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
    }
}

inline void create_hard_link(const path& existing, const path& link) {
    error_code ec;
    create_hard_link(existing, link, ec);
    if (ec) detail::filesystem_failure("create_hard_link", link, ec);
}

inline path read_symlink(const path& p, error_code& ec) {
    ec.clear();
    char buffer[4096];
    const int result = rin_readlink(p.c_str(), buffer, sizeof(buffer));
    if (result < 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        return path();
    }
    if (static_cast<unsigned long>(result) >= sizeof(buffer)) {
        ec = make_error_code(errc::value_too_large);
        return path();
    }
    buffer[result] = '\0';
    return path(buffer);
}

inline path read_symlink(const path& p) {
    error_code ec;
    const path result = read_symlink(p, ec);
    if (ec) detail::filesystem_failure("read_symlink", p, ec);
    return result;
}

inline bool equivalent(const path& left, const path& right,
                       error_code& ec) noexcept {
    ec.clear();
    detail::stat_record left_stat = {};
    detail::stat_record right_stat = {};
    if (rin_stat(left.c_str(), &left_stat) != 0 ||
        rin_stat(right.c_str(), &right_stat) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        return false;
    }
    return left_stat.st_dev == right_stat.st_dev &&
           left_stat.st_ino == right_stat.st_ino;
}

inline bool equivalent(const path& left, const path& right) {
    error_code ec;
    const bool result = equivalent(left, right, ec);
    if (ec) detail::filesystem_failure("equivalent", left, right, ec);
    return result;
}

namespace detail {

static constexpr size_t copy_file_path_capacity = 4096u;

inline bool copy_staging_path(const char* destination, char* output,
                              size_t capacity, error_code& ec) noexcept;
inline bool copy_staging_path(const path& destination, char* output,
                              size_t capacity, error_code& ec) noexcept;
inline void copy_discard_staging_path(const char* staging,
                                      error_code& ec) noexcept;
inline void copy_discard_staging_at(int parent_fd, const char* staging_leaf,
                                    error_code& ec) noexcept;
inline bool copy_publish_staged_path(const char* staging, const char* to,
                                     unsigned int replacement,
                                     long source_mtime, error_code& ec,
                                     bool* skipped_out = nullptr) noexcept;
inline bool copy_publish_staged_path(const char* staging, const path& to,
                                     unsigned int replacement,
                                     long source_mtime, error_code& ec,
                                     bool* skipped_out = nullptr) noexcept;

struct copy_path_resolution_workspace {
    char* storage;
    copy_path_resolution_workspace() noexcept
        : storage(static_cast<char*>(rin_malloc(
              copy_file_path_capacity * 3u))) {}
    ~copy_path_resolution_workspace() noexcept {
        if (storage) rin_free(storage);
    }
};

struct copy_file_workspace {
    char* storage;
    copy_file_workspace() noexcept
        : storage(static_cast<char*>(rin_malloc(
              copy_file_path_capacity * 5u))) {}
    ~copy_file_workspace() noexcept {
        if (storage) rin_free(storage);
    }
    char* destination() noexcept { return storage; }
    char* staging() noexcept {
        return storage ? storage + copy_file_path_capacity : nullptr;
    }
    unsigned char* buffer() noexcept {
        return storage
            ? reinterpret_cast<unsigned char*>(
                  storage + copy_file_path_capacity * 2u)
            : nullptr;
    }
    char* destination_parent() noexcept {
        return storage ? storage + copy_file_path_capacity * 3u : nullptr;
    }
    char* destination_leaf() noexcept {
        return storage ? storage + copy_file_path_capacity * 4u : nullptr;
    }
};

struct copy_parent_directory_guard {
    int descriptor;
    explicit copy_parent_directory_guard(int value) noexcept
        : descriptor(value) {}
    ~copy_parent_directory_guard() noexcept {
        if (descriptor >= 0) (void)rin_close(descriptor);
    }
    copy_parent_directory_guard(const copy_parent_directory_guard&) = delete;
    copy_parent_directory_guard& operator=(
        const copy_parent_directory_guard&) = delete;
};

/* Follow only the destination's final-component symlink chain. Intermediate
 * components keep the kernel's normal path-resolution behavior. Returning a
 * missing final target is intentional: copy_file creates that target through
 * a dangling destination symlink just as open(O_CREAT) does. */
inline bool copy_resolve_destination_path(const char* input, char* output,
                                          size_t capacity,
                                          error_code& ec) noexcept {
    copy_path_resolution_workspace workspace;
    if (!workspace.storage) {
        ec = make_error_code(errc::not_enough_memory);
        return false;
    }
    char* current = workspace.storage;
    char* cwd = current + copy_file_path_capacity;
    char* target = cwd + copy_file_path_capacity;
    size_t input_length = 0u;
    unsigned int links_followed = 0u;
    if (!input || !output || capacity == 0u) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }
    if (input[0] == '\0') {
        ec = make_error_code(errc::no_such_file_or_directory);
        return false;
    }
    if (input[0] == '/') {
        while (input[input_length] != '\0') {
            if (input_length + 1u >= copy_file_path_capacity ||
                input_length + 1u >= capacity) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }
            current[input_length] = input[input_length];
            ++input_length;
        }
    } else {
        size_t cwd_length = 0u;
        if (!rin_getcwd(
                cwd, static_cast<unsigned long>(copy_file_path_capacity))) {
            ec = make_error_code(filesystem_error_from_errno());
            return false;
        }
        while (cwd[cwd_length] != '\0') ++cwd_length;
        while (input[input_length] != '\0') {
            if (input_length + 1u >= copy_file_path_capacity ||
                input_length + 1u >= capacity) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }
            ++input_length;
        }
        const bool separator = cwd_length != 0u &&
                               cwd[cwd_length - 1u] != '/';
        const size_t combined = cwd_length + (separator ? 1u : 0u) +
                                input_length;
        if (combined + 1u > copy_file_path_capacity ||
            combined + 1u > capacity) {
            ec = make_error_code(errc::filename_too_long);
            return false;
        }
        for (size_t index = 0u; index < cwd_length; ++index)
            current[index] = cwd[index];
        size_t cursor = cwd_length;
        if (separator) current[cursor++] = '/';
        for (size_t index = 0u; index < input_length; ++index)
            current[cursor++] = input[index];
        input_length = combined;
    }
    current[input_length] = '\0';

    for (;;) {
        stat_record status = {};
        volatile stat_record* status_view = &status;
        if (rin_lstat(current, &status) != 0) {
            const errc error = filesystem_error_from_errno();
            if (error != errc::no_such_file_or_directory) {
                ec = make_error_code(error);
                return false;
            }
            for (size_t index = 0u; index <= input_length; ++index)
                output[index] = current[index];
            return true;
        }
        if ((status_view->st_mode & 0170000u) != 0120000u) {
            for (size_t index = 0u; index <= input_length; ++index)
                output[index] = current[index];
            return true;
        }
        if (links_followed == 40u) {
            ec = make_error_code(errc::too_many_symbolic_link_levels);
            return false;
        }

        const int target_length = rin_readlink(
            current, target,
            static_cast<unsigned long>(copy_file_path_capacity - 1u));
        if (target_length < 0) {
            ec = make_error_code(filesystem_error_from_errno());
            return false;
        }
        if (static_cast<size_t>(target_length) >=
            copy_file_path_capacity - 1u) {
            ec = make_error_code(errc::filename_too_long);
            return false;
        }
        target[target_length] = '\0';
        if (target_length == 0) {
            ec = make_error_code(errc::io_error);
            return false;
        }

        if (target[0] == '/') {
            input_length = static_cast<size_t>(target_length);
            if (input_length + 1u > copy_file_path_capacity ||
                input_length + 1u > capacity) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }
            for (size_t index = 0u; index <= input_length; ++index)
                current[index] = target[index];
        } else {
            size_t parent_length = input_length;
            while (parent_length > 0u && current[parent_length - 1u] != '/')
                --parent_length;
            if (parent_length == 0u) {
                current[0] = '.';
                current[1] = '\0';
                parent_length = 1u;
            } else if (parent_length > 1u) {
                --parent_length;
            }
            const bool separator = parent_length != 0u &&
                current[parent_length - 1u] != '/';
            const size_t combined = parent_length + (separator ? 1u : 0u) +
                                    static_cast<size_t>(target_length);
            if (combined + 1u > copy_file_path_capacity ||
                combined + 1u > capacity) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }
            size_t cursor = parent_length;
            if (separator) current[cursor++] = '/';
            for (int index = 0; index < target_length; ++index)
                current[cursor++] = target[index];
            current[cursor] = '\0';
            input_length = combined;
        }
        ++links_followed;
    }
}

inline bool copy_split_destination_path(const char* input, char* parent,
                                        char* leaf, size_t capacity,
                                        bool* requires_directory,
                                        error_code& ec) noexcept {
    size_t length = 0u;
    size_t end;
    size_t separator = static_cast<size_t>(-1);
    if (!input || !parent || !leaf || !requires_directory || capacity < 2u) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }
    while (input[length] != '\0') {
        if (length + 1u >= capacity) {
            ec = make_error_code(errc::filename_too_long);
            return false;
        }
        ++length;
    }
    if (length == 0u) {
        ec = make_error_code(errc::no_such_file_or_directory);
        return false;
    }
    *requires_directory = input[length - 1u] == '/';
    end = length;
    while (end > 1u && input[end - 1u] == '/') --end;
    for (size_t index = 0u; index < end; ++index)
        if (input[index] == '/') separator = index;
    if (separator == static_cast<size_t>(-1)) {
        parent[0] = '.';
        parent[1] = '\0';
        for (size_t index = 0u; index < end; ++index)
            leaf[index] = input[index];
        leaf[end] = '\0';
    } else if (separator == 0u) {
        parent[0] = '/';
        parent[1] = '\0';
        for (size_t index = 0u; index + 1u < end; ++index)
            leaf[index] = input[index + 1u];
        leaf[end - 1u] = '\0';
    } else {
        for (size_t index = 0u; index < separator; ++index)
            parent[index] = input[index];
        parent[separator] = '\0';
        for (size_t index = separator + 1u; index < end; ++index)
            leaf[index - separator - 1u] = input[index];
        leaf[end - separator - 1u] = '\0';
    }
    if (leaf[0] == '\0') {
        ec = make_error_code(errc::is_a_directory);
        return false;
    }
    return true;
}

} /* namespace detail */

/* copy_file copies into a private sibling and publishes it only after all
 * reads, writes, and closes succeed. */
inline bool copy_file(const path& from, const path& to, copy_options options,
                      error_code& ec) noexcept {
    ec.clear();
    const unsigned int bits = static_cast<unsigned>(options);
    const unsigned int supported =
        static_cast<unsigned>(copy_options::skip_existing) |
        static_cast<unsigned>(copy_options::overwrite_existing) |
        static_cast<unsigned>(copy_options::update_existing);
    const unsigned int replacement =
        bits & (static_cast<unsigned>(copy_options::skip_existing) |
                static_cast<unsigned>(copy_options::overwrite_existing) |
                static_cast<unsigned>(copy_options::update_existing));
    if ((bits & ~supported) != 0u ||
        replacement == (static_cast<unsigned>(copy_options::skip_existing) |
                        static_cast<unsigned>(copy_options::overwrite_existing)) ||
        replacement == (static_cast<unsigned>(copy_options::skip_existing) |
                        static_cast<unsigned>(copy_options::update_existing)) ||
        replacement == (static_cast<unsigned>(copy_options::overwrite_existing) |
                        static_cast<unsigned>(copy_options::update_existing))) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }

    detail::copy_file_workspace workspace;
    if (!workspace.storage) {
        ec = make_error_code(errc::not_enough_memory);
        return false;
    }
    char* destination_text = workspace.destination();
    char* staging = workspace.staging();
    unsigned char* buffer = workspace.buffer();
    char* destination_parent = workspace.destination_parent();
    char* destination_leaf = workspace.destination_leaf();
    detail::copy_parent_directory_guard destination_parent_guard(-1);
    bool destination_requires_directory = false;

    detail::stat_record source = {};
    volatile detail::stat_record* source_view = &source;
    const int source_fd = rin_open(
        from.c_str(), detail::copy_open_read | detail::copy_open_nonblock);
    if (source_fd < 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        return false;
    }

    struct stat opened_source = {};
    if (fstat(source_fd, &opened_source) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        (void)rin_close(source_fd);
        return false;
    }
    if (opened_source.st_size < 0 ||
        opened_source.st_size > static_cast<decltype(opened_source.st_size)>(
                                    LONG_MAX)) {
        ec = make_error_code(errc::file_too_large);
        (void)rin_close(source_fd);
        return false;
    }
    if ((opened_source.st_mode & 0170000u) != 0100000u) {
        ec = make_error_code((opened_source.st_mode & 0170000u) == 0040000u
                                 ? errc::is_a_directory
                                 : errc::io_error);
        (void)rin_close(source_fd);
        return false;
    }

    /* Use metadata from the opened object for validation, identity checks,
     * copied permissions, and timestamps.  A path replacement after open no
     * longer separates those checks from the bytes read below. */
    source.st_dev = static_cast<unsigned long>(opened_source.st_dev);
    source.st_ino = static_cast<unsigned long>(opened_source.st_ino);
    source.st_mode = static_cast<unsigned int>(opened_source.st_mode);
    source.st_nlink = static_cast<unsigned int>(opened_source.st_nlink);
    source.st_uid = static_cast<unsigned int>(opened_source.st_uid);
    source.st_gid = static_cast<unsigned int>(opened_source.st_gid);
    source.st_rdev = static_cast<unsigned long>(opened_source.st_rdev);
    source.st_size = static_cast<long>(opened_source.st_size);
    source.st_blksize = static_cast<long>(opened_source.st_blksize);
    source.st_blocks = static_cast<long>(opened_source.st_blocks);
    source.st_atime = static_cast<long>(opened_source.st_atime);
    source.st_mtime = static_cast<long>(opened_source.st_mtime);
    source.st_ctime = static_cast<long>(opened_source.st_ctime);

    if (!detail::copy_resolve_destination_path(
            to.c_str(), destination_text,
            detail::copy_file_path_capacity, ec)) {
        (void)rin_close(source_fd);
        return false;
    }
    if (!detail::copy_split_destination_path(
            destination_text, destination_parent, destination_leaf,
            detail::copy_file_path_capacity, &destination_requires_directory,
            ec)) {
        (void)rin_close(source_fd);
        return false;
    }
    const int parent_fd = open(
        destination_parent, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (parent_fd < 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        (void)rin_close(source_fd);
        return false;
    }
    destination_parent_guard.descriptor = parent_fd;

    struct stat destination = {};
    volatile struct stat* destination_view = &destination;
    const int destination_status = fstatat(
        parent_fd, destination_leaf, &destination, AT_SYMLINK_NOFOLLOW);
    if (destination_status != 0 &&
        detail::filesystem_error_from_errno() !=
            errc::no_such_file_or_directory) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        (void)rin_close(source_fd);
        return false;
    }
    const bool destination_exists = destination_status == 0;
    if (destination_requires_directory) {
        ec = make_error_code(destination_exists
            ? ((destination_view->st_mode & 0170000u) == 0040000u
                   ? errc::is_a_directory : errc::not_a_directory)
            : errc::no_such_file_or_directory);
        (void)rin_close(source_fd);
        return false;
    }
    if (destination_exists) {
        if ((destination_view->st_mode & 0170000u) == 0120000u) {
            ec = make_error_code(errc::resource_unavailable_try_again);
            (void)rin_close(source_fd);
            return false;
        }
        if (destination_view->st_size < 0 ||
            (destination_view->st_mode & 0170000u) != 0100000u) {
            ec = make_error_code((destination_view->st_mode & 0170000u) ==
                                     0040000u
                                     ? errc::is_a_directory
                                     : errc::io_error);
            (void)rin_close(source_fd);
            return false;
        }
        if (source_view->st_dev == destination_view->st_dev &&
            source_view->st_ino == destination_view->st_ino) {
            ec = make_error_code(errc::invalid_argument);
            (void)rin_close(source_fd);
            return false;
        }
        if ((bits & static_cast<unsigned>(copy_options::skip_existing)) != 0u) {
            (void)rin_close(source_fd);
            return false;
        }
        if ((bits & static_cast<unsigned>(copy_options::update_existing)) != 0u &&
            source_view->st_mtime <= destination_view->st_mtime) {
            (void)rin_close(source_fd);
            return false;
        }
        if (replacement == 0u) {
            ec = make_error_code(errc::file_exists);
            (void)rin_close(source_fd);
            return false;
        }
    }

    const char* staging_leaf = nullptr;
    int staging_fd = -1;
    for (unsigned int attempt = 0u; attempt < 8u; ++attempt) {
        if (!detail::copy_staging_path(
                destination_text, staging,
                detail::copy_file_path_capacity, ec)) {
            (void)rin_close(source_fd);
            return false;
        }
        staging_leaf = staging;
        for (size_t index = 0u; staging[index] != '\0'; ++index)
            if (staging[index] == '/') staging_leaf = staging + index + 1u;
        staging_fd = openat(parent_fd, staging_leaf,
            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600u);
        if (staging_fd >= 0) break;
        if (errno != EEXIST) {
            ec = make_error_code(detail::filesystem_error_from_errno());
            (void)rin_close(source_fd);
            return false;
        }
    }
    if (staging_fd < 0) {
        ec = make_error_code(errc::resource_unavailable_try_again);
        (void)rin_close(source_fd);
        return false;
    }

    bool okay = true;
    while (okay) {
        const long read_count = rin_read(
            source_fd, buffer,
            static_cast<unsigned long>(detail::copy_file_path_capacity));
        if (read_count < 0) {
            ec = make_error_code(detail::filesystem_error_from_errno());
            okay = false;
            break;
        }
        if (read_count > static_cast<long>(detail::copy_file_path_capacity)) {
            ec = make_error_code(errc::io_error);
            okay = false;
            break;
        }
        if (read_count == 0) break;
        long transferred = 0;
        while (transferred < read_count) {
            const long written = rin_write(
                staging_fd, buffer + transferred,
                static_cast<unsigned long>(read_count - transferred));
            if (written < 0) {
                ec = make_error_code(detail::filesystem_error_from_errno());
                okay = false;
                break;
            }
            if (written == 0 || written > read_count - transferred) {
                ec = make_error_code(errc::io_error);
                okay = false;
                break;
            }
            transferred += written;
        }
    }
    if (okay && fchmod(staging_fd,
                       static_cast<mode_t>(
                           source_view->st_mode & 01777u)) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        okay = false;
    }
    if (okay) {
        struct timespec copied_times[2] = {};
        copied_times[0].tv_sec =
            static_cast<time_t>(source_view->st_atime);
        copied_times[1].tv_sec =
            static_cast<time_t>(source_view->st_mtime);
        if (futimens(staging_fd, copied_times) != 0) {
            ec = make_error_code(detail::filesystem_error_from_errno());
            okay = false;
        }
    }
    const int source_close = rin_close(source_fd);
    const errc source_close_error = source_close != 0
        ? detail::filesystem_error_from_errno() : errc::io_error;
    const int staging_close = rin_close(staging_fd);
    const errc staging_close_error = staging_close != 0
        ? detail::filesystem_error_from_errno() : errc::io_error;
    if (source_close != 0 || staging_close != 0) {
        if (okay) {
            ec = make_error_code(source_close != 0 ? source_close_error
                                                   : staging_close_error);
        }
        okay = false;
    }
    if (!okay) {
        if (!ec) ec = make_error_code(errc::io_error);
        detail::copy_discard_staging_at(parent_fd, staging_leaf, ec);
        return false;
    }

    if (replacement == 0u ||
        replacement == static_cast<unsigned>(copy_options::skip_existing)) {
        if (linkat(parent_fd, staging_leaf, parent_fd, destination_leaf, 0) != 0) {
            const errc publish_error = detail::filesystem_error_from_errno();
            detail::copy_discard_staging_at(parent_fd, staging_leaf, ec);
            if (replacement == static_cast<unsigned>(copy_options::skip_existing) &&
                publish_error == errc::file_exists && !ec)
                return false;
            if (!ec) ec = make_error_code(publish_error);
            return false;
        }
        if (unlinkat(parent_fd, staging_leaf, 0) != 0) {
            ec = make_error_code(detail::filesystem_error_from_errno());
            return false;
        }
        return true;
    }

    int publish_result;
    if (replacement == static_cast<unsigned>(copy_options::overwrite_existing)) {
        publish_result = renameat(
            parent_fd, staging_leaf, parent_fd, destination_leaf);
    } else if (replacement == static_cast<unsigned>(copy_options::update_existing)) {
#if defined(RIN_FILESYSTEM_HAS_SDK_PROVIDERS)
        publish_result = rin_renameat_if_newer(
            parent_fd, staging_leaf, parent_fd, destination_leaf,
            static_cast<int64_t>(source_view->st_mtime));
#else
#if defined(__GNUC__) || defined(__clang__)
        if (!rin_rename_if_newer) {
            ec = make_error_code(errc::function_not_supported);
            detail::copy_discard_staging_at(parent_fd, staging_leaf, ec);
            return false;
        }
#endif
        publish_result = rin_rename_if_newer(
            staging, destination_text, source_view->st_mtime);
        if (publish_result == 1) {
            detail::copy_discard_staging_at(parent_fd, staging_leaf, ec);
            return false;
        }
#endif
    } else {
        ec = make_error_code(errc::invalid_argument);
        detail::copy_discard_staging_at(parent_fd, staging_leaf, ec);
        return false;
    }
    if (publish_result != 0) {
        const errc publish_error = detail::filesystem_error_from_errno();
        detail::copy_discard_staging_at(parent_fd, staging_leaf, ec);
        if (replacement == static_cast<unsigned>(copy_options::update_existing) &&
            publish_error == errc::file_exists && !ec)
            return false;
        if (!ec) ec = make_error_code(publish_error);
        return false;
    }
    return true;
}

inline bool copy_file(const path& from, const path& to, error_code& ec) noexcept {
    return copy_file(from, to, copy_options::none, ec);
}

inline bool copy_file(const path& from, const path& to,
                      copy_options options = copy_options::none) {
    error_code ec;
    const bool result = copy_file(from, to, options, ec);
    if (ec) detail::filesystem_failure("copy_file", from, to, ec);
    return result;
}

namespace detail {

static constexpr size_t copy_path_capacity = 4096u;
static constexpr int copy_rename_skipped = 1;

inline bool copy_secure_random(void* buffer, size_t length,
                               error_code& ec) noexcept {
#if defined(RIN_FILESYSTEM_HAS_SDK_PROVIDERS)
    size_t offset = 0u;
    unsigned char* output = static_cast<unsigned char*>(buffer);
    while (offset < length) {
        const ssize_t received = ::getrandom(output + offset,
                                             length - offset, 0u);
        if (received > 0) {
            offset += static_cast<size_t>(received);
            continue;
        }
        if (received < 0 && errno == EINTR) continue;
        if (received == 0) errno = EIO;
        ec = make_error_code(filesystem_error_from_errno());
        return false;
    }
    return true;
#else
#if defined(__GNUC__) || defined(__clang__)
    if (!rin_random_get) {
        ec = make_error_code(errc::function_not_supported);
        return false;
    }
#endif
    if (rin_random_get(buffer, static_cast<unsigned int>(length), 0u) != 0) {
        ec = make_error_code(filesystem_error_from_errno());
        return false;
    }
    return true;
#endif
}

inline bool copy_paths_equivalent(const path& from,
                                  const path& to) noexcept {
    stat_record source = {};
    stat_record destination = {};
    volatile stat_record* source_view = &source;
    volatile stat_record* destination_view = &destination;
    if (rin_stat(from.c_str(), &source) != 0 ||
        rin_stat(to.c_str(), &destination) != 0)
        return false;
    return source_view->st_dev == destination_view->st_dev &&
           source_view->st_ino == destination_view->st_ino;
}

/* 128ビット乱数の一時名を宛先と同じディレクトリに作り、renameで公開する。 */
inline bool copy_staging_path(const char* destination, char* output,
                              size_t capacity, error_code& ec) noexcept {
    static const char hex[] = "0123456789abcdef";
    unsigned char nonce[16];
    const char* destination_text = destination;
    size_t destination_length = 0u;
    size_t parent_length = 0u;
    while (destination_text[destination_length] != '\0') ++destination_length;
    for (size_t index = 0u; index < destination_length; ++index) {
        if (destination_text[index] == '/' || destination_text[index] == '\\')
            parent_length = index + 1u;
    }
    static const char suffix[] = ".rin-copy-";
    const size_t suffix_length = sizeof(suffix) - 1u;
    const size_t required = parent_length + suffix_length + sizeof(nonce) * 2u;
    if (required >= capacity) {
        ec = make_error_code(errc::filename_too_long);
        return false;
    }
    if (!copy_secure_random(nonce, sizeof(nonce), ec)) return false;
    for (size_t index = 0u; index < parent_length; ++index)
        output[index] = destination_text[index];
    for (size_t index = 0u; index < suffix_length; ++index)
        output[parent_length + index] = suffix[index];
    for (size_t index = 0u; index < sizeof(nonce); ++index) {
        output[parent_length + suffix_length + index * 2u] =
            hex[nonce[index] >> 4u];
        output[parent_length + suffix_length + index * 2u + 1u] =
            hex[nonce[index] & 0x0fu];
    }
    output[required] = '\0';
    return true;
}

inline bool copy_staging_path(const path& destination, char* output,
                              size_t capacity, error_code& ec) noexcept {
    return copy_staging_path(destination.c_str(), output, capacity, ec);
}

inline void copy_discard_staging_path(const char* staging,
                                      error_code& ec) noexcept {
    if (rin_unlink(staging) == 0) return;
    const errc cleanup_error = filesystem_error_from_errno();
    if (cleanup_error != errc::no_such_file_or_directory && !ec)
        ec = make_error_code(cleanup_error);
}

inline void copy_discard_staging_at(int parent_fd, const char* staging_leaf,
                                    error_code& ec) noexcept {
    if (parent_fd < 0 || !staging_leaf) {
        if (!ec) ec = make_error_code(errc::invalid_argument);
        return;
    }
    if (unlinkat(parent_fd, staging_leaf, 0) == 0)
        return;
    const errc cleanup_error = filesystem_error_from_errno();
    if (cleanup_error != errc::no_such_file_or_directory && !ec)
        ec = make_error_code(cleanup_error);
}

inline bool copy_publish_staged_path(const char* staging, const char* to,
                                     unsigned int replacement,
                                     long source_mtime,
                                     error_code& ec,
                                     bool* skipped_out) noexcept {
    if (skipped_out) *skipped_out = false;
#if !defined(RIN_FILESYSTEM_HAS_SDK_PROVIDERS) && \
    (defined(__GNUC__) || defined(__clang__))
    if (replacement == static_cast<unsigned>(copy_options::update_existing) &&
        !rin_rename_if_newer) {
        ec = make_error_code(errc::function_not_supported);
        copy_discard_staging_path(staging, ec);
        return false;
    }
#endif
    const int publish_result =
        replacement == static_cast<unsigned>(copy_options::update_existing)
            ? rin_rename_if_newer(staging, to, source_mtime)
            : rin_rename(staging, to);
    if (publish_result == copy_rename_skipped) {
        if (skipped_out) *skipped_out = true;
        copy_discard_staging_path(staging, ec);
        return !ec;
    }
    if (publish_result != 0) {
        ec = make_error_code(filesystem_error_from_errno());
        copy_discard_staging_path(staging, ec);
        return false;
    }
    return true;
}

inline bool copy_publish_staged_path(const char* staging, const path& to,
                                     unsigned int replacement,
                                     long source_mtime, error_code& ec,
                                     bool* skipped_out) noexcept {
    return copy_publish_staged_path(staging, to.c_str(), replacement,
                                    source_mtime, ec, skipped_out);
}

/* create_hard_linksの各置換モードを原子的に処理する。 */
inline bool copy_hard_link(const path& from, const path& to,
                           unsigned int replacement, error_code& ec) noexcept {
    stat_record source = {};
    volatile stat_record* source_view = &source;
    stat_record destination = {};
    volatile stat_record* destination_view = &destination;
    if (rin_stat(from.c_str(), &source) != 0) {
        ec = make_error_code(filesystem_error_from_errno());
        return false;
    }
    if ((source_view->st_mode & 0170000) != 0100000) {
        ec = make_error_code((source_view->st_mode & 0170000) == 0040000
                                 ? errc::is_a_directory
                                 : errc::operation_not_permitted);
        return false;
    }
    if (copy_paths_equivalent(from, to)) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }
    const int destination_status = rin_lstat(to.c_str(), &destination);
    if (destination_status != 0) {
        const errc destination_error = filesystem_error_from_errno();
        if (destination_error != errc::no_such_file_or_directory) {
            ec = make_error_code(destination_error);
            return false;
        }
    } else if (destination_view->st_size < 0) {
        ec = make_error_code(errc::io_error);
        return false;
    }
    if (destination_status == 0) {
        if (replacement == static_cast<unsigned>(copy_options::skip_existing))
            return true;
        if ((destination_view->st_mode & 0170000) == 0040000) {
            ec = make_error_code(errc::is_a_directory);
            return false;
        }
        if (replacement == 0u) {
            ec = make_error_code(errc::file_exists);
            return false;
        }
        if (replacement == static_cast<unsigned>(copy_options::update_existing) &&
            source_view->st_mtime <= destination_view->st_mtime)
            return true;
    }

    if (replacement == 0u ||
        replacement == static_cast<unsigned>(copy_options::skip_existing)) {
        if (rin_link(from.c_str(), to.c_str()) == 0) return true;
        ec = make_error_code(filesystem_error_from_errno());
        if (replacement == static_cast<unsigned>(copy_options::skip_existing) &&
            ec == make_error_code(errc::file_exists)) {
            ec.clear();
            return true;
        }
        return false;
    }

    char staging[copy_path_capacity];
    for (unsigned int attempt = 0u; attempt < 8u; ++attempt) {
        if (!copy_staging_path(to, staging, sizeof(staging), ec)) return false;
        if (rin_link(from.c_str(), staging) == 0)
            return copy_publish_staged_path(staging, to, replacement,
                                            source_view->st_mtime, ec);
        ec = make_error_code(filesystem_error_from_errno());
        if (ec != make_error_code(errc::file_exists)) return false;
    }
    ec = make_error_code(errc::resource_unavailable_try_again);
    return false;
}

/* copy_symlinksとcreate_symlinksのリンクを原子的に公開する。 */
inline bool copy_symlink_node(const path& from, const path& to,
                              unsigned int replacement, bool preserve_target,
                              error_code& ec) noexcept {
    stat_record destination = {};
    volatile stat_record* destination_view = &destination;
    stat_record source = {};
    volatile stat_record* source_view = &source;
    const int source_status = preserve_target
        ? rin_lstat(from.c_str(), &source)
        : rin_stat(from.c_str(), &source);
    if (source_status != 0) {
        ec = make_error_code(filesystem_error_from_errno());
        return false;
    }
    if (copy_paths_equivalent(from, to)) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }
    const int destination_status = rin_lstat(to.c_str(), &destination);
    if (destination_status != 0) {
        const errc destination_error = filesystem_error_from_errno();
        if (destination_error != errc::no_such_file_or_directory) {
            ec = make_error_code(destination_error);
            return false;
        }
    } else if (destination_view->st_size < 0) {
        ec = make_error_code(errc::io_error);
        return false;
    }
    if (destination_status == 0) {
        if (replacement == static_cast<unsigned>(copy_options::skip_existing))
            return true;
        if ((destination_view->st_mode & 0170000) == 0040000) {
            ec = make_error_code(errc::is_a_directory);
            return false;
        }
        if (replacement == 0u) {
            ec = make_error_code(errc::file_exists);
            return false;
        }
        if (replacement == static_cast<unsigned>(copy_options::update_existing) &&
            source_view->st_mtime <= destination_view->st_mtime)
            return true;
    }

    char target[4096];
    if (preserve_target) {
        const int target_size = rin_readlink(from.c_str(), target,
                                             sizeof(target));
        if (target_size < 0) {
            ec = make_error_code(filesystem_error_from_errno());
            return false;
        }
        if (static_cast<unsigned long>(target_size) >= sizeof(target)) {
            ec = make_error_code(errc::value_too_large);
            return false;
        }
        target[target_size] = '\0';
    } else {
        const char* source = from.c_str();
        unsigned long length = 0;
        while (source[length] != '\0') {
            ++length;
            if (length >= sizeof(target)) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }
        }
        for (unsigned long i = 0; i <= length; ++i)
            target[i] = source[i];
    }
    if (replacement == 0u ||
        replacement == static_cast<unsigned>(copy_options::skip_existing)) {
        if (rin_symlink(target, to.c_str()) == 0) return true;
        ec = make_error_code(filesystem_error_from_errno());
        if (replacement == static_cast<unsigned>(copy_options::skip_existing) &&
            ec == make_error_code(errc::file_exists)) {
            ec.clear();
            return true;
        }
        return false;
    }

    char staging[copy_path_capacity];
    for (unsigned int attempt = 0u; attempt < 8u; ++attempt) {
        if (!copy_staging_path(to, staging, sizeof(staging), ec)) return false;
        if (rin_symlink(target, staging) == 0)
            return copy_publish_staged_path(staging, to, replacement,
                                            source_view->st_mtime, ec);
        ec = make_error_code(filesystem_error_from_errno());
        if (ec != make_error_code(errc::file_exists)) return false;
    }
    ec = make_error_code(errc::resource_unavailable_try_again);
    return false;
}

/* Lexically resolve a path into a fixed-size buffer.  copy() uses this only
 * to reject a destination nested inside its source before that destination
 * can become part of the traversal. */
struct normalized_copy_path {
    char text[copy_path_capacity];
    size_t length;
    bool absolute;
};

inline bool normalize_copy_path(const char* input, const char* cwd,
                                normalized_copy_path& output,
                                error_code& ec) noexcept {
    char absolute[copy_path_capacity];
    size_t input_length = 0u;
    while (input[input_length] != '\0') {
        if (input_length + 1u >= copy_path_capacity) {
            ec = make_error_code(errc::filename_too_long);
            return false;
        }
        ++input_length;
    }

    const char* source = input;
    size_t source_length = input_length;
    if (input[0] != '/') {
        size_t cwd_length = 0u;
        while (cwd[cwd_length] != '\0') {
            if (cwd_length + 1u >= copy_path_capacity) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }
            ++cwd_length;
        }
        if (cwd_length == 0u || cwd[0] != '/') {
            ec = make_error_code(errc::io_error);
            return false;
        }
        size_t combined_length = cwd_length;
        const bool separator = cwd[cwd_length - 1u] != '/' &&
                               input_length != 0u;
        if (separator) ++combined_length;
        if (combined_length >= copy_path_capacity ||
            input_length > copy_path_capacity - 1u - combined_length) {
            ec = make_error_code(errc::filename_too_long);
            return false;
        }
        for (size_t index = 0u; index < cwd_length; ++index)
            absolute[index] = cwd[index];
        if (separator) absolute[cwd_length++] = '/';
        for (size_t index = 0u; index < input_length; ++index)
            absolute[cwd_length + index] = input[index];
        source_length = cwd_length + input_length;
        absolute[source_length] = '\0';
        source = absolute;
    }

    output.length = 0u;
    output.absolute = source_length != 0u && source[0] == '/';
    if (output.absolute) output.text[output.length++] = '/';
    size_t cursor = output.absolute ? 1u : 0u;
    while (cursor < source_length) {
        while (cursor < source_length && source[cursor] == '/') ++cursor;
        const size_t component_begin = cursor;
        while (cursor < source_length && source[cursor] != '/') ++cursor;
        const size_t component_length = cursor - component_begin;
        if (component_length == 0u ||
            (component_length == 1u && source[component_begin] == '.'))
            continue;
        const bool parent = component_length == 2u &&
            source[component_begin] == '.' && source[component_begin + 1u] == '.';
        if (parent) {
            size_t last_begin = output.length;
            while (last_begin > (output.absolute ? 1u : 0u) &&
                   output.text[last_begin - 1u] != '/')
                --last_begin;
            const size_t last_length = output.length - last_begin;
            const bool last_is_parent = last_length == 2u &&
                output.text[last_begin] == '.' &&
                output.text[last_begin + 1u] == '.';
            if (last_begin < output.length && !last_is_parent) {
                output.length = last_begin;
                if (output.length != 0u &&
                    output.text[output.length - 1u] == '/')
                    --output.length;
                if (output.absolute && output.length == 0u)
                    output.text[output.length++] = '/';
                continue;
            }
            if (output.absolute) continue;
        }
        const size_t separator = output.length != 0u &&
                                 output.text[output.length - 1u] != '/' ? 1u : 0u;
        if (output.length + separator >= copy_path_capacity ||
            component_length > copy_path_capacity - 1u - output.length -
                                  separator) {
            ec = make_error_code(errc::filename_too_long);
            return false;
        }
        if (separator) output.text[output.length++] = '/';
        for (size_t index = 0u; index < component_length; ++index)
            output.text[output.length++] = source[component_begin + index];
    }
    if (output.length == 0u) output.text[output.length++] = '.';
    output.text[output.length] = '\0';
    return true;
}

inline bool copy_destination_is_within_source(const path& from,
                                              const path& to,
                                              error_code& ec) noexcept {
    char cwd[copy_path_capacity];
    const bool needs_cwd = from.c_str()[0] != '/' || to.c_str()[0] != '/';
    const char* cwd_value = "";
    if (needs_cwd) {
        if (!rin_getcwd(cwd, sizeof(cwd))) {
            ec = make_error_code(filesystem_error_from_errno());
            return false;
        }
        cwd_value = cwd;
    }
    normalized_copy_path source = {};
    normalized_copy_path destination = {};
    if (!normalize_copy_path(from.c_str(), cwd_value, source, ec) ||
        !normalize_copy_path(to.c_str(), cwd_value, destination, ec))
        return false;
    if (destination.length < source.length) return false;
    for (size_t index = 0u; index < source.length; ++index)
        if (source.text[index] != destination.text[index]) return false;
    if (destination.length == source.length) return true;
    return source.length == 1u && source.text[0] == '/' ? true
        : destination.text[source.length] == '/';
}

inline bool copy_child_destination(const path& parent, const path& child,
                                   path& result, error_code& ec) noexcept {
    const char* source = child.c_str();
    size_t source_length = 0u;
    size_t basename = 0u;
    while (source[source_length] != '\0') {
        if (source[source_length] == '/') basename = source_length + 1u;
        ++source_length;
    }
    const size_t basename_length = source_length - basename;
    if (basename_length == 0u) {
        ec = make_error_code(errc::io_error);
        return false;
    }
    const char* target = parent.c_str();
    size_t target_length = 0u;
    while (target[target_length] != '\0') ++target_length;
    const bool separator = target_length != 0u &&
                           target[target_length - 1u] != '/';
    const size_t separator_length = separator ? 1u : 0u;
    if (target_length >= copy_path_capacity ||
        separator_length > copy_path_capacity - 1u - target_length ||
        basename_length > copy_path_capacity - 1u - target_length -
                              separator_length) {
        ec = make_error_code(errc::filename_too_long);
        return false;
    }
    result = parent;
    if (result != parent) {
        ec = make_error_code(errc::not_enough_memory);
        return false;
    }
    result /= source + basename;
    const char* actual = result.c_str();
    size_t position = 0u;
    for (size_t index = 0u; index < target_length; ++index, ++position)
        if (actual[position] != target[index]) goto allocation_failure;
    if (separator && actual[position++] != '/') goto allocation_failure;
    for (size_t index = 0u; index < basename_length; ++index, ++position)
        if (actual[position] != source[basename + index])
            goto allocation_failure;
    if (actual[position] != '\0') goto allocation_failure;
    return true;

allocation_failure:
    ec = make_error_code(errc::not_enough_memory);
    return false;
}

inline bool prepare_copy_directory_destination(const path& to,
                                               unsigned int bits,
                                               stat_record& destination,
                                               bool& skip,
                                               error_code& ec) noexcept {
    volatile stat_record* destination_view = &destination;
    const int destination_status = rin_stat(to.c_str(), &destination);
    bool destination_exists = destination_status == 0;
    if (!destination_exists) {
        const errc destination_error = filesystem_error_from_errno();
        if (destination_error != errc::no_such_file_or_directory) {
            ec = make_error_code(destination_error);
            return false;
        }
        if (rin_mkdir(to.c_str(), 0755u) != 0) {
            /* A concurrent creator can win between the metadata probe and
             * mkdir.  Accept only EEXIST followed by a validated recheck. */
            const errc mkdir_error = filesystem_error_from_errno();
            if (mkdir_error != errc::file_exists) {
                ec = make_error_code(mkdir_error);
                return false;
            }
            destination_exists = true;
        }
        if (rin_stat(to.c_str(), &destination) != 0) {
            ec = make_error_code(filesystem_error_from_errno());
            return false;
        }
    }
    if (destination_view->st_size < 0) {
        ec = make_error_code(errc::io_error);
        return false;
    }
    if ((destination_view->st_mode & 0170000) != 0040000) {
        ec = make_error_code(errc::not_a_directory);
        return false;
    }
    skip = destination_exists &&
        (bits & static_cast<unsigned>(copy_options::skip_existing)) != 0u;
    return true;
}

struct copy_directory_frame {
    path source;
    path destination;
    directory_iterator iterator;
    copy_directory_frame* parent;
    unsigned long source_device;
    unsigned long source_inode;

    copy_directory_frame() noexcept
        : source(), destination(), iterator(), parent(nullptr),
          source_device(0u), source_inode(0u) {}
};

struct copy_directory_frame_stack {
    copy_directory_frame* top;

    copy_directory_frame_stack() noexcept : top(nullptr) {}
    ~copy_directory_frame_stack() { clear(); }

    void clear() noexcept {
        while (top) {
            copy_directory_frame* current = top;
            top = current->parent;
            current->~copy_directory_frame();
            rin_free(current);
        }
    }
};

inline copy_directory_frame* make_copy_directory_frame(
        const path& source, const path& destination,
        copy_directory_frame* parent, unsigned long device,
        unsigned long inode, error_code& ec) noexcept {
    void* storage = rin_malloc(sizeof(copy_directory_frame));
    if (!storage) {
        ec = make_error_code(errc::not_enough_memory);
        return nullptr;
    }
    copy_directory_frame* frame = nullptr;
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    try {
#endif
        frame = new (storage) copy_directory_frame();
        frame->source = source;
        frame->destination = destination;
        if (frame->source != source || frame->destination != destination) {
            frame->~copy_directory_frame();
            rin_free(storage);
            ec = make_error_code(errc::not_enough_memory);
            return nullptr;
        }
        frame->parent = parent;
        frame->source_device = device;
        frame->source_inode = inode;
        frame->iterator = directory_iterator(frame->source, ec);
        if (ec) {
            frame->~copy_directory_frame();
            rin_free(storage);
            return nullptr;
        }
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    } catch (const length_error&) {
        if (frame) frame->~copy_directory_frame();
        rin_free(storage);
        ec = make_error_code(errc::filename_too_long);
        return nullptr;
    } catch (...) {
        if (frame) frame->~copy_directory_frame();
        rin_free(storage);
        ec = make_error_code(errc::not_enough_memory);
        return nullptr;
    }
#endif
    return frame;
}

inline bool copy_directory_nodes_impl(const path& from, const path& to,
                                      unsigned int bits,
                                      error_code& ec) noexcept {
    stat_record source_status = {};
    volatile stat_record* source_view = &source_status;
    if (rin_stat(from.c_str(), &source_status) != 0 ||
        source_view->st_size < 0) {
        ec = source_view->st_size < 0
            ? make_error_code(errc::io_error)
            : make_error_code(filesystem_error_from_errno());
        return false;
    }
    if ((source_view->st_mode & 0170000) != 0040000) {
        ec = make_error_code(errc::not_a_directory);
        return false;
    }

    /* Preserve skip_existing's no-op for an already present destination. */
    if ((bits & static_cast<unsigned>(copy_options::skip_existing)) != 0u) {
        stat_record existing = {};
        volatile stat_record* existing_view = &existing;
        const int existing_status = rin_stat(to.c_str(), &existing);
        if (existing_status == 0) {
            if (existing_view->st_size < 0) {
                ec = make_error_code(errc::io_error);
                return false;
            }
            if ((existing_view->st_mode & 0170000) != 0040000) {
                ec = make_error_code(errc::not_a_directory);
                return false;
            }
            return true;
        }
        const errc existing_error = filesystem_error_from_errno();
        if (existing_error != errc::no_such_file_or_directory) {
            ec = make_error_code(existing_error);
            return false;
        }
    }

    if ((bits & static_cast<unsigned>(copy_options::recursive)) != 0u &&
        copy_destination_is_within_source(from, to, ec)) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }
    if (ec) return false;

    stat_record destination_status = {};
    bool skip_destination = false;
    if (!prepare_copy_directory_destination(to, bits, destination_status,
                                            skip_destination, ec))
        return false;
    if (skip_destination ||
        (bits & static_cast<unsigned>(copy_options::recursive)) == 0u)
        return true;
    if (destination_status.st_dev == source_status.st_dev &&
        destination_status.st_ino == source_status.st_ino) {
        ec = make_error_code(errc::invalid_argument);
        return false;
    }

    copy_directory_frame_stack stack;
    stack.top = make_copy_directory_frame(from, to, nullptr,
        source_status.st_dev, source_status.st_ino, ec);
    if (!stack.top) return false;
    const directory_iterator finish;
    while (stack.top) {
        copy_directory_frame* frame = stack.top;
        if (frame->iterator == finish) {
            copy_directory_frame* parent = frame->parent;
            stack.top = parent;
            frame->~copy_directory_frame();
            rin_free(frame);
            if (parent) {
                parent->iterator.increment(ec);
                if (ec) return false;
            }
            continue;
        }

        const directory_entry* entry = nullptr;
        if (!frame->iterator.current(entry, ec)) return false;
        const path& child_from = entry->path();
        path child_to;
        if (!copy_child_destination(frame->destination, child_from, child_to,
                                   ec))
            return false;
        const bool skip_links =
            (bits & static_cast<unsigned>(copy_options::skip_symlinks)) != 0u;
        const bool copy_links =
            (bits & static_cast<unsigned>(copy_options::copy_symlinks)) != 0u;
        if (skip_links || copy_links) {
            stat_record link_status = {};
            volatile stat_record* link_view = &link_status;
            if (rin_lstat(child_from.c_str(), &link_status) != 0 ||
                link_view->st_size < 0) {
                ec = link_view->st_size < 0
                    ? make_error_code(errc::io_error)
                    : make_error_code(filesystem_error_from_errno());
                return false;
            }
            if ((link_view->st_mode & 0170000) == 0120000) {
                if (copy_links) {
                    const unsigned int replacement =
                        bits & (static_cast<unsigned>(copy_options::skip_existing) |
                                static_cast<unsigned>(copy_options::overwrite_existing) |
                                static_cast<unsigned>(copy_options::update_existing));
                    (void)copy_symlink_node(child_from, child_to, replacement,
                                             true, ec);
                    if (ec) return false;
                }
                frame->iterator.increment(ec);
                if (ec) return false;
                continue;
            }
        }

        stat_record child_status = {};
        volatile stat_record* child_view = &child_status;
        if (rin_stat(child_from.c_str(), &child_status) != 0 ||
            child_view->st_size < 0) {
            ec = child_view->st_size < 0
                ? make_error_code(errc::io_error)
                : make_error_code(filesystem_error_from_errno());
            return false;
        }
        const unsigned int child_type = child_view->st_mode & 0170000;
        if (child_type == 0100000 &&
            (bits & static_cast<unsigned>(copy_options::directories_only)) == 0u) {
            const unsigned int replacement =
                bits & (static_cast<unsigned>(copy_options::skip_existing) |
                        static_cast<unsigned>(copy_options::overwrite_existing) |
                        static_cast<unsigned>(copy_options::update_existing));
            if ((bits & static_cast<unsigned>(copy_options::create_symlinks)) != 0u) {
                (void)copy_symlink_node(child_from, child_to, replacement,
                                        false, ec);
            } else {
                (void)copy_file(child_from, child_to,
                                static_cast<copy_options>(replacement), ec);
            }
            if (ec) return false;
            frame->iterator.increment(ec);
            if (ec) return false;
            continue;
        }
        if (child_type != 0040000) {
            /* directories_only omits leaves; other unsupported node types
             * remain an explicit error instead of being reported as copied. */
            if ((bits & static_cast<unsigned>(copy_options::directories_only)) != 0u) {
                frame->iterator.increment(ec);
                if (ec) return false;
                continue;
            }
            ec = make_error_code(errc::not_supported);
            return false;
        }

        for (copy_directory_frame* ancestor = frame; ancestor;
             ancestor = ancestor->parent) {
            if (ancestor->source_device == child_status.st_dev &&
                ancestor->source_inode == child_status.st_ino) {
                ec = make_error_code(errc::too_many_symbolic_link_levels);
                return false;
            }
        }
        if (destination_status.st_dev == child_status.st_dev &&
            destination_status.st_ino == child_status.st_ino) {
            ec = make_error_code(errc::invalid_argument);
            return false;
        }
        bool skip_child = false;
        stat_record child_destination_status = {};
        if (!prepare_copy_directory_destination(child_to, bits,
                child_destination_status, skip_child, ec))
            return false;
        if (skip_child) {
            frame->iterator.increment(ec);
            if (ec) return false;
            continue;
        }
        copy_directory_frame* child = make_copy_directory_frame(
            child_from, child_to, frame, child_status.st_dev,
            child_status.st_ino, ec);
        if (!child) return false;
        stack.top = child;
    }
    return true;
}

/* Iterative depth-first copy keeps traversal off the C stack.  Every active
 * directory owns one heap frame; frame and iterator allocation failures use
 * the error-code overload instead of terminating the process. */
inline bool copy_directory_nodes(const path& from, const path& to,
                                 unsigned int bits, error_code& ec) noexcept {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    try {
        return copy_directory_nodes_impl(from, to, bits, ec);
    } catch (const length_error&) {
        ec = make_error_code(errc::filename_too_long);
        return false;
    } catch (...) {
        ec = make_error_code(errc::not_enough_memory);
        return false;
    }
#else
    return copy_directory_nodes_impl(from, to, bits, ec);
#endif
}

} /* namespace detail */

/* copy: 通常ファイルと再帰ディレクトリを処理し、未対応のモードは成功扱いにしない。 */
inline void copy(const path& from, const path& to, copy_options options,
                 error_code& ec) noexcept {
    ec.clear();
    const unsigned int bits = static_cast<unsigned>(options);
    const unsigned int replacement =
        bits & (static_cast<unsigned>(copy_options::skip_existing) |
                static_cast<unsigned>(copy_options::overwrite_existing) |
                static_cast<unsigned>(copy_options::update_existing));
    const unsigned int unsupported =
        bits & ~(static_cast<unsigned>(copy_options::skip_existing) |
                 static_cast<unsigned>(copy_options::overwrite_existing) |
                 static_cast<unsigned>(copy_options::update_existing) |
                 static_cast<unsigned>(copy_options::directories_only) |
                 static_cast<unsigned>(copy_options::recursive) |
                 static_cast<unsigned>(copy_options::create_hard_links) |
                 static_cast<unsigned>(copy_options::skip_symlinks) |
                 static_cast<unsigned>(copy_options::copy_symlinks) |
                 static_cast<unsigned>(copy_options::create_symlinks));
    if (unsupported != 0u) {
        ec = make_error_code(errc::not_supported);
        return;
    }
    const unsigned int link_modes =
        bits & (static_cast<unsigned>(copy_options::skip_symlinks) |
                static_cast<unsigned>(copy_options::copy_symlinks) |
                static_cast<unsigned>(copy_options::create_symlinks) |
                static_cast<unsigned>(copy_options::create_hard_links));
    if ((link_modes & static_cast<unsigned>(copy_options::skip_symlinks)) != 0u &&
        (link_modes & ~(static_cast<unsigned>(copy_options::skip_symlinks))) != 0u) {
        ec = make_error_code(errc::invalid_argument);
        return;
    }
    if ((link_modes & static_cast<unsigned>(copy_options::copy_symlinks)) != 0u &&
        (link_modes & ~(static_cast<unsigned>(copy_options::copy_symlinks))) != 0u) {
        ec = make_error_code(errc::invalid_argument);
        return;
    }
    if ((link_modes & static_cast<unsigned>(copy_options::create_symlinks)) != 0u &&
        (link_modes & static_cast<unsigned>(copy_options::create_hard_links)) != 0u) {
        ec = make_error_code(errc::invalid_argument);
        return;
    }
    if ((bits & static_cast<unsigned>(copy_options::directories_only)) == 0u &&
        (replacement == (static_cast<unsigned>(copy_options::skip_existing) |
                         static_cast<unsigned>(copy_options::overwrite_existing)) ||
         replacement == (static_cast<unsigned>(copy_options::skip_existing) |
                         static_cast<unsigned>(copy_options::update_existing)) ||
         replacement == (static_cast<unsigned>(copy_options::overwrite_existing) |
                         static_cast<unsigned>(copy_options::update_existing)))) {
        ec = make_error_code(errc::invalid_argument);
        return;
    }
    if (detail::copy_paths_equivalent(from, to)) {
        ec = make_error_code(errc::invalid_argument);
        return;
    }
    if ((bits & static_cast<unsigned>(copy_options::create_symlinks)) != 0u) {
        detail::stat_record link_status = {};
        volatile detail::stat_record* link_view = &link_status;
        if (rin_lstat(from.c_str(), &link_status) != 0 ||
            link_view->st_size < 0) {
            ec = link_view->st_size < 0
                ? make_error_code(errc::io_error)
                : make_error_code(detail::filesystem_error_from_errno());
            return;
        }
        const unsigned int source_type = link_view->st_mode & 0170000;
        if (source_type == 0120000) {
            ec = make_error_code(errc::operation_not_permitted);
            return;
        }
        if (source_type == 0040000) {
            ec = make_error_code(errc::is_a_directory);
            return;
        }
    }
    if ((bits & static_cast<unsigned>(copy_options::skip_symlinks)) != 0u) {
        detail::stat_record link_status = {};
        volatile detail::stat_record* link_view = &link_status;
        if (rin_lstat(from.c_str(), &link_status) != 0 ||
            link_view->st_size < 0) {
            ec = link_view->st_size < 0
                ? make_error_code(errc::io_error)
                : make_error_code(detail::filesystem_error_from_errno());
            return;
        }
        if ((link_view->st_mode & 0170000) == 0120000) return;
    }
    if ((bits & static_cast<unsigned>(copy_options::copy_symlinks)) != 0u) {
        detail::stat_record link_status = {};
        volatile detail::stat_record* link_view = &link_status;
        if (rin_lstat(from.c_str(), &link_status) != 0 ||
            link_view->st_size < 0) {
            ec = link_view->st_size < 0
                ? make_error_code(errc::io_error)
                : make_error_code(detail::filesystem_error_from_errno());
            return;
        }
        if ((link_view->st_mode & 0170000) == 0120000) {
            (void)detail::copy_symlink_node(from, to, replacement, true, ec);
            return;
        }
    }
    detail::stat_record source = {};
    volatile detail::stat_record* source_view = &source;
    if (rin_stat(from.c_str(), &source) != 0 || source_view->st_size < 0) {
        ec = source_view->st_size < 0
            ? make_error_code(errc::io_error)
            : make_error_code(detail::filesystem_error_from_errno());
        return;
    }
    if ((source_view->st_mode & 0170000) == 0100000) {
        if ((bits & static_cast<unsigned>(copy_options::directories_only)) != 0u) {
            return;
        }
        if ((bits & static_cast<unsigned>(copy_options::create_hard_links)) != 0u) {
            (void)detail::copy_hard_link(from, to, replacement, ec);
            return;
        }
        if ((bits & static_cast<unsigned>(copy_options::create_symlinks)) != 0u) {
            (void)detail::copy_symlink_node(from, to, replacement, false, ec);
            return;
        }
        (void)copy_file(from, to,
                        static_cast<copy_options>(replacement), ec);
        return;
    }
    if ((source_view->st_mode & 0170000) == 0040000 &&
        (bits & static_cast<unsigned>(copy_options::directories_only)) != 0u) {
        if ((bits & static_cast<unsigned>(copy_options::recursive)) != 0u) {
            if (replacement != 0u &&
                replacement != static_cast<unsigned>(copy_options::skip_existing)) {
                ec = make_error_code(errc::not_supported);
                return;
            }
            (void)detail::copy_directory_nodes(from, to, bits, ec);
            return;
        }
        /* A directory-only copy is intentionally bounded to one directory:
         * it creates the destination node but never traverses children.  This
         * gives callers a useful non-recursive surface without pretending to
         * implement recursive tree publication or link preservation. */
        if (replacement != 0u &&
            replacement != static_cast<unsigned>(copy_options::skip_existing)) {
            ec = make_error_code(errc::not_supported);
            return;
        }
        detail::stat_record destination = {};
        volatile detail::stat_record* destination_view = &destination;
        const int destination_status = rin_stat(to.c_str(), &destination);
        if (destination_status != 0) {
            const errc destination_error =
                detail::filesystem_error_from_errno();
            if (destination_error != errc::no_such_file_or_directory) {
                ec = make_error_code(destination_error);
                return;
            }
        } else if (destination_view->st_size < 0) {
            ec = make_error_code(errc::io_error);
            return;
        }
        const bool destination_exists = destination_status == 0;
        if (destination_exists) {
            if ((destination_view->st_mode & 0170000) != 0040000) {
                /* Keep the directory/non-directory conflict visible to
                 * callers even for the bounded non-recursive form. */
                ec = make_error_code(errc::not_a_directory);
                return;
            }
            /* copy() has no boolean result; skip_existing is still a
             * successful no-op when the destination directory is present. */
            return;
        }
        if (rin_mkdir(to.c_str(), 0755u) != 0) {
            /* A concurrent creator may win the bounded one-directory form
             * too.  Accept only EEXIST followed by one validated directory
             * recheck; all other outcomes remain provider failures. */
            const errc mkdir_error = detail::filesystem_error_from_errno();
            if (mkdir_error != errc::file_exists) {
                ec = make_error_code(mkdir_error);
                return;
            }
            detail::stat_record raced = {};
            volatile detail::stat_record* raced_view = &raced;
            if (rin_stat(to.c_str(), &raced) != 0) {
                ec = make_error_code(detail::filesystem_error_from_errno());
                return;
            }
            if (raced_view->st_size < 0) {
                ec = make_error_code(errc::io_error);
                return;
            }
            if ((raced_view->st_mode & 0170000) != 0040000) {
                ec = make_error_code(errc::not_a_directory);
                return;
            }
        }
        return;
    }
    if ((source_view->st_mode & 0170000) == 0040000 &&
        (bits & static_cast<unsigned>(copy_options::recursive)) != 0u) {
        (void)detail::copy_directory_nodes(from, to, bits, ec);
        return;
    }
    ec = make_error_code((source_view->st_mode & 0170000) == 0040000
                             ? errc::not_supported
                             : errc::io_error);
}

inline void copy(const path& from, const path& to, error_code& ec) noexcept {
    copy(from, to, copy_options::none, ec);
}

inline void copy(const path& from, const path& to,
                 copy_options options = copy_options::none) {
    error_code ec;
    copy(from, to, options, ec);
    if (ec) detail::filesystem_failure("copy", from, to, ec);
}

/* rename */
inline void rename(const path& old_p, const path& new_p,
                   error_code& ec) noexcept {
    ec.clear();
    if (rin_rename(old_p.c_str(), new_p.c_str()) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
    }
}

inline void rename(const path& old_p, const path& new_p) {
    error_code ec;
    rename(old_p, new_p, ec);
    if (ec) detail::filesystem_failure("rename", old_p, new_p, ec);
}

/* current_path */
inline path current_path(error_code& ec) {
    ec.clear();
    char buf[4096];
    if (rin_getcwd(buf, sizeof(buf))) {
        return path(buf);
    }
    ec = make_error_code(detail::filesystem_error_from_errno());
    return path();
}

inline path current_path() {
    error_code ec;
    const path result = current_path(ec);
    if (ec) detail::filesystem_failure("current_path", ec);
    return result;
}

inline void current_path(const path& p, error_code& ec) noexcept {
    ec.clear();
    if (rin_chdir(p.c_str()) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
    }
}

inline void current_path(const path& p) {
    error_code ec;
    current_path(p, ec);
    if (ec) detail::filesystem_failure("current_path", p, ec);
}

/* status */
inline file_status status(const path& p, error_code& ec) noexcept {
    detail::stat_record metadata = {};
    return detail::query_path_status(p, metadata, ec);
}

inline file_status status(const path& p) {
    error_code ec;
    const file_status result = status(p, ec);
    if (result.type() == file_type::none)
        detail::filesystem_failure("status", p, ec);
    return result;
}

/* absolute */
inline path absolute(const path& p, error_code& ec) {
    ec.clear();
    if (p.is_absolute()) return p;
    const path current = current_path(ec);
    if (ec) return path();
    return current / p;
}

inline path absolute(const path& p) {
    error_code ec;
    const path result = absolute(p, ec);
    if (ec) detail::filesystem_failure("absolute", p, ec);
    return result;
}

namespace detail {

static constexpr unsigned int canonical_max_symlinks = 40u;
static constexpr size_t canonical_path_buffer_size = 4096u;

inline bool canonical_directory_exists(const path& value, error_code& ec) {
    stat_record status = {};
    if (rin_stat(value.c_str(), &status) != 0) {
        ec = make_error_code(filesystem_error_from_errno());
        return false;
    }
    if ((status.st_mode & 0170000u) != 0040000u) {
        ec = make_error_code(errc::not_a_directory);
        return false;
    }
    return true;
}

inline bool canonical_missing_prefix_error(const error_code& ec) {
    return ec == make_error_code(errc::no_such_file_or_directory) ||
           ec == make_error_code(errc::not_a_directory);
}

inline bool canonical_weak_suffix(const path& prefix,
                                  const ::std::string& pending,
                                  size_t suffix_start, path& output,
                                  error_code& ec) {
    const ::std::string suffix = pending.substr(suffix_start);
    output = (prefix / path(suffix)).lexically_normal();
    ec.clear();
    return true;
}

inline bool canonical_resolve_existing(const path& input, path& output,
                                       error_code& ec,
                                       bool allow_missing_suffix = false) {
    if (input.empty()) {
        ec = make_error_code(errc::no_such_file_or_directory);
        return false;
    }

    path absolute_input = absolute(input, ec);
    if (ec) return false;
    ::std::string pending = absolute_input.native();
    bool require_directory = !pending.empty() && pending.back() == '/';
    path resolved = absolute_input.root_path();
    size_t cursor = absolute_input.root_path().native().size();
    unsigned int symlink_count = 0u;

    while (cursor < pending.size()) {
        while (cursor < pending.size() && pending[cursor] == '/') ++cursor;
        if (cursor == pending.size()) break;

        const size_t component_start = cursor;
        while (cursor < pending.size() && pending[cursor] != '/') ++cursor;
        const ::std::string component(
            pending.data() + component_start, cursor - component_start);
        size_t remainder_start = cursor;
        while (remainder_start < pending.size() &&
               pending[remainder_start] == '/')
            ++remainder_start;
        const bool has_remaining_component = remainder_start < pending.size();

        if (component == ".") {
            if (!canonical_directory_exists(resolved, ec)) {
                if (allow_missing_suffix &&
                    canonical_missing_prefix_error(ec)) {
                    return canonical_weak_suffix(
                        resolved, pending, component_start, output, ec);
                }
                return false;
            }
            continue;
        }
        if (component == "..") {
            if (!canonical_directory_exists(resolved, ec)) {
                if (allow_missing_suffix &&
                    canonical_missing_prefix_error(ec)) {
                    return canonical_weak_suffix(
                        resolved, pending, component_start, output, ec);
                }
                return false;
            }
            const path parent = resolved.parent_path();
            resolved = parent.empty() ? path("/") : parent;
            continue;
        }

        const path candidate = resolved / path(component);
        stat_record link_status = {};
        if (rin_lstat(candidate.c_str(), &link_status) != 0) {
            ec = make_error_code(filesystem_error_from_errno());
            if (allow_missing_suffix &&
                canonical_missing_prefix_error(ec)) {
                return canonical_weak_suffix(
                    resolved, pending, component_start, output, ec);
            }
            return false;
        }

        if ((link_status.st_mode & 0170000u) == 0120000u) {
            char target_buffer[canonical_path_buffer_size];
            const int target_length = rin_readlink(
                candidate.c_str(), target_buffer, sizeof(target_buffer));
            if (target_length < 0) {
                ec = make_error_code(filesystem_error_from_errno());
                return false;
            }
            if (target_length == 0) {
                ec = make_error_code(errc::no_such_file_or_directory);
                return false;
            }
            if ((size_t)target_length >= sizeof(target_buffer)) {
                ec = make_error_code(errc::filename_too_long);
                return false;
            }

            ::std::string target(target_buffer, (size_t)target_length);
            if (!path_utf8_valid(target)) {
                ec = make_error_code(errc::illegal_byte_sequence);
                return false;
            }
            if (++symlink_count > canonical_max_symlinks) {
                ec = make_error_code(errc::too_many_symbolic_link_levels);
                return false;
            }

            ::std::string next_pending = target;
            if (remainder_start < pending.size()) {
                if (next_pending.empty() || next_pending.back() != '/')
                    next_pending.push_back('/');
                next_pending.append(pending.data() + remainder_start,
                                    pending.size() - remainder_start);
            } else if (target.back() == '/') {
                require_directory = true;
            }
            if (target[0] == '/') resolved = path(target).root_path();
            pending.swap(next_pending);
            cursor = 0u;
            continue;
        }

        resolved = candidate;
        if (has_remaining_component || require_directory) {
            if (!canonical_directory_exists(resolved, ec)) {
                if (allow_missing_suffix && has_remaining_component &&
                    canonical_missing_prefix_error(ec)) {
                    return canonical_weak_suffix(
                        resolved, pending, remainder_start, output, ec);
                }
                return false;
            }
        }
    }

    if (require_directory && !canonical_directory_exists(resolved, ec))
        return false;
    output = resolved;
    ec.clear();
    return true;
}

} /* namespace detail */

inline path canonical(const path& p, error_code& ec) {
    path result;
    if (!detail::canonical_resolve_existing(p, result, ec)) return path();
    ec.clear();
    return result;
}

inline path canonical(const path& p) {
    error_code ec;
    const path result = canonical(p, ec);
    if (ec) detail::filesystem_failure("canonical", p, ec);
    return result;
}

inline path weakly_canonical(const path& p, error_code& ec) {
    ec.clear();
    const path absolute_input = absolute(p, ec);
    if (ec) return path();
    path result;
    if (!detail::canonical_resolve_existing(
            absolute_input, result, ec, true)) {
        return path();
    }
    ec.clear();
    return result;
}

inline path weakly_canonical(const path& p) {
    error_code ec;
    const path result = weakly_canonical(p, ec);
    if (ec) detail::filesystem_failure("weakly_canonical", p, ec);
    return result;
}

struct space_info {
    uintmax_t capacity;
    uintmax_t free;
    uintmax_t available;
};

inline void copy_symlink(const path& existing_symlink,
                         const path& new_symlink, error_code& ec) {
    ec.clear();
    const path target = read_symlink(existing_symlink, ec);
    if (ec) return;
    create_symlink(target, new_symlink, ec);
}

inline void copy_symlink(const path& existing_symlink,
                         const path& new_symlink) {
    error_code ec;
    copy_symlink(existing_symlink, new_symlink, ec);
    if (ec)
        detail::filesystem_failure("copy_symlink", existing_symlink,
                                   new_symlink, ec);
}

inline void resize_file(const path& p, uintmax_t new_size, error_code& ec) {
    ec.clear();
    if (new_size > static_cast<uintmax_t>(
                       ::std::numeric_limits<off_t>::max())) {
        ec = make_error_code(errc::value_too_large);
        return;
    }
    if (::truncate(p.c_str(), static_cast<off_t>(new_size)) != 0)
        ec = make_error_code(detail::filesystem_error_from_errno());
}

inline void resize_file(const path& p, uintmax_t new_size) {
    error_code ec;
    resize_file(p, new_size, ec);
    if (ec) detail::filesystem_failure("resize_file", p, ec);
}

inline space_info space(const path& p, error_code& ec) {
    ec.clear();
    struct statvfs statistics = {};
    if (::statvfs(p.c_str(), &statistics) != 0) {
        ec = make_error_code(detail::filesystem_error_from_errno());
        const uintmax_t invalid = static_cast<uintmax_t>(-1);
        return {invalid, invalid, invalid};
    }

    const uintmax_t block_size =
        static_cast<uintmax_t>(statistics.f_frsize);
    if (block_size == 0u) {
        ec = make_error_code(errc::io_error);
        const uintmax_t invalid = static_cast<uintmax_t>(-1);
        return {invalid, invalid, invalid};
    }

    const uintmax_t maximum = static_cast<uintmax_t>(-1);
    const uintmax_t block_counts[] = {
        static_cast<uintmax_t>(statistics.f_blocks),
        static_cast<uintmax_t>(statistics.f_bfree),
        static_cast<uintmax_t>(statistics.f_bavail)};
    for (size_t index = 0u; index < sizeof(block_counts) /
                                     sizeof(block_counts[0]); ++index) {
        if (block_counts[index] > maximum / block_size) {
            ec = make_error_code(errc::value_too_large);
            const uintmax_t invalid = static_cast<uintmax_t>(-1);
            return {invalid, invalid, invalid};
        }
    }

    return {block_counts[0] * block_size,
            block_counts[1] * block_size,
            block_counts[2] * block_size};
}

inline space_info space(const path& p) {
    error_code ec;
    const space_info result = space(p, ec);
    if (ec) detail::filesystem_failure("space", p, ec);
    return result;
}

namespace detail {

inline bool temp_directory_candidate(const char* value, path& result,
                                     error_code& failure) {
    if (!value || value[0] == '\0') return false;
    const ::std::string source(value);
    if (source.size() > path_stream_max_units) {
        failure = make_error_code(errc::filename_too_long);
        return false;
    }
    if (!path_utf8_valid(source)) {
        failure = make_error_code(errc::illegal_byte_sequence);
        return false;
    }
    const path candidate(source);
    stat_record status = {};
    if (rin_stat(candidate.c_str(), &status) != 0) {
        failure = make_error_code(filesystem_error_from_errno());
        return false;
    }
    if ((status.st_mode & 0170000u) != 0040000u) {
        failure = make_error_code(errc::not_a_directory);
        return false;
    }
    result = candidate;
    return true;
}

} /* namespace detail */

inline path temp_directory_path(error_code& ec) {
    ec.clear();
    static const char* const environment_names[] = {
        "TMPDIR", "TMP", "TEMP", "TEMPDIR"};
    path result;
    error_code last_error =
        make_error_code(errc::no_such_file_or_directory);
    for (size_t index = 0u; index < sizeof(environment_names) /
                                     sizeof(environment_names[0]); ++index) {
        if (detail::temp_directory_candidate(
                ::std::getenv(environment_names[index]), result, last_error)) {
            ec.clear();
            return result;
        }
    }
    if (detail::temp_directory_candidate("/tmp", result, last_error)) {
        ec.clear();
        return result;
    }
    ec = last_error;
    return path();
}

inline path temp_directory_path() {
    error_code ec;
    const path result = temp_directory_path(ec);
    if (ec) detail::filesystem_failure("temp_directory_path", ec);
    return result;
}

inline path relative(const path& p, const path& base, error_code& ec) {
    const path canonical_path = weakly_canonical(p, ec);
    if (ec) return path();
    const path canonical_base = weakly_canonical(base, ec);
    if (ec) return path();
    ec.clear();
    return canonical_path.lexically_relative(canonical_base);
}

inline path relative(const path& p, const path& base = current_path()) {
    error_code ec;
    const path result = relative(p, base, ec);
    if (ec) detail::filesystem_failure("relative", p, ec);
    return result;
}

inline path proximate(const path& p, const path& base, error_code& ec) {
    const path canonical_path = weakly_canonical(p, ec);
    if (ec) return path();
    const path canonical_base = weakly_canonical(base, ec);
    if (ec) return path();
    ec.clear();
    return canonical_path.lexically_proximate(canonical_base);
}

inline path proximate(const path& p, const path& base = current_path()) {
    error_code ec;
    const path result = proximate(p, base, ec);
    if (ec) detail::filesystem_failure("proximate", p, ec);
    return result;
}

/* hash_value for path (Abseil compatibility) */
inline size_t hash_value(const path& p) noexcept {
    size_t hash = 0;
    const auto& s = p.native();
    for (size_t i = 0; i < s.size(); ++i) {
        hash = hash * 31 + static_cast<size_t>(
            static_cast<unsigned char>(s[i]));
    }
    return hash;
}

} /* namespace filesystem */

template<>
struct hash<filesystem::path> {
    size_t operator()(const filesystem::path& value) const noexcept {
        return filesystem::hash_value(value);
    }
};

/* 名前空間エイリアス */
namespace fs = filesystem;

} /* namespace std */

#endif /* defined(__cplusplus) && __cplusplus >= 201703L */
#endif /* RINCXX_FILESYSTEM_H */
