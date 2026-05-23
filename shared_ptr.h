#pragma once
#include <functional>

namespace JP
{

//==============================================================================
// shared_ptr 实现
//==============================================================================

template <typename T>
class weak_ptr;

template <typename T>
class shared_ptr
{
public:
    // 无参构造
    shared_ptr();
    // 裸指针构造
    explicit shared_ptr(T*);
    // 拷贝构造
    shared_ptr(const shared_ptr&);
    // 移动构造
    shared_ptr(shared_ptr&&) noexcept;
    // 带有自定义删除器的裸指针构造
    shared_ptr(T*, std::function<void(T*)>);
    // 重载操作符=、*、->
    shared_ptr& operator=(const shared_ptr&);
    shared_ptr& operator=(shared_ptr&&) noexcept;
    T& operator*() const;
    T* operator->() const;

    // 析构
    ~shared_ptr();
    // 重载向bool的类型转换
    explicit operator bool() const;

    // 成员函数
    // 判断当前智能指针是否是唯一持有该对象的所有者
    bool unique() const;
    // reset()
    // 让智能指针放弃当前管理的对象
    void reset();
    // 智能指针放弃原来的对象（减引用计数，可能销毁），然后接管新的裸指针
    void reset(T*);
    // 与 reset(T*) 相同，但允许指定自定义删除器
    void reset(T*, std::function<void(T*)>);
    // 放弃对对象的所有权，但不会销毁对象
    T* release();
    // 返回智能指针内部保存的裸指针，但不改变引用计数，不转移所有权
    T* get() const;
    // 获取引用计数
    long use_count() const;

private:
    // 默认的deleter
    static std::function<void(T*)> default_del;

    // 声明 weak_ptr 为友元，让 weak_ptr 可以访问私有成员
    friend class weak_ptr<T>;

private:
    T* m_pobject = nullptr;
    unsigned* m_p_use_count = nullptr;
    std::function<void(T*)> m_del = default_del;
};

// 类外定义默认的deleter
template<typename T>
std::function<void(T*)> shared_ptr<T>::default_del = [](T* p) { delete p; p = nullptr; };

// make_shared
template<typename T, typename... Args>
shared_ptr<T> make_shared(Args&&... args)
{
    shared_ptr<T> sp(new T(std::forward<Args>(args)...));
    return sp;
}

// 无参构造函数
template<typename T>
shared_ptr<T>::shared_ptr() : m_pobject(nullptr), m_p_use_count(new unsigned(1))
{

}

// 裸指针构造
template<typename T>
shared_ptr<T>::shared_ptr(T* p) : m_pobject(p), m_p_use_count(new unsigned(1))
{

}

// 带有自定义删除器的裸指针构造
template<typename T>
shared_ptr<T>::shared_ptr(T* p, std::function<void(T*)> del)
    : m_pobject(p), m_p_use_count(new unsigned(1)), m_del(del)
{

}

// 拷贝构造
template<typename T>
shared_ptr<T>::shared_ptr(const shared_ptr& rhs)
    : m_pobject(rhs.m_pobject), m_p_use_count(rhs.m_p_use_count), m_del(rhs.m_del)
{
    (*m_p_use_count)++;
}

// 移动构造
template<typename T>
shared_ptr<T>::shared_ptr(shared_ptr&& rhs) noexcept
    : m_pobject(rhs.m_pobject), m_p_use_count(rhs.m_p_use_count), m_del(std::move(rhs.m_del))
{
    rhs.m_pobject = nullptr;
    rhs.m_p_use_count = nullptr;
}

// 重载赋值运算符
template<typename T>
shared_ptr<T>& shared_ptr<T>::operator=(const shared_ptr& rhs)
{
    // 右侧对象的引用计数+1
    ++(*rhs.m_p_use_count);
    // 左侧对象的引用计数-1
    if (--(*m_p_use_count) == 0)
    {
        // 如果管理的对象没有其他用户了，则释放对象分配的成员
        m_del(m_pobject);
        // 释放旧的计数块
        delete m_p_use_count;
    }

    m_p_use_count = rhs.m_p_use_count;
    m_pobject = rhs.m_pobject;
    m_del = rhs.m_del;

    return *this;
}

// 重载移动赋值运算符
template<typename T>
shared_ptr<T>& shared_ptr<T>::operator=(shared_ptr&& rhs) noexcept
{
    if (this != &rhs)
    {
        // 先释放当前对象
        if (--(*m_p_use_count) == 0)
        {
            m_del(m_pobject);
            delete m_p_use_count;
        }

        // 接管右边的资源
        m_pobject = rhs.m_pobject;
        m_p_use_count = rhs.m_p_use_count;
        m_del = std::move(rhs.m_del);

        // 右边的指针置为空
        rhs.m_pobject = nullptr;
        rhs.m_p_use_count = nullptr;
    }
    return *this;
}

// 重载解引用运算符
template<typename T>
T& shared_ptr<T>::operator*() const
{
    return *m_pobject;
}

// 重载成员访问运算符
template<typename T>
T* shared_ptr<T>::operator->() const
{
    return &this->operator*();
}

// 析构函数
template<typename T>
shared_ptr<T>::~shared_ptr()
{
    if (m_p_use_count && --(*m_p_use_count) == 0)
    {
        m_del(m_pobject); // 释放指向的对象
        m_pobject = nullptr; // 指针本身指向nullptr

        delete m_p_use_count; // 释放计数块
        m_p_use_count = nullptr; // 指针本身指向nullptr;
    }
}

// 判断当前智能指针是否是唯一拥有者
template<typename T>
bool shared_ptr<T>::unique() const
{
    return m_p_use_count && *m_p_use_count == 1;
}

// 获取引用计数
template<typename T>
long shared_ptr<T>::use_count() const
{
    return m_p_use_count ? static_cast<long>(*m_p_use_count) : 0;
}

// 让当前智能指针放弃它管理的对象，从而变成一个"空指针"
template<typename T>
void shared_ptr<T>::reset()
{
    if (m_p_use_count && --(*m_p_use_count) == 0)
    {
        m_del(m_pobject);
    }

    m_pobject = nullptr;
    m_p_use_count = new unsigned(1);
    m_del = default_del;
}

// 让当前智能指针放弃原有管理对象，转而接管新的裸指针p
template<typename T>
void shared_ptr<T>::reset(T* p)
{
    if (m_p_use_count && --(*m_p_use_count) == 0)
    {
        m_del(m_pobject);
    }

    m_pobject = p;
    m_p_use_count = new unsigned(1);
    m_del = default_del;
}

template <typename T>
void shared_ptr<T>::reset(T* p, std::function<void(T*)> del)
{
    reset(p);
    m_del = del;
}

// 放弃对管理对象的所有权，将对象"释放"给调用者，而不销毁对象
template <typename T>
T* shared_ptr<T>::release()
{
    if (m_p_use_count)
    {
        (*m_p_use_count)--;

        if (*m_p_use_count == 0)
        {
            *m_p_use_count = 1;
        }
    }

    T* p = m_pobject;
    m_pobject = nullptr;

    return p;
}

template <typename T>
T* shared_ptr<T>::get() const
{
    return m_pobject;
}

template <typename T>
shared_ptr<T>::operator bool() const
{
    return m_pobject != nullptr;
}

} // namespace JP