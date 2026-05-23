#pragma once
#include "shared_ptr.h"
#include <functional>

namespace JP
{

//==============================================================================
// weak_ptr 实现
//==============================================================================

template <typename T>
class weak_ptr
{
public:
    // 默认构造
    weak_ptr();
    // 通过 shared_ptr 构造
    weak_ptr(const shared_ptr<T>& sp);
    // 拷贝构造
    weak_ptr(const weak_ptr&);
    // 移动构造
    weak_ptr(weak_ptr&&) noexcept;
    // 析构
    ~weak_ptr();
    // 拷贝赋值
    weak_ptr& operator=(const weak_ptr&);
    // 移动赋值
    weak_ptr& operator=(weak_ptr&&) noexcept;
    // 通过 shared_ptr 赋值
    weak_ptr& operator=(const shared_ptr<T>& sp);
    // 重置weak_ptr
    void reset();
    // 交换
    void swap(weak_ptr& other) noexcept;
    // 检查管理的对象是否已过期（引用计数为0）
    bool expired() const;
    // 获取引用计数
    long use_count() const;
    // 尝试创建shared_ptr，如果对象已过期返回空的shared_ptr
    shared_ptr<T> lock() const;

private:
    // 指向 shared_ptr 的控制块
    // 需要保存对象指针和引用计数信息
    struct ControlBlock
    {
        T* object;
        unsigned* use_count;    // shared_ptr 的引用计数
        unsigned* weak_count;  // weak_ptr 的引用计数

        ControlBlock(T* obj, unsigned* uc, unsigned* wc)
            : object(obj), use_count(uc), weak_count(wc)
        {
            if (weak_count)
                (*weak_count)++;
        }
    };

    ControlBlock* m_pblock = nullptr;
};

// 默认构造
template<typename T>
weak_ptr<T>::weak_ptr() : m_pblock(nullptr)
{

}

// 通过 shared_ptr 构造
template<typename T>
weak_ptr<T>::weak_ptr(const shared_ptr<T>& sp)
{
    m_pblock = new ControlBlock(sp.m_pobject, sp.m_p_use_count, new unsigned(1));
}

// 拷贝构造
template<typename T>
weak_ptr<T>::weak_ptr(const weak_ptr& rhs)
{
    if (rhs.m_pblock)
    {
        m_pblock = rhs.m_pblock;
        (*m_pblock->weak_count)++;
    }
    else
    {
        m_pblock = nullptr;
    }
}

// 移动构造
template<typename T>
weak_ptr<T>::weak_ptr(weak_ptr&& rhs) noexcept
{
    m_pblock = rhs.m_pblock;
    rhs.m_pblock = nullptr;
}

// 析构函数
template<typename T>
weak_ptr<T>::~weak_ptr()
{
    if (m_pblock)
    {
        (*m_pblock->weak_count)--;
        if (m_pblock->weak_count && *m_pblock->weak_count == 0)
        {
            // weak_count为0时，释放控制块
            // 如果use_count也为0，说明shared_ptr已经释放了对象
            // 否则对象由shared_ptr管理，我们只释放控制块本身
            if (m_pblock->use_count == nullptr || *m_pblock->use_count == 0)
            {
                delete m_pblock->object;
            }
            delete m_pblock->weak_count;
            if (m_pblock->use_count)
                delete m_pblock->use_count;
            delete m_pblock;
        }
        m_pblock = nullptr;
    }
}

// 拷贝赋值
template<typename T>
weak_ptr<T>& weak_ptr<T>::operator=(const weak_ptr& rhs)
{
    if (this != &rhs)
    {
        // 先释放当前
        if (m_pblock)
        {
            (*m_pblock->weak_count)--;
            if (m_pblock->weak_count && *m_pblock->weak_count == 0)
            {
                if (m_pblock->use_count == nullptr || *m_pblock->use_count == 0)
                {
                    delete m_pblock->object;
                }
                delete m_pblock->weak_count;
                if (m_pblock->use_count)
                    delete m_pblock->use_count;
                delete m_pblock;
            }
        }

        // 复制右边的
        if (rhs.m_pblock)
        {
            m_pblock = rhs.m_pblock;
            (*m_pblock->weak_count)++;
        }
        else
        {
            m_pblock = nullptr;
        }
    }
    return *this;
}

// 移动赋值
template<typename T>
weak_ptr<T>& weak_ptr<T>::operator=(weak_ptr&& rhs) noexcept
{
    if (this != &rhs)
    {
        // 先释放当前
        if (m_pblock)
        {
            (*m_pblock->weak_count)--;
            if (m_pblock->weak_count && *m_pblock->weak_count == 0)
            {
                if (m_pblock->use_count == nullptr || *m_pblock->use_count == 0)
                {
                    delete m_pblock->object;
                }
                delete m_pblock->weak_count;
                if (m_pblock->use_count)
                    delete m_pblock->use_count;
                delete m_pblock;
            }
        }

        // 接管右边的
        m_pblock = rhs.m_pblock;
        rhs.m_pblock = nullptr;
    }
    return *this;
}

// 通过 shared_ptr 赋值
template<typename T>
weak_ptr<T>& weak_ptr<T>::operator=(const shared_ptr<T>& sp)
{
    // 先释放当前
    if (m_pblock)
    {
        (*m_pblock->weak_count)--;
        if (m_pblock->weak_count && *m_pblock->weak_count == 0)
        {
            if (m_pblock->use_count == nullptr || *m_pblock->use_count == 0)
            {
                delete m_pblock->object;
            }
            delete m_pblock->weak_count;
            if (m_pblock->use_count)
                delete m_pblock->use_count;
            delete m_pblock;
        }
    }

    m_pblock = new ControlBlock(sp.m_pobject, sp.m_p_use_count, new unsigned(1));
    return *this;
}

// reset
template<typename T>
void weak_ptr<T>::reset()
{
    if (m_pblock)
    {
        (*m_pblock->weak_count)--;
        if (m_pblock->weak_count && *m_pblock->weak_count == 0)
        {
            if (m_pblock->use_count == nullptr || *m_pblock->use_count == 0)
            {
                delete m_pblock->object;
            }
            delete m_pblock->weak_count;
            if (m_pblock->use_count)
                delete m_pblock->use_count;
            delete m_pblock;
        }
        m_pblock = nullptr;
    }
}

// swap
template<typename T>
void weak_ptr<T>::swap(weak_ptr& other) noexcept
{
    std::swap(m_pblock, other.m_pblock);
}

// expired
template<typename T>
bool weak_ptr<T>::expired() const
{
    if (m_pblock == nullptr)
        return true;
    return m_pblock->use_count == nullptr || *m_pblock->use_count == 0;
}

// use_count
template<typename T>
long weak_ptr<T>::use_count() const
{
    if (m_pblock == nullptr || m_pblock->use_count == nullptr)
        return 0;
    return static_cast<long>(*m_pblock->use_count);
}

// lock
template<typename T>
shared_ptr<T> weak_ptr<T>::lock() const
{
    // 如果对象已过期，返回空的shared_ptr
    if (expired())
    {
        return shared_ptr<T>();
    }

    // 增加引用计数
    (*m_pblock->use_count)++;

    // 构造并返回shared_ptr
    shared_ptr<T> sp;
    sp.m_pobject = m_pblock->object;
    sp.m_p_use_count = m_pblock->use_count;

    return sp;
}

} // namespace JP