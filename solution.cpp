#ifndef SRC_HPP
#define SRC_HPP

#include <initializer_list>
#include <typeinfo>
// 以上是你所需要的头文件，如果你想使用其它头文件，请询问助教
// 禁止使用 std::shared_ptr 与 std::any

namespace sjtu
{

    class any_ptr
    {
    private:
        struct control_block
        {
            void *data = nullptr;
            void (*destroy)(void *) = nullptr;
            const std::type_info *type;
            int count = 1;
        };
        control_block *value = nullptr;

    public:
        /**
         * @brief 默认构造函数，行为应与创建空指针类似
         *
         */
        any_ptr() = default;

        /**
         * @brief 拷贝构造函数，要求拷贝的层次为浅拷贝，即该对象与被拷贝对象的内容指向同一块内存
         * @note 若将指针作为参数传入，则指针的生命周期由该对象管理
         * @example
         *  any_ptr a = make_any_ptr(1);
         *  any_ptr b = a;
         *  a.unwrap<int> = 2;
         *  std::cout << b << std::endl; // 2
         * @param other
         */
        any_ptr(const any_ptr &other)
        {
            value = other.value;
            if (value)
                value->count++;
        }
        template<class T>
        any_ptr(T *ptr)
        {
            value = new control_block{ptr, [](void *p) { delete static_cast<T *>(p); }, &typeid(T), 1};
        }

        /**
         * @brief 析构函数，注意若一块内存被多个对象共享，那么只有最后一个析构的对象需要释放内存
         * @example
         *  any_ptr a = make_any_ptr(1);
         *  {
         *    any_ptr b = a;
         *  }
         *  std::cout << a << std::endl; // valid
         * @example
         *  int *p = new int(1);
         *  any_ptr a = p;
         *  {
         */
        ~any_ptr()
        {
            if (value)
            {
                if (value->count > 1)
                    value->count--;
                else
                {
                    value->destroy(value->data);
                    delete value;
                    value = nullptr;
                }
            }
        }

        /**
         * @brief 拷贝赋值运算符，要求拷贝的层次为浅拷贝，即该对象与被拷贝对象的内容指向同一块内存
         * @note 应与指针拷贝赋值运算符的语义相近
         * @param other
         * @return any_ptr&
         */
        any_ptr &operator=(const any_ptr &other)
        {
            if (this == &other)
                return *this;
            if (value)
            {
                if (--value->count == 0)
                {
                    value->destroy(value->data);
                    delete value;
                }
            }
            value = other.value;
            if (value)
                value->count++;
            return *this;
        }
        template<class T>
        any_ptr &operator=(T *ptr)
        {
            if (value)
            {
                if (--value->count == 0)
                {
                    value->destroy(value->data);
                    delete value;
                }
            }
            if (ptr)
                value = new control_block{ptr, [](void *p) { delete static_cast<T *>(p); }, &typeid(T), 1};
            else
                value = nullptr;
            return *this;
        }

        /**
         * @brief 获取该对象指向的值的引用
         * @note 若该对象指向的值不是 T 类型，则抛出异常 std::bad_cast
         * @example
         *  any_ptr a = make_any_ptr(1);
         *  std::cout << a.unwrap<int>() << std::endl; // 1
         * @tparam T
         * @return T&
         */
        template<class T>
        T &unwrap()
        {
            if (value->type != &typeid(T))
                throw std::bad_cast();
            return *(static_cast<T *>(value->data));
        }
        // 某一个 any_ptr 类对象可能为 const，请你补充 unwrap 函数
        template<class T>
        const T &unwrap() const
        {
            if (value->type != &typeid(T))
                throw std::bad_cast();
            return *(static_cast<T *>(value->data));
        }
    };

    /**
     * @brief 由指定类型的值构造一个 any_ptr 对象
     * @example
     *  any_ptr a = make_any_ptr(1);
     *  any_ptr v = make_any_ptr<std::vector<int>>(1, 2, 3);
     *  any_ptr m = make_any_ptr<std::map<int, int>>({{1, 2}, {3, 4}});
     * @tparam T
     * @param t
     * @return any_ptr
     */
    template<class T>
    any_ptr make_any_ptr(const T &t)
    {
        return any_ptr(new T(t));
    }
    // 某些 any_ptr 类对象可能由不定长参数或初始化列表构造，请你参照上方的 example 补充 make_any_ptr
    // 函数，我们会有一个特殊的测试点测试你的程序是否完成要求
    template<class T, class U>
    any_ptr make_any_ptr(const std::initializer_list<U> &t)
    {
        T *obj = new T(t);
        return any_ptr(obj);
    }
    // 任意长度参数构造 any_ptr
    template<class T, class U, class... Args>
    any_ptr make_any_ptr(U first, Args... rest)
    {
        std::initializer_list<U> ilist = {first, rest...};
        return make_any_ptr<T>(ilist);
    }
    template<class T>
    any_ptr make_any_ptr()
    {
        T *obj = new T();
        return any_ptr(obj);
    }

} // namespace sjtu

#endif
