#pragma once
#include <functional>

namespace JP
{

    template <typename T>
    class weak_ptr;  // 前向声明

    template <typename T>
    class shared_ptr
    {
        // 友元类，weak_ptr可以访问shared_ptr的private成员
        friend class weak_ptr<T>;

        // 内部共享控制块
        struct ControlBlock
        {
            T* object;
            unsigned strong_count;
            unsigned weak_count;
            std::function<void(T*)> deleter;

            ControlBlock(T* obj, std::function<void(T*)> del)
                : object(obj), strong_count(1), weak_count(1), deleter(std::move(del)) {}
        };

    public:
        // 构造与析构
        shared_ptr() : m_block(nullptr) {}
        explicit shared_ptr(T* p) : shared_ptr(p, default_deleter) {}
        shared_ptr(T* p, std::function<void(T*)> del)
            : m_block(new ControlBlock(p, std::move(del))) {}

        shared_ptr(const shared_ptr& rhs) : m_block(rhs.m_block)
        {
            if (m_block) ++m_block->strong_count;
        }

        shared_ptr(shared_ptr&& rhs) noexcept : m_block(rhs.m_block)
        {
            rhs.m_block = nullptr;
        }

        ~shared_ptr() { release_block(); }

        // 赋值
        shared_ptr& operator=(const shared_ptr& rhs)
        {
            if (this != &rhs)
            {
                release_block();
                m_block = rhs.m_block;
                if (m_block) ++m_block->strong_count;
            }
            return *this;
        }

        shared_ptr& operator=(shared_ptr&& rhs) noexcept
        {
            if (this != &rhs)
            {
                release_block();
                m_block = rhs.m_block;
                rhs.m_block = nullptr;
            }
            return *this;
        }

        // 基本访问
        T& operator*() const { return *m_block->object; }
        T* operator->() const { return m_block->object; }
        T* get() const { return m_block ? m_block->object : nullptr; }
        explicit operator bool() const { return m_block && m_block->object; }

        long use_count() const
        {
            return m_block ? m_block->strong_count : 0;
        }

        bool unique() const
        {
            return use_count() == 1;
        }

        // 重置
        void reset()
        {
            release_block();
            m_block = nullptr;
        }

        void reset(T* p)
        {
            release_block();
            if (p) m_block = new ControlBlock(p, default_deleter);
        }

        void reset(T* p, std::function<void(T*)> del)
        {
            release_block();
            if (p) m_block = new ControlBlock(p, std::move(del));
        }

        // 放弃所有权（不销毁对象）
        T* release()
        {
            if (!m_block) return nullptr;
            T* obj = m_block->object;
            // 为当前 shared_ptr 的脱离创建一个新的控制块（仅计数 = 1，对象仍存在）
            // 这里需要特殊处理：原控制块中的对象指针置空，并减少强计数
            m_block->object = nullptr;
            --m_block->strong_count;
            if (m_block->strong_count == 0)
            {
                // 如果这是最后一个强引用，则不必销毁对象（已经释放给调用者），
                // 但控制块可能仍需要被弱引用保留。
                // 由于对象已分离，我们不再调用删除器。
                // 同时弱计数需要减1（因为“强引用存在时隐式持有”的弱计数消失了）。
                --m_block->weak_count;
                if (m_block->weak_count == 0) delete m_block;
            }
            m_block = nullptr;
            return obj;
        }

    private:
        ControlBlock* m_block = nullptr;

        static std::function<void(T*)> default_deleter;

        void release_block()
        {
            if (!m_block) return;
            --m_block->strong_count;
            if (m_block->strong_count == 0)
            {
                // 销毁对象
                if (m_block->object) m_block->deleter(m_block->object);
                // 由于对象已死，移除强引用对控制块的隐含持有
                --m_block->weak_count;
                if (m_block->weak_count == 0) delete m_block;
            }
            m_block = nullptr;
        }
    };

    // 默认删除器定义
    template <typename T>
    std::function<void(T*)> shared_ptr<T>::default_deleter = [](T* p) { delete p; };

    // make_shared
    template <typename T, typename... Args>
    shared_ptr<T> make_shared(Args&&... args)
    {
        return shared_ptr<T>(new T(std::forward<Args>(args)...));
    }

} // namespace JP