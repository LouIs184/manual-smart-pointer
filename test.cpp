#include <iostream>
#include "smart_ptr.h"

using namespace JP;

class TestObj
{
public:
    TestObj(int v) : value(v)
    {
        std::cout << "TestObj constructed, value = " << value << std::endl;
    }
    ~TestObj()
    {
        std::cout << "TestObj destroyed, value = " << value << std::endl;
    }
    int getValue() const { return value; }
private:
    int value;
};

int main()
{
    std::cout << "========== shared_ptr 测试 ==========" << std::endl;
    {
        // 测试 1: 基本构造和 use_count
        std::cout << "\n--- 测试 1: 基本构造 ---" << std::endl;
        shared_ptr<TestObj> sp1 = make_shared<TestObj>(100);
        std::cout << "use_count: " << sp1.use_count() << ", unique: " << sp1.unique() << std::endl;
        std::cout << "value: " << sp1->getValue() << std::endl;

        // 测试 2: 拷贝构造
        std::cout << "\n--- 测试 2: 拷贝构造 ---" << std::endl;
        shared_ptr<TestObj> sp2 = sp1;
        std::cout << "sp1 use_count: " << sp1.use_count() << ", unique: " << sp1.unique() << std::endl;
        std::cout << "sp2 use_count: " << sp2.use_count() << ", unique: " << sp2.unique() << std::endl;

        // 测试 3: 移动构造
        std::cout << "\n--- 测试 3: 移动构造 ---" << std::endl;
        shared_ptr<TestObj> sp3 = std::move(sp2);
        std::cout << "sp3 use_count: " << sp3.use_count() << ", unique: " << sp3.unique() << std::endl;
        std::cout << "sp2 is null: " << (sp2.get() == nullptr) << std::endl;

        // 测试 4: reset
        std::cout << "\n--- 测试 4: reset ---" << std::endl;
        sp3.reset();
        std::cout << "sp3 is null: " << (sp3.get() == nullptr) << std::endl;
    }
    std::cout << "\n========== unique_ptr 测试 ==========" << std::endl;
    {
        // 测试 5: 基本构造
        std::cout << "\n--- 测试 5: 基本构造 ---" << std::endl;
        unique_ptr<TestObj> up1 = make_unique<TestObj>(200);
        std::cout << "value: " << up1->getValue() << std::endl;

        // 测试 6: 移动构造
        std::cout << "\n--- 测试 6: 移动构造 ---" << std::endl;
        unique_ptr<TestObj> up2 = std::move(up1);
        std::cout << "up2 value: " << up2->getValue() << std::endl;
        std::cout << "up1 is null: " << (up1.get() == nullptr) << std::endl;

        // 测试 7: release
        std::cout << "\n--- 测试 7: release ---" << std::endl;
        TestObj* raw = up2.release();
        std::cout << "raw pointer value: " << raw->getValue() << std::endl;
        std::cout << "up2 is null: " << (up2.get() == nullptr) << std::endl;
        delete raw;

        // 测试 8: 自定义删除器
        std::cout << "\n--- 测试 8: 自定义删除器 ---" << std::endl;
        auto deleter = [](TestObj* p) {
            std::cout << "Custom deleter called!" << std::endl;
            delete p;
        };
        unique_ptr<TestObj> up3(new TestObj(300), deleter);
    }
    std::cout << "\n========== weak_ptr 测试 ==========" << std::endl;
    {
        // 测试 9: 基本功能
        std::cout << "\n--- 测试 9: 基本功能 ---" << std::endl;
        shared_ptr<TestObj> sp = make_shared<TestObj>(400);
        weak_ptr<TestObj> wp(sp);
        std::cout << "use_count: " << wp.use_count() << ", expired: " << wp.expired() << std::endl;

        // 测试 10: lock
        std::cout << "\n--- 测试 10: lock ---" << std::endl;
        shared_ptr<TestObj> sp2 = wp.lock();
        std::cout << "sp use_count: " << sp.use_count() << ", sp2 use_count: " << sp2.use_count() << std::endl;

        // 测试 11: 过期检测
        std::cout << "\n--- 测试 11: 过期检测 ---" << std::endl;
        sp.reset();
        sp2.reset();
        std::cout << "wp expired: " << wp.expired() << ", use_count: " << wp.use_count() << std::endl;
        shared_ptr<TestObj> sp3 = wp.lock();
        std::cout << "sp3 is null: " << (sp3.get() == nullptr) << std::endl;
    }

    std::cout << "\n所有测试完成!" << std::endl;
    return 0;
}