#include "FrameStats.hpp"

namespace afpc {

void FrameStats::reset() noexcept {
    m_counts.fill(0);
    m_tenPlus = 0;
    m_total = 0;
    m_overridden = 0;
    m_dirty = true;
}

void FrameStats::record(const WindowVerdict& verdict) noexcept {
    const auto index = static_cast<std::size_t>(verdict.bucket);
    if (index >= m_counts.size()) return; // unreachable via bucketFor

    ++m_counts[index];
    if (verdict.rawFrames >= 10) ++m_tenPlus;
    ++m_total;
    if (verdict.overridden) ++m_overridden;
    m_dirty = true;
}

void FrameStats::format(std::string& out) const {
    // Eight original buckets plus the independent 10+ aggregate line.
    out.clear();
    out.reserve(192);

    const auto appendValue = [&out](std::uint32_t value) {
        if (value == 0) {
            out.push_back('0');
            return;
        }

        // Manual integer-to-text conversion keeps the tally update allocation-free.
        char digits[12];
        int length = 0;
        std::uint32_t remaining = value;
        while (remaining > 0 && length < 12) {
            digits[length++] = static_cast<char>('0' + (remaining % 10u));
            remaining /= 10u;
        }
        while (length > 0) out.push_back(digits[--length]);
    };

    for (int i = 0; i < kBucketCount; ++i) {
        const auto bucket = static_cast<WindowBucket>(i);
        const char* label = bucketLabel(bucket);
        while (*label != '\0') out.push_back(*label++);
        out.push_back(':');
        out.push_back(' ');
        appendValue(m_counts[static_cast<std::size_t>(i)]);
        out.push_back('\n');
    }

    // Independent threshold count: includes 10, 11, 12 and every wider window.
    out += "10+: ";
    appendValue(m_tenPlus);
    out.push_back('\n');
}

} // namespace afpc