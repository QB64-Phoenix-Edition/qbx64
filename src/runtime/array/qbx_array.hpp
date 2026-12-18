#pragma once

#include "diagnostics/qbx_error.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <type_traits>
#include <vector>

namespace QBX {

    enum class ArrayOrder { RowMajor, ColumnMajor };

    inline int64_t ArrayDimensionSize(int64_t lower, int64_t upper) {
        int64_t s = upper - lower + 1;
        if (s < 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return s;
    }

    // Dynamic array with per-dimension lower bounds and sizes.
    // Mirrors BASIC's REDIM/LBOUND/UBOUND semantics: the underlying storage is a
    // contiguous, row-major std::vector, while lb_/sz_ describe the user-visible
    // bounds for each dimension.
    template <typename T> class DArray {
      public:
        [[nodiscard]] static constexpr ArrayOrder Order() {
            return ArrayOrder::RowMajor;
        }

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

        DArray(std::initializer_list<T> items) : lb_({0}), sz_({static_cast<int64_t>(items.size())}), data_(items) {}

        DArray &operator=(const DArray &) = default;
        DArray &operator=(DArray &&) noexcept = default;

        DArray &operator=(std::initializer_list<T> items) {
            lb_ = {0};
            sz_ = {static_cast<int64_t>(items.size())};
            data_ = items;
            return *this;
        }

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

        void Resize(const std::vector<int64_t> &lowerBounds, const std::vector<int64_t> &sizes, const T &init = T{}) {
            std::size_t total = 1;
            for (int64_t s : sizes) {
                total *= static_cast<std::size_t>(std::max<int64_t>(s, 0));
            }
            data_.assign(total, init);
            lb_ = lowerBounds;
            sz_ = sizes;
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

    // Non-owning view over a dynamic QBX::DArray or over a contiguous fixed-size
    // array block. It carries per-dimension lower bounds and sizes so that
    // LBOUND/UBOUND, indexing, REDIM and ERASE work correctly for open-array
    // parameters regardless of the actual storage behind them.
    template <typename T> class ArrayView {
      public:
        using element_type = std::remove_const_t<T>;
        using darray_type = DArray<element_type>;
        using owner_pointer = std::conditional_t<std::is_const_v<T>, const darray_type *, darray_type *>;
        using pointer = T *;
        using const_pointer = const T *;
        using reference = T &;
        using const_reference = const T &;
        using size_type = std::size_t;

        ArrayView() = default;

        // Construct from an owning DArray. The non-const variant is only available
        // for non-const views, and the const variant only for const views.
        template <typename U = T, std::enable_if_t<!std::is_const_v<U>, int> = 0> ArrayView(darray_type &owner) : owner_(&owner) {}

        template <typename U = T, std::enable_if_t<std::is_const_v<U>, int> = 0> ArrayView(const darray_type &owner) : owner_(&owner) {}

        // Construct from a fixed, contiguous array block with explicit bounds.
        ArrayView(pointer data, std::initializer_list<int64_t> lowerBounds, std::initializer_list<int64_t> sizes, ArrayOrder order = ArrayOrder::RowMajor)
            : viewData_(data), lb_(lowerBounds), sz_(sizes), order_(order) {
            std::size_t total = 1;
            for (int64_t s : sizes) {
                total *= static_cast<std::size_t>(std::max<int64_t>(s, 0));
            }
            viewSize_ = total;
        }

        ArrayView(const ArrayView &) = default;
        ArrayView &operator=(const ArrayView &) = default;

        // Conversion from a non-const view to a const view.
        template <typename U, std::enable_if_t<std::is_same_v<T, const U> && std::is_same_v<element_type, U>, int> = 0>
        ArrayView(const ArrayView<U> &other)
            : owner_(other.owner_), viewData_(other.viewData_), lb_(other.lb_), sz_(other.sz_), viewSize_(other.viewSize_), order_(other.order_) {}

        template <typename U> friend class ArrayView;

        [[nodiscard]] ArrayOrder Order() const {
            return order_;
        }

        [[nodiscard]] std::size_t Dimensions() const noexcept {
            return owner_ ? owner_->Dimensions() : lb_.size();
        }

        [[nodiscard]] int64_t LowerBound(std::size_t dim) const {
            return owner_ ? owner_->LowerBound(dim) : (dim < lb_.size() ? lb_[dim] : 0LL);
        }

        [[nodiscard]] int64_t Size(std::size_t dim) const {
            return owner_ ? owner_->Size(dim) : (dim < sz_.size() ? sz_[dim] : 0LL);
        }

        [[nodiscard]] int64_t UpperBound(std::size_t dim) const {
            const int64_t s = Size(dim);
            return s > 0 ? LowerBound(dim) + s - 1 : LowerBound(dim) - 1;
        }

        [[nodiscard]] std::size_t size() const noexcept {
            return owner_ ? owner_->size() : viewSize_;
        }

        [[nodiscard]] bool empty() const noexcept {
            return size() == 0;
        }

        [[nodiscard]] pointer data() {
            return owner_ ? owner_->data() : viewData_;
        }

        [[nodiscard]] const_pointer data() const {
            return owner_ ? owner_->data() : viewData_;
        }

        [[nodiscard]] reference operator[](std::size_t i) {
            return data()[i];
        }

        [[nodiscard]] const_reference operator[](std::size_t i) const {
            return data()[i];
        }

        void Resize(std::initializer_list<int64_t> lowerBounds, std::initializer_list<int64_t> sizes, const T &init = T{}) {
            if constexpr (std::is_const_v<T>) {
                QBX::Error::SetPending(QBX::Error::Code::IllegalFunctionCall);
                return;
            }
            if (owner_) {
                owner_->Resize(lowerBounds, sizes, init);
                return;
            }
            QBX::Error::SetPending(QBX::Error::Code::IllegalFunctionCall);
        }

        void PreserveResize(std::initializer_list<int64_t> lowerBounds, std::initializer_list<int64_t> sizes, const T &init = T{}, bool retain = false) {
            if constexpr (std::is_const_v<T>) {
                QBX::Error::SetPending(QBX::Error::Code::IllegalFunctionCall);
                return;
            }
            if (owner_) {
                owner_->PreserveResize(lowerBounds, sizes, init, retain);
                return;
            }
            QBX::Error::SetPending(QBX::Error::Code::IllegalFunctionCall);
        }

        void Clear() {
            if constexpr (std::is_const_v<T>) {
                QBX::Error::SetPending(QBX::Error::Code::IllegalFunctionCall);
                return;
            }
            if (owner_) {
                owner_->Clear();
                return;
            }
            std::fill_n(viewData_, viewSize_, T{});
        }

      private:
        owner_pointer owner_ = nullptr;
        pointer viewData_ = nullptr;
        std::vector<int64_t> lb_;
        std::vector<int64_t> sz_;
        std::size_t viewSize_ = 0;
        ArrayOrder order_ = ArrayOrder::RowMajor;
    };

    namespace Array {

        int64_t BoundsCheck(int64_t index, int64_t size);

        template <typename A> decltype(auto) Element(A &array, std::initializer_list<int64_t> indices) {
            std::size_t offset = 0;
            std::size_t stride = 1;
            const bool columnMajor = array.Order() == ArrayOrder::ColumnMajor;
            for (std::size_t axis = 0; axis < indices.size(); ++axis) {
                const std::size_t dim = columnMajor ? axis : indices.size() - 1 - axis;
                const int64_t size = array.Size(dim);
                const int64_t position = BoundsCheck(indices.begin()[dim] - array.LowerBound(dim), size);
                offset += static_cast<std::size_t>(position) * stride;
                stride *= static_cast<std::size_t>(size);
            }
            return array[offset];
        }

    } // namespace Array
} // namespace QBX
