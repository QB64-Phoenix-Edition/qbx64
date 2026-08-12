#pragma once

#include "qbx_error.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace QBX {

    // Dynamic array with per-dimension lower bounds and sizes.
    // Mirrors BASIC's REDIM/LBOUND/UBOUND semantics: the underlying storage is a
    // contiguous, row-major std::vector, while lb_/sz_ describe the user-visible
    // bounds for each dimension.
    template <typename T> class DArray {
      public:
        using value_type = T;
        using pointer = T *;
        using const_pointer = const T *;
        using reference = T &;
        using const_reference = const T &;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;

        DArray() = default;

        DArray(std::initializer_list<int64_t> lowerBounds, std::initializer_list<int64_t> sizes, const T &init = T{}) : lb_(lowerBounds), sz_(sizes) {
            std::size_t total = 1;
            for (int64_t s : sizes) {
                total *= static_cast<std::size_t>(std::max<int64_t>(s, 0));
            }
            data_.assign(total, init);
        }

        DArray(const DArray &) = default;
        DArray(DArray &&) noexcept = default;
        DArray &operator=(const DArray &) = default;
        DArray &operator=(DArray &&) noexcept = default;
        ~DArray() = default;

        std::size_t size() const noexcept {
            return data_.size();
        }

        bool empty() const noexcept {
            return data_.empty();
        }

        T *data() noexcept {
            return data_.data();
        }

        const T *data() const noexcept {
            return data_.data();
        }

        T *begin() noexcept {
            return data_.data();
        }

        const T *begin() const noexcept {
            return data_.data();
        }

        T *end() noexcept {
            return data_.data() + data_.size();
        }

        const T *end() const noexcept {
            return data_.data() + data_.size();
        }

        std::size_t Dimensions() const noexcept {
            return lb_.size();
        }

        int64_t LowerBound(std::size_t dim) const {
            return dim < lb_.size() ? lb_[dim] : 0LL;
        }

        int64_t Size(std::size_t dim) const {
            return dim < sz_.size() ? sz_[dim] : 0LL;
        }

        int64_t UpperBound(std::size_t dim) const {
            const int64_t s = Size(dim);
            return s > 0 ? LowerBound(dim) + s - 1 : LowerBound(dim) - 1;
        }

        T &operator[](std::size_t flat) {
            return data_[flat];
        }

        const T &operator[](std::size_t flat) const {
            return data_[flat];
        }

        void Resize(std::initializer_list<int64_t> lowerBounds, std::initializer_list<int64_t> sizes, const T &init = T{}) {
            std::size_t total = 1;
            for (int64_t s : sizes) {
                total *= static_cast<std::size_t>(std::max<int64_t>(s, 0));
            }
            data_.assign(total, init);
            lb_.assign(lowerBounds);
            sz_.assign(sizes);
        }

        // Resize while preserving overlapping elements.
        // retain = true -> _RETAIN (any dimension may shrink/expand, overlap by absolute index).
        // retain = false -> _PRESERVE (only last dimension may grow/shrink; overlap by vector-relative index for last dim, absolute for others).
        void PreserveResize(std::initializer_list<int64_t> lowerBounds, std::initializer_list<int64_t> sizes, const T &init = T{}, bool retain = false) {
            std::size_t total = 1;
            for (int64_t s : sizes) {
                total *= static_cast<std::size_t>(std::max<int64_t>(s, 0));
            }
            DArray old(std::move(*this));
            data_.assign(total, init);
            lb_.assign(lowerBounds);
            sz_.assign(sizes);

            const std::size_t ndim = lb_.size();
            if (ndim == 0 || old.empty() || old.lb_.size() != ndim || old.sz_.size() != ndim) {
                return;
            }

            // Precompute strides for old and new arrays.
            std::vector<std::size_t> oldStrides(ndim);
            std::vector<std::size_t> newStrides(ndim);
            oldStrides[ndim - 1] = 1;
            newStrides[ndim - 1] = 1;
            for (std::size_t d = ndim; d-- > 1;) {
                oldStrides[d - 1] = oldStrides[d] * static_cast<std::size_t>(std::max<int64_t>(old.sz_[d], 0));
                newStrides[d - 1] = newStrides[d] * static_cast<std::size_t>(std::max<int64_t>(sz_[d], 0));
            }

            std::vector<int64_t> pos(ndim);
            CopyOverlap(old, 0, pos, retain, oldStrides, newStrides);
        }

        void Clear() noexcept {
            data_.clear();
            lb_.clear();
            sz_.clear();
        }

        void swap(DArray &other) noexcept {
            using std::swap;
            swap(data_, other.data_);
            swap(lb_, other.lb_);
            swap(sz_, other.sz_);
        }

      private:
        void CopyOverlap(const DArray &old, std::size_t dim, std::vector<int64_t> &pos, bool retain, const std::vector<std::size_t> &oldStrides,
                         const std::vector<std::size_t> &newStrides) {
            const std::size_t ndim = lb_.size();
            const std::size_t lastDim = ndim - 1;

            if (dim == ndim) {
                std::size_t oldFlat = 0;
                std::size_t newFlat = 0;
                for (std::size_t d = 0; d < ndim; ++d) {
                    const int64_t oldIdx = (!retain && d == lastDim) ? pos[d] : (pos[d] - old.lb_[d]);
                    const int64_t newIdx = (!retain && d == lastDim) ? pos[d] : (pos[d] - lb_[d]);
                    if (oldIdx < 0 || newIdx < 0) {
                        return;
                    }
                    oldFlat += static_cast<std::size_t>(oldIdx) * oldStrides[d];
                    newFlat += static_cast<std::size_t>(newIdx) * newStrides[d];
                }
                if (oldFlat < old.size() && newFlat < size()) {
                    data_[newFlat] = old[oldFlat];
                }
                return;
            }

            int64_t lo = 0;
            int64_t hi = -1;
            if (!retain && dim == lastDim) {
                const int64_t overlap = std::min<int64_t>(old.sz_[dim], sz_[dim]);
                if (overlap > 0) {
                    lo = 0;
                    hi = overlap - 1;
                }
            } else {
                const int64_t oldLo = old.LowerBound(dim);
                const int64_t oldHi = old.UpperBound(dim);
                const int64_t newLo = LowerBound(dim);
                const int64_t newHi = UpperBound(dim);
                lo = std::max(oldLo, newLo);
                hi = std::min(oldHi, newHi);
            }

            for (int64_t i = lo; i <= hi; ++i) {
                pos[dim] = i;
                CopyOverlap(old, dim + 1, pos, retain, oldStrides, newStrides);
            }
        }

        std::vector<T> data_;
        std::vector<int64_t> lb_;
        std::vector<int64_t> sz_;
    };

    template <typename T> inline void swap(DArray<T> &a, DArray<T> &b) noexcept {
        a.swap(b);
    }

    namespace Array {

        int64_t BoundsCheck(int64_t index, int64_t size);

    } // namespace Array
} // namespace QBX
