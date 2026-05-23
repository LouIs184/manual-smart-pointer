#pragma once
#include <functional>

namespace JP
{

//==============================================================================
// unique_ptr 实现
//==============================================================================

template <typename T>
class unique_ptr
{
public:
    // 无参构造
    unique_ptr();
    // 裸指针构造
    explicit unique_ptr(T*);
    // 带有自定义删除器的裸指针构造
    unique_ptr(T*, std::function<void(T*)>);
    // 移动构造
    unique_ptr(unique_ptr&&) noexcept;
    // 禁用拷贝构造
    unique_ptr(const unique_ptr&) = delete;
    // 重载赋值运算符
    unique_ptr& operator=(const unique_ptr&) = delete;
    // 移动赋值运算符
    unique_ptr& operator=(unique_ptr&&) noexcept;
    // 重载操作符=、*、->
    T& operator*() const;
    T* operator->() const;
    // 析构
    ~unique_ptr();
    // 成员函数
    // 返回智能指针内部保存的裸指针，但不改变所有权
    T* get() const;
    // 放弃对对象的所有权，返回内部裸指针
    T* release();
    // 重置智能指针管理的对象
    void reset();
    // 重置智能指针管理的对象为新的裸指针p
    void reset(T* p);
    // 重载向bool的类型转换
    explicit operator bool() const;
    // 交换两个unique_ptr
    void swap(unique_ptr& other) noexcept;

private:
    static std::function<void(T*)> default_del;

private:
    T* m_pobject = nullptr;
    std::function<void(T*)> m_del = default_del;
};

// 类外定义默认的deleter
template<typename T>
std::function<void(T*)> unique_ptr<T>::default_del = [](T* p) { delete p; p = nullptr; };

// make_unique
template<typename T, typename... Args>
unique_ptr<T> make_unique(Args&&... args)
{
    return unique_ptr<T>(new T(std::forward<Args>(args)...));
}

// 无参构造函数
template<typename T>
unique_ptr<T>::unique_ptr() : m_pobject(nullptr)
{

}

// 裸指针构造
template<typename T>
unique_ptr<T>::unique_ptr(T* p) : m_pobject(p)
{

}

// 带有自定义删除器的裸指针构造
template<typename T>
unique_ptr<T>::unique_ptr(T* p, std::function<void(T*)> del)
    : m_pobject(p), m_del(del)
{

}

// 移动构造函数
template<typename T>
unique_ptr<T>::unique_ptr(unique_ptr&& rhs) noexcept
    : m_pobject(rhs.m_pobject), m_del(std::move(rhs.m_del))
{
    rhs.m_pobject = nullptr;
}

// 移动赋值运算符
template<typename T>
unique_ptr<T>& unique_ptr<T>::operator=(unique_ptr&& rhs) noexcept
{
    if (this != &rhs)
    {
        // 先释放当前对象
        if (m_pobject)
        {
            m_del(m_pobject);
        }

        // 接管右边的资源
        m_pobject = rhs.m_pobject;
        m_del = std::move(rhs.m_del);

        // 右边的指针置为空
        rhs.m_pobject = nullptr;
    }
    return *this;
}

// 重载解引用运算符
template<typename T>
T& unique_ptr<T>::operator*() const
{
    return *m_pobject;
}

// 重载成员访问运算符
template<typename T>
T* unique_ptr<T>::operator->() const
{
    return &this->operator*();
}

// 析构函数
template<typename T>
unique_ptr<T>::~unique_ptr()
{
    if (m_pobject)
    {
        m_del(m_pobject);
        m_pobject = nullptr;
    }
}

// get()
template<typename T>
T* unique_ptr<T>::get() const
{
    return m_pobject;
}

// release()
template<typename T>
T* unique_ptr<T>::release()
{
    T* p = m_pobject;
    m_pobject = nullptr;
    return p;
}

// reset()
template<typename T>
void unique_ptr<T>::reset()
{
    if (m_pobject)
    {
        m_del(m_pobject);
        m_pobject = nullptr;
    }
}

// reset(T* p)
template<typename T>
void unique_ptr<T>::reset(T* p)
{
    if (m_pobject)
    {
        m_del(m_pobject);
    }
    m_pobject = p;
}

// 重载向bool的类型转换
template<typename T>
unique_ptr<T>::operator bool() const
{
    return m_pobject != nullptr;
}

// swap
template<typename T>
void unique_ptr<T>::swap(unique_ptr& other) noexcept
{
    std::swap(m_pobject, other.m_pobject);
    std::swap(m_del, other.m_del);
}

} // namespace JP