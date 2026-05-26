#pragma once
#include "shared_ptr.h"

namespace JP
{

    template <typename T>
    class weak_ptr
    {
    public:
        weak_ptr() : m_block(nullptr) {}

        weak_ptr(const shared_ptr<T>& sp)
            : m_block(sp.m_block)
        {
            if (m_block) ++m_block->weak_count;
        }

        weak_ptr(const weak_ptr& rhs)
            : m_block(rhs.m_block)
        {
            if (m_block) ++m_block->weak_count;
        }

        weak_ptr(weak_ptr&& rhs) noexcept
            : m_block(rhs.m_block)
        {
            rhs.m_block = nullptr;
        }

        ~weak_ptr() { release_block(); }

        weak_ptr& operator=(const weak_ptr& rhs)
        {
            if (this != &rhs)
            {
                release_block();
                m_block = rhs.m_block;
                if (m_block) ++m_block->weak_count;
            }
            return *this;
        }

        weak_ptr& operator=(weak_ptr&& rhs) noexcept
        {
            if (this != &rhs)
            {
                release_block();
                m_block = rhs.m_block;
                rhs.m_block = nullptr;
            }
            return *this;
        }

        weak_ptr& operator=(const shared_ptr<T>& sp)
        {
            release_block();
            m_block = sp.m_block;
            if (m_block) ++m_block->weak_count;
            return *this;
        }

        void reset()
        {
            release_block();
            m_block = nullptr;
        }

        void swap(weak_ptr& other) noexcept
        {
            std::swap(m_block, other.m_block);
        }

        bool expired() const
        {
            return !m_block || m_block->strong_count == 0;
        }

        long use_count() const
        {
            return m_block ? m_block->strong_count : 0;
        }

        shared_ptr<T> lock() const
        {
            if (expired()) return shared_ptr<T>();
            // 构造 shared_ptr 并手动增加强计数
            shared_ptr<T> sp;
            sp.m_block = m_block;
            ++m_block->strong_count;
            return sp;
        }

    private:
        // 使用 shared_ptr 内部的 ControlBlock
        using ControlBlock = typename shared_ptr<T>::ControlBlock;
        ControlBlock* m_block = nullptr;

        void release_block()
        {
            if (!m_block) return;
            --m_block->weak_count;
            if (m_block->weak_count == 0)
                delete m_block;
            m_block = nullptr;
        }
    };

} // namespace JP