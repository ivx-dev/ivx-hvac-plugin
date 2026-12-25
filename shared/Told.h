#pragma once
// A plugin's state as it was told last: the same said again is no change, and nobody is told of it.
#include "Attach.h"

#include <pb_encode.h>

#include <cstring>
#include <string>
#include <vector>

namespace ivx::plugin {

template <class M> class Told {
public:
    explicit Told(const pb_msgdesc_t* fields, size_t most, const std::string& start) : fields_(fields), room_(most) { stamp(now_, start, 1); }
    const M& now() const { return now_; }
    bool changes(M m) {     // `m` has no stamp yet
        auto out = pb_ostream_from_buffer(room_.data(), room_.size());
        if (!pb_encode(&out, fields_, &m)) return false;
        std::string words(reinterpret_cast<const char*>(room_.data()), out.bytes_written);
        if (words == words_) return false;
        words_ = std::move(words);
        stamp(m, now_.stamp.start, now_.stamp.revision + 1);
        now_ = m;
        return true;
    }

private:
    static void stamp(M& m, const std::string& start, uint64_t revision) {
        m.has_stamp = true;
        std::strncpy(m.stamp.start, start.c_str(), sizeof m.stamp.start - 1);
        m.stamp.revision = revision;
    }
    const pb_msgdesc_t* fields_;
    std::vector<pb_byte_t> room_;
    std::string words_;
    M now_{};
};

}  // namespace ivx::plugin
