#ifndef SRC_HPP
#define SRC_HPP

#include <stdexcept>
#include <initializer_list>
#include <typeinfo>
#include <utility>
#include <cstddef>

// 以上是你所需要的头文件，如果你想使用其它头文件，请询问助教
// 禁止使用 std::shared_ptr 与 std::any

namespace sjtu {

class any_ptr {
    struct Base {
        int ref_count;
        Base() : ref_count(1) {}
        virtual ~Base() {}
        virtual const std::type_info& type() const = 0;
        virtual void* get_ptr() = 0;
    };

    template <typename T>
    struct Derived : Base {
        T* ptr;
        Derived(T* p) : ptr(p) {}
        ~Derived() { delete ptr; }
        const std::type_info& type() const override { return typeid(T); }
        void* get_ptr() override { return ptr; }
    };

    Base* content;

 public:
  /**
   * @brief 默认构造函数，行为应与创建空指针类似
   * 
   */
  any_ptr() : content(nullptr) {}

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
  any_ptr(const any_ptr &other) : content(other.content) {
      if (content) content->ref_count++;
  }

  any_ptr(any_ptr &&other) noexcept : content(other.content) {
      other.content = nullptr;
  }

  template <class T> 
  any_ptr(T *ptr) : content(ptr ? new Derived<T>(ptr) : nullptr) {}

  any_ptr(std::nullptr_t) : content(nullptr) {}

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
   *  {
   *    any_ptr a = p;
   *  }
   *  std::cout << *p << std::endl; // invalid
   * 
   */
  ~any_ptr() {
      if (content && --content->ref_count == 0) {
          delete content;
      }
  }

  /**
   * @brief 拷贝赋值运算符，要求拷贝的层次为浅拷贝，即该对象与被拷贝对象的内容指向同一块内存
   * @note 应与指针拷贝赋值运算符的语义相近
   * @param other
   * @return any_ptr&
   */
  any_ptr &operator=(const any_ptr &other) {
      if (this != &other) {
          if (content && --content->ref_count == 0) {
              delete content;
          }
          content = other.content;
          if (content) content->ref_count++;
      }
      return *this;
  }

  any_ptr &operator=(any_ptr &&other) noexcept {
      if (this != &other) {
          if (content && --content->ref_count == 0) {
              delete content;
          }
          content = other.content;
          other.content = nullptr;
      }
      return *this;
  }

  template <class T> 
  any_ptr &operator=(T *ptr) {
      if (content && --content->ref_count == 0) {
          delete content;
      }
      content = ptr ? new Derived<T>(ptr) : nullptr;
      return *this;
  }

  any_ptr &operator=(std::nullptr_t) {
      if (content && --content->ref_count == 0) {
          delete content;
      }
      content = nullptr;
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
  template <class T> 
  T &unwrap() {
      if (!content || content->type() != typeid(T)) {
          throw std::bad_cast();
      }
      return *static_cast<T*>(content->get_ptr());
  }

  template <class T>
  const T &unwrap() const {
      if (!content || content->type() != typeid(T)) {
          throw std::bad_cast();
      }
      return *static_cast<T*>(content->get_ptr());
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
template <class T> 
any_ptr make_any_ptr(const T &t) { 
    return any_ptr(new T(t)); 
}

template <class T, class... Args>
any_ptr make_any_ptr(Args&&... args) {
    return any_ptr(new T{std::forward<Args>(args)...});
}

template <class T, class U>
any_ptr make_any_ptr(std::initializer_list<U> il) {
    return any_ptr(new T{il});
}

}  // namespace sjtu

#endif