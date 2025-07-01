#pragma once
#include <ratio>

namespace xyzlog {
template <typename RepType, typename CapacityRatio = std::ratio<1>>
class space {
 public:
  using rep = RepType;
  using period = CapacityRatio;

  constexpr space() : rep_() {}

  template <typename RepType2>
  explicit constexpr space(const RepType2& r) : rep_(r) {}

  template <typename RepType2, typename CapacityRatio2>
  constexpr space(const space<RepType2, CapacityRatio2>& s)
      : rep_(space_cast<space>(s).count()) {}

  constexpr space operator+() const { return *this; }

  constexpr space operator-() const { return space(-rep_); }

  space& operator++() {
    ++rep_;
    return *this;
  }

  space operator++(int) {
    space tmp(*this);
    ++rep_;
    return tmp;
  }

  space& operator--() {
    --rep_;
    return *this;
  }

  space operator--(int) {
    space tmp(*this);
    --rep_;
    return tmp;
  }

  space& operator+=(const space& other) {
    rep_ += other.count();
    return *this;
  }

  space& operator-=(const space& other) {
    rep_ -= other.count();
    return *this;
  }

  space& operator*=(const RepType& r) {
    rep_ *= r;
    return *this;
  }

  space& operator/=(const RepType& r) {
    rep_ /= r;
    return *this;
  }

  space& operator%=(const RepType& r) {
    rep_ %= r;
    return *this;
  }

  constexpr RepType count() const { return rep_; }

 private:
  RepType rep_;
};

template <typename ToSpace, typename RepType, typename CapacityRatio>
constexpr ToSpace space_cast(const space<RepType, CapacityRatio>& s) {
  ToSpace::rep rep =
      s.count() /
      std::ratio_divide<typename ToSpace::period, CapacityRatio>::num *
      std::ratio_divide<typename ToSpace::period, CapacityRatio>::den;
  return ToSpace(rep);
}

template <typename RepType, typename CapacityRatio>
constexpr space<RepType, CapacityRatio> operator+(
    const space<RepType, CapacityRatio>& s1,
    const space<RepType, CapacityRatio>& s2) {
  return space<RepType, CapacityRatio>(s1.count() + s2.count());
}

template <typename RepType, typename CapacityRatio>
constexpr space<RepType, CapacityRatio> operator-(
    const space<RepType, CapacityRatio>& s1,
    const space<RepType, CapacityRatio>& s2) {
  return space<RepType, CapacityRatio>(s1.count() - s2.count());
}

using kilo = std::ratio<1024LL, 1>;
using mega = std::ratio<1024LL * 1024, 1>;
using giga = std::ratio<1024LL * 1024 * 1024, 1>;
using tera = std::ratio<1024LL * 1024 * 1024 * 1024, 1>;

using bytes = space<size_t>;
using kilobytes = space<size_t, kilo>;
using megabytes = space<size_t, mega>;
using gigabytes = space<size_t, giga>;
using terabytes = space<size_t, tera>;
}  // namespace xyzlog