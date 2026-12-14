
/** $VER: RingBuffer.h (2026.12.14) P. Stuer - Implements a ring buffer **/

#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<typename T>
class ring_buffer_t
{
public:
    explicit ring_buffer_t(size_t capacity = 0) : _Items(capacity) { }

    size_t size() const noexcept
    {
        return _Size;
    }

    size_t capacity() const noexcept
    {
        return _Items.size();
    }

    bool empty() const noexcept
    {
        return _Size == 0;
    }

    bool full() const noexcept
    {
        return (_Size == capacity());
    }

    void reserve(size_t newCapacity)
    {
        if (newCapacity > capacity())
            resize(newCapacity);
    }

    void resize(size_t newCapacity)
    {
        if (newCapacity == capacity())
            return;

        std::vector<std::optional<T>> NewItems(newCapacity);

        // Remove the oldest items when shrinking.
        const size_t NewSize = std::min(_Size, newCapacity);
        const size_t Offset = _Size - NewSize;

        // Preserve the newest items.
        for (size_t i = 0; i < NewSize; ++i)
        {
            auto & Source = _Items[PhysicalIndex(Offset + i)];

            NewItems[i].emplace(std::move_if_noexcept(*Source));
        }

        _Items.swap(NewItems);

        _Head = 0;
        _Size = NewSize;
    }

    void shrink()
    {
        resize(_Size);
    }

    template<typename... Args> T & emplace_back(Args && ... args)
    {
        if (capacity() == 0)
            throw std::length_error("Cannot insert into a zero-capacity buffer");

        if (full())
        {
            std::optional<T> NewItem(std::in_place, std::forward<Args>(args)...);

            // Overwrite the oldest element.
            const auto Index = _Head;

            _Items[Index].swap(NewItem);

            // Advance the head to the next oldest element.
            _Head = (_Head + 1) % capacity();

            return *_Items[Index];
        }

        const auto Index = PhysicalIndex(_Size);

        _Items[Index].emplace(std::forward<Args>(args)...);

        ++_Size;

        return *_Items[Index];
    }

    void push_back(const T & value)
    {
        emplace_back(value);
    }

    void push_back(T && value)
    {
        emplace_back(std::move(value));
    }

    void pop_front()
    {
        if (empty())
            throw std::out_of_range("RingBuffer is empty");

        _Items[_Head].reset();

        _Head = (_Head + 1) % capacity();
        --_Size;

        if (empty())
            _Head = 0;
    }

    void pop_back()
    {
        if (empty())
            throw std::out_of_range("RingBuffer is empty");

        _Items[PhysicalIndex(_Size - 1)].reset();

        --_Size;

        if (empty())
            _Head = 0;
    }

    void clear() noexcept
    {
        for (size_t i = 0; i < _Size; ++i)
            _Items[PhysicalIndex(i)].reset();

        _Size = 0;
        _Head = 0;
    }

    T & operator[](size_t index)
    {
        return *_Items[PhysicalIndex(index)];
    }

    const T & operator[](size_t index) const
    {
        return *_Items[PhysicalIndex(index)];
    }

    T & at(size_t index)
    {
        if (index >= _Size)
            throw std::out_of_range("Index out of range");

        return (*this)[index];
    }

    const T & at(size_t index) const
    {
        if (index >= _Size)
            throw std::out_of_range("Index out of range");

        return (*this)[index];
    }

    T & front()
    {
        return at(0);
    }

    const T & front() const
    {
        return at(0);
    }

    T & back()
    {
        return at(_Size - 1);
    }

    const T & back() const
    {
        return at(_Size - 1);
    }

    template<bool isConst> class basic_iterator
    {
        friend class ring_buffer_t;

        using buffer_type = std::conditional_t<isConst, const ring_buffer_t, ring_buffer_t>;

        basic_iterator(buffer_type * buffer, size_t index) : _Buffer(buffer), _Index(index) { }

        buffer_type * _Buffer = nullptr;
        size_t _Index = 0;

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using iterator_concept = std::bidirectional_iterator_tag;

        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<isConst, const T &, T &>;
        using pointer = std::conditional_t<isConst, const T *, T *>;

        basic_iterator() = default;

        template<bool> friend class basic_iterator;

        template<bool B = isConst> requires B basic_iterator(const basic_iterator<false> & other) : _Buffer(other._Buffer), _Index(other._Index) { }

        template<bool isOtherConst> bool operator==(const basic_iterator<isOtherConst> & other) const
        {
            return (_Buffer == other._Buffer) && (_Index == other._Index);
        }

        template<bool isOtherConst> bool operator!=(const basic_iterator<isOtherConst> & other) const
        {
            return !(*this == other);
        }

        reference operator *() const
        {
            return (*_Buffer)[_Index];
        }

        pointer operator->() const
        {
            return std::addressof(operator *());
        }

        basic_iterator & operator++()
        {
            ++_Index;

            return *this;
        }

        basic_iterator operator++(int)
        {
            auto copy = *this;

            ++(*this);

            return copy;
        }

        basic_iterator & operator--()
        {
            --_Index;

            return *this;
        }

        basic_iterator operator--(int)
        {
            auto copy = *this;

            --(*this);

            return copy;
        }

        friend bool operator==(const basic_iterator & lhs, const basic_iterator & rhs)
        {
            return (lhs._Buffer == rhs._Buffer) && (lhs._Index == rhs._Index);
        }

        friend bool operator!=(const basic_iterator & lhs, const basic_iterator & rhs)
        {
            return !(lhs == rhs);
        }
    };

    using iterator_t = basic_iterator<false>;
    using const_iterator_t = basic_iterator<true>;

    using reverse_iterator_t = std::reverse_iterator<iterator_t>;
    using const_reverse_iterator_t = std::reverse_iterator<const_iterator_t>;

    iterator_t begin() noexcept
    {
        return iterator_t(this, 0);
    }

    iterator_t end() noexcept
    {
        return iterator_t(this, _Size);
    }

    const_iterator_t begin() const noexcept
    {
        return const_iterator_t(this, 0);
    }

    const_iterator_t end() const noexcept
    {
        return const_iterator_t(this, _Size);
    }

    const_iterator_t cbegin() const noexcept
    {
        return begin();
    }

    const_iterator_t cend() const noexcept
    {
        return end();
    }

    reverse_iterator_t rbegin() noexcept
    {
        return reverse_iterator_t(end());
    }

    reverse_iterator_t rend() noexcept
    {
        return reverse_iterator_t(begin());
    }

    const_reverse_iterator_t rbegin() const noexcept
    {
        return const_reverse_iterator_t(end());
    }

    const_reverse_iterator_t rend() const noexcept
    {
        return const_reverse_iterator_t(begin());
    }

    const_reverse_iterator_t crbegin() const noexcept
    {
        return rbegin();
    }

    const_reverse_iterator_t crend() const noexcept
    {
        return rend();
    }

private:
    std::vector<std::optional<T>> _Items;

    size_t _Head = 0;
    size_t _Size = 0;

    size_t PhysicalIndex(size_t logicalIndex) const noexcept
    {
        return (_Head + logicalIndex) % capacity();
    }
};
