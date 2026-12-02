#include "drift/core/memory/Strings.hpp"

#include <algorithm>
#include <cstring>
#include <functional>
#include <utility>

#include "drift/core/memory/BlockSource.hpp"
#include "drift/core/memory/LimitExceeded.hpp"

namespace drift {
namespace core {
namespace memory {

std::uint64_t Strings::mix(std::uint64_t h) noexcept {  // a 64-bit finaliser: every input bit reaches every output bit
  h ^= h >> 33;
  h *= 0xFF51AFD7ED558CCDull;
  h ^= h >> 33;
  h *= 0xC4CEB9FE1A85EC53ull;
  return h ^ (h >> 33);
}

std::uint32_t Strings::hash(std::string_view text) noexcept {
  // our own, a word at a time, the same on every platform (D8): little-endian words, the length mixed in
  std::uint64_t h = 0x9E3779B97F4A7C15ull ^ text.size();
  const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
  std::size_t n = text.size();
  for (; n >= 8; n -= 8, p += 8) {
    std::uint64_t w = 0;
    for (int i = 7; i >= 0; --i) w = (w << 8) | p[i];
    h = mix(h ^ w);
  }
  std::uint64_t tail = 0;
  for (std::size_t i = n; i > 0; --i) tail = (tail << 8) | p[i - 1];
  h = mix(h ^ tail ^ (std::uint64_t{n} << 56));
  return BlockSource::hashed(static_cast<std::uint32_t>(h ^ (h >> 32)));
}

std::uint32_t Strings::slotsFor(std::size_t names) noexcept {
  // names is at most the name limit, 2^30, so the table stays at or under 2^31 slots
  std::uint32_t slots = kMinimumSlots;
  while (static_cast<std::size_t>(slots) * 3 <= names * 4) slots *= 2;  // under three quarters
  return slots;
}

Strings::Strings(std::size_t estimateNames, std::size_t estimateBytes)
    : blob_(estimateBytes), offset_(estimateNames), length_(estimateNames), hash_(estimateNames) {
  const std::uint32_t slots = slotsFor(std::min(estimateNames, BlockSource::reach(Reach::StringsNames)));
  slots_.reserve(slots);
  slots_.append(slots, none());
}

std::uint32_t Strings::slotOf(std::string_view text, std::uint32_t h) const noexcept {
  const std::uint32_t mask = slots_.size() - 1;
  const std::uint32_t* slots = slots_.data();
  for (std::uint32_t s = h & mask;; s = (s + 1) & mask) {
    const std::uint32_t id = slots[s];
    if (id == none() || (hash_[id] == h && length_[id] == text.size() &&
                         (text.empty() || std::memcmp(blob_.data() + offset_[id], text.data(), text.size()) == 0)))
      return s;
  }
}

Strings::NameId Strings::find(std::string_view text) const noexcept {
  if (slots_.empty()) return none();  // a Strings moved from
  return slots_[slotOf(text, hash(text))];
}

void Strings::rehash(std::uint32_t slots) {
  Column<std::uint32_t> table(slots);  // may throw: the old table stays
  table.append(slots, none());
  const std::uint32_t mask = slots - 1;
  std::uint32_t* t = table.data();
  for (NameId id = 0; id < size(); ++id) {
    std::uint32_t s = hash_[id] & mask;
    while (t[s] != none()) s = (s + 1) & mask;
    t[s] = id;
  }
  slots_ = std::move(table);
}

void Strings::roomFor(std::size_t names, std::size_t bytes) {
  const std::size_t nameLimit = BlockSource::reach(Reach::StringsNames);
  if (names > nameLimit - size()) throw LimitExceeded("Strings names", nameLimit, size() + names);
  const std::size_t byteLimit = BlockSource::reach(Reach::StringsBytes);
  if (bytes > byteLimit - blob_.size()) throw LimitExceeded("Strings bytes", byteLimit, blob_.size() + bytes);
  blob_.reserve(blob_.size() + bytes);
  offset_.reserve(size() + names);
  length_.reserve(size() + names);
  hash_.reserve(size() + names);
  const std::uint32_t slots = slotsFor(size() + names);
  if (slots > slots_.size()) rehash(slots);
}

Strings::NameId Strings::intern(std::string_view text) {
  if (slots_.empty()) rehash(kMinimumSlots);  // a Strings moved from interns from id 0
  const std::uint32_t h = hash(text);
  std::uint32_t s = slotOf(text, h);
  if (slots_[s] != none()) return slots_[s];
  // a view of its own blob is found again after the blob may move; one into the spare room is a misuse (Column)
  const char* blob = blob_.data();
  const bool own = blob != nullptr && !text.empty() && std::greater_equal<const char*>()(text.data(), blob) &&
                   std::less<const char*>()(text.data(), blob + blob_.capacityRows());
  const std::size_t from = own ? static_cast<std::size_t>(text.data() - blob) : 0;
  roomFor(1, text.size());  // may throw: nothing written yet
  if (own) {
    text = std::string_view(blob_.data() + from, text.size());
  }
  s = slotOf(text, h);  // the table may have been rebuilt
  const NameId id = offset_.push(blob_.size());
  length_.push(static_cast<std::uint32_t>(text.size()));
  hash_.push(h);
  blob_.append(text.data(), text.size());
  slots_[s] = id;
  return id;
}

Column<Strings::NameId> Strings::absorb(const Strings& other) {
  Column<NameId> answer(other.size());
  // room for what is new only (w2:pC, #11): absorbing itself, or names already held, takes nothing
  std::size_t names = 0;
  std::size_t bytes = 0;
  if (&other != this) {
    for (NameId id = 0; id < other.size(); ++id) {
      if (find(other.view(id)) == none()) {
        ++names;
        bytes += other.view(id).size();
      }
    }
  }
  roomFor(names, bytes);  // every intern below then fits: none can throw
  for (NameId id = 0; id < other.size(); ++id) answer.push(intern(other.view(id)));
  return answer;
}

void Strings::reset() noexcept {
  const std::uint32_t slots = slots_.size();
  blob_.reset();
  offset_.reset();
  length_.reset();
  hash_.reset();
  std::uint32_t* table = slots_.data();
  for (std::uint32_t s = 0; s < slots; ++s) table[s] = none();  // the table kept as it is, emptied: nothing taken
}

}  // namespace memory
}  // namespace core
}  // namespace drift
